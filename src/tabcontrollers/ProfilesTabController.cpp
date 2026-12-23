#include "ProfilesTabController.h"
#include <QDateTime>
#include <QDesktopServices>
#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QJsonArray>
#include <QJsonDocument>
#include <QRegularExpression>
#include <QSaveFile>
#include <QStandardPaths>
#include <QUrl>
#include <QUuid>
#include <QtLogging>
#include <QtDebug>
#include <algorithm>
#include <cmath>
#include "../overlaycontroller.h"
#include "../settings/settings.h"

// application namespace
namespace advsettings
{
namespace
{
    constexpr auto k_storageFile = "global_profiles.json";
} // namespace

void ProfilesTabController::initStage2( OverlayController* parent,
                                        bool safeMode )
{
    m_parent = parent;
    load();
    refreshImportableFiles();
    Q_UNUSED( safeMode );
}

QString ProfilesTabController::storagePath() const
{
    return QFileInfo( QString::fromStdString(
                          settings::initializeAndGetSettingsPath() ) )
               .absolutePath()
           + "/" + k_storageFile;
}

void ProfilesTabController::load()
{
    m_userProfiles = {};
    m_storageUnreadable = false;
    QFile f( storagePath() );
    if ( !f.exists() )
    {
        return;
    }
    if ( !f.open( QIODevice::ReadOnly ) )
    {
        qWarning() << "Could not read global profiles:" << f.errorString();
        m_storageUnreadable = true;
        return;
    }
    QJsonParseError err{};
    const auto doc = QJsonDocument::fromJson( f.readAll(), &err );
    if ( err.error != QJsonParseError::NoError || !doc.isObject() )
    {
        // Keep the unreadable file for inspection instead of overwriting it.
        const auto broken = storagePath() + ".broken";
        QFile::remove( broken );
        f.close();
        m_storageUnreadable = !QFile::copy( storagePath(), broken );
        qCritical() << "Global profiles file is corrupted, kept a copy as"
                    << broken << err.errorString();
        return;
    }
    for ( const auto& v : doc.object().value( "profiles" ).toArray() )
    {
        auto p = sanitizeProfile( v.toObject() );
        p["builtin"] = false;
        if ( p["id"].toString().isEmpty() || p["name"].toString().isEmpty() )
        {
            continue;
        }
        m_userProfiles.append( p );
    }
}

bool ProfilesTabController::save()
{
    if ( m_storageUnreadable )
    {
        // Saving now would replace profiles that were never loaded.
        qWarning()
            << "Global profiles were not read, refusing to replace them.";
        emit notify( tr( "Profiles could not be saved." ), 3 );
        return false;
    }
    QSaveFile f( storagePath() );
    if ( !f.open( QIODevice::WriteOnly ) )
    {
        qWarning() << "Could not save global profiles:" << f.errorString();
        emit notify( tr( "Profiles could not be saved." ), 3 );
        return false;
    }
    const QJsonObject root{ { "version", profile_rules::k_formatVersion },
                            { "profiles", m_userProfiles } };
    f.write( QJsonDocument( root ).toJson( QJsonDocument::Indented ) );
    if ( !f.commit() )
    {
        qWarning() << "Could not save global profiles:" << f.errorString();
        emit notify( tr( "Profiles could not be saved." ), 3 );
        return false;
    }
    return true;
}

QObject* ProfilesTabController::controllerByName( const QString& name ) const
{
    if ( !m_parent )
    {
        return nullptr;
    }
    if ( name == QLatin1String( "video" ) )
    {
        return &m_parent->m_videoTabController;
    }
    if ( name == QLatin1String( "theme" ) )
    {
        return &m_parent->m_themeController;
    }
    if ( name == QLatin1String( "chaperone" ) )
    {
        return &m_parent->m_chaperoneTabController;
    }
    if ( name == QLatin1String( "moveCenter" ) )
    {
        return &m_parent->m_moveCenterTabController;
    }
    return nullptr;
}

QVariantList ProfilesTabController::sections() const
{
    return {
        QVariantMap{ { "id", "performance" }, { "name", tr( "Rendering" ) } },
        QVariantMap{ { "id", "display" }, { "name", tr( "Refresh rate" ) } },
        QVariantMap{ { "id", "interface" }, { "name", tr( "Appearance" ) } },
        QVariantMap{ { "id", "chaperone" }, { "name", tr( "Chaperone" ) } },
        QVariantMap{ { "id", "playspace" }, { "name", tr( "Locomotion" ) } },
        QVariantMap{ { "id", "links" },
                     { "name", tr( "Linked tab profiles" ) } },
    };
}

QJsonObject
    ProfilesTabController::captureSections( const QStringList& sections ) const
{
    QJsonObject settingsObj;
    for ( const auto& f : profileFields() )
    {
        if ( !sections.contains( f.section ) )
        {
            continue;
        }
        auto* obj = controllerByName( f.controller );
        if ( !obj )
        {
            continue;
        }
        const auto v = sanitizeProfileValue( f, obj->property( f.property ) );
        if ( !v.isValid() )
        {
            continue;
        }
        auto section = settingsObj.value( f.section ).toObject();
        section[f.key] = QJsonValue::fromVariant( v );
        settingsObj[f.section] = section;
    }
    if ( sections.contains( "display" ) && m_parent
         && m_parent->m_performanceTabController.refreshRateSelectable() )
    {
        settingsObj["display"] = QJsonObject{
            { "refreshRate",
              m_parent->m_performanceTabController.refreshRate() }
        };
    }
    return settingsObj;
}

QVariantList ProfilesTabController::profiles() const
{
    QVariantList out;
    for ( const auto& v : builtinProfiles() )
    {
        out << v.toObject().toVariantMap();
    }
    for ( const auto& v : m_userProfiles )
    {
        out << v.toObject().toVariantMap();
    }
    return out;
}

QString ProfilesTabController::activeProfileId() const
{
    return QString::fromStdString( settings::getSetting(
        settings::StringSetting::PROFILES_activeProfile ) );
}

int ProfilesTabController::findIndex( const QString& id ) const
{
    for ( int i = 0; i < m_userProfiles.size(); ++i )
    {
        if ( m_userProfiles[i].toObject().value( "id" ).toString() == id )
        {
            return i;
        }
    }
    return -1;
}

QString ProfilesTabController::uniqueId( const QString& base ) const
{
    Q_UNUSED( base );
    return QStringLiteral( "user-" )
           + QUuid::createUuid().toString( QUuid::Id128 ).left( 12 );
}

QString ProfilesTabController::createProfile( QString name,
                                              QString description,
                                              QString category,
                                              QStringList sections )
{
    name = cleanProfileText( name, profile_rules::k_maxNameLength );
    if ( name.isEmpty() )
    {
        emit notify( tr( "Give the profile a name." ), 2 );
        return {};
    }
    if ( sections.isEmpty() )
    {
        emit notify( tr( "Choose at least one section to save." ), 2 );
        return {};
    }
    QJsonObject p{ { "id", uniqueId( name ) },
                   { "name", name },
                   { "description", description },
                   { "category", category },
                   { "builtin", false },
                   { "modified",
                     QDateTime::currentDateTime().toString( Qt::ISODate ) },
                   { "settings", captureSections( sections ) } };
    if ( sections.contains( "links" ) && m_parent )
    {
        // The links section records which existing tab profiles to apply,
        // none are selected by default.
        auto s = p["settings"].toObject();
        s["links"] = QJsonObject{};
        p["settings"] = s;
    }
    p = sanitizeProfile( p );
    m_userProfiles.append( p );
    if ( !save() )
    {
        m_userProfiles.removeLast();
        return {};
    }
    emit profilesChanged();
    emit notify( tr( "Profile \"%1\" created" ).arg( name ), 1 );
    return p["id"].toString();
}

bool ProfilesTabController::updateProfileFromCurrent( QString id,
                                                      QStringList sections )
{
    const int i = findIndex( id );
    if ( i < 0 || sections.isEmpty() )
    {
        return false;
    }
    auto p = m_userProfiles[i].toObject();
    const auto old = p;
    auto captured = captureSections( sections );
    // Keep the links the user chose.
    const auto links = p["settings"].toObject().value( "links" );
    if ( !links.isUndefined() )
    {
        captured["links"] = links;
    }
    p["settings"] = captured;
    p["modified"] = QDateTime::currentDateTime().toString( Qt::ISODate );
    m_userProfiles[i] = sanitizeProfile( p );
    if ( !save() )
    {
        m_userProfiles[i] = old;
        return false;
    }
    emit profilesChanged();
    emit notify( tr( "Profile updated from the current settings" ), 1 );
    return true;
}

bool ProfilesTabController::renameProfile( QString id,
                                           QString name,
                                           QString description )
{
    const int i = findIndex( id );
    name = cleanProfileText( name, profile_rules::k_maxNameLength );
    if ( i < 0 || name.isEmpty() )
    {
        return false;
    }
    auto p = m_userProfiles[i].toObject();
    const auto old = p;
    p["name"] = name;
    p["description"] = cleanProfileText(
        description, profile_rules::k_maxDescriptionLength );
    p["modified"] = QDateTime::currentDateTime().toString( Qt::ISODate );
    m_userProfiles[i] = p;
    if ( !save() )
    {
        m_userProfiles[i] = old;
        return false;
    }
    emit profilesChanged();
    return true;
}

QString ProfilesTabController::duplicateProfile( QString id )
{
    QJsonObject source;
    for ( const auto& v : builtinProfiles() )
    {
        if ( v.toObject().value( "id" ).toString() == id )
        {
            source = v.toObject();
        }
    }
    const int i = findIndex( id );
    if ( i >= 0 )
    {
        source = m_userProfiles[i].toObject();
    }
    if ( source.isEmpty() )
    {
        return {};
    }
    source["id"] = uniqueId( id );
    source["name"]
        = cleanProfileText( tr( "%1 (copy)" ).arg( source["name"].toString() ),
                            profile_rules::k_maxNameLength );
    source["builtin"] = false;
    source["modified"] = QDateTime::currentDateTime().toString( Qt::ISODate );
    m_userProfiles.append( sanitizeProfile( source ) );
    if ( !save() )
    {
        m_userProfiles.removeLast();
        return {};
    }
    emit profilesChanged();
    emit notify( tr( "Profile duplicated" ), 1 );
    return source["id"].toString();
}

bool ProfilesTabController::deleteProfile( QString id )
{
    const int i = findIndex( id );
    if ( i < 0 )
    {
        return false;
    }
    const auto removed = m_userProfiles[i];
    m_userProfiles.removeAt( i );
    if ( !save() )
    {
        m_userProfiles.insert( i, removed );
        return false;
    }
    if ( activeProfileId() == id )
    {
        settings::setSetting( settings::StringSetting::PROFILES_activeProfile,
                              std::string() );
        emit activeProfileChanged();
    }
    emit profilesChanged();
    emit notify( tr( "Profile deleted" ), 0 );
    return true;
}

QVariantMap ProfilesTabController::profileDetails( QString id ) const
{
    for ( const auto& v : profiles() )
    {
        if ( v.toMap().value( "id" ).toString() == id )
        {
            return v.toMap();
        }
    }
    return {};
}

bool ProfilesTabController::setProfileLink( QString id,
                                            QString key,
                                            QString name )
{
    const int i = findIndex( id );
    if ( i < 0
         || !QStringList{ "videoProfile", "chaperoneProfile", "audioProfile" }
                 .contains( key ) )
    {
        return false;
    }
    auto p = m_userProfiles[i].toObject();
    const auto old = p;
    auto s = p["settings"].toObject();
    auto links = s["links"].toObject();
    name = cleanProfileText( name, 64 );
    if ( name.isEmpty() )
    {
        links.remove( key );
    }
    else
    {
        links[key] = name;
    }
    s["links"] = links;
    p["settings"] = s;
    p["modified"] = QDateTime::currentDateTime().toString( Qt::ISODate );
    m_userProfiles[i] = sanitizeProfile( p );
    if ( !save() )
    {
        m_userProfiles[i] = old;
        return false;
    }
    emit profilesChanged();
    return true;
}

int ProfilesTabController::applyProfile( QString id )
{
    const auto details = profileDetails( id );
    if ( details.isEmpty() || !m_parent )
    {
        emit notify( tr( "Profile not found." ), 3 );
        return -1;
    }
    // Every apply can be undone from Diagnostics > Backups.
    settings::createBackup( "before-profile" );

    const auto profile
        = sanitizeProfile( QJsonObject::fromVariantMap( details ) );
    const auto settingsObj = profile["settings"].toObject();
    int applied = 0;
    int skipped = 0;

    // Override before the value, SteamVR ignores the scale without it.
    for ( const auto& f : profileFields() )
    {
        const auto section = settingsObj.value( f.section ).toObject();
        if ( !section.contains( f.key ) )
        {
            continue;
        }
        auto* obj = controllerByName( f.controller );
        if ( !obj )
        {
            ++skipped;
            continue;
        }
        const auto v = section.value( f.key ).toVariant();
        if ( obj->setProperty( f.property, v ) )
        {
            ++applied;
        }
        else
        {
            ++skipped;
            qWarning() << "Profile value not applied:" << f.controller << "."
                       << f.property;
        }
    }

    auto& perf = m_parent->m_performanceTabController;
    const auto display = settingsObj.value( "display" ).toObject();
    if ( display.contains( "refreshRate" ) )
    {
        // Applied only when the headset really offers a selection.
        if ( perf.refreshRateSelectable() )
        {
            const auto rates = perf.availableRefreshRates();
            double target = 0.0;
            if ( display.value( "refreshRate" ).isString() )
            {
                target = rates.isEmpty() ? 0.0 : rates.last().toDouble();
            }
            else
            {
                // Nearest offered rate.
                const double wanted = display.value( "refreshRate" ).toDouble();
                double best = 1e9;
                for ( const auto& r : rates )
                {
                    if ( std::abs( r.toDouble() - wanted ) < best )
                    {
                        best = std::abs( r.toDouble() - wanted );
                        target = r.toDouble();
                    }
                }
            }
            if ( target > 0.0 && perf.setPreferredRefreshRate( target ) )
            {
                ++applied;
            }
            else
            {
                ++skipped;
            }
        }
        else
        {
            ++skipped;
        }
    }

    const auto links = settingsObj.value( "links" ).toObject();
    auto applyLinked
        = [&]( const QString& key, auto countFn, auto nameFn, auto applyFn )
    {
        const auto wanted = links.value( key ).toString();
        if ( wanted.isEmpty() )
        {
            return;
        }
        const unsigned count = static_cast<unsigned>( countFn() );
        for ( unsigned i = 0; i < count; ++i )
        {
            if ( nameFn( i ) == wanted )
            {
                applyFn( i );
                ++applied;
                return;
            }
        }
        ++skipped;
        qWarning() << "Linked profile not found:" << key << wanted;
    };
    auto& video = m_parent->m_videoTabController;
    auto& chap = m_parent->m_chaperoneTabController;
    auto& audio = m_parent->m_audioTabController;
    applyLinked(
        "videoProfile",
        [&] { return video.getVideoProfileCount(); },
        [&]( unsigned i ) { return video.getVideoProfileName( i ); },
        [&]( unsigned i ) { video.applyVideoProfile( i ); } );
    applyLinked(
        "chaperoneProfile",
        [&] { return chap.getChaperoneProfileCount(); },
        [&]( unsigned i ) { return chap.getChaperoneProfileName( i ); },
        [&]( unsigned i ) { chap.applyChaperoneProfile( i ); } );
    applyLinked(
        "audioProfile",
        [&] { return audio.getAudioProfileCount(); },
        [&]( unsigned i ) { return audio.getAudioProfileName( i ); },
        [&]( unsigned i ) { audio.applyAudioProfile( i ); } );

    settings::setSetting( settings::StringSetting::PROFILES_activeProfile,
                          id.toStdString() );
    settings::saveChangedSettings();
    emit activeProfileChanged();
    qInfo() << "Global profile applied:" << id << "applied" << applied
            << "skipped" << skipped;
    if ( skipped > 0 )
    {
        emit notify( tr( "\"%1\" applied, %2 setting(s) not supported here "
                         "were skipped" )
                         .arg( profile["name"].toString() )
                         .arg( skipped ),
                     2 );
    }
    else
    {
        emit notify( tr( "\"%1\" applied" ).arg( profile["name"].toString() ),
                     1 );
    }
    return applied;
}

QString ProfilesTabController::exchangeFolder() const
{
    return QStandardPaths::writableLocation( QStandardPaths::DocumentsLocation )
           + "/OVR Advanced Settings/Profiles";
}

QString ProfilesTabController::exportProfile( QString id )
{
    const auto details = profileDetails( id );
    if ( details.isEmpty() )
    {
        return {};
    }
    auto p = sanitizeProfile( QJsonObject::fromVariantMap( details ) );
    p.remove( "builtin" );
    if ( !QDir().mkpath( exchangeFolder() ) )
    {
        emit notify( tr( "Could not create %1" ).arg( exchangeFolder() ), 3 );
        return {};
    }
    const auto path = exchangeFolder() + "/"
                      + profileExportFileName( exchangeFolder(),
                                               p["name"].toString(),
                                               p["id"].toString() );
    QSaveFile f( path );
    if ( !f.open( QIODevice::WriteOnly ) )
    {
        emit notify( tr( "Export failed: %1" ).arg( f.errorString() ), 3 );
        return {};
    }
    f.write( QJsonDocument( p ).toJson( QJsonDocument::Indented ) );
    if ( !f.commit() )
    {
        emit notify( tr( "Export failed: %1" ).arg( f.errorString() ), 3 );
        return {};
    }
    refreshImportableFiles();
    emit notify( tr( "Exported to Documents/OVR Advanced Settings/Profiles" ),
                 1 );
    return path;
}

void ProfilesTabController::refreshImportableFiles()
{
    QVariantList list;
    QDir dir( exchangeFolder() );
    const auto entries = dir.entryInfoList(
        { QString( "*" ) + profile_rules::k_exchangeSuffix },
        QDir::Files,
        QDir::Time );
    for ( const auto& e : entries )
    {
        list << QVariantMap{
            { "fileName", e.fileName() },
            { "name",
              e.fileName().chopped( static_cast<int>(
                  strlen( profile_rules::k_exchangeSuffix ) ) ) },
            { "date", e.lastModified().toString( "yyyy-MM-dd HH:mm" ) },
        };
    }
    m_importable = list;
    emit importableFilesChanged();
}

bool ProfilesTabController::importProfile( QString fileName )
{
    if ( fileName.contains( '/' ) || fileName.contains( '\\' )
         || fileName.contains( ".." )
         || !fileName.endsWith( profile_rules::k_exchangeSuffix ) )
    {
        return false;
    }
    QFile f( exchangeFolder() + "/" + fileName );
    // Profiles are small, anything large isn't one.
    if ( !f.open( QIODevice::ReadOnly ) || f.size() > 256 * 1024 )
    {
        emit notify( tr( "Could not read %1" ).arg( fileName ), 3 );
        return false;
    }
    QJsonParseError err{};
    const auto doc = QJsonDocument::fromJson( f.readAll(), &err );
    if ( err.error != QJsonParseError::NoError || !doc.isObject() )
    {
        emit notify( tr( "%1 is not a valid profile" ).arg( fileName ), 3 );
        return false;
    }
    auto p = sanitizeProfile( doc.object() );
    if ( p["name"].toString().isEmpty() )
    {
        emit notify( tr( "%1 is not a valid profile" ).arg( fileName ), 3 );
        return false;
    }
    p["id"] = uniqueId( p["name"].toString() );
    p["builtin"] = false;
    p["modified"] = QDateTime::currentDateTime().toString( Qt::ISODate );
    m_userProfiles.append( p );
    if ( !save() )
    {
        m_userProfiles.removeLast();
        return false;
    }
    emit profilesChanged();
    emit notify( tr( "Imported \"%1\"" ).arg( p["name"].toString() ), 1 );
    return true;
}

void ProfilesTabController::openExchangeFolder()
{
    QDir().mkpath( exchangeFolder() );
    QDesktopServices::openUrl( QUrl::fromLocalFile( exchangeFolder() ) );
}

QVariantList ProfilesTabController::importableFiles() const
{
    return m_importable;
}

} // namespace advsettings
