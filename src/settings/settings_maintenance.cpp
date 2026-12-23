#include <QDateTime>
#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QRegularExpression>
#include <QSaveFile>
#include <QSettings>
#include <QtLogging>
#include <QtDebug>
#include <algorithm>
#include "settings.h"
#include "internal/settings_internal.h"

namespace settings
{
namespace
{
    constexpr auto k_backupFolder = "backups";
    constexpr auto k_pendingFile = "pending_maintenance.json";
    constexpr auto k_backupPrefix = "settings-";
    constexpr auto k_backupSuffix = ".ini";
    constexpr auto k_beforeChangeTag = "-before-";
    constexpr std::size_t k_maxBeforeChangeBackups = 10;
    bool g_recoveredFromCorruption = false;
    std::string g_unreadableSettingsCopy;

    QString settingsDir()
    {
        return QFileInfo( getQSettings().fileName() ).absolutePath();
    }

    QString pendingPath()
    {
        return settingsDir() + "/" + k_pendingFile;
    }

    QString sanitizeReason( const std::string& reason )
    {
        QString r = QString::fromStdString( reason ).toLower();
        r.replace( QRegularExpression( "[^a-z0-9]+" ), "-" );
        r = r.left( 24 );
        while ( r.endsWith( '-' ) )
        {
            r.chop( 1 );
        }
        return r.isEmpty() ? QStringLiteral( "manual" ) : r;
    }

    bool isBackupName( const QString& name )
    {
        return name.startsWith( k_backupPrefix )
               && name.endsWith( k_backupSuffix ) && !name.contains( '/' )
               && !name.contains( '\\' ) && !name.contains( ".." );
    }

    void copyAllKeys( QSettings& from, QSettings& to )
    {
        to.clear();
        const auto keys = from.allKeys();
        for ( const auto& key : keys )
        {
            to.setValue( key, from.value( key ) );
        }
    }

    // A backup is usable when Qt parses it and it holds at least one key.
    bool backupIsReadable( const QString& path )
    {
        QSettings b( path, QSettings::IniFormat );
        return b.status() == QSettings::NoError && !b.allKeys().isEmpty();
    }

    QJsonObject readPending()
    {
        QFile f( pendingPath() );
        if ( !f.exists() || !f.open( QIODevice::ReadOnly ) )
        {
            return {};
        }
        const auto doc = QJsonDocument::fromJson( f.readAll() );
        return doc.isObject() ? doc.object() : QJsonObject{};
    }

    bool writePending( const QJsonObject& obj )
    {
        if ( obj.isEmpty() )
        {
            QFile::remove( pendingPath() );
            return true;
        }
        QSaveFile f( pendingPath() );
        if ( !f.open( QIODevice::WriteOnly ) )
        {
            qWarning() << "Could not stage settings maintenance:"
                       << f.errorString();
            return false;
        }
        f.write( QJsonDocument( obj ).toJson() );
        return f.commit();
    }

    std::vector<BackupInfo> sortedBackups()
    {
        std::vector<BackupInfo> out;
        QDir dir( QString::fromStdString( backupDirectory() ) );
        const auto entries = dir.entryInfoList(
            { QString( k_backupPrefix ) + "*" + k_backupSuffix },
            QDir::Files,
            QDir::Time );
        for ( const auto& e : entries )
        {
            BackupInfo b;
            b.fileName = e.fileName().toStdString();
            b.fullPath = e.absoluteFilePath().toStdString();
            b.sizeBytes = e.size();
            b.modifiedMsecsSinceEpoch = e.lastModified().toMSecsSinceEpoch();
            out.push_back( b );
        }
        // Newest first.
        std::sort(
            out.begin(),
            out.end(),
            []( const BackupInfo& a, const BackupInfo& b )
            { return a.modifiedMsecsSinceEpoch > b.modifiedMsecsSinceEpoch; } );
        return out;
    }

