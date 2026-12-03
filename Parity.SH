#!/usr/bin/env bash
# Hash-parity test: minigit vs real git. Usage: tests/parity.sh /path/to/minigit
set -euo pipefail
BIN=$(realpath "$1")
T=$(mktemp -d); cd "$T"
git init -q real; "$BIN" init >/dev/null
fail=0
check() {  # name, file
  g=$(git -C real hash-object "$2" 2>/dev/null || git hash-object "$2")
  m=$("$BIN" hash-object -w "$2")
  if [ "$g" = "$m" ]; then echo "PASS $1  $m"; else echo "FAIL $1  git=$g mine=$m"; fail=1; fi
}
printf 'hello\n' > a.txt;            check "hello"   a.txt
: > empty.txt;                       check "empty"   empty.txt
head -c 100000 /dev/urandom > b.bin; check "binary"  b.bin
seq 1 5000 > big.txt;                check "multi-block" big.txt
# round trip
h=$("$BIN" hash-object -w a.txt)
[ "$("$BIN" cat-file -t $h)" = "blob" ] && [ "$("$BIN" cat-file -p $h)" = "hello" ] && echo "PASS round-trip"
mkdir -p real/.git/objects/${h:0:2}; cp .minigit/objects/${h:0:2}/${h:2} real/.git/objects/${h:0:2}/
[ "$(git -C real cat-file -p $h)" = "hello" ] && echo "PASS git reads minigit object"
exit $fail