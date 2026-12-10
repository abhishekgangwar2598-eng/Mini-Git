#!/usr/bin/env bash
# Commit hash parity: minigit commit-tree vs git commit-tree. Usage: tests/commit_parity.sh /path/to/minigit
set -euo pipefail
BIN=$(realpath "$1")
T=$(mktemp -d); cd "$T"
git init -q . && "$BIN" init >/dev/null
echo hello > a.txt; mkdir sub; echo hi > sub/b.txt
echo .minigit >> .git/info/exclude
git add -A >/dev/null
tree=$(git write-tree)

# pin name/email/date so both tools build identical text
export GIT_AUTHOR_NAME="Abhi" GIT_AUTHOR_EMAIL="abhi@example.com" GIT_AUTHOR_DATE="1700000000 +0530"
export GIT_COMMITTER_NAME="Abhi" GIT_COMMITTER_EMAIL="abhi@example.com" GIT_COMMITTER_DATE="1700000000 +0530"

fail=0
cmp() { if [ "$2" = "$3" ]; then echo "PASS $1  $3"; else echo "FAIL $1  git=$2 mine=$3"; fail=1; fi; }

g1=$(git commit-tree "$tree" -m "first commit")
m1=$("$BIN" write-tree >/dev/null; "$BIN" commit-tree "$tree" -m "first commit")
cmp "root commit" "$g1" "$m1"

g2=$(git commit-tree "$tree" -p "$g1" -m "second commit")
m2=$("$BIN" commit-tree "$tree" -p "$m1" -m "second commit")
cmp "commit with parent" "$g2" "$m2"

g3=$(git commit-tree "$tree" -p "$g1" -p "$g2" -m "merge commit")
m3=$("$BIN" commit-tree "$tree" -p "$m1" -p "$m2" -m "merge commit")
cmp "two parents" "$g3" "$m3"

# real git can read a commit minigit wrote
mkdir -p .git/objects/${m2:0:2}; cp .minigit/objects/${m2:0:2}/${m2:2} .git/objects/${m2:0:2}/ 2>/dev/null || true
[ "$(git cat-file -t "$m2")" = "commit" ] && echo "PASS git reads minigit commit"
exit $fail