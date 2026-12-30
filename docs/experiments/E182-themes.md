# E182: legion themes - what a person's legions of each kind do, and three rules from it

The user, 29 December: legions fall into themes by what they hold (headed for the centre, "stomp" legions of Rangers
or Gorgons, legions waiting on a Hydra, Behemoth legions on the Jungle line), and a plan should follow the theme.
This file first measures the themes in the saved games, then tests three rules where the person and the AI differ.

Looked up first: E016, E124, E126, E127, E157, E167 (which creature to muster: all level or behind in games), E137
(`centre_rung`, a trip to the centre when the roll offers the next creature: level), E174 (routes to the centre). None
covers the Jungle line or which legions attack.

## Part 1: the themes in the saved games

`python3 tools/themes.py tests/games/*.behemoth` (the replay of `tools/routes.py`; one row per legion per movement
phase of its owner). The AI seats in these games are the GUI's player of that day.

30 games, 8884 legion-phases.

### 1. By theme

| Theme | Side | Legion-phases | Titan in it | Stayed | Attacked | Mustered | Mustered what | Ended on | Ring it ended on |
|---|---|---|---|---|---|---|---|---|---|
| centre | person | 762 | 35% | 26% | 5% | 39% | Ranger 20%, Unicorn 20%, Minotaur 13% | Plains 19%, Marsh 18%, Brush 15% | outer 58%, inner 22%, centre 17%, tower 3% |
| centre | AI | 352 | 21% | 30% | 12% | 42% | Ranger 29%, Cyclops 13%, Troll 12% | Marsh 22%, Brush 21%, Plains 17% | outer 47%, inner 42%, centre 8%, tower 3% |
| stomp | person | 276 | 1% | 23% | 9% | 41% | Ranger 27%, Troll 16%, Lion 15% | Plains 22%, Marsh 20%, Brush 19% | outer 51%, inner 38%, tower 6%, centre 5% |
| stomp | AI | 508 | 23% | 27% | 13% | 37% | Ranger 35%, Gorgon 18%, Guardian 14% | Brush 23%, Plains 21%, Marsh 19% | outer 44%, inner 40%, tower 13%, centre 3% |
| hydra | person | 373 | 16% | 26% | 5% | 42% | Ranger 36%, Griffon 12%, Wyvern 11% | Plains 23%, Brush 20%, Marsh 17% | outer 55%, inner 35%, centre 7%, tower 2% |
| hydra | AI | 291 | 10% | 27% | 7% | 41% | Ranger 42%, Wyvern 13%, Griffon 9% | Brush 25%, Marsh 21%, Plains 16% | inner 49%, outer 46%, tower 4%, centre 1% |
| jungle | person | 265 | 20% | 21% | 9% | 39% | Gorgon 42%, Serpent 19%, Behemoth 12% | Brush 31%, Plains 20%, Jungle 17% | inner 69%, outer 26%, tower 5%, centre 0% |
| jungle | AI | 89 | 34% | 30% | 11% | 28% | Gorgon 76%, Behemoth 8%, Guardian 4% | Brush 40%, Plains 19%, Marsh 18% | inner 67%, outer 25%, tower 7%, centre 1% |
| pair | person | 574 | 23% | 26% | 6% | 50% | Ranger 28%, Lion 20%, Cyclops 13% | Brush 21%, Plains 19%, Marsh 18% | outer 46%, inner 39%, centre 12%, tower 3% |
| pair | AI | 992 | 23% | 29% | 6% | 48% | Ranger 41%, Cyclops 12%, Troll 12% | Brush 21%, Plains 21%, Marsh 20% | outer 45%, inner 44%, centre 6%, tower 6% |
| cyclops | person | 357 | 6% | 23% | 5% | 50% | Gorgon 35%, Cyclops 26%, Behemoth 19% | Brush 34%, Jungle 20%, Plains 18% | inner 61%, outer 32%, tower 7% |
| cyclops | AI | 755 | 18% | 26% | 8% | 42% | Gorgon 52%, Cyclops 22%, Behemoth 7% | Brush 33%, Jungle 17%, Marsh 15% | inner 58%, outer 36%, tower 5%, centre 0% |
| early | person | 1196 | 13% | 29% | 3% | 43% | Troll 23%, Cyclops 22%, Lion 22% | Plains 22%, Marsh 20%, Brush 18% | outer 49%, inner 42%, centre 5%, tower 4% |
| early | AI | 2094 | 27% | 32% | 3% | 43% | Cyclops 27%, Troll 20%, Lion 19% | Brush 24%, Plains 20%, Marsh 18% | inner 43%, outer 42%, tower 13%, centre 2% |

