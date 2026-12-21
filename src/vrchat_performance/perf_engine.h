#pragma once
#include "perf_types.h"
#include <QDateTime>
#include <QMap>
#include <functional>

namespace vrchat_performance
{
enum class Status
{
    Applied,
    NotApplied,
    NotApplicable,
    Unverified, // the current value couldn't be read back
};

struct SettingState
{
    Status status = Status::NotApplied;
    QString current;
    QString message;
    bool restorable = false; // the module changed it and can undo it
};

struct LogEntry
{
    QDateTime time;
    QString action; // "apply", "restore", "simulate", "info"
    QString title;
    QString target;
    QString before;
    QString after;
    bool ok = true;
    QString message;

    // One line of the log file, and back.
    QString toLine() const;
    static bool fromLine( const QString& line, LogEntry* out );
};

enum class Outcome
{
    Applied,
    AlreadySet,
    NotApplicable,
    Blocked, // a program that must be closed is running
    Unverified,
    Failed,
};

// Applies settings, checks them and undoes them. Knows nothing about Windows:
// every read and write goes through the Platform.
class Engine
{
public:
    using Results = QMap<QString, Outcome>;

    Engine( Platform& platform, const QString& backupRoot );

    // Called for every line of the log.
    std::function<void( const LogEntry& )> onLog;
    // Called with the number of steps done and their total.
    std::function<void( int, int )> onProgress;
    // Adds copies and exports to the backup folder. Runs before any write.
    std::function<bool( const QString& folder, QString* error )> onBackup;

    SettingState state( const Setting& setting );

    // Applies the given settings. With dryRun nothing is written anywhere,
    // not even a backup folder.
    Results apply( const QVector<Setting>& settings, bool dryRun );

    // Undoes one setting, or everything when id is empty. Returns the number
    // of targets that could not be put back.
    int restore( const QString& settingId );
    // Targets restore() would write.
    QVector<Target> restoreTargets( const QString& settingId );
    bool canRestore();

    // Folder of the last backup made by apply(), empty when none was needed.
    QString lastBackup() const;

private:
    struct Entry
    {
        QString settingId;
        QString title;
        Target target;
        QJsonValue before;
        QJsonValue after;
        bool restored = false;
    };
    struct Manifest
    {
        QString path;
        QJsonObject header;
        QVector<Entry> entries;
    };

    QString runningBlocker( const Setting& setting );
    QVector<Manifest> loadManifests() const;
    static bool saveManifest( const Manifest& manifest, QString* error );
    // Entries restore() has to handle, oldest value per target, in order.
    static QVector<Entry> pending( const QVector<Manifest>& manifests,
                                   const QString& settingId );
    void log( LogEntry entry );

    Platform& m_platform;
    QString m_root;
    QString m_lastBackup;
};

} // namespace vrchat_performance
