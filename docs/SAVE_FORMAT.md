# Saved games and scenarios

A saved game, a snapshot and a scenario written by hand are the same thing:
a text file, one thing per line, that **Load game** opens and
`game_sim --explain FILE` reads. The reader and writer are
`engine/state_text.cpp`.

## A scenario by hand

```
behemoth 1
# Green to move with a 3: attack the Swamp, or go for a muster?
game turn=21 stage=Move mover=Green roll=3
player Red   tower=600 score=24
player Blue  tower=400
player Green tower=200
legion Red   100: Titan Ogre Ogre Troll
legion Blue  142: Ogre Ogre Troll Troll
legion Blue  41:  Titan Angel Ranger Ranger
legion Green 3:   Ogre Ogre Troll
legion Green 104: Titan Angel Cyclops Cyclops
```

That is a whole file. The rules for writing one:

- The first line is `behemoth 1`. Lines starting with `#` are notes.
- **Players** come in turn order and are always called Red, Blue, Green,
  Gold, Black, Brown, however many play. Each needs its `tower=` (100 to
  600). `score=` is 0 if left out; the Titan's strength follows from it.
- **Legions**: `legion <player> <land>: <creatures>`. The land is the
  number printed on the masterboard. One to seven creatures, by name, in any
  order. Every player still in the game needs a Titan somewhere.
- **The `game` line**: `turn=` counts player-turns from 1; `mover=` is whose
  turn it is; `stage=` is where in the turn. The useful ones to start from
  are `Split` (the start of a turn, before the roll - the default) and
  `Move` (the roll made: give `roll=`).
- Everything else follows from what is written: the caretaker's stacks are
  what the legions leave, each player has twelve markers less its legions,
  and every legion counts as seen by everyone.
- Who is a person: `humans Green` (or several names, or `humans none`).
  Left out, the choice in the window's mode box decides.

A mistake is reported with its line: `line 9: 'Ogr' is not understood in a
legion line`.

## Everything a saved game can hold

| line | words |
|---|---|
| `game` | `turn=` `stage=` `mover=` `roll=` `winner=`, flags `teleport_used` `summoned` |
| `player <name>` | `tower=` `score=` `turns=` (turns completed) `markers=`, flags `dead` `mulligan_used` |
| `legion <player> <land>:` | creatures, flags `moved` `mustered` `teleported`, `from=<land>` (where it began the turn), `entered=Right\|Bottom\|Left` (the side it attacks from), `slot=<n>` |
| `stock` | `<creature>=<count>` for every creature, when creatures have died and the stacks are not simply what the legions leave |
| `engagement` | `attacker=` `defender=` `victor=` `donor=` (legion slots), `defender_owner=`, `acquire_next=` `acquire_last=` `dying=` `battle_units=`, flags `may_summon` `may_reinforce` |
| `battle` | `terrain=` `side=` `round=` `phase=Maneuver\|Strike\|StrikeBack` `active=Attacker\|Defender` `pending=Roll\|Carry` `reinforcements=<creature>,...` `arrival=` `striker=` `target=` `dice=` `strike_number=` `excess=`, flags `time_loss` `summon_angel` `summon_archangel` `defender_lost_unit` `summon_window` `summon_window_used` `summoned` `reinforced` `ranged` |
| `unit Attacker\|Defender <creature>` | `hex=<A1..F4>` (left out: not yet on the field), `hits=` `power=` (a Titan's), flags `dead` `moved` `struck` |

Stages: Setup, Split, Roll, Move, PickEngagement, Flee, AttackerConcede,
DefenderConcede, Battle, Acquire, Summon, Reinforce, Muster, Over.

A legion's slot is its place in the list, counting from 0, unless `slot=`
says otherwise; `engagement` and `shown` lines refer to legions by slot. The
`battle` and `unit` lines appear only with `stage=Battle`. Between engagements
the `engagement` line is what was left of the last one; it can be deleted.

After the game come the lines of the window that saved it:

- `knowledge <hex>`: what an onlooker and each player have seen of the
  others' legions. This is the one part not meant for people, and it is tied
  to the build that wrote it. Delete the lines (or load the file in another
  build) and every legion counts as seen.
- `humans ...`: who is played by a person.
- `shown <slot> <creature> turn=<n> <what it showed>`: musters seen, for the
  "Mustered this round" list.
- `log`, and after it the log to the end of the file.

The dice are not saved: a loaded game rolls afresh.
