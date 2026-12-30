# E188: Warlocks kept free to shoot the enemy Titan (`snipe`), and the Titan attack that prompted it

The user, 30 December, on the last battle of the 29 December game (move 570: Blue's Titan, three Warlocks, two
Rangers and a Lion attack Green's Titan, Warlock, three Gorgons and two Lions on 101):
"1. The attacker had a strong set of warlocks but used them badly. Attackers with warlocks vs Titan should prioritize
range striking the enemy Titan ... 2. We need to look at how the decision is made to attack with your Titan. A player
should look at their overall creature strength across all legions. If they are well ahead they do not need to take a
risk attacking directly with their Titan." And: "A human wouldn't attack unless they had maybe at least 60% chance of
winning ... even if the attacker wins in a case like this it likely has a weak Titan stack left."

## What happened, and what the AI thought

- The judge had Blue 0.452, Red (the person) 0.442, Green 0.106 before the attack. The GUI's player repeats the
  attack on three seeds of three; `titan_doubt=2` did not stop it (the lookahead's errors are too narrow).
- The estimate for the battle: attacker wins 0.75, defender 0.19, mutual 0.06. Replayed 150 times by the battle
  players at game stakes: attacker wins 78.0%, mutual 14.0%, defender 6.7%; the attacker's Titan dies in 21%, and when
  it wins it has lost 4.2 of its 7 creatures (Warlocks 54%, Rangers 77%). So the estimate was right, the attack clears
  60%, and the objection that stands is the second: a level player staked the game on a one-in-five loss for a
  thinned Titan legion. **Not yet built**: a rule that weighs the Titan's own attack by the player's standing.
- In the record two of the three Warlocks moved into contact in round 1 and one shot at the Titan once. In the
  one-ply evaluation a Warlock's rangestrike at a Titan (2 dice at 4+) and a melee strike at a Gorgon beside it are
  worth the same (about 12), and a creature in contact must strike what it touches: the fault is in the placement.

## The Titan's stake

150 replays each, the same battle: stake 50 (as in a game) 78.0% / Titan dead 21%; 300: 81.3% / 15%; 1,000: 84.7% /
13%. One share is about ± 3.3. A candidate (the stake for a battle between two Titans may be too low), not tested
further here.

## `snipe` (BattleWeights, off): a placement is credited `snipe` x what its Warlocks, free of contact, expect to shoot off the enemy Titan

| | Battles | `snipe` | Attacker wins | Mutual | Attacker's Titan dead | Attacker's Warlocks dead | Attacker's creatures lost |
|---|---|---|---|---|---|---|---|
| The battle itself (`--attacker deep+x`) | 150 | 0 | 78.0% | 14.0% | 21% | 54% | 4.20 |
| | 150 | 2 | 82.7% | 8.0% | 13% | 43% | 3.98 |
| | 150 | 6 | 86.7% | 6.0% | 11% | 36% | 3.57 |
| Fresh, Warlocks attacking (`tests/battles/warlock_attack.txt`, 10 scenarios x 40, seed 11) | 400 | 0 | 75.3% | 8.3% | 15% | 59% | 4.08 |
| | 400 | 6 | 75.0% | 7.0% | 15% | 52% | 3.95 |
| | 400 | 12 | 79.0% | 5.3% | 13% | 45% | 3.75 |

Fresh, Warlocks defending (`tests/battles/warlock_defend.txt`, 8 x 40, `--defender deep+x`): defender wins 44.1% at 0,
43.4% at 6; its Titan dead 33% and 32%. Level.

## Verdict

Level in wins on fresh battles (+3.7 ± 3 at 12; the battle that prompted it showed +9), as E105 and E106 warn. The
Warlocks die less (59% to 45%) and nothing is worse. Too rare for a game trial to see. Left as a setting, off,
until the user says whether the GUI's player should have it.
