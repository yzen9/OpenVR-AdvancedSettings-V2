#!/usr/bin/env bash
# Installed copies read ver/versioncheck.json on master to know whether an
# update exists. Fails when that file doesn't announce the latest published
# release, or when it announces a version newer than the source code.
#
# Usage: check-announced-version.sh <source version> <announced version> <latest release, empty if none>
set -euo pipefail

source_version=$1
announced=$2
released=${3#v}

echo "CMakeLists.txt:         $source_version"
echo "ver/versioncheck.json:  $announced"
echo "Latest release:         ${released:-none}"

newest=$(printf '%s\n%s\n' "$source_version" "$announced" | sort -V | tail -1)
if [ "$newest" != "$source_version" ]; then
  echo "::error file=ver/versioncheck.json::$announced is announced as an update but CMakeLists.txt is still at $source_version"
  exit 1
fi

if [ -n "$released" ] && [ "$announced" != "$released" ]; then
  echo "::error file=ver/versioncheck.json::Release $released is published but $announced is announced, installed copies won't see the right version. Update ver/versioncheck.json on master."
  exit 1
fi
