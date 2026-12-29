# How far should one observation travel?

**Paper 2 of the Multi Dimension Matrix series** · Corben Sorenson · Version 1.0.0

[Read the paper](paper/paper.pdf) · [Explore one hit](index.html) · [Run the examples](examples/README.md) · [Check the evidence](results/README.md)

In a simulated orchard, a player chooses a tool for each cue and learns whether it worked. Suppose tool 2 just worked on cue 9. Should that change the player's next choice on cue 16? In the [worked example](examples/player/README.md) a single hit lowers the score of tool 2 on cue 16 under one grouping and raises it under another. Both players started the game with identical scores.

## What transfers into a new game?

We carried only a learned grouping into a blank player. Both players saw the same 16 choices and hit-or-miss outcomes. We then checked their predictions on cues still untried in that game. Earlier games could have shown those cues.

| Accuracy on untried cues | Main population | Different grouping law |
|---|---:|---:|
| Initial grouping | 26.53% | 26.33% |
| Learned grouping | 77.30% | 63.09% |
| Ordinary table with the same grouping and update | 77.30% | 63.09% |

The player learned **which cues should share evidence**. We supplied the number and sizes of groups. The ordinary table matched it exactly. A simpler pairwise player did better in live play when the assumed group count was wrong. We did not include it in the matched comparison. Keeping old answers also depended on recognizing earlier games and retaining their saved states. The [Orchard checks](results/orchard/README.md) cover the registered comparisons, including four missed decisions.

Two interactive examples show how the update works. [Rescale a product](examples/correction.html) and watch its next prediction change. Then [switch between two supplied coordinate maps](examples/direction.html) to see how the same correction can move a neighbouring prediction in opposite directions. The [diagram](examples/direction.svg) uses the same hand-chosen coordinates.

## Check this copy

Use a POSIX shell, a C++17 compiler with Clang or GCC built-ins, system zlib headers, gzip, awk, cmp, cksum, mktemp, and shasum or sha256sum. Use a temporary directory that allows execution. From this folder run

~~~sh
sh verify
sh check-examples
~~~

The commands work offline. They check arithmetic on saved observations and run fixed software examples. They do not train a player or recreate an experiment's timing. See [the evidence guide](results/README.md) for what each check can establish. The [Orchard methods](results/methods/orchard/README.md) and [calibration methods](results/methods/calibration/README.md) include research code with additional build and platform requirements.

To check the [paper build](paper/README.md) without changing the distributed PDF, use Typst 0.14.2 from this folder.

~~~sh
(cd paper && unset TYPST_FONT_PATHS && typst compile -j 1 --ignore-system-fonts --root . paper.typ rebuilt.pdf && cmp paper.pdf rebuilt.pdf)
~~~

## Where the idea helps and where it fails

- [Delivery](results/delivery/README.md) used a supplied family of relations. Borrowing helped a weak player. With the same stronger planner, guarded ordinary counts did better on average. Under both CPU limits, borrowing reduced full lamp delivery.
- [Instrument calibration](results/calibration/README.md) improved by 9.48% and 9.75% against separate heads tuned over the same limited grid. The rival chose the largest penalty while its error was still falling. A wider grid could shrink or erase the gain. Fitted readings taught the better map on matched folds. In a [retrospective check](results/calibration/retrospective.tsv) that fitted recipe also beat the headline recipe by 16.16% and 7.02%. The supplied physics beat the headline recipe (arm 4) in both populations. It beat the fitted recipe (arm 6) on main, with no clear difference on shift. The [service test](results/instruments/README.md) shows the cost of dropping old readings.
- [Rook](results/rook/README.md) illustrates the difference between changing how a model is stored and changing which edits preserve the other weights.
- [Digit recognition](results/digits/README.md) used familiar validation images. Overlap with the chosen layout and the number of preserved symmetries varied together.

## Credit and terms

Please consider citing Corben Sorenson, *How far should one observation travel?*, Multi Dimension Matrix, Paper 2, version 1.0.0, December 2026. [Citation metadata](CITATION.cff) and [credits](CREDITS.md) accompany the paper.

| Material | Terms |
|---|---|
| Original source, scripts, checks and code in the interactive examples | [Apache License 2.0](LICENSE) |
| Original manuscript, figures, documentation, explanatory text and result tables | [CC BY 4.0](LICENSE-CC-BY-4.0) |
| Third-party material | [Separate terms and notices](THIRD-PARTY-NOTICES.md) |

No new fitted weights accompany this paper. See the [series repository](https://github.com/corbensorenson/multidimensional-weight-generation) for Paper 1 and the complete collection.
