# E014 — reports from play (13 December game)

Status: open. Four of the AI's choices questioned by the user while playing Blue against two AIs,
each looked into with the position saved in `tests/positions/play-1213/` (the game to turn 37 is
`tests/games/play-1213-turn37.behemoth`).

## 1. A first Gargoyle before a third Ogre (`muster-500`)

Ogre, Ogre, Troll in a Tower: the AI mustered a Gargoyle. Cause: musters were scored by the
creature's own worth (a Gargoyle 15, it flies; an Ogre 12) plus half a point for each one held.

Change (on, `muster_set` 0.25): in a Tower a muster that makes up the number for a step of a muster
tree counts for a quarter of what the step leads to. A first form applied everywhere took a third
Centaur before a Lion and a third Ogre before a Troll, and the old rule's seat won 44% of 200
games against it; outside a Tower the higher creature on offer stays the choice.

Trial, planner alone, the old rule (`--x muster_set=0`) as +x, 3,000 games a line-up (+-0.9):
lone +x 32.5 (plain 31.7, 33.8); two +x 32.5, 31.9, lone plain 33.2. Level. Unit test:
"muster: a third of a kind before a first Gargoyle".

## 2. Green's attack on 106, and the Angel taken from its Titan (`play-1213-turn37`, move 678)

Cyclops x2, Ranger x4 attacked Cyclops x3, Gargoyle x2, Gorgon x2 in brush and lost everything,
with the Angel summoned from the Titan's legion next door; Red's remnant then attacked that
legion (Gorgon, Titan, Troll, Troll) and left the Titan alone.

- The attack: the estimate was 0.88 to win. The same battle played 300 times by the battle AI on
  both sides: attacker wins 93.7% (fast players), 93.0% (deep). By the AI's own play it was a good
  attack that met its bad tail.
- The summons is the mistake: it took the Titan's legion from five to four with an enemy legion a
  land away. `titan_keeps` (E003; removed in the cleanup as level in self-play, where nobody
  punishes it) is back and on at 5: the Titan's legion keeps its Angel unless five stay.
  ponytail: by height alone; "an enemy can reach it" would be the truer test.

## 3. The legion in the Tower as a blocker (`block-100`)

The AI moved Cyclops, Cyclops, Gargoyle out of Tower 100; the user would have left it there to
stand in the way of Red's Ogre, Ogre, Ranger, Ranger, Warbear, Warbear in 41.

`block` (off): staying is credited with the fall in what each enemy legion could muster next turn
with this land a battle and no longer a way through. Here it comes to nothing (120 with and
without, summed over the six rolls): what the Tower shuts off is more than one turn away. Open:
a measure over two turns, or of the Tower's teleport.

## 4. Both Warbears lost taking the Tower (`tower-battle`)

Red's legion took the Tower from the user and lost both Warbears doing it. `recruiter` (off):
in battle a creature is worth, to its owner and to the enemy, the musters its legion would lose
with it (its share of the ladder: a Warbear of two is half a Unicorn and half a Giant), and the
first of a kind above the first rank the kind itself (one Warbear musters another).

The battle forced (Blue stands and fights), 60 games each, Warbears Red has left after it:

| recruiter=1 for | none left | one | both | mean |
|---|---|---|---|---|
| nobody | 13 | 30 | 17 | 1.07 |
| the attacker | 0 | 19 | 40 | 1.67 (and one battle lost) |
| the defender | 21 | 33 | 6 | 0.75 |
| both | 4 | 22 | 34 | 1.50 |

Both halves work: the attacker shields them, the defender goes for them. Left to itself the AI
playing Blue flees this battle (48 of 48), which is why self-play never showed the loss.
Whole-game trials are in the big machine's queue.

## 5. A full legion split before an attack (`split-1`)

Ranger x4, Troll x3 in land 1, Green's Lion, Lion, Minotaur, Ranger shut in next door: the AI
split off Troll, Troll and attacked with five. `split_check` (off) plays the rule's split out
against not splitting: it still split, 12 times of 12.

Played out between AIs, 400 games each (+-1.5): Blue wins 10.5% after the split, 8.8% staying
whole (Red 73.8 and 77.5). No difference to be seen, in a position Blue is losing either way;
as with the bait (E003), playouts between AIs cannot say what a person would make of it.

## Big run

14 December, 192 threads, build 2c3416d (the first log's heading says
`+dirty`: a stray line in a results log in that checkout, no code
changed). `tools/trial.sh NAME "x" 6000 ai+r+h`, four parts, ± 0.6 a
seat at 6,000 games, an even seat about 32.5. Logs:
`results/E014-recruiter-1.log`, `-recruiter-05.log`, `-recruiter-2.log`,
`E014-keeps-off.log`, `E014-muster-off.log`.

| Setting (+x) | Lone +x | Two plain | Pair of +x | Lone plain |
|---|---|---|---|---|
| `recruiter=0.5` | 30.6 | 34.2 / 32.9 | not played (behind) | |
| `recruiter=1` | 26.1 (1,500 games, ± 1.2; stopped as behind) | 36.4 / 34.7 | not played | |
| `recruiter=2` | 19.3 (1,500 games, ± 1.2; stopped as behind) | 39.3 / 38.3 | not played | |
| `titan_keeps=0` (the old behaviour) | 32.3 | 31.6 / 33.4 | 32.5 / 32.0 | 33.3 |
| `muster_set=0` (the old rule) | 32.6 | 32.5 / 32.3 | 32.0 / 32.1 | 33.2 |

`recruiter` is behind at every weight, the more the higher. With
`titan_keeps` and `muster_set` the old behaviour as +x is not ahead in
either line-up.
