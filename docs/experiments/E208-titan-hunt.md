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

(the big machine's table)

## Verdict

(open)
