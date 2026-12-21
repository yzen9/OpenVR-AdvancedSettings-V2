// The module only knows Windows. Elsewhere the page is hidden and nothing
// here is ever reached with a real target.
#include "system_platform.h"

namespace vrchat_performance
{
class ElevatedHelper
{
};

SystemPlatform::SystemPlatform() = default;
SystemPlatform::~SystemPlatform() = default;

QJsonValue SystemPlatform::read( const Target&, QString* )
{
    return QJsonValue::Undefined;
}
bool SystemPlatform::write( const Target&, const QJsonValue&, QString* )
{
    return false;
}
bool SystemPlatform::isElevated()
{
    return false;
}
bool SystemPlatform::processRunning( const QString& )
{
    return false;
}
bool SystemPlatform::startHelper( QString* )
{
    return false;
}
void SystemPlatform::stopHelper() {}
bool SystemPlatform::createRestorePoint( QString* )
{
    return false;
}
bool exportBackup( const Detection&, const QString&, QStringList*, QString* )
{
    return false;
}
Detection detectMachine()
{
    return {};
}
void measureLoad( Detection* ) {}
bool closeSteamVr()
{
    return false;
}
CacheResult clearShaderCache( const QStringList& )
{
    return {};
}
PriorityResult raiseVrchatPriority( QString* )
{
    return PriorityResult::NotRunning;
}
} // namespace vrchat_performance