    // Keeps the newest maxCount backups whose name contains tag. Manual ones
    // are the user's to keep, and one staged for a restore is still needed.
    void rotateBackups( const char* const tag, std::size_t maxCount )
    {
        const auto staged
            = readPending().value( "restore" ).toString().toStdString();
        std::size_t count = 0;
        for ( const auto& b : sortedBackups() )
        {
            if ( b.fileName.find( tag ) == std::string::npos )
            {
                continue;
            }
            if ( ++count > maxCount && b.fileName != staged )
            {
                deleteBackup( b.fileName );
            }
        }
    }
} // namespace

// Called once, before the settings controller reads any value.
bool applyPendingOperations()
{
    auto& s = getQSettings();
    // Writes go to a temporary file that replaces the original only once it
    // is complete, so a crash or power loss can't leave a half written file.
    s.setAtomicSyncRequired( true );

    // Recovery: an unreadable or truncated settings file is replaced by the
    // newest readable backup.
    // QSettings parses lazily, reading the keys forces the parse so that
    // status() reflects the file on disk.
    [[maybe_unused]] const auto keyCount = s.allKeys().size();
    const QFileInfo settingsFile( s.fileName() );
    const bool corrupted
        = s.status() == QSettings::FormatError
          || ( settingsFile.exists() && settingsFile.size() == 0 );
    if ( corrupted )
    {
        qCritical() << "Settings file is unreadable:" << s.fileName();
        // Everything below overwrites it, so keep what the user had.
        QString copy;
        if ( settingsFile.size() > 0 )
        {
            copy = s.fileName() + ".broken";
            QFile::remove( copy );
            if ( QFile::copy( s.fileName(), copy ) )
            {
                qCritical() << "Kept a copy as" << copy;
            }
            else
            {
                qCritical() << "Could not keep a copy as" << copy;
                copy.clear();
            }
        }
        for ( const auto& b : sortedBackups() )
        {
            const auto path = QString::fromStdString( b.fullPath );
            if ( backupIsReadable( path ) )
            {
                QSettings backup( path, QSettings::IniFormat );
                copyAllKeys( backup, s );
                s.sync();
                g_recoveredFromCorruption = true;
                qCritical() << "Settings recovered from backup" << path;
                break;
            }
        }
        if ( !g_recoveredFromCorruption )
        {
            g_unreadableSettingsCopy = copy.toStdString();
        }
    }

    const auto pending = readPending();
    if ( pending.isEmpty() )
    {
        return true;
    }

    const auto restore = pending.value( "restore" ).toString();
    if ( !restore.isEmpty() && isBackupName( restore ) )
    {
        const auto path
            = QString::fromStdString( backupDirectory() ) + "/" + restore;
        if ( backupIsReadable( path ) )
        {
            QSettings backup( path, QSettings::IniFormat );
            copyAllKeys( backup, s );
            qInfo() << "Restored settings from backup" << restore;
        }
        else
        {
            qCritical() << "Staged backup is missing or unreadable:" << path;
        }
    }

    const auto validGroups = resettableGroups();
    for ( const auto& g : pending.value( "reset" ).toArray() )
    {
        const auto group = g.toString().toStdString();
        if ( std::find( validGroups.begin(), validGroups.end(), group )
             != validGroups.end() )
        {
            s.remove( QString::fromStdString( group ) );
            qInfo() << "Reset settings group" << group;
        }
    }
    s.sync();
    QFile::remove( pendingPath() );
    return true;
}

std::string backupDirectory()
{
    return ( settingsDir() + "/" + k_backupFolder ).toStdString();
}

std::string createBackup( const std::string& reason )
{
    // Make sure the file on disk reflects the current values.
    saveAllSettings();
    auto& s = getQSettings();
    // A file that was unreadable at startup keeps the status at FormatError for
    // the whole session, so look at the file that was just written instead.
    if ( s.status() == QSettings::AccessError
         || !backupIsReadable( s.fileName() ) )
    {
        qWarning() << "Settings not written, backup skipped.";
        return {};
    }
    const auto dirPath = QString::fromStdString( backupDirectory() );
    if ( !QDir().mkpath( dirPath ) )
    {
        qWarning() << "Could not create backup folder" << dirPath;
        return {};
    }
    const auto name
        = QString( k_backupPrefix )
          + QDateTime::currentDateTime().toString( "yyyyMMdd-HHmmss" ) + "-"
          + sanitizeReason( reason ) + k_backupSuffix;
    const auto target = dirPath + "/" + name;
    const auto temp = target + ".tmp";
    QFile::remove( temp );
    if ( !QFile::copy( s.fileName(), temp ) )
    {
        qWarning() << "Backup copy failed for" << s.fileName();
        return {};
    }
    QFile::remove( target );
    if ( !QFile::rename( temp, target ) )
    {
        QFile::remove( temp );
        qWarning() << "Backup rename failed for" << target;
        return {};
    }
    qInfo() << "Settings backup created:" << name;
    if ( name.contains( k_beforeChangeTag ) )
    {
        rotateBackups( k_beforeChangeTag, k_maxBeforeChangeBackups );
    }
    return name.toStdString();
}

std::vector<BackupInfo> listBackups()
{
    return sortedBackups();
}

bool deleteBackup( const std::string& fileName )
{
    const auto name = QString::fromStdString( fileName );
    if ( !isBackupName( name ) )
    {
        return false;
    }
    return QFile::remove( QString::fromStdString( backupDirectory() ) + "/"
                          + name );
}

void pruneBackups( std::size_t maxCount )
{
    rotateBackups( "-auto", maxCount );
}

void autoBackupIfDue( int maxAgeHours, std::size_t maxCount )
{
    const auto now = QDateTime::currentMSecsSinceEpoch();
    for ( const auto& b : sortedBackups() )
    {
        if ( b.fileName.find( "-auto" ) != std::string::npos )
        {
            if ( now - b.modifiedMsecsSinceEpoch
                 < static_cast<long long>( maxAgeHours ) * 3600LL * 1000LL )
            {
                return;
            }
            break;
        }
    }
    createBackup( "auto" );
    pruneBackups( maxCount );
}

bool stageRestore( const std::string& backupFileName )
{
    const auto name = QString::fromStdString( backupFileName );
    const auto path = QString::fromStdString( backupDirectory() ) + "/" + name;
    if ( !isBackupName( name ) || !backupIsReadable( path ) )
    {
        qWarning() << "Refusing to stage unreadable backup" << name;
        return false;
    }
    auto pending = readPending();
    pending["restore"] = name;
    // A restore replaces everything, earlier resets are meaningless.
    pending.remove( "reset" );
    return writePending( pending );
}

bool stageCategoryReset( const std::string& qtGroupName )
{
    const auto groups = resettableGroups();
    if ( std::find( groups.begin(), groups.end(), qtGroupName )
         == groups.end() )
    {
        return false;
    }
    auto pending = readPending();
    auto resets = pending.value( "reset" ).toArray();
    const auto g = QString::fromStdString( qtGroupName );
    if ( !resets.contains( g ) )
    {
        resets.append( g );
    }
    pending["reset"] = resets;
    return writePending( pending );
}

void cancelPendingOperations()
{
    writePending( {} );
}

bool hasPendingOperations()
{
    return !readPending().isEmpty();
}

std::string pendingOperationsSummary()
{
    const auto pending = readPending();
    QStringList parts;
    const auto restore = pending.value( "restore" ).toString();
    if ( !restore.isEmpty() )
    {
        parts << QString( "restore %1" ).arg( restore );
    }
    for ( const auto& g : pending.value( "reset" ).toArray() )
    {
        parts << QString( "reset %1" ).arg( g.toString() );
    }
    return parts.join( ", " ).toStdString();
}

bool recoveredFromCorruption()
{
    return g_recoveredFromCorruption;
}

std::string unreadableSettingsCopy()
{
    return g_unreadableSettingsCopy;
}

std::vector<std::string> resettableGroups()
{
    std::vector<std::string> groups;
    for ( auto c : { SettingCategory::Interface,
                     SettingCategory::Playspace,
                     SettingCategory::Rotation,
                     SettingCategory::Chaperone,
                     SettingCategory::Audio,
                     SettingCategory::Video,
                     SettingCategory::Utility,
                     SettingCategory::KeyboardShortcut,
                     SettingCategory::SteamVR,
                     SettingCategory::Application } )
    {
        groups.push_back( getQtCategoryName( c ) );
    }
    return groups;
}

} // namespace settings
