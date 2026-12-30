set -eo pipefail
for i in {1..30}; do
 for m in AMR; do
  for t in UDP TCP; do echo "$i $m $t"; done
 done
done | xargs -P 4 -n3 bash -c '
set -e
./final_test "$@" short > "finalS/$2-$3-$1.csv"
./final_test "$@" > "finalL/$2-$3-$1.csv"
' _
