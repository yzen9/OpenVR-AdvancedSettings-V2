#include "DiagnosticsTabController.h"
#include <QDateTime>
#include <QDesktopServices>
#include <QDir>
#include <QFileInfo>
#include <QSaveFile>
#include <QSysInfo>
#include <QUrl>
#include <QtLogging>
#include <QtDebug>
#include <algorithm>
#include <cmath>
#include "../overlaycontroller.h"
#include "../settings/settings.h"
#include "../utils/log_buffer.h"

// application namespace
namespace advsettings
{
namespace
{
    constexpr qint64 k_deviceIntervalMs = 1000;
    constexpr qint64 k_checksIntervalMs = 2000;
    constexpr qint64 k_logIntervalMs = 1000;
    constexpr double k_lowBattery = 0.15;
    constexpr std::size_t k_maxAutoBackups = 10;
    constexpr int k_autoBackupHours = 24;

    QString className( vr::ETrackedDeviceClass c )
    {
        switch ( c )
        {
        case vr::TrackedDeviceClass_HMD:
            return QStringLiteral( "hmd" );
        case vr::TrackedDeviceClass_Controller:
            return QStringLiteral( "controller" );
        case vr::TrackedDeviceClass_GenericTracker:
            return QStringLiteral( "tracker" );
        case vr::TrackedDeviceClass_TrackingReference:
            return QStringLiteral( "basestation" );
        default:
            return QStringLiteral( "other" );
        }
    }

    QString trackingName( int result )
    {
        switch ( result )
        {
        case vr::TrackingResult_Running_OK:
            return QStringLiteral( "ok" );
        case vr::TrackingResult_Calibrating_InProgress:
        case vr::TrackingResult_Calibrating_OutOfRange:
            return QStringLiteral( "calibrating" );
        case vr::TrackingResult_Running_OutOfRange:
            return QStringLiteral( "outOfRange" );
        case vr::TrackingResult_Fallback_RotationOnly:
            return QStringLiteral( "rotationOnly" );
        default:
            return QStringLiteral( "uninitialized" );
        }
    }

    QVariantMap issue( int severity,
                       const QString& title,
                       const QString& detail,
                       const QString& action = {} )
    {
        return QVariantMap{ { "severity", severity },
                            { "title", title },
                            { "detail", detail },
                            { "action", action } };
    }

