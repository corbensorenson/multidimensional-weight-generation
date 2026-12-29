# Does learning the placement help?

[Paired results](selection.tsv) · [Arithmetic check](selection.awk)

**Gain = control loss − selected loss.** Positive favors selection. Wins count lower base-two log loss within paired starts or streams. Keep the units separate.

## Images · bits per image

A label-based rule chose 32 of 511 sign patterns on a nine-dimensional binary hypercube using responses associated with class errors. The 32 nine-bit masks (36 packed bytes) and 320 trained amplitudes define all 5,120 classifier weights. Each model had **494 learned entries** including 462 real values.

* **Moved and refit.** An invertible change of address bits preserved XOR relations and mask timing. The network refit from its original initialization. Keeping the original placement saved 0.12516 bits/image on digits and 0.09206 on clothing, winning all five starts on each.
* **Residual variance.** This control chose masks by remaining response variance. Both encoders used labels. The broader rule required a gain of at least 0.02 bits/image and four of five loss wins against each control on both tasks. Clothing gained 0.02042 (paired interval −0.0163 to +0.0572) but won **three times on loss** despite four accuracy wins. Placement helped against rearrangement. The selector missed the broader rule.

Each start shared 192 ordered batches of 64 across arms, four for warm-up and 188 optimizer steps, without augmentation, teacher or early stopping. The same 6,000 local assessment images per task recur across starts and controls. Earlier work may have seen them. Ten selected fits used 11.24 CPU seconds. Moving required that discovery plus 10.23 seconds for refits (21.47 total). Variance timing was unavailable in this summary.

## Text · corrected bits per byte

The selected map assigned 48 signed uses to 16 shared lists of 16 values, with 96 bytes of routing instructions. These update stored recurrent weights. The control shuffled assignments before refitting, preserving directions and use counts. Both could recalibrate their quantization grids.

Both had **36,152 learned entries**, the same starting checkpoint, teacher, correction and draws, with 4,032 progressive freezing steps and 1,152 scale updates (5,971,968 additional targets). Selected and shuffled continuations used 297.866 and 251.170 CPU seconds including forecasts, excluding earlier training, setup and evaluation. Saved sizes of 25,420 and 25,417 bytes include 495 bytes of correction and 6,957 bytes of restart state. Live memory was outside this comparison.

Weight the five development panels equally despite twice as many target bytes in the first. Mean loss was **1.948321210 selected vs 1.946331103 shuffled**. Selection lost four panel means and won 32 of 80 streams. The streams share one training comparison. This result applies to this schedule and does not isolate higher-order products.

## Check the table

Run `sh verify` from the `paper-01` folder. Targets count images per start or bytes per panel. The check covers row structure, reported wins, differences and equal-panel means. Image means and paired gains were rounded separately to four and five decimals, allowing a discrepancy of 0.000105. Summaries alone cannot regenerate predictions, wins, intervals or timings.
