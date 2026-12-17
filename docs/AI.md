# How the AI plays — a developer's guide

What runs when the AI is asked for a move, where the code is, and what it
does not do. `design/history` §6 is the lab notebook (every trial and its
numbers); this is the map. Section numbers below (§6.4 and so on) point
into `design/README.md` and its `history/` files. What to do about the weaknesses in §8 is in
`MASTERBOARD_RESEARCH.md`.

## 1. The pieces

| Piece | Code | Job |
|---|---|---|
| Masterboard player | `ai/master_ai.*` (`MasterAi`) | Every decision of the whole game; delegates battles |
| One-turn planner | `MasterAi::rank_moves`, `choose_split`, `choose_muster`, `should_flee` | Scores one legion's move at a time by formula |
| Lookahead | `MasterAi::best_position`, `rollout` | Re-judges the planner's best few moves by playing the game on |
| Position judge | `ai/standing_net.*` (default), `standing()` in `master_ai.cpp` (linear, `+l`) | A player's chance of winning from a position |
| Battle estimator | `ai/estimator.*` (`BattleEstimator`) | What a battle is expected to leave, by cached playouts |
| Battle model | `ai/battle_model.*` | The same, instantly, from a fitted network (8 outcome classes) |
| Battle player | `ai/battle_ai.*` (`BattleAi`), `ai/formations.*` | Plays a battle hex by hex |
| Belief tracker | `ai/legion_info.*` (`LegionTracker`) | What one player can know of the others' legions |

