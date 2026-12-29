# What can the historical searches tell us at comparable size?

**Within the 157 historical final records, no ordinary and group-sharing runs match exactly on size, training settings and the other recorded architecture controls.** The closest controlled comparison has one ordinary model, one seed and three C4 widths. At 30 epochs, seed 0 and peak rate 0.03, the 683-parameter ordinary model (R039) reached 98.28% validation accuracy. C4 reached 99.02% at 689 parameters (R034), 98.98% at 695 (R035) and 99.06% at 676 (R036). The smallest C4 model in that comparison gained 0.78 percentage points while using seven fewer parameters. All four use `gnet` and batch normalization. Widths change with sharing.

The [separate 377-parameter experiments](../digits/equal-size.md) deliberately matched trained size and training exposure. Those runs are outside the search analyzed here.

## How much depends on the comparison?

The table below holds recorded training settings fixed and **allows architecture differences**. Each row includes every available group–ordinary pair within the size gap, relative to the smaller model. Each training setting gets equal weight after averaging its pairs. A positive difference favors group sharing. Counts refer to comparisons that can reuse the same models.

| Maximum gap | Settings | Group / ordinary runs | Higher / tied / lower | Validation difference, pp |
|---|---:|---:|---:|---:|
| Exact | 1 | 1 / 2 | 2 / 0 / 0 | +0.50000 |
| 1% | 4 | 12 / 22 | 34 / 0 / 1 | +0.40385 |
| 3% | 4 | 20 / 28 | 87 / 0 / 1 | +0.47298 |
| 5% | 4 | 21 / 28 | 100 / 0 / 1 | +0.50183 |
| 10% | 4 | 22 / 28 | 114 / 0 / 4 | +0.49650 |
| 20% | 5 | 26 / 29 | 157 / 1 / 11 | +0.46097 |
| Any | 5 | 44 / 29 | 257 / 2 / 73 | +0.32250 |

- **Exact size** occurs in just one of 73 size × training cells. At 693 parameters D4 (R053) scored 98.96% against two ordinary models at 98.46% (R089, R112). Both ordinary runs use a different implementation and normalization. R112 also changes activation. Only R089 passes the intermediate architecture check. Across that intermediate check the mean changes from +0.545 pp within 5% to −0.025 pp without a size limit.
- **Within 5%**, the four means were +0.607 pp at 30 epochs (seed 0) and +0.440, +0.527 and +0.433 at 60 epochs (seeds 0–2). The reversal was C4 at 567 vs ordinary at 563, 98.08% vs 98.20% (R065, R120). All 57 comparisons with a smaller group model favored it, reusing just 12 group and 25 ordinary runs. Keeping each model once, in order of absolute parameter gap then group ID then ordinary ID, leaves 14 gains and one loss across all size directions (+0.448 pp).
- **Search effort** also differs. Compare within a training setting and fixed 50-parameter bands starting at 1. Six cells overlap. Giving each cell equal weight, the mean difference is +0.435 pp for typical runs and +0.450 pp for each side’s best. Giving both sides as many tries as the smaller search yields +0.393 pp for the expected best, averaging over all equally likely subsets without replacement. All six cells stay positive. This adjusts for recorded opportunity counts only. It cannot undo prior tuning or recover missing attempts.

## What went into the comparison?

Of 157 final records, exclude in order 1 timing probe, 1 teacher, 18 distillation runs, 2 ambiguous starts, 2 missing starts, 7 missing data banks and 20 incomplete training descriptions. The separate 19 unfinished entries comprise 12 partial runs, 5 starts and 2 extra starts linked to the ambiguous finals. Of 106 eligible runs, 53 have named group sharing and 42 have no named sharing and dense pointwise weights. The other 11 have non-dense mixers with no named sharing. None match ordinary models within 20%. At unrestricted gaps all 12 such pairs favor larger ordinary models (mean −1.507 pp, minimum gap 54.95%).

Training matches require identical seed, epochs, data bank and row count, batch, peak rate, recorded augmentation, regularization, precision and other training flags, device and threads. The intermediate check also matches activation, slope, spatial basis size, head, pooling, stem pooling, block and pointwise form. The strict check matches all remaining recorded controls except width specifications and sharing. Missing structural flags match only identical placeholders. Ties use displayed validation precision. The tables cannot establish identical draws, compute, or unseen-image performance. These historical searches support a descriptive comparison of model designs. They do not isolate the effect of sharing.

## Reproduce offline

From this folder run `sh compare /path/to/results` with the results directory. Its `history/` folder contains the original `all-runs.tsv` and `unfinished.tsv`. This checks both file hashes and reproduces [all 42 rows](comparison.tsv) byte for byte with standard shell tools, awk and sha256sum or shasum. Append `flow`, `arms`, `pairs`, `breakdown`, `chosen` or `effort` to inspect eligibility, every run, all matched differences, the 5% breakdown, disjoint pairs or the search cells. G denotes group, U ordinary and X other mixers. Keys number distinct settings in order of first appearance at each level. Only validation scores enter the calculations.
