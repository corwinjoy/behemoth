# E185: a growth credit - the single-legion muster problem as a potential in the lookahead

The user, 29 December: "Why is our masterboard algorithm so bad at long term planning? We keep trying to add ad-hoc
rules for mustering and legion movement. But, really, a better long term planner under uncertainty should be able to
get there?"

The diagnosis (OVERVIEW section 8): the lookahead plays a few turns with myopic players and asks a judge trained on
this AI's own games, so a plan whose later steps this AI does not make has no value at its first step; and the
earlier long-term values (`muster_future`, `hunt`, `route_entry`) sat in the move ranking, which does not steer the
real player (E183).

The method: most long-term planning on the masterboard is one legion's - where to go and what to muster, under dice.
`muster_ahead` already solves that by recursion over (land, contents, turns left): each turn the legion sees the
roll, stays or moves and musters what serves it best from there on, with the fitted creature values, the caretaker's
stock, the shedding at seven and a discount by the legion's chance of living (E154). `growth_credit` puts it into the
lookahead's comparison (`MasterAi::costly`) as a potential: a move that is not an attack is credited
`growth_credit` x (value of moving there and mustering the best creature - value of staying) / the mover's total
worth. `growth_depth` (4) is the turns looked ahead. It is the general form of `route_credit`, `jungle_rung`,
`centre_rung` and `cyclops_third`.

## Check on the saved games (`game_sim --review-centre`, the person's seats' positions, 30 games)

| Player at the person's positions | Took the best creature on offer (of 1,833) | When it was a high creature (of 400) | Approach to the centre a turn (Troll or Lion pair) | At an entry land, stays or goes in (of 146) |
|---|---|---|---|---|
| The person | 1,530 | 347 | +0.051 ± 0.006 | 123 |
| Default | 1,349 | 281 | +0.037 ± 0.005 | 100 |
| `route_credit=0.03` | 1,332 | 282 | +0.052 ± 0.005 | 110 |
| `growth_credit=0.25` | 1,409 | 303 | +0.039 ± 0.005 | 100 |
| `growth_credit=1` | 1,469 | 320 | +0.039 ± 0.005 | 98 |

A high creature: Behemoth, Serpent, Warbear, Minotaur, Giant, Dragon, Colossus, Griffon, Wyvern, Hydra, Unicorn.

- New: offered a high creature, the default declines it 30% of the time, the person 13%.
- The growth credit closes most of that (70% to 80%) and does not give the approach: at four turns the centre's
  later rungs are out of sight. The route credit gives the approach and not the taking.
- Depth 8 is not affordable as written (one saved game: over 47 minutes against 86 s at depth 6; the table is
  cleared at 400,000 entries and thrashes). Depth 6 and growth with route: see below.

Inert at 0 (`--diverge`, no lines); `growth_credit=0.5` changes 6 of 6 quick games. No slower in a three-game timing.

## Test

Changes moves in most games from the opening: a game trial, two seed sets.

| `growth_credit=1,growth_depth=6` | 1,461 | 317 | +0.040 ± 0.005 | 100 |
| `growth_credit=1,route_credit=0.03` | 1,451 | 312 | +0.046 ± 0.005 | 102 |

