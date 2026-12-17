#!/usr/bin/env bash
set -eu
cd "$(dirname "$0")/.."
python3 - <<'PY'
import ast, json, pathlib
p=pathlib.Path
json.loads(p("FreeCraft3D.uproject").read_text())
ast.parse(p("Content/Python/build_content.py").read_text())
for header in p("Source").rglob("*.h"):
    includes=[s for s in header.read_text().splitlines() if s.startswith("#include")]
    if any(".generated.h" in s for s in includes):
        assert includes[-1].endswith('.generated.h"'), header
PY
binary=$(mktemp)
trap 'rm -f "$binary"' EXIT
"${CXX:-g++}" -std=c++17 -O1 -Wall -Wextra -Werror -fsanitize=address,undefined -no-pie Tests/terrain.cpp -o "$binary"
"$binary"
