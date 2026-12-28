# E168: two Titan defences a person won, refought

Second machine, build `b83d7b6`, `tools/titan_person.sh E168-titan-person 1000` (seed 5, 1,000 fights an arm).
13,149 s (3.7 hours): five arms ended within 19 minutes, and land 8 with the game's own defender ran alone on one
thread for the rest. No verdict.

Arms: **own** - the defender as the game plays it; **r1** - after the person's first maneuver; **r12** - after the
person's first two. Each share has an error of 1.6 points at most (1.2 to 1.6 here); a difference between two arms
up to 2.2. The Titan's figure is the lab's "dead, of those that fought", printed in whole percent.

| Battle | Defender | Defender wins | Attacker wins | Time loss | Titan dead | Creatures lost: attacker | defender |
|---|---|---|---|---|---|---|---|
| Tundra | own | 33.2 | 45.4 | 14.0 | 53 | 5.81 | 5.20 |
| Tundra | r1 | 32.2 | 45.3 | 14.8 | 53 | 5.87 | 5.28 |
| Tundra | r12 | 27.8 | 52.6 | 12.3 | 60 | 5.61 | 5.58 |
| Land 8 | own | 28.4 | 55.2 | 5.4 | 66 | 6.53 | 4.92 |
| Land 8 | r1 | 18.9 | 71.7 | 2.6 | 78 | 5.81 | 4.38 |
| Land 8 | r12 | 31.0 | 49.4 | 4.9 | 64 | 6.90 | 4.90 |

Differences in the defender's wins from **own** (error 2.0 to 2.1):

- Tundra: r1 -1.0; r12 **-5.4** (the attacker's wins +7.2, the Titan dead 53 to 60).
- Land 8: r1 **-9.5** (the attacker's wins +16.5, the Titan dead 66 to 78); r12 +2.6 (the attacker's wins -5.8,
  the Titan dead 66 to 64).
- Land 8, r12 against r1: +12.1 (the Titan dead 78 to 64).

The defender's dead by kind, of those that fought:

| Battle | Defender | Titan | Others |
|---|---|---|---|
| Tundra | own | 53 | Giant 16, Ranger 86, Warbear 83, Warlock 98 |
| Tundra | r1 | 53 | Giant 17, Ranger 94, Warbear 87, Warlock 81 |
| Tundra | r12 | 60 | Giant 8, Ranger 99, Warbear 84, Warlock 93 |
| Land 8 | own | 66 | Angel 83, Giant 81, Warbear 90 |
| Land 8 | r1 | 78 | Angel 98, Giant 32, Warbear 98 |
| Land 8 | r12 | 64 | Angel 99, Giant 64, Warbear 100 |

The Giant in the Tundra is the defender's reinforcement (reinforced in 57.7%, 50.7% and 76.3% of fights).

Log: `results/E168-titan-person.log`.

## Reading (laptop, 28 December)

**The person's placements are not what won these battles.** After the person's first two maneuvers the game's
defender does no better than from its own (Tundra -5.4, land 8 +2.6, error 2.1), and after the first alone it does
worse. The same day's replay of all 26 saved games agrees: of 698 maneuvers by a person, the 463 that differed from
the search's, fought on 16 times each way, come out level in every group (attacker or defender, with or without the
Titan, by round); the person's was 25 points of wins better in 31 and worse in 28. A "sealed corner" candidate for a
defending Titan in rounds 2 and 3 (the hexes with fewest open sides) was tried on these two battles, 64 fights each:
Tundra 41 to 44% won, land 8 25 to 17%; removed. What is left of the person's edge in battle is not in any single
placement the AI then plays on from: a plan held over several rounds, or the dice of the day (land 8 was restarted once).
