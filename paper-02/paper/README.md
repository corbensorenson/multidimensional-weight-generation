# How far should one observation travel?

**Corben Sorenson · Multi Dimension Matrix · Paper 2 · Version 1.0.0**

[Read the paper](paper.pdf) · [Edit the source](paper.typ) · [Orchard decisions](decisions.md) · [Series materials](https://github.com/corbensorenson/multidimensional-weight-generation/tree/main/paper-02)

The orchard player starts a new game with no tool scores. Only its grouping of cues carries into the new predictor. After the same 16 choices it picked better tools for untried cues than a player grouping by marking. An ordinary table using the learned grouping tied exactly. See pp. 1–2 for the comparison and p. 4 for all 48 decisions.

| Pages | What to check |
|---|---|
| 1–2 | Separate matched histories from live choices, identification from retention, and the group count supplied from the membership learned. |
| 3 and 5 | Follow [one gradient step](figures/product.svg). Compare a change of rate with breaking a tie. |
| 4 | Read the two populations separately. Compare the recorded file sizes with the alternatives that would regenerate scores. |
| 6 | Contrast the same delivery planner with and without borrowing, then compare it with ordinary counts and check the cost limit. |
| 7 | Distinguish the limited tuning grid and matched-fold reversal from two retrospective checks and the failure after service. |
| 8 | Compare [requests and literal instructions](figures/rook.svg). The digit table uses unadjusted 95% paired intervals (four degrees of freedom) on reused validation images. |
| 9 | See prior work, [bibliographic records](related-work.bib) and tool disclosures. |

## Rebuild offline

Use Typst 0.14.2 and a writable copy of this folder. Run the following command here.

```sh
sh build.sh
```

The script replaces `paper.pdf`. It uses a single worker and the fonts bundled with Typst. The equivalent command in a shell with `TYPST_FONT_PATHS` unset is

```sh
typst compile -j 1 --ignore-system-fonts --root . paper.typ paper.pdf
```

Keep both SVG files in `figures/` and `decisions.md` beside the source. The bibliography mirrors the seven principal readings on page 9. Citations and method links are written directly in the manuscript. The build uses no packages, network, datasets or fitted weights. It typesets the reported results. It does not repeat the studies. Byte identity was checked locally with the same Typst build.

Original text, results, figures and guide © Corben Sorenson, CC BY 4.0. Original build code is under Apache 2.0. Referenced works and embedded font subsets retain their respective terms.
