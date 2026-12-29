# Which squares should share a hidden unit?

**At the same width and parameter count, left–right reflection gave 6.85% lower mean validation error than random square pairing.** Both rules used every square exactly once as a partner. The choice of partner mattered in all three starts.

[All nine fits](chess-alignment.tsv) · [Arithmetic check](chess-alignment.awk)

| Layout | Units per view | Seed 0 | Seed 1 | Seed 2 | Mean |
|---|---:|---:|---:|---:|---:|
| Mirror | 64 | 0.008835 | 0.008870 | 0.008906 | 0.008870 |
| Random pairs (scramble) | 64 | 0.009535 | 0.009462 | 0.009572 | 0.009523 |
| No partner (none) | 32 | 0.009097 | 0.009189 | 0.009092 | 0.009126 |

Entries are final mean squared errors on the same validation split. Lower is better. Subtracting mirror from scramble within each column gives 700, 592 and 666 millionths. The relative reduction uses the three-start sums before rounding the means. The hand-written evaluator scored **0.008786**, better than all nine fits, with its scale chosen on validation.

## What was held fixed?

Each network stores 32 dense rows over 12 piece and color types on 64 squares. Both viewpoints share these rows. Each row has one bias and two output weights, one per view. With a final bias this gives **32 × (768 + 1 + 2) + 1 = 24,673** learned values.

For a tied row, sum the weights at occupied squares and add its bias. Repeat with each square replaced by its partner. Clip each response to [0,1], square it, then add the two responses before applying their shared output weight. Mirror pairs a1 with h1, b1 with g1 and so on across each rank. Scramble randomly orders the squares once per seed and pairs neighbors in that order. Both make 32 disjoint pairs. The untied model omits the second response. Mirror's 2.80% advantage over untied therefore combines a new sharing rule with twice as many responses. Random pairing did worse than untied every time.

## What the comparison supports

This earlier dense comparison used the first 18,000 self-play games only. It is separate from the larger board-factor study. A game-ID split gave 1,303,389 training and 67,106 validation positions. The target was 0.75 × sigmoid(search score / 400) + 0.25 × result, with the result scored as 0, ½ or 1 for the side to move. Each fit used AdamW with zero weight decay, peak rate 0.01 and 15 epochs of batches up to 8,192, including the short last batch. That gives 2,400 updates and 19,550,835 training position visits.

Seeds match by label. The records lack draw-by-draw checks and each scramble seed also changes the pairing. Rounded elapsed seconds averaged 60.0 for mirror, 64.0 for scramble and 53.7 for none. They do not measure equal compute. Three starts share one validation split, and positions from a game are related. The result concerns prediction error. It gives no playing-strength estimate.

The 377-parameter digit comparison asks a related question by preserving mixer reuse while changing the orientation rule. Here the strongest contrast preserves both width and partner reuse. The tasks, scores and starts remain separate.

Run `LC_ALL=C awk -f chess-alignment.awk chess-alignment.tsv` in this directory. The table preserves six-place terminal losses from the historical fit summaries. The check recomputes parameter counts, exposure, means, spread and paired differences.
