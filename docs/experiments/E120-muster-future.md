# E120 — musters valued several of the legion's own turns ahead (`muster_future`)

Second machine, build `04b5fef` (ctest passed), 23 December 2026, 09:45 to 13:38 UTC; run here at the
user's word (E118 was stopped for it). `tools/trial.sh NAME "x=..." 6000 ai+r+h`: three players, 6,000
games a line-up in four parts of 1,500, the same seeds in both line-ups. Logs: `results/E120-future3.log`,
`E120-future5.log`, `E120-future5-ground6.log`. Nothing failed or was stopped early.

## Shares and margins

Share of wins, per cent, each +- 0.61; the margin is the lone `+x` seat's share less the lone plain
seat's, +- 0.86.

| Setting | Lone `+x` against two plain | Lone plain against two `+x` | Margin | Mean length (player-turns) |
|---|---|---|---|---|
| `muster_future=3` | 33.2 | 32.1 | +1.1 +- 0.86 | 62 to 64 |
| `muster_future=5` | 32.6 | 32.5 | +0.1 +- 0.86 | 62 to 65 |
| `muster_future=5,ground=0.6` | 31.7 | 32.4 | -0.7 +- 0.86 | 62 to 64 |

## Wins by seat

| Setting | Line-up | Seat 1 | Seat 2 | Seat 3 |
|---|---|---|---|---|
| future3 | `+x`, plain, plain | 33.2 | 31.9 | 31.7 |
| future3 | `+x`, `+x`, plain | 32.8 | 31.9 | 32.1 |
| future5 | `+x`, plain, plain | 32.6 | 32.5 | 31.5 |
| future5 | `+x`, `+x`, plain | 32.7 | 31.7 | 32.5 |
| future5-ground6 | `+x`, plain, plain | 31.7 | 32.9 | 32.2 |
| future5-ground6 | `+x`, `+x`, plain | 33.5 | 30.7 | 32.4 |

## Seconds a part (1,500 games, 192 threads)

| Setting | `+x`, plain, plain | `+x`, `+x`, plain |
|---|---|---|
| `muster_future=3` | 507, 519, 525, 505 | 517, 508, 504, 505 |
| `muster_future=5` | 551, 543, 546, 541 | 638, 586, 607, 575 |
| `muster_future=5,ground=0.6` | 536, 560, 578, 538 | 604, 581, 599, 616 |

It does slow the games with the depth and with the number of seats that have it: about 510 s a part at
3 turns, 545 s at 5 turns with one seat and about 600 s with two. There is no run of this build without
the setting to set beside these; E118's parts, on build `086fb83` earlier the same day, took 385 to
400 s, but that build predates the attacking Titan's entry by playouts becoming the default (`cb8af37`),
which may account for part of the difference.

## Verdict (23 December)

Level in self-play: +1.1, +0.1 and -0.7, all within two standard errors, at up to half again the
time. `muster_future` stays off in the self-play default and stays at 5 in `strong()` (the GUI's
player and hints), where the user's snapshots of 22 December showed it choosing the muster a person
would; the `ground=0.6` pairing is not taken up.

Added 24 December: E125's parts on build `4ae9da6`, with no `muster_future` in any seat, took 506 to
536 s. So most of the difference from E118's 385 to 400 s is the build, not this setting; against
E125, `muster_future=3` costs nothing measurable and `muster_future=5` about 5% with one seat and 15%
with two.
