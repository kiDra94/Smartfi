#!/usr/bin/env bash
# @file    check_tests.sh
# @brief   Fails if a source file in src/core or src/server has no name_test.cpp
# @author  Drazen Plavsic
# @author  Martin Orthacker
# @date    2026-12-10
#
# Usage: tools/check_tests.sh   (from any folder inside the repository)
# Paths in tools/test_exempt.txt (one per line, # starts a comment) are skipped.

set -euo pipefail
cd "$(dirname "$0")/.."

exempt="tools/test_exempt.txt"
dirs=()
for d in src/core src/server; do
    [[ -d "$d" ]] && dirs+=("$d")
done
[[ ${#dirs[@]} -gt 0 ]] || { echo "no source folders found"; exit 1; }

missing=0
while IFS= read -r f; do
    grep -qxF "$f" "$exempt" 2>/dev/null && continue
    base="${f%.*}"
    [[ -f "${base}_test.cpp" ]] || { echo "missing test: $f"; missing=1; }
done < <(find "${dirs[@]}" \( -name '*.cpp' -o -name '*.hpp' \) \
           ! -name '*_test.cpp' ! -name 'main.cpp' ! -path '*/testing/*' | sort)
exit $missing
