# E083 — a held position judged over the next few rounds

**Question.** `hold_rounds=H`: a defender's position plan is judged as held for 1..H rounds and then
fought freely, as well as held to the end, and counts at the best. Is it better in battles and in
games, at H = 2 and H = 3?

**Set-up.** Second machine, 18–19 December, branch `selfplay`, build `5f4be7a` (the code of
`1a5f07a`), 192 threads.

## Big run

In battles alone, each way round (`battle_lab --compare --attacker deep+x --defender deep
--x-hold-rounds H`):

| H | suite | battles each way | edge in wins | edge in outcome score | seconds |
|---|---|---|---|---|---|
| 2 | `sampled.txt`, `--batch 6` | 1,800 over 300 scenarios | +0.5% ± 0.3 | +1.7 ± 3.0 | 45 |
| 2 | `battles.txt`, `--batch 24` | 360 over 15 scenarios | +0.3% ± 0.4 | +0.7 ± 0.8 | 19 |
| 2 | `challenges.txt`, `--batch 24` | 288 over 12 scenarios | −0.3% ± 0.8 | −0.1 ± 1.9 | 25 |
| 3 | `sampled.txt`, `--batch 6` | 1,800 over 300 scenarios | +0.5% ± 0.3 | +1.5 ± 2.9 | 47 |
| 3 | `battles.txt`, `--batch 24` | 360 over 15 scenarios | +0.3% ± 0.4 | +0.7 ± 0.8 | 20 |
| 3 | `challenges.txt`, `--batch 24` | 288 over 12 scenarios | −0.9% ± 0.8 | −1.3 ± 2.1 | 26 |

All within two standard errors (the largest is the sampled set's 1.7).

In games: `tools/trial.sh E083-holdH "battle_hold_rounds=H" 3000 ai+r+h --strong`, three players,
3,000 a line-up. A share is ± 0.86 (even is about 32.5); the margin is the lone new seat's share less
the lone old seat's.

| setting | lone new seat | lone old seat | margin | seconds |
|---|---|---|---|---|
| `battle_hold_rounds=2` | 33.0 | 31.6 | +1.4 | 3,729 |
| `battle_hold_rounds=3` | 33.3 | 31.1 | +2.2 | 3,719 |

**How to read the margins.** The setting does act in these games (the two line-ups differ game by
game, unlike E081 and E082), but it changes few of them, and the line-ups share their seeds. So the
two shares in a margin come from nearly the same games, and what shows is mostly that sample's seat
skew. Wins by seat, first / second / third, 3,000 games each:

| line-up | H = 2 | H = 3 |
|---|---|---|
| `+x`, plain, plain | 33.0 / 32.4 / 31.4 | 33.3 / 32.3 / 31.1 |
| `+x`, `+x`, plain | 33.1 / 32.3 / 31.7 | 33.8 / 31.8 / 31.1 |

The third seat, plain in both line-ups, is at 31.1 to 31.7 whether it faces one new seat or two, and
the first seat is at 33.0 to 33.8 in all four. Two seats' shares in the same games are tied to each
other (about −0.5), so the margin's error here is nearer ± 1.5 than the ± 1.2 of independent
line-ups: +1.4 is about 0.9 standard errors and +2.2 about 1.5. Both level.

Not run (outside the block): the same 3,000 games with no seat changed
(`game_sim --players ai+r+h,ai+r+h,ai+r+h --games 750 --seed 1..4 --strong`, about an hour) would
give the seat skew of these seeds directly, and so the setting's effect game for game.

The games ran at 1.6 a second, a tenth of the ordinary player's 15.

Logs: `results/E083-battles.log`, `results/E083-hold2.log`, `results/E083-hold3.log`.

## Verdict (laptop)

**Removed.** Level in battles and games (laptop: sampled +0.9% ± 0.4 and ± 0.3, challenges level; the
volcano defence 49% at H = 2 and 39.5% at H = 3, against 46.5%). Judging a held position by holding
it for a few rounds rather than to the end changes few decisions: the choice that matters is the
formation, and the playouts that judge it still have both sides charging. The battle_lab fix
(`deep+x` as an exact copy of `deep`) stays.