### 2. The theme's own land, when the roll offers it free of enemies

| Theme | Land | Side | Went there |
|---|---|---|---|
| centre | Tundra/Mountains | person | 62 / 108 (57%) |
| centre | Tundra/Mountains | AI | 9 / 15 (60%) |
| pair | Tundra/Mountains | person | 34 / 69 (49%) |
| pair | Tundra/Mountains | AI | 32 / 69 (46%) |
| hydra | Desert/Swamp | person | 35 / 57 (61%) |
| hydra | Desert/Swamp | AI | 23 / 42 (55%) |
| jungle | Jungle | person | 26 / 28 (93%) |
| jungle | Jungle | AI | 2 / 6 (33%) |
| cyclops | Brush/Jungle | person | 60 / 66 (91%) |
| cyclops | Brush/Jungle | AI | 101 / 121 (83%) |

### 3. Stomp legions: what they muster, and whom they attack

| Side | Legion-phases | Mustered | Of those, a creature it held two or more of | Attacked | Of the attacks, six or seven high |
|---|---|---|---|---|---|
| person | 276 | 113 / 276 (41%) | 53 / 113 (47%) | 25 / 276 (9%) | 56% |
| AI | 508 | 188 / 508 (37%) | 97 / 188 (52%) | 67 / 508 (13%) | 63% |

### 4. Hydra legions on a Desert or Swamp: by roll

| Side | Legion-phases | Stayed or ended on one again: roll 1 | 2 | 3 | 4 | 5 | 6 |
|---|---|---|---|---|---|---|---|
| person | 127 | 4 / 19 (21%) | 8 / 22 (36%) | 5 / 21 (24%) | 6 / 9 (67%) | 8 / 25 (32%) | 19 / 31 (61%) |
| AI | 128 | 5 / 13 (38%) | 8 / 30 (27%) | 9 / 22 (41%) | 11 / 20 (55%) | 7 / 18 (39%) | 16 / 25 (64%) |

### 5. Attacks by theme: how tall the attacker

| Theme | Side | Attacks | Height 1-3 | 4-5 | 6 | 7 |
|---|---|---|---|---|---|---|
| centre | person | 41 | 5% | 44% | 32% | 20% |
| centre | AI | 41 | 5% | 41% | 34% | 20% |
| stomp | person | 25 | 4% | 40% | 24% | 32% |
| stomp | AI | 67 | 0% | 37% | 33% | 30% |
| hydra | person | 17 | 24% | 29% | 29% | 18% |
| hydra | AI | 20 | 10% | 30% | 40% | 20% |
| jungle | person | 25 | 12% | 56% | 24% | 8% |
| jungle | AI | 10 | 0% | 30% | 30% | 40% |
| pair | person | 35 | 17% | 40% | 26% | 17% |
| pair | AI | 55 | 18% | 40% | 33% | 9% |
| cyclops | person | 19 | 21% | 63% | 11% | 5% |
| cyclops | AI | 61 | 16% | 57% | 15% | 11% |
| early | person | 33 | 76% | 21% | 0% | 3% |
| early | AI | 69 | 48% | 29% | 14% | 9% |

What the tables show:

