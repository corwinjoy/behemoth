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

## Whole games
Running: `ai+x` against `ai`, 6,000 three-player games a line-up, for
`support` 1 and 2, `ground` 0.3 and 0.6, and both.

## Verdict
None yet.
