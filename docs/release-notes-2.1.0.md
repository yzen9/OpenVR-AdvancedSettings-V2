# OpenVR Advanced Settings 2.1.0

This version adds a VRChat PCVR page under Performance and an automatic
interface language. Everything from 2.0.0 is kept; its notes are in
[release-notes-2.0.0.md](release-notes-2.0.0.md).

## Downloads

| Platform | Installer | Portable |
|---|---|---|
| Windows x64 | `AdvancedSettings-2.1.0-windows-x64-setup.exe` | `AdvancedSettings-2.1.0-windows-x64.zip` |
| Linux x64 | `openvr-advancedsettings_2.1.0_amd64.deb` | `AdvancedSettings-2.1.0-linux-x64.tar.gz` |
| Linux arm64 | `openvr-advancedsettings_2.1.0_arm64.deb` | `AdvancedSettings-2.1.0-linux-arm64.tar.gz` |

`AdvancedSettings.exe` and the installer are signed with a certificate in the
name of Yzen. As long as it is not issued by a certificate authority, Windows
shows the publisher but SmartScreen may still ask for confirmation.

## Performance > VRChat PCVR (Windows)

* Windows power plan and processor settings, the NVIDIA driver profile of
  `vrchat.exe`, VRChat cache settings and SteamVR settings, applied all at
  once with the Safe or Max preset, or one by one.
* Every change is saved before it is written and read back after. Restore
  puts back the saved values; Simulate shows what would change without
  writing anything. An optional Windows restore point is created first.
* Administrator rights are asked only for the settings that need them.
  SteamVR settings are written once SteamVR is closed.
* Nothing touches VRChat's game files or memory, so Easy Anti-Cheat is not
  involved. The page only changes `VRChat.exe`'s process priority and
  VRChat's own `config.json`.
* A detailed log of each operation; the guide is in
  [vrchat-pcvr.md](vrchat-pcvr.md).

## Language

* Settings > General > Language has an "Automatic" choice that follows the
  display language of the PC, at every start.
* The V2 interface is fully translated into French. Spanish, Russian,
  Japanese and Chinese still show part of the interface in English.

## Development

* Tests of the VRChat PCVR module, including a run that applies, reads back
  and restores real registry and power settings on the Windows CI runner.
