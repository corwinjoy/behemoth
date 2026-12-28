#!/bin/bash
# Decisions a person flagged in play or a play-on trial settled, replayed: tools/decision_cases.sh. Fails if the
# GUI's player (seed 1) no longer chooses as tests/positions/cases.txt says. About a minute a case.
cd "$(dirname "$0")/.." || exit 2
bad=0
while IFS='|' read -r file at x want why; do
    [[ -z "$file" || "$file" == \#* ]] && continue
    known=0; [[ "$file" == \?* ]] && known=1 && file=${file#\?}
    got=$(build/release/game_sim --explain "tests/positions/$file" ${at:+--at "$at"} --strong ${x:+--x "$x"} 2>/dev/null | grep -m1 "seed 1 chooses" | sed 's/.*chooses: //')
    if [[ "$want" == \!* ]]; then grep -qE "${want#\!}" <<<"$got" && ok=0 || ok=1; else grep -qE "$want" <<<"$got" && ok=1 || ok=0; fi
    if ((ok)); then echo "ok    $why"; elif ((known)); then echo "known $why: chose '$got'"; else echo "WRONG $why: chose '$got'"; bad=1; fi
done < tests/positions/cases.txt
exit $bad
