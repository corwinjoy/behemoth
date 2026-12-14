# E004 / E006 — The planner values support and ground

Status: started 13 December; planner-alone trials running on the laptop.

## Question
W1 and W3 of [PLAN.md](PLAN.md): the planner scores a move for the moving
legion alone, and no land is worth anything beyond this turn's recruit
and danger. Do two terms mend that: one legion covering another
(`support`, E004), and what a land is worth for next turn's muster
(`ground`, E006)? E002 showed that searching for joint moves finds
nothing while the planner has no such terms; E012's g43 is a position
where the right move is a legion brought beside a lone Angel and Titan.

## Change
Both in `MasterAi::rank_moves`, off by default.

**`support`** — a legion one of my others can reach is dearer to
attack: whoever takes it stands there weakened, in reach.
- *cover(a, b)*: the share of the six rolls that carry a legion from
  land a onto land b.
- A legion's risk in a land is multiplied by 1 − `support` × Σ over my
  other legions of cover(theirs, the land) × weight, where weight is
  the other's worth over this one's, at most 1 (floor 0).
- A move is credited with `caution` × the risk it takes off my other
  legions: for each, weight × (cover from the new land − cover from the
  old) × that legion's own risk where it stands. The Titan's legion
  carries the Titan's weight in its risk, so covering it counts most.
- Shortcuts (marked `ponytail:` in the code): the others are taken where
  they stand, moved or not; cover from several adds up; "can avenge" is
  only being no weaker than what is covered, not a battle estimate.

**`ground`** — what standing in a land is worth for next turn: for each
roll, the best recruit among the lands that roll reaches from there (for
the legion as it is now), averaged over the six rolls and multiplied by
`ground`. Nothing for a legion that is or will be seven high. Counted
where the legion stands too, so a move is scored by the difference.
Shortcuts: my own legions in the way and what the enemy does first are
not looked at.

Neither is "the centre" by name. `ground` is the measurable part of it:
lands with several good musters a roll away.

## On the benchmark (seconds)
Ten labelled positions (`tools/bench.py`, 8 samples), the planner alone:

| Player | Score | What changed |
|---|---|---|
| `ai` | 70% | (the lookahead player `ai+r` scores 58%: it spoils g0, g19, g40 and 578 and mends g2 and g43) |
| `ai+x --x support=0.5` | 70% | |
| `ai+x --x support=1` | 80% | g43: Centaur Centaur Lion Lion to 34, beside the lone Angel and Titan |
| `ai+x --x ground=0.3` | 70% | |
| `ai+x --x ground=1` | 60% | g40 lost: too much |
| `ai+x --x ground=0.5,support=1` | 80% | g43 |

`support=1` makes the planner find the covering move it did not make.
Nothing mends g2 (a thin Titan legion that should move) or 499.

## Whole games, the planner alone (laptop)
`ai+x` against `ai`, three players
([results/E004-planner-laptop.log](results/E004-planner-laptop.log));
even is about 32.5.

| Setting | Lone +x | The pair of +x | Lone plain | Games a line-up |
|---|---|---|---|---|
| `ground=0.3` | **35.9** | 35.3 / 34.7 | **27.9** | 2,000 (± 1.05) |
| `ground=0.3,support=1` | 36.5 | not run | not run | 2,000 |
| `support=1` | 32.1 | 31.7 / 31.1 | 35.0 | 6,000 (± 0.6), 2,000 |

- **`ground` passes for the planner**: the lone +x seat 3.4 over even
  (three standard errors) and the lone plain seat 4.6 under (four).
- **`support` does not**: level alone, and the plain seat alone against
  two of it is 2.5 over even (over two errors). It finds g43's move and
  loses a little everywhere else; as written it is too blunt.

The weight, planner alone, lone +x seat (2,000 games, ± 1.05):
`ground` 0.15: 36.1; 0.3: 35.9; 0.6: 34.9. Flat from 0.15 to 0.3,
falling by 0.6; 0.3 kept.

