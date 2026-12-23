<div align="center">

# OVR Advanced Settings V2

**A control center for SteamVR: performance, diagnostics, playspace, audio, controllers and profiles in one overlay.**

[![Release](https://img.shields.io/github/v/release/yzen9/OpenVR-AdvancedSettings-V2?label=release)](https://github.com/yzen9/OpenVR-AdvancedSettings-V2/releases/latest)
![Platforms](https://img.shields.io/badge/platforms-Windows%20x64%20%7C%20Linux%20x64%20%7C%20Linux%20arm64-informational)
![License](https://img.shields.io/badge/license-GPL--3.0-informational)
![Qt](https://img.shields.io/badge/Qt-6-informational)

[Download](#download) · [Quick start](#quick-start) · [Guides](#guides) · [Screenshots](#screenshots) · [Contact](#contact)

![Dashboard](docs/screenshots/v2/01-dashboard.png)

</div>

## About

OVR Advanced Settings V2 is maintained by **Yzen**. It is a new generation of
[OpenVR Advanced Settings](https://github.com/OpenVR-Advanced-Settings/OpenVR-AdvancedSettings),
the open-source overlay that adds advanced options to the SteamVR dashboard.

Version 2 keeps every feature of 6.2.4 and adds:

- **A redesigned interface** made for reading in a headset: nine clear
  sections, large targets, controller and keyboard focus, Dark, Light and
  AMOLED themes, an accent color of your choice and adjustable sizes.
- **Real performance tools**: live frame rate and CPU/GPU frame times from the
  SteamVR compositor, a frame-time chart against your frame budget, rendering
  presets, resolution, motion smoothing and refresh rate.
- **Diagnostics and recovery**: health checks, device tracking and battery
  state, a readable error log, diagnostic reports, automatic backups,
  restore, per-section reset and Safe Mode.
- **Global profiles** that switch your whole setup at once (gaming,
  simulation, social VR, general use), with import and export.

Nothing in the app is simulated: every number comes from SteamVR, and options
your headset doesn't support are hidden.

## Download

Get the latest version from the
[releases page](https://github.com/yzen9/OpenVR-AdvancedSettings-V2/releases/latest).

| Platform | Installer | Portable |
|---|---|---|
| Windows 10/11 x64 | `AdvancedSettings-<version>-windows-x64-setup.exe` | `AdvancedSettings-<version>-windows-x64.zip` |
| Linux x64 (Debian, Ubuntu…) | `openvr-advancedsettings_<version>_amd64.deb` | `AdvancedSettings-<version>-linux-x64.tar.gz` |
| Linux arm64 | `openvr-advancedsettings_<version>_arm64.deb` | `AdvancedSettings-<version>-linux-arm64.tar.gz` |

There is no 32-bit Windows build because SteamVR only runs on 64-bit Windows.

> **Windows SmartScreen.** The executable and installer are signed in the
> name of Yzen with a self-signed certificate. Windows shows the publisher but
> may still display "Windows protected your PC" the first time. Click
> *More info*, then *Run anyway*.

> **Already using the Steam version?** Uninstall it first. Both versions use
> the same SteamVR overlay key and can't run at the same time.

## Quick start

### Windows, installer

1. Close SteamVR.
2. Run `AdvancedSettings-<version>-windows-x64-setup.exe` and follow the steps.
   The installer registers the overlay with SteamVR.
3. Start SteamVR. Advanced Settings starts with it and appears as a tab at the
   bottom of the SteamVR dashboard.

### Windows, portable

1. Unpack the `.zip` wherever you like.
2. Start SteamVR, then run `AdvancedSettings.exe` once. It registers itself
   and will start with SteamVR from now on (you can turn this off in
   *Settings*).

To update a portable install, close SteamVR, replace the folder, then run
`AdvancedSettings.exe` once.

### Linux

**Debian and Ubuntu**

```sh
sudo apt install ./openvr-advancedsettings_<version>_amd64.deb
AdvancedSettings
```

The app is installed in `/opt/openvr-advancedsettings`, with an
`AdvancedSettings` command and a menu entry. Run it once while SteamVR is
running to register it.

**Other distributions**

```sh
tar xf AdvancedSettings-<version>-linux-x64.tar.gz
./AdvancedSettings-<version>-linux-x64/bin/AdvancedSettings
```

You need PipeWire, X11, the C/C++ runtime, Vulkan/OpenGL drivers and SteamVR.

### Opening the app

- **In VR:** open the SteamVR dashboard and select the Advanced Settings tab.
- **On the desktop:** turn on *Settings > Desktop window*, or start the app
  with `--desktop-mode`.

## Screenshots

| | |
|---|---|
| ![Dashboard](docs/screenshots/v2/01-dashboard.png) | ![Performance](docs/screenshots/v2/02-performance.png) |
| **Dashboard**: frame timing, headset, devices, checks, profiles | **Performance**: live frame times, presets, resolution, refresh rate |
| ![Visuals](docs/screenshots/v2/03-visuals.png) | ![Diagnostics](docs/screenshots/v2/04-diagnostics.png) |
| **Visuals**: theme, accent, layout, readability | **Diagnostics**: health checks and environment |
| ![Devices](docs/screenshots/v2/05-devices.png) | ![Controllers](docs/screenshots/v2/06-controllers.png) |
| **Devices**: tracking state and batteries | **Controllers**: battery, vibration test, bindings |
| ![Profiles](docs/screenshots/v2/07-profiles.png) | ![Settings](docs/screenshots/v2/08-settings.png) |
| **Profiles**: apply, duplicate, export, import | **Settings**: language, startup, sounds, about |
| ![Light theme](docs/screenshots/v2/09-light.png) | ![AMOLED theme](docs/screenshots/v2/10-amoled.png) |
| Light theme | AMOLED theme |

## What's inside

| Section | What you can do |
|---|---|
| **Dashboard** | See SteamVR, headset, controller and tracker state, refresh rate, resolution, frame rate and frame times at a glance. Jump to problems and apply a profile. The classic home page is under *Quick actions*. |
| **Performance** | Watch frame timing live, pick a rendering preset, set render resolution, motion smoothing, supersample filtering and refresh rate. Session statistics are under *Session statistics*. On Windows, *VRChat PCVR* applies and restores the system settings for VRChat on a streaming headset. |
| **Visuals** | Theme, surface tint, accent color, card style, density, corner radius, text size, control size, animations, overlay width and opacity, notifications. Headset brightness and color are under *Headset display*. |
| **Diagnostics** | Health checks, tracked devices, connection events, warning and error log, diagnostic report, backups, restore, section reset, Safe Mode. |
| **Playspace** | Space drag, space turn, gravity, height and floor adjustment, orientation, rotation, chaperone and proximity warnings. |
| **Audio** | Playback and microphone devices, volumes, audio mirroring, push-to-talk and push-to-mute. |
| **Controllers** | Controller and tracker state with batteries, vibration test, SteamVR bindings, SteamVR input options, keyboard and media utilities, alarm clock. |
| **Profiles** | Create, edit, rename, duplicate, delete, apply, import and export global profiles. |
| **Settings** | Language (automatic from your PC or chosen), start with SteamVR, desktop window, sounds, update check, shortcuts, backups, advanced options, about and credits. |

## Guides

### Get smoother frame rates

1. Open **Performance** while your game runs. Look at *GPU frame time* and
   *CPU frame time* against the dashed *frame budget* line in the chart.
2. If the GPU line sits above the budget, choose the **Performance** preset or
   lower *Render resolution*. If the CPU line is the problem, lowering the
   resolution won't help: reduce in-game settings that load the CPU instead.
3. Keep **Motion smoothing** on as a safety net if your headset supports it.
4. If your headset offers several refresh rates, a lower one gives each frame
   more time. The new rate may need a SteamVR restart; the app tells you when.

The *Assessment* under the presets summarizes the current session from the
measured frame times.

### Tune Windows for VRChat on a streaming headset (Windows)

1. Open **Performance > VRChat PCVR**. *This PC* lists what was detected and
   alerts you about Wi-Fi, background load, memory or the integrated GPU.
2. Select **Simulate** to see in the log what would change, then **Apply
   preset** (*Safe* or *Max*), or use the switch of each setting. Windows asks
   for administrator rights on the desktop screen for machine-wide settings.
3. Every previous value is saved first and every new value is read back.
   **Restore** puts everything back. SteamVR settings are written once
   SteamVR is closed.

Nothing in VRChat's game files or memory is touched. Details, the full list
of settings and how to check them by hand: [docs/vrchat-pcvr.md](docs/vrchat-pcvr.md).

### Use profiles

- Built-in profiles: **Gaming**, **Simulation**, **VRChat & social** and
  **General use**. Built-in profiles can't be edited; select *Duplicate* to
  make your own version.
- *New profile* captures the current settings for the sections you choose
  (rendering, refresh rate, appearance, chaperone, locomotion, linked video,
  chaperone and audio profiles).
- *Export* writes a `.ovrasprofile.json` file to
  `Documents/OVR Advanced Settings/Profiles`. Put files from friends in that
  folder and select *Refresh* to import them. Imported values are checked and
  limited to safe ranges.
- A backup is made before every profile is applied.

### Back up and restore your settings

- **Diagnostics > Backups & recovery > Back up now** saves a copy at any time.
  Turn on the daily automatic backup to keep the ten most recent copies.
- *Restore* and *Reset a section* take effect at the next start, so nothing
  changes under your feet while SteamVR runs.
- If the settings file is ever damaged, the app recovers the newest readable
  backup on its own and tells you in Diagnostics.

### Troubleshoot

1. Open **Diagnostics > Health**. Each check says what is wrong, and *Fix*
   appears when the app can correct it.
2. **Diagnostics > Devices** shows the tracking state and battery of every
   device, plus connections and disconnections during the session.
3. If the app misbehaves after a change, turn on **Safe Mode** for the next
   start (or start with `--safe-mode`). It skips automatic chaperone profiles
   and per-game bindings once.
4. **Export report** writes a text file with versions, devices, checks and
   recent errors. Attach it when you ask for help.

### Bindings and keyboard

Controller shortcuts such as space drag, space turn and push-to-talk are
SteamVR bindings: **Controllers > Devices > Edit** opens SteamVR's binding
interface.

- [SteamVR input guide](docs/SteamVRInputGuide.md)
- [Keyboard input guide](docs/keyboard_input_guide.md)
- [Lighthouse pairing cheat sheet](docs/pairing_guide.md)
- [Default bindings and page-by-page reference from version 6](docs/legacy-readme.md)

## Command-line options

| Option | Effect |
|---|---|
| `--desktop-mode` | Opens a desktop window only, not the VR overlay. |
| `--safe-mode` | Starts without the automatic chaperone profile and per-game bindings. |
| `--force-no-sound` | Turns interface sounds off. |
| `--force-no-manifest` | Doesn't use the `.vrmanifest`. |
| `--force-install-manifest` | Registers the app with SteamVR and autostart, then exits. Use it if autostart stops working. |
| `--force-remove-manifest` | Unregisters the app from SteamVR, then exits. The Windows uninstaller does this for you. |
| `--reset-steamvr-settings` | Resets the SteamVR settings the app changes to SteamVR's defaults. |

Settings are stored in `%APPDATA%\AdvancedSettings-Team\` on Windows and
`~/.config/AdvancedSettings-Team/` on Linux. Options that only exist in the
`.ini` file are listed in the [version 6 reference](docs/legacy-readme.md#ini-file-options).

## Uninstall

- **Windows installer:** *Settings > Apps > OpenVR Advanced Settings >
  Uninstall*. The overlay is unregistered from SteamVR.
- **Windows portable:** run `AdvancedSettings.exe --force-remove-manifest`,
  then delete the folder.
- **Debian/Ubuntu:** run `AdvancedSettings --force-remove-manifest`, then
  `sudo apt remove openvr-advancedsettings`.

Your settings and logs stay in the folders above; delete them for a clean
removal.

## Languages

English, French, Spanish, Russian, Japanese, Simplified Chinese and Traditional
Chinese. The app follows your system language; change it in *Settings*.

## Build from source

See [docs/building.md](docs/building.md). In short, with Qt 6, CMake and
Ninja installed:

```sh
cmake --preset linux-clang-Release        # or x64-Release on Windows
cmake --build --preset linux-clang-Release
```

Unit tests: configure with `-DOVRAS_BUILD_TESTS=ON`, build `tst_v2logic`, run
`ctest`. Design notes and the code map are in [docs/v2.md](docs/v2.md), and
the changes are listed in [docs/release-notes.md](docs/release-notes.md) (2.1.1),
[docs/release-notes-2.1.0.md](docs/release-notes-2.1.0.md) (2.1.0),
[docs/release-notes-2.0.0.md](docs/release-notes-2.0.0.md) (2.0.0, every change since 6.2.4) and
[docs/patch-notes.md](docs/patch-notes.md).

## Contact

Made by **Yzen**.

- Discord: [Yzen](https://discord.com/users/958384042288496640)
- Other networks: [guns.lol/yzenvrc](https://guns.lol/yzenvrc)
- Bugs and ideas: [GitHub issues](https://github.com/yzen9/OpenVR-AdvancedSettings-V2/issues)

## Credits and license

OVR Advanced Settings V2 is free software under the
[GNU General Public License v3.0](LICENSE). It is based on
[OpenVR Advanced Settings](https://github.com/OpenVR-Advanced-Settings/OpenVR-AdvancedSettings)
by its contributors, whose history is kept in this repository.

- Interface icons: [Uicons by Flaticon](https://www.flaticon.com/uicons)
- Brand logos: [Simple Icons](https://simpleicons.org) (CC0 1.0); logos are
  trademarks of their owners
- Typeface: [Inter](https://github.com/rsms/inter) (SIL Open Font License 1.1)
- CJK typeface: [Noto Sans CJK](https://github.com/notofonts/noto-cjk) (SIL OFL 1.1)
- Version 6 page icons: [Material Symbols](https://fonts.google.com/icons) (Apache 2.0)
- [OpenVR SDK](https://github.com/ValveSoftware/openvr) by Valve (BSD 3-Clause)

The full list is in [THIRD_PARTY_NOTICES.md](THIRD_PARTY_NOTICES.md).
