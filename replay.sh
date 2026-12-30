set -e
for i in {1..30}; do for m in AgeOnly FixedReserve Nominal NoProbe FullInfo;do for t in TCP UDP;do echo "$i $m $t";done;done;done | xargs -P 4 -n3 bash -c 'test -s trace/$1 || exit 2; ./wifi "$@" short >"short/$2-$3-$1.csv" && ./wifi "$@" >"runs/$2-$3-$1.csv"' _
