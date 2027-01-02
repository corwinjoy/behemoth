# E220: a guarded placement for the Titan (the battle plan's step 3)

## Question

A defending Titan still dies about 60% of the time against the hunter (E208), which holds a flier back and lands it on an
empty hex beside the Titan. The search can only choose among the placements it is shown, and none of them is built to
close the hexes beside the Titan. `guard=X` adds one: the Titan where few hexes touch it and its own creatures on those,
every empty hex it can be struck from charged X while that placement is built. It is offered at the root and among the
replies in the tree; the search still decides whether to take it. Does the Titan die less, and does its side win no less?

Step 4 of the plan (the hunter's move as a reply in the tree) is not a separate setting: the tree's replies already hold
a placement that gangs up on the enemy's most valuable creature, which is the Titan, and `titan_kill` charges its chance.

On record: `swoop` (E208) level; `tree_rush` (E202) behind in games; `pin` (E210) level.

## Laptop pilot (1 January)

Defending against the hunter, 12 scenarios, 24 battles each (a share +- 2.9): Titan dead 58.3% with `titan_kill=1000`
alone, 57.4% with `guard=10`, 58.8% with `guard=25`; attacker wins 48.6, 50.3, 51.4. It acts; nothing visible at this size.

## Test (one machine; pull and rebuild first; about 1.5 hours)

As E208: the Titan's side is the game's tree player with the row's options, stakes as in a game, 500 battles a scenario.
Every row has `titan_kill=1000`, as the GUI's player has; `base` is that alone.

    for suite in attack defend; do for opp in hunter deep; do
      side=$([ $suite = attack ] && echo attacker || echo defender)
      run() { SIDE=$side ATT=$opp STAKES=50 SUITE=tests/scenarios/titan-hunt-$suite.txt tools/titan_defence.sh "E220-$suite-$opp-$1" 500 "--x-titan-kill 1000 $2" > /dev/null & }
      run base ""
      run g10 "--x-guard 10"
      run g25 "--x-guard 25"
      run g50 "--x-guard 50"
      run g100 "--x-guard 100"
    done; done; wait
    tail -qn1 docs/experiments/results/E220-*.log

Record the last line of each log (Titan dead, creatures lost, attacker wins) in a table, rows by suite and opponent.

## What would mean what

- A value with Titan deaths down two errors (about 1.3 points at 6,000 battles a cell) against the hunter, and the
  Titan's side winning no less against either opponent: to a mirror game trial (`battle_guard=X`), and into the GUI's
  player if that shows no cost.
- Level at every value: the search is shown the placement and does not choose it, or the hunter gets in regardless. Then
  the fault is how the tree scores a guarded position, not what it is shown; delete the setting.

## Results

### Big run (first machine)

Build 20692bb (tests passed; a two-battle pilot of the `g25` attack-hunter run worked). The command as written, the twenty
runs at once, 07:18 to 07:46 UTC 2 January. The last line of each log (`results/E220-SUITE-OPPONENT-ROW.log`):

| Suite (the Titan's side) | Opponent | Row | Scenarios in the mean | Titan dead % | Creatures lost | Attacker wins % |
|---|---|---|---|---|---|---|
| attack | hunter | base | 12 | 14.9 | 2.37 | 80.5 |
| attack | hunter | g10 | 12 | 16.6 | 2.31 | 79.4 |
| attack | hunter | g25 | 12 | 16.0 | 2.31 | 79.8 |
| attack | hunter | g50 | 12 | 16.6 | 2.28 | 79.5 |
| attack | hunter | g100 | 12 | 16.6 | 2.27 | 79.8 |
| attack | deep | base | 12 | 17.3 | 3.14 | 71.7 |
| attack | deep | g10 | 12 | 16.8 | 3.15 | 71.5 |
| attack | deep | g25 | 12 | 17.2 | 3.16 | 71.3 |
| attack | deep | g50 | 12 | 16.8 | 3.18 | 71.3 |
| attack | deep | g100 | 12 | 15.9 | 3.12 | 72.5 |
| defend | hunter | base | 12 | 59.6 | 3.02 | 51.7 |
| defend | hunter | g10 | 12 | 59.3 | 3.02 | 51.4 |
| defend | hunter | g25 | 12 | 58.5 | 2.98 | 51.1 |
| defend | hunter | g50 | 12 | 58.3 | 2.99 | 50.6 |
| defend | hunter | g100 | 12 | 60.5 | 3.06 | 52.3 |
| defend | deep | base | 12 | 72.6 | 4.20 | 64.2 |
| defend | deep | g10 | 12 | 71.9 | 4.14 | 63.9 |
| defend | deep | g25 | 12 | 70.8 | 4.12 | 62.8 |
| defend | deep | g50 | 12 | 70.9 | 4.14 | 63.2 |
| defend | deep | g100 | 12 | 69.5 | 4.13 | 61.5 |

## Verdict

(Laptop, 2 January. About 6,000 fights a cell: a Titan-dead share is about ± 0.6, a difference ± 0.9.)

Mixed and small. Defending against the ordinary AI the Titan dies less as the weight rises (72.6 to 69.5 at 100, about
three errors). Defending against the hunter it is level (59.6 to 58.3 to 60.5). Attacking against the hunter it dies
more at every weight (14.9 to about 16.6, about two errors). So a guarded placement is not what the defence against the
hunter lacks, and it is not adopted. One follow-up is worth its cost: `guard=100` for the defender only, on fresh
scenarios, then a game trial. Step 4 stays as written above.
