# Where alignment gained correct decisions

The same 5,000 development images were used at all three starts. Each percentage-point interval below resamples whole images.

At equal reuse and updates, aligned pairing gained 0.307 percentage points over cyclic pairing (95% image bootstrap interval 0.100 to 0.520) and 0.433 over permuted pairing (0.220 to 0.653). It saved 0.01263 and 0.01940 bits per image, respectively. Both measures favored alignment after omitting any one start. The gains came from cases where only one control was correct. When the two controls were both right or both wrong on the same image and start, alignment introduced 68 errors and repaired 37. These descriptive intervals hold the three starts fixed on 5,000 familiar development images. Training time differed.

## Paired differences

A is aligned, Z cyclic and P permuted. All used 377 trained values, eight uses per pointwise value and 8,192 updates. A was reused. The three fits per rule consumed a total of 249.2, 290.2 and 292.4 training CPU seconds, respectively. Positive values favor A. Hit gains are A minus control. Loss savings are control minus A.

| Control | Net hits / 15,000 | Gain in percentage points [95%] | Bits saved per image [95%] | Omit one start, points | Omit one start, bits |
|---|---:|---:|---:|---:|---:|
| Z | +46 | +0.307 [0.100, 0.520] | +0.01263 [0.00510, 0.02043] | +0.22 to +0.36 | +0.01086 to +0.01370 |
| P | +65 | +0.433 [0.220, 0.653] | +0.01940 [0.01103, 0.02788] | +0.32 to +0.54 | +0.01457 to +0.02366 |

## How the two comparisons overlap

Each event is one image at one start. A repair means A was correct and the named control was wrong. A harm reverses those roles. “Both” requires both controls to have the same correctness on that start. Their predicted digits can differ when both are wrong.

| Controls affected | Repairs | Harms | Net hits |
|---|---:|---:|---:|
| Z only | 111 | 34 | +77 |
| P only | 122 | 26 | +96 |
| Both | 37 | 68 | −31 |

Add the shared row once to each control's own row. The 37 shared repairs occurred on 33 images and the 68 shared harms on 65 images. Three images had both kinds of event on different starts. A separate question counts images where A had more hits than each control over three starts. Of those 36 images, 22 had a same-start shared repair. Of the 45 with fewer hits than each control, 42 had a shared harm.

## What the intervals cover

Resample 5,000 images with replacement, keeping all three starts and all three rules together on each image. Use the same 20,000 draws for both controls and both measures. The reported endpoints are sorted positions 500 and 19,500, counted from one. The source contains no target labels for digit strata. The intervals are marginal and conditional on these fixed fits. Prior development selection and possible dependence across images from one writer are outside the calculation. They do not quantify uncertainty over future training starts, new writers or unseen data.

## Check the aggregate arithmetic

Use the nine-row pairing summary in its published order. Each start number in [overlap.tsv](overlap.tsv) and each omitted start in [paired.tsv](paired.tsv) follows that order within a rule. Run from this folder with the path to the summary.

```sh
c++ -std=c++17 -O3 -fno-fast-math -ffp-contract=off check.cpp -o check
./check ../digits/pairing.tsv paired.tsv overlap.tsv
```

The [checker](check.cpp) verifies net hits by start, mean gains, all omissions and consistency of the reported standard deviations. For each image, let g be its sum of three gains in hits or bits. The table supplies Q = Σg². With k = 100/15,000 for points or 1/15,000 for bits, the empirical bootstrap variance is k²Q − mean²/5,000. The simulated standard deviation agreed within 1.7% for every measure. Aggregate checks cannot recover the original matches, establish unique overlap counts or regenerate percentile endpoints. Those require the private paired observations.
