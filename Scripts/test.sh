#!/bin/bash
# Usage:
#   Scripts/test.sh [--sanitize] [--filter <pattern>]

set -euo pipefail

usage() {
    cat <<'EOF'
Usage:
  Scripts/test.sh                       build the core and run its tests
  Scripts/test.sh --sanitize            the same with the address and undefined-behavior sanitizers
  Scripts/test.sh --filter 'Decimal*'   only the tests whose names match

The options may be used together.
EOF
}

preset=debug
pattern=
pattern_given=0

while [[ $# -gt 0 ]]; do
    case "$1" in
        --sanitize)
            preset=sanitize
            shift
            ;;
        --filter)
            if [[ $# -lt 2 ]]; then
                echo "Scripts/test.sh: --filter needs a pattern" >&2
                usage >&2
                exit 2
            fi
            pattern=$2
            pattern_given=1
            shift 2
            ;;
        --filter=*)
            pattern=${1#--filter=}
            pattern_given=1
            shift
            ;;
        -h|--help)
            usage
            exit 0
            ;;
        *)
            echo "Scripts/test.sh: unknown option: $1" >&2
            usage >&2
            exit 2
            ;;
    esac
done

if [[ $pattern_given -eq 1 && -z "$pattern" ]]; then
    echo "Scripts/test.sh: --filter needs a non-empty pattern" >&2
    exit 2
fi

cd "$(dirname "$0")/.."
cmake --preset "$preset"
cmake --build --preset "$preset" --parallel

if [[ $pattern_given -eq 1 ]]; then
    (cd "build/$preset" && ./RouteReadyCoreTests "--gtest_filter=$pattern" --gtest_fail_if_no_test_selected)
else
    ctest --preset "$preset"
fi
