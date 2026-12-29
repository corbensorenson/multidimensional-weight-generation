#!/bin/sh
set -eu
# Run in this directory after building ./order. No training files needed.
./order check
# 8 by 4. Bit order 102 is a three-cycle and differs from its inverse.
w='0 1 2 3
4 5 6 7
8 9 10 11
12 13 14 15
16 17 18 19
20 21 22 23
24 25 26 27
28 29 30 31'
r='0 2 16 18
1 3 17 19
4 6 20 22
5 7 21 23
8 10 24 26
9 11 25 27
12 14 28 30
13 15 29 31'
m='0 2 1 3
16 18 17 19
4 6 5 7
20 22 21 23
8 10 9 11
24 26 25 27
12 14 13 15
28 30 29 31'
test "$(echo "$w" | ./order permute 102 01)" = "$m"
test "$(echo "$m" | ./order unpermute 102 01)" = "$w"
cols='a b c d e f g h
i j k l m n o p'
rotated='a e b f c g d h
i m j n k o l p'
test "$(echo "$cols" | ./order permute 0 102)" = "$rotated"
test "$(echo "$rotated" | ./order unpermute 0 102)" = "$cols"
test "$(echo "$w" | ./order scatter 102 01)" = "$r"
test "$(echo "$r" | ./order gather 102 01)" = "$w"
test "$(echo '1 2 3 4 5 6 7 8 1 2 3 4' | ./order expand 102 01)" = '1 2 2 4
3 4 6 8
5 6 10 12
7 8 14 16
3 6 4 8
9 12 12 16
15 18 20 24
21 24 28 32'
test "$(echo 'x y z w' | ./order scatter 0 0)" = 'x
y
z
w'
reject() {
  if ./order "$@" >/dev/null 2>&1; then echo "unexpected acceptance $*" >&2; exit 1; fi
}
echo "$w" | reject scatter 112 01
echo "$w" | reject gather 103 01
echo "$w" | reject scatter 10 01
echo 'a b c' | reject scatter 0 0
echo '1 2 3 4 5 6' | reject expand 0 0
echo '1 2 3 4 abc' | reject expand 0 0
echo '1 2 3 4 1e308' | reject expand 0 0
reject report < /dev/null
printf 'seed\tgrouping\tfactor_values\tbits_per_byte\tfit_and_eval_elapsed_s\n0\trandom\t2688\t1.0000\t1\n' | reject report
echo 'Synthetic orientation, inverse, factor product and rejection checks passed.'
