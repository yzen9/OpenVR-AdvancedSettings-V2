# VRChat PCVR page

Performance > VRChat PCVR applies the Windows, NVIDIA, VRChat and SteamVR
settings that help VRChat on a PC streaming to a headset (PICO 4 with PICO
Connect, Quest with Virtual Desktop or Steam Link, and so on). Each setting
can be applied on its own with its switch, or all at once with
**Apply preset**. Before anything is written the previous value is saved;
after writing, the value is read back; **Restore** puts everything back.

The page is only built on Windows. On Linux it doesn't appear.

## What it never does

VRChat uses Easy Anti-Cheat. The module never touches the game's files,
never opens the VRChat process memory, never injects anything and never uses
Image File Execution Options. The only things it does to VRChat are:

* `SetPriorityClass` on `VRChat.exe` from outside (optional, High at most,
  never Realtime). If Easy Anti-Cheat refuses, the log says so and the module
  doesn't try again until VRChat restarts. The page also offers VRChat's own
  launch option `--process-priority=2` with a Copy button
  ([VRChat launch options](https://docs.vrchat.com/docs/launch-options)).
* Two keys of its user configuration file `config.json`.

It doesn't use `bcdedit`, doesn't turn off Defender, VBS, HVCI or Windows
Update, doesn't stop services, doesn't change the timer resolution and doesn't
delete system files. `localconfig.vdf` (Steam launch options) is never
edited.

## Settings

"Safe" and "Max" are the two presets. A setting is marked Not applicable,
and never written, when the hardware or software it needs isn't found.

| Setting | Where | Value written | Preset |
|---|---|---|---|
| Ultimate Performance power plan | `powercfg /duplicatescheme e9a42b02-d5df-448d-aa00-03f14749eb61` once, under the module's own GUID `7a1c52e4-3b0d-4f6b-9d58-2e61c0a4f3b7`, then activated. An existing copy is reused, found by GUID and stored name, so the display language of Windows doesn't matter. | active plan | Safe |
| AMD Ryzen Balanced | activates `9897998c-92de-4669-853f-b7cd3ecb2790` if the AMD chipset driver installed it. Replaces Ultimate Performance, only offered on X3D processors. | active plan | none |
| Processor at full speed | `SUB_PROCESSOR PROCTHROTTLEMIN` and `PROCTHROTTLEMAX`, mains power | 100, 100 | Safe |
| Aggressive processor boost | `SUB_PROCESSOR be337238-0d82-4146-a960-4f3749d470c7` | 2 | Safe |
| Keep every core awake | `SUB_PROCESSOR 0cc5b647-c1df-4637-891a-dec35c318583` | 100 | Safe |
| USB selective suspend off | `2a737441-1930-4402-8d77-b2bebba308a3 / 48e6b7a6-50f5-4782-a5d4-53bb8f07e226` | 0 | Safe |
| PCI Express power saving off | `SUB_PCIEXPRESS ee12f906-d277-404b-b6da-e5fa1a576df5` | 0 | Safe |
| Wi-Fi power saving off | `19cbb8fa-5279-450e-9fac-8a3d5fedd0c1 / 12bbebe6-58d6-4636-95bb-3217ef867c1a`, only with a Wi-Fi adapter | 0 | Safe |
| Hardware-accelerated GPU scheduling | `HKLM\SYSTEM\CurrentControlSet\Control\GraphicsDrivers\HwSchMode` | 2 | Safe |
| Windows Game Mode | `HKCU\Software\Microsoft\GameBar\AutoGameModeEnabled` | 1 | Safe |
| Power throttling off | `HKLM\SYSTEM\CurrentControlSet\Control\Power\PowerThrottling\PowerThrottlingOff` | 1 | Safe |
| Background game recording off | `HKCU\System\GameConfigStore\GameDVR_Enabled` and `HKCU\Software\Microsoft\Windows\CurrentVersion\GameDVR\AppCaptureEnabled` | 0, 0 | Safe |
| VR on the dedicated graphics card | `HKCU\Software\Microsoft\DirectX\UserGpuPreferences`, one value per full path of `VRChat.exe`, `vrserver.exe`, `vrcompositor.exe`. Other tokens of the value are kept. Only when an integrated GPU is also active. | `GpuPreference=2;` | Safe |
| NVIDIA: prefer maximum performance | profile of `vrchat.exe`, `0x1057EB71` | `0x00000001` | Safe |
| NVIDIA: vertical sync off | profile of `vrchat.exe`, `0x00A879CF` | `0x08416747` | Safe |
| NVIDIA: high quality texture filtering | profile of `vrchat.exe`, `0x00CE2691` | `0xFFFFFFF6` | Safe |
| Larger VRChat cache | `%USERPROFILE%\AppData\LocalLow\VRChat\VRChat\config.json`: `cache_size` (GB, at least 30, at most the free space of the drive) and `cache_expiry_delay` (days, at least 30) | 40 GB, 60 days by default | Safe |
| High priority for VRChat | `vrchat_performance.json` in the settings folder; the overlay then raises `VRChat.exe` to High when it appears | on | Max |
| Motion smoothing off | `steamvr.vrsettings`, `steamvr/motionSmoothing` | false | Safe |
| Interleaved reprojection off | `steamvr/allowInterleavedReprojection`, only if this SteamVR version has it | false | Safe |
| Advanced supersample filtering | `steamvr/allowSupersampleFiltering` | true | Safe |
| Fixed render resolution | `steamvr/supersampleManualOverride` and `steamvr/supersampleScale` | true, 100/120/140/160 % | Max |
| NVIDIA shader cache | deletes the files in `%LOCALAPPDATA%\NVIDIA\DXCache` (and `LocalLow\NVIDIA\PerDriverVersion\DXCache`) that aren't in use. Can't be restored, the cache rebuilds itself. | | Max |

Power values are written to the plan that the preset activates (Ultimate
Performance when it is selected, otherwise the active plan), then the plan is
activated again so Windows reads them.

On Ryzen processors with V-Cache on one of two core groups (7900X3D,
7950X3D, 9900X3D, 9950X3D) the Ultimate Performance plan and "keep every core
awake" are Not applicable: Windows has to park the cores without V-Cache. The
9800X3D has a single group and gets both.

The NVIDIA settings are written through NVAPI (driver settings, `nvapi64.dll`
from the driver). Only the profile containing `vrchat.exe` is changed. If none
exists, a "VRChat" profile is created with `vrchat.exe` in it. Other profiles
and the global profile are never touched. Antialiasing (`0x107EFC5B`) and
anisotropic filtering (`0x10D2BB16`) are read and exported in the backup but
not written, so VRChat keeps control of them. After writing, every value is
read back; a value the driver doesn't know or answers differently is marked
"Not verified" and isn't written again.

`steamvr.vrsettings` is only written while SteamVR is closed. A key is only
written if SteamVR ships it in `SteamVR\resources\settings\default.vrsettings`
or it is already in the user's file; otherwise the setting is Not applicable.
SteamVR only stores values that differ from its defaults, so a value equal to
the default isn't added. Because this overlay runs inside SteamVR, the page
offers **Close SteamVR and finish**: a separate instance of the program waits
up to ten minutes for SteamVR to exit, then saves, writes, checks and logs.

### Read only

* **This PC**: Windows version and build, administrator rights, power plan,
  processor (cores, threads, X3D), every GPU with its driver version (NVIDIA
  driver number such as 617.42), network type of the route to the Internet,
  memory, the paths of VRChat, SteamVR and PICO Connect, the five busiest
  programs.
* **Alerts**: PC on Wi-Fi ("connect the PC by Ethernet, only the headset
  should use Wi-Fi"), processor used more than 25 % by other programs,
  memory above 80 %, active integrated graphics, missing AMD chipset driver.
* **PICO Connect**: PICO Connect has no documented settings file. The module
  only lists, read only, the configuration-like files it finds in
  `%APPDATA%`, `%LOCALAPPDATA%` and the installation folder, and shows the
  recommended values to set by hand (Ultra HD, 150 Mbps, HEVC, interpolation
  off, color enhancement off or standard, frame buffering off, sharpening
  30-40 %, super resolution off, gamma 1.0). Resolution and bitrate apply
  after PICO Connect restarts.
* **In VRChat**: MSAA 4x (8x with GPU headroom), anisotropic filtering Force
  enable, low pixel light count, 10 to 24 avatars shown, Poor and Very Poor
  hidden, particle limiter on, lower PhysBones limits, mirrors off.
* **NVIDIA, to check**: Image Sharpening off, DSR off, shader cache
  unlimited, threaded optimization auto.
* **BIOS**: EXPO/XMP (DDR5-6000 CL30, FCLK 2000 on Ryzen 9000), Resizable
  BAR, PBO and Curve Optimizer to test yourself.

## Administrator rights

Machine-wide settings (power plans, `HKLM`, NVIDIA profiles, restore point)
need an administrator. When they are needed, the program starts a second copy
of itself through the normal Windows prompt (UAC). It shows on the desktop
screen, not in the headset. That copy only accepts the targets and values in
`allowedElevated()` (`src/vrchat_performance/perf_types.cpp`), talks to the
main program over a local pipe, writes no file and exits when the operation is
over. If the prompt is refused, settings that need it are left unchanged and
the rest is applied.

## Backup and restore

Each apply that changes something creates
`<settings folder>\backups\VRChatPerf_YYYYMMDD_HHMMSS\` containing:

* `manifest.json`: every target with its previous value (`null` when the key
  or value didn't exist) and the new value;
* `.reg` exports of the registry keys involved;
* `power-plan.pow`, the export of the active plan (`powercfg /export`);
* copies of `config.json` (VRChat) and `steamvr.vrsettings`;
* `nvidia-vrchat-profile.json`, the relevant values of the VRChat profile.

The settings folder is `%APPDATA%\AdvancedSettings-Team` on Windows. If the
backup can't be written, nothing is changed.

**Restore** reads every manifest, takes for each target the oldest value that
was never restored, and writes it back: values that didn't exist are deleted
again, the duplicated power plan is deleted if the module created it, the
NVIDIA profile is deleted if the module created it and nothing else is in it,
`config.json` is deleted if the module created it and it is empty again.
Turning one switch off restores only that setting. A setting that was already
at its target before the module ran has nothing to restore.

The **Windows restore point** option runs `Checkpoint-Computer` before the
preset. Windows makes at most one every 24 hours and needs System Protection;
the log tells when no point was created.

Manual restore without the program: double-click the `.reg` files, import
the plan with `powercfg /import power-plan.pow` and activate it, copy the
JSON files back with SteamVR and VRChat closed.

## Simulate

**Simulate** reads everything and lists in the log what would change, with
the current and new value. It writes nothing: no setting, no backup folder,
no line in the log file.

## Log

Every operation is written to `VRChatPerformance.log` in the settings folder
(rotated at 1 MB) and shown at the bottom of the page: time, action,
setting, target (registry value, power setting, file key or NVIDIA setting
ID), previous value, new value, result and message.

## Checking by hand

* Power plan: `powercfg /list`, `powercfg /query SCHEME_CURRENT SUB_PROCESSOR`
* Registry: `reg query "HKLM\SYSTEM\CurrentControlSet\Control\GraphicsDrivers" /v HwSchMode`
* GPU choice: Settings > System > Display > Graphics
* NVIDIA: NVIDIA Profile Inspector, profile containing `vrchat.exe`
* SteamVR: `Steam\config\steamvr.vrsettings`, section `steamvr`
* VRChat: `%USERPROFILE%\AppData\LocalLow\VRChat\VRChat\config.json`

## What couldn't be verified

* **NVIDIA writes**: the setting IDs and values come from NVIDIA's public
  `NvApiDriverSettings.h` ([NVIDIA/nvapi](https://github.com/NVIDIA/nvapi))
  and match the 617.42 export. The build machines have no NVIDIA card, so the
  NVAPI writes have only been compiled, not run. The page reads every value
  back and shows "Not verified" when the driver disagrees. Check once with
  NVIDIA Profile Inspector.
* **SteamVR keys**: `motionSmoothing`, `allowSupersampleFiltering`,
  `supersampleManualOverride` and `supersampleScale` are in the OpenVR SDK
  headers. `allowInterleavedReprojection` isn't, and recent SteamVR versions
  may not have it; the page checks the installed `default.vrsettings`.
* **PICO Connect**: no documented settings file, so nothing is written. No
  reference screenshots are included because none are published by PICO.
* **Priority**: Easy Anti-Cheat may refuse a priority change from outside;
  the launch option is the documented alternative.

## Code

| File | Role |
|---|---|
| `src/vrchat_performance/perf_types.*` | Targets, settings, detection data, elevation allow list. |
| `src/vrchat_performance/perf_constants.h` | Every GUID, registry name and NVIDIA ID. |
| `src/vrchat_performance/perf_catalogue.*` | The settings, their texts and when they apply. |
| `src/vrchat_performance/perf_engine.*` | Backup, apply, read back, restore, simulate, log lines. Platform independent. |
| `src/vrchat_performance/perf_session.*` | One operation with detection, elevation and log file; the wait-for-SteamVR instance. |
| `src/vrchat_performance/system_platform_win.cpp` | Registry, power plans, files, processes. |
| `src/vrchat_performance/machine_info_win.cpp` | Detection of the PC. |
| `src/vrchat_performance/nvidia_profile_win.*` | NVAPI driver settings. |
| `src/vrchat_performance/elevated_helper_win.*` | Administrator copy and restore point. |
| `src/vrchat_performance/json_file.*` | Safe JSON merges, `libraryfolders.vdf`, GPU preference tokens. |
| `src/tabcontrollers/VRChatTabController.*` | Controller of the page. |
| `src/res/qml/v2/VRChatPage.qml` | The page. |
| `test/vrchat_performance/tst_vrchat_performance.cpp` | Tests. |

## Tests

```sh
cmake --preset linux-clang-Debug -DOVRAS_BUILD_TESTS=ON
cmake --build --preset linux-clang-Debug --target tst_vrchat_performance
ctest --test-dir out/build/linux-clang-Debug --output-on-failure
```

They run against an in-memory machine and real files in a temporary folder:
each setting is checked before, after applying and after restoring (the
machine must be exactly as before), simulate writes nothing, applying twice
writes nothing the second time and creates one backup, a failing setting
doesn't stop the others, unreadable values are never written, SteamVR running
blocks its file, JSON files are merged and invalid ones left alone, the cache
never exceeds the free space, the elevated copy refuses anything outside its
list. On Windows, `OVRAS_TEST_SYSTEM=1` also applies the power and registry
settings to the real machine and restores them; the CI does this on its
disposable runner.