## Under the lookahead (laptop)
`ai+r+x` against `ai+r`, `ground=0.3`, 1,000 games a line-up (± 1.5),
on the build before whole-turn search became the default: lone +x 30.8
(its rivals 33.5 / 32.9); the pair of +x 33.0 / 32.4, lone plain 32.0.
Level: nothing shown either way at this size. The rollouts of a round
or two already see next turn's musters, which may be most of what
`ground` adds; whether a better planner makes better rollouts is the
big machine's 6,000 games with the real player to say.

## Big run

14 December, 192 threads, on the build of 6909201 (whole turns not yet
on by default; the later log headings name ed882f9 and efa5d14 because
notes were pulled meanwhile, but the binary was not rebuilt). 6,000
games a line-up in four parts, ± 0.6 a seat; an even seat is about 32.5.

The real player (`ai+r+h`), [results/E004-support.log](results/E004-support.log):

| Setting | Lone +x | Two plain | Pair of +x | Lone plain |
|---|---|---|---|---|
| `support=1` | 33.5 | 32.5 / 31.8 | 32.2 / 32.5 | 32.7 |
| `support=2` | 31.9 | 33.0 / 32.5 | 32.2 / 33.3 | 32.0 |
| `ground=0.3` | 32.7 | 33.0 / 31.7 | 33.0 / 32.1 | 32.5 |
| `ground=0.6` | 32.9 | 32.4 / 32.3 | 32.6 / 33.4 | 31.7 |
| `ground=0.3,support=1` | 32.7 | 32.5 / 32.2 | 32.7 / 32.8 | 31.9 |

Every seat is within two standard errors of even.

The planner alone (`ai`), [results/E004-support-planner.log](results/E004-support-planner.log):

| Setting | Lone +x | Two plain | Pair of +x | Lone plain |
|---|---|---|---|---|
| `support=1` | 31.6 | 33.0 / 33.5 | 32.0 / 32.3 | 33.7 |
| `support=2` | 29.5 (3,000 games, ± 0.9; stopped as behind) | 34.0 / 34.4 | not played | |
| `ground=0.3` | 37.5 | 31.2 / 29.2 | 35.3 / 35.5 | 27.3 |
| `ground=0.6` | 35.7 | 30.6 / 31.4 | 35.5 / 33.5 | 29.1 |
| `ground=0.3,support=1` | 36.2 | 30.2 / 31.6 | 34.1 / 34.1 | 29.7 |

For the planner alone `ground` is ahead in both line-ups at both weights
(0.3 the more), and `support` is level at 1 and behind at 2.

**The real player again, on the whole-turn default** (14 December,
build 2c3416d; the same loop, appended to the same log, whose `+dirty`
headings are the log itself being appended to). ± 0.6 a seat.

| Setting | Lone +x | Two plain | Pair of +x | Lone plain |
|---|---|---|---|---|
| `support=1` | 32.2 | 31.6 / 33.3 | 31.7 / 32.6 | 33.0 |
| `support=2` | 31.7 | 32.8 / 32.6 | 32.2 / 31.1 | 33.8 |
| `ground=0.3` | 32.7 | 33.0 / 31.7 | 33.4 / 33.0 | 31.1 |
| `ground=0.6` | 33.8 | 31.4 / 32.3 | 32.7 / 33.0 | 31.5 |
| `ground=0.3,support=1` | 33.0 | 31.5 / 32.5 | 33.9 / 32.5 | 30.8 |

`support` alone: no seat ahead; at 2 the lone plain seat is 1.3 over
even. `ground`: the lone plain seat is under even in all three (by 1.4,
1.0 and 1.7, the first and last over two standard errors), and the lone
+x seat is 1.3 over at 0.6 (two standard errors), level at 0.3.

**`ground=0` as +x, `ground=0.6` being the default** (14 December,
binary of 0aadb58; [results/E006-ground-off.log](results/E006-ground-off.log)):
lone +x 31.3 against 33.2 / 32.9; pair of +x 31.5 / 33.0 against 32.9
(6,000 games, ± 0.6). With `titan_dent` off as well: lone +x 29.9
(3,000 games, stopped as behind; E014, third block).

## Verdict
None yet.
