# From a synthetic instrument to a paired decision

## Which observations count?

One independent unit contains a bank of 360 source instruments, a common initialization seed and one new target. Share them across all methods and settings in that unit. Never pool populations, count a fold as an instrument, or choose settings on assessment.

| Family | Unit IDs, inclusive | Role | Packets per unit |
|---|---|---|---:|
| 2 | 1–16 | Development only | 148 |
| 3 | 1–256 | Main assessment | 16 |
| 4 | 1–256 | Changed target dynamics and coverage | 16 |

In `rotary.hpp`, `key(f,u,r,j)` mixes the unsigned 64-bit sum of 205 shifted left 56 bits, family shifted 48, unit shifted 30, role shifted 20 and index `j` (default zero). The fields do not overlap over the listed ranges. The invertible mixer keeps distinct inputs distinct, including the earlier prefix 105. This is a claim about packed roots, not every downstream random draw. The 105 in `State::pack` is a format tag.

* Role 21 indices 0–359 generate source instruments in order. Role 22 initializes the common start. Roles 1, 2 and 3 select the target, its anchor centers and its batch permutation.
* Role 4 indices 0–3 supply four readings at each anchor. Roles 5 and 6 indices 1–32 supply acquired centers and readings in permuted order. Family 4 shifts the target angle law and transforms the second acquired angle by a signed square on the normalized range. Source instruments retain the original law.
* Role 10 indices 0–39 supply eight noisy probes per center. There are four anchor, 32 acquired and four nearby centers. `points` advances the random stream without using target answers. `queries` recovers answers after sealing. The disposable family 1 unit 998 belongs only to qualification. Other dormant header modes are outside the comparison.

That makes 472 roots per unit and 249,216 across 528 units. Eligibility requires **all** planned units, settings and endpoints, with finite valid fits and both audits. A failure ends the attempt incomplete. Keep partial records, with no replacement, retuning, rescoring or extension.

## Six arms, eight output codes

A phase map adds six trigonometric terms to each angle, twelve learned coefficients in total. A 35-coefficient Fourier regression then predicts the reading. Each source instrument supplies six readings at each of 16 centers. Positions 1–4 are support. Positions 5–6 form two query strata across the first four and last twelve centers.

| Arm | Code | What trains on source readings | What survives for a new target |
|---|---:|---|---|
| 1 | 1 | None | Original angles |
| 1 reference | 8 | None | K, a supplied approximation to the physics without instrument-specific parameters |
| 2 | 2 | One shared temporary regression | Phase map |
| 3 | 3 | A separate ridge fit to all 96 readings and its penalized loss | Phase map |
| 4 | 4 | Fit 64, differentiate the prediction loss on 32 through that fit | Phase map |
| 5 | 5 | Same split as 4 with original angles and learned ridge weights | Twelve log scales |
| 6 fitted | 6 | Rotate three folds, teach from fitted readings | Phase map |
| 6 held | 7 | Same folds, teach from held readings | Phase map |

Source ridge minimizes weighted squared error divided by total row weight plus ρ times squared coefficient norm. In sum units the penalty is ρ times the actual weight sum. Code 5 groups by absolute frequency pair, including DC. Exponentiate and normalize across the 35 coefficients to mean one. This gives eleven independent scales and modifies both source and target penalties.

Let S, Q₁ and Q₂ be unweighted mean squared errors for the 64, 8 and 24 readings. Code 2 uses .12 S + .28 Q₁ + .60 Q₂. Codes 3–5 also train a temporary head directly with .12 S + .07(.28 Q₁ + .60 Q₂), a total weight of .1816. The remaining .8184 multiplies the penalized fit objective for 3 or (.28 Q₁ + .60 Q₂)/.88 evaluated with the adapted head for 4 and 5. Thus the split keeps labels out of the inner solve while still exposing them to direct supervision.

