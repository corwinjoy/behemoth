# E186: the growth credit by dynamic programming over the board (`growth_plan`)

The user, 30 December: "can't we precompute the necessary moves via dynamic programming? We take an empty board,
certain piece combinations, then compute optimal moves from each location ... I think this could give us the depth
nudge we need and not lose speed. We then balance this ideal growth nudge vs risk depending on threatening legions
nearby." And: "worth precomputing here to see what it looks like, then we could likely trim the rule set."

E185's credit counts depth in turns, so a legion walking to the centre runs out of turns before the payoff; depth 6
changed nothing and depth 8 could not be run. `planned_growth` (ai/master_ai.cpp) solves the same single-legion
problem the other way: for one set of creatures, the value of standing on each of the 96 lands is the mean over the
six rolls of the best of staying, moving, or moving and mustering, found by sweeping to a fixed point. Travelling
costs only the discount (the legion's chance of living a turn, E154). Depth counts musters: each muster leads to
another set of creatures with its own table. Fitted creature values (E142), the caretaker's stock as which creatures
have run out, two cheapest shed at seven, no teleports, no other legions. Tables are made on demand and kept by
thread; no symmetry or stored file was needed (the saved-game review takes 64 to 69 s a game at 2, 3 or 4 musters,
as without it).

`growth_plan=N` (0: off) makes `growth_credit` use it, N musters ahead: a move that is not an attack is credited
`growth_credit` x (value of arriving and mustering the best there - value of standing where it is) / the mover's
total worth.

## What the tables say (`game_sim --plan-study "Creature ..."`, four musters, enemy 100; all 24 in `results/E186-plans.txt`)

| Legion | Musters on arriving | Best lands to stand on | Line |
|---|---|---|---|
| Lion Lion | Minotaur (Mountains), Lion (Desert), Ranger or Lion (Plains) | 1, 15, 29: 46.6 (mean 41.5) | Minotaur, Minotaur, Dragon, Dragon |
| Troll Troll | Warbear (Tundra), Ranger (Marsh), Troll (Swamp) | Towers, 8, 36: 45.1 (mean 40.9) | Warbear, Warbear, Giant, Giant |
| Cyclops Cyclops | Cyclops (Brush, Jungle) | Towers 50.0 (mean 47.3) | Cyclops, Behemoth, Behemoth, Serpent |
| Cyclops x3 | Gorgon (Brush), Behemoth (Jungle), Guardian (Tower) | 34, 13: 67 (mean 61.4) | Behemoth, Behemoth, Serpent, Serpent |
| Behemoth Cyclops Cyclops | Gorgon (Brush), Behemoth (Jungle) | 34, 13: 79 (mean 73) | Behemoth, Serpent, Serpent, Serpent |
| Warbear Warbear | Giant (Tundra), Unicorn (Woods) | 1, 15, 29: 82.4 (mean 60.8) | Giant, Giant, Colossus, Colossus |
| Minotaur Minotaur | Dragon (Mountains), Unicorn (Hills) | 8, 22, 36: 73.7 (mean 54.9) | Dragon, Dragon, Colossus, Colossus |
| Lion x3 | Griffon (Desert), Ranger (Plains), Guardian (Tower), Minotaur (Mountains) | even (57 against 52) | Griffon, Griffon, Hydra, Hydra |
| Angel Cyclops Cyclops Ranger Ranger | Cyclops (Brush, Jungle) | even | Cyclops, Behemoth |

Rules it gives without being told: the third Cyclops before the Gorgon, then Gorgon in the Brush and Behemoth in the
Jungle; centre legions (two Warbears, two Minotaurs) value the entry lands 20 points over an average land; a pair
of Lions or Trolls values them 5 over. It differs from the person on the Angel legion with two Rangers (it takes the
Cyclops, by little: each legion is priced alone).

## Check on the saved games (as E185's table)

| Player at the person's positions | Best creature on offer (of 1,833) | High creature (of 400) | Approach a turn (Troll or Lion pair) | At an entry land, stays or goes in (of 146) |
|---|---|---|---|---|
| The person | 1,530 | 347 | +0.051 ± 0.006 | 123 |
| Default | 1,349 | 281 | +0.037 ± 0.005 | 100 |
| `growth_credit=0.5,growth_plan=4` | 1,398 | 306 | +0.038 ± 0.005 | 101 |
| `growth_credit=1,growth_plan=4` | 1,402 | 301 | +0.037 ± 0.005 | 99 |
| `growth_credit=2,growth_plan=4` | 1,415 | 310 | +0.041 ± 0.005 | 101 |

It takes high creatures more (70% to 77%) and does not approach more: for a pair, the table's own 5 points for an
entry land is less than a Lion or a Ranger now. The person values the centre's line above what the fitted values
(Minotaur 16.1, Warbear 13.1) and the survival discount give it. Whether the table or the person is right is the
game trial's to say.

## Test

    TRIAL_CHUNKS=2 tools/trial.sh E186-p4 "growth_credit=1,growth_plan=4" 1000 ai+r+h
    TRIAL_CHUNKS=2 tools/trial.sh E186-p4-s9 "growth_credit=1,growth_plan=4" 1000 ai+r+h --seed 9

About 2.5 hours each. Read beside E185 (`growth_credit=1` by turns) and E183 (`route_credit`). Ahead by two errors
over both: confirm at twice the games, and the muster rules and rungs it covers are tested for deletion. Level or
behind: the plan stays as a study tool (`--plan-study`) for reading rules from; the setting is deleted.

## Results

Second machine (taken at the user's word, 30 December), build `6fd34c1`, tests passed; `--x
"growth_credit=1,growth_plan=4"` accepted (six games at `--rollouts 8`). No verdict. 1,000 games a line-up; shares
in %, each +- 1.49; a margin +- 2.1.

### Usual seeds (`results/E186-p4.log`, 10,068 s)

| Line-up | Seat 1 | Seat 2 | Seat 3 | Seconds a game |
|---|---|---|---|---|
| `+x`, plain, plain | **34.7** | 32.3 | 29.2 | 4.8 |
| `+x`, `+x`, plain | 31.1 | 33.5 | **31.6** | 5.3 |

Lone `+x` seat 34.7, lone plain seat 31.6: **+3.1 +- 2.1** (1.5 standard errors; the usual seeds favour the first
seat).

### Seed 9 (`results/E186-p4-s9.log`, 8,803 s)

| Line-up | Seat 1 | Seat 2 | Seat 3 | Seconds a game |
|---|---|---|---|---|
| `+x`, plain, plain | **31.9** | 31.7 | 34.0 | 4.8 |
| `+x`, `+x`, plain | 32.2 | 33.1 | **31.4** | 4.0 |

Lone `+x` seat 31.9, lone plain seat 31.4: **+0.5 +- 2.1**.

### Both runs together

Lone `+x` seat 33.3, lone plain seat 31.5, 2,000 games each: **+1.8 +- 1.5** (1.2 standard errors).

### Seconds a game beside E183's

Here 4.8 and 5.3 s a game in parts of 500 games on this machine (seed 9, one part of 1,000 a line-up: 4.8 and 4.0). E183's file so far gives 10.6 s a game for the first
500 games of its `route_credit=0.03` trial on the third machine. Another machine and build, so the two are not a
like-for-like comparison.

## Verdict (laptop, 30 December)

**Level, and no better than the plain count**: +3.1 ± 2.1 on the usual seeds, +0.5 ± 2.1 on seed 9, +1.8 ± 1.5 over
both; E185's plain `growth_credit=1` is +1.55 ± 1.5. Planning the uncontested growth exactly did not lift play. The
plan is for a legion left alone; whether it lives to make the musters is not in it (E187b tests that side).
`growth_plan` stays in the code only until E189 (`shed_kept`, which changes the count both use) is in; if that is
level too, both go.
