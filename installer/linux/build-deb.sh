#!/usr/bin/env bash
# Builds a Debian package from the deployed Linux folder.
# Usage: build-deb.sh <package folder> <version> <amd64|arm64> <output dir>
set -euo pipefail

src=$1
version=$2
arch=$3
outdir=$4
repo=$(cd "$(dirname "$0")/../.." && pwd)

root=$(mktemp -d)
trap 'rm -rf "$root"' EXIT

install -d "$root/DEBIAN" "$root/opt/openvr-advancedsettings" "$root/usr/bin" \
    "$root/usr/share/applications" "$root/usr/share/icons/hicolor/256x256/apps" \
    "$root/usr/share/doc/openvr-advancedsettings"
cp -a "$src/." "$root/opt/openvr-advancedsettings/"

cat > "$root/usr/bin/AdvancedSettings" <<'LAUNCHER'
#!/bin/sh
exec /opt/openvr-advancedsettings/bin/AdvancedSettings "$@"
LAUNCHER
chmod 755 "$root/usr/bin/AdvancedSettings"

cp "$repo/src/package_files/linux/AdvancedSettings.desktop" "$root/usr/share/applications/"
cp "$repo/src/res/img/icons/thumbicon.png" \
    "$root/usr/share/icons/hicolor/256x256/apps/AdvancedSettings.png"
cp "$repo/LICENSE" "$root/usr/share/doc/openvr-advancedsettings/copyright"
cp "$repo/THIRD_PARTY_NOTICES.md" "$root/usr/share/doc/openvr-advancedsettings/"

size=$(du -sk "$root" | cut -f1)
cat > "$root/DEBIAN/control" <<CONTROL
Package: openvr-advancedsettings
Version: $version
Architecture: $arch
Maintainer: OpenVR Advanced Settings V2 <noreply@users.noreply.github.com>
Installed-Size: $size
Depends: libc6, libgl1, libx11-6, libxkbcommon0, libfontconfig1, libxcb-cursor0
Section: games
Priority: optional
Homepage: https://github.com/yzen9/OpenVR-AdvancedSettings-V2
Description: SteamVR overlay with advanced settings
 Performance tools, diagnostics, playspace, audio, controller and profile
 settings for SteamVR, shown in the SteamVR dashboard and as a desktop window.
CONTROL

# Registers the app with SteamVR for the user who runs it next; nothing to do
# system-wide. The manifest is removed on uninstall by the app itself.
install -d "$outdir"
dpkg-deb --root-owner-group --build "$root" \
    "$outdir/openvr-advancedsettings_${version}_${arch}.deb"
