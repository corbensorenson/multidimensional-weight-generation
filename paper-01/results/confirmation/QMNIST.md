# How did the same classifiers do on further digits?

Every designated model classified the same 50,000 additional QMNIST digits, test positions 10,000–59,999 in zero-based order. The first 10,000 aligned digits were excluded. Each classifier used one unaltered view without adaptation or ensembling. A tie for the highest score went to the lowest digit.

| Trained values | Maximum errors per start | Within limit | Mean accuracy | Lowest accuracy | Decision |
|---|---:|---:|---:|---:|---|
| Historical 578 | 500 | 1/3 | 98.907333% | 98.832% | MISS |
| Historical 499 | 1,000 | 3/3 | 98.516667% | 98.502% | PASS |
| Direct 511 | 500 | 0/10 | 98.842800% | 98.682% | MISS |
| Raw 377 | 1,000 | 10/10 | 98.277200% | 98.136% | PASS |

Each family needed **every start** at or below its own error limit. That means at least 99% for 578 and 511, and 98% for 499 and 377. All 26 starts are present. The historical classifiers used their original 120-epoch moving averages, including the full 578 values for each of the three larger models. Direct 511 uses the final exponential average and Raw 377 the final unaveraged weights from [the main table](starts.tsv).

These four decisions leave the original MNIST results unchanged. The additional images do not establish unseen writers or equally matched training across model sizes.

See the [QMNIST extended test set](https://github.com/facebookresearch/qmnist/tree/94061367ec2e099ea18c553c75727ecf849ddb9b) for the data definition. We used the first class column of the labels and the original image order.

To check [each start](qmnist.tsv) and [the four summaries](qmnist-summary.tsv) alongside the main table, run both commands in this folder.

```sh
LC_ALL=C awk -f check.awk starts.tsv decisions.tsv
LC_ALL=C awk -f qmnist.awk starts.tsv qmnist.tsv qmnist-summary.tsv
```
