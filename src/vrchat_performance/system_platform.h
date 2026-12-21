#pragma once
#include "perf_types.h"
#include <memory>

namespace vrchat_performance
{
class ElevatedHelper;

// The real machine. Writes that need an administrator go through the helper
// when the application itself isn't elevated.
class SystemPlatform : public Platform
{
public:
    SystemPlatform();
    ~SystemPlatform() override;
    SystemPlatform( const SystemPlatform& ) = delete;
    SystemPlatform& operator=( const SystemPlatform& ) = delete;

    QJsonValue read( const Target& target, QString* error ) override;
    bool write( const Target& target,
                const QJsonValue& value,
                QString* error ) override;
    bool isElevated() override;
    bool processRunning( const QString& exeName ) override;

    // Asks Windows for administrator rights, once. False when refused.
    bool startHelper( QString* error );
    void stopHelper();
    bool createRestorePoint( QString* error );

private:
    std::unique_ptr<ElevatedHelper> m_helper;
};

// Copies and exports next to the manifest: registry keys, power plan, the
// configuration files and the NVIDIA profile.
bool exportBackup( const Detection& machine,
                   const QString& folder,
                   QStringList* notes,
                   QString* error );

// Everything the page shows about the PC. Read only.
Detection detectMachine();
// Processes by CPU use over a short sample, and memory use.
void measureLoad( Detection* machine );

// Asks SteamVR to close, the same way as closing its window.
bool closeSteamVr();

struct CacheResult
{
    double freedMb = 0.0;
    int removed = 0;
    int skipped = 0; // in use by a running program
};
CacheResult clearShaderCache( const QStringList& folders );

enum class PriorityResult
{
    NotRunning,
    AlreadySet,
    Set,
    Refused,
};
// Raises VRChat to High from outside. Never opens its memory.
PriorityResult raiseVrchatPriority( QString* error );

} // namespace vrchat_performance
