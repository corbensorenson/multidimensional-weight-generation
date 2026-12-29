# Results and reproduction

[Paper](../paper/paper.pdf) · [Project overview](../README.md) · [What can I reproduce?](#what-can-i-reproduce) · [Commands and sources](#commands-and-sources) · [Table guide](#how-to-read-the-tables)

| Question | Where to look |
|---|---|
| How does one chess weight work? | [Worked example](#follow-one-address-through-a-chess-search) and [search measurements](#chess) |
| Does assignment affect accuracy? | [Ten paired starts](#five-ways-to-spend-377-trained-values) and [matched controls](#matched-comparisons) |
| Which digit targets were missed? | [Direct and raw recipes](#separate-digit-recipes-and-limits) and [additional digits](#confirmation-and-further-digits) |
| What happened to earlier attempts? | [All final evaluations and unfinished attempts](#figure-1) |
| What else was tested? | [Text, memory and other tests](#multidimensional-representations-and-execution) |

## Follow one address through a chess search

Open [Rook](https://corbensorenson.github.io/multidimensional-weight-generation/paper-01/chess/rook.html) in a WebAssembly browser. The viewer opens at request **34**. The engine considers a white pawn on a3. Which twelve numbers give the first weight in its row? Compare the four readers as the search settles on d2–d4.

| Step | In the chess evaluator |
|---|---|
| **Address** | Choose the hidden unit, white pawn, rank 3 and file a. |
| **Rule** | Add four products of a piece, rank and file value. The integer decoder divides by 2³⁴ and rounds once, giving −21. One weight reads twelve numbers. |
| **Learning** | An update to one file value can move 96 weights in that unit, one for each piece type and rank. The other factors set the size and sign of each change. |
| **Decoding** | Generate a group of weights, use it and decide whether to keep it for the next position. A cache must be refreshed if the underlying values change. |

[![Rook generates a weight for a pawn on a3. Across two separate games, 48 cached groups needed 74,492 fills and 80 groups needed 7,237.](../paper/opening.svg)](https://corbensorenson.github.io/multidimensional-weight-generation/paper-01/chess/rook.html)

The trainer built all 49,152 first-layer weights from 7,168 factors. Biases and output weights bring the trained count to 7,361. At inference, a [14,740-byte packet](../chess/README.md) can recreate the 98,700-byte integer export exactly. All [six historical four-term models](chess/rook-conversions.tsv) converted exactly, including three trained without an export penalty. Unpenalized seed 2 required a separate shift-32 generation check and lacks a proof that signed 16-bit running sums stay in range. Only penalized seed 0 was used for the cache measurements.

The [offline explorer](../chess/README.md) embeds fitted model data and four versions of the project’s Rook engine. It runs on your device.

**How much can one number change?** Count the links between trained values and generated weights. In this layer each of 49,152 weights depends on twelve factors. Divide that link count by 7,168 trained factors and the average is **82.3 dependent weights per factor**. This measures possible influence. Actual changes can cancel.

## Three results

1. **Fewer trained values in chess.** Without an export penalty the four-term model averaged 0.007632 validation mean squared error over three starts. That was 5.2% below the better dense run (0.008051, 24,673 values, one start) and 1.9% below piece × square (19,649 values, three starts). The dense model was also narrower. At equal width, each of the three piece, rank and file fits beat all three piece × square fits. The integer demonstration uses seed 0 from a [separate penalized series](#chess) that averaged 0.007653.
2. **Which connections share matters.** With 377 trained values, aligning the connections between orientations improved accuracy by **0.6554 percentage points over scrambled sharing** and **0.4834 over cyclic sharing**. That means 25.0% and 19.7% fewer errors, respectively. Both controls used a fixed table. Both gains held in all ten pairs on the same 50,000 previously examined QMNIST digits. All three designs use rotated and reflected filters, the same widths and the same reuse counts.
3. **What the cache buys.** Across [six games](chess/rook-cost.md), retaining 80 groups used **27.0% less charged work and 21.9% less CPU** than a lossless sparse table at nearly equal size (57,484 versus 56,980 bytes). Charged work includes the arena’s memory surcharge on weighted instruction counts. Against the packed table it saved 41.76% of retained bytes but used 3.34% more charged work and 12.27% more CPU. That missed our 3% work limit.

[Check the cost model](chess/rook-cost.md). At the measured fill counts, 24,230 units per extra fill predicts the pooled work gap between 48 and 80 groups within 0.15%. The largest individual error was within 0.21% of that game’s gap. The six-game estimate for matching packed storage is 34.5 fills per move, against 144.8 observed. This extrapolation holds search and charges fixed.

[![Ten paired starts at 377 values. Scrambled and cyclic sharing retained 46.8% and 60.7% of the accuracy gain of aligned over ordinary convolution.](../paper/sharing377.svg)](sharing377/README.md)

Aligned averaged **98.0294%** against **96.7980%** for ordinary convolution at 8,192 updates. Scrambled and cyclic retained 46.78% and 60.74% of that gain. Ordinary changes width, initialization and training cost. Only aligned versus scrambled and aligned versus cyclic isolate the mixer assignment. The planned tests were scrambled versus ordinary, cyclic versus ordinary, aligned versus scrambled and aligned versus cyclic. All four passed with Holm correction. Aligned versus ordinary was descriptive. The intervals show variation across starts on fixed images.

**Training cost.** Across ten starts, ordinary used 350.09 CPU seconds and aligned used 817.84. With a longer schedule, ordinary reached 97.2178% in 20,032 updates and 860.90 CPU seconds. Aligned made 38.5% fewer errors than ordinary and 29.2% fewer than long ordinary. These two comparisons are descriptive. The longer schedule changes how many examples the model sees. Cyclic versus scrambled remains unresolved (exploratory interval −0.016 to +0.360 percentage points).

[All 50 fits](sharing377/by-start.tsv) · [Paired tests](sharing377/summary.txt) · [Training costs](sharing377/timing.tsv) · [Earlier methods and attribution](#prior-work-and-attribution)

## Try it offline

Open [the hypercube](https://corbensorenson.github.io/multidimensional-weight-generation/paper-01/examples/hypercube.html) in a browser, or open `examples/hypercube.html` from a downloaded copy. Three lists of three numbers define 27 weights. Read a row twice, then change one value. Watch which weights move and which cached entries need replacing.

From the `paper-01` folder, check the saved numbers with a POSIX shell, Awk and `cksum`. Keep LF line endings.

```sh
sh verify
```

The final `PASS` means the [saved tables](#how-to-read-the-tables) agree with their arithmetic checks. An experiment can miss its target and still pass this check. The [checker](../verify) never makes predictions or trains a model.

**Optional offline checks.** Run `sh check-examples` from the `paper-01` folder. It builds the three C++ examples, checks the supplied alignment summaries, counts digit layouts, checks training help and evaluator refusal, then regenerates the chess export in temporary storage. It never trains or scores. Expect a final `PASS`. The aggregate check cannot reconstruct the original image pairings or bootstrap intervals.

Use a POSIX shell, a writable executable temporary directory, C11 and C++17 compilers (`CC` and `CXX`), shasum, zlib and either macOS CommonCrypto or OpenSSL libcrypto. For compiler-free table checks use `sh verify`.

## What can I reproduce?

The commands below assume a writable copy of the repository. [Check requirements](#try-it-offline) before starting.

| Evidence | What the comparison tells us | Can I rerun this? |
|---|---|---|
| [Chess](../chess/README.md) | [Six exact integer conversions](chess/rook-conversions.tsv), each from 98,700 to 14,740 bytes | Rebuild the supplied penalized seed 0 and [step through its opening](https://corbensorenson.github.io/multidimensional-weight-generation/paper-01/chess/rook.html). The other five conversions are saved records only. |
| [Digit counts](confirmation/README.md) | Ten starts per recipe on previously exposed MNIST digits | Yes with [your own archives](../digits/README.md). Training and scoring commands are included. |
| [377-value sharing](sharing377/README.md) | Five designs trained from each of ten seeds. The last 5,000 MNIST training images give a separate descriptive validation result. | [Apple M1 command](sharing377/reproduce/README.md) with the original training recipe and your own archives. On 28 December 2026 the author ran the command once on a shared Apple M1 with the original seeds and images. All 50 models matched both reported hit counts, on the additional QMNIST digits and on MNIST validation. |
| [Exploratory sharing](digits/pairing.tsv) | Three seeds, 8,192 updates, 14,595 ordinary hits, 14,723 scrambled, 14,742 cyclic and 14,788 aligned out of 15,000 | [Three mixer rules](../digits/README.md#train-one-model) and [aggregate checks](alignment/README.md). The historical narrow fits are summarized separately. |
| [Bit assignment](other-tests/bit-order.md) | Random ordering recovered 81.01% of the selected split’s gain over contiguous bits (0.09670 of 0.11937 bits/byte) | [Check the operator, inverse and 2,901/3,581 ratio](../bit-order/README.md). Historical layout search and training remain separate. |
| [Recurrent width](other-tests/text.md) | The wider factored model won 72 of 80 streams at similar trained size. Equal-width dense won all 80. | Saved comparisons only. At the smaller budget the dense file was 316 bytes smaller despite 8,244 more trained values. |
| [Projection cache](other-tests/cache.md) | At width 256 with one stream, blocks used 4.62 MB against an estimated 8.12 MB after releasing the full reader’s factors. | [Recalculate retained bytes](other-tests/cache-storage.tsv) and inspect [original timings](other-tests/cache.tsv). The timing harness is separate. |
| [Spatial rules](other-tests/representations.md) | Nine Walsh columns tied signed permutations on digit accuracy at 94.60% and led on clothing, 79.89% to 79.35%. | Summary and [signed arithmetic](https://corbensorenson.github.io/multidimensional-weight-generation/paper-01/examples/signed.html) only. |
| [Quantization](digits/quantization.tsv) | At 453 bytes, symmetry sharing made 189 validation errors against 286 with ordinary convolution. | Saved counts. The two models took 32,768 and 76,896 updates. |

**Memory accounting.** All three timed readers kept the trained factors. If Full released 1,187,328 bytes after expansion, it would use 1.76× the persistent tensor bytes of Blocks with one stream and 1.48× with eight. Projection storage alone would be 3.89× as large (4,718,592 versus 1,211,904 bytes). At one stream Blocks processed 487 bytes/s, 57.9% of the original Full rate of 841 bytes/s. We did not time Full after releasing the factors.

In the [earlier three-start validation comparison](digits/equal-size.md), scrambled and cyclic retained 66.32% and 76.17% of the aligned gain. In a [separate historical chess comparison](chess/chess-alignment.md), random pairs raised error by 4.35% against units without a partner. File reflection lowered it by 2.80%.

## Separate digit recipes and limits

The raw 377 recipe here used 32,768 updates. We fixed one recipe per size and kept all ten starts for each. The two sizes use different seeds and different success criteria. Both use the same 10,000 MNIST test digits seen during earlier development.

| Model | Mean | Lowest start | Did it meet its rule? |
|---|---:|---:|---|
| Raw 377 | 98.511% | 98.39% | **Yes.** All ten reached 98.30%. |
| Direct 511 | 99.056% | 98.89% | **No.** The mean fell short of 99.10%. Six starts reached 99% and nine were required. The lower confidence limit was 98.970% and had to exceed 99%. |

[See every start](confirmation/caption.md) · [Check the decisions and intervals](confirmation/README.md) · [Inspect seeds, scores and training costs](confirmation/starts.tsv)

On [50,000 additional QMNIST digits](confirmation/QMNIST.md), every 377 and 499 start reached 98%. One of three 578 starts and none of the ten direct 511 starts reached 99%. Direct averaged 98.84%. We evaluated all 26 models once with their original weights. The ordinary 511 control was outside this test. The additional digits come from the same source and may include familiar writers.

**Under Direct’s recipe**, Direct 511 won all ten pairs against Ordinary 511, averaging 99.056% against 98.449%. The difference was 0.607 percentage points (paired 95% interval 0.5026 to 0.7114). Direct used about 1.92× the training CPU. We tried [seven schedules](digits/schedules.tsv) for Direct and transferred its recipe to ordinary without a separate search. The ordinary widths 7, 7, 8, 8, 8 minimize the width range among exact matches with 2 to 12 channels per stage. Both networks share a filter basis and derive biases. Widths and initial weights differ.

[See the ten differences](confirmation/pairs.md) · [Check the arithmetic and costs](confirmation/ORDINARY.md) · [Inspect the control models](../digits/README.md#check-the-ten-ordinary-models)

The package includes a [51,088-byte bundle](../digits/README.md#check-the-recorded-mnist-results), ten ordinary digit controls, three models embedded in the drawing page and one chess packet. Supply your own datasets.

## Draw a digit

Open [Digit lab](https://corbensorenson.github.io/multidimensional-weight-generation/paper-01/digits/draw.html). Draw a stroke and choose **Compare sharing**. Both 377-value models reuse each weight equally often. One ties connections by the relative rotation or reflection between two views of a stroke. The other scrambles those assignments. Try to find a stroke where the two disagree. The bars describe your drawing alone.

<details>
<summary>Historical search, missed targets and the 511-value reconstruction</summary>

The drawing page includes a historical model trained with 578 values. Load the [original QR image](../digits/seed0.png) to recover its 511 stored coordinates. Import requires the original file, local SHA-256 and deflate support. Physical scans remain unverified.

[Reconstruction](digits/reconstruction.tsv) preserved all 30,000 paired classification decisions across three fits. The [rank check](digits/rank.tsv) is local. For direct training with 511 values we compared [seven schedules from one development start](digits/schedules.tsv) and [two follow-ups](digits/finish.tsv) before testing repeatability.

### Historical MNIST results

See the [34 historical fits](digits/mnist.tsv) for the 499 and 578 models. Each seed saw the same 10,000 test images. A 578-value model’s unstable 240-epoch run finished at 98.71%. A 30-epoch run with a higher peak learning rate collapsed to 9.80%. The 60-epoch run with seed 1 also fell below 99%, at 98.83%. [Inspect both failures](history/instability.tsv) or [trace the epochs](history/trajectories.tsv).

[![Final MNIST accuracy by trained count. At 700 parameters or fewer, 15 of 55 symmetry-sharing runs and none of 84 others reached 99%.](../paper/figure1.svg)](../paper/figure1.svg)

[157 final evaluations](history/all-runs.tsv) · [Unfinished attempts](history/unfinished.tsv) · [Chart guide](#how-to-read-the-tables) · [Compare runs at similar sizes](comparable/README.md)

The chart includes a teacher and a timing probe. The horizontal scale varies by panel and the vertical scale changes at 92% and 97%. Architectures, training lengths and learning rates varied. These counts alone cannot isolate the effect of sharing.

</details>

<details>
<summary>Interactive examples and C++ source</summary>

| Open locally | Try this | Source or data |
|---|---|---|
| [Hypercube](https://corbensorenson.github.io/multidimensional-weight-generation/paper-01/examples/hypercube.html) | Compare generating a row on demand, caching one row and expanding all 27 positions. | [hypercube.cpp](../examples/hypercube.cpp) |
| [Signed permutations](https://corbensorenson.github.io/multidimensional-weight-generation/paper-01/examples/signed.html) | Move across the grid. At the initial site, subtracting distant anchors changes the raw sum from 189 to −11. The neural experiment also scales each column. | [signed.cpp](../examples/signed.cpp) |
| Direct contraction | Apply small matrix products without building the full layer. Check all 24 outer gradients against expansion. | [contraction.cpp](../examples/contraction.cpp) |
| [Memory and throughput](https://corbensorenson.github.io/multidimensional-weight-generation/paper-01/examples/cache.html) | Compare three timed readers and the recalculated storage estimate under a byte limit. | [Timing records](other-tests/cache.tsv) |

From a writable copy of the `paper-01` folder, choose `hypercube`, `signed` or `contraction`. Only the C++17 standard library is needed.

```sh
example=hypercube
c++ -std=c++17 -O3 -fno-fast-math -ffp-contract=off "examples/$example.cpp" -o "$example" &&
  "./$example"
```

Explore [learned placement](other-tests/selection.md) and [direct classifier timings](other-tests/direct.md).

</details>

## Commands and sources

| Task | Start from the `paper-01` folder | Requirements |
|---|---|---|
| [Compare parameter counts](../digits/README.md#how-to-read-the-counts) | `./digits/count` | C++17, zlib and CommonCrypto or libcrypto. No images. |
| [Check the original MNIST counts](../digits/README.md#check-the-recorded-mnist-results) | `./digits/evaluate t10k-images-idx3-ubyte.gz t10k-labels-idx1-ubyte.gz` | Supply both original MNIST test archives. |
| [Train or check one export](../digits/README.md) | `./digits/train --help`, then follow the guide for your chosen model | Supply your own archives. Keep the seed, file role and trusted digest together. |
| [Rebuild the chess weights](../chess/README.md) | `(cd chess && sh check.sh)` | Use a clean writable copy, C11 and shasum. The [script](../chess/check.sh) writes `expand` and `weights.bin`. |
| [Rebuild the manuscript](../paper/paper.typ) | Run the command below with Typst 0.14.2 and its bundled fonts | Writes a separate PDF in the `paper-01` folder. |

```sh
typst compile --root . -j 1 --ignore-system-fonts --creation-timestamp 1798469160 paper/paper.typ rebuilt.pdf
```

## How to read the tables

These tab-separated files summarize the studies in this reader. Counts are integers. Accuracies in the paper use the ratios before rounding. A seed labels a training start. Repeated starts on the same images do not increase the number of distinct images.

## Five ways to spend 377 trained values

[Ten paired starts](sharing377/README.md) compare ordinary convolution at two training lengths with scrambled, cyclic and aligned sharing. The [50 final rows](sharing377/by-start.tsv) report two separate image sets and both training-loop and process costs. The primary set is the same previously examined 50,000 QMNIST digits in every start. The 5,000 MNIST validation images are descriptive. No original MNIST test scores entered this comparison.

The [four primary contrasts](sharing377/summary.txt) use paired starts, marginal 95% intervals and Holm-adjusted two-sided tests. The [timing table](sharing377/timing.tsv) sums process time by design. Root verification checks both tables and their inputs. It cannot rerun training or recover individual predictions. The three-start orientation comparison below is exploratory and separate.

[Figure 2](../paper/sharing377.svg) shows what changed when the mixer assignment changed and how much of the mean gain remained against ordinary convolution. [Optional reproduction](sharing377/reproduce/README.md) uses the original numerical code. The [author’s check](#what-can-i-reproduce) compared counts. Independent reproduction remains open.

## Prior work and attribution

[Kang et al., Deep Hash Embedding](https://arxiv.org/pdf/2010.10784v2#page=7) train a shared network to produce an embedding row from a hashed ID. They compare fixed encodings and, in a separate experiment, [generator layouts at equal parameter count](https://arxiv.org/pdf/2010.10784v2#page=8). [Hsia et al., MP-Rec](https://arxiv.org/pdf/2302.10872v1#page=8) keep precomputed rows for frequently requested IDs. Against running the full generator, they [report speedups of 1.57× with 2 KB of cache and 1.92× with 2 MB](https://arxiv.org/pdf/2302.10872v1#page=13). A hit returns the completed row and skips both encoder and decoder. The reported speedups exclude the optional approximate centroid decoder used for misses.

Appendix F credits these linked studies together, just as it combines our evidence across tasks. The encoding and generator comparisons do not test changing only the mixer assignment at fixed reuse. The encoder cache uses exact ID lookups. MP-Rec reports no bitwise comparison for that result. Its speedups alone cannot establish memory savings for the whole process.

## Confirmation and further digits

[Each MNIST start](confirmation/starts.tsv) records the chosen terminal weight type, hits, errors, mean loss in nats and original training process times. The [two decisions](confirmation/README.md) use different rules. The [chart](confirmation/caption.md) shows each start in order. The 20 confirmation starts are separate from the historical search below.

The [matched training comparison](confirmation/ORDINARY.md) pairs each direct 511 start with an ordinary convolutional network trained under the same recipe and seed. The [ten additional rows](confirmation/ordinary.tsv) include both fit costs so readers can compare the models at equal parameter count and update count. The recipe was selected for the direct model. We reused its saved decisions and ran the ordinary evaluation separately.

[The QMNIST table](confirmation/QMNIST.md) uses those twenty models and the six original historical 120-epoch models. Check [the error counts](confirmation/qmnist.tsv) and [family totals](confirmation/qmnist-summary.tsv) with `sh verify` from the `paper-01` folder. Each denominator is 50,000 per start. The four families had two distinct error limits.

## Matched comparisons

- [Equal trained size](digits/equal-size.md) compares two 377-value designs with the same updates, then with similar CPU. The [individual fits](digits/equal-size.tsv) are development results from separate controlled experiments.

- [Compare historical models at similar sizes](comparable/README.md) reproduces the 42 rows of the comparison table and shows how the result changes when we relax matching requirements. Within the 157-record search, no pair matched size, recorded training settings and the other architecture controls exactly.

- [Image-level uncertainty](alignment/README.md) keeps all three fits per rule together on each validation image. [Pairing table](digits/pairing.tsv) contains the underlying nine aggregate scores.
- [Square partners](chess/chess-alignment.md) compares mirror and random pairings at the same width, plus a narrower untied model. It uses a different sample from the piece–file–rank study.
- [Bit assignments](other-tests/bit-order.md) changes which parts of each matrix index select a factor. All nine fits use the same number of trained scalars. The dense probe and search are extra work.

## Figure 1

[Each mark](../paper/figure1.svg) corresponds to one [final evaluation](history/all-runs.tsv). Use the table for exact coordinates. Small horizontal offsets separate close points, including nine pairs tied on both axes. The right panel uses a logarithmic horizontal scale. The vertical scale changes at 92% and 97%. Two external references appear separately below the plot. JoshWarn’s 99.03% is a checkpoint label. The NeuralGolfing entry reports 98.00% with 575 nonzeros after pruning. Its driver configures 820 adjustable slots. The pruned file’s training history remains unverified. Neither enters our totals.

- `name` identifies one surviving final summary. The 157 rows include 155 search runs, one probe and one teacher. A seed can recur across settings. `test_pct` and `validation_pct` are final single-view accuracies on 10,000 and 5,000 images. `epoch_tests` marks a surviving test history. A missing series cannot establish that the test results were hidden.
- For the 700-parameter comparison filter on `parameters` and group by whether `sharing` differs from `none`. C denotes rotations, D includes reflections and F2 denotes a reflection. Higher orders include interpolation. The other group includes one identity group and runs with no recorded symmetry. Its models may share weights in other ways.
- `widths` lists base widths or the ordinary network’s block configuration. A and B denote saved augmentation banks. `bank_rows` is the logged count. `alpha` is the configured distillation coefficient. Its value alone cannot establish teacher use. The columns following `starts` include inactive defaults. A dash indicates unavailable or inapplicable information. Blank fields record empty options.
- [Unfinished records](history/unfinished.tsv) list 12 partial logs, five start-only names and two extra starts of names with final results. Only three of the five partial logs at or below 700 have ordinary-network queue settings. The other two lack settings. Stop reasons remain unknown. Queue settings describe intent. `starts` counts surviving launch entries, which may be incomplete.
- [Epoch histories](history/trajectories.tsv) give the last minibatch loss and both accuracies for R009 and R073. The [summary](history/instability.tsv) gives their final counts. Both runs appear in Figure 1.

## Digits

| Table | Origin and interpretation |
|---|---|
| [MNIST](digits/mnist.tsv) | Historical comparison of 34 final fits in 14 settings. The `retrained` rows are our own training of JoshWarn’s architecture. The `generated` rows use earlier hypercube mixers. This comparison covers a subset of the search. |
| [Instability](history/instability.tsv) | Final counts from the original 578-parameter summaries checked against both epoch logs. Each row is seed 0 with a distinct recipe. Epochs are one-based. |
| [Pairing](digits/pairing.tsv) | A is aligned, Z cyclic and P scrambled. Both controls compare with the same earlier A fits at equal updates. Loss is cross-entropy in bits per image. Prediction times cover batched work. |
| [Reconstruction](digits/reconstruction.tsv) | Paired FP32 evaluations in a separate C++ implementation. Centering removes each image’s mean class score before comparison. |
| [Numerical rank](digits/rank.tsv) | D0–D2 are the three fitted 578 models. G75001 and G75002 are generated, untrained examples of the 697 layout. The matching reduced matrices have 511 or 620 columns. Rows use nested prefixes of 110, 256 and 512 training images, with raw or unit-norm columns. SVD and pivoted QR column suffixes give the negative exponents of relative cutoffs. |
| [Schedules](digits/schedules.tsv) and [continuations](digits/finish.tsv) | One shared start for the seven schedules. Both continuations used the original averaged weights. Loss is in nats per image. Schedule times cover jobs, continuation times cover training. |
| [Quantization](digits/quantization.tsv) | Terminal 377-parameter validation summaries joined by model and seed to their corresponding blockwise eight-bit export checks. CPU seconds sum training intervals. The model-size column includes header, scales and checksum. |

The two rank ratios divide singular values at and just beyond the target by the largest. A double dash means there is no further column. `cond10` is the retained condition number at the relative cutoff 10⁻¹⁰. This is a local test of score differences. It supplies no accuracy measurement.

For the six 120-epoch fits with 499 or 578 parameters, the preserved cache’s original view matches MNIST’s training images byte for byte. The logs record 495,000 eligible rows. They do not identify the precise cache contents at training time. The eight augmented views could not be recreated independently.

## Chess

A planned chess confirmation did not complete and supports no claim.

[Validation rows](chess/chess.tsv) give the terminal mean squared error per position at the recorded precision. Groups 1–14 retain their source identifiers. Group 32 adds the earlier 32-row dense mirror control on the same reported game split. Its seed-0 error was 0.008051 with 24,673 parameters and no export penalty. Group 9 gives the separate 64-row, equal-width comparison at 0.008376 with 49,345 parameters. Both used 15 epochs and peak rate 0.01. Group 13 is the unpenalized series. Its three starts average 0.007632, 5.2% below group 32 and 1.9% below group 7 (piece × square). Group 1 used the export penalty. It averaged 0.007653 and was 4.95% below group 32 and 8.64% below group 9 before rounding. Its seed 0 happened to match the unpenalized mean at saved precision. Only that penalized start supplied the search measurements and the packet included here. The historical records do not establish identical draws. `fr` factors the piece, rank and file. `square` factors piece and square. An active penalty uses positive `wcap` and `wpen`. `NaN` marks divergence and `NA` an unavailable or inapplicable value. The [match table](chess/matches.tsv) shows wins, draws and losses for the first engine. Intervals condition on the two builds.

[Per-game work and timing](chess/rook-cost.tsv) · [Cost model and assumptions](chess/rook-cost.md) · [Check the estimates](chess/rook-cost.awk). Section 2 separates the two-game fit from the pooled six-game gap. A prediction given measured fills cannot predict which positions a new game will visit.

[Six conversions](chess/rook-conversions.tsv) link to [validation](chess/chess.tsv) by group and seed. Group 1 used the penalty and group 13 did not. The first five packets used the SQ13 factor file format. The original shift rule excluded `h1_fr4_s2`. A separate per-unit bound allowed a global shift of 32 in the generation-only SW17 format. Initial and final errors count mismatches among 49,152 integer weights before and after correction. Exactness covers the entire integer file. Inventory limits include bias and restrict pieces and square occupancy. The last model’s lower bound of −37,908 leaves signed 16-bit accumulation unproved, without demonstrating overflow during play. Only `h3_fr4c_s0` supplied the measured Rook search and the included packet.

The [single-model regeneration summary](chess/regeneration.tsv) gives disagreement counts at two shifts and after correction of one export. The [reader table](chess/storage.tsv) gives retained bytes including cache, WASI module sizes, charged units per move, six-game native CPU seconds and median peak bytes. `sumstored` is packed storage, `sparse` uses sparse corrections and `q0`, `q48` and `q80` hold zero, 48 and 80 groups. The same two games supply the first work column. The other six games have no uncached measurement.

## Sources and credits

Corben Sorenson is the author. The [paper](../paper/paper.pdf) describes AI assistance. Yann LeCun, Corinna Cortes and Christopher J. C. Burges provided MNIST. The orientation rule follows Cohen and Welling. The 697 comparison uses JoshWarn’s Parameter-Efficient-MNIST design. Chess comparisons draw on the Stockfish developers’ documentation and Lombardo’s feature study. The [bibliography](../paper/refs.bib) identifies the methods and external comparisons. The [original QR image](../digits/seed0.png) carries the 2,044-byte reconstruction of historical seed 0. The QR encodes 3,066 Base45 characters including 48 spaces. Preserve every space. The version 40 symbol has a four-module white border. The program, training state and image datasets are separate.

## Multidimensional representations and execution

| Question | Inputs and interpretation |
|---|---|
| How many different addresses are used? | [Spatial rules](other-tests/representations.md) and [25 summaries](other-tests/representations.tsv) compare constructions derived from nine spatial coefficients. Tuning and local assessment are separate. |
| Which weights have to be materialized? | [Direct classifier](other-tests/direct.md) and [head timings](other-tests/direct.tsv) separate single-weight requests from the computation of complete scores. |
| How much does caching cost? | [Projection readers](other-tests/cache.md) and [18 timing records](other-tests/cache.tsv) describe three policies on each of three widths with one or eight streams. |
| What does the learner decide? | [Placement study](other-tests/selection.md) and [nine comparisons](other-tests/selection.tsv) report historical assignment and refit controls. |
| Does a fitted model use the selected lists? | [Recurrent updates](other-tests/native-v5.tsv) give two fitted profiles. Appendices B and E of the paper describe their shared base and the control costs. |
| Which positions need private weights? | [Seven comparisons](other-tests/assignment.tsv) summarize a signed lookup experiment. The primary tests compare targeted against matched random placement, restarts against equal probability and the temporary second bank against direct training. |
| Does width repay the loss of flexibility? | [Recurrent gates](other-tests/text.md) and [per-stream losses](other-tests/text.tsv) compare generated and dense predictors. Each row is an aggregate, without source text. |

For the assignment table, gain is alternative loss minus policy loss in bits per byte. The lower bound uses 2.509587 standard errors with variation across starts and sources. The upper endpoint is diagnostic. The practical threshold was 0.003 bits per byte. None of the three primary means reached it. A matched random split kept the number of recipients per donor and sign. The control therefore shares information about the chosen donors.

For the recurrent updates, the neural loss and the cost of bypassing or shuffling fitted lists refer to one panel of 98,304 targets and exclude the online reader. A positive cost means the intervention increased loss. The last four columns use the complete predictor with the reader on five reused panels. A positive gain means the candidate had lower loss. A panel pass also required domain and stability checks. The two variants share a training ancestor. The 22,314-byte limit includes restart state.

The root checker recomputes arithmetic available in the tables and checks selected reported values. It cannot reconstruct per-start differences from rounded means, authenticate training histories or determine statistical independence.
