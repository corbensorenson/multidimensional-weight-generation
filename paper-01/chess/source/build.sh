#!/bin/sh
# Run from anywhere with one new output filename. No package manager required.
set -eu
[ "$#" = 1 ] || { echo "usage: sh build.sh NEW.html" >&2; exit 2; }
unset CDPATH
case "$1" in /*) out=$1 ;; *) out=$PWD/$1 ;; esac
cd "$(dirname "$0")"
export LC_ALL=C
umask 077
tmp=$(mktemp -d "${TMPDIR:-/tmp}/rook.XXXXXXXX")
trap 'rm -rf "$tmp"' EXIT
trap 'exit 1' HUP INT TERM
tmp=$(cd "$tmp" && pwd)
node --single-threaded --wasm-num-compilation-tasks=1 bundle.mjs input
"${CC:-cc}" -std=c11 -O3 -fno-fast-math -ffp-contract=off -Wall -Wextra -Werror \
    ../expand.c -o "$tmp/expand"
"$tmp/expand" ../fr4c-q16.bin "$tmp/table"
node --single-threaded --wasm-num-compilation-tasks=1 bundle.mjs pack "$tmp"
for policy in q0 q48 q80 full; do
    case "$policy" in
        full) ROOK_PACKET="$tmp/packed" ;;
        *)    ROOK_PACKET="$PWD/../fr4c-q16.bin" ;;
    esac
    export ROOK_PACKET
    rustc --edition=2021 --target wasm32-unknown-unknown --crate-type cdylib \
        --crate-name rook --cfg "reader=\"$policy\"" -D warnings \
        --remap-path-prefix="$PWD=chess/source" --remap-path-prefix="$tmp=chess/build" \
        -C opt-level=2 -C codegen-units=1 -C panic=abort -C strip=symbols \
        -C link-arg=--threads=1 lib.rs -o "$tmp/$policy.wasm"
done
node --single-threaded --wasm-num-compilation-tasks=1 bundle.mjs embed "$tmp" "$out"
