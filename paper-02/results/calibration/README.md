# Can withholding source readings improve calibration?

**Fitted readings taught the better map on matched folds.** The registered recipe reduced error by 9.48% and 9.75% against separate heads tuned over the same limited grid. The two methods chose opposite ends of the penalty range. A larger penalty for the separate heads could shrink or erase that advantage. When we matched the folds, tuning and losses, teaching from held readings increased error by 4.23% and 3.22%. The supplied physics beat the headline recipe (arm 4) in both populations. It beat the fitted recipe (arm 6) on main, with no clear difference on shift.

This follow-up compares a separate fit for each source instrument against training with withheld readings. It uses fresh simulated instruments under stationary conditions. It leaves the earlier service failure unchanged and makes no claim about real instruments or forgetting.

## Verify the saved evidence

From this directory run

```sh
sh verify
```

Use a POSIX shell, a C++17 compiler (`CXX` defaults to `c++`), `awk`, `mktemp`, `cmp` and either `sha256sum` or `shasum`. The check runs offline in one lane. It verifies [checksums](SHA256SUMS), builds the original [reducer](reduce.cpp) in a temporary directory and requires a byte-identical [summary](summary). An [independent two-pass calculation](review.awk) checks the settings, row identities, error components, 32 arm summaries, all 48 contrasts and the decision. Its tolerance for floating-point differences is `1e-10 × (1 + |expected|)`. The temporary build is removed on exit.

This reproduces the original arithmetic from 8,192 saved score rows. The [development grid](grid.tsv) and [retrospective comparisons](retrospective.tsv) are supplementary tables. The original reducer does not calculate them. Steps for checking them appear below. The command does not generate instruments, tune or fit models, score predictions, verify the original timings or independently replicate the experiment.

## What changed

Each independent unit pairs a new bank of 360 source instruments with one new target. Each instrument has two rotating discs. The [main population](set3/scores) and [changed population](set4/scores) each contain 256 units. Cam dynamics and sampling coverage change together in the second. All arms share the unit. Folds and checkpoints add no independent observations.

The table and paper use output codes as arm numbers. The [protocol](../methods/calibration/PROTOCOL.md) groups these eight codes into six study arms, with two versions of the sixth arm and a separate physics reference.

| Arm | Coordinates and source training |
|---|---|
| 1 | Original angles, no source training |
| 2 | Learned map with one shared temporary head |
| 3 | Learned map with a separate regularized regression on all 96 readings per source |
| 4 | Learned map with a separate regression on 64 readings, trained through predictions on the other 32 |
| 5 | Original angles with learned diagonal penalties tied by frequency pair |
| 6 | Matched folds, prediction loss on the fitted 64 readings |
| 7 | Same folds, prediction loss on the held 32 readings |
| 8 | Supplied physical coordinates, no source training |

The map has 12 phase values. The diagonal in arm 5 has 12 positive scales with one normalization constraint. Arms 3–5 included 18.16% direct auxiliary loss. Thus even arm 4's map saw the held labels directly. Only its inner regression withheld them. Arm 3 also penalized source coefficients in the outer objective.

Arms 6 and 7 used one jointly tuned setting and the same three rotating folds. Each update averaged prediction gradients from three fits, without the auxiliary term or outer penalty. This comparison isolates which readings trained the map. The primary comparison changes several factors at once.

Every target starts with zero coefficients and 16 anchors. It refits a 35-value regression after each of 32 groups of four readings with penalty .055, modified by the diagonal in arm 5. Temporary source heads are discarded. The main error is mean squared error divided by .5 on 256 noisy queries near acquired centers. The 32 original and 32 nearby queries are separate checks.

## Check the limits of tuning

The [grid](grid.tsv) gives mean normalized error at sweep 32 after 360 updates. Every row uses the same 16 development units, each with 256 noisy queries. The four learning rates crossed three source penalties per unit weight (`rho`). Each arm’s [chosen setting](choice) is indexed by `k` starting at zero.

| At the chosen rate of 0.002 | Smallest penalty | Middle | Largest penalty |
|---|---:|---:|---:|
| Source penalty per unit weight | 0.000078125 | 0.000859375 | 0.009375 |
| Arm 3 · all readings | 0.00295 | 0.00270 | **0.00232** |
| Arm 4 · held readings | **0.00205** | 0.00212 | 0.00220 |

