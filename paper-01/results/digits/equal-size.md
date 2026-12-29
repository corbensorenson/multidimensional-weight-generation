# What did 377 trainable values buy?

We compared a classifier with square symmetry (D4) against a narrower convolutional network with **the same 377 trainable scalars**. The conventional model uses a shared filter basis but has no orientation tying. Both models store 1,508 bytes of FP32 parameters plus 28 bytes of framing.

After 8,192 updates on identical batches the D4 model made **193 more correct classifications** across three runs. Giving the conventional model 20,032 updates brought training CPU within 6% on every start. The difference fell to **175 decisions**. A longer comparison reduced it to **99**. These are repeated decisions on 5,000 familiar validation images.

| What matched | Updates, D4 / conventional | Mean CPU seconds, D4 / conventional | D4 accuracy | Conventional accuracy | Difference in points |
|---|---:|---:|---:|---:|---:|
| Updates | 4,096 / 4,096 | 42.82 / 17.56 | 98.480% | 96.880% | +1.600 |
| Updates | 8,192 / 8,192 | 83.07 / 35.07 | 98.587% | 97.300% | +1.287 |
| Training CPU | 8,192 / 20,032 | 83.07 / 87.10 | 98.587% | 97.420% | +1.167 |
| Training CPU | 32,768 / 76,896 | 363.14 / 359.62 | 98.773% | 98.113% | +0.660 |

All four comparisons favored D4 on accuracy and mean loss at each start. The [21 individual fits](equal-size.tsv) include every start in these contrasts. They use six seed labels. Rows two and three share the same D4 results. Reuse prevents treating these rows as independent replications.

## How sharing changes the network

Both classifiers use five stages, four shared basis filters and a linear head with one reference class. The learned allocation differs.

| Adjustable values | D4 | Conventional |
|---|---:|---:|
| Stem and channel mixing | 171 | 195 |
| Spatial basis | 20 | 20 |
| Filter coefficients | 33 | 90 |
| Output head | 153 | 72 |
| **Total** | **377** | **377** |

The D4 stages have 3, 2, 2, 2 and 2 groups of eight channels. The conventional stages have 7, 5, 5, 6 and 7 channels. Both use the same bias rule and fixed basis conventions. Counting the complete expanded layers including the fixed output row gives 2,418 entries for D4 and 575 for the conventional model. The 575 entries count expanded coefficients, independent of any external pruning result.

Each pair uses the same seed and the same initialization rule applied to different row widths. The resulting weights differ. The D4 gradient sums contributions from all eight tied uses, so the effective update can differ even at the same learning rate. Width and compute change with sharing. The [aligned and scrambled comparison](../alignment/README.md) holds those widths and reuse counts fixed to isolate which connections share a value.

## How training was matched

We trained on the first 55,000 MNIST training images. Within each equal-update pair, both models saw the same shuffled batches of 64 raw images with pixels divided by 255. Each epoch used 859 full batches and dropped its last 24 images. The models used cross-entropy, Adam with zero weight decay and a single cosine cycle peaking at 0.03. There was no augmentation, clipping or weight averaging. We scored the final parameters after reload on the remaining 5,000 training images, one view per image.

The first comparison used seeds 37701–37703. The remaining rows used 37711–37713. The 32,768-step D4 runs restarted from the same initial weights as the 8,192-step runs and shared their initial draw order. For the CPU comparisons, measured training costs set the longer conventional schedule. More updates also stretch the learning-rate cycle, so these rows answer a different question from the equal-update rows. Training CPU includes batch conversion and update diagnostics but excludes model serialization and prediction. At the longest schedule, mean inference CPU was 69.96 versus 29.81 microseconds per image for D4 and conventional respectively.

Giving the conventional model 20,032 updates instead of 8,192 improved its mean accuracy from 97.30% to 97.42%, while its loss worsened from 0.123771 to 0.125875 bits per image. The first two rows use different seed groups, so their difference cannot isolate a training-duration effect.

The longest schedule failed two separate aims. The weakest D4 start reached 98.62%, below 99%. The mean gain over the 8,192-step D4 runs was 0.187 points against a target of 0.20, and one start declined by 0.16 points against a maximum allowed decline of 0.10.

## Recheck the table

Run `sh verify` at the `paper-01` folder. It checks the paired counts, means, loss direction, training CPU ratios and reused results against the [alignment](pairing.tsv) and [quantization](quantization.tsv) tables. The check reads summaries only. These historical comparisons do not provide ten-start official test results or a comparison at 511 parameters.
