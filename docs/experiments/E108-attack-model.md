# E108 — is the battle model right about the Titan's own attacks? (21-22 December)

**Question.** The person's report: the AI's Titan attacks are too bold, from (1) the dice's spread
and the risk to the Titan being understated, and (2) what a thinned Titan legion costs afterwards.
E102 found the judge right about (2) against AIs. This is (1): the lookahead settles its battles by
a draw from the battle model, so is that model too hopeful when the Titan's legion attacks?

**Method.** `game_sim --record-attacks` now writes the model's answer as each attack is picked
(chance to win, chance the Titan dies, value kept) beside what happened; the table is the end of
`tools/attack_calibration.py`. 6,000 three-player and 4,000 two-player games of the real player
(`ai+r+h`), first machine. Logs: `results/E108-attacks-3.log`, `-2.log`.

**Result** (three players; attacks that were fought):

| Model's chance to win | Titan legion: n | lost, model | lost, real | other legion: n | lost, model | lost, real |
|---|---|---|---|---|---|---|
| under 50% | 2,094 | 73.6% | 59.9% ± 1.1 | 14,981 | 82.6% | 74.1% ± 0.4 |
| 50-70% | 1,858 | 39.0% | 29.7% ± 1.1 | 4,576 | 39.7% | 38.3% ± 0.7 |
| 70-85% | 2,410 | 22.0% | 17.1% ± 0.8 | 4,813 | 22.3% | 27.2% ± 0.6 |
| 85-95% | 3,181 | 9.3% | 8.3% ± 0.5 | 4,641 | 9.5% | 17.3% ± 0.6 |
| over 95% | 7,688 | 1.3% | 1.1% ± 0.1 | 10,973 | 1.2% | 4.5% ± 0.2 |

(For the Titan's legion a lost attack is the Titan dead.) Two players: the same shape.

**Reading.**
- The Titan's risk is not understated: in every band the Titan dies no more often than the model
  says, and less often in the risky bands. The model is too hopeful about *other* legions' good
  attacks (4.5% lost against 1.2%), but two refits of the model were level in games (E037, E065).
- The Titan's attacks at under an even chance (about one in eight of them) are made late (mean
  player-turn 55) by a player already behind (judge 24% before, laptop sample of 400 games): they
  are last throws, not early boldness.
- With E102, both of the person's suspected causes are priced correctly *against AIs*. What these
  measurements cannot see: a person defends better than the AI (32% of defences won against the
  AI's 20% in the same seat, E107) and goes after a thinned Titan legion. Every caution setting has
  been level or behind in self-play (E091, E092) because nothing there punishes boldness.

**Next.** E109: a field that hunts (`hunt`), and whether a careful player gains in it.
