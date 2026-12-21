#include "perf_session.h"
#include "json_file.h"
#include "perf_catalogue.h"
#include "perf_constants.h"
#include "perf_text.h"
#include <QDir>
#include <QElapsedTimer>
#include <QFile>
#include <QThread>
#include <algorithm>

namespace vrchat_performance
{
namespace
{
    constexpr auto k_logName = "VRChatPerformance.log";
    constexpr auto k_backupFolder = "backups";
    constexpr qint64 k_maxLogSize = 1024 * 1024;
} // namespace

Session::Session( const QString& settingsFolder )
    : m_folder( settingsFolder ),
      m_engine( m_platform, settingsFolder + "/" + k_backupFolder )
{
    m_engine.onLog = [this]( const LogEntry& entry ) { log( entry ); };
    m_engine.onProgress = [this]( int done, int total )
    {
        if ( onProgress )
        {
            onProgress( static_cast<double>( done ) / std::max( 1, total ) );
        }
    };
    m_engine.onBackup = [this]( const QString& folder, QString* error )
    {
        QStringList notes;
        const bool ok = exportBackup( m_machine, folder, &notes, error );
        for ( const auto& note : notes )
        {
            LogEntry line;
            line.action = "backup";
            line.title = PerfText::tr( "Backup" );
            line.message = note;
            log( line );
        }
        return ok;
    };
}

QString Session::optionsFile() const
{
    return m_folder + "/" + k_optionsFile;
}

QString Session::logFile() const
{
    return m_folder + "/" + k_logName;
}

QString Session::backupFolder() const
{
    return m_folder + "/" + k_backupFolder;
}

void Session::step( const QString& text )
{
    if ( onStep )
    {
        onStep( text );
    }
}

void Session::log( LogEntry entry )
{
    if ( !entry.time.isValid() )
    {
        entry.time = QDateTime::currentDateTime();
    }
    // A simulation leaves no trace on the disk
    if ( entry.action != "simulate" )
    {
        QFile file( logFile() );
        if ( file.size() > k_maxLogSize )
        {
            QFile::remove( logFile() + ".old" );
            QFile::rename( logFile(), logFile() + ".old" );
        }
        if ( file.open( QIODevice::Append ) )
        {
            file.write( entry.toLine().toUtf8() + "\n" );
        }
    }
    if ( onLog )
    {
        onLog( entry );
    }
}

QVector<LogEntry> Session::recentLog( int count ) const
{
    QVector<LogEntry> entries;
    QFile file( logFile() );
    if ( file.open( QIODevice::ReadOnly ) )
    {
        const auto lines = file.readAll().split( '\n' );
        for ( const auto& line : lines )
        {
            LogEntry entry;
            if ( LogEntry::fromLine( QString::fromUtf8( line ), &entry ) )
            {
                entries.append( entry );
            }
        }
    }
    return entries.mid( std::max<qsizetype>( 0, entries.size() - count ) );
}

bool Session::elevateFor( const QVector<Target>& targets )
{
    if ( m_platform.isElevated()
         || std::none_of( targets.begin(), targets.end(), needsElevation ) )
    {
        return true;
    }
    step( PerfText::tr( "Accept the Windows administrator request on your "
                        "desktop screen. It doesn't show in the headset." ) );
    QString error;
    if ( m_platform.startHelper( &error ) )
    {
        return true;
    }
    LogEntry line;
    line.action = "info";
    line.title = PerfText::tr( "Administrator rights" );
    line.ok = false;
    line.message
        = error + " "
          + PerfText::tr( "Settings that need them were left unchanged." );
    log( line );
    return false;
}

Engine::Results Session::apply( const Request& request )
{
    step( PerfText::tr( "Checking this PC" ) );
    m_machine = detectMachine();
    auto scheme = m_machine.activePlan;
    if ( request.ids.contains( "ultimate-plan" ) && !m_machine.dualCcdX3d )
    {
        scheme = ultimatePlanGuid( m_machine );
    }
    else if ( request.ids.contains( "ryzen-plan" ) && m_machine.ryzenPlan )
    {
        scheme = k_ryzenBalancedPlan;
    }
    QVector<Setting> selected;
    const auto catalogue
        = buildCatalogue( m_machine, request.options, scheme, optionsFile() );
    std::copy_if( catalogue.begin(),
                  catalogue.end(),
                  std::back_inserter( selected ),
                  [&]( const Setting& s )
                  { return request.ids.contains( s.id ); } );

    Engine::Results results;
    if ( !request.dryRun )
    {
        QVector<Target> targets;
        for ( const auto& s : selected )
        {
            if ( m_engine.state( s ).status == Status::NotApplied )
            {
                for ( const auto& w : s.wanted )
                {
                    targets.append( w.target );
                }
            }
        }
        if ( request.restorePoint )
        {
            // Creating one needs the same rights as the power plan
            targets.append( Target{ Kind::PowerActive, {}, {} } );
        }
        if ( !elevateFor( targets ) )
        {
            selected.removeIf(
                [&]( const Setting& s )
                {
                    const bool blocked
                        = std::any_of( s.wanted.begin(),
                                       s.wanted.end(),
                                       []( const Wanted& w )
                                       { return needsElevation( w.target ); } )
                          && m_engine.state( s ).status == Status::NotApplied;
                    if ( blocked )
                    {
                        results[s.id] = Outcome::Failed;
                    }
                    return blocked;
                } );
        }
        else if ( request.restorePoint )
        {
            step( PerfText::tr( "Creating a Windows restore point" ) );
            LogEntry line;
            line.action = "backup";
            line.title = PerfText::tr( "Windows restore point" );
            line.ok = m_platform.createRestorePoint( &line.message );
            if ( line.ok )
            {
                line.message = PerfText::tr( "Created." );
            }
            log( line );
        }
    }
    step( request.dryRun ? PerfText::tr( "Simulating" )
                         : PerfText::tr( "Saving, applying and checking" ) );
    results.insert( m_engine.apply( selected, request.dryRun ) );

    if ( request.clearShaderCache )
    {
        if ( request.dryRun )
        {
            LogEntry line;
            line.action = "simulate";
            line.title = PerfText::tr( "NVIDIA shader cache" );
            line.target = m_machine.dxCacheFolders.join( ", " );
            line.message = PerfText::tr( "%1 MB would be deleted." )
                               .arg( qRound( m_machine.dxCacheMb ) );
            log( line );
        }
        else
        {
            clearCache();
        }
    }
    m_platform.stopHelper();
    return results;
}

void Session::clearCache()
{
    step( PerfText::tr( "Clearing the shader cache" ) );
    if ( m_machine.dxCacheFolders.isEmpty() )
    {
        m_machine = detectMachine();
    }
    const auto result
        = vrchat_performance::clearShaderCache( m_machine.dxCacheFolders );
    LogEntry line;
    line.action = "apply";
    line.title = PerfText::tr( "NVIDIA shader cache" );
    line.target = m_machine.dxCacheFolders.join( ", " );
    line.message
        = PerfText::tr( "%1 MB deleted, %2 files in use were kept. The next "
                        "start of each game compiles its shaders again." )
              .arg( qRound( result.freedMb ) )
              .arg( result.skipped );
    log( line );
}

int Session::restore( const QString& id )
{
    step( PerfText::tr( "Putting the previous values back" ) );
    elevateFor( m_engine.restoreTargets( id ) );
    step( PerfText::tr( "Putting the previous values back" ) );
    const int failures = m_engine.restore( id );
    m_platform.stopHelper();
    return failures;
}

Session::Snapshot Session::snapshot( const Options& options,
                                     bool fullDetection )
{
    if ( fullDetection || !m_machine.windows )
    {
        m_machine = detectMachine();
    }
    else
    {
        QString error;
        const auto plan
            = m_platform.read( { Kind::PowerActive, {}, {} }, &error )
                  .toString();
        if ( plan != m_machine.activePlan )
        {
            m_machine = detectMachine();
        }
        m_machine.steamVrRunning
            = m_platform.processRunning( k_steamVrServer )
              || m_platform.processRunning( k_steamVrMonitor );
    }
    Snapshot result;
    result.machine = m_machine;
    result.catalogue = buildCatalogue(
        m_machine, options, m_machine.activePlan, optionsFile() );
    for ( const auto& s : result.catalogue )
    {
        result.states[s.id] = m_engine.state( s );
        result.states[s.id].restorable
            = !m_engine.restoreTargets( s.id ).isEmpty();
    }
    result.canRestore = m_engine.canRestore();
    QString error;
    result.highPriority
        = m_platform
              .read( { Kind::JsonKey, optionsFile(), k_optionPriority },
                     &error )
              .toBool();
    return result;
}

int runSteamVrJob( const QString& job, const QString& settingsFolder )
{
    constexpr int k_waitMs = 600000;
    SystemPlatform platform;
    const auto running = [&]()
    {
        return platform.processRunning( k_steamVrServer )
               || platform.processRunning( k_steamVrMonitor );
    };
    Session session( settingsFolder );
    QElapsedTimer timer;
    timer.start();
    while ( running() )
    {
        if ( timer.elapsed() > k_waitMs )
        {
            LogEntry line;
            line.action = "info";
            line.title = "SteamVR";
            line.ok = false;
            line.message = PerfText::tr( "SteamVR was still open after ten "
                                         "minutes, so its settings were left "
                                         "unchanged." );
            session.log( line );
            return 1;
        }
        QThread::msleep( 1000 );
    }
    // SteamVR saves its own settings while it closes
    QThread::msleep( 2000 );

    const auto argument = job.section( ':', 1 );
    if ( job.startsWith( "restore:" ) )
    {
        return session.restore( argument ) == 0 ? 0 : 1;
    }
    Session::Request request;
    request.ids = argument.split( ',', Qt::SkipEmptyParts );
    request.options = loadOptions( session.optionsFile() );
    session.apply( request );
    return 0;
}

Options loadOptions( const QString& file )
{
    QJsonObject object;
    bool exists = false;
    QString error;
    readJsonFile( file, &object, &exists, &error );
    Options options;
    options.cacheSizeGb = std::clamp(
        object["cacheSizeGb"].toInt( options.cacheSizeGb ), 30, 2000 );
    options.cacheExpiryDays = std::clamp(
        object["cacheExpiryDays"].toInt( options.cacheExpiryDays ), 30, 365 );
    options.renderScalePercent = std::clamp(
        object["renderScalePercent"].toInt( options.renderScalePercent ),
        50,
        200 );
    return options;
}

bool saveOption( const QString& file,
                 const QString& name,
                 const QJsonValue& value )
{
    QString error;
    return writeJsonTarget( { Kind::JsonKey, file, name }, value, &error );
}

} // namespace vrchat_performance
