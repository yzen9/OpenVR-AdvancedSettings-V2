# OpenVR Advanced Settings 2.1.1

This version fixes 37 bugs found by a full review of the application. It adds
no feature and removes none. What 2.1.0 brought is described in
[release-notes-2.1.0.md](https://github.com/Yzen9/OpenVR-AdvancedSettings-V2/blob/master/docs/release-notes-2.1.0.md).

**Update if you use chaperone profiles.** Until 2.1.0, saving a profile again
under the same name could damage it, and applying it then broke the room setup.

## Downloads

| Platform | Installer | Portable |
|---|---|---|
| Windows x64 | `AdvancedSettings-2.1.1-windows-x64-setup.exe` | `AdvancedSettings-2.1.1-windows-x64.zip` |
| Linux x64 | `openvr-advancedsettings_2.1.1_amd64.deb` | `AdvancedSettings-2.1.1-linux-x64.tar.gz` |
| Linux arm64 | `openvr-advancedsettings_2.1.1_arm64.deb` | `AdvancedSettings-2.1.1-linux-arm64.tar.gz` |

`SHA256SUMS.txt` lists the SHA-256 of every file. Your settings are kept.

## Patch notes

### [+] Added

* Messages when a room can't be saved or applied, when SteamVR can't be
  restarted, when no game is running and when the settings had to be reset, in
  every language of the application.
* `SHA256SUMS.txt` in the release.

### [/] Fixed

**Chaperone and playspace**

* Saving a chaperone profile again under the same name no longer damages it.
  Profiles damaged that way are repaired when they are read; a room that can't
  be repaired is refused with a message.
* A wall without length no longer turns off every proximity warning.
* "Disable chaperone below height" gives your fade distance back.
* A tracking error during a space drag no longer makes you jump.

**Settings and profiles**

* A damaged settings file is kept as a copy instead of being overwritten.
* Profiles that can't be read are no longer replaced by an empty list, and two
  exported profiles no longer overwrite each other.
* Overlay colors are kept after a restart.
* Closing the desktop window saves the settings.

**SteamVR**

* The Restart SteamVR button works. It is hidden on Linux, where it never did.
* No more crash at start-up, install or uninstall when SteamVR isn't available.
* The binding buttons no longer guess which game is running.

**Audio, alarm and keyboard**

* Changing or unplugging an audio device while the application uses it is safe,
  and an unplugged output no longer stays selected.
* The alarm rings at 00:00:00 and while the headset is asleep.
* Keyboard shortcuts type digits and shifted characters on layouts such as
  AZERTY (Windows).
* Linux: no freeze without a PulseAudio server or when a media player hangs.

**Updates**

* The update check announces the latest version. It still announced 2.0.0 after
  2.1.0 was released.

### [-] Removed

* The German language file, which was empty and never offered.
* Unused code. No feature is gone.

## Known limits

* The fixes were checked by automated tests on Windows and Linux and with a
  simulated SteamVR on Linux. Restart SteamVR, the audio changes and keyboard
  typing on Windows have not been tried on a real headset setup yet. Please
  [report](https://github.com/Yzen9/OpenVR-AdvancedSettings-V2/issues) anything odd.
* Spanish, Russian, Japanese and Chinese still show part of the interface in
  English.
* The files are signed in the name of Yzen with a certificate that Windows
  doesn't know, so SmartScreen may ask for confirmation.
