#pragma once
#include "perf_engine.h"
#include "system_platform.h"

namespace vrchat_performance
{
constexpr auto k_steamVrJobArgument = "--vrchat-performance-steamvr";

// One user operation from start to end: detection, administrator rights,
// backup, writes, log file. Used by the page and by the instance that waits
// for SteamVR to close. Runs on a worker thread.
class Session
{
public:
    explicit Session( const QString& settingsFolder );

    std::function<void( const LogEntry& )> onLog;
    std::function<void( double )> onProgress;
    // Tells the user what is going on, in one sentence.
    std::function<void( const QString& )> onStep;

    struct Request
    {
        QStringList ids;
        Options options;
        bool dryRun = false;
        bool restorePoint = false;
        bool clearShaderCache = false;
    };
    Engine::Results apply( const Request& request );
    // Everything when id is empty. Returns the number of failures.
    int restore( const QString& id );
    void clearCache();

    struct Snapshot
    {
        Detection machine;
        QVector<Setting> catalogue;
        QMap<QString, SettingState> states;
        bool canRestore = false;
        bool highPriority = false;
    };
    // fullDetection also samples the processes, which takes a second.
    Snapshot snapshot( const Options& options, bool fullDetection );

    void log( LogEntry entry );
    QString optionsFile() const;
    QString logFile() const;
    QString backupFolder() const;
    // Newest last.
    QVector<LogEntry> recentLog( int count ) const;

private:
    void step( const QString& text );
    bool elevateFor( const QVector<Target>& targets );

    QString m_folder;
    SystemPlatform m_platform;
    Engine m_engine;
    Detection m_machine;
};

// Entry point of the instance that waits for SteamVR to close, then applies
// ("apply:id,id") or undoes ("restore:id" or "restore:") its settings.
int runSteamVrJob( const QString& job, const QString& settingsFolder );

Options loadOptions( const QString& file );
bool saveOption( const QString& file,
                 const QString& name,
                 const QJsonValue& value );
} // namespace vrchat_performance
