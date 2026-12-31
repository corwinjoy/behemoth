# E193: the attacker's Titan is lost on time too (`clock_titan`)

**The user, 30 December**, of the 29 December game's turn 23: "The attacker just stood back at the end with its Titan
and lost on time. Should at least try to win."

**The fault.** The battle evaluation discounts the attacker's creatures by the clock (they are all lost if time runs
out) but not the danger to the attacker's Titan. So late in a battle it will not win in time, the attacker still keeps
its Titan out of reach, and loses it on time with everything else. `clock_titan=k`: the danger to the attacker's Titan
counts (1 - k x clock pressure), in the attacker's evaluation and in the defender's.

On record: E191 (`clock_idle`, the clock not counting attackers out of contact) helped the one battle that prompted it
and lost fresh ones; deleted. E118 (an attacking Titan sent to the front) and E114 (a defending Titan entered at the
back saved Titans and lost games) are the warnings that a battle gain need not be a game gain.

## Screens (laptop, 30 December; fresh battles, `--batch 40 --game-stakes 50`)

`tests/battles/titan_attack.txt` is new: twelve attacks by a Titan's legion, none of them the battle that prompted
this. Each line is 480 fights (`titan_attack`), 400 (`ranger_attack`, `warlock_attack`) or 320 (`warlock_defend`);
one line's win share is ± 2.3 to 2.8.

Only the attacker has the weight (`--attacker deep+x --xw clock_titan=K`, seed 17):

| Suite | K | Attacker wins | Time loss | Mutual |
|---|---|---|---|---|
| `titan_attack` | 0 | 49.2% | 25.6% | 9.2% |
| | 0.5 | 59.8% | 16.3% | 7.9% |
| | 1 | 61.9% | 13.5% | 10.0% |
| `warlock_attack` | 0 | 77.0% | 8.0% | 7.5% |
| | 0.5 | 76.8% | 4.3% | 10.3% |
| | 1 | 77.3% | 5.8% | 10.3% |

Both sides have it (`--attacker deep+x --defender deep+x`, seed 19):

| Suite | K | Attacker wins | Defender wins | Time loss |
|---|---|---|---|---|
| `titan_attack` | 0 | 54.0% | 16.0% | 22.1% |
| | 1 | 57.1% | 17.3% | 17.3% |
| `warlock_attack` | 0 | 76.0% | 6.8% | 8.3% |
| | 1 | 74.5% | 9.3% | 6.5% |
| `warlock_defend` | 0 | 17.2% | 49.4% | 21.9% |
| | 1 | 20.3% | 47.8% | 18.4% |
| `ranger_attack` | 0 | 91.5% | 4.3% | 0.3% |
| | 1 | 89.3% | 5.8% | 0.3% |

Time losses fall in every comparison that has any. The attacker's wins rise on the Titan-attack suite (+12.7 ± 3.2
with the attacker alone, +3.1 ± 3.2 with both sides) and are level elsewhere. The zero lines of the two tables differ
by 4.8 on other seeds, so the suite's own spread is of that size.

### Where the remaining time losses are (60 fights a scenario, the weight on)

Jungle (Titan, Behemoth, two Cyclops, two Gargoyles against Behemoth, three Cyclops, Gargoyle) 57%; desert 28%; swamp
28%; mountains 25%; hills 23%; marsh 12%; tundra 10%; the other five 0 to 7%. The last round averages 5.5 to 6.7 in
those: even fights between heavy creatures that are not finished in seven rounds, not an attacker standing back. That
is for the game's battle estimate to know before the attack, not for the battle player to fix.

## Test (a game trial, 2.5 hours; then seed 9 if it is not behind)

    TRIAL_CHUNKS=2 tools/trial.sh E193-clock "battle_clock_titan=1" 1000 ai+r+h
    TRIAL_CHUNKS=2 tools/trial.sh E193-clock-s9 "battle_clock_titan=1" 1000 ai+r+h --seed 9

Record both line-ups by seat, and if the logs give it, the share of battles lost on time by the `+x` and plain seats.

**What would mean what.** The weight acts only where a Titan's legion attacks and the clock is short, a battle or two
a game at most, so a level game result is the likely outcome and does not speak against it. Behind by two errors over
both seed sets: deleted, and off in the GUI's player. Otherwise it stays in the GUI's player at the user's word.

## Results

Second machine, build `9ee60d6`, tests passed, `TRIAL_CHUNKS=2`, 1,000 games a line-up. Numbers only.

| Run | Line-up | Wins by seat (%) | Lone seat | s a game (wall) | Mean length |
|---|---|---|---|---|---|
| `E193-clock`, usual seeds | `+x,plain,plain` | 31.2 / 32.8 / 32.3 | `+x` 31.2 | 5.9 | 71 player-turns |
| | `+x,+x,plain` | 31.3 / 32.9 / 32.9 | plain 32.9 | 5.3 | 72 |
| `E193-clock-s9`, seed 9 | `+x,plain,plain` | 33.1 / 32.5 / 31.7 | `+x` 33.1 | 4.7 | 71 |
| | `+x,+x,plain` | 30.6 / 36.2 / 29.2 | plain 29.2 | 5.5 | 73 |

Margin on the usual seeds: **-1.7 +- 2.1** (31.2 less 32.9). 11,275 s in all. Not stopped as behind, so
`E193-clock-s9` (seed 9) started at 22:32 UTC.

Margin on seed 9: **+3.9 +- 2.1** (33.1 less 29.2); each line-up one part of 1,000 games, 10,232 s in all.

The two seed sets together: lone `+x` 32.15, lone plain 31.05, **+1.1 +- 1.5**.

The share of battles lost on time is not in the trial logs (they give wins, put out, first out and game length by
kind of player only), so it is not recorded here.

## Verdict

## Verdict (31 December, the laptop)

**Level in games: +1.1 +- 1.5 over the two seed sets** (-1.7 on the usual seeds, +3.9 on seed 9). The battle gain (wins
49% to 62% on fresh Titan-legion attacks, time losses 26% to 14%) does not show as a game gain or a loss at this size.
It stays on in the GUI's player as the user's rule ("should at least try to win") and off by default.
