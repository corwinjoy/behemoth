# Experiments

**The files of E001 to E159 were removed on 29 December 2026** at the user's word; [OVERVIEW.md](OVERVIEW.md) summarises them. They are in git history: `git show ac3ae15:docs/experiments/E084-tree.md`, or `git ls-tree --name-only ac3ae15 docs/experiments/` for the list. Their raw logs are still in `results/`. Links to those files below and in other documents no longer open.

Where trials of the AI are planned and recorded, so that nothing is tried
twice and the next thing to try is always written down.

| File | Is |
|---|---|
| [PLAN.md](PLAN.md) | What we are trying to fix, the queue of experiments in order, and which machine each is for |
| `Ennn-name.md` | One experiment: question, change, commands, results, verdict |
| `results/` | The raw result lines of every trial (`tools/trial.sh` appends them) |
| [BIG_MACHINE.md](BIG_MACHINE.md) | Instructions and the queue for the number-crunching machine |
| this file | How to run and record one; the ledger of everything tried |
| [OVERVIEW.md](OVERVIEW.md) | 29 December: everything tried, what worked and why, against the strategy guides, the gaps a person still shows, what is left |
| [/CLAUDE.md](../../CLAUDE.md) | Which kind of test to use for which change, and how to read it |

Background: [../AI.md](../AI.md) (how the AI works),
[../MASTERBOARD_RESEARCH.md](../MASTERBOARD_RESEARCH.md) (literature),
[../design/history/](../design/history/README.md) (the notebook up to December 2026; its
trials are indexed at the bottom of this file and stay where they are).

## Running one

1. **Write the file first** (`Ennn-name.md`, next free number, template
   below) with the question and what result would mean what. Add its row
   to the ledger as *planned*.
2. **Put the change behind a config field**, off by default, settable
   with `game_sim --x name=value`.
3. **Small run here** (the laptop, 16 threads): enough to see that it
   works and whether it is hopeless. `model+r` seats at 16 rollouts take
   about 4 processor-seconds a game: 3,000 games in a quarter of an hour,
   one seat's share ± 0.9.

       tools/trial.sh E002-joint "joint=2" 3000      # appends to results/E002-joint.log

4. **Big run on the other machine** when the small one is not clearly
   negative: the real players (`ai+r+h`, hidden, playout estimates),
   more games, both line-ups, and `--strong` if it is meant for the GUI.
   The experiment file lists the exact commands under *Big run*; results
   come back in `results/` and under *Big run* in the file ([BIG_MACHINE.md](BIG_MACHINE.md)).
5. **Position suites** as well as self-play, for anything about plans:
   self-play opponents are the same AI and do not punish what a person
   does (design/history §6.7). `tests/positions/` holds positions from games
   against people; `game_sim --review GAME` makes more.
6. **Verdict** in the file and the ledger: *kept* (on by default),
   *kept off* (works, too slow or unproven: stays as an option),
   *dropped* (code removed; the commit that had it is named),
   *open* (inconclusive: say what would settle it).

The keep rule: its seat ahead by two standard errors alone, and the plain
seat behind when alone. A change that is level in self-play may still be
kept if it fixes positions in the suite and costs nothing; say so.

### Template

```
# Ennn — title
Status: planned | running | kept | kept off | dropped | open      Date:

## Question
One or two sentences, and the weakness (PLAN.md) it is aimed at.

## Change
What the code does differently; the config field; the commit.

## Expectation
What result would mean keep, drop, or look further.

## Small run
Command, then the result lines, then one sentence.

## Big run
Commands for the other machine. Results when they come back.

## Verdict
```

## Ledger

### This series

