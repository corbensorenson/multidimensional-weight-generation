# How far should one observation travel?

**Paper 2 · Saved results · Version 1.0.0**

To check the tables, run this command from the paper folder containing `verify`.

```sh
sh verify
```

The command checks the [file inventory](SHA256SUMS), compiles six small readers in temporary directories and checks the arithmetic offline. It stops at the first failure. A successful run ends with **PASS  All six saved-result checks completed.** Some scientific comparisons failed. A successful check confirms those outcomes too.

Use a POSIX shell, standard tools including `awk`, `cmp`, `gzip`, `mktemp` and `shasum` or `sha256sum`, and a C++17 compiler with assertions enabled. Set `CXX` to one compiler executable if needed. Allow at least 64 MiB of temporary space in a directory where programs can run. Use an absolute `TMPDIR` outside the package. No network, installed machine-learning framework, training or model files are needed.

## Which evidence answers my question?

Each row links to a self-contained reader. To check just one table, enter its folder and use the command shown.

| Question | Reader | What to look for |
|---|---|---|
| Does a learned grouping help on an untried cue? | [Orchard](orchard/README.md) · `sh verify` | After 16 common observations, probe accuracy rose from 26.53% to 77.30% and from 26.33% to 63.09%. An ordinary table implementing the rule tied. Four of 48 decision checks missed. The pairwise rival was absent here. See [reversal counts](orchard/reversal.tsv) for the separate badge challenge. |
| Does borrowing help in a delivery game? | [Delivery](delivery/README.md) · `sh check` | Borrowing improved early delivery by 34.32 and 27.96 points over the signed baseline. Ordinary counts with the same guard still led by 0.53 and 1.70 points. At the two CPU limits, borrowing reduced full lamp delivery by 3.38 and 7.11 points. See the [estimator counts](delivery/estimator.tsv) for the separate orientation comparison. |
| Does an instrument calibration survive service? | [Instruments](instruments/README.md) · `sh verify` | A stationary map helped. After service, discounting old readings raised error by 55.04% and 46.29% against local offsets. The reader reconstructs 88 contrasts. |
| Did withholding readings cause the gain? | [Calibration](calibration/README.md) · `sh verify` | The full recipe beat the separate heads by 9.48% and 9.75% on a limited grid. Both penalties hit a boundary. A larger rival penalty could erase the gain. With matched folds, withholding raised error by 4.23% and 3.22%. The fitted variant also beat the headline recipe in a retrospective check. The supplied physics beat the headline recipe (arm 4) in both populations. It beat the fitted recipe (arm 6) on main, with no clear difference on shift. |
| Can the same stored edit still be used? | [Rook](rook/README.md) · `sh check` | The guarded search kept 6,353 original requests reachable, but just 2,990 original instructions still worked. The seven-byte exception requires a writable expansion and decoder. |
| Does more overlap imply fewer digit errors? | [Digits](digits/README.md) · `sh check` | The fitted slope is negative across eight layouts. All four unadjusted 95% paired intervals at equal overlap include zero. Layout and symmetry vary together. The validation images had been examined before. |

## What is recoverable?

- **Saved arithmetic.** Orchard uses selected counts, calibration uses score rows, and instruments uses paired summary fields. Delivery, Rook and digits retain selected comparison tables. Read each guide for units, denominators and missing evidence. In the last three readers, `sh check --test` also challenges the reader and checksums with eight changes to temporary copies.
- **A specific update.** The [examples](../examples/README.md) show two mathematical constructions and a fixed game trace. Run `sh check-examples` from the paper folder to check those separately.
- **How the studies were implemented.** The [method sources](methods/README.md) cover Orchard and the later calibration study. You can compile them without starting either study. They have stricter platform requirements than the readers.

A digest catches changes relative to a trusted version. Keep the entry scripts and their manifest pins from a trusted copy. A checksum cannot establish how the original measurements were made. These files cannot reconstruct missing action histories, fitted models, raw images or original machine timings. Identical copies of code or counts add no independent observations.

Original code is covered by Apache 2.0. Original explanatory material, figures and results are covered by CC BY 4.0. Existing third-party terms continue to apply. No libraries, datasets of images or trained model weights are distributed here.

## Three details worth checking

1. Orchard’s probe asks what the player predicts without acting. Its live catch rate also depends on which tools the player chose. Compare the `TXG_u16` and `TXG_early` rows separately in the [prefix table](orchard/prefix.tsv).
2. At 92 µs per room the signed delivery player cleared both required mean margins against pooling in both populations. It still trailed the guarded ordinary player. In the [printed checks](delivery/expected.txt), compare `cpu2.1i` with `cpu2.4i`. Unrestricted, CPU-limited and deadline conditions use different tape sets.
3. In the [calibration summary](calibration/summary), compare `4v3` with `7v6` before interpreting a lower error as evidence for withholding. Only the first contrast at 360 updates determined the registered decision. Inspect the [development grid](calibration/grid.tsv) and [two retrospective contrasts](calibration/retrospective.tsv) separately.
