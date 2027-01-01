# E208: the Titan against a hunter

31 December 2026. Background and sources: [docs/BATTLE_AI_REVIEW.md](../BATTLE_AI_REVIEW.md).

## Question

A person kills the AI's Titan with a flier: held back a round, then landed on an open hex beside the Titan
(31 December game, lands 36 and 13). Self-play never does this, so no trial has priced it. Three questions:

1. Do `clock_titan = 1` and `snipe = 6`, in the GUI's battle player since 30 December, lose more Titans?
2. Does charging every blow on a Titan its exact chance of a kill, at a price of its own (`titan_kill`), keep it alive,
   and what does it cost in battles won?
3. Does giving the search the swoop as a placement (`swoop`), so that the imagined opponent can play it, add to that?

## What was built

- `battle_lab --attacker hunter` / `--defender hunter`: fliers keep as far from the enemy as they can until, from round 2,
  a hex beside the enemy Titan is open and in reach; then they land and strike the Titan. The rest is the tree player.
- `BattleAiConfig::titan_kill` (`--x-titan-kill P`) and `swoop` (`--x-swoop`), both off.
- `tests/scenarios/titan-hunt-attack.txt` and `titan-hunt-defend.txt`: 12 fresh battles each, the first of each the
  game's own fight. `tools/titan_defence.sh` takes `SIDE`, `ATT`, `STAKES`.

## Test

The Titan's side is the game's tree player with the row's options; stakes as in a game (`STAKES=50`). 500 battles a
scenario. 40 runs of 12 processes at once; a defence takes two to three seconds a battle: about two hours on a big machine.

    for suite in attack defend; do for opp in hunter deep; do
      side=$([ $suite = attack ] && echo attacker || echo defender)
      run() { SIDE=$side ATT=$opp STAKES=50 SUITE=tests/scenarios/titan-hunt-$suite.txt tools/titan_defence.sh "E208-$suite-$opp-$1" 500 $2 > /dev/null & }
      run base ""
      run gui "--xw clock_titan=1,snipe=6"
      run clock "--xw clock_titan=1"
      run snipe "--xw snipe=6"
      run k100 "--x-titan-kill 100"
      run k300 "--x-titan-kill 300"
      run k1000 "--x-titan-kill 1000"
      run swoop "--x-swoop"
      run k300s "--x-titan-kill 300 --x-swoop"
      run k300sg "--x-titan-kill 300 --x-swoop --xw clock_titan=1,snipe=6"
    done; done; wait
    tail -qn1 docs/experiments/results/E208-*.log

Record the last line of each log (Titan dead, creatures lost, attacker wins) in a table, rows by suite and opponent.

## What would mean what

- A share over 6,000 battles has an error of about half a point; the spread between scenarios is the real noise, so
  read the per-scenario lines where a mean moves by less than 2 points.
- `gui`, `clock` or `snipe` with more Titans dead against the hunter than `base`: that weight leaves the GUI's player.
- `k300` (or another price) with fewer Titans dead against the hunter and the Titan's side winning no less against
  `deep`: a candidate for a game trial, with a hunter in one seat (to be built) and as a mirror.
- No row moves Titan deaths against the hunter: the hunter is not the person's line, or the fault is in the candidates
  and not the scoring. Then the two game fights are gone over by hand with `game_sim --maneuvers`.
- Screens have disagreed with games in sign (E084, E114). Nothing is adopted from this alone.

## Pilot (laptop, 40 battles, the two game fights)

| Fight, against the hunter | Titan's side as now | with `titan_kill=300` and `swoop` |
|---|---|---|
| Land 36, the Titan attacking (Marsh; Warbear and Angel defend) | Titan dead 2 of 40; wins 95% | 0 of 40; wins 100% |
| Land 13, the Titan defending (Marsh; Archangel to summon) | Titan dead 12 of 40; attacker wins 22.5% | 3 of 40; attacker wins 5% |

The hunter reproduces the land 13 loss (30% of battles) and the new settings cut it to 8%: 40 battles, so a reason to
run the screen and no more. Against the scripted `rush` the land 36 Titan died in 1 of 60, against the hunter 2 of 40:
the person's kill there is still rarer in the lab than it looked at the table.

## Results

### Big run (first machine)

