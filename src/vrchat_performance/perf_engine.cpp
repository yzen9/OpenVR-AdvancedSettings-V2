#include "perf_engine.h"
#include "json_file.h"
#include "perf_text.h"
#include <QDir>
#include <QFileInfo>
#include <QJsonArray>
#include <algorithm>

namespace vrchat_performance
{
namespace
{
    constexpr auto k_folderPrefix = "VRChatPerf_";
    constexpr auto k_manifestName = "manifest.json";
    constexpr auto k_separator = " | ";
    constexpr auto k_timeFormat = "yyyy-MM-dd HH:mm:ss.zzz";

    // Containers are created first and the power plan is switched last, once
    // its values are ready. Undoing goes the other way round.
    int phase( const Target& target )
    {
        switch ( target.kind )
        {
        case Kind::PowerScheme:
        case Kind::NvProfile:
        case Kind::JsonFile:
            return 0;
        case Kind::PowerActive:
            return 2;
        default:
            return 1;
        }
    }

    bool isContainer( const Target& target )
    {
        return phase( target ) == 0;
    }

    // A container can only go once nothing recorded inside it is left.
    bool livesIn( const Target& target,
                  const QJsonValue& value,
                  const Target& container )
    {
        switch ( container.kind )
        {
        case Kind::PowerScheme:
            return ( target.kind == Kind::PowerValue
                     && target.path == container.path )
                   || ( target.kind == Kind::PowerActive
                        && value.toString() == container.path );
        case Kind::NvProfile:
            return target.kind == Kind::NvSetting;
        case Kind::JsonFile:
            return target.kind == Kind::JsonKey
                   && target.path == container.path;
        default:
            return false;
        }
    }

    // Undoing these leaves a value that isn't "absent": Windows falls back to
    // the default of the plan, and a file somebody else uses is kept.
    bool absentIsApproximate( const Target& target )
    {
        return target.kind == Kind::PowerValue || target.kind == Kind::JsonFile;
    }

