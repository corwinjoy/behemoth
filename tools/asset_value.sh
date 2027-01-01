#!/bin/bash
# What a line creature is worth to the AI as it plays on (plan of 1 January, step 0; docs/experiments/E215-line-value.md).
# For each position in D in which some legion fits a swap rule, the position is played on N games as it is and N games
# with one creature of that legion swapped for the line's (a Lion for a third Centaur, a Ranger for a second Warbear...),
# same seeds, and the legion's owner's win share compared. Positive: the line creature is worth more than what it replaced.
#   D=DIR [MAX=positions a rule] [P=at once] tools/asset_value.sh NAME GAMES [more game_sim options]
name=$1; n=$2; shift 2
out=docs/experiments/results/$name.log; : > "$out"
G=${G:-build/release/game_sim}; P=${P:-1}; MAX=${MAX:-16}; tmp=$(mktemp -d)
python3 - "$D" "$tmp" "$MAX" <<'PY'
import glob, os, random, re, sys
d, tmp, mx = sys.argv[1], sys.argv[2], int(sys.argv[3])
# rule: the legion holds `need`, and one `out` becomes one `add`
RULES = [('centaur3', {'Centaur': 2}, 'Lion', 'Centaur'), ('ogre3', {'Ogre': 2}, 'Troll', 'Ogre'), ('cyclops3', {'Cyclops': 2}, 'Gorgon', 'Cyclops'),
         ('warbear2', {'Warbear': 1}, 'Ranger', 'Warbear'), ('minotaur2', {'Minotaur': 1}, 'Ranger', 'Minotaur'),
         ('behemoth2', {'Behemoth': 1}, 'Gorgon', 'Behemoth')]
files = sorted(glob.glob(os.path.join(d, '*.behemoth'))); random.Random(1).shuffle(files)
made = {r[0]: 0 for r in RULES}
for f in files:
    lines = open(f).read().split('\n')
    start = next(i for i, l in enumerate(lines) if l.startswith('game '))
    end = next((i for i, l in enumerate(lines) if l == 'record'), len(lines))
    block = lines[start:end]
    players = [l.split()[1] for l in block if l.startswith('player ')]
    for rule, need, out, add in RULES:
        if made[rule] >= mx: continue
        for i, l in enumerate(block):
            m = re.match(r'legion (\S+) (\d+): ([A-Za-z ]*?)( (?:moved|mustered|from=|entered=|slot=).*)?$', l)
            if not m: continue
            c = m.group(3).split()
            if len(c) > 6 or out not in c or c.count(add) != need[add] or 'Titan' in c: continue
            stock = next((j for j, s in enumerate(block) if s.startswith('stock ')), None)
            have = int(re.search(r'\b%s=(\d+)' % add, block[stock]).group(1)) if stock is not None and re.search(r'\b%s=' % add, block[stock]) else 0
            if have < 1: continue
            new = list(block); c2 = list(c); c2[c2.index(out)] = add
            new[i] = 'legion %s %s: %s%s' % (m.group(1), m.group(2), ' '.join(sorted(c2)), m.group(4) or '')
            s = re.sub(r'\b%s=(\d+)' % add, lambda x: '%s=%d' % (add, int(x.group(1)) - 1), new[stock])
            s = re.sub(r'\b%s=(\d+)' % out, lambda x: '%s=%d' % (out, int(x.group(1)) + 1), s) if re.search(r'\b%s=' % out, s) else s.rstrip() + ' %s=1 ' % out
            new[stock] = s
            key = '%s-%s' % (rule, os.path.basename(f)[:-9])
            open(os.path.join(tmp, key + '.a.behemoth'), 'w').write('behemoth 1\n' + '\n'.join(block) + '\n')
            open(os.path.join(tmp, key + '.b.behemoth'), 'w').write('behemoth 1\n' + '\n'.join(new) + '\n')
            open(os.path.join(tmp, key + '.seat'), 'w').write('%d %d %s %s\n' % (players.index(m.group(1)) + 1, len(players), ' '.join(c), l.split()[0] and block[0].split()[1]))
            made[rule] += 1
            break
PY
for a in $tmp/*.a.behemoth; do
  [ -e "$a" ] || break
  (
  k=${a%.a.behemoth}; read -r seat players rest < $k.seat
  seats=$(awk -v p="$players" 'BEGIN { s = "ai+r+h"; for (i = 1; i < p; i++) s = s ",ai+r+h"; print s }')
  share() { $G --players "$seats" --from "$1" --games "$n" --seed 7 "${@:2}" 2>&1 < /dev/null | grep ' wins ' | sed -n "${seat}p" | sed 's/.*wins *\([0-9.]*\)%.*/\1/'; }
  x=$(share $k.a.behemoth "$@"); y=$(share $k.b.behemoth "$@")
  echo "$(basename $k) ; as it is $x ; with the line creature $y ; diff $(echo "$y $x" | awk '{ printf "%+.1f", $1 - $2 }') ; $rest" > $k.out
  ) &
  [ $(jobs -rp | wc -l) -ge $P ] && wait -n
done
wait
cat $tmp/*.out 2>/dev/null | sort >> "$out"
awk -F';' '{ split($1, r, "-"); split($4, d, " "); k[r[1]]++; s[r[1]] += d[2]; q[r[1]] += d[2] * d[2]; K++; S += d[2]; Q += d[2] * d[2] }
  END { for (x in k) printf "%s: %d positions, the line creature %+.2f +- %.2f\n", x, k[x], s[x] / k[x], (k[x] > 1 ? sqrt((q[x] / k[x] - (s[x] / k[x]) ^ 2) / (k[x] - 1)) : 0);
        if (K > 1) printf "all: %d positions, %+.2f +- %.2f\n", K, S / K, sqrt((Q / K - (S / K) ^ 2) / (K - 1)) }' "$out" | sort | tee -a "$out"
rm -rf "$tmp"
