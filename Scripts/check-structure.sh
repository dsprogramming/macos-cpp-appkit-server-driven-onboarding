#!/bin/bash
# Usage:
#   Scripts/check-structure.sh              check the rules of ARCHITECTURE.md
#   Scripts/check-structure.sh --self-test  prove that each rule can fail
#
# Set STRUCTURE_ROOT to check a tree other than this repository.

set -uo pipefail

usage() {
    cat <<'EOF'
Usage:
  Scripts/check-structure.sh              check the rules of ARCHITECTURE.md
  Scripts/check-structure.sh --self-test  prove that each rule can fail
EOF
}

case "${1:-}" in
    -h|--help)
        usage
        exit 0
        ;;
    ''|--self-test)
        ;;
    *)
        echo "Scripts/check-structure.sh: unknown argument: $1" >&2
        usage >&2
        exit 2
        ;;
esac
if [[ $# -gt 1 ]]; then
    echo "Scripts/check-structure.sh: too many arguments" >&2
    usage >&2
    exit 2
fi

ROOT="${STRUCTURE_ROOT:-$(cd "$(dirname "$0")/.." && pwd)}"

if ! command -v python3 >/dev/null 2>&1; then
    echo "Scripts/check-structure.sh: python3 is required" >&2
    exit 2
fi

exec python3 - "$ROOT" "$@" <<'PY'
import json
import os
import re
import sys
import tempfile
from pathlib import Path

CODE_SUFFIXES = {".h", ".hh", ".hpp", ".hxx", ".c", ".cc", ".cpp", ".cxx", ".m", ".mm"}

STANDARD_HEADERS = {
    "algorithm", "any", "array", "atomic", "barrier", "bit", "bitset",
    "cassert", "cctype", "cerrno", "cfenv", "cfloat", "charconv", "chrono",
    "cinttypes", "climits", "clocale", "cmath", "codecvt", "compare",
    "complex", "concepts", "condition_variable", "coroutine", "csetjmp",
    "csignal", "cstdarg", "cstddef", "cstdint", "cstdio", "cstdlib",
    "cstring", "ctgmath", "ctime", "cuchar", "cwchar", "cwctype", "deque",
    "exception", "execution", "expected", "filesystem", "flat_map",
    "flat_set", "format", "forward_list", "fstream", "functional",
    "future", "generator", "initializer_list", "iomanip", "ios", "iosfwd",
    "iostream", "istream", "iterator", "latch", "limits", "list",
    "locale", "map", "mdspan", "memory", "memory_resource", "mutex",
    "new", "numbers", "numeric", "optional", "ostream", "print", "queue",
    "random", "ranges", "ratio", "regex", "scoped_allocator", "semaphore",
    "set", "shared_mutex", "source_location", "span", "spanstream",
    "sstream", "stack", "stacktrace", "stdexcept", "stdfloat",
    "stop_token", "streambuf", "string", "string_view", "strstream",
    "syncstream", "system_error", "thread", "tuple", "type_traits",
    "typeindex", "typeinfo", "unordered_map", "unordered_set", "utility",
    "valarray", "variant", "vector", "version",
    "assert.h", "complex.h", "ctype.h", "errno.h", "fenv.h", "float.h",
    "inttypes.h", "iso646.h", "limits.h", "locale.h", "math.h",
    "setjmp.h", "signal.h", "stdalign.h", "stdarg.h", "stdbool.h",
    "stddef.h", "stdint.h", "stdio.h", "stdlib.h", "string.h", "tgmath.h",
    "time.h", "uchar.h", "wchar.h", "wctype.h",
}

INCLUDE_RE = re.compile(r'^\s*#\s*(?:include|import)\s*([<"])([^>"]+)[>"]')
FLOAT_RE = re.compile(r"\b(?:float|double)\b")
SCREEN_VALUE_RE = re.compile(r"\b(?:NSColor|NSFont)\b")
SCREEN_CONSTANT_RE = re.compile(r"(?i)constant\s*[:=]\s*[-+]?(?:\d+(?:\.\d*)?|\.\d+)")

FLOW_IDS_FILE = "Specification/contract/built-in-flow.json"
ARTWORK_FILE = "Core/src/domain/artwork.cpp"


def relative(root, path):
    try:
        return path.relative_to(root).as_posix()
    except ValueError:
        return None


def code_files(directory):
    if not directory.is_dir():
        return []
    return [path for path in sorted(directory.rglob("*")) if path.is_file() and path.suffix in CODE_SUFFIXES]


def uncommented_lines(text):
    in_block = False
    for number, line in enumerate(text.splitlines(), 1):
        code = []
        index = 0
        while index < len(line):
            if in_block:
                end = line.find("*/", index)
                if end == -1:
                    index = len(line)
                else:
                    in_block = False
                    index = end + 2
            elif line.startswith("//", index):
                break
            elif line.startswith("/*", index):
                in_block = True
                index += 2
            else:
                code.append(line[index])
                index += 1
        yield number, "".join(code)


def read_includes(path):
    text = path.read_text(encoding="utf-8", errors="replace")
    for number, line in uncommented_lines(text):
        match = INCLUDE_RE.match(line)
        if match:
            yield number, match.group(1), match.group(2).strip()


def candidates(root, source, include):
    cleaned = include.replace("\\", "/")
    if os.path.isabs(cleaned):
        entries = [Path(os.path.normpath(cleaned))]
    else:
        entries = [
            Path(os.path.normpath(str(base / cleaned)))
            for base in (source.parent, root / "Core/include", root / "Core/src", root / "ThirdParty", root)
        ]
    seen = set()
    result = []
    for entry in entries:
        key = str(entry)
        if key not in seen:
            seen.add(key)
            result.append(entry)
    return result


def is_nlohmann(include, roots):
    if "nlohmann" in include.replace("\\", "/").split("/"):
        return True
    return any(rel is not None and "nlohmann" in Path(rel).parts for rel in roots)


def layer_of(rel):
    if rel is None:
        return None
    if rel.startswith("Core/src/domain/") or rel.startswith("Core/include/routeready/domain/"):
        return "domain"
    if rel.startswith("Core/src/json/") or rel.startswith("Core/include/routeready/json/"):
        return "json"
    if rel.startswith("Core/src/session/") or rel.startswith("Core/include/routeready/session/"):
        return "session"
    return None


def target_layer(root, source, include, paths):
    text = include.replace("\\", "/")
    if text.startswith("routeready/"):
        parts = text.split("/")
        if len(parts) > 1 and parts[1] in ("domain", "json", "session"):
            return parts[1]
    for path in paths:
        if path.exists():
            layer = layer_of(relative(root, path))
            if layer is not None:
                return layer
    for part in text.split("/"):
        if part in ("domain", "json", "session"):
            return part
    return None


def is_own_core_header(root, paths, include):
    if include.replace("\\", "/").startswith("routeready/"):
        return True
    for path in paths:
        if not path.exists():
            continue
        rel = relative(root, path)
        if rel is not None and (rel.startswith("Core/include/") or rel.startswith("Core/src/")):
            return True
    return False


def collect_flow_ids(root):
    flow = root / FLOW_IDS_FILE
    document = json.loads(flow.read_text(encoding="utf-8"))
    identifiers = set()

    def visit(value):
        if isinstance(value, dict):
            for key, item in value.items():
                if key == "id" and isinstance(item, str):
                    identifiers.add(item)
                visit(item)
        elif isinstance(value, list):
            for item in value:
                visit(item)

    visit(document)
    return identifiers


def text_files(directory):
    if not directory.is_dir():
        return []
    result = []
    for path in sorted(directory.rglob("*")):
        if not path.is_file() or path.name == ".DS_Store":
            continue
        try:
            path.read_text(encoding="utf-8")
        except (UnicodeDecodeError, OSError):
            continue
        result.append(path)
    return result


def inspect(root):
    problems = []

    def add(rule, path, line, message):
        rel = relative(root, path)
        name = rel if rel is not None else str(path)
        problems.append((rule, f"{name}:{line}: {message}"))

    for directory in (root / "Core/include", root / "Core/src"):
        for path in code_files(directory):
            source_layer = layer_of(relative(root, path))
            for line, bracket, include in read_includes(path):
                paths = candidates(root, path, include)
                roots = [relative(root, candidate) for candidate in paths]
                nlohmann = is_nlohmann(include, roots)

                if not (include in STANDARD_HEADERS or nlohmann or is_own_core_header(root, paths, include)):
                    add("R1", path, line, f"the core includes {bracket}{include}{'>' if bracket == '<' else bracket}, "
                                           "which is neither the C++ library nor its own header nor the JSON library")

                if nlohmann and source_layer != "json":
                    add("R2", path, line, f"the JSON library is included from the {source_layer or 'core'} layer; "
                                           "it belongs in Core/src/json only")
                elif source_layer == "domain" and target_layer(root, path, include, paths) in ("json", "session"):
                    add("R2", path, line, f"domain includes the {target_layer(root, path, include, paths)} layer")
                elif source_layer == "json" and target_layer(root, path, include, paths) == "session":
                    add("R2", path, line, "json includes the session layer")

    for path in code_files(root / "RouteReady"):
        for line, bracket, include in read_includes(path):
            text = include.replace("\\", "/")
            paths = candidates(root, path, include)
            roots = [relative(root, candidate) for candidate in paths]
            if text.startswith("routeready/"):
                if bracket != "<":
                    add("R3", path, line, "a core header is included with quotes; the app includes <routeready/...>")
                else:
                    inside = relative(root, Path(os.path.normpath(str(root / "Core/include" / text))))
                    if inside is None or not inside.startswith("Core/include/routeready/"):
                        add("R3", path, line, f"<{include}> does not stay inside Core/include/routeready")
                continue
            touches_core = text.startswith(("Core/", "ThirdParty/"))
            if not touches_core:
                for candidate in paths:
                    if not candidate.exists():
                        continue
                    rel = relative(root, candidate)
                    if rel is not None and (rel.startswith("Core/") or rel.startswith("ThirdParty/")):
                        touches_core = True
                        break
            if is_nlohmann(include, roots) or touches_core or text.startswith(("Core/", "ThirdParty/")):
                add("R3", path, line, f"the app includes {bracket}{include}{'>' if bracket == '<' else bracket}, "
                                       "which is private to the core or is the JSON library")

    try:
        identifiers = collect_flow_ids(root)
    except (OSError, ValueError) as error:
        problems.append(("R4", f"cannot read {FLOW_IDS_FILE}: {error}"))
        identifiers = set()

    if identifiers:
        pattern = re.compile('"(' + '|'.join(sorted((re.escape(item) for item in identifiers), key=len, reverse=True)) + ')"')
        for directory in (root / "Core/include", root / "Core/src", root / "RouteReady"):
            for path in text_files(directory):
                rel = relative(root, path)
                if rel == ARTWORK_FILE:
                    continue
                text = path.read_text(encoding="utf-8")
                for match in pattern.finditer(text):
                    line = text.count("\n", 0, match.start()) + 1
                    add("R4", path, line, f'the built-in flow ID "{match.group(1)}" appears in the code')

    for directory in (root / "Core/include", root / "Core/src", root / "Core/tests"):
        for path in code_files(directory):
            text = path.read_text(encoding="utf-8", errors="replace")
            for line, code in uncommented_lines(text):
                if code.lstrip().startswith("#"):
                    continue
                if FLOAT_RE.search(code):
                    add("R5", path, line, "the core uses float or double")

    screens = root / "RouteReady/Screens"
    for path in code_files(screens):
        text = path.read_text(encoding="utf-8", errors="replace")
        for line, code in uncommented_lines(text):
            if SCREEN_VALUE_RE.search(code):
                add("R6", path, line, "a screen names NSColor or NSFont instead of Style")
            if SCREEN_CONSTANT_RE.search(code):
                add("R6", path, line, "a screen sets a raw constant of a constraint instead of a value of Style")

    return problems


def write(path, text):
    path.parent.mkdir(parents=True, exist_ok=True)
    path.write_text(text, encoding="utf-8")


def clean_fixture(root):
    write(root / "Core/include/routeready/domain/good.h", "#pragma once\n\n#include <vector>\n")
    write(root / "Core/src/domain/good.cpp", '#include "routeready/domain/good.h"\n\n#include <algorithm>\n')
    write(root / "Core/src/json/json.h", "#pragma once\n")
    write(root / "Core/src/json/good.cpp",
          '#include "routeready/domain/good.h"\n\n#include <nlohmann/json.hpp>\n')
    write(root / "Core/src/session/session.h", "#pragma once\n")
    write(root / "Core/src/session/good.cpp", '#include "json/json.h"\n')
    write(root / "RouteReady/good.mm", '#import <Cocoa/Cocoa.h>\n\n#include <routeready/domain/good.h>\n')
    write(root / "RouteReady/Screens/good.mm", "#import <Cocoa/Cocoa.h>\n")
    write(root / FLOW_IDS_FILE, json.dumps({
        "version": 2,
        "revision": "fixture",
        "language": "en",
        "steps": [
            {
                "id": "fixture_step",
                "type": "single_choice",
                "params": {"options": [{"id": "fixture_option"}]},
            }
        ],
    }))


def self_test():
    def baseline(root):
        return inspect(root)

    def fails(rule, description, change):
        with tempfile.TemporaryDirectory(prefix="check-structure-") as directory:
            root = Path(directory)
            clean_fixture(root)
            if baseline(root):
                print("FAIL the clean fixture is not accepted")
                return False
            change(root)
            problems = inspect(root)
            if any(reported == rule for reported, _ in problems):
                print(f"ok   {rule}  {description}")
                return True
            print(f"FAIL {rule}  {description} was not reported")
            return False

    with tempfile.TemporaryDirectory(prefix="check-structure-") as directory:
        root = Path(directory)
        clean_fixture(root)
        if baseline(root):
            print("FAIL the clean fixture is not accepted:")
            for rule, message in baseline(root):
                print(f"  {rule}: {message}")
            return 1
    print("ok   the clean fixture is accepted")

    results = [
        fails("R1", "a platform header in the core",
              lambda root: write(root / "Core/src/domain/bad.cpp", "#include <AppKit/AppKit.h>\n")),
        fails("R2", "the JSON library outside Core/src/json",
              lambda root: write(root / "Core/src/domain/bad.cpp", "#include <nlohmann/json.hpp>\n")),
        fails("R2", "domain includes the json layer",
              lambda root: write(root / "Core/src/domain/bad.cpp", '#include "json/json.h"\n')),
        fails("R2", "domain includes the session layer",
              lambda root: write(root / "Core/src/domain/bad.cpp", "#include <routeready/session/session.h>\n")),
        fails("R2", "json includes the session layer",
              lambda root: write(root / "Core/src/json/bad.cpp", '#include "../session/session.h"\n')),
        fails("R3", "the app includes private core code",
              lambda root: write(root / "RouteReady/bad.mm", '#include "../Core/src/domain/good.cpp"\n')),
        fails("R3", "the app includes the JSON library",
              lambda root: write(root / "RouteReady/bad.mm", "#include <nlohmann/json.hpp>\n")),
        fails("R3", "the app includes a core header with quotes",
              lambda root: write(root / "RouteReady/bad.mm", '#include "routeready/domain/good.h"\n')),
        fails("R4", "a built-in step ID in the app",
              lambda root: write(root / "RouteReady/bad.mm", 'const char *id = "fixture_step";\n')),
        fails("R4", "a built-in option ID in the core",
              lambda root: write(root / "Core/src/domain/bad.cpp", 'const char *id = "fixture_option";\n')),
        fails("R5", "float or double in the core",
              lambda root: write(root / "Core/src/domain/bad.cpp", "float weight = 1;\ndouble height = 2;\n")),
        fails("R6", "NSColor in a screen",
              lambda root: write(root / "RouteReady/Screens/bad.mm", "NSColor *colour = NSColor.labelColor;\n")),
        fails("R6", "NSFont in a screen",
              lambda root: write(root / "RouteReady/Screens/bad.mm", "NSFont *font = NSFont.systemFont;\n")),
        fails("R6", "a raw constraint constant in a screen",
              lambda root: write(root / "RouteReady/Screens/bad.mm",
                                 "[view.widthAnchor constraintEqualToConstant:16].active = YES;\n")),
    ]
    if not all(results):
        print("Structure self-test: FAILED")
        return 1
    print(f"Structure self-test: {len(results)} cases pass; every rule R1 to R6 can fail.")
    return 0


def main():
    root = Path(os.path.realpath(sys.argv[1]))
    options = sys.argv[2:]
    if options == ["--self-test"]:
        return self_test()
    if options:
        print(f"Scripts/check-structure.sh: unknown argument: {options[0]}", file=sys.stderr)
        return 2

    for name in ("Core/include", "Core/src", "RouteReady", FLOW_IDS_FILE):
        if not (root / name).exists():
            print(f"Scripts/check-structure.sh: {name} is missing under {root}", file=sys.stderr)
            return 2

    problems = inspect(root)
    if problems:
        for rule, message in problems:
            print(f"{rule}: {message}")
        print(f"Structure: {len(problems)} violation(s).")
        return 1
    print("Structure: OK")
    return 0


if __name__ == "__main__":
    sys.exit(main())
PY
