# From a block to the decision table

## Read a complete, trusted result set

These steps check **saved summaries**. They do not reconstruct actions. Keep the recorded summaries separate from any new experiment. Require an independently checked inventory, exact spelling of `ROSTER` and all 369 `jobs/q<number>/rows.gz` files, one per roster row. Both native parsers assume trusted, well-formed input. Reject broken or ambiguous sources before opening them.

The two readers can be built without the player, from the source directory into a new output directory. These two compile commands do not run either reader.

```sh
set -eu
mkdir ../analysis-bin
c++ -std=c++17 -O3 -fno-fast-math -ffp-contract=off -Wall -Wextra reduce.cpp -lz -o ../analysis-bin/reduce
cc -std=c11 -O3 -fno-fast-math -ffp-contract=off -Wall -Wextra independent.c -lz -lm -o ../analysis-bin/independent
```

For a future reduction use a new workspace containing only the checked block tree and roster. Save `reduce` stdout as `primary` and `independent` stdout as `second` there. Require successful exits. The scripts below assume `src` points to this source folder, the two files are present and no output names already exist. `tables.awk` writes six fixed filenames.

```sh
set -euC
export LC_ALL=C
awk -f "$src/compare.awk" primary second
awk -f "$src/decisions.awk" primary > decisions.tsv
awk -f "$src/tables.awk" primary
```

Expect 897,024 input rows and 4,302 C++ contrasts. The separate C11 parser and online moments cover 892 keys with count, mean and adjusted endpoints. Require 892 distinct matches within 10⁻⁷ points and zero discrepancies. The original comparison script only enforces a floor of 750 and does not enforce unique keys. Check each panel's exact key set below as well. Require 48 distinct panel/decision pairs. A replication may produce a different verdict. Never select runs on agreement.

The six descriptive tables are `curves.txt`, `retention.txt`, `costs.txt`, `forks.txt`, `influence.txt` and `switch.txt`. The primary output prefixes A, R and I identify derived means, raw totals per start and paired intervals. Individual moves, game rules drawn per start, badges, hidden answers, restarts and timing histories cannot be recovered from these aggregates.

## Follow one series

Each line begins with panel, local series ID, arm, starts. The remaining fields sum over eight starts. The following indices are **zero-based after these four fields**. `Meter::show` writes arms in string order. Each series has 76 transfer rows (six depths × ten maps plus ten pooled maps and six influence probes). Short panels add 16 P, 16 C and five B rows for 113. Long panels add 16 P, two B and five V rows for 99. V rows have 18 fields and influence rows have ten.

* A 29-field transfer row has cumulative live catches at indices 0–6 (1 through 64 choices), novel hits/opportunities in the first 16 and remainder at 7–10, then four groups of hits, opportunities, negative log likelihood and gain over tie choice at offsets 11, 15, 19 and 23. Index 27 measures first action departure on a different cue, 28 counts games. The separate reader selects depths 4,5,6,7,X and suffixes D,F,G,H,J,N,R,U,Y in that order. Its `maps.tsv.gz` keeps indices **0,4,7,8,11,12,15,16,19,20,23,24**. It checks that the first four depths sum to X. TX early divides field 4 by 512. TX u16 divides 23 by 24 within a series. Average those fractions equally across series.
* A 50-field live row has catches at 0–6, return catches at 7–13, targets/choices/writes/CPU/misses/all catches at 14–19, old-game diagnostics at 20–35, storage/live allocation/load/revisions/tie changes/evictions at 36–41, first and repeat cue totals at 42–45 and latency summaries at 46–49. The saved reader's `players.tsv.gz` keeps **4,6,7,13,17,18,20,21,22,23,24,25,26,36,41** for BG, CF, CG, CN, PD, PF, PG, PH, PK, PL, PN, PR, PW, PY, Plarge, Psmall. Omit C prefixes on panels 2–9. Capped return fields are unavailable even if filled with zeros.
* Live early and full divide by 8 × (games − 4) × 16 or 64. Full includes early. Return divides by 8 × (games − 1) × 64. Gross breaks use 22 / 20, net loss uses (20 − 21) / [8 × (games − 1) × 32]. Thus repairs can offset breaks in net loss. Rare loss uses 26 / 25. Blank recalls stay in the denominator.

The projected tables retain 368,640 transfer and 124,928 live records. Their key plus count fields suffice for the saved reader. They do not replace the original block summaries. `bounds.tsv` in that reader is a separate arithmetic reconstruction. Last printed digits can differ from two-pass means.

## Keys and thresholds

For each panel the independent set is the Cartesian product of each line's labels and metrics. Join with an underscore. This gives 94 keys per short panel and 88 per challenge.

| Labels | Metrics |
|---|---|
| PG PF PN PH PD PY PR PK PW PL Psmall | early full ret |
| BG | early full |
| CG CF CN (short only) | early full |
| PG PL Psmall BG | gross lost |
| TXG TXF TXH TXD TXR TXY TXU TXN TXJ | early u1 u4 u8 u16 |

Use one paired percentage-point difference per series, learned G minus the named player in that stage. Gross and lost are direct losses. The primary I row lists panel, label, n, mean, descriptive bounds, adjusted bounds, extrema, leave-one-out extrema and positive count. Descriptive intervals use 1.962 standard errors on 3,072 units and 1.970 on 256. Adjusted bounds use four standard errors. For all-zero differences replace the half-width by 100 × [1 − (.05/128)^(1/n)]. This conservative incidence allowance also applies to ties.

Apply the following **24 tests separately on each of panels 0 and 1** using `decisions.awk`. Use the lower adjusted bound except where specified.

| Question | Keys and rule |
|---|---|
| Transfer (6) | TXF, TXH and TXD each early and u16 > 0 |
| Attribution (5) | TXR, TXY, PR, PH and PY early > 0. TXH early is already counted above. |
| Practical (10) | PF early > 3. PN, CF and CN early > 0. PF and PN full > −1. CF and CN full ≥ −1. PG gross and lost each **upper** < 1. |
| Smaller (3) | PW early, full and ret > −1. Additionally require G saved bytes at most half W's. |

Historically only PN early and CN early missed in each law. On identical histories the ordinary N table's entry equals four times the slot's group sum minus its total. N stored 4,096 extra bytes over eight games. Rebuilding them from each **original slot's** map and counts could reduce 9,501 bytes to G's 5,405. No rebuild cost was measured. W used 13,597 bytes in its actual format. The half-size result is specific to that format.

K, the distinct pairwise control, trailed G by 3.61 and 2.88 early points on the two short panels. With two or eight true groups K instead led 76.53 to 47.56 and 51.45 to 46.19. Eight cued retained games showed no G breaks. At 32 games seven evictions caused 16.075% and 15.466% gross loss on panels 8 and 9. An eight-game result does not guarantee preservation after eviction.
