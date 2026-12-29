# How to reproduce the comparison

The [offline build](README.md) ends before any program starts. The following is a protocol for a **separately authorized, independent study in a new destination**. No previous workspace, seals or queue are needed. Keep your own costs, choices, outputs and failures. Never submit work against a historical job directory.

## 1. Fix the environment

Use the retained build option in the README. Keep its `bin/` separate from a new, empty results root. Record the source manifest, compiler and library versions, output hashes, target ABI, CPU and clock characteristics. The original used one low-priority CPU lane (nice +10), one math thread, Apple Clang 21, strict C++17 and C11, system math and zlib. The build uses `-O3 -fno-fast-math -ffp-contract=off -Wall -Wextra` with `-Werror` for the four study programs. Keep assertions enabled. Native state serialization assumes the original integer and floating point representation and byte order.

Use a C locale, one process at a time and no GPU. Record command trees once each, adding user and system seconds. Separate elapsed time and peak resident memory. The estimate for the original queue was 9,975 CPU seconds. The 369 blocks consumed 8,593.44 CPU seconds and 10,996.62 elapsed seconds on a shared machine. The total through offline checks was 8,668.46 CPU seconds plus an administrative allowance of 1,000. Peak process RSS including builds was 346,243,072 bytes. The closed lab used 60,736 KiB, including roughly 47 MiB of compressed summaries. Allow for scratch and overhead. Original limits were 18,000 CPU seconds, 768 MiB peak and 240 MiB disk growth, with more than 2,420,000 KiB free before a batch. These historical charges cannot predict another host's dispatch behavior.

## 2. Trace the choices before opening any assessment

* `dev.cpp` uses splits 0 and 1, 36 series per law, one start each. It tries three settings for F, G, A, Y, K, C, W and N, one for E. `choose.awk` sums columns 5 and 6 by kind and setting. Rank **within kind** by total early catches, then full catches. CPU is reported separately. The choices were F0, G2, A0, K0, C0, W0, N2 and E0. The primary ordinary comparator stays N even on an exact tie.
* The first Y comparison also changed the map. `fixes.cpp` uses split 2, 48 IDs × two laws, keeping F0 constant. Y0, Y1, Y2 scored 2,073, 2,108 and 2,067 early catches. Lock Y1. These programs take no arguments and generate games. Capture their stdout separately before applying `choose.awk` to each. The G timing check in the latter goes to stderr.
* Split 3 was for pricing, split 4 for the separate example. The first programs price the clock in ticks. Preserve the original allowance of 3,280 ticks at one million ticks per second. Do not select a new allowance, reuse a development series for assessment or feed assessment means back into these choices. The frozen menu is already in `program.cpp`. Any preselection discrepancy should be reported before proceeding.

## 3. Fix the schedule

`orchard.hpp` defines the exact unsigned generator and seed string `R152-orchard`. Keep that string byte-for-byte. `Key::rng` mixes the namespace with split, local series ID, start, role, game and extra at bit offsets 60, 40, 28, 20, 12 and 0. Role 1 fixes the series partition using start zero. Starts 0–7 redraw other randomness. Roles 2–7 control order, rare belt, badges, alternate partitions, tool permutations and exceptions. Roles 10–18 generate cues, ties and random tools for live, return and common histories. Roles 19–20 give inspection ties, 25 seeds live learning, 33–38 govern transfer interventions, 47 rotates arm order and 51 drives chance feedback.

`valid.inc` rejects relations without both belt and weather variation. `roster.cpp` first reserves the canonical base signatures from the two development stages and both pricing and fixture laws over IDs 0–31. It then scans local IDs upwards across panels, rejecting an already reserved signature and breaking the block at every rejection. This protects base partitions only. It says nothing about the predictiveness of that partition in a challenge.

The exact text input is **ROSTER**. Its fields are block number, panel, starts and an explicit list of consecutive IDs. The first two panels use up to 32 IDs per block and the others up to 12. Panel 0 skips 2303 and 2414. Panel 7 skips 162. An optional independent eligibility reconstruction would use the `make-roster` binary with the four positional integers `3072 3072 256 8`. Capture stdout in a new file and compare exactly to the supplied text. Preserve stderr signatures separately. Do not give an executable the name `roster` beside `ROSTER`.