Minimizing `E3` and `E4` separately across all twelve rows gives settings 5 and 3. Arm 3's error was still falling as the penalty rose. Its selected penalty was 120 times arm 4's. We cannot tell how much of the assessment gain depends on the grid ending there. Minimizing the mean of `fitted` and `held` together gives setting 7 for arms 6 and 7. The grid contains development means, so it supports checking the selections but cannot reconstruct all individual development errors.

## Read the original result

For each unit compute `100 × (1 − candidate error / reference error)`, then average across units. Positive means the candidate has lower error. Brackets show two-sided 97.5% paired t intervals with 255 degrees of freedom. This gives simultaneous 95% coverage over the two populations for each contrast under the t approximation. It does not cover all 48 contrasts jointly.

| Candidate vs reference | Endpoint | Main (%) | Changed (%) |
|---|---|---:|---:|
| 4 vs 3 | 360 updates | 9.48 [8.47, 10.50] | 9.75 [8.54, 10.96] |
| 4 vs 3 | Common CPU | 11.59 [10.39, 12.78] | 10.71 [9.23, 12.19] |
| 7 vs 6 | 360 updates | −4.23 [−5.75, −2.72] | −3.22 [−5.19, −1.25] |
| 7 vs 6 | Common CPU | −4.48 [−6.08, −2.88] | −3.51 [−5.85, −1.16] |
| 4 vs 8 | 360 updates | −33.50 [−36.84, −30.15] | −12.88 [−16.94, −8.83] |

Only 4 vs 3 at 360 updates decides the registered result. Both lower bounds must exceed 5% to pass. Both upper bounds at or below 5% drop the claim. Otherwise the result is unclear. The CPU checkpoint used the first four-update boundary reaching 67.5 ms of process CPU including preparation on a shared Apple M1. It is a second measurement along the same training path.

## Two comparisons added after seeing the results

At 360 updates, arm 6 beat arm 4 in both populations. This comparison changes tuning, losses and computational work. Arm 6 averages three fits per update and arm 4 uses one. The supplied physics gave lower error than arm 6 on main. On the changed population the interval includes zero.

| Candidate vs reference | Main (%) | Changed (%) |
|---|---:|---:|
| 6 fitted vs 4 held recipe | 16.16 [14.41, 17.91] | 7.02 [4.49, 9.55] |
| 8 physics vs 6 fitted | 7.34 [5.50, 9.18] | −1.94 [−4.73, 0.84] |

To check the [paired calculations](retrospective.tsv), use `set3/scores` and `set4/scores` separately. Keep endpoint 0 in column 5. Within each unit (column 2), look up both arms (column 3) and form the percentage reduction above using acquired errors (column 6). Each row in the result table averages 256 paired percentages. Compute the sample standard deviation with divisor 255 and multiply it by 2.254715518617074 / 16 to get the half-width. Add and subtract that half-width before rounding. These nominal 97.5% intervals describe the saved observations. They do not account for choosing comparisons after inspecting results or change the registered decision.

## File keys

* `choice` lists arm and selected setting. Arms 1 and 8 always use setting 0.
* `grid.tsv` covers arms 3, 4, 6 and 7. Its difference columns use second error minus first, in millionths or as a percentage of the first. Negative values favor arm 4 over 3 or arm 7 over 6, respectively. These are differences of development means.
* `retrospective.tsv` gives the assessment mean, sample standard deviation, interval half-width, bounds and number of positive paired reductions for each added contrast. Positive reduction favors the candidate.
* Each score row lists population (3 main, 4 changed), unit, arm, setting, endpoint (0 exposure, 1 CPU), acquired, original, nearby, outside-span, within-span, clean, noise, signed cross term and rank. Outside-span plus within-span gives clean error. Clean plus noise plus cross gives measured acquired error. Every feature matrix had rank 35.
* `level` gives population, endpoint, arm, eight mean components and minimum rank. `contrast` gives population, endpoint, name, unit count, mean, lower and upper bounds, sample standard deviation and positive count. Names such as `4v3` use percentages. The remaining six names use arm 3 minus arm 4 in normalized error units. A positive signed cross-term difference alone has no performance interpretation.
