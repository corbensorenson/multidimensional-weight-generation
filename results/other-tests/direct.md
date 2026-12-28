# Reading a classifier without building its matrix

One mixed model per task used 28 terms selected from eleven spatial families. Signed permutations were one option. These measurements cannot isolate their contribution.

The direct head transforms 32 channels, takes 28 spatial dot products and combines them into ten scores. It retains no entries of the 10 × 2,048 classifier matrix. Its 25,918 input bytes include the entire 574-byte packet and a 25,344-byte fixed table. The materialized head holds the FP32 matrix and ten biases. Process peak memory is separate.

[Timings](direct.tsv) cover only the classifier on precomputed features. Each of six alternating runs per path timed 4,096 calls after 16 warmups, repeating 512 tuning inputs eight times. CPU and wall columns are median per-call microseconds. On the first 512 calls, each path agreed with the same reference on every top class. This checks numerical agreement, not predictive accuracy.

A separate diagnostic reconstructed all 20,480 weights individually. Each lookup examined 28 terms, reading an amplitude only for a nonzero spatial multiplier. These counts exclude address, table and scale reads. NA means no corresponding scalar measurement. The direct classifier never ran this scalar loop.
