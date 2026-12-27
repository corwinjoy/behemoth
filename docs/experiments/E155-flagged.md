# E155: does the searched reply change the flagged decisions

The block is in `BIG_MACHINE.md`. Second machine, build `93fe120`, ctest passed, 27 December 04:15 to
04:18 UTC. Run as written: `JOBS=32 tools/flagged.sh E155-reply "reply=0"`. The log is
`results/E155-reply.log`, committed as it is. No verdict: the laptop reads the changed one.

- **1 of 25 decisions changed** between the reply search off (`reply=0`) and on (the default).
- **186 seconds** for the whole run (two decisions a position, 32 at a time).
- **25 of the 34 positions gave a line.** The other 9 gave none, so they are not in the count:

| Position | Snapshot | What `game_sim --explain` said |
|---|---|---|
| `2026-12-13T22-16-44`, `22-21-42`, `22-21-47`, `22-24-43`, `22-49-47` | turns 32 to 37 of one game | "move 354 of the record cannot be made" |
| `2026-12-03T16-08-32`, `17-17-20`, `20-03-50` | Blue or Red moves, turns 20, 10, 10 | read, but no "seed 1 chooses" line |
| `2026-12-20T03-12-27` | Battle over: both legions destroyed | read to the end of the record, no decision to make |

The changed one:

| Position | Flagged then | Reply off | Reply on |
|---|---|---|---|
| `2026-12-22T19-40-41`, turn 31, Green moves (rolled 4) | Move to 21, attacking from below | 37: Minotaur Ogre Ogre Ogre Troll -> 41 Marsh | 120: Cyclops Cyclops Cyclops Ranger -> 21 Desert (attacks 21: Centaur Centaur Centaur Lion Lion) |

With the reply on, the choice is the attack on 21 that was flagged. Each line is the first move chosen
on seed 1 only; a turn's other moves are not compared.
