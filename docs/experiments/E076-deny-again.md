# E076 — the muster denial again

Branch `selfplay`. The queue entry is in `BIG_MACHINE.md`; the background is in
`E075-deny-muster.md`.

## Big run

First machine, 17 December, 22:16 to 22:57 UTC, build `5e153b5` (pulled and rebuilt: this
machine's binary was from before the `deny` weight; tests passed), 192 threads. In games:
`tools/trial.sh`, three players, `ai+r+h`. The margin is the lone new seat's share less the lone
old seat's. Both trials played in full; nothing failed.

| setting | games a line-up | lone new seat | lone old seat | margin | seconds a part |
|---|---|---|---|---|---|
| `battle_deny=0.5` | 12,000 | 32.9 ± 0.43 | 32.9 ± 0.43 | 0.0 ± 0.61 | 189 to 199 (of 3,000) |
| `battle_deny=0.25` | 6,000 | 33.7 ± 0.61 | 31.5 ± 0.61 | +2.2 ± 0.86 | 101 to 112 (of 1,500) |

In battles alone (1,800 each way round over 300 scenarios, 13 s each; the edge is the `+x`
player's):

| weight | edge in wins, % | s.e. | edge in outcome score | s.e. |
|---|---|---|---|---|
| `deny=0.25` | -1.4 | 0.4 | -10.5 | 3.2 |
| `deny=1` | -1.1 | 0.4 | -11.0 | 3.5 |

(E075 had `deny=0.5` at -1.4 ± 0.4 and -11.7 ± 3.3.)

What it shows: over twice the games `battle_deny=0.5` is level, 0.0 (it was +1.6 in E075; the
lone old seat ran from 31.3 at 3,000 games to 32.9 at 12,000). `battle_deny=0.25` is +2.2 over
6,000 games (2.6 standard errors: +1.2 as the lone new seat, the lone old seat -1.0). In battles
alone the weight is behind at every strength tried, 0.25, 0.5 and 1, by about three standard
errors each and by about the same amount.

Logs: `results/E076-deny-05.log`, `E076-deny-025.log`, `E076-battles.log`.

## Verdict (17 December, laptop)

`deny` is removed. At 0.5 it is level over 12,000 games (0.0 +- 0.61, after +1.6), and in battles
alone it is behind at every strength by the same -1.1 to -1.4%. The +2.2 at 0.25 is one run of
6,000, the kind E075's +1.6 was. The lab battle that suggested it (E075: 65% to 74%, 100 fights)
was one battle. The muster stays scored as it is: through the playouts, which do deny it about
half the time where a one-move attacker almost never does.
