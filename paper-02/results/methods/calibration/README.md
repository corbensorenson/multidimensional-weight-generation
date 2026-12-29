# Learning coordinates for a new instrument

Two rotating discs turn a pair of angles into a noisy reading. A learner can use previous instruments to adjust the angles before fitting a small regression to the next instrument. **Which readings should teach it that adjustment?**

This source package covers the six calibration arms, from synthetic observations to checked intervals. It contains no observations, fitted parameters or executables. The [protocol](PROTOCOL.md) explains what is fixed. The [reproduction guide](REPRODUCE.md) separates a fresh experiment from checking an existing table.

The protocol groups eight output codes into six study arms. The paper and the evidence guide use these codes as arm numbers. Codes 6 and 7 are the fitted and held versions of the sixth arm. Code 8 is the supplied physics reference.

## What the original comparison established

Each row compares methods on the same 256 fresh instruments per population. Trained maps use 360 updates. The supplied physical model has no source training. Positive means less error for the first method. Brackets give 97.5% paired intervals, separately for each population.

| Mean reduction in noisy error | Original conditions | Changed cam and coverage |
|---|---:|---:|
| Withheld recipe vs separate heads tuned over the same limited grid | 9.48% [8.47, 10.50] | 9.75% [8.54, 10.96] |
| Held readings vs fitted readings on matched folds | −4.23% [−5.75, −2.72] | −3.22% [−5.19, −1.25] |
| Withheld recipe vs supplied physical map | −33.50% [−36.84, −30.15] | −12.88% [−16.94, −8.83] |

**The recipe cleared its five-point margin within the tested grid.** At the chosen learning rate of 0.002, the separate heads’ development errors fell from 0.00295 to 0.00270 to 0.00232 with increasing penalty. The separate heads chose the [largest penalty](../../calibration/grid.tsv) and the withheld recipe the smallest. A larger penalty for the separate heads could shrink or erase the observed gain. The recipes also differed in which readings fit each regression. Both learned directly from some of the same answers.

**Fitted readings taught the better map on matched folds.** Arms 6 and 7 shared a jointly tuned setting. Each update averaged gradients from three fits. In [comparisons added after seeing the results](../../calibration/retrospective.tsv), arm 6 reduced error against the primary held recipe by 16.16% [14.41, 17.91] and 7.02% [4.49, 9.55]. Arm 4 made one fit per update. Equal updates therefore permit unequal work. The physical model reduced error against arm 6 by 7.34% [5.50, 9.18] on main, with no clear difference on shift (−1.94% [−4.73, 0.84]). The [calculation guide](../../calibration/README.md) explains the paired estimates and their limits. These results concern synthetic calibration with a fresh target fit each time.

## Safe offline checks

Start inside a fresh, writable copy of these files on macOS. Compare the digest of `SHA256SUMS` to an independently supplied pin. The manifest covers the other files. Keep assertions enabled because they perform some solves and input operations.

```sh
set -eu
test ! -e build
shasum -a 256 SHA256SUMS
shasum -a 256 -c SHA256SUMS
clang++ --version
make -j1 all
```

Stop here for a build check. **Even the program named `check` generates a synthetic instrument.** There is no run target. All later steps need separate authorization and an empty workspace.

The reference build uses Apple Clang 21.0.0 on arm64 Darwin 25.6.0, C++17, libc++, system math and GNU Make 3.81. All five targets use `-O3 -fno-fast-math -ffp-contract=off -Wall -Wextra`. Only `score` adds `-DACCELERATE_NEW_LAPACK -framework Accelerate` for `dgesvd_` with 32-bit integers. The original Clang warning in `audit.cpp` concerns a short-circuited input read. If either read fails, `demand` throws before the row identifier is used.

## Source map and portability

* `check.cpp`, `train.cpp`, `score.cpp` and `audit.cpp` include `io.hpp` → `loss.hpp` → `state.hpp` → `learn.hpp` → `rotary.hpp`. These supply packet and query layout, objectives and guards, target memory, learned coordinates and the rotating-disc generator respectively.
* `reduce.cpp` reads completed assessment text tables. It needs no generator, Apple library or process timer. It can be built separately with `make -j1 build/reduce`. It assumes validated tables and cannot establish provenance.
* The other four use Darwin's `clock_gettime_nsec_np(CLOCK_PROCESS_CPUTIME_ID)`, priority checks, `statvfs` and byte-valued `ru_maxrss`. Packets use native layout. A different platform would need qualification of clocks, memory units, binary layout, numerical libraries and the SVD interface. Equal CPU checkpoints vary even on the same host. Seeds alone cannot specify them.

All five translation units and all five headers are byte-identical to the original pre-fit sources. The only additions are this guide, the two linked notes, a build-only Makefile and the manifest. The Makefile places the five original compile commands in one serial build and directs their outputs to `build/`. Site-specific launch, accounting and sealing scripts required private paths and prior records. Their responsibilities are explicit in the reproduction guide. A successful build alone confers no execution authority or numerical validation.
