# Explore a chess network’s weights

[Open Rook](https://corbensorenson.github.io/multidimensional-weight-generation/paper-01/chess/rook.html) · [View the opening diagram](../paper/opening.svg) · [Rebuild the integer table](#rebuild-a-chess-networks-integer-weights) · [Build all four readers offline](source/README.md)

## Step through the search

Open Rook locally in a WebAssembly browser. The viewer opens at request 34 of the opening search, with the white pawn on a3 and unit 1 selected. Read across each of the four triples, multiply, add, divide by 2³⁴ and round once. The weight is **−21**. The search considers this move before choosing d2–d4.

Compare no cache, 48 groups, 80 groups and full lookup. Watch which rows stay lit between requests. Each fill produces 256 weights. Both partial caches need 45 fills in this opening. The full table begins precomputed. The displayed byte counts cover the model and reserved cache. Search state, executable code and the browser need additional memory. The page times an instrumented search, separate from the historical depth-six measurements below.

**Source and fitted data.** The explorer and figure use Corben Sorenson’s Multi Dimension Matrix chess work. The explorer contains four WebAssembly builds of the Rook readers, fitted four-term piece, rank and file weights (`fr4c`) in factored and expanded forms, and a separate copy of the factors for inspection. The page runs locally without a server or dataset. The figure shows one recorded opening from this engine. See the [project credits](../CREDITS.md) for feature background.

## Rebuild a chess network’s integer weights

This example uses penalized seed 0, the only packet supplied and the one used in the search measurements. [All six historical exports](../results/chess/rook-conversions.tsv) were recovered exactly. The shift-32 case used a separate generation format and lacks a proof of safe signed 16-bit position sums. See the [conversion notes](../results/README.md#chess).

Run `sh check.sh` in a clean copy of this folder with a C11 compiler and `shasum`. Set `CC=clang` or `CC=gcc-15` to choose one. The script verifies the supplied packet, builds `expand`, creates `weights.bin` and checks the full 98,700-byte output. Neither a chess engine nor a download is needed. Use an empty destination for a repeat. The program refuses existing output files.

**What changes.** The first layer has 768 features × 64 units. The packet stores 7,168 signed 16-bit values in three lists. Each term selects one entry by piece type and colour, one by rank and one by file. For a given unit, add four products of three entries, then divide the sum by 2³⁴ and round once to nearest, breaking ties toward the even integer. For example, feature 92 and unit 7 give −302,926,817,860 before division and −18 afterwards.

| Stored bytes | Expanded | Factored |
|---|---:|---:|
| Header, including checksum where present | 8 | 16 |
| First layer or lists | 98,304 | 14,336 |
| Biases and output layer | 388 | 388 |
| **Total** | **98,700** | **14,740** |

The 193 ordinary entries are 64 hidden biases, 128 output weights and a 32-bit output bias. They pass through unchanged. The factored packet saves 85.07% of the model bytes for this specific fitted export. Expanding it writes the large file back out. In a separate historical depth-six comparison, generating weights on demand without caching cost 4.65 times the charged work per move of reading the packed table. This example only rebuilds integers. It measures neither speed nor playing strength.

**Verify independently.** The factor file (format identifier `SQ13`) uses little-endian fields and CRC-32 over bytes 0–11 and 16 through the end. This example accepts only its shift-34 profile. SHA-256 of the complete input is `d38ad5a6f5b334926d51bba45f7d10696a20c9af07eadaf00579fe35656b8f7a`. The original export begins with the format identifier `CUBN` and little-endian width 64. SHA-256 of that complete file is `78496e724a052f54ebec0c2ac93e949ebdb60717a6491cd7211497d3cb78cc9d`. The 98,304-byte layer by itself has digest `74831cb67ef95552c45d17353efb6786e3e99a576b471aa631451bf9c58e8f64`. Compare these digests to a separately trusted copy. CRC checks alone cannot identify the model.
