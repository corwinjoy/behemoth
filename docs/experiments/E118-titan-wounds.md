# E118 — an attacking Titan's entry by playouts, and wounds to one's own Titan

Second machine, build `086fb83` (ctest passed), 23 December 2026, 06:20 to 09:41 UTC.
`tools/trial.sh NAME "x=..." 6000 ai+r+h`: three players, 6,000 games a line-up, the same seeds in
both line-ups. Logs: `results/E118-attacker.log`, `E118-hurt100.log`, `E118-hurt300.log`, `E118-both.log`.

**Stopped early at the user's word.** The fourth trial (`E118-both`) has its first line-up whole and
3,000 of the second's 6,000 games. The block's eight battle runs (`E118-{rush,defence}-{rush,deep}-hurt{100,300}`)
were **not run**, so there is nothing here to set beside E115's `-back16` logs.

## Game trials

Share of wins, per cent. One share is +- 0.61 at 6,000 games (+- 0.86 at 3,000); the margin is the lone
`+x` seat's share less the lone plain seat's, +- 0.86 (+- 1.05 for the stopped trial).

| Setting | Lone `+x` against two plain | Lone plain against two `+x` | Margin |
|---|---|---|---|
| `battle_titan_attacker=1` | 33.9 | 31.7 | +2.2 +- 0.86 |
| `battle_titan_hurt=100` | 31.9 | 33.3 | -1.4 +- 0.86 |
| `battle_titan_hurt=300` | 31.4 | 33.7 | -2.2 +- 0.86 |
| `battle_titan_attacker=1,battle_titan_hurt=100` | 32.3 | 32.5 (3,000 games) | -0.2 +- 1.05 |

## Wins by seat

The two line-ups share seeds, so a setting that changes few games gives near-identical rows.

| Setting | Line-up | Seat 1 | Seat 2 | Seat 3 |
|---|---|---|---|---|
| attacker | `+x`, plain, plain | 33.9 | 31.8 | 31.1 |
| attacker | `+x`, `+x`, plain | 33.0 | 32.1 | 31.7 |
| hurt100 | `+x`, plain, plain | 31.9 | 32.4 | 32.5 |
| hurt100 | `+x`, `+x`, plain | 31.9 | 31.7 | 33.3 |
| hurt300 | `+x`, plain, plain | 31.4 | 32.6 | 32.6 |
| hurt300 | `+x`, `+x`, plain | 31.6 | 31.4 | 33.7 |

Each part of 1,500 games took about 385 to 400 s (3.8 games a second).

The build predates `e4f6bcd` (the Titan's opening on four hexes, a Titan defending its Tower taking the
centre, caution 0.595).
