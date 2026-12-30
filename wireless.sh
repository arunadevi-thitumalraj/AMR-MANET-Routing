set -eo pipefail
for i in {1..30}; do
 for m in GuidedVector FloodOnly ForecastReplay; do
  for t in UDP TCP; do echo "$i $m $t"; done
 done
done | xargs -P 5 -n3 bash -c '
set -e
./radio "$@" short > "vs/$2-$3-$1.csv"
./radio "$@" > "vl/$2-$3-$1.csv"
' _
