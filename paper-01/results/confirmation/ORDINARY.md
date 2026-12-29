# Comparing two 511-value classifiers

Direct won all ten pairs, averaging 99.056% against 98.449%. The gain of 0.607 percentage points has a paired 95% interval from 0.503 to 0.711. The schedule had been tuned for Direct. Training took 12,932.87 CPU seconds for Direct and 6,732.41 for ordinary, a ratio of 1.92. The two ordinary training lanes ran concurrently. Their separate start and finish records span 09:46:49 to 10:50:35 UTC on 28 December 2026, or 3,826 seconds. The individual elapsed times sum to 7,634.49 seconds because the fits overlap.

[View all ten differences and costs](pairs.md) · [Read the recorded counts](ordinary.tsv) · [Check the ordinary models](../../digits/README.md#check-the-ten-ordinary-models)

The fixed-recipe comparison pairs the ten Direct D4 starts (D01–D10) with the ordinary starts (O01–O10) by position and seed. The widths are 3,2,2,3,3 orientation groups and 7,7,8,8,8 ordinary channels. Both use 511 learned values, 25,680 updates of 256, the same 6,574,080 replacement draws over nine views, peak rate 0.030 and the terminal exponential average. Widths, initial weights and computation differ. This comparison does not isolate orientation sharing or establish equal training cost.

With the verified main table and ordinary table in this folder, run

```sh
LC_ALL=C awk -f check.awk starts.tsv decisions.tsv
LC_ALL=C awk -f ordinary.awk starts.tsv ordinary.tsv
```

Each difference is Direct hits minus ordinary hits divided by 100, in percentage points on the same 10,000 images. With ten complete pairs, the 95% interval is their mean ± 2.2621571628540993 times their sample standard deviation (divisor nine) divided by √10. A strictly positive lower endpoint favors Direct. A strictly negative upper endpoint favors ordinary. Otherwise the difference is unresolved. Direction uses the exact decimal coefficient and integer hit differences before display rounding. Uncertainty concerns variation across starts on shared images. The original Direct decision remains separate.

The four time totals cover training fits only. CPU is process user plus system time. Wall seconds are summed across attempts and can overlap. Known work on a failed start counts. A missing time withholds that total and the coverage column shows how many times were recorded. A missing score withholds the paired estimate. The other score stays visible.

## How to read [ordinary.tsv](ordinary.tsv)

Each row joins the original seed and slot to the terminal moving average. The times cover complete training processes, including input preparation within each process. The ordinary runs decoded their inputs and used temporary checkpoints in two concurrent lanes. Direct training used prepared inputs and retained checkpoints. These differences affect the timings.

```text
slot	seed	status	hits	images	mean_nats	train_process_cpu_s	train_wall_s	direct_hits	direct_process_cpu_s
```

- The first eight fields describe ordinary. Use the original unsigned seed, `SCORED`, correct count, `10000`, full mean loss in nats and the two measured times. For `FAILED`, enter `-` for hits, images and loss. Preserve known times. Use `NA` only for genuinely unavailable times on a failed start.
- The last two fields give the paired Direct hits and process CPU time. [The main table](starts.tsv) also supplies Direct elapsed time. The checker sums each time column before rounding.
- All ten positions contribute to the comparison. The table checker verifies arithmetic and consistency. A separate record is needed to authenticate the underlying measurements.

The comparison refuses a missing position, reversed files, a swapped seed, inconsistent Direct hits, a changed denominator, a score on a failed row or a missing time on a scored row. A disclosed failure is different from a missing row. For a Direct failure in the comparison input, keep its position, seed and training description, mark `Failed`, put dashes in score fields and preserve available times. The main table’s own verification remains a separate check.
