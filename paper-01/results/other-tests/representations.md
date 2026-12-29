# What changes when distance sets the sign?

[All 25 comparisons](representations.tsv) · [Offline reader](read.awk)

The signed spatial rule keeps the nearest anchors positive and subtracts distant anchors. Its unsigned counterpart adds them all. On the short screen the signed model had lower loss in all six paired starts. The longer comparison asked a harder question. With the same 564-byte packet, how much did signed ranking add over simple row, column and radius bands?

## From a location to a weight

Place nine anchors at the centers of a 3 × 3 grid. Measure distance in anchor spacings. At each of 64 sites, order the anchors by distance, breaking ties by row then column. An anchor at zero-based rank *r* gets magnitude *9 − r*. Negate it when squared distance exceeds 5/4. The sign is a fixed function of location. The learner never stores a separate permutation or sign vector for a site.

Let B be that 64 × 9 table. For the neural classifier, divide **each column** by its root mean square over all 64 sites.

    A(p,i) = B(p,i) / sqrt(sum_q B(q,i)² / 64)
    W(c,h,p) = sum_j u(c,j) × (−1)^popcount(h AND k_j) × A_j(p,i_j) / 64

The unsigned and signed tables have identical magnitudes even after this normalization, since squaring removes the signs. Normalization can change the relative magnitudes of different columns. The channel sign, computed from channel h and mask k, is a separate operation shared by both models. A change in spatial signs can change which terms the learner picks and the amplitudes it fits.

Four feature maps with eight orientations give 32 channels. A single nine-column family offers 32 × 9 choices per term. During the screen, residual correlation with output errors after accounting for earlier choices selected seven terms at the ends of batches 4, 20, 36 and 52. Amplitudes started at zero and trained jointly with the extractor. The 28 identifiers shared across ten classes and 280 amplitudes define all 10 × 32 × 64 = 20,480 classifier weights. The full hybrid stores 497 real values plus the identifiers, including the extractor within that total. The extractor generates 1,440 taps.

**Possible addresses** count formal combinations. For example, arbitrary signs and order allow 2⁹ × 9! = 185,794,560. **Distinct rows** count different spatial vectors the fixed geometry actually produces before channel signs. The signed rule visits 64 rows and the unsigned rule 44 on the same 64 sites. These counts measure neither independent learned directions nor the number of terms selected.

## How to read the rows

Squared distance below is *d*. Each recipe gives the raw coefficient before normalization. The table gives the corresponding address and row counts.

| Rule | Spatial construction |
|---|---|
| hypercube | One of three bands on each of row, column and radius. Add the three corresponding values. |
| pair, triple, both | Select the closest two, closest three, or two plus the third if its d ≤ 1. |
| subset, ternary | Use the indicator of d ≤ 5/4, or add the two indicators for d ≤ 1/2 and d ≤ 7/4. |
| partition | Group anchors by floor(4d/3). Give each anchor the size of its group. |
| multiset | Count nearest-anchor votes from a 3 × 3 stencil with offsets −1/2, 0 and 1/2 on each axis. |
| permutation, partial, signed | Rank magnitudes, rank magnitudes zeroed where d > 2, or signed magnitudes as above. |
| walk | Treat the seven closest grid cells as directed edges from row to column. Weight them by 64, 32, …, 1 and connect consecutive edges with weights √2 times 32, 16, …, 1. Add repeated contributions. |
| nearest, cosine, walsh9 | Nearest anchor, products of cosine modes 0–2, or products of Walsh signs with masks 0, 4 and 6 per axis. |
| four | Broader spatial Walsh dictionary, refitted on the same schedule. |
| mix | Each term chooses among the eleven alternatives to the basic hypercube, giving 3,168 combinations with column and channel mask. |
| shuffle_signed, shuffle_mix | Replay the corresponding selected identifiers and refit with the 64 sites shuffled. The coefficient multiset per term survives. The original layout had the selection advantage. |
| stride512, sep756 | Conventional networks that also change the extractor. They compare whole models. |

