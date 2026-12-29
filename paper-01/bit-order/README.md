# Bit order in a Kronecker layer

**Can I rerun this?** Yes for the address operations and the arithmetic on [nine historical rows](../results/other-tests/bit-order.tsv). The original training and layout search remain historical.

From this directory, with a C++17 compiler and a POSIX shell, run

```sh
c++ -std=c++17 -O2 -fno-fast-math -ffp-contract=off order.cpp -o order
sh check.sh
./order report < ../results/other-tests/bit-order.tsv
```

Lower validation loss is better. For each paired start, subtract random and chosen losses separately from fixed. Sum each column of differences in ten-thousandths of a bit per byte. The random gain divided by the chosen gain is **2,901 / 3,581 = 81.01%**. Both means divide by the same three starts. This ratio measures how much of the improvement over fixed order one random layout per matrix per start recovered. It does not measure compression percentage or the share of matrix energy in the leading singular value. Random beat chosen on start 1. The three starts used one development slice.

## Try a matrix

Use row-major, whitespace-separated tokens. An order lists original bit numbers from the new most significant bit down. Bit zero is the original low bit. Use each digit from 0 through n−1 once for an axis of length 2ⁿ, with 1 ≤ n ≤ 10. Here the row order 102 sends original row 1 to row 2. Its inverse sends row 2 back to row 1. The two directions take the same order string.

```sh
printf 'a b c d e f g h i j k l m n o p\n' | ./order permute 102 0
./order permute 102 0 < matrix.txt | ./order unpermute 102 0
./order scatter 102 0 < matrix.txt | ./order gather 102 0
```

For the last two commands supply your own 8 × 2 matrix in `matrix.txt`. Both round trips preserve token content and normalize whitespace.

- **permute** writes W[i,j] to M[p(i),q(j)]. **unpermute** reads M back at those addresses.
- **scatter** goes directly from W to the matrix R used for the historical layout search. Split each permuted index into high bits for A and low bits for B. Give the extra bit to A for odd widths. With p = (a,b) and q = (c,d), write W[i,j] to R[(a,c),(b,d)]. Flatten each pair in row-major order. **gather** reverses that rearrangement.
- **expand** reads A followed by B as finite numbers. It returns W[i,j] = A[a,c] × B[b,d] in the original order using double precision. It cannot recover an arbitrary W from two smaller factors. Only the reindexing steps are bijective.

For the same 8 × 2 shape, A is 4 × 2 and B is 2 × 1. Supply ten numbers to generate sixteen entries.

```sh
printf '1 2 3 4 5 6 7 8 10 100\n' | ./order expand 102 0
```

| Historical W | Fixed row order | Fixed column order | A | B |
|---|---|---|---|---|
| 512 × 128 | 876543210 | 6543210 | 32 × 16 | 16 × 8 |
| 512 × 512 | 876543210 | 876543210 | 32 × 32 | 16 × 16 |
| 256 × 512 | 76543210 | 876543210 | 16 × 32 | 16 × 16 |

## Where reproduction stops

The historical recorder retained only A's bit prefixes. In the first layer of chosen start 0, the row prefix 30176 leaves 4! possible orderings of the B bits 2, 4, 5 and 8. They preserve the grouping but can address different B entries. The table gives no complete random or chosen permutations. The check uses explicit synthetic orders and covers all three shapes.

Recreating the original losses would require enwik8, the original numerical and random-number environment, the dense training probe, singular-value search and fresh predictor fits. The calculation uses nine rounded losses. Recorded times omit probe and search. This package includes no corpus, learned weights or training code.
