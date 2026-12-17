# E063 — the split rule and sets of three

**Question.** A person's splits in the game of 16 December (`saves/turn 57 ...`, Green) against
what the AI would split at the same points. Where do they differ, and is there a rule in it?

**What was compared.** The first split choice of each of Green's 20 split phases (laptop, the
GUI's player, 3 seeds each, all three agreed every time). Only the first choice of a phase was
asked, so a second legion split in the same phase is not compared.

| move | legion | the person | the AI |
|---|---|---|---|
| 92 | Centaur Centaur Gargoyle Lion Lion Lion Titan | Centaur Centaur | Lion Lion |
| 143 | Gargoyle Gargoyle Lion Lion Lion Ranger Titan | Gargoyle Gargoyle | Lion Lion |
| 391 | Angel Cyclops Cyclops Gorgon Troll Troll Troll | Troll Troll Troll | Troll Troll |
| 482 | Griffon Lion Lion Lion Minotaur Ranger Titan | Lion Lion | Lion Lion |
| 1000 | Angel Griffon Lion Minotaur Ranger Ranger Titan | Lion Ranger | no split |
| 1214 | Angel Behemoth Cyclops Cyclops Cyclops Gorgon Gorgon | Cyclops Cyclops | no split |
| 1234 | Griffon Minotaur Ranger Ranger Ranger Titan Warlock | Ranger Ranger | Ranger Ranger |
| 1259 | Angel Ranger Ranger Ranger Ranger Troll Troll | Troll Troll | Troll Troll |
| 1344 | Griffon Griffon Minotaur Ranger Ranger Titan Warlock | Ranger Ranger | no split |
| 1438 | Griffon Lion Lion Lion Minotaur Ranger Ranger | Lion Lion | Lion Lion |

**Reading (the laptop's).**
- The person never breaks a set that has yet to muster what it is for: three Lions with no
  Griffon (92, 143), three Trolls (391, sent away whole). The AI breaks it each time.
- Once the set has mustered (a Griffon beside the Lions at 482 and 1438, a Behemoth beside the
  Cyclops at 1214), the spent creatures are what the person sends away, as the strategy thread
  says ("split what has already mustered"). There the AI agrees or does not split.
- The person splits a full legion nearly every time; the lookahead declined three times.
- The person sometimes splits three off (144, 391); the rule only ever splits two.

**Setting.** `split_sets=W`: in the split rule, minus W for a pair whose leaving breaks a set that
has not mustered its next creature, plus W for a pair from a set that has. At the Lions position
(`tests/positions/play-1216/split-lions.behemoth`) with W=15 the Centaurs go and the Titan's legion
musters a Griffon next turn. E059's `split_steps`, a broader change to the same end, was behind
(29.5), so this is not turned on without a trial. Trials: BIG_MACHINE.md, E063.

## Big run

Second machine, 17 December, build `fa0d46f` (`stake_sets` on, `split_holds` still off), 192
threads; `tools/trial.sh`, three players, `ai+r+h`, 6,000 games a line-up. A share is ± 0.61 at
6,000 games (even is about 32.5); the margin is the lone new seat's share less the lone old seat's,
± 0.86.

| setting | lone new seat | lone old seat | margin | games a line-up | seconds |
|---|---|---|---|---|---|
| `split_sets=8` | 32.4 | 32.1 | +0.3 | 6,000 | 795 |
| `split_sets=15` | 31.4 | 32.9 | -1.5 | 6,000 | 765 |
| `split_sets=30` | 27.2 ± 1.21 | - | - | 1,500 (stopped: behind) | 98 |

8 is level, 15 is level (1.7 standard errors, on the behind side), 30 is behind by 4.4.

Logs: `results/E063-sets-8.log`, `E063-sets-15.log`, `E063-sets-30.log`.

## Verdict (17 December, laptop)

Level at 8 (32.4 / 32.1) and at 15 (31.4 / 32.9), behind at 30 (27.2). No strength in it either
way at the low weights. It is **on at 8** all the same, as an exception to dropping what tests
level: it is what the person whose game this came from asked for, it makes the suggested splits
the ones a person makes (the Lions position now sends the Centaurs away), and at 8 it costs
nothing measurable. Not to be raised: 30 loses five points.
