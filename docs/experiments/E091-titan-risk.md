# E091 — the Titan's risk: a game of 19 December (laptop)

From a game the person played against the GUI's player (the tree at 4, charge 0.5), three things.

**1. The Titan's attack on two Centaurs refused** (`tests/positions/play-1219/titan-7.behemoth`, Green
to move, roll 5). Green's Titan legion (Centaur Gargoyle Gargoyle Lion Titan) can take Blue's two
Centaurs in the Desert at 7: the estimate has it winning every time. The player sends the Centaurs to
105 and leaves the Titan (the hint is the same player with the same knowledge, so it says the same).
With 1,024 rollouts the attack is -10 +- 2 thousandths of standing against the Titan going to 105
(-8 +- 2 with battles played quickly, -16 +- 3 by the battle AI): the lookahead's firm opinion, and
`titan_doubt` (2 in `strong()`) then asks the attack to be ahead by two standard errors. The person
attacked: 24 points, the Angel summoned into the Titan's legion, a Lion mustered in the Desert, for a
Centaur lost.

**2. The last battle** (`saves/turn 16 2026-12-19T15-40-38.behemoth`, moves 235 to 357). Red's Titan
legion of six attacked Green's of seven. Red's Titan stood on E1 with nothing beside it; the Angel
Red summoned went to B3 to strike a Lion. Green's Titan walked to F1 and both Titans died. In games a
Titan's stake in battle is its power x skill + `titan_stake` (50): about three Lions, and the same
for the actor's own Titan as for the enemy's, so a line where both die is an even trade, and the
kill-risk charge, which multiplies that worth, hardly guards it. (In `battle_lab` a Titan carries
1,000, so the lab's battles are more careful than the game's.)

**3. A sacrifice the person would not make** (`tests/positions/play-1219/spoil-140.behemoth`, Red to
move, roll 4). Cyclops Gargoyle Gargoyle may attack Blue's Angel Gargoyle Gargoyle Ranger Troll Troll
in the Marsh at 140: the estimate has it losing every time, with the Angel it summons (value left
-24.0 / 50.5 of 96). With 1,024 rollouts the attack is +22 +- 4 thousandths over ending the move
(+5 +- 4 quickly, +13 +- 4 by the battle AI). With 128, as the GUI plays, two seeds of three end the
move and one attacks.

**Trials** (big machine, below).
- `titan_own=N`: the actor's own Titan is staked at N times `titan_stake`; the enemy's stays.
- `titan_sure=p` (with `titan_doubt`): the Titan's attack is not doubted when the estimate has it
  winning at least 1 - p and the Titan dying at most p.
- The two positions played on from each first move, to see which the games bear out.

## Laptop play-outs from titan-7 (2,000 games each, before the deeper defender)

Green's share of wins after each first move (± 0.8). An earlier version of this table read the
first win line, which is Red's; these are Green's.

| First move | Green wins |
|---|---|
| The two Centaurs go to 105, the Titan stays (the hint) | 15.6% |
| The Titan's legion goes to 105 | 13.5% |
| The Titan's legion attacks 7 | not finished (stopped; the big run has it) |

## Big run

First machine (192 threads), build ef52d90 (before `tree_defend` 6 became the default in a5e99eb),
20 December 00:45 to 04:15 UTC. Nothing failed. Logs: `results/E091-own2.log`, `-own4.log`,
`-own8.log`, `-own16.log`, `-doubt2.log`, `-doubt2-sure.log`, `results/E091-positions.log`.

**Trials** (`tools/trial.sh`, 3,000 games a line-up, plain seats the default; even 32.5; one share
+- 0.86 at 3,000, the margin +- 1.2):

| `+x` setting | lone `+x` seat | lone plain seat | margin | seconds a part of 750 |
|---|---|---|---|---|
| `titan_own=2` | 31.4 | 33.0 | -1.6 | 96 to 123 |
| `titan_own=4` | 30.7 | 37.4 +- 1.21 after 1,500, stopped early: behind | | 100 to 122 |
| `titan_own=8` | 29.3 +- 0.99 after 2,250, stopped early: behind | not played | | 97 to 112 |
| `titan_own=16` | 28.6 +- 0.99 after 2,250, stopped early: behind | not played | | 95 to 112 |
| `titan_doubt=2` | 32.5 | 30.4 | +2.1 | 105 to 128 |
| `titan_doubt=2,titan_sure=0.05` | 32.9 | 31.8 | +1.1 | 106 to 126 |

**Positions** (20,000 games from each first move, `ai+r` in every seat). With `--from`, `game_sim`
prints the win lines in player order, Red, Blue, Green (`tools/game_sim.cpp`: `turn_about` is 0 and
`wins` is indexed by `s.winner`), so the mover is the third line in `titan-7` and the first in
`spoil-140`. One share is +- 0.25 here, a difference of two +- 0.35.

`titan-7`, Green to move:

| first move | Green wins | Red wins | Blue wins | seconds |
|---|---|---|---|---|
| The Titan's legion attacks 7 | 13.3 | 65.3 | 18.7 | 1,766 |
| The two Centaurs go to 105 (the hint) | 14.9 | 64.7 | 18.0 | 1,803 |
| The Titan's legion goes to 105 | 14.2 | 61.3 | 22.0 | 1,900 |

`spoil-140`, Red to move:

| first move | Red wins | Blue wins | Green wins | seconds |
|---|---|---|---|---|
| Cyclops Gargoyle Gargoyle attack 140 | 13.5 | 48.1 | 35.2 | 1,640 |
| Red ends the move | 11.7 | 48.5 | 36.4 | 1,521 |

What the numbers show, without a verdict:

- `titan_own` is behind at every strength tried and further behind the larger it is: 2 is 1.3
  standard errors behind on the margin over the full trial; 4, 8 and 16 were stopped as behind.
- `titan_doubt=2` is +2.1 on the margin (1.7 standard errors) and with `titan_sure=0.05` +1.1
  (0.9): both level by the rule.
- `titan-7`: Green wins least after the Titan's attack on 7, 1.6 below the hint (4.6 standard
  errors); the Titan's legion going to 105 is 0.7 below the hint (2.0).
- `spoil-140`: Red wins 1.8 more after the attack on 140 than after ending the move (5.4 standard
  errors).
- The laptop's table above gives 63.9% and 61.4% as Green's share; those are the size of the first
  line here (64.7 and 61.3), which is Red's by the order above. If that table read the first line,
  its figures are Red's, not Green's.

## Verdict (20 December)

- **`titan_own`: deleted.** Behind at every strength, further behind the larger it is. Staking the
  player's own Titan higher in battle makes it timid everywhere, and that costs more than the
  mutual kills it avoids. The final battle's fault (the Titan left alone while the Angel went
  elsewhere) is not fixed by a bigger number on the Titan.
- **`titan_sure`: deleted.** The waiver is level with, and nominally behind, the plain rule.
- **`titan_doubt=2`** in the default player: +2.1 +- 1.2, level by the rule. It stays as it is (on
  under `--strong`, the GUI's player; off by default) and is rerun over 6,000 games as E092.
- **titan-7:** the games bear out the hint. Green wins 14.9% after the Centaurs go to 105, 13.3%
  after the Titan attacks 7 (4.6 standard errors). The limit of this: every seat is the AI, so the
  attack is fought by the AI's battle player, which loses more there than the user did (one
  Centaur, with a Lion mustered after).
- **spoil-140:** the games bear out the attack: Red wins 13.5% after it, 11.7% after ending the
  move (5.4 standard errors). The sacrifice does thin Blue's legion enough to matter.
