#!/usr/bin/env bash
# Tree hash parity: minigit write-tree vs git write-tree. Usage: tests/tree_parity.sh /path/to/minigit
set -euo pipefail
BIN=$(realpath "$1")
T=$(mktemp -d); cd "$T"
git init -q . && "$BIN" init >/dev/null
echo hello > a.txt
mkdir sub; echo hi > sub/b.txt
mkdir sub/deep; echo deeper > sub/deep/c.txt
echo x > "a b.txt"; echo y > a.b; mkdir a-dir; echo z > a-dir/f   # sorting edge cases
printf 'bin\0data' > bin.dat
echo '#!/bin/sh' > run.sh; chmod +x run.sh
git add -A >/dev/null
# real git also tracks .minigit unless excluded
echo .minigit >> .git/info/exclude; git rm -rq --cached .minigit 2>/dev/null || true
g=$(git write-tree); m=$("$BIN" write-tree)
if [ "$g" = "$m" ]; then echo "PASS tree  $m"; else echo "FAIL tree  git=$g mine=$m"; exit 1; fi