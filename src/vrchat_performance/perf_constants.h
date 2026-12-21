#pragma once

// Identifiers the module writes to. Everything here is documented by its
// vendor; the elevated helper refuses anything that isn't in these lists.
namespace vrchat_performance
{
// Power plans. The template is hidden on most systems, so the module copies
// it once under a GUID of its own: running twice can't create a second copy.
constexpr auto k_ultimateTemplate = "e9a42b02-d5df-448d-aa00-03f14749eb61";
constexpr auto k_ownUltimatePlan = "7a1c52e4-3b0d-4f6b-9d58-2e61c0a4f3b7";
constexpr auto k_ryzenBalancedPlan = "9897998c-92de-4669-853f-b7cd3ecb2790";

// "<subgroup>/<setting>"
constexpr auto k_procMin = "54533251-82be-4824-96c1-47b60b740d00/"
                           "893dee8e-2bef-41e0-89c6-b55d0929964c";
constexpr auto k_procMax = "54533251-82be-4824-96c1-47b60b740d00/"
                           "bc5038f7-23e0-4960-96da-33abaf5935ec";
constexpr auto k_boostMode = "54533251-82be-4824-96c1-47b60b740d00/"
                             "be337238-0d82-4146-a960-4f3749d470c7";
constexpr auto k_coreParking = "54533251-82be-4824-96c1-47b60b740d00/"
                               "0cc5b647-c1df-4637-891a-dec35c318583";
constexpr auto k_usbSuspend = "2a737441-1930-4402-8d77-b2bebba308a3/"
                              "48e6b7a6-50f5-4782-a5d4-53bb8f07e226";
constexpr auto k_pcieLinkState = "501a4d13-42af-4429-9fd1-a8218c268e20/"
                                 "ee12f906-d277-404b-b6da-e5fa1a576df5";
constexpr auto k_wifiSaving = "19cbb8fa-5279-450e-9fac-8a3d5fedd0c1/"
                              "12bbebe6-58d6-4636-95bb-3217ef867c1a";
constexpr const char* k_powerValues[]
    = { k_procMin,    k_procMax,       k_boostMode, k_coreParking,
        k_usbSuspend, k_pcieLinkState, k_wifiSaving };

struct RegistryName
{
    const char* path;
    const char* name;
};
constexpr RegistryName k_hags{
    "HKLM\\SYSTEM\\CurrentControlSet\\Control\\GraphicsDrivers",
    "HwSchMode"
};
constexpr RegistryName k_powerThrottling{
    "HKLM\\SYSTEM\\CurrentControlSet\\Control\\Power\\PowerThrottling",
    "PowerThrottlingOff"
};
constexpr RegistryName k_machineRegistry[] = { k_hags, k_powerThrottling };

constexpr RegistryName k_gameMode{ "HKCU\\Software\\Microsoft\\GameBar",
                                   "AutoGameModeEnabled" };
constexpr RegistryName k_gameDvr{ "HKCU\\System\\GameConfigStore",
                                  "GameDVR_Enabled" };
constexpr RegistryName k_appCapture{
    "HKCU\\Software\\Microsoft\\Windows\\CurrentVersion\\GameDVR",
    "AppCaptureEnabled"
};
constexpr auto k_gpuPreferences
    = "HKCU\\Software\\Microsoft\\DirectX\\UserGpuPreferences";

// NVIDIA driver settings, from NvApiDriverSettings.h (github.com/NVIDIA/nvapi)
constexpr auto k_nvPowerMode = "0x1057EB71"; // PREFERRED_PSTATE_ID
constexpr double k_nvPowerPreferMax = 0x00000001;
constexpr auto k_nvVsync = "0x00A879CF"; // VSYNCMODE_ID
constexpr double k_nvVsyncForceOff = 0x08416747;
constexpr auto k_nvTextureQuality = "0x00CE2691"; // QUALITY_ENHANCEMENTS_ID
constexpr double k_nvTextureHighQuality = 0xFFFFFFF6;
constexpr const char* k_nvWritable[]
    = { k_nvPowerMode, k_nvVsync, k_nvTextureQuality };
// Read only: should stay "application-controlled" (0)
constexpr auto k_nvAntialiasing = "0x107EFC5B"; // AA_MODE_SELECTOR_ID
constexpr auto k_nvAnisotropic = "0x10D2BB16"; // ANISO_MODE_SELECTOR_ID
// Value of NvProfile when a "VRChat" profile exists without vrchat.exe in it
constexpr auto k_nvProfileOnly = "profile-only";

// VRChat refuses lower values (docs.vrchat.com/docs/configuration-file)
constexpr int k_vrchatCacheMin = 30;

// Settings that depend on SteamVR being closed.
constexpr auto k_steamVrServer = "vrserver.exe";
constexpr auto k_steamVrMonitor = "vrmonitor.exe";
constexpr auto k_vrchatProcess = "VRChat.exe";

// Choices of the module, in the settings folder.
constexpr auto k_optionsFile = "vrchat_performance.json";
constexpr auto k_optionPriority = "highPriority";
} // namespace vrchat_performance
