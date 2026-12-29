# E176: the Titan-core rule with the shed pair at half value, against the plain player

Second machine, build `bee5f95`, tests passed. No verdict. `--x "titan_core=1,core_shed=0.5"`, 2,000 games a
line-up; shares in %, each +- 1.05; a margin +- 1.5.

## Usual seeds (`results/E176-titan-core.log`, 17,778 s)

| Line-up | Seat 1 | Seat 2 | Seat 3 | Seconds a game |
|---|---|---|---|---|
| `+x`, plain, plain | **31.7** | 33.8 | 31.7 | 4.3 |
| `+x`, `+x`, plain | 30.2 | 35.0 | **31.5** | 4.6 |

Lone `+x` seat 31.7, lone plain seat 31.5: **+0.2 +- 1.5**. The first line-up did not stop as behind.

## Seed 9 (`results/E176-titan-core-s9.log`, 14,172 s)

| Line-up | Seat 1 | Seat 2 | Seat 3 | Seconds a game |
|---|---|---|---|---|
| `+x`, plain, plain | **33.1** | 31.9 | 32.0 | 3.6 |
| `+x`, `+x`, plain | 34.2 | 31.1 | **31.9** | 3.5 |

Lone `+x` seat 33.1, lone plain seat 31.9: **+1.2 +- 1.5**.

## Both runs together

Lone `+x` seat 32.4, lone plain seat 31.7, 4,000 games each: **+0.7 +- 1.05** (0.7 standard errors).

## Time

The block asks for seconds a game beside the plain player's. It holds no run of the plain player in every seat, so
there is none of the same shape on this build to set beside these; the nearest is the mixed line-ups above (one `+x`
seat 4.3 s a game, two 4.6 s, in parts of 500 games). The seed 9 run plays each line-up as one part of 2,000 games
(3.6 and 3.5 s a game), so the two runs' times differ by the part size and not by the seeds.

## Verdict (laptop, 29 December)

**Level: +0.7 ± 1.05 over both seed sets** (+0.2 ± 1.5 on the usual seeds, +1.2 ± 1.5 on seed 9; 2,000 games a
line-up each). The Titan-core rule with the shed pair at half value neither pays nor costs among these players. It
stays as it is: on in the GUI's player at the user's word (`MasterAiConfig::strong()`), off for the trial player.
Not to be rerun in this form.
