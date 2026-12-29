# How much memory does a decoder need between calls?

At width 256 with one stream, **Blocks retains 4,616,168 bytes**. A full reader that released its factors after building the matrices would retain **8,122,856 bytes**. That gives a **1.76×** ratio, or **43.2% fewer bytes** with Blocks. This is recalculated storage. The benchmark timed a full reader that kept its factors.

[Explore the memory limits](https://corbensorenson.github.io/multidimensional-weight-generation/paper-01/examples/cache.html). Set the limit to **8,122,856** bytes. At width 256 with one stream the recalculated full reader fits exactly. The original Full reader exceeds that limit by 1,187,328 bytes.

## What changes when the reader releases the factors?

The six projection matrices take 4,718,592 bytes. The original Full reader also kept the 1,187,328 bytes of trained factors that generated them. Once the matrices are fixed, the decoder can use them without reading those factors again. **Dense only** is the estimate for that case. It would require releasing the factor storage after expansion.

| Width 256, one stream | Factors (B) | Generated cache (B) | Projection total (B) | All tensors (B) | Measured bytes/s |
|---|---:|---:|---:|---:|---:|
| Full | 1,187,328 | 4,718,592 | 5,905,920 | 9,310,184 | 841 |
| Dense only (estimate) | 0 | 4,718,592 | 4,718,592 | 8,122,856 | — |
| Blocks | 1,187,328 | 24,576 | 1,211,904 | 4,616,168 | 487 |
| Direct | 1,187,328 | 0 | 1,187,328 | 4,591,592 | 445 |

The estimated dense reader needs **3.89×** the projection storage of Blocks. The two rows differ by 3,506,688 bytes. Adding the same 3,404,264 bytes for other parameters, buffers and one stream of state brings the ratio down to 1.76×. In the original timings Blocks processed **57.9%** as many bytes per second as Full. We have no speed measurement for Dense only.

## What changes with width and stream count?

The following totals count persistent tensor contents in bytes. The ratio column divides the recalculated Dense only total by the Blocks total. The speed column compares the two **timed** readers using unrounded rates across all active streams.

| Width | Streams | Full | Dense only (estimate) | Blocks | Direct | Total ratio | Blocks speed / Full |
|---:|---:|---:|---:|---:|---:|---:|---:|
| 64 | 1 | 737,000 | 655,592 | 466,664 | 442,088 | 1.40× | 49.1% |
| 64 | 8 | 1,427,368 | 1,345,960 | 1,157,032 | 1,132,456 | 1.16× | 46.7% |
| 128 | 1 | 2,529,768 | 2,227,176 | 1,374,696 | 1,350,120 | 1.62× | 58.8% |
| 128 | 8 | 3,910,056 | 3,607,464 | 2,754,984 | 2,730,408 | 1.31× | 46.2% |
| 256 | 1 | 9,310,184 | 8,122,856 | 4,616,168 | 4,591,592 | 1.76× | 57.9% |
| 256 | 8 | 12,070,312 | 10,882,984 | 7,376,296 | 7,351,720 | 1.48× | 63.6% |

More streams share the same projections but each adds its own state. At width 256 the saving remains 3,506,688 bytes with eight streams, now **32.2%** of the estimated dense total.

| Width | Trained factors (B) | Dense only projections (B) | Blocks projections (B) | Projection ratio |
|---:|---:|---:|---:|---:|
| 64 | 81,408 | 294,912 | 105,984 | 2.78× |
| 128 | 302,592 | 1,179,648 | 327,168 | 3.61× |
| 256 | 1,187,328 | 4,718,592 | 1,211,904 | 3.89× |

## Reconstruct the counts

The entry, shared recurrent middle and exit stages each have two feedforward projections. Each projection defines `3d × d` weights at width `d`, with 16 terms of the form `A ⊗ B ⊗ C`. Each scalar occupies four bytes (binary32).

- **Factors.** A has shape `(3d/8) × (d/8)`, B is 4 × 4 and C is 2 × 2. The six projections use `6 × 16 × (3d²/64 + 16 + 4)` trained values. At width 256 these 296,832 values define 1,179,648 matrix entries.
- **Full** expands once and keeps `4 × 6 × 3d²` matrix bytes alongside all parameters. **Dense only** subtracts the trained factor bytes once from that total.
- **Blocks** stores all factors plus 16 small matrices `(B ⊗ C) / 4` per projection. This adds `4 × 6 × 16 × 8 × 8 = 24,576` bytes. The reader applies A and those blocks directly. A dedicated frozen implementation could also release B and C after forming the blocks, saving another 7,680 bytes. The recorded Blocks reader kept them, so the tables include them.
- **Direct** retains all factors and rebuilds the small matrices on each application.
- **Common costs.** Other parameters take `4 × (10d² + 378d + 266)` bytes. Buffers add 384 bytes. After 96 positions each stream adds `4 × (4 × 96 × d + d + 16)` bytes for two key/value banks, the last width-sized vector and a 16-value running sum.

Resetting context clears stream state. Cached tensors survive a reset and must be regenerated if the parameters change. A reader that released factors would need them again for regeneration. The benchmark held several readers together and shared a model. The tables count one policy at a time, charging shared tensors once. They exclude temporary products, runtime and allocator overhead. The estimates describe inference after construction. They establish neither peak process memory nor training savings.

## Check the tables

[All 18 archived rows](cache.tsv) retain their original byte counts and timings. The [six recalculations](cache-storage.tsv) separate the two storage ratios from the measured speed percentage. From the source root, `sh verify` checks the original counts and median rates. To reproduce both companion tables, run these commands in `results/other-tests/`.

```sh
cc -std=c11 -O3 -fno-fast-math -ffp-contract=off cache-check.c -lm -o cache-check
./cache-check --storage < cache.tsv | cmp - cache-storage.tsv
./cache-check < cache.tsv | cmp - cache-check.tsv
```

## How the measurements were made

The archived benchmark used one seed-41 checkpoint per width, PyTorch 2.8.0 on an arm64 Darwin CPU and one computation thread. The archive does not identify the chip model. For each stream count the benchmark warmed each reader once. It then tried all six orders of the three policies. Each timed pass included resetting the reader and consuming 96 input bytes per stream. It excluded checkpoint loading, reader construction and sampling. Throughput is `96 × streams` divided by the median of the six elapsed times. Other work was running.

**Does the speed ranking hold up?** Full matrices had the lowest median time in all six combinations of width and stream count, even after dropping any one time or one from each side of a comparison. At width 256 with eight streams, rebuilding blocks on demand led cached blocks by 1.91 ms per pass. Dropping one time flipped that lead in 6 of 12 cases. Comparing each of six block times with each of six on-demand times favored blocks 20 times and rebuilding 16 times. These comparisons reuse timings. Neither approach has a reliable speed lead here. Rebuilding saves 24,576 bytes at either stream count, or 0.53% of the block reader’s tensor bytes with one stream and 0.33% with eight. [Check the arithmetic](cache-check.tsv).

In the [sensitivity table](cache-check.tsv), each triple reports how often A was faster, tied or slower. `drop_one` removes one of the 12 times and `drop_each` removes one from each reader in all 36 combinations. `raw` compares each time for A with every time for B. The memory columns compare original reader totals, including all factors. They show the bytes saved by switching from A to B and the percentage of A’s total tensor bytes.

Blocks and Direct matched the full reader’s highest-scoring byte at all 2,304 positions per width on 24 development contexts, eight each from code, prose and mathematics. Additional reset checks reused subsets of one and eight streams. The largest absolute logit difference across all checks was 0.000015259 after rounding. This establishes agreement of the observed top choices. Floating-point scores differed, so other inputs, ties or sampling could give different results.

**Source.** Historical Foundation incremental projection benchmark, `factor_read.json`, comparing cached, small and direct readers. The archived table preserves all six elapsed times per setting. Its byte counts describe one policy in use. The integer rates above round the original aggregate throughput.
