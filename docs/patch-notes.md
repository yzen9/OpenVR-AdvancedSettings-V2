# Patch notes

## 2.1.1

[+] Messages when a room can't be saved or applied, SteamVR can't be restarted,
no game is running or the settings had to be reset, in every language.
[+] `SHA256SUMS.txt` in the release.
[/] Chaperone profiles saved twice under the same name no longer break the room;
damaged ones are repaired or refused.
[/] Proximity warnings, "Disable chaperone below height" and space drag.
[/] Damaged settings and profiles are kept instead of overwritten; overlay
colors survive a restart; closing the desktop window saves.
[/] Restart SteamVR, start-up and installation without SteamVR.
[/] Audio devices changed or unplugged during a session.
[/] Alarm at 00:00:00 or with the headset asleep, digits on AZERTY keyboards.
[/] Linux: no freeze without PulseAudio or when a media player hangs.
[/] The update check announces the latest version.
[-] Empty German language file and unused code. No feature removed.

The full list is in [release-notes.md](release-notes.md), and each bug is
described in [audit.md](audit.md) (in French).

## 2.1.0

[+] Performance > VRChat PCVR: Windows power and processor settings, NVIDIA
profile for vrchat.exe, VRChat cache, SteamVR settings, with backup, read
back, Restore, Simulate, Windows restore point and a detailed log. See
[vrchat-pcvr.md](vrchat-pcvr.md).
[+] Settings > General > Language: "Automatic" follows the display language
of the PC, now and at every start.
[+] Complete French translation of the V2 interface.
[+] Tests of the VRChat PCVR module, including a run on the real registry and
power settings of the Windows CI runner.
[/] The language picked from the PC is chosen among the bundled translations
in order of the PC's preferred languages; Chinese follows the script
(Traditional for Hong Kong, Taiwan and Macao, Simplified otherwise).
[/] The UI preview tool can load a compiled translation (`--translation`).
[-] Nothing removed.
