# Multi Dimension Matrix

A series by Corben Sorenson on how the arrangement of a neural network’s weights affects what it stores, how it learns and what it can compute on demand.

## Papers

<a name="multidimensional-weight-generation"></a>
### Paper 1 · [Multidimensional Weight Generation](paper-01/README.md)

How can a small set of trained values generate a much larger table of weights? See how sharing affects digit recognition and how a chess engine trades memory for computation.

[Read the PDF](paper-01/paper/paper.pdf) · [Examples](paper-01/examples/README.md) · [Results and checks](paper-01/results/README.md) · [Code and guide](paper-01/)

<a name="four-results"></a><a name="use-it-in-your-own-model"></a><a name="limits"></a>
[Four results](paper-01/README.md#four-results) · [Use it in your own model](paper-01/README.md#use-it-in-your-own-model) · [Limits](paper-01/README.md#limits)

### Paper 2 · [How far should one observation travel?](paper-02/README.md)

Two players see the same 16 choices and outcomes. What can a grouping learned in earlier games tell them about cues they have yet to try?

[Read the PDF](paper-02/paper/paper.pdf) · [Examples](paper-02/examples/README.md) · [Results and checks](paper-02/results/README.md) · [Code and guide](paper-02/)

## Try it

Open [the live gallery](https://corbensorenson.github.io/multidimensional-weight-generation/) or open `index.html` in an extracted copy to explore the papers offline.

[![Rook recommends d2–d4. Inspect how the chess reader computes a weight.](paper-01/chess/demo.png)](https://corbensorenson.github.io/multidimensional-weight-generation/paper-01/chess/rook.html)

[Explore Rook](https://corbensorenson.github.io/multidimensional-weight-generation/paper-01/chess/rook.html) · [Draw a digit](https://corbensorenson.github.io/multidimensional-weight-generation/paper-01/digits/draw.html) · [Explore the hypercube](https://corbensorenson.github.io/multidimensional-weight-generation/paper-01/examples/hypercube.html)

## What can I reproduce?

Run `sh verify` for the saved results or `sh check-examples` for the examples. To check one paper, use `sh verify paper-01` or run either command inside that paper’s folder. Each guide lists its dependencies, scope and reproduction costs. These commands run locally and do not train models.

## Licences and citation

See each paper’s README for citation and file-level terms. Paper 1 uses [Apache 2.0](LICENSE) for original code, [CC BY 4.0](LICENSE-CC-BY-4.0) for the manuscript, documentation, results and chess weights, and [CC BY-SA 4.0](LICENSE-CC-BY-SA-4.0) for fitted digit weights. [Third-party terms](paper-01/THIRD-PARTY-NOTICES.md) apply separately. Please consider citing the paper you use.

Paper 2 covers original code under [Apache 2.0](paper-02/LICENSE) and original text, figures and results under [CC BY 4.0](paper-02/LICENSE-CC-BY-4.0). See [credits](paper-02/CREDITS.md) and [third-party terms](paper-02/THIRD-PARTY-NOTICES.md).

[Report a reproduction](CONTRIBUTING.md) · [Add a paper](tools/README.md)
