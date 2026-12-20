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

Green's share of wins after each first move (± 1.1):

| First move | Green wins |
|---|---|
| The two Centaurs go to 105, the Titan stays (the hint) | 63.9% |
| The Titan's legion goes to 105 | 61.4% |
| The Titan's legion attacks 7 | not finished (stopped; the big run has it) |
