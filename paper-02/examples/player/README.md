# Orchard · Follow one hit into the next decision

Run the fixed software test from this directory.

```sh
sh check-examples
```

The script checks the [source hashes](SHA256SUMS), builds [fixtures.cpp](fixtures.cpp) in a temporary directory, compares its trace with the [saved output](expected.txt) and removes the build. It uses a C++17 compiler with Clang or GCC built-ins (`CXX` defaults to `c++`), the system `zlib.h` header, `awk`, `mktemp` and either `sha256sum` or `shasum`. It runs offline with fixed test keys in split 4. No study files or command-line inputs are needed.

## Trace game five

Read the line beginning with `case`. Cue and tool numbers start at zero. On cue 9 the player tries tool 2 and gets a hit. What should it do on cue 16 one turn later?

| Grouping | Groups of cues 9 and 16 | Tool 2 score on cue 16 | Next choice |
|---|---|---:|---|
| Initial | 1 and 0 | −1 | Tool 3 misses |
| Learned from four earlier games | 0 and 0 | +3 | Tool 2 hits |

In [model.hpp](model.hpp), `Slot::write` adds one for a hit or subtracts one for a miss from the chosen tool’s local, group and total counts. `Slot::logits` computes four times the group count minus the total. After the hit, tool 2 scores **4 × 1 − 1 = 3** in the same group and **4 × 0 − 1 = −1** elsewhere. The other tools still score zero. `Slot::predict` first honors direct evidence at that cue. Tie order 23 favors tool 3 among the zero scores.

The `case` line uses the player’s own past choices. The separate `EX 4` example in [fork.hpp](fork.hpp) reaches the same choice change using random tools in the earlier games. The `old` line checks that after eight games and a reload, game one’s cue 0 still returns tool 3 with its original grouping.

The fixture checks 6,912 actions, 221,184 comparisons of all four scores against an ordinary table, 216 resumptions and 432 rejected changes to saved records. The two in-memory object sizes on the `header` line may vary by compiler. The 349-byte saved header and all behavioral lines must match. This single example illustrates the update rule. It cannot establish average performance or retention after eviction.
