# Inspect the study methods

The [saved results](../README.md) can be checked without building either study. These sources let you inspect how the experiments generated examples, learned a rule and compared the alternatives.

| Study | Start here | Trace the comparison |
|---|---|---|
| Orchard | [Source guide](orchard/README.md) · [Procedure](orchard/GUIDE.md) | [Field definitions](orchard/FIELDS.md) explain how observations become decision rows. The saved reader retains selected counts, insufficient to feed the full reducers. |
| Calibration | [Source guide](calibration/README.md) · [Protocol](calibration/PROTOCOL.md) | [Reproduction guide](calibration/REPRODUCE.md) distinguishes a new experiment from inspecting the saved 8,192 scores. The held-reading and matched comparisons use separate controls. |

## Optional compile-only checks

Start in this folder in a fresh, writable copy. Keep the two source trees separate, preserve letter case and use a trusted absolute temporary directory outside the copy. Keep assertions enabled. Check the parent inventory with the paper’s `sh verify` first. Neither command below runs the programs it builds.

**Orchard** needs a 64-bit Unix-like system, C11 and C++17 compilers, system math, zlib headers and library, and a process clock with a million ticks per second. The driver verifies the roster and links six programs in a temporary folder.

```sh
(cd orchard && CC=clang CXX=clang++ sh verify-source)
```

**Calibration** needs macOS, Apple Clang, Make and Accelerate. This builds five programs in a new `build/` folder. Start from another clean copy for another build. Keep this folder separate from Orchard’s uppercase `ROSTER`, especially on case-insensitive disks.

```sh
(cd calibration && test ! -e build && test ! -L build && shasum -a 256 -c SHA256SUMS && make -j1 all)
```

## Where reproduction starts

A full study would need its own empty output directories, locked choices, record of inputs, budget supervision and independent checks. The historical runs used about 8,668 and 296 CPU seconds respectively on an Apple M1 before administrative allowances. Host clocks and native packet layouts limit portability. A successful build cannot reproduce a timing decision or demonstrate that development choices preceded assessment.

The [fixed player](../../examples/player/README.md) uses the same four Orchard headers and two included fragments. Its test covers one deterministic fixture. [Orchard’s roster](../orchard/roster.txt) and [calibration’s reducer](../calibration/reduce.cpp) are copied so each reader works on its own. The [independent arithmetic pass](../calibration/review.awk) checks calibration without relying on the reducer’s calculation.