Build 3dc72dc (`ctest` passed). The Test section as written: forty runs at once, 500 battles for each of 12 scenarios
(6,000 battles a cell), `STAKES=50`; 03:35 to 04:15 UTC on 1 January, 40 minutes. Each cell is the last line of its log:
Titan dead % / the Titan's side's creatures lost / attacker wins %. In the attack suite the attacker is the Titan's side;
in the defend suite the attacker is the opponent.

| Row | Titan's side | Attacking, against hunter | Attacking, against deep | Defending, against hunter | Defending, against deep |
|---|---|---|---|---|---|
| base | as now | 18.8 / 2.26 / 78.5 | 20.9 / 3.07 / 71.8 | 64.7 / 2.82 / 54.2 | 71.2 / 4.08 / 61.9 |
| gui | `clock_titan=1,snipe=6` | 22.1 / 2.02 / 76.3 | 20.8 / 2.94 / 75.1 | 62.4 / 2.79 / 52.7 | 70.2 / 4.09 / 60.8 |
| clock | `clock_titan=1` | 18.8 / 2.28 / 79.1 | 20.3 / 3.06 / 74.6 | 64.7 / 2.82 / 54.2 | 71.2 / 4.08 / 61.9 |
| snipe | `snipe=6` | 22.9 / 2.00 / 74.5 | 21.3 / 2.95 / 73.1 | 62.4 / 2.79 / 52.7 | 70.2 / 4.09 / 60.8 |
| k100 | `titan_kill=100` | 17.2 / 2.31 / 79.5 | 18.1 / 3.10 / 72.8 | 63.4 / 2.88 / 55.0 | 71.2 / 4.12 / 61.7 |
| k300 | `titan_kill=300` | 16.9 / 2.34 / 79.7 | 18.2 / 3.14 / 72.1 | 59.1 / 3.01 / 50.4 | 72.2 / 4.18 / 63.3 |
| k1000 | `titan_kill=1000` | 14.9 / 2.37 / 80.5 | 17.3 / 3.14 / 71.7 | 59.6 / 3.02 / 51.7 | 72.6 / 4.20 / 64.2 |
| swoop | `swoop` | 18.5 / 2.27 / 78.9 | 20.2 / 3.08 / 71.8 | 63.2 / 2.80 / 53.8 | 70.5 / 4.09 / 60.7 |
| k300s | `titan_kill=300`, `swoop` | 16.2 / 2.32 / 80.0 | 18.9 / 3.16 / 70.7 | 60.5 / 3.01 / 51.6 | 70.5 / 4.16 / 61.7 |
| k300sg | `titan_kill=300`, `swoop`, `clock_titan=1,snipe=6` | 20.2 / 2.08 / 76.9 | 20.2 / 3.00 / 74.3 | 58.1 / 2.98 / 49.6 | 71.0 / 4.22 / 62.5 |

In the defend suite the `clock` row's last line is the same as `base`'s and the `snipe` row's the same as `gui`'s, against
both opponents. The per-scenario lines are in `docs/experiments/results/E208-*.log`.

## Verdict

1 January 2027. 6,000 battles a cell: a share is within about half a point, a difference within about one.

- **`titan_kill`: a candidate, to a game trial (E211).** Attacking, the Titan dies less at every price (18.8% -> 14.9% at 1,000
  against the hunter, 20.9 -> 17.3 against the AI) and its side wins no less (78.5 -> 80.5, 71.8 -> 71.7). Defending, it dies less
  against the hunter (64.7 -> 59.6) and a little more against the AI (71.2 -> 72.6, the attacker's wins 61.9 -> 64.2).
- **`swoop`: level, deleted.** Within a point of `base` in every cell.
- **`clock_titan`: no cost found.** Attacking, deaths the same and wins up (71.8 -> 74.6 against the AI). It does not act in defence.
- **`snipe = 6`: mixed.** Defending, fewer Titans dead (64.7 -> 62.4, 71.2 -> 70.2). Attacking against the hunter, more (18.8 -> 22.9)
  and fewer wins (78.5 -> 74.5). In the game's own land 13 fight (500 battles) the GUI's weights took the Titan's deaths from
  15% to 26% and the attacker's wins from 9% to 16%; `clock_titan` does not act there, so that is `snipe`.
- **The hunter is no deadlier than the AI on average** (defending Titans dead 64.7% against it, 71.2% against the AI). It does
  reproduce the land 13 loss; the land 36 kill stays rare (4%). As a stand-in for a person it is weak, and the suites are
  harsh (most defending Titans die whoever attacks): the next suite should be fights the Titan's side ought to win.
