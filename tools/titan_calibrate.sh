#!/bin/bash
# The battle estimates against fights played (E219): tools/titan_calibrate.sh NAME SCENARIO_FILE FIGHTS [battle_lab options].
# For every scenario of the file: the fitted model's and the quick playouts' odds (BH_ESTIMATE), and FIGHTS battles by the
# full battle player at game stakes. One battle_lab a scenario, all at once. Writes docs/experiments/results/NAME.tsv.
cd "$(dirname "$0")/.." || exit 2
name=$1 file=$2 fights=$3; shift 3
d=$(mktemp -d); out=docs/experiments/results/$name.tsv
grep -v '^ *#' "$file" | grep -v '^ *$' > "$d/all.txt"
n=0; while read -r line; do n=$((n+1)); echo "$line" > "$d/s$n.txt"; done < "$d/all.txt"
BH_ESTIMATE=1 build/release/battle_lab --suite "$d/all.txt" --batch 1 > "$d/est.txt"
ls "$d"/s*.txt | xargs -P "${P:-$(nproc)}" -I{} sh -c "build/release/battle_lab --suite {} --batch $fights --game-stakes 50 $* > {}.out 2>&1"
pct() { grep "$1" "$2" | head -1 | awk '{print $(NF>3 && $2=="wins" ? 3 : 3)}' | tr -d '%'; }
printf 'n\tmodel_att\tmodel_def\tmodel_mutual\tmodel_time\tplayout_att\tplayout_def\tplayed_att\tplayed_def\tplayed_time\tplayed_mutual\tscenario\n' > "$out"
for i in $(seq 1 $n); do
    e=$(sed -n "${i}p" "$d/est.txt" | awk '{print $3"\t"$5"\t"$7"\t"$9"\t"$12"\t"$14}')
    o="$d/s$i.txt.out"
    printf '%s\t%s\t%s\t%s\t%s\t%s\t%s\n' "$i" "$e" "$(grep 'attacker wins' "$o" | awk '{print $3}' | tr -d '%')" "$(grep 'defender wins' "$o" | awk '{print $3}' | tr -d '%')" \
        "$(grep 'time loss' "$o" | awk '{print $3}' | tr -d '%')" "$(grep 'mutual' "$o" | awk '{print $2}' | tr -d '%')" "$(cat "$d/s$i.txt")" >> "$out"
done
echo "$n scenarios, $fights fights each: $out"
