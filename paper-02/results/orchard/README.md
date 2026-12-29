# Orchard · Check the saved results

After 16 shared choices and outcomes, the learned grouping improved accuracy on cues still untried in that game. An ordinary table applying the same signed updates tied it.

| Grouping | Main | Shifted |
|---|---:|---:|
| Initial | 26.53% | 26.33% |
| Learned | 77.30% | 63.09% |
| Ordinary equivalent | 77.30% | 63.09% |

## Verify offline

From this directory run

```sh
sh verify
```

Use a POSIX shell, `mktemp`, `gzip`, `shasum` or `sha256sum`, and a C++17 compiler. Set `CXX` to a single compiler executable to override `c++`. The check needs a writable temporary directory that permits execution. Allow 64 MiB of temporary space. Compilation and checking together took about 3–4 seconds on a shared Apple M1 with Apple Clang 21 or GNU GCC 15.2.

[verify](verify) checks SHA-256 values for the reader and eight evidence files. It builds [reader.cpp](reader.cpp) and unpacks the counts under `TMPDIR` or `/tmp`, removing the temporary directory on exit. A successful check confirms 892 paired comparisons and 48 decisions. Four strict early comparisons against the ordinary table missed, one per population under each of two CPU policies. The reader returns a failure status for changed evidence or inconsistent arithmetic.

## Follow the evidence

The [roster](roster.txt) lists block number, population, starts and series IDs. The 369 blocks contain 3,072 series each in populations 0 and 1, and 256 in each challenge population 2–9. Each series pools eight starts. IDs are local to a population. The two compressed tables retain selected integer columns from the original block summaries.

Read the arm suffix F as initial, G as learned and N as the ordinary signed table. H freezes after one game, D permutes cues, J uses random balanced groups, R matches the number of changed relationships, U shuffles earlier evidence and Y changes gains. In live play K uses pairwise residuals, L reassigns old games and W uses a wide ensemble. The small and large variants use 4 and 64 KiB limits.

- [Map counts](maps.tsv.gz) cover games 5–8. Labels T4 through T7 count preceding games and TX pools the four. The reader reconciles the four rows to TX. For each grouping it divides `u16` by `n16` within each series, then averages those accuracies equally. Earlier games could have shown these cues. The [prefix table](prefix.tsv) contains the displayed TXF, TXG and TXN results, with other prefixes and controls. Its `early` rows describe a separate sequence of player-chosen actions.
- [Live counts](players.tsv.gz) include catches, return probes, old answers, cumulative CPU microseconds, saved bytes and evictions. P denotes uncapped play, C the common dispatch limit and B play without a badge for recognizing old games. [Live means](live-means.tsv) include recorded costs per start. Capped runs lacked return probes, marked NA. [Retention totals](retained.tsv) separate broken and repaired answers.
- [Paired estimates](bounds.tsv) use series as the statistical unit. Differences generally subtract the named comparison from the learned player. Gross loss divides breaks by initially correct answers. Net loss divides breaks less repairs by all old opportunities. The reader checks means, intervals, extrema, leave-one-out limits and positive counts. The [decision rules](decisions.tsv) use adjusted bounds of four standard errors, with a conservative incidence bound for all-zero differences. Comparison tolerance is 10⁻⁷ for published percentages and 10⁻⁶ for mean CPU and bytes.

The reader checks arithmetic on saved counts. Individual choices, hidden answers and random tapes are absent. It cannot independently verify the sequence of feedback, reproduce timing or establish that any recorded storage format was minimal. The game used a supplied assumption of four equal groups. The shifted population changed the grouping law, added an exception and made one belt rare.

## How to interpret a pass

The original two reductions and the saved reader agree on all 48 decisions. Six historical differences in the last printed decimals concerned challenge summaries only, at most 10⁻¹¹ points. The compact tables omit fields required for a new full reduction.

The learned grouping used 5,405 saved bytes in the eight-game comparison. The ordinary equivalent stored 9,501, including 4,096 bytes of scores that can be reconstructed from each original slot’s grouping and counts. The cost of rebuilding them was not measured. The half-size comparison used a different wide ensemble at 13,597 bytes. None of these sizes establishes a minimum.

The grouping assumption mattered. With two or eight true groups the pairwise control led the learned player. Even with the original four groups, eight retained games and a recognition badge were a special case. Over 32 games, seven evictions led to gross losses of 16.075% and 15.466% of previously correct answers.

## Two checks on earlier answers

In [live counts](players.tsv.gz), select panel 1 and arm PL for the shifted player that refits under the latest grouping. Compute `100 × rareBroken / rareBefore` in each of the 3,072 series and average equally. The player broke **6.94% per series** on average. Pooling the counts gives 54,792 breaks among 797,760 previously correct rare answers, or 6.87%. Pooling weights series with more such answers more heavily.

The [reversal tally](reversal.tsv) gives the counts behind the separate **8.45%** first-choice result. On return the badge was unchanged but the correct tool changed. In the 32-game challenge on panel 8 the learned player (VG) chose correctly on its first try in 173 of 2,048 starts. Divide 173 by 256 series × 8 starts and multiply by 100. Panel 7 gave the same tally. These are separate challenges. The tally supplements the reader and can be checked by hand.
