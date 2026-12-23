#include <string>
#include <chrono>
#include <thread>
#include <openvr.h>
#include "openvr_init.h"
#include <QtLogging>
#include <QtDebug>
#include "../openvr/ivrinput_manifest.h"

namespace openvr_init
{
bool initializeProperly( const OpenVrInitializationType initType )
{
    auto initializationType = vr::EVRApplicationType::VRApplication_Other;
    if ( initType == OpenVrInitializationType::Overlay )
    {
        initializationType = vr::EVRApplicationType::VRApplication_Overlay;
    }
    else if ( initType == OpenVrInitializationType::Utility )
    {
        initializationType = vr::EVRApplicationType::VRApplication_Utility;
    }

    auto initError = vr::VRInitError_None;
    vr::VR_Init( &initError, initializationType );
    if ( initError != vr::VRInitError_None )
    {
        if ( initError == vr::VRInitError_Init_HmdNotFound
             || initError == vr::VRInitError_Init_HmdNotFoundPresenceFailed )
        {
            // In particular in some setups these errors are thrown while
            // nothing is wrong with their setup presumably this is some sort of
            // race condition
            qWarning() << "HMD not Found During Startup";
            qWarning() << "steamvr error: "
                              + std::string(
                                  vr::VR_GetVRInitErrorAsEnglishDescription(
                                      initError ) );
            return false;
        }
        qCritical() << "Failed to initialize OpenVR: "
                           + std::string(
                               vr::VR_GetVRInitErrorAsEnglishDescription(
                                   initError ) );
        return false;
    }

    qInfo() << "OpenVR initialized successfully.";
    return true;
}

// The interfaces used without checking for null everywhere in the application.
bool requiredInterfacesAvailable( const OpenVrInitializationType initType )
{
    if ( initType == OpenVrInitializationType::Utility )
    {
        return vr::VRApplications() != nullptr;
    }
    return vr::VRSystem() && vr::VRSettings() && vr::VROverlay()
           && vr::VRApplications() && vr::VRChaperone()
           && vr::VRChaperoneSetup() && vr::VRInput();
}

bool tryToInitialize( const OpenVrInitializationType initType,
                      const int attempt )
{
    const bool success = initializeProperly( initType );

    // Check whether OpenVR is too outdated
    for ( const auto* const version : { vr::IVRSystem_Version,
                                        vr::IVRSettings_Version,
                                        vr::IVROverlay_Version,
                                        vr::IVRApplications_Version,
                                        vr::IVRChaperone_Version,
                                        vr::IVRChaperoneSetup_Version,
                                        vr::IVRCompositor_Version,
                                        vr::IVRNotifications_Version,
                                        vr::IVRInput_Version } )
    {
        if ( !vr::VR_IsInterfaceVersionValid( version ) )
        {
            // as of 5.8.1 Based on some information from valve, if ANY
            // interface fails to load we should have issues. we will
            // re-initialize a few times if that is the case and hope that fixes
            // things
            qWarning() << "OpenVR version is invalid: Interface version "
                       << version << " not found. attempt number: " << attempt;
            return false;
        }
    }
    return success;
}

bool initializeOpenVR( const OpenVrInitializationType initType )
{
    constexpr int k_attempts = 4;
    for ( int attempt = 1; attempt <= k_attempts; ++attempt )
    {
        if ( attempt > 1 )
        {
            qWarning() << "An error occured on initialization of "
                          "openvr/steamvr, attempt"
                       << attempt << "of" << k_attempts;
            // Sleep duration is an attempt to hopefully alleviate a possible
            // race condition in steamvr
            std::this_thread::sleep_for( std::chrono::seconds( 5 ) );
        }
        // 5.8.1 Unknown if VR shutdown needs to be callled if vr init fails
        if ( tryToInitialize( initType, attempt ) )
        {
            return true;
        }
    }

    if ( requiredInterfacesAvailable( initType ) )
    {
        qCritical() << "initialization errors persist proceeding anyways";
        return true;
    }
    qCritical() << "OpenVR could not be initialized.";
    return false;
}

} // namespace openvr_init
