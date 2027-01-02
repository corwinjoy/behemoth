# E218: the trap on a Titan in the inner ring (the user's game of 1 January)

## Question

Green's Titan legion stood in 2000. Its only exits were 8 on a roll of 1 and, on 2 to 6, an attack on Red's Angel and Ranger
on 9. Red's seven on 6 (Griffon, four Lions, two Warbears) stood behind. The person kept the cork on 9 and the seven whole;
the AI moved the cork away and split Lions off the seven. Can the AI be made to value (a) the cork and (b) the whole
attacker, and does it pay in self-play?

Positions: `tests/positions/hand/trap-2000.behemoth`, `--at 1604` (the cork) and `--at 1602` (the split); both are known
faults in `tests/positions/cases.txt`.

## On record

Blocking as a rule was level twice because the AI does not make the follow-up (E133, E172). Holding a seven for an enemy
Titan two moves away was -1.67 +- 1.63 (E212, deleted).

## Found so far (laptop, 1 January)

- **A bug in the planner's risk** (fixed as `risk_vacate`, on in the GUI's Planner AI, unit-tested): the danger where a
  legion moves to was counted with the legion still on its old land, blocking the enemy's way past it. Green's Titan on 8
  attacked 9 rated level with running to the Tundra (396 against 398); with the fix 148 against 398.
- `risk_summon` (the attacker's Angel counts in that risk) changes the same position by 0.1: the fitted model hardly
  responds to its summon input.
- With both fixes the Planner AI still moves the cork (its score for 9 to the Woods 3.7, was 8.8) and still splits two
  Lions off the seven on three seeds of five.
- **Three battle estimates disagree** on the seven attacking the Titan legion in the Hills: the playout estimator the
  game's AI uses for attacks says the attacker wins 0.00 (the quick player against a defender that may hold); the fitted
  model the risk term uses says 0.65 (0.33 with the Warlock), time losses 0.02; 60 fights each by the full battle player
  gave 22% with an Angel, 45% and 50% with an Archangel, time losses 22 to 65%.

## Next

1. Score the model and the playout estimator against fights played by the full battle player on the Titan-defender
   scenarios of `tests/scenarios/sampled-titan.txt` (`BH_ESTIMATE=1 battle_lab --suite FILE --batch 1` prints the model's
   odds). If they are off as above, refit the model on battles of today's player (Titan battles weighted up, an input
   that tells an Archangel from an Angel).
2. A pinned rule: while an enemy Titan legion's only exits run into our legions, those legions do not move, and a legion
   that can reach the cork's land does not split. One rule for both halves; position test with the follow-up forced.
   **Conditional (the user, 1 January):** only when the estimate says the attacking legion can kill or seriously hurt the
   Titan's legion. So step 1 comes first: the rule is only as good as that estimate.

## Step 1: the model against fights played (laptop, 1 January)

The 33 scenarios of `tests/scenarios/sampled-titan.txt` in which a Titan's legion defends, 30 fights each by the full battle
player at game stakes (a scenario's share +- 0.08), beside the fitted model's odds.

| | Model | Played |
|---|---|---|
| Attacker wins | 0.355 | 0.292 |
| Defender wins | 0.533 | 0.551 |
| Mutual | 0.078 | 0.058 |
| Time loss | 0.033 | 0.100 |

Mean absolute difference in the attacker's wins, a scenario: 0.102 (sampling alone would give about 0.07). The five largest
are all the model too high: 0.53 against 0.07, 0.83 against 0.43, 0.43 against 0.13, 0.45 against 0.23, 0.54 against 0.33.
So the model overrates an attack on a Titan's legion by about 6 points on average and by 20 to 45 in the worst fifth,
and expects a third of the time losses played. The playout estimator is not scored yet.

## Step 2 begun: `pin_titan` (laptop, 1 January; unfinished)

`pin_titan=X`: a cork (an enemy Titan's legion can leave its land on at most one roll of six without attacking one of our
legions) does not move, and neither it nor a striker (another legion of ours that a roll takes onto the cork's land, with
at least X to beat the Titan's legion there by the fitted model) splits. Off by default, in no player.

- The trap is recognised on the saved position (five rolls of six shut, one cork).
- The rule does not yet change the split of the seven on every seed even at X = 0.05, so a path to the split does not
  pass through it, or the player's hidden view of the position differs; not found yet.
- The model gives the seven well under 0.3 against the unhurt Titan legion in the game's form of the fight (no summon,
  from the bottom), where fights played gave 22 to 50%. The condition depends on E219 test B.

## Verdict

(open)
