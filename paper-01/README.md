# Multidimensional Weight Generation

Give each connection an address so a small set of trained values can generate many weights, learn from their combined gradients and supply just the weights a reader requests.

[![Rook recommends d2–d4. At request 34 the 48-group cache fills the white pawn rows for a3. Four products give −21 for unit 1.](chess/demo.png)](#try-it)

Paper 1 of the Multi Dimension Matrix series.  
Corben Sorenson · `multidimensional-weight-generation` · [Read the paper](paper/paper.pdf) · [Results](results/README.md) · [Licences and citation](#licences-and-citation)

## Four results

1. **A small file rebuilds a larger network exactly.** In chess, 7,168 stored factors define 49,152 first-layer weights. For [each of six trained networks](results/chess/rook-conversions.tsv), a 14,740-byte file rebuilt the full 98,700-byte integer export, byte for byte.
2. **Which weights share matters.** At 377 trained values, pairing digit features by relative orientation produced 25.0% fewer errors than a fixed scrambled pairing and 19.7% fewer than a fixed cyclic pairing. It won [all ten paired starts](results/sharing377/README.md) against both controls on 50,000 previously examined QMNIST digits. Width, reuse and spatial transformations stayed fixed.
3. **The right factors beat more numbers.** At equal width, all three chess evaluators factored by piece, rank and file had lower [validation error](results/README.md#chess) than all three factored by piece and square. The latter used 2.67 times as many trained values.
4. **Caching trades memory for work.** In [six chess games](results/chess/rook-cost.md), caching 80 groups used 27.0% less charged work and 21.9% less CPU than a similarly sized sparse table. Against the packed table it saved 41.76% of retained bytes but used 3.34% more charged work and 12.27% more CPU. That missed our 3% work limit.

## Try it

[Open the live demos](https://corbensorenson.github.io/multidimensional-weight-generation/paper-01/) in a browser with WebAssembly. To run them offline, download and extract the repository, then open `index.html`. No server is needed.

- [Explore Rook](https://corbensorenson.github.io/multidimensional-weight-generation/paper-01/chess/rook.html). Follow a white pawn on a3 from its address to a weight. Change the cache and compare fills.
- [Draw a digit](https://corbensorenson.github.io/multidimensional-weight-generation/paper-01/digits/draw.html) and compare two sharing rules. The optional [QR image](digits/seed0.png) reloads a historical model.
- [Watch one outer value change](https://corbensorenson.github.io/multidimensional-weight-generation/paper-01/examples/hypercube.html) and see which of 27 inner weights change.

## Use it in your own model

Choose a relationship that should survive a transformation. Have related connections share a value. Scramble the assignment while keeping the count and reuse fixed. The [short guide](examples/README.md) and [optional PyTorch layer](examples/address_layer.py) demonstrate this with generated inputs and a gradient check.

## What can I reproduce?

Run both checks from the `paper-01` folder.

```sh
sh verify
sh check-examples
```

The first command checks saved tables with shell tools. The second compiles examples and verifies a 98,700-byte chess export. See [requirements and evidence](results/README.md#what-can-i-reproduce), [chess reader source](chess/source/README.md) and [digit instructions](digits/README.md). Supply your own datasets. [Report a reproduction](CONTRIBUTING.md).

## Limits

Nobody outside the project has reproduced these results. Training expanded the weights and sometimes took longer. The 511-value digit model [missed all three requirements](results/confirmation/README.md). Repeated starts on familiar images measure training variation. Chess search measurements cover one fitted network.

Corben Sorenson directed the work and takes responsibility for it. Claude and Codex helped implement experiments, analyze results, draft the paper and check claims.

## Licences and citation

Copyright 2026 Corben Sorenson. Each licence covers the indicated material. Citation tools may present the identifiers in [CITATION.cff](CITATION.cff) as alternatives.

| Original material | Licence |
|---|---|
| Code, scripts, checks and WebAssembly | [Apache 2.0](LICENSE) · [NOTICE](NOTICE) |
| Paper, figures, documentation, results and chess weights, including `chess/fr4c-q16.bin` | [CC BY 4.0](LICENSE-CC-BY-4.0) |
| Digit weights in `digits/weights.bin`, `digits/ordinary.bin`, the drawing page and `digits/seed0.png` | [CC BY-SA 4.0](LICENSE-CC-BY-SA-4.0) |

In HTML demos the terms apply separately to code, text and embedded weights. ShareAlike for digit weights is a precaution given conflicting MNIST licence descriptions. Datasets and third-party material have separate terms. See [notices](THIRD-PARTY-NOTICES.md) and [credits](CREDITS.md).

Please consider citing the paper. Scholarly citation is optional. Applicable attribution and notice requirements still apply.
