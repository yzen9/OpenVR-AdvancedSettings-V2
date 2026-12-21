#pragma once

#include "../vrchat_performance/perf_session.h"
#include <QObject>
#include <QStringList>
#include <QTimer>
#include <QVariantList>
#include <memory>

class QThread;

// application namespace
namespace advsettings
{
// forward declaration
class OverlayController;

// Performance > VRChat PCVR: system settings for VRChat with a streaming
// headset. Everything slow runs on a worker thread, one operation at a time.
class VRChatTabController : public QObject
{
    Q_OBJECT
    Q_PROPERTY( bool supported READ supported CONSTANT )
    // False until the PC was checked once.
    Q_PROPERTY( bool ready READ ready NOTIFY stateChanged )
    Q_PROPERTY( bool busy READ busy NOTIFY busyChanged )
    Q_PROPERTY( double progress READ progress NOTIFY progressChanged )
    Q_PROPERTY( QString progressText READ progressText NOTIFY progressChanged )
    // { label, value, status }
    Q_PROPERTY( QVariantList machine READ machine NOTIFY stateChanged )
    // { tone, title, text }
    Q_PROPERTY( QVariantList alerts READ alerts NOTIFY stateChanged )
    // { name, cpu }
    Q_PROPERTY(
        QVariantList topProcesses READ topProcesses NOTIFY stateChanged )
    // { id, block, title, description, details, impact, risk, current,
    //   target, status, message, restorable, restart, inPreset }
    Q_PROPERTY( QVariantList settings READ settings NOTIFY stateChanged )
    Q_PROPERTY( int preset READ preset WRITE setPreset NOTIFY optionsChanged )
    Q_PROPERTY( int cacheSize READ cacheSize NOTIFY optionsChanged )
    Q_PROPERTY( int cacheSizeMax READ cacheSizeMax NOTIFY stateChanged )
    Q_PROPERTY( int cacheExpiry READ cacheExpiry NOTIFY optionsChanged )
    Q_PROPERTY( int renderScale READ renderScale NOTIFY optionsChanged )
    Q_PROPERTY( bool restorePoint READ restorePoint WRITE setRestorePoint NOTIFY
                    optionsChanged )
    Q_PROPERTY( bool canRestore READ canRestore NOTIFY stateChanged )
    Q_PROPERTY( bool restartNeeded READ restartNeeded NOTIFY stateChanged )
    // "", "apply" or "restore": waits for SteamVR to be closed.
    Q_PROPERTY( QString steamVrPending READ steamVrPending NOTIFY stateChanged )
    Q_PROPERTY( bool nvidia READ nvidia NOTIFY stateChanged )
    Q_PROPERTY( double shaderCacheMb READ shaderCacheMb NOTIFY stateChanged )
    Q_PROPERTY( QString picoFolder READ picoFolder NOTIFY stateChanged )
    Q_PROPERTY( QStringList picoFiles READ picoFiles NOTIFY stateChanged )
    // { time, action, title, target, before, after, ok, message }, newest first
    Q_PROPERTY( QVariantList log READ log NOTIFY logChanged )

public:
    explicit VRChatTabController( QObject* parent = nullptr );
    ~VRChatTabController() override;
    void initStage2( OverlayController* parent );

    bool supported() const;
    bool ready() const;
    bool busy() const;
    double progress() const;
    QString progressText() const;
    QVariantList machine() const;
    QVariantList alerts() const;
    QVariantList topProcesses() const;
    QVariantList settings() const;
    int preset() const;
    int cacheSize() const;
    int cacheSizeMax() const;
    int cacheExpiry() const;
    int renderScale() const;
    bool restorePoint() const;
    bool canRestore() const;
    bool restartNeeded() const;
    QString steamVrPending() const;
    bool nvidia() const;
    double shaderCacheMb() const;
    QString picoFolder() const;
    QStringList picoFiles() const;
    QVariantList log() const;

public slots:
    // full also checks the hardware and the running programs again.
    void refresh( bool full );
    void applyPreset();
    void simulate();
    void restoreAll();
    void setSettingEnabled( QString id, bool on );
    void clearShaderCache();
    void finishWithSteamVrClosed();
    void setPreset( int value );
    void setCacheSize( int value );
    void setCacheExpiry( int value );
    void setRenderScale( int value );
    void setRestorePoint( bool value );
    void openLogs();
    void openBackups();
    void copyText( QString text );

signals:
    void busyChanged();
    void progressChanged();
    void stateChanged();
    void optionsChanged();
    void logChanged();
    // severity: 0 info, 1 success, 2 warning, 3 error
    void notify( QString message, int severity );

private:
    using Session = vrchat_performance::Session;

    // Runs work on the worker thread, then done on this one. quiet doesn't
    // show the operation. False when another one is still running.
    bool run( std::function<void()> work,
              std::function<void()> done,
              bool quiet = false );
    void apply( const QStringList& ids, bool dryRun, bool shaderCache );
    void restore( const QString& id );
    void takeSnapshot( bool full );
    void addLog( const vrchat_performance::LogEntry& entry );
    void checkPriority();
    QStringList presetSettings() const;
    void saveOption( const char* name, const QJsonValue& value );

    std::unique_ptr<Session> m_session;
    // User operation waiting for a background check to end
    std::function<void()> m_pending;
    QThread* m_worker = nullptr;
    // Written by the worker, read here once it is done
    Session::Snapshot m_next;
    Session::Snapshot m_state;
    vrchat_performance::Options m_options;
    QTimer m_priorityTimer;
    QVariantList m_log;
    QString m_progressText;
    double m_progress = 0.0;
    int m_preset = 0;
    bool m_ready = false;
    bool m_busy = false;
    bool m_restorePoint = false;
    bool m_restartNeeded = false;
    bool m_priorityReported = false;
    QStringList m_steamVrIds;
    bool m_steamVrRestore = false;
    QString m_steamVrRestoreId;
};

} // namespace advsettings