    QString readString( vr::TrackedDeviceIndex_t index,
                        vr::ETrackedDeviceProperty prop )
    {
        char buffer[vr::k_unMaxPropertyStringSize];
        vr::ETrackedPropertyError error = vr::TrackedProp_Success;
        vr::VRSystem()->GetStringTrackedDeviceProperty(
            index, prop, buffer, sizeof( buffer ), &error );
        return error == vr::TrackedProp_Success ? QString::fromUtf8( buffer )
                                                : QString();
    }
} // namespace

QVariantList runConfigChecks( const ConfigCheckInput& in )
{
    QVariantList out;
    if ( in.recoveredSettings )
    {
        out << issue( 1,
                      QObject::tr( "Settings were recovered from a backup" ),
                      QObject::tr( "The settings file was unreadable at "
                                   "start-up and the newest backup was "
                                   "used instead." ) );
    }
    if ( !in.hmdConnected )
    {
        out << issue( 2,
                      QObject::tr( "Headset not detected" ),
                      QObject::tr( "SteamVR doesn't report a connected HMD. "
                                   "Check the cable, power and link box." ) );
    }
    if ( !in.settingsWritable )
    {
        out << issue( 2,
                      QObject::tr( "Settings can't be saved" ),
                      QObject::tr( "The settings file is read-only. Changes "
                                   "will be lost when the app exits." ) );
    }
    if ( !in.previousShutdownSafe )
    {
        out << issue( 1,
                      QObject::tr( "Last session didn't close cleanly" ),
                      QObject::tr( "The previous run ended unexpectedly. If "
                                   "it keeps happening, start once in Safe "
                                   "Mode and export a diagnostic report." ),
                      QStringLiteral( "safeMode" ) );
    }
    if ( in.superSampleOverride
         && ( !std::isfinite( in.superSampling ) || in.superSampling > 2.5 ) )
    {
        out << issue( 1,
                      QObject::tr( "Very high supersampling" ),
                      QObject::tr( "Render resolution is set to %1%. This "
                                   "costs a lot of GPU time on most systems." )
                          .arg( std::round( in.superSampling * 100.0 ) ),
                      QStringLiteral( "performance" ) );
    }
    if ( in.superSampleOverride && in.superSampling < 0.5 )
    {
        out << issue( 1,
                      QObject::tr( "Very low supersampling" ),
                      QObject::tr( "Render resolution is set to %1%. The "
                                   "image will be visibly blurry." )
                          .arg( std::round( in.superSampling * 100.0 ) ),
                      QStringLiteral( "performance" ) );
    }
    if ( in.vsyncDisabled && in.customTickRateMs > 50 )
    {
        out << issue( 0,
                      QObject::tr( "Slow update rate" ),
                      QObject::tr( "VSync is off and the custom tick rate is "
                                   "%1 ms. Motion features will feel "
                                   "sluggish." )
                          .arg( in.customTickRateMs ),
                      QStringLiteral( "settings" ) );
    }
    if ( in.lowestBattery >= 0.0 && in.lowestBattery < k_lowBattery )
    {
        out << issue( 1,
                      QObject::tr( "Low battery" ),
                      QObject::tr( "%1 is at %2%." )
                          .arg( in.lowestBatteryDevice )
                          .arg( std::round( in.lowestBattery * 100.0 ) ) );
    }
    if ( in.overlayAlpha < 0.65 )
    {
        out << issue( 0,
                      QObject::tr( "Overlay is very transparent" ),
                      QObject::tr( "Panel opacity is %1%, text may be hard to "
                                   "read in bright scenes." )
                          .arg( std::round( in.overlayAlpha * 100.0 ) ),
                      QStringLiteral( "visuals" ) );
    }
    if ( in.refreshRateKnown && in.preferredRefreshRate > 1.0
         && in.refreshRate > 1.0
         && std::abs( in.preferredRefreshRate - in.refreshRate ) > 1.0 )
    {
        out << issue( 0,
                      QObject::tr( "Refresh rate change pending" ),
                      QObject::tr( "%1 Hz is requested but the headset runs at "
                                   "%2 Hz. Some headsets need a SteamVR "
                                   "restart." )
                          .arg( in.preferredRefreshRate )
                          .arg( in.refreshRate ),
                      QStringLiteral( "performance" ) );
    }
    return out;
}

void DiagnosticsTabController::initStage1( bool safeModeRequested )
{
    m_previousShutdownSafe = settings::getSetting(
        settings::BoolSetting::APPLICATION_previousShutdownSafe );
    const bool safeModeScheduled = settings::getSetting(
        settings::BoolSetting::APPLICATION_safeModeNextStart );
    m_safeModeActive = safeModeRequested || safeModeScheduled;
    if ( safeModeScheduled )
    {
        // One shot: the next start is normal again.
        settings::setSetting(
            settings::BoolSetting::APPLICATION_safeModeNextStart, false );
    }
    if ( m_safeModeActive )
    {
        qWarning() << "SAFE MODE: startup automation is disabled for this "
                      "session.";
    }
    if ( !m_previousShutdownSafe )
    {
        qWarning() << "The previous session did not shut down cleanly.";
    }
    // Cleared until exitApp() marks a clean shutdown, so a crash is noticed
    // on the next start.
    settings::setSetting(
        settings::BoolSetting::APPLICATION_previousShutdownSafe, false );
    settings::saveChangedSettings();

    if ( autoBackupEnabled() && !m_safeModeActive )
    {
        settings::autoBackupIfDue( k_autoBackupHours, k_maxAutoBackups );
    }
}

void DiagnosticsTabController::initStage2( OverlayController* parent )
{
    m_parent = parent;
    m_deviceTimer.start();
    m_checksTimer.start();
    m_logTimer.start();
    refreshDevices();
    refreshBackups();
    refreshLog();
    runChecks();
    emit runtimeChanged();
}

void DiagnosticsTabController::setGraphicsBackend( const QString& name )
{
    m_graphicsBackend = name;
    emit runtimeChanged();
}

void DiagnosticsTabController::eventLoopTick()
{
    if ( m_devicesDirty )
    {
        refreshDevices();
    }
}

void DiagnosticsTabController::dashboardLoopTick()
{
    if ( m_deviceTimer.elapsed() >= k_deviceIntervalMs )
    {
        refreshDevices();
    }
    if ( m_logTimer.elapsed() >= k_logIntervalMs )
    {
        refreshLog();
    }
    if ( m_checksTimer.elapsed() >= k_checksIntervalMs )
    {
        runChecks();
    }
}

void DiagnosticsTabController::handleDeviceEvent( const vr::VREvent_t& event )
{
    switch ( event.eventType )
    {
    case vr::VREvent_TrackedDeviceActivated:
    case vr::VREvent_TrackedDeviceDeactivated:
    case vr::VREvent_TrackedDeviceRoleChanged:
    case vr::VREvent_TrackedDeviceUpdated:
        // Handled on the next tick, several events often arrive together.
        m_devicesDirty = true;
        break;
    default:
        break;
    }
}

DeviceSnapshot
    DiagnosticsTabController::readDevice( vr::TrackedDeviceIndex_t index,
                                          const vr::TrackedDevicePose_t* poses ) const
{
    DeviceSnapshot d;
    auto* system = vr::VRSystem();
    if ( !system )
    {
        return d;
    }
    d.deviceClass = system->GetTrackedDeviceClass( index );
    if ( d.deviceClass == vr::TrackedDeviceClass_Invalid )
    {
        return d;
    }
    d.connected = system->IsTrackedDeviceConnected( index );
    const auto role = system->GetControllerRoleForTrackedDeviceIndex( index );
    d.role = role == vr::TrackedControllerRole_LeftHand    ? 1
             : role == vr::TrackedControllerRole_RightHand ? 2
                                                           : 0;
    d.model = readString( index, vr::Prop_ModelNumber_String );
    d.serial = readString( index, vr::Prop_SerialNumber_String );
    if ( poses )
    {
        d.poseValid = poses[index].bPoseIsValid;
        d.trackingResult = poses[index].eTrackingResult;
    }
    vr::ETrackedPropertyError error = vr::TrackedProp_Success;
    d.providesBattery = system->GetBoolTrackedDeviceProperty(
        index, vr::Prop_DeviceProvidesBatteryStatus_Bool, &error );
    if ( error != vr::TrackedProp_Success )
    {
        d.providesBattery = false;
    }
    if ( d.providesBattery )
    {
        const float b = system->GetFloatTrackedDeviceProperty(
            index, vr::Prop_DeviceBatteryPercentage_Float, &error );
        d.battery = error == vr::TrackedProp_Success && std::isfinite( b )
                        ? std::clamp( static_cast<double>( b ), 0.0, 1.0 )
                        : -1.0;
        d.charging = system->GetBoolTrackedDeviceProperty(
            index, vr::Prop_DeviceIsCharging_Bool, &error );
    }
    return d;
}

QString DiagnosticsTabController::describeDevice( const DeviceSnapshot& d ) const
{
    QString kind;
    switch ( d.deviceClass )
    {
    case vr::TrackedDeviceClass_HMD:
        kind = tr( "Headset" );
        break;
    case vr::TrackedDeviceClass_Controller:
        kind = d.role == 1   ? tr( "Left controller" )
               : d.role == 2 ? tr( "Right controller" )
                             : tr( "Controller" );
        break;
    case vr::TrackedDeviceClass_GenericTracker:
        kind = tr( "Tracker" );
        break;
    case vr::TrackedDeviceClass_TrackingReference:
        kind = tr( "Base station" );
        break;
    default:
        kind = tr( "Device" );
        break;
    }
    return d.model.isEmpty() ? kind : QString( "%1 (%2)" ).arg( kind, d.model );
}

void DiagnosticsTabController::addDeviceEvent( const QString& text,
                                               int severity )
{
    m_deviceEvents.prepend(
        QVariantMap{ { "time", QTime::currentTime().toString( "HH:mm:ss" ) },
                     { "text", text },
                     { "severity", severity } } );
    while ( m_deviceEvents.size() > k_maxDeviceEvents )
    {
        m_deviceEvents.removeLast();
    }
    emit deviceEventsChanged();
}

void DiagnosticsTabController::refreshDevices()
{
    m_deviceTimer.restart();
    m_devicesDirty = false;
    auto* system = vr::VRSystem();
    if ( !system )
    {
        return;
    }
    vr::TrackedDevicePose_t poses[vr::k_unMaxTrackedDeviceCount];
    system->GetDeviceToAbsoluteTrackingPose(
        vr::TrackingUniverseStanding, 0.0f, poses, vr::k_unMaxTrackedDeviceCount );

    QVariantList list;
    for ( vr::TrackedDeviceIndex_t i = 0; i < vr::k_unMaxTrackedDeviceCount;
          ++i )
    {
        const auto previous = m_devices[i];
        const auto d = readDevice( i, poses );
        // Connection changes are reported, including disappearing devices.
        if ( previous.deviceClass != vr::TrackedDeviceClass_Invalid
             && previous.connected && !d.connected )
        {
            const auto text = tr( "%1 disconnected" ).arg( describeDevice( previous ) );
            qWarning().noquote() << text;
            addDeviceEvent( text, 2 );
            if ( previous.deviceClass != vr::TrackedDeviceClass_TrackingReference )
            {
                emit notify( text, 2 );
            }
        }
        else if ( d.connected && !previous.connected
                  && d.deviceClass != vr::TrackedDeviceClass_Invalid )
        {
            const auto text = tr( "%1 connected" ).arg( describeDevice( d ) );
            qInfo().noquote() << text;
            addDeviceEvent( text, 0 );
        }
        // Low battery notification, once per discharge.
        if ( d.connected && d.battery >= 0.0 && !d.charging
             && d.battery < k_lowBattery )
        {
            if ( !m_lowBatteryWarned[i] )
            {
                m_lowBatteryWarned[i] = true;
                emit notify( tr( "%1 battery low (%2%)" )
                                 .arg( describeDevice( d ) )
                                 .arg( std::round( d.battery * 100.0 ) ),
                             2 );
            }
        }
        else if ( d.battery >= k_lowBattery + 0.05 || d.charging )
        {
            m_lowBatteryWarned[i] = false;
        }
        m_devices[i] = d;

        if ( d.deviceClass == vr::TrackedDeviceClass_Invalid )
        {
            continue;
        }
        list << QVariantMap{
            { "index", static_cast<int>( i ) },
            { "type", className( d.deviceClass ) },
            { "role", d.role == 1 ? "left" : d.role == 2 ? "right" : "" },
            { "name", describeDevice( d ) },
            { "model", d.model },
            { "serial", d.serial },
            { "connected", d.connected },
            { "tracking", d.connected ? trackingName( d.trackingResult )
                                      : QStringLiteral( "offline" ) },
            { "poseValid", d.poseValid },
            { "battery", d.battery },
            { "charging", d.charging },
        };
    }
    if ( list != m_deviceList )
    {
        m_deviceList = list;
        emit devicesChanged();
    }
}

void DiagnosticsTabController::runChecks()
{
    m_checksTimer.restart();
    ConfigCheckInput in;
    in.hmdConnected = hmdConnected();
    in.settingsWritable
        = QFileInfo( settingsFilePath() ).isWritable()
          || !QFileInfo::exists( settingsFilePath() );
    in.previousShutdownSafe = m_previousShutdownSafe;
    in.recoveredSettings = settings::recoveredFromCorruption();
    if ( m_parent )
    {
        const auto& video = m_parent->m_videoTabController;
        in.superSampleOverride = video.allowSupersampleOverride();
        in.superSampling = static_cast<double>( video.superSampling() );
        in.vsyncDisabled = m_parent->vsyncDisabled();
        in.customTickRateMs = m_parent->customTickRateMs();
        in.overlayAlpha = m_parent->m_themeController.overlayAlpha();
        const auto& perf = m_parent->m_performanceTabController;
        in.refreshRate = perf.refreshRate();
        in.preferredRefreshRate = perf.preferredRefreshRate();
        in.refreshRateKnown = perf.refreshRateSelectable();
    }
    double lowest = -1.0;
    for ( const auto& d : m_devices )
    {
        if ( d.connected && d.battery >= 0.0 && !d.charging
             && ( lowest < 0.0 || d.battery < lowest ) )
        {
            lowest = d.battery;
            in.lowestBatteryDevice = describeDevice( d );
        }
    }
    in.lowestBattery = lowest;

    const auto list = runConfigChecks( in );
    if ( list != m_issues )
    {
        m_issues = list;
        emit issuesChanged();
    }
}

void DiagnosticsTabController::refreshLog()
{
    m_logTimer.restart();
    const auto rev = log_buffer::revision();
    if ( rev == m_logRevision )
    {
        return;
    }
    m_logRevision = rev;
    QVariantList entries;
    const auto snap = log_buffer::snapshot();
    // Newest first, the UI shows the most recent problems at the top.
    for ( auto it = snap.rbegin(); it != snap.rend(); ++it )
    {
        entries << QVariantMap{
            { "time",
              QDateTime::fromMSecsSinceEpoch( it->msecsSinceEpoch )
                  .toString( "HH:mm:ss" ) },
            { "severity", it->type == QtWarningMsg ? 1 : 2 },
            { "message", it->message },
        };
    }
    m_logEntries = entries;
    emit logChanged();
}

void DiagnosticsTabController::clearLog()
{
    log_buffer::clear();
    refreshLog();
}

QString DiagnosticsTabController::buildReport() const
{
    QString r;
    QTextStream out( &r );
    out << "OVR Advanced Settings diagnostic report\n";
    out << "Generated: " << QDateTime::currentDateTime().toString( Qt::ISODate )
        << "\n\n";
    out << "== Application ==\n";
    out << "Version: " << application_strings::applicationVersionString
        << "\nOS: " << QSysInfo::prettyProductName() << " ("
        << QSysInfo::currentCpuArchitecture() << ")\n";
    out << "Qt: " << qVersion() << "\nGraphics backend: "
        << ( m_graphicsBackend.isEmpty() ? QStringLiteral( "desktop" )
                                         : m_graphicsBackend )
        << "\nSafe mode: " << ( m_safeModeActive ? "yes" : "no" )
        << "\nPrevious shutdown clean: "
        << ( m_previousShutdownSafe ? "yes" : "no" )
        << "\nSettings file: " << settingsFilePath() << "\n\n";

    out << "== SteamVR ==\n";
    out << "Connected: " << ( steamVRConnected() ? "yes" : "no" )
        << "\nRuntime version: " << runtimeVersion() << "\n";
    if ( m_parent )
    {
        const auto& perf = m_parent->m_performanceTabController;
        out << "HMD: " << perf.hmdManufacturer() << " " << perf.hmdModel()
            << "\nRefresh rate: " << perf.refreshRate() << " Hz (preferred "
            << perf.preferredRefreshRate() << ")\nRender target per eye: "
            << perf.renderWidth() << "x" << perf.renderHeight()
            << "\nGPU: " << perf.gpuName() << "\nApp FPS: " << perf.appFps()
            << ", app GPU " << perf.appGpuMs() << " ms, app CPU "
            << perf.appCpuMs() << " ms, reprojection "
            << perf.reprojectionRatio() * 100.0 << "%\n";
    }
    out << "\n== Devices ==\n";
    for ( const auto& v : m_deviceList )
    {
        const auto m = v.toMap();
        out << "#" << m["index"].toInt() << " " << m["name"].toString()
            << " serial=" << m["serial"].toString()
            << " connected=" << ( m["connected"].toBool() ? "yes" : "no" )
            << " tracking=" << m["tracking"].toString();
        if ( m["battery"].toDouble() >= 0.0 )
        {
            out << " battery=" << std::round( m["battery"].toDouble() * 100.0 )
                << "%";
        }
        out << "\n";
    }
    out << "\n== Detected issues ==\n";
    if ( m_issues.isEmpty() )
    {
        out << "None\n";
    }
    for ( const auto& v : m_issues )
    {
        const auto m = v.toMap();
        out << "[" << m["severity"].toInt() << "] " << m["title"].toString()
            << ": " << m["detail"].toString() << "\n";
    }
    out << "\n== Device events ==\n";
    for ( const auto& v : m_deviceEvents )
    {
        const auto m = v.toMap();
        out << m["time"].toString() << " " << m["text"].toString() << "\n";
    }
    out << "\n== Recent warnings and errors ==\n";
    for ( const auto& e : log_buffer::snapshot() )
    {
        out << QDateTime::fromMSecsSinceEpoch( e.msecsSinceEpoch )
                   .toString( "HH:mm:ss.zzz" )
            << ( e.type == QtWarningMsg ? " [W] " : " [E] " ) << e.message
            << "\n";
    }
    out << "\n== Settings ==\n"
        << QString::fromStdString( settings::getSettingsAndValues() ) << "\n";
    return r;
}

QString DiagnosticsTabController::exportReport()
{
    const auto dir = QFileInfo( settingsFilePath() ).absolutePath()
                     + "/diagnostics";
    if ( !QDir().mkpath( dir ) )
    {
        emit notify( tr( "Could not create the diagnostics folder." ), 3 );
        return {};
    }
    const auto path
        = dir + "/report-"
          + QDateTime::currentDateTime().toString( "yyyyMMdd-HHmmss" )
          + ".txt";
    QSaveFile f( path );
    if ( !f.open( QIODevice::WriteOnly | QIODevice::Text ) )
    {
        emit notify( tr( "Could not write the report: %1" ).arg( f.errorString() ),
                     3 );
        return {};
    }
    f.write( buildReport().toUtf8() );
    if ( !f.commit() )
    {
        emit notify( tr( "Could not write the report: %1" ).arg( f.errorString() ),
                     3 );
        return {};
    }
    m_lastReportPath = path;
    emit lastReportPathChanged();
    emit notify( tr( "Diagnostic report saved" ), 1 );
    qInfo() << "Diagnostic report written to" << path;
    return path;
}

void DiagnosticsTabController::openReportFolder()
{
    const auto dir = QFileInfo( settingsFilePath() ).absolutePath()
                     + "/diagnostics";
    QDir().mkpath( dir );
    if ( !QDesktopServices::openUrl( QUrl::fromLocalFile( dir ) ) )
    {
        qWarning() << "Could not open" << dir;
    }
}

QString DiagnosticsTabController::createBackup()
{
    const auto name = settings::createBackup( "manual" );
    refreshBackups();
    if ( name.empty() )
    {
        emit notify( tr( "Backup failed, see the log for details." ), 3 );
        return {};
    }
    emit notify( tr( "Settings backed up" ), 1 );
    return QString::fromStdString( name );
}

void DiagnosticsTabController::refreshBackups()
{
    QVariantList list;
    for ( const auto& b : settings::listBackups() )
    {
        const auto name = QString::fromStdString( b.fileName );
        list << QVariantMap{
            { "fileName", name },
            { "date",
              QDateTime::fromMSecsSinceEpoch( b.modifiedMsecsSinceEpoch )
                  .toString( "yyyy-MM-dd HH:mm" ) },
            { "automatic", name.contains( "-auto" ) },
            { "kind",
              name.contains( "-auto" )          ? tr( "Automatic" )
              : name.contains( "-before-profile" ) ? tr( "Before profile" )
              : name.contains( "-before-reset" )   ? tr( "Before reset" )
                                                   : tr( "Manual" ) },
            { "sizeKb", static_cast<double>( b.sizeBytes ) / 1024.0 },
        };
    }
    m_backups = list;
    emit backupsChanged();
    emit maintenanceChanged();
}

bool DiagnosticsTabController::deleteBackup( QString fileName )
{
    const bool ok = settings::deleteBackup( fileName.toStdString() );
    refreshBackups();
    return ok;
}

bool DiagnosticsTabController::stageRestore( QString fileName )
{
    // Keep the current state too, the restore itself can be undone.
    settings::createBackup( "before-restore" );
    const bool ok = settings::stageRestore( fileName.toStdString() );
    refreshBackups();
    emit notify( ok ? tr( "Restore scheduled for the next start" )
                    : tr( "This backup can't be read." ),
                 ok ? 1 : 3 );
    return ok;
}

bool DiagnosticsTabController::stageSectionReset( QString groupName )
{
    settings::createBackup( "before-reset" );
    const bool ok = settings::stageCategoryReset( groupName.toStdString() );
    refreshBackups();
    emit notify( ok ? tr( "Reset scheduled for the next start" )
                    : tr( "Unknown settings section." ),
                 ok ? 1 : 3 );
    return ok;
}

void DiagnosticsTabController::cancelPendingMaintenance()
{
    settings::cancelPendingOperations();
    emit maintenanceChanged();
    emit notify( tr( "Scheduled maintenance cancelled" ), 0 );
}

void DiagnosticsTabController::setAutoBackupEnabled( bool value, bool notify )
{
    if ( value == autoBackupEnabled() )
    {
        return;
    }
    settings::setSetting( settings::BoolSetting::APPLICATION_autoBackupEnabled,
                          value );
    if ( notify )
    {
        emit autoBackupEnabledChanged( value );
    }
}

void DiagnosticsTabController::setSafeModeNextStart( bool value, bool notify )
{
    if ( value == safeModeNextStart() )
    {
        return;
    }
    settings::setSetting( settings::BoolSetting::APPLICATION_safeModeNextStart,
                          value );
    settings::saveChangedSettings();
    if ( notify )
    {
        emit safeModeNextStartChanged( value );
    }
}

// --------------------------------------------------------------- getters

bool DiagnosticsTabController::steamVRConnected() const
{
    return vr::VRSystem() != nullptr && vr::VRCompositor() != nullptr;
}

QString DiagnosticsTabController::runtimeVersion() const
{
    if ( !vr::VRSystem() )
    {
        return {};
    }
    return QString::fromUtf8( vr::VRSystem()->GetRuntimeVersion() );
}

QString DiagnosticsTabController::graphicsBackend() const
{
    return m_graphicsBackend;
}

QVariantList DiagnosticsTabController::devices() const
{
    return m_deviceList;
}

bool DiagnosticsTabController::hmdConnected() const
{
    return std::any_of( m_devices.begin(),
                        m_devices.end(),
                        []( const DeviceSnapshot& d )
                        {
                            return d.connected
                                   && d.deviceClass == vr::TrackedDeviceClass_HMD;
                        } );
}

int DiagnosticsTabController::controllerCount() const
{
    return static_cast<int>( std::count_if(
        m_devices.begin(),
        m_devices.end(),
        []( const DeviceSnapshot& d )
        {
            return d.connected
                   && d.deviceClass == vr::TrackedDeviceClass_Controller;
        } ) );
}

int DiagnosticsTabController::trackerCount() const
{
    return static_cast<int>( std::count_if(
        m_devices.begin(),
        m_devices.end(),
        []( const DeviceSnapshot& d )
        {
            return d.connected
                   && d.deviceClass == vr::TrackedDeviceClass_GenericTracker;
        } ) );
}

int DiagnosticsTabController::baseStationCount() const
{
    return static_cast<int>( std::count_if(
        m_devices.begin(),
        m_devices.end(),
        []( const DeviceSnapshot& d )
        {
            return d.connected
                   && d.deviceClass == vr::TrackedDeviceClass_TrackingReference;
        } ) );
}

QVariantList DiagnosticsTabController::deviceEvents() const
{
    return m_deviceEvents;
}

QVariantList DiagnosticsTabController::issues() const
{
    return m_issues;
}

int DiagnosticsTabController::healthLevel() const
{
    int level = 0;
    for ( const auto& v : m_issues )
    {
        const int s = v.toMap().value( "severity" ).toInt();
        if ( s >= 2 )
        {
            return 2;
        }
        if ( s == 1 )
        {
            level = 1;
        }
    }
    return level;
}

QVariantList DiagnosticsTabController::logEntries() const
{
    return m_logEntries;
}

int DiagnosticsTabController::sessionWarnings() const
{
    return log_buffer::warningCount();
}

int DiagnosticsTabController::sessionErrors() const
{
    return log_buffer::errorCount();
}

QVariantList DiagnosticsTabController::backups() const
{
    return m_backups;
}

bool DiagnosticsTabController::autoBackupEnabled() const
{
    return settings::getSetting(
        settings::BoolSetting::APPLICATION_autoBackupEnabled );
}

bool DiagnosticsTabController::pendingMaintenance() const
{
    return settings::hasPendingOperations();
}

QString DiagnosticsTabController::pendingMaintenanceSummary() const
{
    return QString::fromStdString( settings::pendingOperationsSummary() );
}

QVariantList DiagnosticsTabController::resettableSections() const
{
    // Display names for the groups settings::resettableGroups() accepts.
    const QList<QPair<QString, QString>> names{
        { "interfaceSettings", tr( "Appearance" ) },
        { "playspaceSettings", tr( "Playspace & motion" ) },
        { "rotationSettings", tr( "Rotation" ) },
        { "chaperoneSettings", tr( "Chaperone" ) },
        { "audioSettings", tr( "Audio" ) },
        { "videoSettings", tr( "Display color & brightness" ) },
        { "utilitiesSettings", tr( "Utilities" ) },
        { "keyboardShortcuts", tr( "Keyboard shortcuts" ) },
        { "steamVRSettings", tr( "SteamVR bindings" ) },
        { "applicationSettings", tr( "Application" ) },
    };
    QVariantList out;
    const auto valid = settings::resettableGroups();
    for ( const auto& n : names )
    {
        if ( std::find( valid.begin(), valid.end(), n.first.toStdString() )
             != valid.end() )
        {
            out << QVariantMap{ { "group", n.first }, { "name", n.second } };
        }
    }
    return out;
}

bool DiagnosticsTabController::safeModeActive() const
{
    return m_safeModeActive;
}

bool DiagnosticsTabController::safeModeNextStart() const
{
    return settings::getSetting(
        settings::BoolSetting::APPLICATION_safeModeNextStart );
}

QString DiagnosticsTabController::lastReportPath() const
{
    return m_lastReportPath;
}

QString DiagnosticsTabController::settingsFilePath() const
{
    return QString::fromStdString( settings::initializeAndGetSettingsPath() );
}

} // namespace advsettings
