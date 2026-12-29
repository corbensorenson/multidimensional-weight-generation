# Training source credits

- Corben Sorenson’s *Multidimensional Weight Generation* supplies the direct square-symmetry network, tied bias and filter generation, backward reductions, optimizer, archive checks, keyed affine renderer and fixed training schedules. The paired teaching example supplies the alternative orientation lookups. The physical rule follows group convolution as described by Taco Cohen and Max Welling.
- Yann LeCun, Corinna Cortes and Christopher J. C. Burges provided MNIST. The user supplies the original training archives separately.
- Initialization and epoch shuffling use George Marsaglia’s xorshift32, described in [Xorshift RNGs](https://www.jstatsoft.org/article/view/v008i14). The replacement sampler and affine views use the increment, shifts and mixing constants from Sebastiano Vigna’s [2015 SplitMix64 reference](https://prng.di.unimi.it/splitmix.c).
- The host supplies a C++17 compiler and library, zlib, a shell and system utilities. SHA-256 uses Apple CommonCrypto or the OpenSSL Project’s libcrypto. The optional macOS matrix implementation uses Apple Accelerate. Users supply all datasets. The separate reader bundle contains fitted weights.

The trainer originated under the earlier title *Train the Outer Values, Generate the Inner Weights*. See [tool credits](../CREDITS.md) for the random number source history, the counter design, the evaluator and the trained drawing models.
