# Sharing weights in a recurrent text model

At nearly equal trained counts, a two-layer LSTM with factored gate matrices predicted the next byte more accurately than a narrower dense LSTM on 72 of 80 development streams. Matching the hidden width changed the result. The larger dense model won all 80.

## What the comparison measures

The [stream table](text.tsv) contains mean negative log₂ probability of the next byte, in bits per byte. Lower is better. Each model uses the same online correction rule within a comparison. The first byte is supplied. Each later byte is scored before the reader observes it. These are complete predictor scores, including the reader.

| Panel | Scored bytes | Wide | Dense 64 | Dense 64 − Wide | Wide wins | Dense 128 | Mixed | Dense 52 |
|---|---:|---:|---:|---:|---:|---:|---:|---:|
| Report | 98,304 | 1.716967 | 1.731585 | +0.014618 | 14 | 1.622632 | 1.819060 | 1.801932 |
| Later | 49,152 | 1.690752 | 1.708329 | +0.017577 | 15 | 1.605490 | 1.788657 | 1.768444 |
| Transfer | 49,152 | 2.373451 | 2.396092 | +0.022641 | 15 | 2.297238 | 2.462201 | 2.443572 |
| Confirm | 49,152 | 1.684513 | 1.706441 | +0.021929 | 14 | 1.597877 | 1.797716 | 1.777800 |
| Fresh | 49,152 | 2.319407 | 2.340153 | +0.020746 | 14 | 2.227242 | 2.411559 | 2.389669 |

Each panel has eight code and eight prose streams. Report has 6,144 targets per stream and the others have 3,072, for 294,912 targets in all. Take each panel mean over its 16 streams. Compute differences before rounding. There were no ties in the three reported comparisons. Run `sh verify` from the source root to check the arithmetic offline.

## How the gates are built

For every input and recurrent matrix split the row into two indices and do the same for the column. Wide learns the entries of two factor matrices per term. Its rule is

`W[i,u,j,v] = sum_r A[r,i,j] × B[r,u,v]`.

This is a sum of Kronecker products. The four gate identities are included in the first row axis. The 32 terms restrict the number of products. The ordinary matrix rank can exceed 32.

With hidden width H and input width E, the four matrices have `4H(E + 3H)` entries. Wide uses H = 128 and E = 64. Its first matrix has shape 512 × 64 and uses 32 pairs of 32 × 8 and 16 × 8 factors. Each of the other three is 512 × 128 and uses 32 pairs of 32 × 8 and 16 × 16 factors. Thus `32 × [(256 + 128) + 3 × (256 + 256)] = 61,440` trained outer values define 229,376 inner gate weights. There is no dense residual. The tied byte table, projection, biases, normalization and other learned terms add 26,048. Replacing just the gate factors by their full matrices gives 255,424 entries.

| Model | H | E | Gate values trained | Gate entries defined | Trained total | Expanded total | Max file bytes | Fit CPU s |
|---|---:|---:|---:|---:|---:|---:|---:|---:|
| Wide | 128 | 64 | 61,440 | 229,376 | 87,488 | 255,424 | 69,555 | 359.97 |
| Dense 64 | 64 | 64 | 65,536 | 65,536 | 86,912 | 86,912 | 68,823 | 212.41 |
| Dense 128 | 128 | 64 | 229,376 | 229,376 | 255,424 | 255,424 | 192,327 | 411.95 |
| Mixed | 96 | 48 | 31,680 | 129,024 | 49,744 | 147,088 | 32,711 | 488.09 |
| Dense 52 | 52 | 48 | 42,432 | 42,432 | 57,988 | 57,988 | 32,395 | 264.58 |

The first three models used 9,289,728 sampled training targets, six-bit matrices, 48 bytes of neural context and an 8,192-transition reader. Factors had a 0.75 learning-rate multiplier. Wide used 576 more trained values and 732 more file bytes than Dense 64, including maximum restart state. Dense 128 used 2.92 times as many trained values as Wide. Saved bytes include the packet and maximum restart state. Training CPU includes any parent fit. Concurrent jobs could affect timing.

**Smaller budget.** Near 32 KiB the continued Dense 52 model beat Mixed on all five means and 73 of 80 streams. Each had 13,271,040 sampled targets and a 6,400-transition reader. Mixed used 22 terms and selective five-bit factors among four-bit matrices. Dense 52 used four-bit matrices. Mixed trained 8,244 fewer values but the Dense 52 file was 316 bytes smaller. These were follow-ups after earlier results were visible.

**Source and limits.** The table joins archived final stream summaries by panel, stream number, digest, length, domain and source group. Model costs come from the corresponding training and storage summaries. Only one initialization was evaluated per design. All panels were reused during development. Report and Later draw from the same files, and Confirm shares prose sources. The counts describe these fits and do not measure variation across retraining or new corpora. No training text, predictions at individual positions or fitted weights are required for the arithmetic check.
