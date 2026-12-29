# Orchard replication source

**Can experience in one game change what a single hit teaches in the next?** The player learns how to group 32 cues. After 16 common choices, transferring just those 32 assignments improved probe accuracy on cues still untried in that game. An ordinary signed table implementing the same rule tied it. The improvement required structure in the games, and preserving old answers depended on recognizing and retaining the right game.

This folder gives the original source, preselection and text schedule. It includes no trajectories, model snapshots, scored blocks or launch service. See the [replication guide](GUIDE.md) for the design and the [field guide](FIELDS.md) for both reductions and all decisions.

## Safe offline build check

Use a clean copy on a 64-bit Unix-like host, a POSIX shell, awk, find, sed, sort, cmp, mktemp, shasum or sha256sum, C11 and C++17 compilers with Clang/GCC built-ins, system math and zlib headers and library. Use a writable external temporary directory. Compare the digest of `SHA256SUMS` with a separately trusted copy before checking its contents. The manifest covers every other file, including the driver.

```sh
shasum -a 256 SHA256SUMS
CC=clang CXX=clang++ sh verify-source
```

With GNU tools use `sha256sum SHA256SUMS` and `CC=gcc CXX=g++ sh verify-source`. Each compiler variable names one executable. No special build flags or dependency downloads are needed.

Expect `369 blocks, 8192 series, 8 starts`, `Source and roster verified`, compiler versions and `Six programs linked. No program executed.` The check refuses an incomplete, changed, misnamed or ambiguous source tree. It checks the exact roster and three excluded IDs. The default build goes in a disposable directory, removed on exit. To keep the six binaries, append `--keep` and the absolute path of a **new** directory outside this tree, with its parent already present. A failed retained build must be discarded.

This proves local integrity against the trusted source list, schedule shape and build compatibility. It establishes no score, timing, seed generation, equivalence or independent experimental replication. The complete build requires one million `clock()` ticks per CPU second. The two reductions have no player clock dependency. Build them separately as described in the field guide if needed.

## Which check answers which question?

| Question | Where to look |
|---|---|
| How does one hit change the next prediction? | The separate player example uses the same four headers and two included fragments. Its fixed example reaches cue 16 after cue 9. |
| Do the published numbers follow from the retained counters? | The separate Orchard saved-results reader checks selected columns and the 48 decisions. Its `roster.txt` has the same contents as `ROSTER` here. |
| How were the counters produced and checked? | This folder supplies the live player, map-only tests, controls, eligibility filter, two complete block readers and decision scripts. |

The historical run had 44 passes and four misses. The ordinary table tied the learned player on early catches in both populations, with and without the dispatch limit. The separate smaller-state comparison passed against a wide ensemble in the recorded formats. Neither storage minimality nor general immunity to forgetting follows. Keep the original record separate from any new observations.

## Portability notes

The roster writer now emits the separator, increments the block number and emits the number in separate statements. The player puts its N and G trace checks on separate lines. These two source edits retain the intended C++17 order and avoid GCC warnings treated as errors. The study sources otherwise retain their historical contents. The unchanged C++ reducer can produce a GNU indentation warning for two consecutive independent loops. The C reader links math explicitly for systems where it is separate. The new shell driver builds in a separate directory, names the roster writer `make-roster` and verifies the schedule without generating one. The player example supplies the optional fixture separately.
