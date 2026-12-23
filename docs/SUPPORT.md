# Supported versions and API stability

This page records which SDK and platform versions llamafu supports, and how
the public API evolves between releases. The values below are taken from the
files that actually enforce them, so if this page and one of those files ever
disagree, the file wins and this page should be fixed.

## Supported versions

| Component | Supported | Source of truth |
| --- | --- | --- |
| Dart SDK | `>=3.1.0 <4.0.0` | [`pubspec.yaml`](../pubspec.yaml) |
| Flutter SDK | `>=3.10.0` | [`pubspec.yaml`](../pubspec.yaml) |
| Flutter versions tested in CI | 3.24.x and 3.50.x | [`.github/workflows/test.yml`](../.github/workflows/test.yml) |
| Android | minSdk 21 (Android 5.0), compile/target SDK 33 | [`android/build.gradle`](../android/build.gradle) |
| iOS | 13.0 or later | [`ios/llamafu.podspec`](../ios/llamafu.podspec) |

Notes:

- The declared Flutter floor (`>=3.10.0`) is lower than the oldest version CI
  currently exercises (3.24.x). Treat 3.24.x as the oldest *verified*
  version; anything between 3.10.0 and 3.24.x is allowed by the constraint
  but is not covered by CI.
- The iOS deployment target in the podspec is 13.0. Older text in the README
  and CHANGELOG that says iOS 12.0+ is out of date.
- Android builds require the NDK and CMake setup described in
  [`BUILD_SETUP.md`](BUILD_SETUP.md); the SDK levels above are what the
  plugin itself declares, and your app may target higher levels.

## Versioning

llamafu follows [Semantic Versioning](https://semver.org/).

While the version is `0.x`:

- Minor releases (`0.1.0` -> `0.2.0`) may contain breaking changes. Breaking
  changes are called out under a **Breaking** heading in
  [`CHANGELOG.md`](../CHANGELOG.md) for that release.
- Patch releases (`0.1.0` -> `0.1.1`) are backwards compatible: bug fixes and
  documentation only.

From `1.0.0` onwards, breaking changes require a major version bump.

## Deprecations

- Public API that is going away is first marked
  `@Deprecated('use X instead')`, naming its replacement.
- A deprecated API stays available for at least one minor release after the
  release that deprecates it, so you always get a release that warns before
  one that removes.
- Removals are listed under the **Breaking** heading in the CHANGELOG of the
  release that removes them.

## Security fixes

Which releases receive security fixes is covered in
[`SECURITY.md`](../SECURITY.md), which mirrors the supported-versions table
above.