Depth 6 changes nothing; the two credits together give most of both behaviours. So the trial is `growth_credit=1`
on two seed sets, then with `route_credit=0.03` on the usual seeds (read beside E183's route credit alone):

    TRIAL_CHUNKS=2 tools/trial.sh E185-g1 "growth_credit=1" 1000 ai+r+h
    TRIAL_CHUNKS=2 tools/trial.sh E185-g1-s9 "growth_credit=1" 1000 ai+r+h --seed 9
    TRIAL_CHUNKS=2 tools/trial.sh E185-g1r "growth_credit=1,route_credit=0.03" 1000 ai+r+h

About 2.5 hours each. Ahead by two errors over the two seed sets: confirm at twice the games, then delete
`jungle_rung`, `centre_rung` and the muster rules it replaces if they add nothing on top. Level: the taking of high
creatures does not pay among these players; delete. Behind: delete.

## Results

### Big run (first machine)

Build 5c04c1d (native, link-time optimisation), 192 threads, started 00:59 UTC on 30 December.

**Mining** (`--diverge`, 400 games, seed 3): `growth_credit=1` differs from the default in all 400 games: 399 at
Move, 1 at Split; median turn 4 (1 to 19). 15 seconds.

**Trials**, 1,000 games a line-up, two parts each. Even is about 32.5; one share is ± 1.49, a margin ± 2.1.

| Trial | Line-up | Wins by seat | Lone seat's share | Seconds a game | Mean length |
|---|---|---|---|---|---|
| `E185-g1`, `growth_credit=1`, usual seeds | `+x,plain,plain` | 31.5 / 33.1 / 31.7 | 31.5 (the `growth_credit` seat) | 5.4 | 71 |
| | `+x,+x,plain` | 34.7 / 33.5 / 29.9 | 29.9 (the plain seat) | 6.0 | 69 to 70 |
| `E185-g1-s9`, `growth_credit=1`, `--seed 9` | `+x,plain,plain` | 33.8 / 34.2 / 28.8 | 33.8 (the `growth_credit` seat) | 4.6 | 71 |
| | `+x,+x,plain` | 31.6 / 33.2 / 32.3 | 32.3 (the plain seat) | 4.6 | 70 |
| `E185-g1r`, `growth_credit=1,route_credit=0.03`, usual seeds | `+x,plain,plain` | 36.1 / 31.4 / 29.8 | 36.1 (the seat with both credits) | 4.8 | 67 to 71 |
| | `+x,+x,plain` | 32.5 / 32.0 / 32.6 | 32.6 (the plain seat) | 5.4 | 67 to 71 |

Usual seeds: margin **+1.6 ± 2.1** (31.5 against 29.9). Parts took 2,948, 2,482, 2,523 and 3,429 seconds (11,401 in
all). Beside it, E184's `hunt_credit=0.002` trial of the same shape on build 321d5b8 ran at 4.8 and 4.9 seconds a
game (parts of 2,301 to 2,486 seconds); part times include each part's last straggler games.

`--seed 9`: margin **+1.5 ± 2.1** (33.8 against 32.3). Each line-up is one run of 1,000 games (4,580 and 4,630
seconds; 9,228 in all). The two seed sets together: **+1.55 ± 1.5**.

`growth_credit=1,route_credit=0.03`, usual seeds: margin **+3.5 ± 2.1** (36.1 against 32.6). Parts took 2,334,
2,475, 2,768 and 2,600 seconds (10,197 in all). In the second line-up the three seats are within 0.6 of one another.
Not repeated on seed 9 (the block does not ask for it).

All three trials played in full with no failures; the chain ended at 09:33 UTC on 30 December.

### E185b: the two credits together on seed 9 (first machine)

`TRIAL_CHUNKS=2 tools/trial.sh E185-g1r-s9 "growth_credit=1,route_credit=0.03" 1000 ai+r+h --seed 9`, 11:44 to 14:16
UTC on 30 December. The binary is the one built at f5c5ac5 for E189 (the block: no rebuild needed); the log's header
shows afa32b5, the head when it started. Each line-up is one run of 1,000 games.

| Line-up | Wins by seat | Lone seat's share | Seconds a game | Mean length |
|---|---|---|---|---|
| `+x,plain,plain` | 31.2 / 34.3 / 31.8 | 31.2 (the seat with both credits) | 4.5 | 71 |
| `+x,+x,plain` | 32.1 / 33.0 / 31.1 | 31.1 (the plain seat) | 4.6 | 69 |

`--seed 9`: margin **+0.1 ± 2.1** (31.2 against 31.1). With the usual seeds' +3.5 ± 2.1, the two seed sets together:
**+1.8 ± 1.5**.

## Verdict (laptop, 30 December)

**Level; deleted.** `growth_credit=1`: +1.55 ± 1.5 over both seed sets. With `route_credit=0.03`: +3.5 ± 2.1 on the
usual seeds, +0.1 ± 2.1 on seed 9, +1.8 ± 1.5 together. With the plan by dynamic programming (E186): +1.8 ± 1.5. With
the shed pair kept (E189): level from positions. Four readings of about +1.5 are what the usual seeds' skew and a
real effect of a point would both give; none is two errors. `growth_credit`, `growth_plan` and `growth_depth` are
removed. The study tools (`--muster-study`, `--plan-study`) stay.
