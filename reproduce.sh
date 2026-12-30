#!/usr/bin/env bash
set -euo pipefail
export OPENBLAS_NUM_THREADS=1
mkdir -p trace runs short geo raw vtrace vs vl al as was wal ls3 ll3 ws3 wl3 fs fl finalS finalL
bash build.sh
ln -sf wifi radio
ln -sf wifi final_test

for src in export menu planner; do g++ -std=c++20 -O3 "$src.cpp" -o "$src"; done
./export > cases.txt
python validate.py
seq 30 | xargs -P 5 -n1 bash one.sh
seq 30 | xargs -P 5 -n1 bash vone.sh
seq 30 | xargs -P 3 -n1 bash -c './menu "$1" >raw/m$1.csv' _
python geo.py
bash short.sh AODV DSDV DSR OLSR Disjoint Geo Predict Preempt
bash replay.sh
bash wireless.sh
bash ack.sh
bash final.sh
bash lean.sh
python audit.py
python merge.py
python tables.py
python verify.py --causal
