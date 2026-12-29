# A map helped calibration. Discounting old readings failed after service.

Run `sh verify` in this directory. It verifies the source, saved measurements and expected output, compiles a C++17 arithmetic reader in a temporary directory, recomputes the paired table and compares every printed field. It needs a POSIX shell, awk, mktemp, cmp, shasum or sha256sum and a C++17 compiler (`CXX` defaults to `c++`). Use a writable temporary directory that permits execution. No network, scientific software or hidden files are needed.

Expect 13,888 saved fields and 88 contrasts. The stationary lines give the error reduction from a learned angle map. The service lines show how a separate attempt to retire old evidence failed. The [complete table](comparisons.tsv) includes ties, both directions, the strongest counterexamples, exposure and CPU checkpoints and the protection tests. See [field definitions](SCHEMA.md).

| At equal exposure | Main · 128 | Shifted · 96 |
|---|---:|---:|
| Pooled minus through-fit error with zero prior | +0.002822 | +0.003149 |
| Mean reduction against unwarped coordinates, retrospective | 48.96% | 43.63% |
| Reduction against local offsets after service | −55.04% | −46.29% |
| Instruments helped after service | 7 | 13 |
| Worst-group upper rise, required ≤ 0.05 | 0.11395 | 0.20464 |

Positive reduction means lower error. The two populations and two studies stay separate. PZ itself had higher mean error than unwarped angles (0.004935 vs 0.004258 on main, 0.006004 vs 0.005215 on shifted). These are the earlier comparisons. The later separate-source regression study has its own reader, samples, selection and intervals.

## Verification boundary

The saved fields are exact text projections of sealed summaries from simulations. No instrument readings, learned parameters, prediction files or service trajectories are included. The reader can check pairing, eligibility, arithmetic and reproduced signs. It cannot establish the original choice of probes, recover a missing response, measure a clock, rerun training or verify the generator's behavior. The digest list detects changes relative to a trusted copy of this package. Keep the verification driver and its manifest pin independently trusted.
