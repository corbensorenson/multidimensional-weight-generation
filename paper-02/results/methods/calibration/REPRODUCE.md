# Reproducing the calibration study in a new workspace

For offline source verification and compilation, stop at the [build instructions](README.md). **Everything below describes a future, separately authorized reproduction.** It would generate observations, train models and score predictions. Never run against an existing record. No archived outputs or private launch scripts are required.

## Before starting

Use a fresh copy of the verified source and build in its root. Create an empty `work/` beside `build/`. Run every study program from `work/` by its relative path below. All data paths are relative to the working directory and case-sensitive. Use one serial processor lane, no GPU, a private scratch directory, a closed input set and a ledger outside the output sets. Preserve the command, compiler, environment, UTC times, stdout, stderr, return code and whole-process-tree CPU and peak RSS for each stage. Count preparation too.

* Set `OMP_NUM_THREADS`, `VECLIB_MAXIMUM_THREADS` and `OPENBLAS_NUM_THREADS` to 1. Inherit an actual nice value of **10**. Adding 10 only works from zero. Disable core dumps and refuse overwrites. Use an operator or supervisor to enforce the limits throughout. The programs check only at selected boundaries.
* Original ceiling 1,200 CPU seconds total including build, failures, verification and closeout, with 25 seconds reserved for administration. Use Darwin `time -l` user + system for each disjoint command tree. Do not also add times for nested children. For each training call compute a new integer **L = 1100 − (floor(previous metered CPU seconds) + 1)**. Stop if L ≤ 1. Apply L as the child CPU limit and pass that same number as the last argument. Qualification, scoring and audit have process CPU checks at 30, 60 and 78 seconds respectively. The reducer has no internal cap.
* Cap RSS at 512 MiB and added storage at 256 MiB including scratch. Before each stage require more than 2,539,520 KiB available. Before each training call require the full workspace below 210,000 KiB. Preserve at least 1 GiB host space and all other reservations. The internal disk check requires more than 2,480 MiB free.
* Stop incomplete on a failed check, invalid fit, limit, missing or duplicate output, nonzero exit or unexplained discrepancy. Keep the evidence. Never restart a slot or change the protocol to match a historical number.

## Order of operations

Replace L below with the current allowance. Record independent copies of the digest lists before trusting them. For example, the set 2 seal is created with `shasum -a 256 set2/pred set2/cost > set2/seal` and verified with `shasum -a 256 -c set2/seal` from `work/`. Use exactly the same convention for sets 3 and 4. Verify seals before using their contents. File names alone do not enforce the sequence.

| Stage | Future invocation, once | Required output and gate |
|---|---|---|
| Qualification | `../build/check` | New `roster` with 528 lines, 249,216 unique roots. Verify coordinate equality, finite differences across all 47 coordinates for each code 2–7 (scaled maximum below 2 × 10⁻⁶), code 4 legacy objective and gradient, code 5 normalization. |
| Pre-fit lock | No program | Pin the manifest, [protocol](PROTOCOL.md), limits, environment, five binaries, qualification transcript and roster with SHA-256. Verify these identities before subsequent stages. Require `choice` and all set directories absent. |
| Development | `../build/train 2 L` | Seal `set2/pred` and `set2/cost` before any grade. Expect 2,368 packets. |
| Selection | `../build/score 2` then `../build/audit dev` | Require `set2/scores`, six ordered code/index pairs in `choice` and audit completion `checked 2368`. Freeze the digests of `choice`, `set2/seal` and `set2/scores` together. |
| Main | `../build/train 3 L` | Verify freeze first. Seal `set3/pred` and `set3/cost`, 4,096 packets. |
| Shift | `../build/train 4 L` | Verify freeze and set 3 seal first. Seal `set4/pred` and `set4/cost`, 4,096 packets. |
| Assessment | `../build/score 3` then `../build/score 4` | Verify freeze and **both** seals before opening either grade. Each writes `scores` in its own set. |
| Reduction | `../build/reduce > summary` | Require 32 level rows, 48 contrasts and one primary decision. |
| Independent check | `../build/audit confirm` | Require a final `checked 8192` line and success. Check the full table structure and decision against the protocol. Archive outputs, ledger and final inventory. |

The roster lists family, unit, first and last bank roots, initialization root, target root and first probe root. Programs derive seeds from the source, without reading the roster. Only `dev` selects development in the auditor. Use the exact mode spelling. The source includes no automated custody supervisor. The lock, ordering, remaining budget, output checks and stop decisions above are external responsibilities.

## Reading the files

All text tables are whitespace-separated. Packets run in ascending unit order, with code order rotated by unit (start with 1 + ((unit − 1) mod 8)), then ascending setting and endpoint 0 before 1.

* `pred` contains native little-endian 3,024-byte records. Eight 32-bit integers give family, unit, output code, setting, endpoint, updates, restart bytes and source solves. Seven doubles give bank CPU, charged source CPU, solve CPU, target update CPU and mean, minimum and maximum sum penalties. Then come 12 transferred values, 35 target coefficients and 320 predictions, all doubles. The restart representation checked in memory is separate, 1,912 bytes for codes 2–7 and 1,816 for codes 1 and 8.
* `cost` starts with the first six integers, then bank, charged and solve seconds, solves, mean/minimum/maximum penalty, target seconds and restart bytes. `scores` starts with the first five integers followed by acquired, old and nearby noisy errors. Assessment appends span, within-span, noiseless error, noise, signed cross term and rank.
* `summary` level rows give family, endpoint, code, eight mean errors or components and minimum rank. Contrasts give family, endpoint, name, count, mean, lower, upper, sample SD and count strictly positive. Per family and endpoint require each of `4v1`, `4v2`, `4v3`, `4v5`, `4v8`, `7v6`, `old`, `near`, `span`, `within`, `clean` and `cross` once. The first six use the second code as percentage denominator. The others are differences, code 3 minus 4.
* The auditor shares the stream definitions and reads the saved packets. It independently reconstructs Fourier features, solves the target with dense Givens rotations, checks predictions and errors, and checks development choices. Assessment uses two-pass orthogonalization, requires rank 35 and checks contrast means and bounds. It does not reproduce source training, certify the first clock crossing, compare the text cost ledger, or verify every summary field. Independently check contrast keys, counts, SDs, favorable counts, levels and decision before relying on a table.

## Fixed work and historical prices

Six trained codes each require 16 × 12 development fits and 512 assessment fits, or **4,224 fits** overall. Including fixed references and both endpoints gives 10,560 packets. The bank is prepared once per unit and charged to each trained competitor. The two endpoints share one trajectory. Summing packet timers would double-count work.

The original low, central and high estimates were 446, 605 and 1,010 CPU seconds, with 64 MiB working memory and 128 MiB storage estimated. On one Apple M1, development fitting took 72.10 CPU seconds and selection with audit took 1.77. Main and shift fitting took 98.79 and 99.03. Assessment with checks took 14.05. The recorded total including preparation and sealing was 296.31 CPU seconds plus a 25-second administrative allowance. Peak including compilation was 264,093,696 bytes. Storage was 35,932 KiB.

The original CPU-matched reductions for code 4 over 3 were 11.59% [10.39, 12.78] and 10.71% [9.23, 12.19]. Report your own update counts, generation and solve costs, time above the threshold and target times. Keep these host-dependent results separate from the 360-update test.
