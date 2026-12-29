# Rook · which one-tick edits survive?

The guarded search added **1,698 reachable requests** while retaining all 6,353 original requests. Only **2,990 of the original instructions** still worked. A different replacement can achieve the same output change.

## Check offline

Run `sh check` from this directory. Add `--test` to challenge both the checksums and the reader with eight changes in a temporary copy. Use a POSIX shell, a C++17 compiler (`CXX` can name the compiler), standard shell tools including cmp, grep, mktemp and sed, and shasum or sha256sum. The check needs a writable temporary directory with executable files. No network or external study files are needed.

The script verifies SHA256SUMS, compiles the reader, and compares its text to [expected.txt](expected.txt). A changed input, reference or displayed result must fail. Keep the manifest from a trusted copy. A checksum alone cannot certify how the underlying observations were obtained.

## Read the comparisons

This is one fixed integer layer (fr4c) from a project self-play model. Every request starts from the corresponding untouched parent. Change one of 49,152 generated weights by +1 or −1, change no other output and replace one stored factor. That gives 98,304 signed requests. The signs refer to the generated change. A literal instruction uses the original stored index and absolute replacement value selected for the old request.

[Requests](requests.tsv) combines two searches using the same original layer. Reachable equals negative plus positive and must equal original plus added minus lost. The free midpoint and greedy rows can lose old requests. Their literal outcomes were unreported. The guarded study includes the original, midpoint, best feasible random, coverage search (preserve) and literal guard. For these, every original write is classified as exact, no effect, wrong single change or collateral change.

The coverage search gained 4.41% over the stronger simple guard, short of 5%. The literal guard protected every old instruction but missed 10% growth over the original. [Parent records](parents.tsv) bind the five guarded-study sizes and common recorded expansion digest. Each stored parent had 16 header bytes, 7,168 two-byte factors and 388 tail bytes. It expanded to 98,700 bytes including 49,152 two-byte weights.

[Exception counts](exception.tsv) belong to a different rule. A verified base and writable expansion allow one extra record with a two-byte index, one sign/tag byte and four CRC bytes. Reported checks covered all requests and sign corruptions. The combined 14,747 bytes are arithmetic for base plus record, excluding decoder, writable storage and commit handling. This exceeds the fixed-size limit. Restore or regenerate before a different request.

This check reconciles counts and reported digests. It cannot re-create changed parents, check each replacement, verify decoded bytes or certify a decoder. No weights, network code or chess positions are needed. No conclusion about playing strength follows.
