set -eu
for m in "$@";do for t in UDP TCP;do for i in {1..30};do echo "$i $m $t"; done;done;done | xargs -P 7 -n3 bash -c './wifi "$@" short >"short/$2-$3-$1.csv"' _
