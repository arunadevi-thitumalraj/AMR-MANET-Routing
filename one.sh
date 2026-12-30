set -eo pipefail
export OPENBLAS_NUM_THREADS=1
python input.py "$1" | ./model "$1" >raw/g$1.csv
mv trace/new$1 trace/$1
./model "$1" small >raw/e$1.csv
