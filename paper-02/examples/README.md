# Follow one correction

Open either page locally in a browser. Both work offline and include the arithmetic. The first changes how far an update travels. The second changes its direction.

| Try this | What to watch |
|---|---|
| [Change the scale](correction.html) | Choose a starting weight. Compare ½ with 2. The selected weight ends at **189/256** either way. The two neighboring changes, −1/4 and −1/64, trade places. At scale 1 the selected weight ends at 225/256. Separate row and column learning rates can reproduce the scale effect. |
| [Change the direction](direction.html) · [Print figure](direction.svg) | Switch coordinate maps. The center always moves by **18/306.055**. The left and right changes swap between −2/306.055 and +3/306.055. The total and squared size stay fixed. An ordinary kernel with the same coordinates and history gives the same answers. |
| [Trace the Orchard player](player/README.md) | A hit at cue 9 changes how the player treats cue 16. In [the saved trace](player/expected.txt), tool 2 scores −1 with the initial grouping and +3 with the learned one. Follow the local, group and total counts in [the update rule](player/model.hpp). |

The two coordinate maps are supplied. A demonstration cannot tell us whether a learner will discover either map. The [saved results](../results/README.md) compare learners across many games and show where sharing fails.

## Check the examples

From the paper folder containing `examples/`, run

```sh
sh check-examples
```

This checks both pages and the print figure, recomputes the scale and direction examples and runs the fixed player fixture. It uses a POSIX shell, `cksum`, `awk`, `mktemp`, `shasum` or `sha256sum`, installed zlib headers and a C++17 compiler with Clang or GCC built-ins. No browser is needed for these checks. They do not exercise browser controls or repeat an experiment.

For just the scale arithmetic use `sh check-examples` **inside this folder**. For just the player use `sh player/check-examples` here. Its in-memory object sizes can vary by compiler. The behavioral trace and saved 349-byte header must match.
