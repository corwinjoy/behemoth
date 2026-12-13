# Coordinating legions: research and a plan

December 2026. The question: the masterboard AI moves one legion at a
time and has no plans that need two legions (a blocker and a hunter, a
screen for the Titan) and no sense of position (the centre, mobility).
What does the literature offer, and what should be tried here, in what
order? `AI.md` §8 says why the current structure cannot do these things;
this document is about what to do.

Nothing here is built or measured yet. Part 1 is what a literature search
found (104 agents, 22 sources read, 25 claims checked by three independent
verifiers each, 24 upheld); Part 2 is design inference from it and from
the code, and is marked as such.

## 1. What the literature says

### 1.1 Verified findings

| # | Finding | Source | Confidence |
|---|---|---|---|
| 1 | **Search whole turns, not single actions.** In Hero Academy (5 actions a turn), evolving the whole turn's action vector (Online Evolutionary Planning) won 90% against greedy one-action-at-a-time and 98% against plain MCTS, which was no better than greedy. The edge over tree search grows with the number of actions per turn. | Justesen et al., IEEE ToG 2018 | high |
| 2 | **Naive Sampling.** Treat the joint move as a combinatorial bandit: one small bandit per unit proposes, one bandit over the joint moves tried so far chooses. It assumes value is roughly a sum over units only to *propose*; whole joint moves are what get evaluated. Beat other samplers as branching grew. | Ontañón, JAIR 2017 | high |
| 3 | **Coordination graphs.** Write a joint move's score as per-unit terms plus terms for *pairs* that interact; max-plus picks each unit's action at a cost linear in units and pairs. Factored-Value MCTS uses state-dependent pairs (only units that interact now). | Kok & Vlassis, JMLR 2006; Choudhury et al., AAMAS 2021 | medium for our use |
| 4 | **Hand pruning of the joint space works.** In a turn-based wargame (TUBSTAP), a fixed unit order, a few moves per unit and a cap on how many units vary beat the top two MCTS entrants 74% and 78%. | TUBSTAP paper (JAIST repository) | medium |
| 5 | **Rollouts cut short by a learned value** are the best-supported evaluator (backgammon: error per move down by 4.8 to 6.6 times). This is what Behemoth already does. | Tesauro & Galperin, NeurIPS 1996 | high |
| 6 | **Spend rollouts adaptively at the root.** Sequential Halving (give every candidate a few, drop the worse half, repeat) matched or beat UCB as a flat root chooser in hidden-information games at small budgets; statistical pruning did the same job in backgammon. | Sequential Halving paper (Cazenave's group); Tesauro & Galperin 1996; Danihelka et al., ICLR 2022 | high |
| 7 | **With hidden information, deeper trees add little over flat sampling at the root**, and more determinized rollouts plateau; a learned value is what moved the ceiling. | the same Sequential Halving paper; Schmid et al. 2021 | medium |
| 8 | In Catan (4 players, dice), a move prior from *local* features added to the search helped (60%). Thin evidence. | Cazenave et al. | low |

Findings 5 and 7 agree with what `design/history` §6.4 measured: depth buys
noise, the judge matters, the rollout policy should be left alone.
Finding 8 is outranked by our own result that no learned scorer predicts
the lookahead's preferences.

### 1.2 What was not found

- **Nothing verified on Titan itself.** Colossus documents no algorithm for
  its AIs and calls them "not-quite-ready-for-prime-time"; to learn what
  `RationalAI` does one has to read its source (there is a checkout in
  `gui/.tools/colossus`).
- **Nothing verified on influence maps, mobility or territory control** in
  comparable games, nor on value-network features for blocking or
  encirclement. Centre control and trap recognition below are inference.
- **Every measured gain is from a two-player, deterministic or
  perfect-information game.** None is from three or more players with dice
  and hidden contents at 16 to 128 rollouts. All of it transfers by
  analogy.
- Battle for Wesnoth's shipped AI is the same greedy loop as our planner
  (score every action, do the best, re-score), with positional play as a
  low-priority "move toward targets" action: no joint search there either.

### 1.3 Human lore (unverified: forum posts and one players' guide)

From David desJardins' guidelines and a 1999 rec.games.board thread of
experienced players. Thin, but it is all there is, and it points the same
way as the complaint:

- "It's a great advantage if you *control* an area of the board" rather
  than spreading stacks; stacks moving together (a "freight train") make
  the outer ring safe. Strength is a property of the group.
- Good places are in or next to a Tower, and wherever a stack has several
  ways on. "Don't make that final move that traps you": move choice looks
  at where the legion can go on later rolls.
- "Don't make an attack if it would leave you with only one strong
  stack": an attack is judged by what it does to the whole set of legions.
- Titan hunting is opportunistic: attack when it can be beaten at
  acceptable cost; do not march across the board for it at the cost of
  recruiting.
- Keep the Angels and Warlocks with the Titan. Splitting 5-2, and only
  legions that can improve (the AI's rule already).
- A rules variant exists to stop "hogging the Center", so people do play
  for it.

The General (Avalon Hill's magazine; Vol. 24 No. 5, 26 No. 4, 29 No. 5,
31 No. 6, scans on archive.org) has the published strategy articles and
was not read. Worth an hour by hand.

### 1.4 One warning that applies directly

Methods 2 and 3 propose joint moves whose *parts* look good. A blocker or
a bait is, by construction, a move that looks bad alone. Sampling will
almost never propose it. It has to be proposed on purpose, by a pair term
or a plan-level generator (§2.3 below).

## 2. A plan for Behemoth (inference)

The literature's common thread, and our own measurements, say the same
thing: keep the rollouts, the planner-as-policy and the paired comparison;
change **what is put in front of them**. In order, cheapest and most
informative first. Each step is a trial under the usual rule
(`CONTRIBUTING.md`).

### 2.0 First, two diagnostics (a day; no new AI)

1. **Can the judge see a trap at all?** Set up five to ten positions by
   hand (GUI snapshots) where a two-legion plan is clearly right: a
   blocker that shuts an enemy Titan's way out with a strong legion behind
   it; a screen in front of our own Titan. Apply the joint move by hand
   and compare it with the planner's turn by the existing rollouts
   (`best_position` takes any set of positions). If the joint move does
   not come out ahead, the limit is the horizon or the network, and steps
   2.1 to 2.3 cannot help until 2.4 does. With three players a horizon of
   3 reaches our own next turn; with four or more it does not.
2. **How often does a joint move beat the greedy turn?** In self-play, at
   each turn, evaluate the planner's whole turn against a few hundred
   random variations of it at many rollouts, and record how often and by
   how much something wins by two standard errors. This is the size of
   the prize, and a data set for step 2.3.

These positions become a regression suite, the masterboard's counterpart
of `tests/scenarios`. Self-play alone will not show the gain: opponents
that never trap do not punish a player that cannot be trapped (§6.7's
blind spot).

### 2.1 Whole-turn candidates (the main change)

Today the lookahead runs once per legion move: 12 single moves, the rest
of the turn left to the planner. Instead, once per movement phase:

- A **candidate is a whole turn**: a destination (or "stay") for every
  legion, applied in order until done. `best_position` already compares
  positions, so the judge needs no change.
- Candidate 0 is the planner's greedy turn, and stays the one to beat by
  `doubt` standard errors (the measured essential, §6.4).
- Generators, cheapest first:
  1. *One legion differs*: for each legion, its top few other
     destinations, the rest re-planned greedily around it. This is about
     what is searched today, in one decision instead of several.
  2. *Two legions differ*, only for pairs that interact on this roll
     (§2.2).
  3. *Mutation*: change one legion's destination in the best candidates
     so far and re-plan the rest (finding 1). A few rounds.
  4. *Plans* (§2.3).
- Following finding 4, only legions that can reach or be reached by an
  enemy this round need vary; the others take the planner's move.

Cost is about what it is now: one decision of 40 to 60 candidates
instead of five to twelve decisions of 13.

### 2.2 Pair terms in the planner (cheap, and feeds 2.1)

The planner's score has no term linking two of the mover's legions. Three
to add, each computable from `Reach`/`lands_entered`, each a config weight
to be measured:

- **Screening**: score a move by the change in exposure of *all* the
  mover's legions, not only the one moving. A legion that steps into an
  enemy's path lowers the Titan legion's exposure; today that is credited
  to nobody. (Exposure already honours blockers that are on the board; it
  is only the credit for becoming one that is missing.)
- **Follow-up**: for an enemy legion that one of ours would beat, the
  chance that it is still in our reach on our next turn: over its six
  rolls, the share of its moves that end where our strong legion's rolls
  reach. A move that raises this (closing a way out, or coming up
  behind) is credited `titan_kill`-style value times the gain.
- **Enemy mobility**: the number of an enemy Titan legion's rolls with a
  move that is not into a losing fight. Cutting it is worth something;
  today it is worth nothing.

These are the "edges" of finding 3. They need not be accurate: their job
is to get the right joint moves *proposed*; the rollouts decide.

### 2.3 Plan-level candidates

Generators that build a joint move for a purpose, to answer §1.4:

- **Trap**: for each enemy legion we could beat (a Titan's first), take
  the lands it can reach on each roll; choose our moves to put a legion it
  must stop at, or cannot beat, on as many of those as possible, and a
  legion that beats it within reach of the rest.
- **Screen**: for our Titan's legion, the lands through which the enemies
  that beat it must pass; put the cheapest legions there.
- **Hold**: move as a group: prefer destinations that keep legions
  within mutual support (one of ours can reach the land the other stands
  on), the "freight train" of §1.3.

Each yields a handful of candidates per turn. They cost nothing when they
do not apply.

### 2.4 Position in the judge and the planner

No evidence was found; these follow from the lore and from what the
network cannot see (`AI.md` §3.3). Per-legion inputs, all from the
engine's movement code:

- rolls (of six) on which the legion has any move; distinct lands it can
  reach; the best recruit it can reach on each roll, averaged (the
  "muster potential" of the original §6.4 plan, never built: the planner
  values only this turn's recruit);
- rolls on which an enemy that beats it reaches it, and rolls on which it
  can get out of every such enemy's reach;
- whether it stands in a Tower, on the inner ring, or on a one-way track
  with a single exit.

Expect nothing from adding these alone: the stacks inputs of §6.5 got
weights near zero because nothing in the training games turned on them.
They can only be learned from games in which the plans of §2.1 to §2.3
are played. So: whole-turn candidates first, fresh self-play with them,
then the features, then retrain. That is one round of the loop §6.5
already ran.

The same quantities as planner terms (mobility of the destination, muster
potential) are cheap to try at once, with `--x`.

### 2.5 Spending rollouts (after 2.1)

With 40 to 60 candidates instead of 13, replace "all rollouts for each,
with racing" by Sequential Halving on the same common random numbers
(finding 6): every candidate gets a few rollouts, the worse half is
dropped, the rest get more. Keep the final test against the planner's
turn at `doubt` standard errors on the full count.

### 2.6 Not recommended

- Deeper search or a tree over the opponents' replies (finding 7, §6.4).
- A stronger or learned rollout policy (§6.4, measured twice).
- Public-belief search in the style of Player of Games: it enumerates
  information states and needs far more compute than we have.
- A policy head trained to imitate the lookahead: §6.4 found its
  preferences are not learnable from the position.

### 2.7 What could make this fail

- The prize may be small (diagnostic 2 says how small) in self-play and
  only show against people. Then the test suite of 2.0 is the measure.
- Pair terms and plans add knobs, and every hand weight so far has sat on
  a flat optimum. Their job here is proposal, not evaluation, which is
  why that matters less.
- With four or more players our own next turn lies beyond a horizon of 3:
  a trap's payoff is then left to the network, which has never seen one.

## Sources

- Justesen, Mahlmann, Risi, Togelius. *Playing Multi-Action Adversarial Games: Online Evolutionary Planning versus Tree Search.* <https://njustesen.github.io/njustesen/publications/justesen2017playing.pdf>
- Ontañón. *Combinatorial Multi-armed Bandits for Real-Time Strategy Games.* <https://arxiv.org/pdf/1710.04805>
- Kok, Vlassis. *Collaborative Multiagent Reinforcement Learning by Payoff Propagation.* <https://jmlr.org/papers/v7/kok06a.html>
- Choudhury et al. *Scalable Anytime Planning for Multi-Agent MDPs.* <https://arxiv.org/abs/2101.04788>
- Forward pruning for alpha-beta in the turn-based strategy game TUBSTAP (JAIST repository). <https://dspace.jaist.ac.jp/dspace/bitstream/10119/14276/1/22778.pdf>
- Tesauro, Galperin. *On-line Policy Improvement using Monte-Carlo Search.* <https://proceedings.neurips.cc/paper/1996/hash/996009f2374006606f4c0b0fda878af1-Abstract.html>
- Sequential Halving in partially observable games (Phantom Go, Go Fish, Lost Cities), from T. Cazenave's group. <https://www.lamsade.dauphine.fr/~cazenave/papers/po-hybrid.pdf>
- Danihelka et al. *Policy improvement by planning with Gumbel.* <https://iclr.cc/virtual/2022/poster/6418>
- Schmid et al. *Player of Games.* <https://arxiv.org/pdf/2112.03178v1>
- Cazenave et al. Deep Catan. <https://www.lamsade.dauphine.fr/~cazenave/papers/DeepCatan.pdf>
- Wesnoth RCA AI. <https://wiki.wesnoth.org/RCA_AI>
- desJardins. *Some Basic Guidelines for Titan Play.* <https://www.andrew.cmu.edu/user/gc00/reviews/titan.html>
- rec.games.board, "Titan - Tactics", 1999. <https://groups.google.com/g/rec.games.board/c/ZPztNV16o0w>
