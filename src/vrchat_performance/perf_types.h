#pragma once
#include <QJsonObject>
#include <QJsonValue>
#include <QString>
#include <QStringList>
#include <QVector>
#include <functional>

// "VRChat PCVR" module: one-click system settings for VRChat over a PCVR
// streaming headset. See docs/vrchat-pcvr.md.
namespace vrchat_performance
{
// Everything the module can change is a Target: a place holding one value.
// A value is a QJsonValue so it can go straight into the backup manifest:
// Null means "absent", Undefined means "could not be read".
enum class Kind
{
    PowerScheme, // path = scheme GUID, value = true when it exists
    PowerValue, // path = scheme GUID, name = "<subgroup>/<setting>"
    PowerActive, // value = GUID of the active scheme
    Registry, // path = "HKLM\\..." or "HKCU\\...", name = value name
    NvProfile, // value = true when vrchat.exe is bound to a driver profile
    NvSetting, // name = "0x1057EB71", value = DWORD
    JsonFile, // path = file, value = true when it exists
    JsonKey, // path = file, name = "a/b"
};

struct Target
{
    Kind kind = Kind::Registry;
    QString path = {};
    QString name = {};

    bool operator==( const Target& ) const = default;
    // Readable form for the log: the registry value, the powercfg setting...
    QString text() const;
    QJsonObject toJson() const;
    static bool fromJson( const QJsonObject& object, Target* out );
};

bool sameValue( const QJsonValue& a, const QJsonValue& b );
QString valueText( const QJsonValue& value );

// Machine-wide places need an administrator; the rest belongs to the user.
bool needsElevation( const Target& target );
// Only these places may ever be written by the elevated helper.
bool allowedElevated( const Target& target, const QJsonValue& value );

// What a setting wants at a target. Computed from the current value so that
// other data at the same place is kept.
struct Wanted
{
    Target target;
    std::function<QJsonValue( const QJsonValue& )> desired;
};

enum class Risk
{
    Safe,
    Moderate
};

struct Setting
{
    QString id;
    QString block; // "power", "nvidia", "vrchat" or "steamvr"
    QString title;
    QString description;
    QString details;
    QString impact;
    Risk risk = Risk::Safe;
    bool inSafePreset = false;
    bool inMaxPreset = true;
    QString targetText; // target state, in words
    QString notApplicable; // reason, empty when applicable
    QVector<Wanted> wanted;
    bool restart = false; // takes effect after a Windows restart
    // Never written while one of these programs runs.
    QStringList blockedBy;
    // Current values in words, valueText() when not set.
    std::function<QString( const QVector<QJsonValue>& )> describe;
};

struct GpuInfo
{
    QString name;
    quint32 vendor = 0;
    quint64 vram = 0;
    bool integrated = false;
    QString driver;
};

struct ProcessLoad
{
    QString name;
    double cpu = 0.0; // percent of the whole CPU
};

struct Detection
{
    bool windows = false;
    bool elevated = false;
    QString osName;
    int build = 0;

    QString activePlan;
    QString activePlanName;
    QString ultimatePlan; // empty when no copy of the plan exists yet
    bool ryzenPlan = false;

    QString cpuName;
    QString cpuVendor; // "AMD", "Intel" or empty
    int cores = 0;
    int threads = 0;
    bool x3d = false;
    // Two CCDs with V-Cache on one: Windows must be able to park the other.
    bool dualCcdX3d = false;
    bool amdChipsetDriver = false;

    QVector<GpuInfo> gpus;
    bool nvidia = false;
    bool nvapi = false;
    bool igpu = false;

    bool wifiAdapter = false;
    QString network; // "ethernet", "wifi" or empty
    QString networkName;

    QString steamPath;
    QString vrchatExe;
    QString vrserverExe;
    QString vrcompositorExe;
    QString steamVrSettings;
    QJsonObject steamVrDefaults; // "steamvr" section shipped with SteamVR
    // Names in the user's own "steamvr" section
    QStringList steamVrUserKeys;
    QString vrchatConfig;
    double cacheDriveFreeGb = 0.0;

    QString picoFolder;
    QStringList picoFiles;

    QStringList dxCacheFolders;
    double dxCacheMb = 0.0;

    bool steamVrRunning = false;
    bool vrchatRunning = false;
    bool picoRunning = false;

    QVector<ProcessLoad> topProcesses;
    double cpuLoad = 0.0;
    double cpuBackground = 0.0; // without VRChat
    double ramTotalGb = 0.0;
    double ramUsedPercent = 0.0;
};

// User choices of the module.
struct Options
{
    int cacheSizeGb = 40;
    int cacheExpiryDays = 60;
    int renderScalePercent = 100;
};

// Reads and writes targets. Replaced by an in-memory one in the tests.
class Platform
{
public:
    virtual ~Platform() = default;
    virtual QJsonValue read( const Target& target, QString* error ) = 0;
    // Null removes the value. Returns false and fills error on failure.
    virtual bool write( const Target& target,
                        const QJsonValue& value,
                        QString* error ) = 0;
    virtual bool isElevated() = 0;
    virtual bool processRunning( const QString& exeName ) = 0;
};

} // namespace vrchat_performance
