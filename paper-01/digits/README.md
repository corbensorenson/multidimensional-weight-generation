# Count, train and evaluate digit models

## Quick start without data

Open [Digit lab](https://corbensorenson.github.io/multidimensional-weight-generation/paper-01/digits/draw.html) to draw a digit with no setup. For model counts and training options, run these commands from the `paper-01` folder in a POSIX shell. The first program shows the model sizes. The second prints training options. Neither fits a model or reads images.

```sh
cd digits
./count
./train --help
```

Each launcher builds a temporary program. You need a writable temporary directory that allows execution, C++17 with filesystem support, zlib development files and either CommonCrypto on macOS or OpenSSL libcrypto development files elsewhere. No downloads or Python are required. For the portable tools set `CXX=clang++` or `CXX=g++` before a command to select the compiler. If execute permissions are lost, use `sh count`, `sh train` or `sh evaluate`.

Use `./count --formulas` for the definitions, `./count --curve` for six layout comparisons and `./count --help` for file formats. Stored words, trained parameters, generated entries and file bytes answer different questions. The 511 values in the supplied QR image reconstruct a model trained with 578 parameters. A separate model learned 511 values directly. Its export differs from the reconstruction. Expanded nonzero counts can depend on arithmetic precision.

## Draw without training

Open [Digit lab](https://corbensorenson.github.io/multidimensional-weight-generation/paper-01/digits/draw.html) in a browser with JavaScript and WebAssembly enabled. Draw a digit and choose **Compare sharing** to see how the aligned and scrambled models read the same strokes. Both have 377 trained values and come from the short comparison at seed 37711.

The page contains all three models. **Digit reader** uses the historical seed-zero reconstruction. To reload its 511 values, choose **Load QR image** and select the unchanged [original PNG](seed0.png) in the digits folder. If the link opens the image, go back and choose the file from the folder.

## What the files contain

The [weight bundle](weights.bin) contains the six historical models, a 511-value reconstruction of one of them, and the twenty models from the two ten-start studies. You can check their counts without images, score them with your own test archives, or train a single new model. The [ordinary comparison](#check-the-ten-ordinary-models) adds ten models in a separate bundle.

## Check the recorded MNIST results

From `digits/`, supply the two original local test archives in image then label order. Use ordinary single-link files. The reader verifies the file digests, so recompression changes the input identity.

```sh
./evaluate ./t10k-images-idx3-ubyte.gz ./t10k-labels-idx1-ubyte.gz
```

The first seven rows cover the three historical 578 and three 499 models plus the seed-zero reconstruction. Only the six original fits contribute to historical means. The reader also compares the prediction on every image between the original seed-zero model and its reconstruction. Next it checks the ten direct 511 moving averages and ten raw 377 final models against the [recorded counts](../results/confirmation/starts.tsv).

On standard MNIST, exit 0 means the completed models matched their recorded counts and the reconstruction had no disagreements. Check coverage too. A failed slot could leave this status unchanged while suppressing its family mean. This catalogue contains all 20 completions. Exit 2 reports a discrepancy and exit 1 indicates an error such as an invalid input. A matching replay includes the **missed** direct 511 target.

For the direct 511, raw 377 and ordinary 511 models, the native grader uses Apple Accelerate for the first convolution and channel mixing. This reader sums products in scalar FP32 order. Rounding can change a close decision even without an exact tie. Record any differences alongside the file digest, seed and export role. Equal hit counts alone cannot show that the two implementations agreed on every image.

The 51,088-byte file begins with 14,968 bytes of historical weights. Ten 2,076-byte moving averages and ten 1,536-byte final models follow. The [catalogue](catalogue.tsv) lists their slot, seed, role, status, expected hits and file digest in order. The evaluator checks both files against embedded SHA-256 values. To inspect the stored and generated weights without images, use the two digests below for the whole file and its historical prefix.

```sh
./count --layers bundle weights.bin \
  c2d34dac32abb563b22e67f0ecbcbc5a89cc8769e1d47d241709995ee1dd37be \
  4b53ea98911920946e83df7681d0beffd05b92ac347ec3e48ef70a901b4c668d
```

For the separate evaluation on 50,000 additional images, see [Check the additional QMNIST digits](#check-the-additional-qmnist-digits).

For a single model, follow [direct 511 or raw 377](#train-one-model) or [ordinary 511 on Apple silicon](#ordinary-511-from-training-to-evaluation).

## How to read the counts

Run `./count` to compare layouts. **Slots** counts adjustable positions, including zeros. **Trained** records the original fitting history when known. A question mark means the layout alone cannot establish that history. Each FP32 **word** takes four bytes. **Inner** includes biases, repeated uses of a tied value and all output classes.

| Model | Adjustable slots during fitting | Stored FP32 words | Payload bytes | Inner positions |
|---|---:|---:|---:|---:|
| Historical 499 | 499 | 499 | 1,996 | 3,034 |
| Historical 578 | 578 | 578 | 2,312 | 3,106 |
| Reconstructed from 578 | 578 | 511 | 2,044 | 3,106 |
| Direct 511 | 511 | 511 | 2,044 | 3,106 |
| Ordinary 511 | 511 | 511 | 2,044 | 766 |
| 377 terminal master | 377 | 377 | 1,508 | 2,418 |

Three layouts have 2,044-byte payloads. Reconstruction removes 67 coordinates **after** fitting. Direct training starts with 511. Both layouts use the eight rotations and reflections of a square (D4) and produce the same number of inner weights. The ordinary architecture uses fewer.

Payload bytes assume binary32 and exclude framing. The direct 511 trainer exports its moving average in a 2,076-byte file, including 32 bytes of framing. Keep the run receipt. The packet alone cannot identify the seed or prove that the weights are averaged. The 377 file contains final unaveraged weights and totals 1,536 bytes. The **NZ** and **Inner NZ** columns count nonzero words in the supplied file and after expansion, respectively.

Appendix B uses a different format. Its 497 learned real values include 280 class amplitudes. Those amplitudes and 28 selected identifiers define a head with 20,480 weights. The signed model occupies 564 bytes. The mixed model timed in Section 5 occupies 574 bytes and uses a separate 25,344-byte lookup table and 8,416 bytes of temporary memory. These figures come from the spatial experiments, outside the FP32 counter.

## Train one model

Choose direct 511 or raw 377 here. For the ordinary 511 control, skip to [its complete example](#ordinary-511-from-training-to-evaluation).

Use the original MNIST training gzip files. The trainer checks the compressed digests, IDX shapes and fitting prefixes. Recompression changes file identity. Choose a seed from 1 through 4294967295 and a **new** output directory under a writable parent. The examples use seed 123. Stay in `digits/` and adjust these paths.

```sh
images="./train-images-idx3-ubyte.gz"
labels="./train-labels-idx1-ubyte.gz"
```

Choose **one** full training command. For direct D4 with 511 learned values, run

```sh
./train --model 511 --seed 123 --images "$images" --labels "$labels" --output "run 511"
```

For 377 learned values, omit the pairing option and run

```sh
./train --model 377 --seed 123 --images "$images" --labels "$labels" --output "run 377"
```

| Protocol | Updates × batch | Presentations | Designated export | File bytes |
|---|---:|---:|---|---:|
| 511 | 25,680 × 256 | 6,574,080 | `ema.bin` | 2,076 |
| 377 | 32,768 × 64 | 2,097,152 | `master.bin` | 1,536 |
| 377 with explicit pairing | 8,192 × 64 | 524,288 | `pairing-<rule>.f32` | 1,508 |

Only the first 55,000 training images enter fitting. Both models divide pixels by 255 in FP32 and use Adam with one cosine cycle peaking at 0.030. The 511 model draws with replacement from each original and eight keyed affine views, clips gradients and maintains an exponential moving average. The 377 model reshuffles unaugmented originals each epoch, drops the final 24 positions and uses the final iterate without clipping or averaging.

**Pairing comparison only.** Adding `--pairing aligned`, `--pairing scrambled` or `--pairing cyclic` to the 377 command selects the shorter schedule, even for aligned. Use a fresh output path for each rule and the same seed across rules. The historical comparison used 37711, 37712 and 37713, with one aligned run per seed shared across contrasts. These raw arrays lack the terminal header and cannot be used in the commands below.

## Check the role and digest before evaluation

Keep a separate record of the successful command, seed, compiler, backend, exit status and **printed SHA-256 for each named file**. Discard incomplete output after any error. There is no resume command. Decide which export to evaluate before inspecting test results.

- **Direct 511** uses the terminal moving average `ema.bin`. Its additional `master.bin` holds the last Adam iterate. Both use the same file header tag (`D438`) and CRC checksum format. Neither encodes the seed or role. A filename or a valid checksum cannot distinguish them.
- **377** uses the terminal `master.bin`. Its header includes the seed and update count. The `master` argument to `count` is specific to this 377 format.

Set the two test paths to your original local MNIST test archives. Use ordinary single-link files. The evaluator checks both gzip digests. For the branch you chose, paste the 64 lowercase hexadecimal digits **from the saved training record** at the prompt. Hashing the file under inspection to supply its own expected digest would miss a substitution.

```sh
test_images="./t10k-images-idx3-ubyte.gz"
test_labels="./t10k-labels-idx1-ubyte.gz"
```

For **direct 511** use

```sh
printf 'Saved 511 ema.bin SHA-256 > '
IFS= read -r ema_sha &&
  ./count --layers ema "run 511/ema.bin" "$ema_sha" &&
  ./evaluate "$test_images" "$test_labels" "run 511/ema.bin"
```

For **377** use

```sh
printf 'Saved 377 master.bin SHA-256 > '
IFS= read -r master_sha &&
  ./count --layers master "run 377/master.bin" "$master_sha" &&
  ./evaluate "$test_images" "$test_labels" "run 377/master.bin"
```

`count` checks the expected whole-file digest and layout. `evaluate` reports hits out of 10,000, ties and the digest it actually read. The lowest digit wins a tie. Compare that digest again with your record. Expect “role unverified” for 511. A matching digest establishes file identity only. Single-export mode has no historical target or proof of training history. The counter’s `pack` and `bundle` formats do not enable pack evaluation.

## Check the ten ordinary models

The [ten fixed-recipe controls](../results/confirmation/pairs.md) use [a separate list](ordinary.tsv) and [20,760 bytes of weights](ordinary.bin). The headerless list gives the slot, seed, weight choice, outcome, correct count and packet SHA-256. These models use a different layout from Direct. The primary command above does not include them.

From `digits/`, set `test_images` and `test_labels` to **absolute paths** to stable, single-link regular files containing the original local MNIST test archives. Avoid symlinks. Provide a C11 compiler (`CC`) and a C++17 compiler (`CXX`), zlib and either Apple CommonCrypto or OpenSSL libcrypto. Check the list and bundle digests against a trusted copy of this guide. Use a writable temporary directory that permits execution. The [launcher](evaluate-ordinary) builds the [packet reader](ordinary-list.c) and the scalar evaluator once, then reads the two archives for each of ten models.

```sh
sh evaluate-ordinary "$test_images" "$test_labels" \
  617e250251450eb9fd041bfce08744941cb7f98e88d7d5ba43ec28d1daf25223 \
  1d20e0fa6483d7fde2987a9155c5c2e401ad034dc993866bbdb05f4fb9dc3276
```

Require a clean build and cleanup, exit zero and one header followed by all ten rows in order marked `match`. The program checks packet digests internally. The table reports counts and ties. A discrepancy can reflect rounding near a tie between scalar arithmetic and the native matrix implementation. Preserve the recorded counts and investigate. With a complete output, any mismatch takes precedence and gives exit 2. Exit 3 indicates declared failures with the rest matching. Setup errors can also return those codes. Matching counts alone cannot establish identical predictions, losses or training history. Code checks used generated inputs. This assembled replay has yet to be tested end to end.

## Ordinary 511 from training to evaluation

This example uses one ordinary 511 export. Its file header tag is `I137`. Keep the filename in the evaluation command. Omitting it selects the separate pack interface, which checks a different set of models.

Use a local Apple silicon Mac with Apple Clang, a recent Accelerate SDK, CommonCrypto and zlib. The [ordinary trainer](ordinary/ordinary.cpp) requires single-thread Accelerate. Leave `BACKEND` and `CXX` unset or set them to `accelerate` and `clang++`. The self-test checks 15 reference digests from an M1 with Apple Clang 21, including three generated updates and 17 predictions. Stop on a mismatch.

From `digits/`, use the original local training archives and a fresh directory. Set the seed before training. The example uses 123.

```sh
./train ordinary --self-test &&
  ./train ordinary --seed 123 \
    --images "./train-images-idx3-ubyte.gz" --labels "./train-labels-idx1-ubyte.gz" \
    --output "run ordinary"
```

Require exit zero. Save the printed receipt separately from the output directory. Check `run ordinary/receipt.txt` against that record for seed 123, shape 7,7,8,8,8, the fixed training recipe labelled `D-option-0`, 25,680 updates of 256, role `ordinary511-EMA`, format `I137` and 2,076 bytes. Keep the command, compiler, CPU and elapsed time with the receipt. An interrupted run has no usable export.

Paste the 64 lowercase hex digits after `sha256=` from your **separately saved training record**. Computing the expected hash from the file being checked would miss a substitution. Both commands below verify the same file against that trusted value.

```sh
printf 'Saved ordinary EMA SHA-256 > '
IFS= read -r ordinary_sha &&
  ./count --layers ordinary "run ordinary/ema.bin" "$ordinary_sha" &&
  I137_SHA256="$ordinary_sha" ./evaluate \
    "./t10k-images-idx3-ubyte.gz" "./t10k-labels-idx1-ubyte.gz" "run ordinary/ema.bin"
```

Use original, single-link test archives. The evaluator prints I137, hits out of 10,000, ties and the file digest. It uses one raw view per image and picks the lowest digit on a tie. “Role unverified” means the file itself cannot prove the seed or averaging history. Scalar FP32 evaluation can round differently from Accelerate near a tie.

Keep `I137_SHA256` local to that invocation. Without it the evaluator can accept another valid export. The direct 511 and ordinary files are both named `ema.bin` and have equal length. Keep separate receipts and hashes for D438 and I137.

### What the two 511 recipes match

For a pair, use the same seed and archives and prefix the direct 511 command with `BACKEND=accelerate CXX=clang++`. The [ordinary recipe](ordinary/recipe.hpp) shares the direct recipe’s 6,574,080 ordered draws, nine views, clipping, Adam cycle and terminal moving average. The [ordinary network](ordinary/model.hpp) retains the filter basis and derived biases. Widths, orientation sharing, initial weights and computation differ.

| Per 28 × 28 image | Direct D4 | Ordinary |
|---|---:|---:|
| Channels by stage | 24, 16, 16, 24, 24 | 7, 7, 8, 8, 8 |
| Forward multiply–accumulates (MACs), padded, nine class rows | 361,720 | 92,244 |
| Literal forward MACs | 361,744 | 92,244 |
| Literal forward plus backward dot-product MACs | 915,888 | 227,340 |

One MAC multiplies two values and adds the product to a sum. Both trainers include zero padding. Skipping padded products would remove 7,968 and 2,324 forward MACs respectively. All ten classes compete. Direct D4 loops over 24 weights for digit 9’s fixed zero score. Ordinary assigns zero directly, storing 757 of its 766 expanded positions. These counts omit generation and its reverse, pooling, activations, memory traffic and optimizer work. They predict neither speed nor accuracy.

## Check the additional QMNIST digits

This command uses the 26 designated classifiers in the bundle. Leave `I137_SHA256` unset. From `digits/`, supply your own two [QMNIST test archives](https://github.com/facebookresearch/qmnist/tree/94061367ec2e099ea18c553c75727ecf849ddb9b).

```sh
./evaluate --qmnist qmnist-test-images-idx3-ubyte.gz qmnist-test-labels-idx2-int.gz
```

The reader checks the compressed sizes, SHA-256 digests and upstream blob identities, then validates one gzip member per file. It expects 60,000 images of 28 × 28 unsigned bytes and 60,000 rows of eight signed big-endian 32-bit integers. Only column 0 supplies the label. It skips the 10,000 aligned images and uses positions 10,000 through 59,999 in order, with one raw view per image and FP32 division by 255. The lowest digit wins a tie. Last-bit differences between this scalar reader and native matrix kernels can change close decisions.

| Family | Required starts | Maximum errors per start out of 50,000 |
|---|---:|---:|
| Original 578 EMA | 0, 1, 2 | 500 |
| Original 499 EMA | 0, 1, 2 | 1,000 |
| Direct 511 EMA | D01–D10 | 500 |
| Raw 377 master | V01–V10 | 1,000 |

The reconstructed demonstration stays in the authenticated bundle and is excluded from prediction. Each family passes only when every required start finishes within its own limit. A missing start leaves that family incomplete. The report retains known misses and shows mean accuracy and the worst start among completed slots, with coverage. A mean cannot rescue a miss. Exit 0 means all four passed, 2 means a miss or incomplete coverage, and 1 indicates a refusal or error.

**Expect exit 2 for the recorded results.** The [four decisions](../results/confirmation/QMNIST.md) include two families that missed the 99% rule. Of those 13 starts, all finished and 12 fell below 99%. This descriptive check leaves the original MNIST comparisons unchanged. It cannot establish independence of writers or a matched advantage between methods.

## Portability and source

Direct 511 and raw 377 default to ordered scalar loops. On a Mac with a recent Accelerate SDK, prefix either training command with `BACKEND=accelerate CXX=clang++` for single-threaded Apple matrix products. Different reduction orders can change rounding and training trajectories. Short generated checks on macOS do not establish Linux compatibility, full training reproducibility or agreement with historical scores.

[Training launcher](train) · [Archive handling and export](train.cpp) · [Model](model.hpp) · [Training recipe](recipe.hpp)  
[Counting launcher](count) · [Counting rules](count.cpp) · [Evaluation launcher](evaluate) · [Evaluator](evaluate.cpp) · [Credits](CREDITS.md)