| Panel | Split | Series | Blocks | Games for live play and change from main |
|---|---:|---:|---:|---|
| 0 | 6 | 3,072 | 97 | 8, main |
| 1 | 7 | 3,072 | 96 | 8, shifted grouping law, three exceptions instead of two and a rare belt |
| 2 | 8 | 256 | 22 | 32, independent grouping per game |
| 3 | 9 | 256 | 22 | 32, independent labels |
| 4 | 10 | 256 | 22 | 32, orthogonal switch after four |
| 5 | 11 | 256 | 22 | 32, two groups, fewer base tools |
| 6 | 12 | 256 | 22 | 32, eight groups, two tool permutations |
| 7 | 13 | 256 | 22 | 32, games 5–8 flip answers from 1–4 by two modulo four |
| 8 | 14 | 256 | 22 | 32, main law |
| 9 | 15 | 256 | 22 | 32, shifted law |

## 4. Preserve the observation order and comparisons

Each cue is marking + 4 × belt + 16 × weather. The player sees the cue, chooses a tool among four, observes only a hit or miss, then writes. A public badge identifies an old game in the cued condition. No inspection result trains the player.

In `model.hpp`, `Slot::possible` uses local hits and misses first. With multiple possible tools, `predict` ranks them and breaks ties by the supplied permutation. G adds +1 on a hit or −1 on a miss to local counts, the group row and the global row for that tool. At any cue the score is four times its group count minus the global count. One hit at cue 9 therefore gives tool 2 a score of +3 at cue 16 if grouped together, −1 otherwise. This is the mechanism in the separate player example.

At game end, `Player::finish` retains up to eight possible-tool masks per cue. G2 scores pairs of observed sets of sizes a and b with overlap c by 12(4c − ab). `discover` searches from the current grouping and seven shuffled balanced starts, up to 64 strictly improving swaps per start. Group labels are canonicalized. The assumption of four groups of eight and the signed update are supplied. Only membership is discovered.

* `fork.hpp` uses 64 paid random actions per predecessor, then transfers only the 32 membership bytes to empty target slots. Depths 2, 4, 5, 6, 7, 8 lead to games 3, 5, 6, 7, 8, 9. TX sums depths 4–7. Empty scores and first decisions must agree. One branch follows the player's own 64 choices. Another receives the same first 16 random actions across arms and probes cues absent from that prefix after 1, 4, 8 and 16. **Those 16 are part of the same 64-action common tape if that game later becomes a predecessor.** They are separate from live play. The map precedes target feedback. Earlier games may have shown the probed cues.
* F fixes the initial marking, H freezes after one game, D permutes, R matches proposal distance in changed cue pairs, J draws balanced groups, U shuffles predecessor evidence, Y varies gain and E uses exact evidence. N writes the same signed responses densely. J and U are transfer controls. Live R works from its own history. The one-write influence probe uses the base partition even when the challenge changes it.
* `play.hpp` implements live play. P is uncapped, C applies the dispatch ceiling, B withholds the badge. K is the pairwise residual control, C **as suffix** uses co-occurrence, A is additive, W combines twelve grouping fits in `wide.inc`, L rebuilds older sums under each new map, X clears the player each game. G retains each game's own map. Small and large G change the storage limit.
* At completion of each game, record old answers before migration. Recheck after each boundary and reload. Missing badges get blank state. At the end test every earlier game, including evicted ones. A separate return starts from a fresh clone for each game and updates over 64 actions. C has no return or retention tests. `program.cpp` also tests a recognized game's reversal, restoration and chance feedback on challenge streams.

## 5. Produce a new series of block summaries

Freeze sources, settings, binaries, schedule, clocks, metrics and decision rules before the first block. Work in roster order, once per block. The six positional fields of the player interface are mode (`locked`), panel, first listed ID, number of IDs, starts (8), and cap (3280). The block number names the output directory only. Reject any nonconsecutive range, duplicate, existing destination or mismatch. The pricing mode changes the split and is ineligible.

Create a fresh `jobs/q<number>/` for each row. Save the input vector, stderr, status and process costs separately. Compress the player's stdout with gzip level 6 as `rows.gz`, require successful completion, test gzip integrity and seal the block with SHA-256 before continuing. Preserve failures. No replacements or partial inference. Require all 369 blocks, 8,192 series and 65,536 nested starts. Copy the unchanged `ROSTER` to the new results root. [Reduce only complete observations](FIELDS.md).

The CPU meter uses `clock()` for construction, opening, choice, feedback and regrouping. A prediction reaching the ceiling is discarded. A started write or boundary operation may finish and overrun. Use tool zero with no writes after exhaustion. Latency samples use the steady wall clock from feedback to the next choice within a game. Cold reload is priced separately. Equal ceilings permit unequal realized work. The unchanged short-panel driver produces uncapped and capped rows together. Compare uncapped behavior separately. Never substitute fresh timings into historical tables or claim bitwise replication of a timed session.
