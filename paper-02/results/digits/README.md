# Digit ladder · eight fixed sharing layouts

A line through eight layout means slopes downward by **1.215 error points per unit overlap**. Each pair at equal overlap has a descriptive interval containing zero. Layout and symmetry change together. A higher overlap can coincide with more errors even for the same exact symmetry group.

## Check offline

Run `sh check` from this directory. Add `--test` to challenge both the checksums and the reader with eight changes in a temporary copy. Use a POSIX shell, a C++17 compiler (`CXX` can name the compiler), standard shell tools including cmp, grep, mktemp and sed, and shasum or sha256sum. The check needs a writable temporary directory with executable files. No network or external study files are needed.

The script verifies SHA256SUMS, compiles the reader, and compares its text to [expected.txt](expected.txt). A changed input, reference or displayed result must fail. Keep the manifest from a trusted copy. A checksum alone cannot certify how the underlying observations were obtained.

## Read the comparisons

[Counts](counts.tsv) gives the number correct for each of eight layouts and five common starts. Each fit had 377 trained values and 8,192 batches of 64 from the first 55,000 MNIST training images. The last 5,000 training images formed a **previously examined validation set**. A missed prediction contributes 1/50 of a percentage point for that start. Repeating images across starts does not create 25,000 independent images. Credit the MNIST database to Yann LeCun, Corinna Cortes and Christopher J. C. Burges, with source handwriting from NIST. No images, fitted weights or official test results are included.

[Maps](maps.tsv) stores an 8 × 8 mixer as a 64-character row-major string of slot IDs. The digit for orientation r^i f^j is i + 4j for quarter rotation r and reflection f. Simultaneously left-multiply both orientations by each group action. Overlap is the fraction retaining their original slot among seven nonidentity actions × 64 cells. An exact action preserves every cell. The displayed list includes identity 0. Only the slot assignments were varied in this comparison.

The planned regression weights each layout equally, fits an intercept, and uses a two-sided 95% Student interval with six residual degrees of freedom. It passes when the entire interval is negative. The model assumes independent normal layout residuals with common variance. Shared starts and images limit that interpretation. The four descriptive pairs use the earlier minus later error at each shared start, sample SD divided by √5 and four degrees of freedom. The four [unadjusted 95% paired intervals](intervals.tsv) all include zero. They use the two-sided Student critical value for four degrees of freedom, without a multiple-comparison adjustment.

The symmetry comparison is retrospective. R squared is the squared Pearson correlation for each single predictor with an intercept. Count means the number of exact actions. L6 and L8 preserve the same actions, yet L8 makes 43 additional mistakes across the five starts (+0.172 points). The counts check the arithmetic conditional on these layouts and saved prediction totals. They cannot establish causation, reproduce training or verify individual image decisions.
