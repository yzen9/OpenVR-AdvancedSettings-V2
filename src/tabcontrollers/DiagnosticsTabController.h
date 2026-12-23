#pragma once

#include <QElapsedTimer>
#include <QObject>
#include <QVariantList>
#include <QVariantMap>
#include <openvr.h>
#include <array>

// application namespace
namespace advsettings
{
// forward declaration
class OverlayController;

// Snapshot of one tracked device, kept small so it can be diffed cheaply.
struct DeviceSnapshot
{
    bool connected = false;
    vr::ETrackedDeviceClass deviceClass = vr::TrackedDeviceClass_Invalid;
    int role = 0; // 0 none, 1 left, 2 right
    QString model;
    QString serial;
    int trackingResult = 0;
    bool poseValid = false;
    bool providesBattery = false;
    double battery = -1.0;
    bool charging = false;
};

// Configuration sanity checks. Free function so it can be unit tested.
// Battery level under which a device is reported as low.
constexpr double k_lowBatteryLevel = 0.15;

struct ConfigCheckInput
{
    bool superSampleOverride = false;
    double superSampling = 1.0;
    bool hmdConnected = true;
    bool settingsWritable = true;
    bool previousShutdownSafe = true;
    bool vsyncDisabled = false;
    int customTickRateMs = 20;
    double overlayAlpha = 1.0;
    double lowestBattery = 1.0;
    QString lowestBatteryDevice;
    bool recoveredSettings = false;
    // See settings::unreadableSettingsCopy()
    QString unreadableSettingsCopy;
    double refreshRate = 0.0;
    double preferredRefreshRate = 0.0;
    bool refreshRateKnown = false;
};
// Each entry: { severity: 0 info / 1 warning / 2 error, title, detail, action }
QVariantList runConfigChecks( const ConfigCheckInput& in );

// Monitors SteamVR and the tracked devices, collects internal errors, and
// owns the maintenance tools: diagnostic reports, backups, Safe Mode and
// staged resets.
class DiagnosticsTabController : public QObject
{
    Q_OBJECT

    Q_PROPERTY(
        bool steamVRConnected READ steamVRConnected NOTIFY runtimeChanged )
    Q_PROPERTY(
        QString runtimeVersion READ runtimeVersion NOTIFY runtimeChanged )
    Q_PROPERTY(
        QString graphicsBackend READ graphicsBackend NOTIFY runtimeChanged )
    Q_PROPERTY( QVariantList devices READ devices NOTIFY devicesChanged )
    Q_PROPERTY( bool hmdConnected READ hmdConnected NOTIFY devicesChanged )
    Q_PROPERTY( int controllerCount READ controllerCount NOTIFY devicesChanged )
    Q_PROPERTY( int trackerCount READ trackerCount NOTIFY devicesChanged )
    Q_PROPERTY(
        int baseStationCount READ baseStationCount NOTIFY devicesChanged )
    Q_PROPERTY(
        QVariantList deviceEvents READ deviceEvents NOTIFY deviceEventsChanged )

    Q_PROPERTY( QVariantList issues READ issues NOTIFY issuesChanged )
    // 0 healthy, 1 warnings, 2 errors
    Q_PROPERTY( int healthLevel READ healthLevel NOTIFY issuesChanged )

    Q_PROPERTY( QVariantList logEntries READ logEntries NOTIFY logChanged )
    Q_PROPERTY( int sessionWarnings READ sessionWarnings NOTIFY logChanged )
    Q_PROPERTY( int sessionErrors READ sessionErrors NOTIFY logChanged )

    Q_PROPERTY( QVariantList backups READ backups NOTIFY backupsChanged )
    Q_PROPERTY( bool autoBackupEnabled READ autoBackupEnabled WRITE
                    setAutoBackupEnabled NOTIFY autoBackupEnabledChanged )
    Q_PROPERTY( bool pendingMaintenance READ pendingMaintenance NOTIFY
                    maintenanceChanged )
    Q_PROPERTY( QString pendingMaintenanceSummary READ pendingMaintenanceSummary
                    NOTIFY maintenanceChanged )
    Q_PROPERTY(
        QVariantList resettableSections READ resettableSections CONSTANT )

