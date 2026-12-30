set -eo pipefail
export OPENBLAS_NUM_THREADS=1
python input.py "$1" | ./planner "$1" >raw/v$1.csv
