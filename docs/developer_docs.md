# OpenVR Advanced Settings Developer Docs

For things that don't directly belong a single place in the source code.

# Release checklist

1. Set `OVRAS_VERSION` at the top of `CMakeLists.txt`. It is the only place that
   holds the version number: the application, the packages and the installer
   read it from there. Use three numbers separated by dots, as described in
   [semantic versioning](https://semver.org/).
2. Write `docs/release-notes.md`. It becomes the text of the GitHub release.
3. Merge to `master` and wait for a green CI run.
4. Push the `release` branch. CI builds everything and publishes the release and
   its `v<version>` tag directly. Pushing a `v*` tag instead creates a draft.
5. Once the files are online, set the same version in `ver/versioncheck.json` on
   `master`. Installed copies read that file to know whether an update exists,
   so it must never announce a version that can't be downloaded yet.

CI compares `ver/versioncheck.json` with the latest published release and fails
while they differ (`.github/scripts/check-announced-version.sh`). The
"Announced release" job of the `release` branch is therefore red until step 5 is
done; re-run that job alone afterwards.
