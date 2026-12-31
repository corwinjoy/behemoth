# E203: why looking a turn further loses, and the mover's own next turn searched (`follow`)

Step 0 of [PLAN_SEARCH.md](PLAN_SEARCH.md).

## Question

Looking one turn further has lost at every test (E015, E041, E051; E150: `horizon=2` -7.0 +- 2.1, with that turn's
reply searched -4.7 +- 2.1, three players, 16 rollouts). Is that dice noise, weak play at depth, or the judge? And
does searching the mover's own next movement, as the opponent's reply is searched (E149 to E153, +4.2 to +9.2), pay?
Neither has been asked of today's player (64 rollouts, `reply=1`), and the mover's own turn has never been searched.

Two players: there the mover's next turn is the second turn simulated, positions repeat across rollouts (36 pairs of
rolls), and a game is about 35 player-turns.

## The setting

`follow` (off by default; `MasterAi::rollout`): the reply search also decides the chooser's own movement when its
turn comes within the window of searched turns. In two players the form is `horizon=2,reply=2,follow=1`; without
`follow`, `reply=2` is the same as `reply=1` there (the second turn is the chooser's).

## Test

Two players, every seat `ai+r+h`, the setting in one seat, both seat orders, the same seeds for every row:

| Row | `+x` setting | Other options | Asks |
|---|---|---|---|
| a | `horizon=2` | | The penalty with today's player; the mover's next turn by policy |
| a2 | `horizon=2,reply=2` | | The control for c: the same window of searched turns, the chooser's own left to policy |
| c | `horizon=2,reply=2,follow=1` | | The hypothesis: that turn searched. **c less a2 is the follow-up's worth** |
| b | `horizon=2` | `--rollouts 256` (both seats) | Does the penalty shrink with four times the samples: noise |

The margin is the `+x` player's wins less the plain player's over both orders; its error is 100/sqrt(games), 2.2 at
2,000 games. Row d of the plan (c at 256 rollouts) waits on these.

## Acts, and costs (laptop, 16 games, seed 3, one `+x` seat)

| `+x` setting | Seconds (16 threads) | Mean length | Battle line-ups |
|---|---|---|---|
| `follow=0` (default) | 359 | 34 | 17,163 |
| `follow=1` | 686 | 41 | 29,365 |
| `horizon=2` | 243 | 24 | 10,412 |
| `horizon=2,reply=2` | 617 | 32 | 22,256 |
| `horizon=2,reply=2,follow=1` | 999 | 32 | 53,714 |

Every row plays different games, so each setting acts. Two things not expected: `follow=1` alone differs from the
default, and `reply=2` differs from `reply=1` at `horizon=2`. Both come of choices made in the opponent's turn (to
flee, for one): the chooser is then not the mover, its own turn is the next, and the window of searched turns falls
differently. Hence row a2. The times are of 16 games and differ with game length as much as with the setting; the
line-ups say c searches about 2.4 times what a2 does. About 1,000 thread-seconds a game for c: 2,000 games in about
3 hours on 192 threads.

## What would mean what

- a level or ahead: no penalty in two players with today's player; c decides alone.
- b much nearer level than a: noise. Depth needs variance reduction before any search at depth is worth its cost.
- c ahead of a2 by the smallest difference below, b not nearer level than a: weak play at depth; the hypothesis holds; three players next, head
  to head against the same depth without `follow`.
- neither: the judge at positions a turn further on, or play that four rollouts do not mend. No tree; the judge is
  measured against play-ons by depth.

Smallest difference worth acting on: 5 points between rows (two errors of a difference of two margins is 6.2, so a
difference under that is "suggests", and gets a repeat on `--seed 9`).

## Results

### Big run (first machine: rows a, a2, c)

Build d296fc8, 31 December. Two players, every seat `ai+r+h`, 1,000 games each seat order, the block's `two`
function as written. The margin is the `+x` player's wins less the plain player's over both orders, ± 2.2.

| Row | `+x` setting | Seat order | `+x` wins | Plain wins | Seconds | Mean length (player-turns) |
|---|---|---|---|---|---|---|
| a | `horizon=2` | `+x` first | 44.6 | 53.4 | 2,455 | 37 |
| a | `horizon=2` | `+x` second | 47.1 | 50.4 | 2,985 | 38 |
| a2 | `horizon=2,reply=2` | `+x` first | 45.3 | 52.5 | 2,380 | 37 |
| a2 | `horizon=2,reply=2` | `+x` second | 47.5 | 50.0 | 2,439 | 37 |
| c | `horizon=2,reply=2,follow=1` | `+x` first | 46.7 | 50.9 | 3,936 | 36 |
| c | `horizon=2,reply=2,follow=1` | `+x` second | 47.4 | 49.8 | 4,423 | 37 |

Margins over both orders: a -6.05 ± 2.2 (45.85 less 51.9); a2 -4.85 ± 2.2 (46.4 less 51.25); c -3.3 ± 2.2 (47.05 less 50.35). c less a2 is +1.55. The three rows ran 11:08 to 16:19 UTC, 1,000 games a seat order, no failures.

### Big run (second machine: row b)

Build `651fe74`, tests passed, 31 December. The block's commands, `--rollouts 256` for both seats. The first seat
order took 6,222 s, under the three-hour limit, so both were played. Numbers only.

| Row | `+x` setting | Seat order | `+x` wins | Plain wins | Seconds | Mean length (player-turns) |
|---|---|---|---|---|---|---|
| b | `horizon=2`, `--rollouts 256` | `+x` first | 45.5 | 51.2 | 6,222 | 37 |
| b | `horizon=2`, `--rollouts 256` | `+x` second | 45.7 | 51.6 | 6,856 | 36 |

Margin over both orders: b **-5.8 +- 2.2** (45.6 less 51.4). Row a, the same at the default rollouts, was -6.05 +- 2.2;
b less a is +0.25 with an error of 3.1. Log: `results/E203-b.log`.

## Verdict

**`follow`: no gain; deleted** (31 December). Searching the mover's own next movement the way the opponent's
reply is searched moved the two-turn player from -4.85 (a2) to -3.3 (c): +1.55 with an error of 3.1 on the
difference, under the 5 points set beforehand, at 1.7 times the seconds. The two-turn player is still behind the
one-turn player with it. So weak play by the mover at depth is not what makes a turn further lose, or four
rollouts a choice do not mend it.

**The depth penalty holds in two players with today's player**: -6.05 ± 2.2 (a), -4.85 ± 2.2 (a2).

**Not noise** (row b, 31 December): `horizon=2` at 256 rollouts in both seats is -5.8 ± 2.2 against -6.05 at 64.
Four times the samples recover nothing.

So the file's fourth reading holds: neither samples nor a searched follow-up mend a turn further. What is left is
what the rollout's further turn adds besides: battles settled by the battle model, moves by the one-turn planner
that a four-rollout search does not improve, and the judge on the positions that result. No tree is built
(PLAN_SEARCH step 1 to 3 are closed). Next is PLAN_SEARCH step 4, E205: which decisions the two-turn player makes
differently, by stage and kind, and what each costs when played on.