Codes 6 and 7 each rotate out (1,2), (3,4) and (5,6) at every center. Each solves on the remaining 64 with supplied weights. The outer error gives equal weight per reading on the fitted 64 or held 32 respectively, with no auxiliary loss or outer penalty. Average the three gradients before each update. The starts, splits and tuning agree. Subsequent maps may differ.

## Selection and measurement

Use `loss.hpp` functions `option` and `update`. The paired start is .003 times the seeded draw, except that code 5 log scales start at zero. Adam uses .9, .999, epsilon 1e−8 and a [−.65, .65] clamp. Discard source heads and optimizer state.

* Each trained code has twelve settings per development unit. Codes 3–7 cross rates [.0005, .002, .008, .032] with ρ = [.005, .055, .6] / 64, penalty varying fastest. Code 2 uses those four rates followed by [.00075, .001, .0015, .003, .004, .006, .012, .016] with no penalty. Indices start at zero.
* Endpoint 0 uses 360 updates. Endpoint 1 takes the first four-update boundary reaching .0675 process CPU seconds including bank preparation and initialization. Continue to both endpoints on one path, cycling the same bank. Both fixed references get both rows without source training.
* Choose the lowest mean development acquired error at endpoint 0, with lower rate then lower penalty breaking ties. Codes 6 and 7 minimize their joint mean. The original selected indices for codes 2 through 7 were **0, 5, 3, 0, 7, 7**. These are checks on the output, never an input to tuning. Codes 3 and 4 selected .002 but ρ differed by 120× (.009375 vs .000078125).
* Fit each target from zero with a .055 sum penalty, including K, applying code 5's diagonal only there and in its source fits. Update on 16 anchors then 32 batches of four. Carry 117 moments and a 35-value right-hand side. Round-trip the state at batches 16 and 32. Each final packet predicts 32 old, 256 acquired and 32 nearby readings. Each stratum's error is its MSE divided by .5.

## Decision and limits

For every instrument use **100(1 − E₄/E₃)** on noisy acquired error at endpoint 0. Average the percentages within each assessment family. The interval is the mean ± 2.254715518617074 times sample SD / 16 (255 degrees of freedom). Two 97.5% paired t intervals give simultaneous 95% coverage across the two families for that contrast under the approximation. Pass when both lower bounds exceed 5. Drop when both upper bounds are at most 5. Otherwise report unclear. A CPU reversal limits any gain to equal exposure.

The reducer's `decision` covers only this primary test. Apply each further check separately with the same interval rule and both lower bounds above zero. These can only narrow a pass.

* `7v6` must pass to credit holding readings out. It reversed in both populations at both endpoints.
* `4v5` must pass to distinguish the recipe from this particular diagonal penalty. Original equal-update reductions were 51.19% [49.72, 52.67] and 45.34% [43.74, 46.95]. Other forms of regularization remain open.
* `within` measures the normalized fitting error difference 3 minus 4. Original gains were 105.05 [89.03, 121.06] and 146.36 [118.38, 174.34] millionths. To measure this, project noiseless truth onto the acquired 256 × 35 feature matrix's column space with singular values strictly above 10⁻¹² times the largest. Squared projection residual plus squared distance from predictions to projection equals clean error after normalization. Adding noise and the signed cross term recovers noisy error. No noiseless scores enter selection.

Keep K visible alongside the primary comparison. It had lower mean acquired error than 4 in both groups (.001583 vs .002091 and .002612 vs .002840). It was also smaller at restart. Neither this comparison nor the matched folds establish a general advantage over physical knowledge.

## Interpretation added after the study

The [development means](../../calibration/grid.tsv) put arm 3 at the largest penalty and arm 4 at the smallest. At rate 0.002 the three arm 3 errors still fell as the penalty rose (0.00295, 0.00270, 0.00232). Extending the grid might shrink or erase arm 4’s advantage. The matched folds favored fitting on the same readings used to teach the map. The [additional comparisons of 6 against 4 and 8 against 6](../../calibration/README.md#two-comparisons-added-after-seeing-the-results) were chosen after seeing the scores. They leave the decision rule and original summary unchanged.
