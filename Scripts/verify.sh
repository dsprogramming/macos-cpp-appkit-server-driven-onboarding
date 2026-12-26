#!/bin/bash
# Usage:
#   Scripts/verify.sh   check everything before a commit

set -uo pipefail

ROOT="$(cd "$(dirname "$0")/.." && pwd)"
cd "$ROOT" || exit 2

OVERALL=0

run() {
    local description="$1"
    shift
    echo
    echo "$description"
    if ! "$@"; then
        echo "verify: $description failed." >&2
        OVERALL=1
    fi
}

FORMATTER="$(command -v clang-format 2>/dev/null || xcrun --find clang-format 2>/dev/null || true)"

check_formatting() {
    if [[ -z "$FORMATTER" ]]; then
        echo "clang-format is not available; install it or use Xcode's toolchain." >&2
        return 1
    fi

    local directories=()
    local directory
    for directory in Core/include Core/src Core/tests RouteReady RouteReadyTests RouteReadyUITests; do
        [[ -d "$ROOT/$directory" ]] && directories+=("$ROOT/$directory")
    done

    local status=0
    local file
    while IFS= read -r file; do
        if ! "$FORMATTER" --style=file --dry-run --Werror "$file"; then
            echo "verify: $file is not formatted." >&2
            status=1
        fi
    done < <(find "${directories[@]}" -type f \( -name '*.h' -o -name '*.hh' -o -name '*.hpp' -o -name '*.hxx' \
        -o -name '*.c' -o -name '*.cc' -o -name '*.cpp' -o -name '*.cxx' -o -name '*.m' -o -name '*.mm' \) | sort)

    if [[ $status -ne 0 ]]; then
        echo "Run xcrun clang-format -i on the files above." >&2
    fi
    return "$status"
}

run "Self-testing the structure checker" "$ROOT/Scripts/check-structure.sh" --self-test
run "Checking the structure" "$ROOT/Scripts/check-structure.sh"
run "Testing the core" "$ROOT/Scripts/test.sh"
run "Testing the core with sanitizers" "$ROOT/Scripts/test.sh" --sanitize
run "Checking formatting" check_formatting
run "Checking the copied files" "$ROOT/Scripts/handbook/hb" vendor
run "Building the app" "$ROOT/Scripts/build.sh"

if [[ -d "$ROOT/RouteReadyTests" ]]; then
    run "Running the app tests" xcodebuild -project "$ROOT/RouteReady.xcodeproj" -scheme RouteReady \
        -configuration Debug -destination 'platform=macOS' -derivedDataPath "$ROOT/build" test
fi

if [[ "$OVERALL" -ne 0 ]]; then
    echo
    echo "Verify: FAILED" >&2
    exit 1
fi
echo
echo "Verify: OK"
