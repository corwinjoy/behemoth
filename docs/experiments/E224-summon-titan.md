# E224: the attacker's Angel in the risk to the Titan's legion only (`risk_summon_titan`)

## Question

`risk_summon` (E219 c) let the planner's risk term count the Angel or Archangel an attacker can summon, for every legion:
4.5 +- 1.5 points behind the same planner without it (too cautious everywhere). The user, 2 January: count it only when
the legion at risk holds the Titan, the one loss that ends the game (their game of 1 January: a Titan in reach of a
seven rated sure to lose, which came with an Archangel and killed it).

`risk_summon_titan=1`: in `exposure()`, with `risk_model`, the battle model's summon input is set for an attacker with
room and an Angel or Archangel elsewhere (or within 25 points of being awarded one), only when the defender holds the
Titan. Off by default.

## Pilot (laptop, 2 January)

- Acts: 369 of 400 planner games differ from the base `risk_model=1,risk_titan=1,risk_vacate=1`, all at a Move, median
  game turn 19 (quartiles 11 and 32). With `risk_summon_titan=0`: 0 of 100 differ.
- That is nearly every game, and a planner game is cheap, so a game trial (CLAUDE.md), not a position test.

## Test (one machine; pull and rebuild first; about 1 hour)

As E219 A: each row against the plain planner, the setting read as row d less row a (shared seeds).

    for seed in "" "--seed 9"; do
      for r in "a risk_model=1,risk_titan=1,risk_vacate=1" \
               "d risk_model=1,risk_titan=1,risk_vacate=1,risk_summon_titan=1"; do
        set -- $r; TRIAL_CHUNKS=1 tools/trial.sh E224-$1${seed:+-s9} "$2" 2000 ai $seed
      done
    done

Record for each row and seed set: both line-ups' seat shares, first out, mean length, and the "put out in its Titan's
own attack / within a round after one" lines.

## What would mean what

- d two errors ahead of a over both seed sets (margin error about +- 1.5 a row): into the GUI's Planner AI, and a
  lookahead trial beside E222's rows.
- Level: the user's call for the Planner AI (it answers a loss they saw); not a default.
- Behind: deleted; the caution costs more than the Titans it saves even here.

## Results

Second machine, build `aae048d`, 2 January 12:20 to 13:20 UTC, tests passing. Run beside E221's lookahead trial on the
same machine, so the seconds a game do not compare with other runs. Each row against the plain planner, 2,000 games a
line-up; a share is +- 1.05, a margin +- 1.5, a row over both seed sets +- 1.05. Numbers only.

| Row | Seeds | `+x,plain,plain` wins by seat | `+x,+x,plain` wins by seat | Margin | First out, line-up 1 | First out, line-up 2 | Mean length |
|---|---|---|---|---|---|---|---|
| a `risk_model=1,risk_titan=1,risk_vacate=1` | usual | 35.8 / 29.8 / 32.2 | 35.1 / 33.1 / 29.1 | +6.7 | 32.4 / 35.1 / 32.5 | 32.4 / 32.6 / 35.0 | 68, 66 |
| d a + `risk_summon_titan=1` | usual | 33.5 / 31.2 / 33.0 | 33.9 / 32.8 / 30.2 | +3.3 | 31.1 / 35.4 / 33.5 | 32.2 / 32.9 / 34.9 | 70, 68 |
| a | seed 9 | 35.1 / 32.1 / 30.4 | 34.2 / 35.1 / 28.9 | +6.2 | 31.9 / 33.2 / 35.0 | 32.2 / 31.9 / 35.9 | 67, 66 |
| d | seed 9 | 35.5 / 31.6 / 30.7 | 33.3 / 34.2 / 29.9 | +5.6 | 33.2 / 33.6 / 33.1 | 32.8 / 32.2 / 35.0 | 68, 68 |

Over both seed sets: a **+6.45**, d **+4.45** (each +- 1.05); d less a **-2.0** (+- 1.5 taken as unpaired; the rows share
seeds). By seed set d less a is -3.4 (usual) and -0.6 (seed 9).

The "put out in its Titan's own attack / within a round after one" lines: `trial.sh` does not keep them in its logs, so
a separate run for each row, every seat the row's planner, 3,000 games, `--seed 3`
(`results/E224-lines-a.log`, `-d.log`). Share of games, by seat; each is +- about 0.5.

| Row | Put out in its Titan's own attack | Within a round after one | Mean length | Inner-ring moves per 100 |
|---|---|---|---|---|
| a | 7.1 / 8.3 / 7.9 (mean 7.8) | 7.3 / 7.7 / 8.9 (mean 8.0) | 66 | 10.5 / 11.0 / 10.8 |
| d | 7.8 / 8.0 / 7.5 (mean 7.8) | 8.6 / 8.6 / 8.8 (mean 8.7) | 69 | 10.7 / 11.0 / 10.7 |

## Verdict

(open)
