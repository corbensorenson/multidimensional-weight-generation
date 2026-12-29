set -eu
export LC_ALL=C
clang++ -std=c++17 -O3 -mcpu=apple-m1 -fno-fast-math -ffp-contract=off -Wall -Wextra -Werror "$1.cpp" -framework Accelerate -lz -o "$1"
