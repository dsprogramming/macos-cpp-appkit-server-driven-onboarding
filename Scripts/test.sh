#!/bin/bash
# Usage:
#   Scripts/test.sh   build the core and run its tests in build/debug

set -euo pipefail

cd "$(dirname "$0")/.."
cmake --preset debug
cmake --build --preset debug --parallel
ctest --preset debug
