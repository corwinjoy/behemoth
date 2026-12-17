# E051 — what was settled at three turns ahead, at one

Branch `selfplay`. The queue entry is in `BIG_MACHINE.md`. Plain seats are the default with
the lookahead's horizon at 1 (`738890a`).

## Big run

Machine A (192 threads), 16 December 14:35 to 15:36, built at d63d164 (which has the new
default of `738890a`; tests pass), the seven commands as the queue has them: `tools/trial.sh`
in four parts, `ai+r+h`. The later logs' first lines name dfb6209 and ac81303: those were
checked out when the trial began (pulled for the queue), not built; the binary was the one
built at d63d164 throughout. Even is 32.5; one seat's share is +- 0.61 at 6,000 games. Nothing
failed. Logs: `results/E051-rollouts-32.log`, `E051-rollouts-64.log`, `E051-rollouts-8.log`,
`E051-doubt-0.log`, `E051-doubt-2.log`, `E051-horizon-3-at-64.log`, `E051-horizon-2-at-64.log`.

| `+x` | Every seat | Lone `+x` seat (the two plain) | Lone plain seat (the two `+x`) | Games a line-up | Seconds a part: one `+x` seat; two |
|---|---|---|---|---|---|
| `rollouts=32` | the default | 35.1 (30.9 / 31.1) | 31.7 (33.5 / 31.6) | 6,000 | 78 to 91; 87 to 90 |
| `rollouts=64` | the default | 35.3 (29.3 / 32.6) | 30.6 (33.3 / 32.8) | 6,000 | 87 to 98; 107 to 116 |
| `rollouts=8` | the default | 30.4 (32.6 / 33.9) | not played | 6,000; behind at the end, so the script left the second line-up out | 71 to 75 |
| `doubt=0` | the default | 33.0 (32.1 / 31.8) | 32.7 (32.3 / 31.9) | 6,000 | 70 to 75; 68 to 80 |
| `doubt=2` | the default | 30.7 (33.3 / 32.7) | 34.9 (30.9 / 31.2) | 6,000 | 77 to 88; 83 to 88 |
| `horizon=3` | `--rollouts 64` | 29.4 +- 0.99 (35.9 / 31.5) | not played | 2,250 of 3,000; stopped early: behind | 100 to 126 |
| `horizon=2` | `--rollouts 64` | 29.3 +- 0.99 (36.5 / 31.0) | not played | 2,250 of 3,000; stopped early: behind | 82 to 102 |

The shares in brackets are the means of the parts' lines in the log. A part is 1,500 games in
the first five trials and 750 in the last two. No trial here had every seat at the plain
default and nothing changed; `doubt=0` and `rollouts=8`, the quickest, took 68 to 80 seconds a
part of 1,500 (at three turns ahead a trial at the default took about 114 to 132, E041).

What it shows, against even and by the two-standard-error rule (1.2 at 6,000 games):

- `rollouts=32`: +2.6 as the lone `+x` seat (4.2 standard errors); the lone plain seat -0.8
  (1.3, level).
- `rollouts=64`: +2.8 (4.6 standard errors) and the lone plain seat -1.9 (3.2). As the lone
  `+x` seat the same as 32 (35.3 against 35.1). At three turns ahead 64 against 16 was 37.5 and
  28.6 (E035).
- `rollouts=8`: -2.1 (3.4 standard errors) over the whole 6,000 games.
- `doubt=0`: level in both line-ups (+0.5 and +0.2), and quicker by some seconds a part.
- `doubt=2`: behind in both (-1.8, 3.0 standard errors; the lone plain seat +2.4, 3.9).
- With every seat at 64 rollouts, `horizon=3` (-3.1) and `horizon=2` (-3.2) were each over
  three standard errors under even after 2,250 games, and the script stopped them.

## Verdict (16 December, laptop)

- **The horizon of 1 holds at the GUI player's budget**: with every seat at 64 rollouts, three
  turns and two turns ahead are both behind and were stopped early.
- **Rollouts still pay, and flatten sooner**: 32 are ahead of 16 (35.1 / 31.7) and 64 are no
  further ahead than 32 (35.3 / 30.6); 8 are behind. The trial player stays at 16 and the GUI's
  at 128, which is now more than it needs.
- **The doubt stays at one standard error**: none is level, two is behind.

The laptop's own screen of two of these (480 games a line-up) agrees: `rollouts=32` 34.2 as
the lone seat with it and 29.8 as the lone seat without; `doubt=0` 32.3 and 36.2.

## E052 big run (first machine, 16 December)

192 threads, 15:36 to 16:31, binary built at ac81303 (the commit that brings `split_judge=2`
back; tests passed). The later logs' headers name c903065, which adds only a write-up. Plain
seats are the default (one turn ahead, 16 rollouts); 6,000 games a line-up, each share ± 0.6,
even 32.5. Nothing failed and nothing stopped early.

| `+x` setting | Lone `+x` seat | Lone plain seat | Seconds a part of 1,500 |
|---|---|---|---|
| `candidates=24` | 33.6 | 31.5 | 75 to 84 |
| `joint_top=8,joint_finalists=8` | 33.1 | 32.0 | 76 to 82 |
| `joint_rounds=6` | 32.7 | 32.2 | 76 to 82 |
| all three and `rollouts=32` | 34.6 | 30.5 | 81 to 92 |
| `split_judge=2` | 32.6 | 32.5 | 85 to 90 |

What it shows: none of the three wider searches is two standard errors from even in either
line-up (`candidates=24` is nearest, +1.1 and -1.0), `split_judge=2` is level, and all three
with 32 rollouts (34.6 / 30.5) is about where 32 rollouts alone were in E051 (35.1 / 31.7).

## Verdict on E052 (16 December, laptop)

More candidates, a wider or longer joint search and the wider split choice are all level at
one turn ahead as they were at three; the four together with 32 rollouts (34.6 / 30.5) are what
32 rollouts are alone (35.1 / 31.7). Nothing changed; `split_judge=2` is removed again.