| # | Experiment | Status | Result |
|---|---|---|---|
| [E001](E001-review-ethan1.md) | A human's game gone over turn by turn against the AI's choices (`game_sim --review`) | done | The AI marks the winner's play 64 thousandths a turn below its own; found a bait, a Titan attack that lost the game (planner's top move, +272) and a hunt it would not make. 18 positions |
| [E014](E014-play-reports.md) | Five choices questioned by the user in the 13 December game: a Tower muster, an Angel summoned out of the Titan's legion, a blocker moved off, Warbears thrown away in a battle, a split before an attack | open; game trials queued | Tower muster rule on (`muster_set`, level); `titan_keeps` back and on at 5; `recruiter` (off) keeps or kills recruiters in the forced battle (1.07 Warbears kept → 1.67 for the attacker, → 0.75 against a defender using it), game trials queued; `block`, `split_check` (off) change nothing at their positions |
| [E013](E013-gargoyles-together.md) | One player keeps the Gargoyles together against a field that splits them, 3 to 6 players (the user's theory; the opening study drew every split at random) | big run in | loses at every count: with the Angel −6.1 / −3.8 / −2.8 / −2.6 points at 3 / 4 / 5 / 6 players, with the Titan −3.1 / −2.2 / −1.8 / −0.4 (20,000 games each); but the AI does not play the edge plan the theory rests on |
| [E012](E012-mined-positions.md) | Benchmark positions mined from three-player self-play: where a shallow and a deep player's turns differ, both played out (`game_sim --mine`, `tools/mine.py`) | method kept; mining at scale queued | 16 against 64 rollouts: nothing in 26 positions. The planner against the lookahead: 8 of 42 found, 7 real at 3,000 games, 4 labelled (benchmark now 9 positions, standard player 58%). Two of the lookahead's mistakes are a candidate offered at every step getting through on one standard error (ending the movement; a hopeless attack): `stop_doubt` and `doubt` queued |
| [E004](E004-support.md) | The planner values support (a legion my others can reach is dearer to attack; a move is credited with the risk it takes off them) and ground (next turn's muster from a land): `support`, `ground` | running | `support=1` makes the planner find the covering move at g43 (benchmark 70% to 80%); whole games running |
| [E010](E010-splits-by-context.md) | Splits by context: three of a kind shed from a seven, a six splitting, only where neither half is in danger (`split_safe`, `split_six`) | big run in; not kept | three of a kind from a seven about a point behind (lone trial seat 31.6 / 31.7 / 31.1 at three settings, 6,000 games); a six splitting where safe four to six points behind even at the strictest test (28.3 / 27.5 / 26.9) |
| [E011](E011-position-benchmark.md) | A benchmark of positions verified by playing them out (`tools/position_study.py`, `tools/bench.py`); first use: `decisive` | running | three positions from Ethan1 with gaps of 47, 17 and 11 points; at 578 the lookahead overrules the planner and leaves a thin Titan legion in reach; `decisive=1` mends it there (25% to 100%; 41% to 85% played out), level in whole two-player games so far |
| [E003](E003-remnant-and-hunt.md) | The remnant after a win and the hunt for it: games played out from positions (`game_sim --from`); `titan_keeps`, `hunt`, `prospect` | running | at the bait, attacking (Red wins 32%) beats holding (25%) between two AIs; but the win that left Titan and Angel is a 12% position: the spread of what a win leaves is the thing to charge for. First numbers withdrawn (a fault in `--from`) |
| [E002](E002-joint-turns.md) | Whole-turn candidates: pairs of moves the planner would not make singly; rounds; pairs among the most important legions only | **on by default** (14 December) | with rounds and the ranking, one to two points a seat over an even 32.5 (lone +x 33.8, lone plain 31.3 at 12,000 games); pairs add nothing (`joint=1`: 34.1 / 30.0); no cost in time; confirming run queued (item 17) |

**Settings whose code is gone** (14 December cleanup; the write-ups and
git history keep them): `titan_keeps` (E003, level), the pairs of
`joint=2` (E002, no gain), `bold_*` and `peace_*` (§6.9, level or
worse). A `--x` of one of these is now an unknown weight.

15 December, likewise, each with the result that dropped it: `angel_into`
(E014: ahead at no share), `reach2` (E014: far behind in the risk, behind
with `angel_into`), `hunt_angel` (E014: 31.6), `recruiter` (E014: 30.6 to
19.3), `block` (E014: nothing at the position it was for), `support`
(E004: not ahead, at 2 behind), `prospect` (E003: 32.5 to 31.4),
`stop_doubt` (E012: level, changes no turn on the mined positions),
`split_safe`, `split_six` (E010: behind) and `split_check` (E014: level at
its position). Kept, though off: `hunt` and `decisive` /
`policy_decisive`, the only cures of two benchmark positions (499, 578).
`titan_keeps` is back and on (5).

### Before this series (in docs/design/history/, by section)

Share of games is the trial seat's, three players, level 33.3 unless said.

| Topic | Tried | Outcome | Where |
|---|---|---|---|
| Lookahead | Paired doubt threshold (1 standard error) | kept: 41 → 64% against planners | §6.4 |
| | Common random numbers by turn and land | kept: 46 → 51% | §6.4 |
| | 12 candidates instead of 6 | kept: +2.9 from 12 rollouts up | §6.4 |
| | Horizon 4, 6, 9 | 4 pays from 64 rollouts (`strong()`); 6 and 9 never | §6.4 |
| | 128 rollouts for `strong()` | kept: +5 over 64; 256 no better | §6.4 |
| | Racing (stop hopeless candidates early) | kept: 1.3x faster, level | §6.4 |
| | Splits chosen by rollout | dropped: 41.5 against 43.0 | §6.4 |
| Rollout policy | Learned move scorer as the policy | dropped: −1.9 (stronger alone, worse in rollouts) | §6.4 |
| | Network as one-ply move judge | dropped: 8.8% | §6.4 |
| | Moves drawn by softmax | dropped: −4.0 | §6.4 |
| | Other split rules (six-high, shed three, at five, never) | dropped: all far behind | §6.4 |
| | Refit of the planner's weights to the lookahead (linear, network, with the board) | dropped: none ranks better than the planner | §6.4 |
| | Playout battle estimates inside the policy (`policy_playouts`) | kept off (on in `strong()`): +2.8, 5x the time | §6.4 |
| Battles in games | Deep battle player for real battles | kept in `strong()`: +36 | §6.4 |
| | Light player (4 playouts x 12) | kept as default: +27 for 1.4x | §6.4 |
| | `healthy` = 0 | kept: +2.8 to +4.4 | §6.2 |
| | `threat` 0 or 0.2 | unconfirmed (trial was a hybrid) | §6.2 |
| | Titan danger and exposure terms in battle | kept: attackers' wins on a defending Titan 41 → 18% | §6.2 |
| Planner weights | Coordinate search of the five weights | flat; only `caution` 0.7 kept (+1) | §6.5 |
| | Titan-loss cost 750 to 6,000; `caution` 0.35 to 1.4 | level | §6.7, §6.9 |
| | `titan_kill` by p instead of p², or 1,000 | level | §6.7 |
| | Early boldness, early peace (`bold_*`, `peace_*`) | level or worse; kept off | §6.9 |
| | Ganging up on the leader (`gang`) | dropped: the lookahead already does it | §6.8 |
| Judge | Linear standing instead of share of worth | kept: 57 → 64% | §6.5 |
| | Summed-legion network | level with linear; superseded | §6.5 |
| | Attention network with reach biases | kept: 36 → 50% head to head | §6.5 |
| | One round of self-improvement; later retrains | first retrain +2 to +4; the last gained nothing | §6.5 |
| | Caretaker stacks as planner terms or network inputs | dropped: worse or level | §6.5 |
| Openings | Split, mulligan, first-turn 6 by two million games | kept: 36.1% against the old opening | §6.6 |
| Hidden play | A draw per rollout (`redraw`) | kept: +1.5 | §6.7 |
| | Split habits in the draws (`habit`, `trust`) | dropped for play (better guesses, no better play); GUI uses them | §6.7 |
| | Lords drawn into the tallest legions | kept; not measured in self-play | §6.7 |
| | Attacks judged over 8 draws (`belief_draws`) | kept: +1.8 | §6.7 |
| | `titan_doubt` 2 | kept off (on in `strong()`); not measured | §6.7 |
| Battles in rollouts | Replay the estimator's own playouts (`sampled_battles`) | kept: +3.5 | §6.7 |
| | Fight this turn's battles in rollouts (`attack_battle`) | 2: +4 but 20x the time, dropped; 1: on in `strong()`, not measured | §6.7 |
| | Fight only Titan battles; estimate later battles too | dropped: level | §6.7 |
| | Defender may stand back in estimates (`may_hold`) | on for the GUI; not measured | §6.7 |
| Fleeing | Lookahead fights the battle at a flee choice (`flee_battle` 1, 2) | kept off (2 on in `strong()`): passes; gives up a sixth of the formula's loss | §6.7 |
| | Replay a hopeless defence before standing (`flee_playouts`) | dropped | §6.7 |
| Titan safety | Exposure by the battle model (`danger`) | dropped: level | §6.7 |
| | Exposure of the remnant after an attack (`remnant_risk`) | dropped: level in self-play (see PLAN: retry on human positions) | §6.7 |
| | Other battles drawn like played ones (`fuzzy_battles`) | dropped: +1 at most | §6.7 |
| Speed | Reach once per decision, transposed network, and the rest | kept: 284 → 69 ms a player-turn | §6.4 |
| | GPU or batching for the network | not worth it at this size | §6.4 |

15 December, second pass: `feeds`, `split_waits`, `attack_line`, `line400`, `alone`, `split_calm`, `split_rung`, `teleport_risk`, `full_flee`, `third_cyclops` (E016 to E018, STRATEGY_IDEAS.md) were level or behind and their code is gone.
