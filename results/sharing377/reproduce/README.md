# Reproduce the ten-seed sharing comparison

This optional Apple M1 example fits 50 models from scratch, then evaluates the 50 final states. It covers the five 377-value arms in the [paired results](../README.md). The earlier three-seed exploratory experiment and the separate raw 377 classifier use different protocols.

## Run locally

Use a normal macOS terminal on Apple silicon with Xcode providing Apple Clang 21, Accelerate, CommonCrypto and zlib. Allow two low-priority CPU lanes and roughly an hour of total training CPU. Keep more than 1 GiB free on the scratch volume throughout the run. Timings on a shared machine can vary. The original two lanes took about 34 minutes of elapsed time, plus about 2½ minutes for evaluation. The native time meter and process priority checks require a terminal that permits them.

Supply your own exact gzip archives in one folder. [The expected SHA-256 values](inputs.sha256) bind the compressed bytes. Keep the originals intact.

- MNIST training files `train-images-idx3-ubyte.gz` and `train-labels-idx1-ubyte.gz`
- QMNIST files `qmnist-test-images-idx3-ubyte.gz` and `qmnist-test-labels-idx2-int.gz`

From the folder containing `by-start.tsv`, replace both absolute paths. The second path must be new, with an existing parent on your scratch volume.

```sh
nice -n 10 /bin/sh reproduce/run "/absolute/path/to/archives" "/absolute/path/to/new scratch"
```

Nothing downloads. The command checks the source and input manifests, creates a private scratch directory and builds there. It runs two lanes, one BLAS thread each, with the ten supplied seeds. It checks all terminal receipts, packet identities, batch streams and exit records before one evaluation. The scorer uses the additional QMNIST digits at zero-based indices 10,000 through 59,999 and the last 5,000 MNIST training images. There is no original MNIST test input. Keep scratch private because it includes local predictions and fitted weights.

## Read the result

Open `comparison.tsv` in scratch. Each row compares one checked local receipt with the same ID, seed and update count in the supplied table. The last three columns are local minus reported correct counts on QMNIST and validation, then process CPU seconds relative to the reported time. Exit 0 means both hit counts matched in every row. Exit 2 with a completed comparison and the hit-count difference message means at least one differed. A build or audit failure is an incomplete run. Preserve the partial directory. There is no resume or automatic retry.

`local.tsv` includes the counts, losses and timing. `local.txt` recomputes the paired tests. Matching counts cannot prove equal individual predictions or weights. Compiler and library changes can affect floating point results. No saved weights are needed or included.

On 28 December 2026 the author ran this command once on a shared Apple M1 with the original seeds and images. All 50 models matched the reported number of correct classifications on both the additional QMNIST digits and the MNIST validation set. This check was internal. Independent reproduction remains open.

## Method and credits

The study uses the project's ordinary and generated-weight training recipes and three fixed orientation tables. The numerical code, build, launch order and seed list are unchanged. The reader supplies local paths and a local build inventory. Each of the 50 terminal packets comprises seven 32-bit header words and 377 FP32 values, 1,536 bytes in all. The orientation table is selected by arm in the program. Training expands the weights. Ordinary and shared fits differ in width and initialization. Only the three shared arms hold both fixed. All use unaugmented batches of 64 and final weights.

MNIST is by Yann LeCun, Corinna Cortes and Christopher J. C. Burges. QMNIST is by Chhavi Yadav and Léon Bottou. Obtain those datasets separately under their respective terms. The study code and aggregate tables come from the original ten-seed comparison. The example adds only local orchestration and comparison.
