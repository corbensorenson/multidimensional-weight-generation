# Build the four Rook readers offline

[Open Rook](https://corbensorenson.github.io/multidimensional-weight-generation/paper-01/chess/rook.html) · [See request 34](../demo.png) · [Check the integer table](../README.md) · [Third-party notices](../../THIRD-PARTY-NOTICES.md)

The page works on its own. To rebuild its four WebAssembly modules, use a local POSIX shell, `mktemp`, a C11 compiler, Node.js and Rust with the `wasm32-unknown-unknown` standard library already present. The build uses no package manager. From the `paper-01` folder, choose a fresh output name.

```sh
CC=clang sh chess/source/build.sh "Rook rebuilt.html"
cmp chess/rook.html "Rook rebuilt.html"
```

The reference build used Rust 1.90.0, Apple Clang 21 and Node 25.7 on Apple silicon. Other compilers or targets may give different bytes. The script prints sizes and SHA-256 digests. It takes the interface and 14 position commands from the supplied page as text and replaces the entire module array. It leaves the original page alone.

## Follow one request

The viewer opens at request 34 with **48 groups** selected. The search considers a white pawn on a3. Unit 1 rounds to **−21**. The board shows the move ultimately chosen, **d2–d4**. All four readers return +25 centipawns in 943 nodes with 1,912 requests.

| Reader | Model + reserved cache | Opening fills |
|---|---:|---:|
| Generate each time | 14,740 B | 1,912 |
| Keep 48 groups | 41,004 B | 45 |
| Keep 80 groups | 57,484 B | 45 |
| Full table | 98,700 B | 0 |

A fill generates four rows of 64 weights. The full table is ready before search. These sizes exclude temporary work, the move search, the trace, executable code and browser memory.

## What the code does

- [Build script](build.sh) checks the one fitted packet via [bundle.mjs](bundle.mjs), runs [expand.c](../expand.c) and checks the expanded bytes. The bundler packs each group of four signed displacements into a 64-bit word in base 65,536 and checks that digest too. Intermediate files are temporary.
- [Board](board.rs) and [search](search.rs) share move generation and iterative deepening. [Evaluation](nnue.rs) applies four rows to two views. [Generation](generate.rs) combines piece, rank and file factors and rounds once, with ties to even. [Cache](cache.rs) keeps groups together and gives a hit a second chance on eviction.
- [Bridge](lib.rs) exposes `addr`, `solve` and `trace` through linear memory. Each search starts in a fresh instance with a cold table. The page compares moves, scores, nodes and ordered requests across policies, then checks each cache decision.

The paper’s historical cost comparison used two native games with a depth-six target limit. This teaching build searches each supplied position independently to a nominal depth of four, with noise off, no clock cutoff and a trace of every request. The browser timer includes setup inside the call and trace collection. Its readings cannot reproduce the native charge per move.