    QString oneLine( QString text )
    {
        return text.replace( '\n', ' ' )
            .replace( '\r', ' ' )
            .replace( QLatin1Char( '|' ), QLatin1Char( '/' ) );
    }
} // namespace

QString LogEntry::toLine() const
{
    return QStringList{ time.toString( k_timeFormat ),
                        action,
                        ok ? "OK" : "FAILED",
                        oneLine( title ),
                        oneLine( target ),
                        oneLine( before ),
                        oneLine( after ),
                        oneLine( message ) }
        .join( k_separator );
}

bool LogEntry::fromLine( const QString& line, LogEntry* out )
{
    const auto parts = line.split( k_separator );
    if ( parts.size() != 8 )
    {
        return false;
    }
    out->time = QDateTime::fromString( parts[0], k_timeFormat );
    out->action = parts[1];
    out->ok = parts[2] == "OK";
    out->title = parts[3];
    out->target = parts[4];
    out->before = parts[5];
    out->after = parts[6];
    out->message = parts[7].trimmed();
    return out->time.isValid();
}

Engine::Engine( Platform& platform, const QString& backupRoot )
    : m_platform( platform ), m_root( backupRoot )
{
}

void Engine::log( LogEntry entry )
{
    entry.time = QDateTime::currentDateTime();
    if ( onLog )
    {
        onLog( entry );
    }
}

QString Engine::lastBackup() const
{
    return m_lastBackup;
}

QString Engine::runningBlocker( const Setting& setting )
{
    for ( const auto& exe : setting.blockedBy )
    {
        if ( m_platform.processRunning( exe ) )
        {
            return exe;
        }
    }
    return {};
}

SettingState Engine::state( const Setting& setting )
{
    SettingState state;
    if ( !setting.notApplicable.isEmpty() )
    {
        state.status = Status::NotApplicable;
        state.message = setting.notApplicable;
        return state;
    }
    QVector<QJsonValue> values;
    bool all = true;
    for ( const auto& wanted : setting.wanted )
    {
        QString error;
        const auto value = m_platform.read( wanted.target, &error );
        if ( value.isUndefined() )
        {
            state.status = Status::Unverified;
            state.message = error;
            return state;
        }
        all = all && sameValue( value, wanted.desired( value ) );
        values.append( value );
    }
    state.status = all ? Status::Applied : Status::NotApplied;
    state.current = setting.describe   ? setting.describe( values )
                    : values.isEmpty() ? QString()
                                       : valueText( values.last() );
    return state;
}

QVector<Engine::Manifest> Engine::loadManifests() const
{
    QVector<Manifest> manifests;
    // The timestamp in the name puts the oldest first
    const auto folders
        = QDir( m_root ).entryList( { QString( k_folderPrefix ) + "*" },
                                    QDir::Dirs | QDir::NoDotAndDotDot,
                                    QDir::Name );
    for ( const auto& folder : folders )
    {
        Manifest manifest;
        manifest.path = m_root + "/" + folder + "/" + k_manifestName;
        bool exists = false;
        QString error;
        if ( !readJsonFile( manifest.path, &manifest.header, &exists, &error )
             || !exists )
        {
            continue;
        }
        const auto entries = manifest.header["entries"].toArray();
        for ( const auto& value : entries )
        {
            const auto object = value.toObject();
            Entry entry;
            if ( Target::fromJson( object["target"].toObject(),
                                   &entry.target ) )
            {
                entry.settingId = object["setting"].toString();
                entry.title = object["title"].toString();
                entry.before = object["before"];
                entry.after = object["after"];
                entry.restored = object["restored"].toBool();
                manifest.entries.append( entry );
            }
        }
        manifests.append( manifest );
    }
    return manifests;
}

bool Engine::saveManifest( const Manifest& manifest, QString* error )
{
    QJsonArray entries;
    for ( const auto& e : manifest.entries )
    {
        entries.append( QJsonObject{ { "setting", e.settingId },
                                     { "title", e.title },
                                     { "target", e.target.toJson() },
                                     { "before", e.before },
                                     { "after", e.after },
                                     { "restored", e.restored } } );
    }
    auto object = manifest.header;
    object["entries"] = entries;
    return writeJsonFile( manifest.path, object, error );
}

Engine::Results Engine::apply( const QVector<Setting>& settings, bool dryRun )
{
    m_lastBackup.clear();
    Results results;
    QVector<Entry> entries;
    const QString action = dryRun ? "simulate" : "apply";

    for ( const auto& setting : settings )
    {
        LogEntry line;
        line.action = action;
        line.title = setting.title;
        if ( !setting.notApplicable.isEmpty() )
        {
            results[setting.id] = Outcome::NotApplicable;
            line.message = PerfText::tr( "Not applicable: %1" )
                               .arg( setting.notApplicable );
            log( line );
            continue;
        }
        QVector<Entry> own;
        bool readable = true;
        for ( const auto& wanted : setting.wanted )
        {
            QString error;
            const auto before = m_platform.read( wanted.target, &error );
            if ( before.isUndefined() )
            {
                // Never write what couldn't be saved first
                results[setting.id] = Outcome::Unverified;
                line.target = wanted.target.text();
                line.ok = false;
                line.message
                    = PerfText::tr( "Not changed, the current value can't be "
                                    "read: %1" )
                          .arg( error );
                log( line );
                readable = false;
                break;
            }
            const auto after = wanted.desired( before );
            if ( !sameValue( before, after ) )
            {
                own.append( { setting.id,
                              setting.title,
                              wanted.target,
                              before,
                              after,
                              false } );
            }
        }
        if ( !readable )
        {
            continue;
        }
        if ( own.isEmpty() )
        {
            results[setting.id] = Outcome::AlreadySet;
            line.message = PerfText::tr( "Already set, nothing to change." );
            log( line );
            continue;
        }
        const auto blocker = runningBlocker( setting );
        if ( !blocker.isEmpty() && !dryRun )
        {
            results[setting.id] = Outcome::Blocked;
            line.ok = false;
            line.message = PerfText::tr( "Not changed because %1 is running. "
                                         "Close SteamVR first." )
                               .arg( blocker );
            log( line );
            continue;
        }
        for ( const auto& entry : own )
        {
            const bool known = std::any_of(
                entries.begin(),
                entries.end(),
                [&]( const Entry& e ) { return e.target == entry.target; } );
            if ( !known )
            {
                entries.append( entry );
            }
        }
        results[setting.id] = Outcome::Applied;
    }

    std::stable_sort( entries.begin(),
                      entries.end(),
                      []( const Entry& a, const Entry& b )
                      { return phase( a.target ) < phase( b.target ); } );

    if ( dryRun )
    {
        for ( const auto& e : entries )
        {
            LogEntry line;
            line.action = action;
            line.title = e.title;
            line.target = e.target.text();
            line.before = valueText( e.before );
            line.after = valueText( e.after );
            line.message = PerfText::tr( "Would be changed." );
            log( line );
        }
        return results;
    }
    if ( entries.isEmpty() )
    {
        return results;
    }

    // ------------------------------------------------------------- backup
    const auto now = QDateTime::currentDateTime();
    auto folder
        = m_root + "/" + k_folderPrefix + now.toString( "yyyyMMdd_HHmmss" );
    for ( int i = 2; QFileInfo::exists( folder ); ++i )
    {
        folder = m_root + "/" + k_folderPrefix
                 + now.toString( "yyyyMMdd_HHmmss" ) + "_"
                 + QString::number( i );
    }
    Manifest manifest;
    manifest.path = folder + "/" + k_manifestName;
    manifest.header
        = { { "format", 1 }, { "created", now.toString( Qt::ISODate ) } };
    manifest.entries = entries;
    QString error;
    LogEntry backupLine;
    backupLine.action = "backup";
    backupLine.title = PerfText::tr( "Backup" );
    backupLine.target = QDir::toNativeSeparators( folder );
    if ( !QDir().mkpath( folder ) || !saveManifest( manifest, &error )
         || ( onBackup && !onBackup( folder, &error ) ) )
    {
        backupLine.ok = false;
        backupLine.message
            = PerfText::tr( "The backup failed, so nothing was changed. %1" )
                  .arg( error );
        log( backupLine );
        QDir( folder ).removeRecursively();
        for ( auto& outcome : results )
        {
            if ( outcome == Outcome::Applied )
            {
                outcome = Outcome::Failed;
            }
        }
        return results;
    }
    backupLine.message = PerfText::tr( "Previous values saved." );
    log( backupLine );
    m_lastBackup = folder;

    // -------------------------------------------------------------- write
    const int total = static_cast<int>( entries.size() );
    int done = 0;
    QMap<int, QString> writeErrors;
    for ( int i = 0; i < total; ++i )
    {
        QString writeError;
        if ( !m_platform.write(
                 entries[i].target, entries[i].after, &writeError ) )
        {
            writeErrors[i] = writeError.isEmpty()
                                 ? PerfText::tr( "The write was refused." )
                                 : writeError;
        }
        if ( onProgress )
        {
            onProgress( ++done, total );
        }
    }

    // ------------------------------------------------------------- verify
    for ( int i = 0; i < total; ++i )
    {
        const auto& e = entries[i];
        LogEntry line;
        line.action = action;
        line.title = e.title;
        line.target = e.target.text();
        line.before = valueText( e.before );
        line.after = valueText( e.after );
        QString readError;
        const auto value = m_platform.read( e.target, &readError );
        line.ok = !writeErrors.contains( i ) && sameValue( value, e.after );
        if ( line.ok )
        {
            line.message = PerfText::tr( "Applied and checked." );
        }
        else
        {
            line.message
                = writeErrors.contains( i ) ? writeErrors[i]
                  : value.isUndefined()
                      ? readError
                      : PerfText::tr( "Written, but reading it back gives "
                                      "%1." )
                            .arg( valueText( value ) );
            // A driver that answers something else isn't pushed any further
            const auto outcome
                = e.target.kind == Kind::NvSetting && !writeErrors.contains( i )
                      ? Outcome::Unverified
                      : Outcome::Failed;
            for ( const auto& setting : settings )
            {
                const bool uses = std::any_of(
                    setting.wanted.begin(),
                    setting.wanted.end(),
                    [&]( const Wanted& w ) { return w.target == e.target; } );
                if ( uses && results[setting.id] == Outcome::Applied )
                {
                    results[setting.id] = outcome;
                }
            }
        }
        log( line );
    }
    return results;
}

QVector<Engine::Entry> Engine::pending( const QVector<Manifest>& manifests,
                                        const QString& settingId )
{
    // Oldest value of every target that was never put back
    QVector<Entry> oldest;
    QVector<Entry> open;
    for ( const auto& manifest : manifests )
    {
        for ( const auto& e : manifest.entries )
        {
            if ( e.restored )
            {
                continue;
            }
            open.append( e );
            const bool selected
                = settingId.isEmpty()
                  || ( e.settingId == settingId && !isContainer( e.target ) );
            const bool known = std::any_of( oldest.begin(),
                                            oldest.end(),
                                            [&]( const Entry& o )
                                            { return o.target == e.target; } );
            if ( selected && !known )
            {
                oldest.append( e );
            }
        }
    }
    if ( !settingId.isEmpty() )
    {
        // Containers nothing else needs any more
        for ( const auto& container : open )
        {
            if ( !isContainer( container.target ) )
            {
                continue;
            }
            const bool known
                = std::any_of( oldest.begin(),
                               oldest.end(),
                               [&]( const Entry& o )
                               { return o.target == container.target; } );
            const bool used = std::any_of(
                open.begin(),
                open.end(),
                [&]( const Entry& e )
                {
                    return livesIn( e.target, e.after, container.target )
                           && !std::any_of( oldest.begin(),
                                            oldest.end(),
                                            [&]( const Entry& o )
                                            { return o.target == e.target; } );
                } );
            if ( !known && !used )
            {
                oldest.append( container );
            }
        }
    }
    std::stable_sort( oldest.begin(),
                      oldest.end(),
                      []( const Entry& a, const Entry& b )
                      { return phase( a.target ) > phase( b.target ); } );
    return oldest;
}

QVector<Target> Engine::restoreTargets( const QString& settingId )
{
    QVector<Target> targets;
    const auto entries = pending( loadManifests(), settingId );
    for ( const auto& e : entries )
    {
        targets.append( e.target );
    }
    return targets;
}

bool Engine::canRestore()
{
    return !pending( loadManifests(), {} ).isEmpty();
}

int Engine::restore( const QString& settingId )
{
    auto manifests = loadManifests();
    const auto entries = pending( manifests, settingId );
    if ( entries.isEmpty() )
    {
        LogEntry line;
        line.action = "restore";
        line.title
            = settingId.isEmpty() ? PerfText::tr( "Restore" ) : settingId;
        line.message = PerfText::tr( "The module changed nothing here, so "
                                     "there is nothing to put back." );
        log( line );
        return 0;
    }
    const bool steamVrRunning = m_platform.processRunning( "vrserver.exe" )
                                || m_platform.processRunning( "vrmonitor.exe" );
    int failures = 0;
    int done = 0;
    for ( const auto& e : entries )
    {
        LogEntry line;
        line.action = "restore";
        line.title = e.title;
        line.target = e.target.text();
        line.after = valueText( e.before );
        QString error;
        const auto current = m_platform.read( e.target, &error );
        line.before = valueText( current );
        if ( sameValue( current, e.before ) )
        {
            line.message = PerfText::tr( "Already back to this value." );
        }
        else if ( steamVrRunning && e.target.path.endsWith( ".vrsettings" ) )
        {
            line.ok = false;
            line.message = PerfText::tr( "Not restored because SteamVR is "
                                         "running. Close it first." );
        }
        else if ( !m_platform.write( e.target, e.before, &error ) )
        {
            line.ok = false;
            line.message = error.isEmpty()
                               ? PerfText::tr( "The write was refused." )
                               : error;
        }
        else
        {
            const auto check = m_platform.read( e.target, &error );
            line.ok
                = sameValue( check, e.before )
                  || ( e.before.isNull() && absentIsApproximate( e.target ) );
            line.message = line.ok ? PerfText::tr( "Restored and checked." )
                                   : PerfText::tr( "Written, but reading it "
                                                   "back gives %1." )
                                         .arg( valueText( check ) );
        }
        log( line );
        if ( line.ok )
        {
            for ( auto& manifest : manifests )
            {
                for ( auto& recorded : manifest.entries )
                {
                    recorded.restored
                        = recorded.restored || recorded.target == e.target;
                }
            }
        }
        else
        {
            ++failures;
        }
        if ( onProgress )
        {
            onProgress( ++done, static_cast<int>( entries.size() ) );
        }
    }
    for ( const auto& manifest : manifests )
    {
        QString error;
        if ( !saveManifest( manifest, &error ) )
        {
            LogEntry line;
            line.action = "restore";
            line.title = PerfText::tr( "Backup" );
            line.target = QDir::toNativeSeparators( manifest.path );
            line.ok = false;
            line.message = error;
            log( line );
        }
    }
    return failures;
}

} // namespace vrchat_performance
