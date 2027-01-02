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

## Step 2: `pin_titan` (laptop, 1 January)

`pin_titan=X`: a cork (an enemy Titan's legion can leave its land on at most one roll of six without attacking one of our
legions) does not move, and neither it nor a striker splits. A striker is another legion of ours that a roll takes onto
the cork's land and that the fitted model gives at least X to beat the Titan's legion there, an Angel to summon counted.
Only the real player asks (not the rollouts' players). On in the GUI's players at 0.25 at the user's word; off for trials.

- On the saved position the trap is recognised (five rolls of six shut, one cork). The model gives the seven on 6 0.31 and
  the Gorgons and Serpent on 10 0.62 against the Titan's legion in the Hills; without the Angel to summon it gave the
  seven 0.05, which is why the first build did nothing.
- With it both GUI players leave the Angel and Ranger on 9 and keep the seven whole (both cases in
  `tests/positions/cases.txt`, now hard cases).
- The Titan's own seven on 5 now sheds two Behemoths there instead: not this rule's business, and doubtful.

### Test (one machine; pull and rebuild first; about 4.5 hours, less if few games differ)

    d=train/data/diverge/E218; mkdir -p $d
    build/release/game_sim --players ai+r+h,ai+r+h,ai+r+h --x "pin_titan=0.25" --diverge $d --games 400 --seed 3
    D=$d MAX=48 P=32 SPREAD=1 CONT="pin_titan=0.25" tools/flagged_playon.sh E218-pin 30 --threads 6

Record: how many of 400 differed, at which stage, the median turn; the mean difference with its error for the first move
alone and with `CONT` on, the four-way line, and the positions beyond 14 either way. If fewer than 48 games differ, mine
1,600 games instead (`--games 1600`) and say so. Traps are rare: a small count with a clear mean is the expected shape.

**What would mean what.** Ahead by two errors over at least 32 positions with `CONT`: a default for every player. Level:
it stays in the GUI's players (a person sets and meets traps; a mirror seldom does). Behind: the condition is too loose;
raise X before giving the rule up.

### Big run (first machine)

Build 20692bb (tests passed; no source changed up to a01a2cb, the hash in the logs). Mining, 07:47 to 08:59 UTC 2 January:
`pin_titan=0.25` differs from the default in **102 of 400 games** (`results/E218-diverge.log`), 91 at a Move and 11 at a
Split, at a median turn of 46 (5 to 164). 102 is over 48, so the 1,600-game mining was not needed. The play-on of 48
spread positions with `CONT`, 30 games either way, ran 08:59 to 11:26 UTC (`results/E218-pin.log`). The 48 played are
44 at a Move and 4 at a Split, median turn 49 (17 to 164).

| Play-on | Mean difference over 48 positions | Ahead by more than 14 | Behind by more than 14 |
|---|---|---|---|
| first move alone (setting off afterwards) | -0.41 +- 1.47 | 2: g16 +30.0, g232 +20.0 | 4: g86 -30.0, g350 -16.7, g384 -16.7, g344 -16.6 |
| with `CONT` (`pin_titan=0.25` kept on) | +0.28 +- 1.54 | 4: g359 +33.3, g232 +20.0, g340 +16.7, g399 +16.7 | 3: g86 -26.7, g203 -23.3, g350 -20.0 |

The four-way line as printed: "four-way over 48 positions (mover's share): first move, baseline on -0.41; first move,
CONT on +0.28; CONT after the alternative -1.04; CONT after the suggestion -0.35; interaction +0.69 +- 1.61". Ten of the
48 positions have a first-move difference of exactly 0. No verdict here.

## Verdict

(open)
