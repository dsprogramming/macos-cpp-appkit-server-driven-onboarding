#!/bin/bash
# Usage:
#   Scripts/build.sh   build the app for Apple silicon and Intel into build/

set -euo pipefail

cd "$(dirname "$0")/.."
xcodebuild -project RouteReady.xcodeproj -scheme RouteReady -configuration Debug -destination 'generic/platform=macOS' -derivedDataPath build ONLY_ACTIVE_ARCH=NO -quiet build
echo "Built build/Build/Products/Debug/RouteReady.app"
