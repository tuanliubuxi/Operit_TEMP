#!/usr/bin/env bash
# Build the APK on a normal Linux/macOS PC with Android SDK + NDK installed.
# Prereqs:
#   - JDK 17
#   - Android SDK (platforms;android-34, build-tools;34.0.0, cmake;3.22.1)
#   - Android NDK 27.x, exported as ANDROID_NDK_HOME (or in sdk/ndk/<ver>)
#   - gradle 8.7 (or use ./gradlew if you add the wrapper)
#
# Usage: scripts/build_android.sh [assembleDebug|assembleRelease]

set -euo pipefail
cd "$(dirname "$0")/../android"

TASK="${1:-assembleDebug}"

if [ -z "${ANDROID_HOME:-${ANDROID_SDK_ROOT:-}}" ]; then
  echo "ERROR: set ANDROID_HOME (android sdk) and ANDROID_NDK_HOME (ndk)" >&2
  exit 1
fi

if [ -f ./gradlew ]; then
  exec ./gradlew "${TASK}"
else
  exec gradle "${TASK}"
fi
