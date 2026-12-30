#!/usr/bin/env bash
set -euo pipefail
cd "$(dirname "$0")"
export OPENBLAS_NUM_THREADS=1
unset PYTHONOPTIMIZE
python verify.py
python tables.py
