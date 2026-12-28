set -euC
umask 077
ulimit -c 0
export LC_ALL=C VECLIB_MAXIMUM_THREADS=1 OMP_NUM_THREADS=1 OPENBLAS_NUM_THREADS=1
: "${TRAIN_ROOT:?missing archive folder}"
test "$(df -k . | awk 'END{print $4}')" -gt 1048576
