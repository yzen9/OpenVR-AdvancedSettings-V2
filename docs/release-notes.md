# OpenVR Advanced Settings 2.0.0

Version 2 builds on OpenVR Advanced Settings 6.2.4. Every feature of 6.2.4 is
kept; the pages you know are still there, reached from a new navigation.
Full documentation: [docs/v2.md](v2.md).

## Downloads

| Platform | Installer | Portable |
|---|---|---|
| Windows x64 | `AdvancedSettings-2.0.0-windows-x64-setup.exe` | `AdvancedSettings-2.0.0-windows-x64.zip` |
| Linux x64 | `openvr-advancedsettings_2.0.0_amd64.deb` | `AdvancedSettings-2.0.0-linux-x64.tar.gz` |
| Linux arm64 | `openvr-advancedsettings_2.0.0_arm64.deb` | `AdvancedSettings-2.0.0-linux-arm64.tar.gz` |

There is no 32-bit Windows build because SteamVR only runs on 64-bit Windows.
`AdvancedSettings.exe` and the installer are signed with a certificate in the
name of Yzen. As long as it is not issued by a certificate authority, Windows
shows the publisher but SmartScreen may still ask for confirmation.

## Interface

* New navigation with nine sections: Dashboard, Performance, Visuals,
  Diagnostics, Playspace, Audio, Controllers, Profiles, Settings. The 6.2.4
  pages live under these sections as sub-tabs.
* New design system: sober dark palette, one accent color, semantic colors
  only for state, Inter typeface, 6 px corners, hairline borders, no
  gradients, glows or shadows.
* Dark, Light and AMOLED themes; Graphite, Slate and Neutral surface tints;
  seven accent presets or any hex color; card style; density; corner radius;
  text size; control size; animations on or off.
* Overlay panel width and opacity in the SteamVR dashboard.
* Consistent controls with hover, keyboard and controller focus, pressed,
  disabled and loading states; confirmations for destructive actions; short
  notifications after actions.
* Interface icons from Flaticon UIcons and brand logos from Simple Icons,
  bundled with the app and credited in Settings > About and
  `THIRD_PARTY_NOTICES.md`.

## Performance

* Live frame timing from the SteamVR compositor: application and compositor
  frame rate, GPU and CPU frame time, dropped and reprojected frames.
* Frame-time chart over the last 45 seconds with axes, units, legend and the
  frame budget of the current refresh rate.
* Rendering presets (Automatic, Performance, Balanced, Visual Quality) and an
  assessment of the current session based on measured frame times.
* Render resolution, motion smoothing (only when the headset supports it),
  supersample filtering under Advanced.
* Refresh rate selection limited to the rates the headset reports.
* Statistics are only sampled while the dashboard is open.

## Diagnostics and stability

* Health checks of the configuration and runtime state, with a direct fix
  when one is available.
* Tracked devices with tracking state and battery, and a log of connections,
  disconnections and low batteries.
* Warnings and errors of the session in a readable log, plus a text report
  for support.
* Manual backups, optional daily automatic backups (ten kept), backups before
  every profile apply, restore or reset.
* Restore a backup or reset one section of settings at the next start.
* Atomic settings writes and automatic recovery from a corrupted settings
  file.
* Crash detection and Safe Mode (`--safe-mode` or a switch for the next
  start), which skips automatic profiles and per-game bindings.

## Profiles

* Global profiles that apply rendering, refresh rate, appearance, chaperone,
  locomotion and linked tab profiles at once.
* Four built-in profiles: Gaming, Simulation, VRChat & social, General use.
* Create, rename, edit, duplicate, delete, export and import
  (`.ovrasprofile.json`). Imported files are validated and clamped.

## Controllers

* Left and right controller state with battery, serial number and a
  vibration test; trackers with battery and tracking state.
* Direct access to the SteamVR binding interface and to the keyboard and
  media utilities.

## Packaging and development

* Windows installer (Inno Setup) that registers the overlay with SteamVR and
  unregisters it on uninstall; Debian packages for Linux x64 and arm64.
* 36 unit tests for the new logic, run in CI on Linux.
* A QML preview tool to render the interface without SteamVR.
* Update check points to this repository.