- **The Jungle line is the largest gap.** With a Behemoth or Serpent the person takes an offered Jungle 26 of 28 times
  and 19% of that legion's musters are Serpents; the AI's seats took it 2 of 6 times, mustered no Serpent, and took a
  Gorgon in 76% of musters. The person also reaches the theme three times as often (265 legion-phases against 89).
- **Centre legions:** the person's end 17% of moves in the centre (AI 8%) and attack on 5% of turns (AI 12%). Offered
  the centre, both take it alike (57% and 60%; with the pair 49% and 46%): the gap is in the approach (E174).
- **Stomp and Hydra legions are played alike.** Like-for-like musters 47% against 52%; attacks 9% against 13%; a Hydra
  legion on a Desert or Swamp stays or lands on one again on a 6 in 61% against 64%.
- **Behemoth legions do not circle the outer ring** (26% of moves end there for the person, 25% for the AI): they
  follow the Jungles, which lie on both rings.

## Part 2: three rules, each a setting, off by default

| Setting | Rule |
|---|---|
| `jungle_rung=2` | As `centre_rung`: a legion the roll lets into a Jungle free of enemies, to muster a Behemoth or Serpent there, goes |
| `cyclops_third=1` | The real player, with two Cyclops and no Gorgon or Behemoth, musters the third Cyclops before a Gorgon (see below) |
| `keeper_doubt=2` | An attack by a legion holding a Warbear, Minotaur, Giant, Dragon or Colossus (not the Titan's) must beat the best move that is not an attack by two standard errors |

Each fires in some positions, so each is a position test (CLAUDE.md): mine 400 games for where it changes the decision,
then play 48 spread positions on, 30 games either way. `cyclops_third` is mined on top of `jungle_rung=2` on both
sides (`--base-x`), since without the trip the third Cyclops leads nowhere.

What the result means: ahead by two errors over the 48, adopt (then one game trial on seed 9 for cost elsewhere);
level, delete, and keep the tables as the finding; behind, delete. The Jungle trip pays at once (the muster is made on
arrival), so the play-on's limit (no follow-through) does not excuse a level result here. `keeper_doubt` withholds
attacks, and withheld attacks have tested level or behind in every form so far (E128, E160, OVERVIEW 4.3): a level
result is the expected one.

### The Cyclops line, muster by muster (the user, 29 December: "look through our games and see what we do")

Moves that ended on a Brush or Jungle with room to muster and two or more of the line on offer, 30 games:

| Legion holds | Person took | AI took |
|---|---|---|
| Brush: two Cyclops, no Gorgon, no Behemoth | **Cyclops 27, Gorgon 16** | **Gorgon 90, Cyclops 5** |
| Brush: two Cyclops, one Gorgon | Gorgon 6, Cyclops 2 | Gorgon 30, Cyclops 3 |
| Brush: three Cyclops (any Gorgons, any Behemoths) | Gorgon 54, Cyclops 1 | Gorgon 50 |
| Jungle: three Cyclops | Behemoth 32 | Behemoth 22 |
| Jungle: two Behemoths | Serpent 12 | Serpent 1 |

The one decision that differs is the first row. Split: with no other legion of theirs on the line (two or more
Cyclops, or a Behemoth) the person took the Cyclops 11 times to 3, with one already 16 to 15; in the Titan's legion 5
to 1; an enemy could roll onto the land in only 2 of the 43. Once a legion has three Cyclops both sides take Gorgons
in the Brush and the Behemoth and Serpent in the Jungle whenever offered. So the AI does not climb to the Serpent
because it seldom holds three Cyclops (`muster_rule=1`, the GUI's since 27 December, takes the Gorgon first; so does
the trial player's `muster_pick`), not because it declines the Behemoth. A first rule, `serpent_third` (a third
Cyclops for a legion with a Behemoth), was withdrawn the same day at the user's word and deleted: with a Behemoth and
two Cyclops both sides take the Gorgon or the Behemoth.

A third Cyclops first has been level in games twice (E016; E127, only when nothing threatens). Neither had the Jungle
trip, so the third Cyclops led to a Behemoth only by chance; hence the test on top of `jungle_rung=2`.

## Results

(the machine fills this in)

**Changed 29 December, about 20:15 UTC (laptop):** `centre_rung` and `jungle_rung` no longer send a legion onto a land
that an enemy legion of 0.8 of its worth can reach in two moves; the lookahead decides there. From the user's game of
that day (turn 34: three Lions sent to 1000 beside a six in 1, where the lookahead preferred 5000; now a case in
`tests/positions/cases.txt`). A Jungle test begun before this change ran the unguarded rule: say which build each
test ran on.

Second machine. Each test: mined from 400 games (seed 3), 48 positions drawn with `SPREAD=1`, 30 games either way.
A difference is the mover's share of wins after the setting's line less after the other's, in points. No verdict.

| Test | Build | Differed (of 400) | Stage | Median turn, all / the 48 | Mean difference | Ahead / behind by more than 14 | Time |
|---|---|---|---|---|---|---|---|
| `jungle_rung=2` against the default | `d7ba25f` | 370 | Move 322, Split 45, Flee 3 | 30 / 27.5 | **+1.3 +- 1.3** | 5 / 0 | mine 733 s, play-on 5,707 s |
| `keeper_doubt=2` against the default | `d7ba25f` | 275 | Move 246, Split 27, Flee 2 | 37 / 34 | **+1.6 +- 1.7** | 6 / 4 | mine 1,107 s, play-on 6,051 s |
| `cyclops_third=1` on `jungle_rung=2` (both sides with `jungle_rung=2`) | `b2d408f` | 389 | Move 240, Muster 129, Split 14, Flee 6 | 20 / 19 | **+2.9 +- 1.9** | 6 / 3 | mine 191 s, play-on 7,174 s |

By stage among the 48: Jungle at Move +1.3 +- 1.4 (44), at Split +0.9 +- 4.8 (4); keeper at Move +2.5 +- 1.8 (42),
at Split -4.4 +- 4.8 (6); Cyclops at Move +2.7 +- 2.5 (25), at Muster +0.4 +- 3.0 (18), at Split +14.2 +- 8.0 (4), at
Flee +6.7 (1). Turns of the 48: Jungle 19 to 54, keeper 15 to 79, Cyclops 9 to 34. The Cyclops mean is 1.5 standard
errors.

**Jungle: how many differing first moves were a move into a Jungle.** Of the 322 positions that differ at Move, the
setting's line has a move into a Jungle (lands 5, 12, 19, 26, 33, 40, 104, 114, 125, 135) that the default's line
lacks in **29**; the default's line has one the setting's lacks in 19; in 7 more both lines have one, to different
Jungles or by different legions. So in 267 of the 322 neither line's differing moves enter a Jungle. Of the 48
played, 4 are among the 29. (Counted from `playon.txt` by comparing the two lines' `Move to` entries; a move that
ends beside a Jungle, to enter it next turn, is not counted.)

No Serpent test was run: the change to `cyclops_third` arrived during the Jungle play-on, and the run was switched
before the third step began. Logs: `results/E182-jungle.log`, `results/E182-keeper.log`,
`results/E182-cyclops.log`.

## Verdict (laptop, 30 December)

- `jungle_rung=2`: **level** (+1.3 ± 1.3 over the positions). Deleted.
- `keeper_doubt=2`: **level** (+1.6 ± 1.7). Deleted.
- `cyclops_third=1` (tested on `jungle_rung=2`): +2.9 ± 1.9, a candidate, not a result. It was measured before the
  user's conditions went in (no third Cyclops where the legion has no room for the Behemoth, or is a rangestrike
  stack). Kept as a setting, on in the GUI's player at the user's word; to be repeated alone with the conditions.
