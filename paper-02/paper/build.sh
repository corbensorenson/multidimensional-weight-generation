#!/bin/sh
set -eu
cd "$(dirname "$0")"
unset TYPST_FONT_PATHS
typst compile -j 1 --ignore-system-fonts --root . paper.typ paper.pdf
