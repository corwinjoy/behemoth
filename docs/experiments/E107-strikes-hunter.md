# E107 — two checks of where a person's edge in battle is not (21 December, laptop)

**1. Strikes.** E101 compared a person's placements with the search's; their strikes had not been
looked at. `game_sim --strikes FILE.behemoth`: every strike choice a person had (more than one
legal action) beside the game's battle player's choice in the same position; where the target
differs, both fought on 64 times by the game's player with the same dice.

Six of the eight games in `saves/` (two stop at a move the record cannot replay): of some 480
choices, three quarters are the AI's own, a fifth differ only in which creature strikes first, and
34 (7%) in the target or the declaration. Never in carrying over or in stopping. The person more
often takes the harder, dearer target (an Angel at 5 or 6, a Ranger) where the AI takes the easier.
Fought on, the person's choice less the AI's: margin -0.4 ± 1.0, wins -0.9% ± 1.0; harder target
(12) -0.1 ± 2.0. **Level: the edge is not in the strikes.**

**2. An attacker out for the Titan alone.** Every battle trial sets the AI against itself, which
may not punish what a person punishes. `battle_lab --hunter` gave the attacker stakes in which the
defender's Titan was worth 5000 and its own creatures a tenth of their points.
`tools/titan_defence.sh`, 40 battles each: Titan dead 23.7%, creatures lost 3.30, against 21.9% and
3.15 for the ordinary attacker (E098, 300 each). **No harder to defend against: the ordinary
attacker already goes for the Titan as hard as its search can.** `--hunter` is removed.

## The yardstick: how much of the person's edge is the old opponent's weakness?

The person's 56 battles were fought against the battle AI of 13-19 December. Today's tree player in
the person's seat against that older playout player, 30 fights a battle:

| Seat | Battles | The person won | Today's AI expects |
|---|---|---|---|
| Attacker | 25 | 80% | 75% |
| Defender | 31 | 32% | 20% |
| All | 56 | 30 | 25.1 |

So against the same opponent the person is about five battles in 56 ahead of today's AI, nearly all
of it defending. The gap is real but smaller than the +14.5 measured with today's AI on both sides.
