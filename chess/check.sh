#!/bin/sh
# Run in this directory. The target itself is not required.
set -eu
export LC_ALL=C
if test -e expand || test -e weights.bin || test -L expand || test -L weights.bin; then
    echo 'Use a clean copy without expand or weights.bin' >&2; exit 1
fi
hash() { shasum -a 256 "$1" | cut -d' ' -f1; }
test "$(hash fr4c-q16.bin)" = d38ad5a6f5b334926d51bba45f7d10696a20c9af07eadaf00579fe35656b8f7a || {
    echo 'Unexpected input digest' >&2; exit 1
}
"${CC:-cc}" -std=c11 -O3 -fno-fast-math -ffp-contract=off -Wall -Wextra -Werror expand.c -o expand
./expand fr4c-q16.bin weights.bin
test "$(wc -c < weights.bin)" -eq 98700
test "$(hash weights.bin)" = 78496e724a052f54ebec0c2ac93e949ebdb60717a6491cd7211497d3cb78cc9d || {
    echo 'Unexpected output digest' >&2; exit 1
}
echo 'Verified all 98,700 bytes against the original export digest.'
