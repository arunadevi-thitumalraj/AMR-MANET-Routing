set -eo pipefail
for i in {1..30}; do
 for m in Ack; do
  for t in UDP TCP; do echo "$i $m $t"; done
 done
done | xargs -P 4 -n3 bash -c '
set -e
./ack_test "$@" short > "ws3/$2-$3-$1.csv"
./ack_test "$@" > "wl3/$2-$3-$1.csv"
' _
