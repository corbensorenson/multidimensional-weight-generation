# Which bits belong together?

The [nine historical fits](bit-order.tsv) compare three ways to address a Kronecker product. Each row in the table is a freshly trained predictor. The first two columns identify a paired start and a layout. The three numeric columns give trainable values in the factors, validation loss in bits per byte and elapsed seconds from the start of fitting through validation, rounded to whole seconds.

## Count the whole model

The predictor concatenates eight 16-dimensional byte embeddings. Two hidden layers use GELU, and the final layer predicts one of 256 bytes. A connection multiplies one value from each of two matrices. The row and column indices each split into two parts. The first parts select an entry in A and the remaining bits select an entry in B.

| Layer | A | B | Trained factors | Inner matrix |
|---|---|---|---:|---:|
| First | 32 × 16 | 16 × 8 | 640 | 65,536 |
| Second | 32 × 32 | 16 × 16 | 1,280 | 262,144 |
| Output | 16 × 32 | 16 × 16 | 768 | 131,072 |
| Total | | | 2,688 | 458,752 |

The 4,096 embedding entries and 1,280 biases bring each predictor to **8,064 trained scalars**. These counts omit the discrete layouts and program. They establish neither storage savings nor the number of independent functions.

## Compare address rules

- **Fixed** gives the most significant bits to A. In the first layer the row bits assigned to A are 8, 7, 6, 5 and 4, where bit 0 is the least significant.
- **Random** independently permutes the row and column bits per layer, then takes the same number from each ordering. There is one random arrangement per matrix per start.
- **Chosen** uses the training portion to fit a dense predictor with 464,128 parameters for 200 batches of 256 per seed. For each matrix, group all A indices on one axis and all B indices on the other. The ratio of the leading squared singular value to the sum of all squared entries measures how much of the matrix one product can capture. Starting from fixed order, try swapping bits across the split. Accept improvements larger than 1e−9 and stop after a pass without improvement or four passes. In the first layer at seed 0, A gets row bits 3, 0, 1, 7 and 6.

Each final fit starts fresh at the same seed within a block. The historical training code specifies the same 1,500 batches of 256 sampled contexts per block, Adam and a one-cycle schedule with peak rate 0.003. Training samples came from the first 8,000,000 bytes of enwik8. The context starts at offset 90,000,000. The 60,000 ordered validation targets occupy zero-based offsets 90,000,008 through 90,060,007. The recorded averages have four decimal places. Timings exclude the dense probe and layout search. No per-draw trace or complete search bill is available in the summaries.

## Read the difference

Averaging paired differences gives 0.11937 bits per byte saved by chosen over fixed. Random grouping alone saves 0.09670, about 81% of that difference. The remaining gains of chosen over random are +0.0257, −0.0016 and +0.0439. These are three comparisons on a shared development slice. One random layout per start cannot establish performance against a tuned random search. The recurrent models in [the separate width comparison](text.md) have different architectures, corpora and metrics of cost.
