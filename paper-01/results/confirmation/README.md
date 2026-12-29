# Did the two MNIST recipes meet their targets?

| Recipe | Correct / 100,000 | Mean accuracy | 95% interval across starts | Lowest | Decision |
|---|---:|---:|---:|---:|---|
| Direct 511 | 99,056 | 99.056% | 98.969879% to 99.142121% | 98.89% (D06) | MISS |
| Raw 377 | 98,511 | 98.511% | 98.447422% to 98.574578% | 98.39% (V02, V10) | PASS |

Direct 511 fell 44 correct decisions short of 99,100. Six starts reached 9,900 hits, short of the required nine. Its lower endpoint had to exceed 99.00% strictly. Raw 377 required at least 9,830 hits on **every** start. Its two lowest starts each cleared that floor by nine. Its interval is descriptive.

The recipes had different targets. All ten starts per recipe used the same 10,000 previously exposed test images. The intervals measure variation across starts, using the mean ± 2.2621571628540993 times the sample standard deviation divided by √10, with nine degrees of freedom. Decisions use unrounded values.

[Plot and text equivalent](caption.md) · [Paired 511 comparison](ORDINARY.md) · [Further digits](QMNIST.md) · [Data guide](../README.md)

Run `LC_ALL=C awk -f check.awk starts.tsv decisions.tsv` here to check [all starts](starts.tsv) and [both decisions](decisions.tsv) offline. Each row preserves the seed, training counts, final weight choice, hits, errors, accuracy, loss in nats, training process CPU seconds and wall seconds. Lowest marks every tied minimum. The sums of wall times count each fit separately, so overlapping work can count twice.