    Q_PROPERTY( bool safeModeActive READ safeModeActive CONSTANT )
    Q_PROPERTY( bool safeModeNextStart READ safeModeNextStart WRITE
                    setSafeModeNextStart NOTIFY safeModeNextStartChanged )
    Q_PROPERTY( QString lastReportPath READ lastReportPath NOTIFY
                    lastReportPathChanged )
    Q_PROPERTY( QString settingsFilePath READ settingsFilePath CONSTANT )

public:
    static constexpr int k_maxDeviceEvents = 40;

    // Must run before any controller applies startup configuration.
    void initStage1( bool safeModeRequested );
    void initStage2( OverlayController* parent );
    // Cheap, called every main loop tick: only reacts to device events.
    void eventLoopTick();
    // Called while the dashboard is visible, throttled internally.
    void dashboardLoopTick();
    void handleDeviceEvent( const vr::VREvent_t& event );
    void setGraphicsBackend( const QString& name );

    bool steamVRConnected() const;
    QString runtimeVersion() const;
    QString graphicsBackend() const;
    QVariantList devices() const;
    bool hmdConnected() const;
    int controllerCount() const;
    int trackerCount() const;
    int baseStationCount() const;
    QVariantList deviceEvents() const;
    QVariantList issues() const;
    int healthLevel() const;
    QVariantList logEntries() const;
    int sessionWarnings() const;
    int sessionErrors() const;
    QVariantList backups() const;
    bool autoBackupEnabled() const;
    bool pendingMaintenance() const;
    QString pendingMaintenanceSummary() const;
    QVariantList resettableSections() const;
    bool safeModeActive() const;
    bool safeModeNextStart() const;
    QString lastReportPath() const;
    QString settingsFilePath() const;

    // Full text of a diagnostic report (also used by exportReport()).
    QString buildReport() const;

public slots:
    void refreshDevices();
    void runChecks();
    void refreshLog();
    void clearLog();
    // Writes a report into the log folder. Returns its path or "".
    QString exportReport();
    void openReportFolder();
    QString createBackup();
    void refreshBackups();
    bool deleteBackup( QString fileName );
    bool stageRestore( QString fileName );
    bool stageSectionReset( QString groupName );
    void cancelPendingMaintenance();
    void setAutoBackupEnabled( bool value, bool notify = true );
    void setSafeModeNextStart( bool value, bool notify = true );

signals:
    void runtimeChanged();
    void devicesChanged();
    void deviceEventsChanged();
    void issuesChanged();
    void logChanged();
    void backupsChanged();
    void maintenanceChanged();
    void autoBackupEnabledChanged( bool value );
    void safeModeNextStartChanged( bool value );
    void lastReportPathChanged();
    // severity: 0 info, 1 success, 2 warning, 3 error
    void notify( QString message, int severity );

private:
    DeviceSnapshot readDevice( vr::TrackedDeviceIndex_t index,
                               const vr::TrackedDevicePose_t* poses ) const;
    QString describeDevice( const DeviceSnapshot& d ) const;
    void addDeviceEvent( const QString& text, int severity );

    OverlayController* m_parent = nullptr;
    std::array<DeviceSnapshot, vr::k_unMaxTrackedDeviceCount> m_devices{};
    QVariantList m_deviceList;
    QVariantList m_deviceEvents;
    QVariantList m_issues;
    QVariantList m_logEntries;
    QVariantList m_backups;
    unsigned long long m_logRevision = ~0ULL;
    QElapsedTimer m_deviceTimer;
    QElapsedTimer m_checksTimer;
    QElapsedTimer m_logTimer;
    bool m_safeModeActive = false;
    bool m_previousShutdownSafe = true;
    bool m_devicesDirty = true;
    QString m_graphicsBackend;
    QString m_lastReportPath;
    // Batteries already warned about, so a low battery notifies once.
    std::array<bool, vr::k_unMaxTrackedDeviceCount> m_lowBatteryWarned{};
};

} // namespace advsettings
