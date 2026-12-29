# What one cache fill costs

[Per-game measurements](rook-cost.tsv) · [Offline arithmetic](rook-cost.awk). From the `paper-01` folder, run `LC_ALL=C awk -f results/chess/rook-cost.awk results/chess/rook-cost.tsv`. These are retrospective calculations on fixed searches. There was no new benchmark.

## Reading the rows

Rook14 (R14) denotes the two development games and Rook15 (R15) the six comparison games. A game ID gives the study, opponent index where needed and game index. Each pair has the same referee seed and opposite target colours. The target searched to depth six with noise off. Opponent depth and noise seed are listed. Within a game the saved replays match on moves, depths, scores and node counts. Use the target's moves only. The same moves and nodes occur in several reader rows.

Charged work is the arena's weighted WebAssembly instruction count including its memory surcharge for linear memory, files and code. `docking_per_move` is the component already included in `charged_per_move`. The arena rounded both separately. Multiplying the latter by target moves gives estimated game work W, within half a unit per move from rounding. It does not give native time.

Q0 computes and discards one group per request. Its fill count is inferred from the matched request trace. Q48 and Q80 retain up to 48 or 80 groups with second-chance eviction. A fill generates four rows of 64 weights. Counts include regenerated groups. A hit avoids that work. Sparse stores a lossless signed-byte table with 2,947 corrections. The packed comparator, `sumstored`, uses the same packed accumulator arithmetic with all 16-bit rows stored. Retained predictor bytes include cache metadata at WASI pointer width. Module size and process peak are separate quantities.

The last three columns give native replay CPU microseconds, user plus system, in trial order. Sum the per-game medians for each reader. Dashes indicate unavailable or inapplicable quantities. The earlier timing benchmark covered a separate position set, so no per-game CPU is assigned to Rook14.

## Estimating work from fills

For each Rook14 game fit W = b + cF, where F is total group fills. Use c = (W0 − W80)/(F0 − F80) and b = W80 − cF80. Predict Q48 with its observed fill count. The slopes were 24,229.127 and 24,231.425 charged units per fill. Absolute errors were 0.004660% and 0.005282% of Q48 work, or 0.033679% and 0.056729% of the smaller Q48−Q80 gap. The slope includes differences between the implementations and their memory charges.

For Rook15 the descriptive coefficient is 24,230. Q0 was absent. Subtract within each game so the assumed common base cancels. The estimate for the sum of gaps is 24,230 × (444,706 − 78,347) = 8,876,878,570 units against 8,863,786,424 observed. The absolute difference divided by the observed sum of gaps is 0.147704%. Individual gap errors range from 0.035327% to 0.209516%. Adding the estimate to observed Q80 work gives 0.024393% error relative to pooled Q48 work. This last calculation uses the measured Q80 baseline.

## Conditional parity with packed storage

Holding the same search, base and marginal charge fixed, parity occurs at (Wpacked − b)/(c × moves) fills per target move. The checker refits the two summed endpoints for Rook14, giving 37.59 versus 51.69 observed for Q80. On the six later games, fix c at 24,230 and infer the pooled base from Q80. The resulting threshold is 34.46 versus 78,347/541 = 144.82 observed. The six separate thresholds span 30.04 to 40.57. These pooled crossings describe two workloads. They are extrapolations below observed Q80 fills. Changing cache size could change the base and memory surcharge.

Across those six games Q80 took 44,808,372,650 units and 1.174679 native CPU seconds. Sparse took 61,420,846,832 and 1.504259. Packed took 43,361,745,229 and 1.046253. Relative to sparse, Q80 saved 27.05% of charged work and 21.91% of CPU while retaining 504 more bytes. Relative to packed it cost 3.34% more work and 12.27% more CPU, missing the original 3% pooled work allowance. The six-game plan carried forward the 3% allowance from an earlier comparison. Subtracting each reader’s memory surcharge before taking the ratio gives a 4.36% work increase over packed. These are ratios of sums. The games do not measure a strength difference.