## What held up

Read each pair as digits then clothing. Accuracy differences are percentage points. Bits saved equal the comparator's loss minus the named model's loss per image. A loss win means a strictly lower loss for one paired start.

The `updates` column counts batches. The spatial models used the first four batches to choose terms before stepping the optimizer, leaving 92 steps in the screen and 188 in the reserved comparison. The separable control took 192 optimizer steps in 192 batches.

**Screen.** Three starts per task, 96 batches of 64 images and 2,048 tuning images per task. Signed versus unsigned saved 0.37797 / 0.13917 bits and gained 7.259 / 4.492 points. This was a post hoc contrast. Unsigned did not enter the longer comparison. Signed ranked first by summed mean loss among the eleven alternatives. Nine Walsh columns led the three simple controls. Against the basic hypercube, signed saved 0.04353 bits on digits and **lost** 0.00764 on clothing. No alternative cleared the 0.02-bit target on both.

**Reserved comparison.** Four starts per task, 192 batches of 64 images and 3,072 local evaluation images per task. The files were locked before evaluation. These images were separate from the atlas fitting and development draws. Older work may have seen them. All results here concern local training splits. They establish no official test accuracy.

| Model versus comparator | Accuracy change | Bits saved | Loss wins out of four |
|---|---:|---:|---:|
| Signed versus basic hypercube | +0.659 / +0.252 | +0.03810 / +0.01340 | 3 / 3 |
| Signed versus sep756 | +3.084 / +2.490 | +0.15235 / +0.08111 | 4 / 4 |
| Signed versus shuffled signed | +4.899 / +0.553 | +0.24765 / +0.03063 | 4 / 2 |
| Signed versus nine Walsh columns | −0.008 / −0.545 | +0.00171 / −0.04261 | 2 / 2 |
| Signed versus broader Walsh | +0.252 / −2.165 | +0.01301 / −0.07833 | 3 / 0 |
| Mixed versus signed | +0.057 / −0.285 | +0.00355 / +0.00405 | 3 / 2 |
| Mixed versus shuffled mixed | +3.288 / +1.489 | +0.17565 / +0.07732 | 4 / 4 |

Against the basic hypercube, only digits cleared the 0.02-bit target. Both archived descriptive 95% intervals for bits saved included zero, [−0.0042, 0.0747] and [−0.0267, 0.0478]. The archive used 2,000 draws, resampling starts and images independently while retaining pairing, without adjustment for multiple comparisons. The shuffled signed comparison on clothing also split two against two despite its positive mean. The mixture missed the 0.02-bit target against signed on both tasks. Pairs and signed each took 51 of 224 mixed choices. Frequency alone gives no effect estimate.

**Cost.** Signed beat sep756 on accuracy and loss in all four pairs on each task at equal training exposure. It used 525 versus 756 entries and 564 versus 800 bytes, a 29.5% packet saving. Training took 3.105 / 3.016 versus 1.493 / 1.424 CPU seconds per fit, roughly twice as long. The comparison leaves equal-time quality open. Reserved packet sizes include quantized values, identifiers where used, framing, scales, biases and checksum. They exclude shared decoder code. CPU columns give mean recorded fit time on each task. For a shuffled model add the corresponding original fit to account for selection.

## Sources and replay

The spatial atlas report supplies the schedules and distinct row counts. Its fixed rule definitions supply the distance tests, raster tie order and nominal counts. The archived screen and reserved score summaries supply mean accuracies, bits per image, bytes, fit times and the reserved entry counts. Paired wins and intervals above come from the archived start summaries and paired estimates. The table contains means only. NA marks an unreported entry field in the screen or a row outside the twelve-family address inventory. Nine decimals support recomputation and do not measure statistical precision.

Run `LC_ALL=C awk -f read.awk representations.tsv` in this directory. It checks the table structure and prints contrasts of means. Reconstructing paired wins or intervals from those means alone is impossible.