Everything sits on the engine's one state machine (`engine/game.h`):
`legal_actions(state)`, `apply(state, action)`, `to_act(state)`. The AI
never generates moves itself; it picks among `legal_actions`. A turn is a
sequence of single actions (one split, one legion's move, one muster), and
`MasterAi::choose` is called once per action.

## 2. One decision, end to end

`MasterAi::choose(state)` switches on the stage:

| Stage | What decides | Lookahead? |
|---|---|---|
| Setup, first turn | Measured opening policy (`opening_policy`, §6.6) | no |
| Split | Fixed rule (`choose_split`): a seven-high sheds its two cheapest, by preference a pair | no |
| **Move** | Planner ranks, lookahead picks (`choose_move`) | **yes** |
| PickEngagement | Biggest stake first if an Angel can be summoned there, else the lesser battles | no |
| Flee | The lookahead (`flee_battle = 1`), except where the formula flees and the defence neither wins nor destroys a quarter of the attacker's worth (`hopeless_dent`); under `strong()` every rollout fights the battle out | yes |
| Battle | `BattleAi`, with per-creature stakes from the position judge (`stakes`) | (its own search) |
| Muster / Reinforce | Most valuable creature on offer (`choose_muster`) | no |
| Summon (masterboard), Concede | Never | no |

A hidden player (`config.hidden`) first replaces the true state with one
drawn from its `LegionTracker` and decides on that (§5 below).

## 3. Masterboard movement

This is the part that decides where legions go, and so most of what
"strategy" there is.

### 3.1 The one-turn planner (`rank_moves`)

For **each legal move of each legion, separately**, a score relative to
that legion staying where it is:

```
empty land:   recruit_worth − caution · risk(there)                 − stay
enemy there:  (attacker_left − legion value)                         (what the fight keeps)
              + points · (my points − their points)
              + enemy_loss · (their value − defender_left)
              + titan_kill · P(their Titan dies)²
              − titan · P(my Titan dies)
              + P(win) · (recruit_worth − caution · risk(there, with what is left))
              − stay
stay       =  − caution · risk(here)
```

- `recruit_worth`: the best creature the legion could muster on that
  terrain right now (`best_recruit`; power × skill, +25% each for flying
  and rangestrike).
- The attack numbers come from the `BattleEstimator` (§4). A defender with
  no lord and under 10% to win is assumed to flee (half points).
- `risk` is `exposure()`: for each enemy legion that would probably win
  (`chance_to_beat` — a cube of the strength ratio, Tower ×1.4 — at least
  0.35), the share of its six rolls that reach the land (`Reach`, from the
  engine's `lands_entered`) times that chance squared; combined as "lost at
  most once"; times the legion's worth, plus `titan` (1500) if the Titan is
  in it.
- Hidden: an attack is averaged over `belief_draws` (8) draws of what the
  defender may hold.

Weights are in `MasterAiConfig` (`points` 0.5, `enemy_loss` 0.5, `caution`
0.7, `titan` 1500, `titan_kill` 400). They sit on a flat optimum (§6.5,
§6.7, §6.9): retuning them, linearly or by a network on the same terms,
has never gained anything.

Alone (`rollouts = 0`), the planner takes the top move if it scores above
zero, is asked again for the next action, and stops when nothing is
positive. So a turn is **greedy, one legion at a time**: the second
legion's move is scored on the board the first move left, but no move is
ever scored for what it lets *another* legion do.

### 3.2 The lookahead (`choose_move` → `best_by_rollout` → `best_position`)

With `rollouts > 0` the planner only proposes. Per action:

1. **Candidates**: the planner's top `candidates` (12) single-legion moves
   plus "done moving". The planner's own choice goes first.
2. **Rollouts**: each candidate is applied, then the game is played on for
   `horizon` player-turns (1 from 16 December, E041; 3 before), `rollouts` times (16;
   128 under `strong()`):
   - every player, the mover's remaining legions included, follows the
     one-turn planner (`policy_`, a `MasterAi` with `rollouts = 0`);
   - battles are settled at once: as one of the estimator's own cached
     playouts ended if it has played that setup (`replay_battle`), else by
     a draw from the battle model's eight classes (`sample_battle`);
   - dice come from streams named by turn and land, so rollout *k* of
     every candidate sees the same luck everywhere else (common random
     numbers);
   - hidden: rollout *k* of every candidate fills in the unseen legions
     the same way, each *k* differently (`redraw`).
3. **Judge**: the mover's chance of winning at the end (`judge` → the
   network of §3.3).
4. **Choice**: a candidate replaces the planner's choice only if its mean
   paired gain exceeds `doubt` (1) standard errors. Candidates clearly
   behind stop early (`race`). An attack by the Titan's own legion must
   beat the best other move by `titan_doubt` errors (`strong()` only).

This is **rollout policy improvement, one decision deep**: not a tree, and
not a plan. What it buys is that threats, tempo and blocking need no
formula — they show up in the rollouts if the planner policy happens to
play them out.

What has been measured about it (§6.4), because it constrains every idea
for improving it:

- Without the paired doubt threshold, looking further ahead played worse.
- Depth needs rollouts to pay for its noise: 4 turns wins only from 64
  rollouts, 6 and 9 turns never.
- A *stronger* rollout policy (a learned move scorer) and a *noisier* one
  both made the root decision worse; the planner's errors cancel in paired
  differences (simulation balancing). The one change to the policy that
  helped is truer battle estimates inside it (`policy_playouts`).
- No model, with or without the board in view, has learned to rank
  candidates as the lookahead does.
- Who fights the real battles matters four times more than any lookahead
  setting.

### 3.3 The position judge (`ai/standing_net`)

Each legion is a token: creature counts, what it could muster where it
stands, terrain, Titan power, and three numbers of its ground summed over
the six rolls (lands it could go to, rolls that end where it could muster,
rolls that end in the Mountains or Tundra). Two layers of attention between
all legions on the board, each pair biased by six facts: rolls out of six
that carry A onto B and B onto A, the battle model's chance that A wins
attacking B and B attacking A, same owner, same legion. Tokens are summed
by player; a head turns (own sum, others' sum, score, legion count, turns
until it moves) into a score, softmax over living players. About 50,000
weights, a hand-written forward pass over generated tables.

Fitted (`train/standing_net.py --extras --lam 0.7`) to positions written by
`game_sim --record-net`: first to the **winner**, then half as long again
towards a smoother target that mixes the winner with the network's own
answer on the game's later positions. The built-in one (16 December) is
`gen2.net` (from 17 December; E053: +7.0 over `all.net`), fitted to 290,000 games by the player that looks one turn ahead. It replaced `all.net` (from 16 December; E030: +2.3 over E027's `B-g12.net`, which it replaced), fitted to 676,000 games. B-g12 itself beat the judge of 2
December 35.1 to 30.9 with three players and 51.7 to 46.0 with two
(E028). What made it was the inputs, the target and the number of games;
rounds of self-play added nothing more games would not have (E028).
`--load FILE` writes a saved network as the built-in tables; `game_sim
--net FILE` (`+n` seats) and `--net-base FILE` field others.

It still has no input for what stands *between* two legions other than
through the reach counts, and the hand terms for territory and mobility in
the planner still earn their place beside it (E028).

### 3.4 Splits, musters, fleeing

A seven is split as a fixed recipe says (it sheds its two least valuable
creatures) unless the lookahead's rollouts say holding it together is
surely better (`split_judge`, on from 16 December: 37.1 against 28.0,
E029). Musters and fleeing are fixed recipes (§6.4, §6.7). (Choosing *which* split by rollout, with the old judge, was no better
than the recipe.) Fleeing by formula gives up
too easily; `flee_battle = 2` (lookahead that fights the battle in every
rollout) loses a sixth as much and is on under `strong()`.

## 4. Battles

- **Playing** (`BattleAi`, §6.2). Strikes: forced ones first, the rest by
  an exact expectimax over targets and carries. Maneuvers: the *fast*
  player places creatures one at a time on the best-evaluated hex, trying
  several move orders; the *light*/*deep* players generate such plans in
  several styles and judge the best 12 by 4/16 playouts to the end on the
  same dice. Hand-weighted evaluation (`BattleWeights`), with two special
  terms that keep a defending Titan cornered behind its guards.
- **Estimating** (`BattleEstimator`, §6.3). 16 playouts by quick one-ply
  players, cached by setup; returns win chances, points, value left on each
  side, Titan deaths. With `may_hold` the defender may also stand back and
  wait out the clock, and gets whichever is better for it. Eight playout
  endings are kept per setup for the lookahead to replay.
- **Model** (`battle_model`). A small network fitted to battles from real
  games: a distribution over eight outcome classes. Instant; the weaker
  estimator. Used by `model` players and for rollout battles nobody has
  estimated.
- **Stakes.** Before a real battle the masterboard player tells the battle
  player what each creature is worth: how much its owner's standing moves
  if that creature is removed (`MasterAi::stakes`).

## 5. Hidden information

`LegionTracker` keeps per-legion bounds on each creature plus each
player's known total across unseen legions, updated from every action
(`observe`). `sample()` draws a full position consistent with it, lords in
the tallest legions. The hidden player plans on one draw per turn, judges
attacks over 8 draws, and gives every rollout its own draw. Nothing in the
AI values *keeping* something hidden or finding something out (§6.7).

## 6. Configurations

| | Default (self-play) | `MasterAiConfig::strong()` (GUI) |
|---|---|---|
| Rollouts × horizon | 16 × 1 | 128 × 1 |
| Battle player | light (4 playouts) | deep (16, formations) |
| Rollout policy's battle estimates | model | playouts (`policy_playouts`) |
| Flee | lookahead, battle drawn by the quick players (`flee_battle = 1`) | lookahead, battle fought (`flee_battle = 2`) |
| This turn's battles in rollouts | replayed/drawn | fought by quick players (`attack_battle = 1`) |
| Titan attacks | like any | must be sure (`titan_doubt = 2`) |
| Time per player-turn | ~70 ms | ~1–2 s |

## 7. Measuring a change

The rule throughout the design history and `experiments/`: a change is kept only if it wins in whole
games, by two standard errors, both as one seat against two and as two
against one.

```
build/release/game_sim --players model+r+x,model+r,model+r --games 3000 --x name=value
build/release/game_sim --strong ...            # every seat on strong()
build/release/game_sim --explain FILE --at N   # one position from a saved game, as its player saw it:
                                               # every candidate's planner score and rollout gain
```

Player marks: `+r` lookahead, `+h` hidden, `+x` the change under trial
(`config.experiment` / `--x`), `+l` linear judge, `+n` a network from a
file, `+o`/`+0` opening trials. `--record-net`, `--record-moves`,
`--record-battles`, `--record-flee` write training and evaluation data.

Self-play has a known blind spot (§6.7, end): every seat is the same AI,
so what a careful human punishes — an overextended Titan, an ungarrisoned
route — costs nothing there. Positions from games against people
(`--explain` on a GUI snapshot) are the other test.

## 8. What the masterboard play cannot do, and why

Each of these follows from the structure above rather than from a weight.

1. **No joint moves.** A candidate is one legion's move. Two moves that
   are each worthless alone and good together (a blocker steps into a
   route *and* a hunter comes up behind) are never a candidate: the first
   scores ≤ 0 in the planner, so it is never proposed, and if it were, the
   rollout would continue with a planner that does not know to play the
   second. The mover's turn is a joint action over all its legions under
   one roll, and it is searched as a sequence of independent greedy picks.
   *Since 14 December the lookahead decides a movement phase as a whole
   (`joint`, on by default; [E002](experiments/E002-joint-turns.md)): its
   candidates are the planner's turn and that turn with one legion made
   to take another of its best moves or to stay, improved over three
   rounds, the most important legions first. Worth one to two points a
   seat. It still proposes nothing the planner does not rate: pairs of
   moves found this way added nothing.*
2. **Own legions do not interact in the score.** `rank_moves` has terms
   for the legion, the land and the enemies. It has none for another of
   the mover's legions: not "this move shuts an enemy's escape", not "this
   legion screens the Titan's", not "these two together cover each
   other". Exposure is computed per legion as if it stood alone (apart
   from blocking that already exists on the board through
   `lands_entered`).
3. **Enemy mobility is never valued.** Exposure counts enemy rolls that
   reach *me*. Nothing counts the rolls an enemy legion has that go
   anywhere safe or useful, so cutting those down (a trap) is worth
   nothing, and an enemy Titan with one way out looks the same as one with
   six.
4. **A blocker is priced as a loss.** A weak legion left in an enemy's
   path is charged its full exposure. That it forces the enemy to stop,
   fight on that terrain, reveal itself, spend its move, and end the turn
   where a second legion can reach it is invisible to the planner, and
   visible to the lookahead only if the follow-up fits inside the horizon
   *and* the planner policy makes it.
5. **No land has value.** The only worth of a land is the recruit it
   offers this turn and the danger on it. Position — the inner ring's
   reach, the lands a legion can get to on most rolls, towers as refuges,
   being ahead of or behind an enemy on a one-way track — is not a term,
   and not an input to the judge.
6. **Horizon.** One player-turn (three until E041: under the judge fitted by self-play, asking it sooner is better). A trap, a
   march to the centre or a tall legion's two-round climb to a better
   recruiter pays off later than that, and the judge at the horizon was
   trained on games in which nobody did such things, so it cannot credit a
   half-finished one.
7. **Fixed splits and musters.** When and what to split decides how many
   blockers and scouts there are; it is a recipe, outside the lookahead.

The measured dead ends matter here: more depth, a learned or stronger
rollout policy, reweighting the planner's terms and collaboration terms
have all been tried and did not help (§6.4, §6.8). Improvements have to
change *what is proposed* (joint and purposeful candidates) or *what the
judge can see* (mobility, enclosure, position), not turn the existing
knobs.
