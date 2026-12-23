#pragma once

namespace openvr_init
{
enum class OpenVrInitializationType
{
    Overlay,
    Utility,
};

// Tries a few times. Returns false when the interfaces the application can't
// work without are still missing: calling any of them would crash.
[[nodiscard]] bool initializeOpenVR( const OpenVrInitializationType initType );

} // namespace openvr_init
