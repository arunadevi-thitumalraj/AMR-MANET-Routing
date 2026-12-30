set -eo pipefail
for i in {1..30}; do
 for m in Pilot; do
  for t in UDP TCP; do echo "$i $m $t"; done
 done
done | xargs -P 3 -n3 bash -c '
set -e
./pilot_test "$@" short > "ls3/$2-$3-$1.csv"
./pilot_test "$@" > "ll3/$2-$3-$1.csv"
' _
