# Sharing at 377 trained values

Each block of [five rows](by-start.tsv) is one training seed. Read N as ordinary (widths 7, 5, 5, 6, 7), L as the longer ordinary schedule, P as scrambled sharing, Z as cyclic sharing and A as aligned sharing. All five fit 377 values. For P, Z and A the same 3, 2, 2, 2, 2 groups expand into 24, 16, 16, 16, 16 channels. All three keep the rotated and reflected filters. The pointwise mixing table changes. Training materializes the inner weights.

All arms use the same ordered first 8,192 batches of 64 within a seed. L continues to 20,032 with its longer learning rate cycle. The ordinary and shared architectures have different initializations. Training used the first 55,000 MNIST training images and the final weights. Q counts use the additional 50,000 QMNIST digits per seed. Validation counts use the remaining 5,000 MNIST training images. Neither is a new sample of images for every seed. No original MNIST test scores enter the comparison.

## Check the arithmetic

From this folder, run the following offline.

```sh
sh ../../verify
LC_ALL=C awk -f check.awk by-start.tsv
```

The root verifier checks the published copies and the arithmetic. The second command checks structure and recomputes [the summary](summary.txt) from the saved counts. It cannot authenticate the input, recover individual predictions or reproduce training. Last digits can vary across math libraries.

Each arm line gives total hits, mean accuracy (%) and total fit process CPU seconds. The CPU total is repeated for context on the validation table. The TSV also includes training loop CPU, individual process elapsed seconds and mean losses in nats. Sum of individual elapsed times is not elapsed time for the two lanes.

Differences use percentage points, left minus right. The unit is the paired seed. Wins are strictly positive. Each interval uses the sample SD, 9 degrees of freedom and the unadjusted two-sided 95% t critical value 2.2621571628540993. Only the first four Q contrasts form the family. A positive mean and two-sided Holm-adjusted p below 0.05 are both required. The checker uses a beta integral for the t tails and Bonferroni tests on all subsets for the Holm adjustment. A constant difference has a point interval and p equal to 1 for zero, 0 otherwise.

Retained fractions divide mean P−N and Z−N by mean A−N when positive. They compare complete designs. They cannot isolate width, rotation or sharing individually. The L comparisons describe actual cost and accuracy at a preselected longer schedule. All validation comparisons are descriptive.

[Timing by arm](timing.tsv) sums each arm's ten processes. Recreate it with `LC_ALL=C awk -f timing.awk by-start.tsv`. The last column divides total process CPU by the longer ordinary arm's total. All ten starts in every arm completed successfully.
