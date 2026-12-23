#include "ovr_application_wrapper.h"
#include <QtLogging>
#include <QtDebug>
namespace ovr_application_wrapper
{
std::string getSceneAppID()
{
    const auto pid = vr::VRApplications()->GetCurrentSceneProcessId();
    if ( pid == 0 )
    {
        return "";
    }
    char key[vr::k_unMaxApplicationKeyLength] = {};
    const auto error = vr::VRApplications()->GetApplicationKeyByProcessId(
        pid, key, vr::k_unMaxApplicationKeyLength );
    if ( error != vr::VRApplicationError_None )
    {
        // Called every second by the Performance page, report a process once
        static uint32_t lastUnknownPid = 0;
        if ( pid != lastUnknownPid )
        {
            lastUnknownPid = pid;
            qWarning() << "Could not get the app ID of process" << pid << ":"
                       << vr::VRApplications()
                              ->GetApplicationsErrorNameFromEnum( error );
        }
        return "";
    }
    return key;
}

} // namespace ovr_application_wrapper
