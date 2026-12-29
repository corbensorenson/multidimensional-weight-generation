# Delivery · when a button can borrow a prediction

Early delivery rose **34.32 and 27.96 percentage points** when the signed player borrowed predictions. Ordinary counts using the same guard averaged **0.53 and 1.70 points higher** than that player. A is delayed lamp, B is ordered exchange. The simulator supplied the family of relative rotations. The player estimated offsets from observed results.

## Check offline

Run `sh check` from this directory. Add `--test` to challenge both the checksums and the reader with eight changes in a temporary copy. Use a POSIX shell, a C++17 compiler (`CXX` can name the compiler), standard shell tools including cmp, grep, mktemp and sed, and shasum or sha256sum. The check needs a writable temporary directory with executable files. No network or external study files are needed.

The script verifies SHA256SUMS, compiles the reader, and compares its text to [expected.txt](expected.txt). A changed input, reference or displayed result must fail. Keep the manifest from a trusted copy. A checksum alone cannot certify how the underlying observations were obtained.

## Read the comparisons

The shared planner considers four possible effects and rewards trying unresolved pairs. It allows up to 48 nodes. R (2i) can borrow for an untried situation and button when distinct observed direction pairs give a rotation at least 0.804 support and the donor was observed on the same device. Mode, cargo and rail mismatches reduce the weight. Its signed update still uses M’s prediction. M (0i) lacks borrowing. O (4i) applies the same guard to local counts with backoff. There is no matched O without borrowing. P (1i) pools evidence even on revisits. P-off (3i) disables relative transfer. Different actions change what is learned. The same search ceiling allows different effort.

* [Levels](levels.tsv) gives cumulative delivery through 8 and 32 rooms, mean player CPU per 32-room stream in microseconds and skipped slots. All scheduled rooms count. A and B have 104 and 72 independent rule programs. Each has 32 unrestricted tapes (mode 0). Modes 1 and 2 share 24 other tapes at 736 µs per eight rooms and 92 µs per room. A crossing action counts and further slots expire until renewal. The six separate deadline tapes (mode 3) discard a late action at 10 ms wall time. Timing is historical. The reader prints the levels, signed contrasts and the rooms 9–32 rate difference from (4 × full − early)/3.
* [Paired differences](paired.tsv) are points **per program**, averaged over its scheduled tapes. [Reference limits](limits.tsv) preserve all 29 contrasts per law. The reader uses sample SD across programs divided by √n and checks the adjusted lower limit mean − 3.4 SE. No uncertainty is inferred from pooled levels. RMi must clear +3 early against M. The over1i and over4i tests require positive R−P and R−O early, the opposite sign to the O−R headline. Full requires above −1 against M, P and O. CPU tests use the **mean** at each horizon against each player. The required conjunction failed under both schedules. A failed lower bound cannot establish a reverse win. P minus P-off and the deadline results are descriptive.
* In paired column names, RM compares R with M under the same planner. The last letter selects stock s, broad u, broad with pair bonus i or a confidence/visit control f, g, v, z. Interaction subtracts stock RM from RMi. Over and full compare R-i to the indicated arm. 1g changes confidence and visits in P and 5i shuffles R. CPU names give mode, comparator and horizon. A report-only contrast has no threshold.
* [Matched histories](common.tsv) use ten least-visited collection tapes per program. Class 3 means a new button at a known signature with a donor. Class 4 repeats the key. Mean support per tape is rounded. Only the actual outcome was taught. [Reversal](reversal.tsv) uses separate X/Y panels corresponding to A/B, 36 programs each and 24 tapes. Compare initial correct answers on the 256-cell grid, gross broken counts, and delivery in rooms 33–64 and 65–96. Starting totals differ. These summaries cannot verify event order or recompute uncertainty.
* [Separate estimator study](separate.tsv) compares an orientation estimator and pooling, with 128 equal-search streams per program or the first 64 at 4.534 ms per stream. A crossing move is discarded. The output separates percentage points from additional deliveries per stream after room eight. Totals cannot establish stream-by-stream equivalence to another implementation.

The check reads saved records only. It cannot verify the simulation, planner, hardware costs or skipped-action history. No storage ranking follows. Visits and votes can duplicate other stored evidence and some interventions change those fields separately.

## Delivery under a CPU limit

Each entry is a mean difference in percentage points, R minus the named player. Early covers rooms 1–8, full covers 1–32. For example, the banked R minus M comparison uses `cpu1.0i.8` and `cpu1.0i.32` in [the paired table](paired.tsv). Average each column over programs within A or B. Mode 2 renews the budget every room.

| Budget | Comparison | Lamp early | Lamp full | Exchange early | Exchange full |
|---|---|---:|---:|---:|---:|
| Banked | R − M | +17.78 | −3.38 | +24.39 | +7.99 |
| Banked | R − P | −0.02 | +0.50 | −2.68 | −1.13 |
| Banked | R − O | −9.89 | −19.43 | −4.18 | −5.44 |
| Fresh | R − M | +6.18 | −7.11 | +16.23 | +4.06 |
| Fresh | R − P | +2.26 | +2.60 | +1.63 | +3.18 |
| Fresh | R − O | −13.55 | −22.21 | −11.39 | −9.71 |

Borrowing helped early against M under both limits. Full lamp delivery fell beyond the allowed one point under both. R trailed O on every capped mean. See the [decision table](limits.tsv) for each individual threshold.

## Rebuild the separate estimator limits

The [program counts](estimator.tsv) add the equal-search rows needed to check the four printed lower limits by hand. The automatic reader uses [totals](separate.tsv). Each row here is one program, numbered within population for this comparison. Each count sums deliveries across 128 streams through the indicated room. The program is the independent unit.

For each horizon H (8 or 32), take 100 × (estimator count − pooling count) / (128 × H) in each row. Within each population, compute the mean and the sample standard deviation divided by the square root of the number of programs. This separate study used the mean minus **3** such standard errors as its adjusted lower limit across 18 planned contrasts.

| Population | Rooms | Programs | Mean gain (points) | Standard error | Lower limit |
|---|---:|---:|---:|---:|---:|
| Lamp | 8 | 104 | 9.50646 | 0.19372 | 8.92530 |
| Exchange | 8 | 72 | 11.37424 | 0.29107 | 10.50103 |
| Lamp | 32 | 104 | 2.45972 | 0.05253 | 2.30213 |
| Exchange | 32 | 72 | 3.18739 | 0.08322 | 2.93773 |

The four pairs of column totals match the `nodes48` rows. The counts do not resolve individual streams. At a fixed CPU allowance the estimator fell behind pooling over 32 rooms in both populations.
