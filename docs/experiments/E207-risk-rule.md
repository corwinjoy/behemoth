# E207: a person's risk rule in the planner, and a planner-only player for the GUI

31 December 2026, from the user's description of how they move: for a land, which enemy legions can reach it and on
how many rolls; would they win against the legion after its muster; the loss (the legion, and the points the enemy
scores) times that chance; the same for staying; a cost for a land with one way out.

## What the planner already does

`exposure()` in `ai/master_ai.cpp`: 1 - the product over enemies of (1 - rolls/6 x win squared), times the legion's
value (with 1,500 for the Titan), times `caution` (0.595); after the muster, and for staying. `win` is a ratio of
strengths cubed; enemies under 35% are left out. In the trial player this only ranks the moves: the lookahead decides.

## Saved games (30 games, the person's movement phases; not a measure of strength)

Whole turns the lookahead plays as the person did (`tools/agree.sh`, of 646):

| Setting | Same | Where different, rated ahead / behind |
|---|---|---|
| default | 186 | 36 / 259 |
| `risk_model=1` (the battle model's chance) | 180 | 41 / 257 |
| `risk_full=1` (chance not squared, weight 1, plus the enemy's points) | 172 | 50 / 253 |
| `trap=0.25` (a land every roll leaves by one way at most costs a quarter of the legion) | 169 | 40 / 258 |
| `risk_model=1,risk_full=1` | 186 | 38 / 252 |
| all three | 163 | 62 / 241 |

By legion, on turns where the lookahead's turn differs from the person's (about 2,350 legions):

| Setting | The lookahead sends it where the person did | The planner alone does |
|---|---|---|
| default | 60.7% | 65.9% |
| `risk_model=1,risk_full=1` | 58.9% | 66.3% |
| `trap=0.25` | 59.5% | 66.4% |
| all three | 56.1% | 66.3% |

The planner alone is nearer the person than the lookahead that overrides it. The risk rule moves neither.
`risk_full` and `trap` are deleted; `risk_model` is kept for the GUI's planner-only player.

## The planner-only player (the GUI's "Planner AI" box, at the user's word)

`MasterAiConfig::strong()` with `rollouts = 0`, and `risk_model`, `risk_titan`, `muster_future = 4`.

Over the person's seats (`game_sim --review-centre FILE --strong --rollouts 0`): the best creature on offer taken,
of 1,706 (the person 1,424), and the approach a turn of Troll and Lion pairs to the centre's entry lands (the person
+0.032, 941 turns):

| Setting | Best creature | Approach |
|---|---|---|
| planner | 1,314 | +0.030 |
| `risk_model=1` | 1,322 | +0.030 |
| `risk_model=1,muster_future=4` | 1,346 | +0.028 |
| `risk_model=1,muster_future=6` | 1,343 | +0.027 |
| `risk_model=1,ground=0.6` / `ground=1` | 1,269 / 1,188 | +0.027 / +0.027 |
| `risk_model=1,route_entry=3` / `4` | 1,189 / 1,169 | +0.053 / +0.057 |

Two snapshots of the user's, both the Titan's legion:

- Round 3, 17 to 16 Woods for a third Centaur. A Titan's legion like it reaches 16 on a 6; the ratio gives it about
  40%, and with 1,500 at stake the charge is 27 against a Centaur's 12. With `risk_model` the model puts the attack
  under 35% and the move is the planner's first (+6.5 with `muster_future=4`).
- Round 7, Tower 400 to 122 Marsh or 20 Plains, a Ranger either way. Red's Titan legion reaches 122 on four rolls,
  put just under 35% and so not charged: 122 first by 0.6. Played out (60 a side, deep players): the attacker wins 3
  to 7%, both die 5 to 10%, the attacker loses on time 17 to 27%. `risk_titan` (no 35% cut for the Titan's legion):
  20 Plains first, 22.0 to 17.0; the Woods move above still first (+1.5).

## Verdict

No trial of strength was run. The planner-only player is far weaker than the lookahead in self-play (the rollouts
are the largest gain on record); it is in the GUI because it plays more like a person. `risk_titan` and
`muster_future=4` on it are not measured beyond the tables above.

## The Tower muster (`tower_base`, the user, 31 December)

A legion in a Tower that would take a third Gargoyle (which leads only to a Guardian at the next Tower) takes the Ogre
or Centaur instead: whichever gives more of the next roll's six a land to end in with a muster above the first rank.
On in `MasterAiConfig::strong()` (the GUI's two players), off by default. It acts: planner-only self-play with and
without it differs in 130 of 200 games, every first difference a muster in a Tower. Not measured for strength.
