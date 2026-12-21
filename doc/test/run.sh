#!/bin/sh
# Build and run unit tests on Linux (gcc/clang)
# Usage: sh doc/test/run.sh
# Requires: build-essential, libcap-dev (for core/system/priv.c)
set -eu

ROOT=$(CDPATH= cd -- "$(dirname -- "$0")/../.." && pwd)
OUT=${TMPDIR:-/tmp}/xebec_unit_test
CC=${CC:-gcc}
CFLAGS="-std=c11 -D_POSIX_C_SOURCE=200809L -I$ROOT"

mkdir -p "$OUT"

run_test() {
    name=$1
    shift
    "$CC" $CFLAGS -o "$OUT/$name" "$@" -lm
    "$OUT/$name"
}

# format
run_test test_format \
    "$ROOT/doc/test/unit/core/format/test_format.c" \
    "$ROOT/core/format.c" \
    "$ROOT/core/mem.c"

# as/ini
run_test test_as \
    "$ROOT/doc/test/unit/core/as/test.c" \
    "$ROOT/core/as/ini.c" \
    "$ROOT/core/error.c" \
    "$ROOT/core/struct/arena.c" \
    "$ROOT/core/struct/string.c" \
    "$ROOT/core/mem.c"

# struct: exclude realm.c
STRUCT_SRC=""
for f in "$ROOT"/core/struct/*.c; do
    case "$f" in
        */realm.c) ;;
        *) STRUCT_SRC="$STRUCT_SRC $f" ;;
    esac
done
run_test test_struct \
    "$ROOT/doc/test/unit/core/struct/test_struct.c" \
    $STRUCT_SRC \
    "$ROOT/core/mem.c" \
    "$ROOT/core/algo/sort.c"

# realm
run_test test_realm \
    "$ROOT/doc/test/unit/core/struct/test_realm.c" \
    "$ROOT/core/struct/realm.c"

# system
set -- "$ROOT"/core/system/*.c
"$CC" $CFLAGS -o "$OUT/test_system" \
    "$ROOT/doc/test/unit/core/system/test_system.c" \
    "$@" \
    -pthread -ldl -lm -lcap
"$OUT/test_system"

# diag/relay
set -- "$ROOT"/core/system/*.c
"$CC" $CFLAGS -o "$OUT/test_relay" \
    "$ROOT/doc/test/unit/core/diag/test_relay.c" \
    "$ROOT/core/diag/relay.c" \
    "$ROOT/core/mory/mory.c" \
    "$ROOT/core/mem.c" \
    "$ROOT/core/struct/buffer.c" \
    "$@" \
    -pthread -ldl -lm -lcap
"$OUT/test_relay"

# diag/log/debug
set -- "$ROOT"/core/system/*.c
"$CC" $CFLAGS -o "$OUT/test_log_debug" \
    "$ROOT/doc/test/unit/core/diag/test_log_debug.c" \
    "$ROOT/core/diag/relay.c" \
    "$ROOT/core/diag/log.c" \
    "$ROOT/core/diag/debug.c" \
    "$ROOT/core/format.c" \
    "$ROOT/core/struct/string.c" \
    "$ROOT/core/struct/buffer.c" \
    "$ROOT/core/mory/mory.c" \
    "$ROOT/core/mem.c" \
    "$@" \
    -pthread -ldl -lm -lcap
"$OUT/test_log_debug"

echo "all unit tests passed (linux)"
