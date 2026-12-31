# E181: scripted opponent styles (idea 36)

Every trial is the AI against itself. A style here is the same AI with different weights, the cheapest scripted
opponent there is. Two questions, in order:

1. **Is a style any opposition?** Each style as the `+x` seat against the default, 1,000 games a line-up.
2. Only if a style holds 25% or more as the lone seat: use it as a standing third seat (`+s`, `game_sim --style-x`,
   built 29 December) for rules that tested level in the mirror (the Titan-core rule, hold-to-strike).

Styles:

- **turtle**: `caution=1.5,points=0.2,enemy_loss=0.2` (avoids exposure, little credit for attacking)
- **rusher**: `caution=0.2,points=1,enemy_loss=1` (ignores exposure, double credit for attacking)

    TRIAL_CHUNKS=2 tools/trial.sh E181-turtle "caution=1.5,points=0.2,enemy_loss=0.2" 1000 ai+r+h
    TRIAL_CHUNKS=2 tools/trial.sh E181-rusher "caution=0.2,points=1,enemy_loss=1" 1000 ai+r+h

Cost: about 2.5 hours each on a 192-thread machine (2,000 games at about 800 an hour).

What the result means: a lone style seat under 25% is too weak to be a test partner as it stands (a weak partner
still shows whether a rule exploits it, but that is a different question); between 25% and 32.5% it is usable; a
style *ahead* of the default would itself be a finding about `caution` or `points` (E117 and E048 found both level
near the default, so this is not expected). Laptop check, 15 games at 8 rollouts: both styles change play; an empty
`--style-x` gives the plain player's games exactly.

## Results

### Big run (first machine)

Build c2ed5eb, 31 December. Every seat `ai+r+h`; 1,000 games a line-up in two parts (`TRIAL_CHUNKS=2`), usual seeds.
Even is about 32.5; one share is ± 1.49, a margin ± 2.1.

| Style (`+x`) | Line-up | Wins by seat | Lone seat's share | Seconds a game | Mean length (player-turns) |
|---|---|---|---|---|---|
| turtle (`caution=1.5,points=0.2,enemy_loss=0.2`) | `+x,plain,plain` | 28.3 / 34.0 / 34.1 | 28.3 (the turtle) | 5.6 | 71, 73 |
| turtle | `+x,+x,plain` | 29.7 / 33.0 / 33.9 | 33.9 (the plain seat) | 5.7 | 73, 73 |
| rusher (`caution=0.2,points=1,enemy_loss=1`) | `+x,plain,plain` | 32.5 / 33.9 / 29.3 | 32.5 (the rusher) | 4.8 | 68, 71 |
| rusher | `+x,+x,plain` | 30.9 / 30.7 / 35.1 | 35.1 (the plain seat) | 4.6 | 68, 70 |

Turtle: margin -5.6 ± 2.1 (28.3 less 33.9). Not stopped; played in full, 05:21 to 08:29 UTC.

Rusher: margin -2.6 ± 2.1 (32.5 less 35.1). Not stopped; played in full, 08:29 to 11:05 UTC.

## Verdict (laptop, 31 December)

**Both styles are usable as a third seat by the file's own rule (lone seat 25% or more), and neither is a stronger
player.** Turtle 28.3, behind by -5.6 ± 2.1; rusher 32.5, -2.6 ± 2.1 on seeds that favour the first seat by about
1.5, so nearer -4. That agrees with E117 and E048: `caution` and `points` are level to slightly worse away from
the default. Not shown: that the styles *play* differently in the ways the names say (attacks made, turns in the
Tower); the logs do not carry it. Question 2 (rules retested against a style seat) is parked: PLAN_SEARCH.md
funds no more rule trials until E203 reads. `--style-x` stays; it costs nothing.
