# E174: how a person routes legions, from the saved games

Third machine, branch `selfplay`. A measurement, not a trial. No verdict and no rules.

    python3 tools/routes.py tests/games/*.behemoth            # the tables below (markdown)
    python3 tools/routes.py --check tests/games/*.behemoth    # the replay checked against every record
    python3 tools/routes.py --dump tests/games/*.behemoth     # one line per legion per movement phase

## How the numbers were got

`tools/routes.py` replays each save's `moves` section in Python. That covers legions, splits (and split legions that
never separated rejoining at Done moving), musters, every battle strike, hit and carry, Angels summoned and taken,
reinforcements, flights, concessions, Titan deaths, scores and the caretaker's stock. The board, the muster trees
and the Tundra drifts are read from `engine/data_generated.inc`. Moves and musters are ports of
`engine/masterboard.cpp` and the move rules of `engine/game.cpp`. The tables are in `tools/routes_tables.py`.

**Checks** (`--check`): every move line's listed contents agree with the tracked legion. Every recorded move is
among the moves generated for its roll. For the 22 saves taken between turns, the final scores, stock and legions
agree with the save's snapshot (the 8 saved mid-battle or mid-muster were not compared). 0 disagreements over
30 games and 1,589 movement phases.

**Files:** all 32 load. Two pairs are the same game (same first 60 moves):

- `play-1216-turn23-20-55-21` is dropped for `play-1216-turn57-22-30-13`.
- `play-1223-turn68-01-34-32` and `play-1223-turn68` are identical; one is kept.

That leaves **30 games**, 29 with three seats and `Ethan1` with two. The person holds one seat each (the `humans`
line).

**What the saves do not give:**

- **Which AI build played.** The games run from 13 to 28 December, and the AI seats changed over that time; the
  AI's columns pool every build.
- **Seat counts are uneven.** The AI holds two seats in most games, so it has more legion-turns than the person.
- **Legion-turns are not independent.** The same legion and the same game recur. The errors in table 6 are for
  ranking only.
- **Musters are scored by power × skill.** "What the legion could muster" and "better" use the creature's power
  × skill (the Titan's own table aside). The saves do not say why a muster was chosen.

## Where the data differ from the user's description

Counts are the person's unless the AI is named; they are taken from the tables below.

- **Out of the centre.** On this board no move leads from one centre land to another. Every normal move out ends on
  the outer ring, r−1 lands past the entry land for a roll of r: a 1 back on the entry land, then Woods, Brush,
  Hills, Jungle, and Plains or Marsh. So there is no "circling back in" from the centre; only a 1 lands where the
  next turn can go straight back in. A legion in the centre either stays or leaves.
  - On a 1 the person left 35 times in 46.
  - On a 2 or a 4, when that Woods or Hills offered a centre creature or a Unicorn, the person left 22 times in 22
    and mustered each time.
  - The person also left on a 6 for a Plains or Marsh that offered something (21 of 23, 18 mustered, mostly
    Rangers). That is outside the description's exceptions.
  - When the land out offered nothing, the person stayed on a 5 (24 of 30) and a 4 (19 of 28), but left on a 2
    (19 of 26) and a 3 (17 of 22).
  - In 94 of the person's 294 legion-turns in the centre, the land the roll led out to was not free (held by one of
    its own legions or an enemy's).
- **Entering.** Only from the six outer lands 1, 8, 15, 22, 29 and 36 can a legion enter the centre, and from
  those any roll leads in unless something blocks the way.
  - With the pair or a centre creature, the person entered on about half the rolls that offered a free way in
    (119 of 226), the AI on 47 of 103.
  - Of the person's 195 legions that came to hold the pair outside the centre, 76 ever entered, after a median of
    4 turns; of the AI's 265, 50.
  - The person also went in with a single Troll or Lion (23 of 62 chances) and mustered the second there (Troll 13,
    Lion 10).
- **Outer circle.** Legions with two Cyclops or a Behemoth ended 33% of their moves on the outer ring and 63% on
  the inner (the AI 36% and 58%). Neither side keeps them circling the outer ring.
- **Hold.** Outside the centre, legions under 7 high stayed on 5% of the turns whose roll reached a free land
  offering better than their own land, and on 31% of the others. The AI: 11% and 33%.
- **Blocks and gifts (table 7, small counts).** The user's reading was that a blocker directly ahead is worth
  most, above all against a Titan's legion, one nearby less, and that a weak legion left in the centre is a gift.
  - **Directly ahead.** The centre land directly ahead of an entry land is on every path in, so a legion there
    shuts the way in to anything but an attack. That land was held in 10 of the person's legion-turns on an entry
    land and 34 of the AI's. The person attacked it in 6 of 10. The AI attacked it in 6 of 34, went another way in
    15 and stayed in 13.
  - **Against a Titan's legion.** The AI's Titan legions met a held land ahead 10 times: they stayed 7 times and
    went another way 3 times. The person's met one twice and attacked both times.
  - **Held further on.** When the land ahead was free but the path beyond was held one way round, legions with
    the pair still entered: the person 8 of 16, the AI 2 of 9. When it was held both ways none entered (0 of 9 and
    0 of 10); some attacked, the rest stayed or went elsewhere. Free, they entered 107 of 217 and 42 of 89.
  - **Gifts.** A legion of three or fewer stood in the centre where an enemy could attack it on that enemy's roll
    18 times in all. The person's were attacked 2 of 8 times, the AI's 7 of 10. The attackers mustered afterwards:
    nothing 6, Minotaur 2, Warbear 1. On their own turn, owners moved such legions when an enemy could reach them
    in 9 of 22 turns (the person) and 11 of 20 (the AI). Out of reach, they moved them in 29 of 71 and 10 of 25.

## Tables

<!-- generated by: python3 tools/routes.py tests/games/*.behemoth -->

Games: 30 (one file a game, the longest); seats: 30 the person's, 59 the AI's. Legion-turns (a legion of the mover in a movement phase): 3803 the person's, 5081 the AI's.

## 1. Which legions take which route

Each legion's life is cut into stretches of three of its owner's turns in a row (a last, shorter stretch is dropped). A stretch is **centre** if the legion stands in or ends a move in the centre in it, **stayed** if it did not move on two or more of the three, **outer** if every end land is on the outer ring (1-42), **inner** if every one is on the inner ring or a Tower, **both rings** otherwise. Rows by what the legion held when the stretch began. Counts of stretches.

**The person**

| At the start | Stretches | centre | outer | inner | both rings | stayed |
|---|---|---|---|---|---|---|
| pair: higher | 213 | 98 (46%) | 29 (14%) | 14 (7%) | 54 (25%) | 18 (8%) |
| pair: TT+LL | 1 | 0 (0%) | 0 (0%) | 1 (100%) | 0 (0%) | 0 (0%) |
| pair: TT | 116 | 29 (25%) | 15 (13%) | 20 (17%) | 42 (36%) | 10 (9%) |
| pair: LL | 159 | 42 (26%) | 25 (16%) | 30 (19%) | 38 (24%) | 24 (15%) |
| pair: one | 106 | 16 (15%) | 18 (17%) | 20 (19%) | 43 (41%) | 9 (8%) |
| pair: none | 537 | 35 (7%) | 69 (13%) | 136 (25%) | 214 (40%) | 83 (15%) |
| height 1-3 | 443 | 60 (14%) | 63 (14%) | 84 (19%) | 149 (34%) | 87 (20%) |
| height 4-5 | 458 | 98 (21%) | 67 (15%) | 88 (19%) | 169 (37%) | 36 (8%) |
| height 6 | 197 | 57 (29%) | 19 (10%) | 36 (18%) | 66 (34%) | 19 (10%) |
| height 7 | 34 | 5 (15%) | 7 (21%) | 13 (38%) | 7 (21%) | 2 (6%) |
| Titan | 222 | 66 (30%) | 33 (15%) | 36 (16%) | 72 (32%) | 15 (7%) |
| no Titan | 910 | 154 (17%) | 123 (14%) | 185 (20%) | 319 (35%) | 129 (14%) |
| all | 1132 | 220 (19%) | 156 (14%) | 221 (20%) | 391 (35%) | 144 (13%) |

**The AI**

| At the start | Stretches | centre | outer | inner | both rings | stayed |
|---|---|---|---|---|---|---|
| pair: higher | 90 | 20 (22%) | 11 (12%) | 17 (19%) | 23 (26%) | 19 (21%) |
| pair: TT | 201 | 13 (6%) | 29 (14%) | 45 (22%) | 75 (37%) | 39 (19%) |
| pair: LL | 169 | 26 (15%) | 25 (15%) | 41 (24%) | 43 (25%) | 34 (20%) |
| pair: one | 179 | 15 (8%) | 26 (15%) | 40 (22%) | 60 (34%) | 38 (21%) |
| pair: none | 839 | 35 (4%) | 112 (13%) | 207 (25%) | 293 (35%) | 192 (23%) |
| height 1-3 | 563 | 40 (7%) | 83 (15%) | 149 (26%) | 152 (27%) | 139 (25%) |
| height 4-5 | 534 | 36 (7%) | 62 (12%) | 127 (24%) | 223 (42%) | 86 (16%) |
| height 6 | 288 | 28 (10%) | 45 (16%) | 60 (21%) | 93 (32%) | 62 (22%) |
| height 7 | 93 | 5 (5%) | 13 (14%) | 14 (15%) | 26 (28%) | 35 (38%) |
| Titan | 367 | 25 (7%) | 45 (12%) | 69 (19%) | 129 (35%) | 99 (27%) |
| no Titan | 1111 | 84 (8%) | 158 (14%) | 281 (25%) | 365 (33%) | 223 (20%) |
| all | 1478 | 109 (7%) | 203 (14%) | 350 (24%) | 494 (33%) | 322 (22%) |

**Legions with the pair (two Trolls, two Lions, or a centre creature already).** From the first of its turns on which a legion holds one, outside the centre: whether it later enters the centre, how many of its turns that took, and on how many of those turns the roll offered a way in (a free centre land among its moves) that it did not take. "Never" counts legions that had not entered when they died, merged or the game ended.

| Side | Legions with the pair | Ever entered | Median turns to enter | Ways in not taken before entering | Never entered | Ways in not taken by those |
|---|---|---|---|---|---|---|
| person | 195 | 76 / 195 (39%) | 4.0 | 42 | 119 | 39 |
| AI | 265 | 50 / 265 (19%) | 3.0 | 20 | 215 | 57 |

## 2. Rolls taken and declined

**Could enter the centre on this roll** (a free centre land among the legion's moves; a centre land held by an enemy counts only as an attack, shown apart). Did it enter? By what it held.

| Side | Held | Entered, when it could freely | Attacked into it, when only an attack led in |
|---|---|---|---|
| person | higher | 62 / 109 (57%) | 2 / 6 (33%) |
| person | TT+LL | 0 / 0 | 0 / 0 |
| person | TT | 22 / 41 (54%) | 4 / 7 (57%) |
| person | LL | 35 / 76 (46%) | 2 / 5 (40%) |
| person | one | 23 / 62 (37%) | 0 / 2 (0%) |
| person | none | 12 / 81 (15%) | 2 / 6 (33%) |
| person | all | 154 / 369 (42%) | 10 / 26 (38%) |
| AI | higher | 9 / 15 (60%) | 1 / 2 (50%) |
| AI | TT+LL | 0 / 0 | 0 / 0 |
| AI | TT | 14 / 41 (34%) | 1 / 12 (8%) |
| AI | LL | 24 / 47 (51%) | 1 / 6 (17%) |
| AI | one | 26 / 73 (36%) | 3 / 9 (33%) |
| AI | none | 11 / 112 (10%) | 4 / 27 (15%) |
| AI | all | 84 / 288 (29%) | 10 / 56 (18%) |

**A legion in the centre**, by roll: where it went. "In" is another centre land (or round to its own); "stayed" is no move. Each cell: count, and in brackets how many of them mustered there.

*The person*

| Roll | Legion-turns | stayed | in | inner | outer | tower |
|---|---|---|---|---|---|---|
| 1 | 46 | 11 (0) | 0 (0) | 0 (0) | 35 (22) | 0 (0) |
| 2 | 44 | 12 (0) | 0 (0) | 0 (0) | 32 (11) | 0 (0) |
| 3 | 39 | 15 (0) | 0 (0) | 0 (0) | 24 (6) | 0 (0) |
| 4 | 62 | 33 (0) | 0 (0) | 0 (0) | 29 (15) | 0 (0) |
| 5 | 48 | 36 (0) | 0 (0) | 0 (0) | 12 (4) | 0 (0) |
| 6 | 55 | 25 (0) | 0 (0) | 1 (0) | 29 (20) | 0 (0) |
| all | 294 | 132 | 0 | 1 | 161 | 0 |

*The AI*

| Roll | Legion-turns | stayed | in | inner | outer | tower |
|---|---|---|---|---|---|---|
| 1 | 31 | 8 (0) | 0 (0) | 0 (0) | 23 (16) | 0 (0) |
| 2 | 15 | 5 (0) | 0 (0) | 0 (0) | 10 (3) | 0 (0) |
| 3 | 34 | 13 (0) | 0 (0) | 0 (0) | 21 (11) | 0 (0) |
| 4 | 21 | 12 (0) | 0 (0) | 0 (0) | 9 (5) | 0 (0) |
| 5 | 24 | 14 (0) | 0 (0) | 0 (0) | 10 (3) | 0 (0) |
| 6 | 12 | 6 (0) | 0 (0) | 0 (0) | 6 (4) | 0 (0) |
| all | 137 | 58 | 0 | 0 | 79 | 0 |

**The centre rule tested.** On this board every normal move out of a centre land ends on the outer ring: a roll of r lands r-1 lands past the entry land the centre land opens on (a 1 back on the entry land, a 2 on a Woods, a 3 a Brush, a 4 a Hills, a 5 a Jungle, a 6 a Plains or Marsh); no move leads from one centre land to another. So a legion in the centre either stays or goes out. By roll, and by what the land the roll leads out to would muster for it: a centre creature or a Unicorn (Warbear, Minotaur, Giant, Dragon, Colossus, Unicorn), something else, or nothing (a 7-high legion is offered nothing). Legion-turns that went out / all; then how many of those that went out mustered there. Teleports and attacks out are counted as going out.

*The person*

| Roll | Offers a centre creature or Unicorn | Offers another | Offers nothing | No free way out |
|---|---|---|---|---|
| 1 | - | 19 / 21, 18 | 10 / 11, 0 | 6 / 14, 4 |
| 2 | 8 / 8, 8 | 3 / 3, 3 | 19 / 26, 0 | 2 / 7, 0 |
| 3 | - | 4 / 5, 4 | 17 / 22, 0 | 3 / 12, 2 |
| 4 | 14 / 14, 14 | - | 9 / 28, 0 | 6 / 20, 1 |
| 5 | - | 4 / 4, 4 | 6 / 30, 0 | 2 / 14, 0 |
| 6 | - | 21 / 23, 18 | 3 / 5, 0 | 6 / 27, 2 |
| all | 22 / 22, 22 | 51 / 56, 47 | 64 / 122, 0 | 25 / 94, 9 |

*The AI*

| Roll | Offers a centre creature or Unicorn | Offers another | Offers nothing | No free way out |
|---|---|---|---|---|
| 1 | - | 17 / 22, 16 | 6 / 7, 0 | 0 / 2, 0 |
| 2 | 1 / 1, 1 | 1 / 1, 1 | 7 / 12, 0 | 1 / 1, 1 |
| 3 | - | 9 / 10, 9 | 7 / 13, 0 | 5 / 11, 2 |
| 4 | 4 / 5, 4 | - | 3 / 10, 0 | 2 / 6, 1 |
| 5 | - | 3 / 3, 3 | 6 / 11, 0 | 1 / 10, 0 |
| 6 | - | 4 / 6, 4 | 1 / 1, 0 | 1 / 5, 0 |
| all | 5 / 6, 5 | 34 / 42, 33 | 30 / 54, 0 | 10 / 35, 4 |

**To the outer ring from the centre:** the terrain landed on and what was mustered there.

| Side | Terrain | Mustered | Count |
|---|---|---|---|
| person | Brush | nothing | 19 |
| person | Brush | Gargoyle | 5 |
| person | Brush | Cyclops | 2 |
| person | Hills | nothing | 15 |
| person | Hills | Unicorn | 9 |
| person | Hills | Minotaur | 6 |
| person | Hills | Ogre | 1 |
| person | Jungle | nothing | 7 |
| person | Jungle | Cyclops | 2 |
| person | Jungle | Gargoyle | 2 |
| person | Marsh | Ranger | 15 |
| person | Marsh | nothing | 9 |
| person | Marsh | Troll | 6 |
| person | Plains | Ranger | 15 |
| person | Plains | nothing | 15 |
| person | Plains | Lion | 5 |
| person | Swamp | nothing | 1 |
| person | Woods | nothing | 17 |
| person | Woods | Unicorn | 5 |
| person | Woods | Warbear | 3 |
| person | Woods | Centaur | 2 |
| AI | Brush | nothing | 9 |
| AI | Brush | Gargoyle | 6 |
| AI | Brush | Cyclops | 3 |
| AI | Brush | Gorgon | 2 |
| AI | Hills | nothing | 8 |
| AI | Hills | Minotaur | 4 |
| AI | Hills | Ogre | 1 |
| AI | Jungle | nothing | 7 |
| AI | Jungle | Cyclops | 2 |
| AI | Jungle | Gargoyle | 1 |
| AI | Marsh | Ranger | 10 |
| AI | Marsh | Troll | 3 |
| AI | Marsh | nothing | 3 |
| AI | Plains | nothing | 6 |
| AI | Plains | Ranger | 5 |
| AI | Plains | Lion | 2 |
| AI | Woods | nothing | 4 |
| AI | Woods | Centaur | 2 |
| AI | Woods | Warbear | 1 |

**Mustered in the centre** (after a move that ended in the centre), by what it held.

| Side | Held | Mustered | Count |
|---|---|---|---|
| person | LL | Minotaur | 31 |
| person | LL | nothing | 4 |
| person | LL | Troll | 1 |
| person | LL | Lion | 1 |
| person | TT | Warbear | 20 |
| person | TT | nothing | 4 |
| person | TT | Troll | 2 |
| person | higher | Minotaur | 17 |
| person | higher | Giant | 12 |
| person | higher | Dragon | 11 |
| person | higher | Warbear | 11 |
| person | higher | nothing | 7 |
| person | higher | Colossus | 5 |
| person | higher | Troll | 1 |
| person | none | nothing | 14 |
| person | one | Troll | 13 |
| person | one | Lion | 10 |
| person | one | nothing | 1 |
| AI | LL | Minotaur | 18 |
| AI | LL | nothing | 7 |
| AI | TT | Warbear | 11 |
| AI | TT | nothing | 4 |
| AI | higher | Minotaur | 4 |
| AI | higher | Dragon | 3 |
| AI | higher | Warbear | 2 |
| AI | higher | nothing | 1 |
| AI | none | nothing | 15 |
| AI | one | Troll | 12 |
| AI | one | Lion | 10 |
| AI | one | nothing | 7 |

## 3. Building the pair

A legion with exactly one of the first creature of a pair (and not 7 high) whose moves on this roll reach a free land where the second can be mustered: what it mustered. "Other" is any other creature, mustered anywhere; "nothing" includes not moving. "Other worth more" counts the other musters that score more (power x skill) than the second of the pair.

| Pair | Side | Chances | Took the second | Other | Other worth more | Nothing |
|---|---|---|---|---|---|---|
| second Troll (toward a Warbear) | person | 93 | 64 / 93 (69%) | 14 / 93 (15%) | 6 | 15 / 93 (16%) |
| second Troll (toward a Warbear) | AI | 146 | 95 / 146 (65%) | 25 / 146 (17%) | 9 | 26 / 146 (18%) |
| second Lion (toward a Minotaur) | person | 101 | 74 / 101 (73%) | 24 / 101 (24%) | 23 | 3 / 101 (3%) |
| second Lion (toward a Minotaur) | AI | 139 | 82 / 139 (59%) | 28 / 139 (20%) | 26 | 29 / 139 (21%) |
| second Warbear (toward a Giant) | person | 20 | 20 / 20 (100%) | 0 / 20 (0%) | 0 | 0 / 20 (0%) |
| second Warbear (toward a Giant) | AI | 8 | 6 / 8 (75%) | 2 / 8 (25%) | 0 | 0 / 8 (0%) |
| second Minotaur (toward a Dragon) | person | 40 | 34 / 40 (85%) | 2 / 40 (5%) | 1 | 4 / 40 (10%) |
| second Minotaur (toward a Dragon) | AI | 18 | 11 / 18 (61%) | 4 / 18 (22%) | 1 | 3 / 18 (17%) |

Turns from a legion's first turn holding exactly one to its first holding two (legions that never got the second before they died, merged or the game ended are counted apart).

| First of the pair | Side | Legions with one | Got the second | Median turns | Mean turns | Never |
|---|---|---|---|---|---|---|
| Troll | person | 91 | 63 | 2 | 2.2 | 28 |
| Troll | AI | 109 | 84 | 2.0 | 2.6 | 25 |
| Lion | person | 94 | 68 | 2.0 | 2.6 | 26 |
| Lion | AI | 108 | 78 | 2.0 | 2.4 | 30 |
| Warbear | person | 29 | 19 | 3 | 3.6 | 10 |
| Warbear | AI | 15 | 8 | 3.0 | 3.2 | 7 |
| Minotaur | person | 44 | 31 | 3 | 3.5 | 13 |
| Minotaur | AI | 31 | 13 | 3 | 4.0 | 18 |

## 4. Outer circle

Legions with two or more Cyclops or a Behemoth. Moves (legion-turns that moved) by the ring they ended on; the terrain of the lands they stopped on (moves and stays); what they mustered.

| Side | Legion-turns | Moves | Outer | Inner | Tower | Centre |
|---|---|---|---|---|---|---|
| person | 718 | 571 | 186 (33%) | 358 (63%) | 24 (4%) | 3 (1%) |
| AI | 1115 | 822 | 300 (36%) | 476 (58%) | 41 (5%) | 5 (1%) |

| Side | Brush | Desert | Hills | Jungle | Marsh | Mountains | Plains | Swamp | Tower | Tundra | Woods |
|---|---|---|---|---|---|---|---|---|---|---|---|
| person | 243 (34%) | 31 (4%) | 10 (1%) | 135 (19%) | 81 (11%) | 0 (0%) | 124 (17%) | 42 (6%) | 37 (5%) | 5 (1%) | 10 (1%) |
| AI | 358 (32%) | 46 (4%) | 36 (3%) | 171 (15%) | 165 (15%) | 2 (0%) | 173 (16%) | 72 (6%) | 63 (6%) | 3 (0%) | 26 (2%) |

| Side | Mustered (over their moves) |
|---|---|
| person | nothing 241, Gorgon 121, Cyclops 58, Behemoth 55, Ranger 26, Lion 20, Serpent 16, Gargoyle 8, Guardian 8, Ogre 7, Troll 6, Warlock 4, Griffon 1 |
| AI | nothing 374, Gorgon 213, Cyclops 83, Ranger 52, Behemoth 28, Troll 22, Guardian 15, Gargoyle 14, Lion 10, Warlock 7, Ogre 1, Warbear 1, Centaur 1, Serpent 1 |

## 5. Staying

Legion-turns of legions under 7 high, outside the centre and not in a Tower. "Own land offers" is the best creature the land it stands on would give it after a move there; "rolls better" is on how many of the six rolls a move would reach a free land offering a creature worth more (power x skill) than that (teleports left out; the other legions as they stood when the phase began). Stayed: no move that turn. Legion-turns with no move at all on the roll are left out.

(Left out for having no move: 99 of the person's, 92 of the AI's.)

**Stayed, by how many of the six rolls would have mustered better** (all own-land offers together):

| Rolls better | Person: stayed / legion-turns | AI: stayed / legion-turns |
|---|---|---|
| 0 | 346 / 1281 (27%) | 523 / 1757 (30%) |
| 1 | 135 / 475 (28%) | 164 / 588 (28%) |
| 2 | 101 / 424 (24%) | 147 / 472 (31%) |
| 3 | 107 / 467 (23%) | 123 / 534 (23%) |
| 4 | 36 / 279 (13%) | 79 / 381 (21%) |
| 5 | 19 / 100 (19%) | 25 / 158 (16%) |
| 6 | 4 / 40 (10%) | 4 / 35 (11%) |

**The hold rule's test:** stayed, by whether this turn's roll reached a free land offering better than the own land.

|  | Person: stayed | AI: stayed |
|---|---|---|
| this roll offers better | 42 / 782 (5%) | 105 / 955 (11%) |
| this roll does not | 706 / 2284 (31%) | 960 / 2970 (32%) |

**Stayed, by what the own land offers** (the most common offers; counts over every number of rolls better):

| Own land | Person: stayed | AI: stayed |
|---|---|---|
| offers nothing | 311 / 1254 (25%) | 439 / 1483 (30%) |
| offers Troll | 92 / 396 (23%) | 156 / 588 (27%) |
| offers Cyclops | 75 / 268 (28%) | 146 / 552 (26%) |
| offers Gorgon | 49 / 241 (20%) | 84 / 416 (20%) |
| offers Ranger | 63 / 242 (26%) | 65 / 298 (22%) |
| offers Lion | 44 / 209 (21%) | 63 / 238 (26%) |
| offers Behemoth | 11 / 54 (20%) | 25 / 89 (28%) |
| offers Unicorn | 22 / 98 (22%) | 7 / 29 (24%) |
| offers Wyvern | 15 / 49 (31%) | 17 / 61 (28%) |
| offers Griffon | 18 / 68 (26%) | 12 / 40 (30%) |
| offers Minotaur | 12 / 36 (33%) | 10 / 40 (25%) |
| offers Warbear | 11 / 37 (30%) | 16 / 34 (47%) |

## 7. Blocks and gifts in the centre

The centre is a ring of six lands. A legion enters it only from the outer lands 1, 8, 15, 22, 29, 36, and its first step is always onto the centre land directly ahead (1: 1000, 8: 2000, 15: 3000, 22: 4000, 29: 5000, 36: 6000); a longer roll carries it on round the ring one way or the other. So for a legion on an entry land "the land ahead" is that one centre land, and "further on" is a centre land on the path of this roll beyond it. A legion leaves the centre in one step, to the outer land r-1 past the entry land. Legion strength is power x skill summed (a Titan at power 6).

**(a) The way in held.** Legions of the mover standing on an entry land, by what this turn's roll found on its paths into the centre, and what the legion did. Counts of legion-turns.

*The person*

| Legion | Paths in | Legion-turns | entered | attacked in the centre | went another way | attacked elsewhere | stayed |
|---|---|---|---|---|---|---|---|
| all | free | 342 | 143 (42%) | 0 (0%) | 86 (25%) | 5 (1%) | 108 (32%) |
| all | held further on, one way | 18 | 8 (44%) | 3 (17%) | 1 (6%) | 0 (0%) | 6 (33%) |
| all | held further on, both ways | 14 | 0 (0%) | 3 (21%) | 4 (29%) | 0 (0%) | 7 (50%) |
| all | directly ahead held | 10 | 0 (0%) | 6 (60%) | 3 (30%) | 1 (10%) | 0 (0%) |
| with the pair | free | 217 | 107 (49%) | 0 (0%) | 29 (13%) | 4 (2%) | 77 (35%) |
| with the pair | held further on, one way | 16 | 8 (50%) | 3 (19%) | 0 (0%) | 0 (0%) | 5 (31%) |
| with the pair | held further on, both ways | 9 | 0 (0%) | 2 (22%) | 2 (22%) | 0 (0%) | 5 (56%) |
| with the pair | directly ahead held | 8 | 0 (0%) | 5 (62%) | 2 (25%) | 1 (12%) | 0 (0%) |
| without | free | 125 | 36 (29%) | 0 (0%) | 57 (46%) | 1 (1%) | 31 (25%) |
| without | held further on, one way | 2 | 0 (0%) | 0 (0%) | 1 (50%) | 0 (0%) | 1 (50%) |
| without | held further on, both ways | 5 | 0 (0%) | 1 (20%) | 2 (40%) | 0 (0%) | 2 (40%) |
| without | directly ahead held | 2 | 0 (0%) | 1 (50%) | 1 (50%) | 0 (0%) | 0 (0%) |
| Titan | free | 89 | 40 (45%) | 0 (0%) | 18 (20%) | 1 (1%) | 30 (34%) |
| Titan | held further on, one way | 7 | 6 (86%) | 0 (0%) | 0 (0%) | 0 (0%) | 1 (14%) |
| Titan | held further on, both ways | 6 | 0 (0%) | 1 (17%) | 1 (17%) | 0 (0%) | 4 (67%) |
| Titan | directly ahead held | 2 | 0 (0%) | 2 (100%) | 0 (0%) | 0 (0%) | 0 (0%) |
| no Titan | free | 253 | 103 (41%) | 0 (0%) | 68 (27%) | 4 (2%) | 78 (31%) |
| no Titan | held further on, one way | 11 | 2 (18%) | 3 (27%) | 1 (9%) | 0 (0%) | 5 (45%) |
| no Titan | held further on, both ways | 8 | 0 (0%) | 2 (25%) | 3 (38%) | 0 (0%) | 3 (38%) |
| no Titan | directly ahead held | 8 | 0 (0%) | 4 (50%) | 3 (38%) | 1 (12%) | 0 (0%) |

*The AI*

| Legion | Paths in | Legion-turns | entered | attacked in the centre | went another way | attacked elsewhere | stayed |
|---|---|---|---|---|---|---|---|
| all | free | 195 | 72 (37%) | 0 (0%) | 66 (34%) | 4 (2%) | 53 (27%) |
| all | held further on, one way | 29 | 6 (21%) | 5 (17%) | 8 (28%) | 0 (0%) | 10 (34%) |
| all | held further on, both ways | 20 | 0 (0%) | 4 (20%) | 5 (25%) | 2 (10%) | 9 (45%) |
| all | directly ahead held | 34 | 0 (0%) | 6 (18%) | 15 (44%) | 0 (0%) | 13 (38%) |
| with the pair | free | 89 | 42 (47%) | 0 (0%) | 21 (24%) | 4 (4%) | 22 (25%) |
| with the pair | held further on, one way | 9 | 2 (22%) | 2 (22%) | 1 (11%) | 0 (0%) | 4 (44%) |
| with the pair | held further on, both ways | 10 | 0 (0%) | 0 (0%) | 2 (20%) | 2 (20%) | 6 (60%) |
| with the pair | directly ahead held | 10 | 0 (0%) | 3 (30%) | 4 (40%) | 0 (0%) | 3 (30%) |
| without | free | 106 | 30 (28%) | 0 (0%) | 45 (42%) | 0 (0%) | 31 (29%) |
| without | held further on, one way | 20 | 4 (20%) | 3 (15%) | 7 (35%) | 0 (0%) | 6 (30%) |
| without | held further on, both ways | 10 | 0 (0%) | 4 (40%) | 3 (30%) | 0 (0%) | 3 (30%) |
| without | directly ahead held | 24 | 0 (0%) | 3 (12%) | 11 (46%) | 0 (0%) | 10 (42%) |
| Titan | free | 41 | 17 (41%) | 0 (0%) | 16 (39%) | 0 (0%) | 8 (20%) |
| Titan | held further on, one way | 2 | 0 (0%) | 1 (50%) | 1 (50%) | 0 (0%) | 0 (0%) |
| Titan | held further on, both ways | 2 | 0 (0%) | 0 (0%) | 1 (50%) | 0 (0%) | 1 (50%) |
| Titan | directly ahead held | 10 | 0 (0%) | 0 (0%) | 3 (30%) | 0 (0%) | 7 (70%) |
| no Titan | free | 154 | 55 (36%) | 0 (0%) | 50 (32%) | 4 (3%) | 45 (29%) |
| no Titan | held further on, one way | 27 | 6 (22%) | 4 (15%) | 7 (26%) | 0 (0%) | 10 (37%) |
| no Titan | held further on, both ways | 18 | 0 (0%) | 4 (22%) | 4 (22%) | 2 (11%) | 8 (44%) |
| no Titan | directly ahead held | 24 | 0 (0%) | 6 (25%) | 12 (50%) | 0 (0%) | 6 (25%) |

When the land directly ahead was held: by the blocker's strength against the legion, and whether the blocker held a Titan.

| Side | Blocker | Legion-turns | entered | attacked in the centre | went another way | attacked elsewhere | stayed |
|---|---|---|---|---|---|---|---|
| person | enemy stronger (over 1.5x) | 1 | 0 | 0 | 1 | 0 | 0 |
| person | about even | 5 | 0 | 2 | 2 | 1 | 0 |
| person | enemy weaker (under 2/3) | 4 | 0 | 4 | 0 | 0 | 0 |
| person | enemy holds a Titan | 1 | 0 | 1 | 0 | 0 | 0 |
| person | enemy without a Titan | 9 | 0 | 5 | 3 | 1 | 0 |
| AI | enemy stronger (over 1.5x) | 10 | 0 | 0 | 7 | 0 | 3 |
| AI | about even | 20 | 0 | 4 | 7 | 0 | 9 |
| AI | enemy weaker (under 2/3) | 4 | 0 | 2 | 1 | 0 | 1 |
| AI | enemy holds a Titan | 10 | 0 | 2 | 6 | 0 | 2 |
| AI | enemy without a Titan | 24 | 0 | 4 | 9 | 0 | 11 |

Legions in the centre: whether the land the roll led out to was held by an enemy, and whether the legion went out (attacking it, if held) or stayed.

| Side | Land out | Did | Legion-turns |
|---|---|---|---|
| person | exit free | went out | 147 |
| person | exit free | stayed | 77 |
| person | exit held | went out | 15 |
| person | exit held | stayed | 55 |
| AI | exit free | went out | 72 |
| AI | exit free | stayed | 33 |
| AI | exit held | went out | 7 |
| AI | exit held | stayed | 25 |

**(b) Stepping into the way of an enemy with the pair.** Moves that end on a centre land or an entry land; of them, those onto a land that an enemy legion holding the pair (two Trolls, two Lions or a centre creature) could reach on some roll next turn, with the other legions where they stood after the move; and the height of the legions that did so.

| Side | Onto | Moves | In reach of an enemy with the pair | Height 1-3 | 4-5 | 6 | 7 |
|---|---|---|---|---|---|---|---|
| person | centre land | 165 | 21 / 165 (13%) | 6 | 12 | 3 | 0 |
| person | entry land | 254 | 31 / 254 (12%) | 5 | 14 | 11 | 1 |
| AI | centre land | 94 | 24 / 94 (26%) | 6 | 8 | 8 | 2 |
| AI | entry land | 217 | 39 / 217 (18%) | 10 | 10 | 14 | 5 |

**(c) A small legion left in the centre.** Legions of three or fewer standing on a centre land at the start of an enemy's turn in which one of that enemy's legions could attack it on the roll it got; how often it was attacked, and what the attacker mustered after. Sides are the small legion's owner.

| Small legion's side | Could be attacked | Attacked | Attacker mustered |
|---|---|---|---|
| person | 8 | 2 / 8 (25%) | nothing 1, Minotaur 1 |
| AI | 10 | 7 / 10 (70%) | nothing 5, Minotaur 1, Warbear 1 |

On the owner's own turn: small legions (three or fewer) in the centre, by whether an enemy legion could reach them on some roll next turn (the other legions as they stood), and whether the owner moved them.

| Side | Small legion | Legion-turns | Moved |
|---|---|---|---|
| person | in reach of an enemy | 22 | 9 / 22 (41%) |
| person | out of reach | 71 | 29 / 71 (41%) |
| AI | in reach of an enemy | 20 | 11 / 20 (55%) |
| AI | out of reach | 25 | 10 / 25 (40%) |

## 6. Where the AI differs most

Every share in tables 1 to 5 and 7 that was set beside the other side's, ranked by the difference over its standard error (both sides at least 20 cases); the five largest. The error treats each legion-turn as independent, which it is not (the same legion and the same game recur): read it as a ranking, not a test.

|  | Share | Person | AI | Person less AI, points |
|---|---|---|---|---|
| 1 | Table 1: stretches starting with all that are "centre" | 220 / 1132 (19%) | 109 / 1478 (7%) | +12 +- 1 |
| 2 | Table 1: stretches starting with all that are "stayed" | 144 / 1132 (13%) | 322 / 1478 (22%) | -9 +- 1 |
| 3 | Table 1: stretches starting with height 7 that are "stayed" | 2 / 34 (6%) | 35 / 93 (38%) | -32 +- 6 |
| 4 | Table 1: legions with the pair that ever enter the centre | 76 / 195 (39%) | 50 / 265 (19%) | +20 +- 4 |
| 5 | Table 5: stayed when this roll offers better | 42 / 782 (5%) | 105 / 955 (11%) | -6 +- 1 |

All the compared shares, by the same ranking:

| Share | Person | AI | Person less AI, points |
|---|---|---|---|
| Table 1: stretches starting with all that are "centre" | 220 / 1132 (19%) | 109 / 1478 (7%) | +12 +- 1 |
| Table 1: stretches starting with all that are "stayed" | 144 / 1132 (13%) | 322 / 1478 (22%) | -9 +- 1 |
| Table 1: stretches starting with height 7 that are "stayed" | 2 / 34 (6%) | 35 / 93 (38%) | -32 +- 6 |
| Table 1: legions with the pair that ever enter the centre | 76 / 195 (39%) | 50 / 265 (19%) | +20 +- 4 |
| Table 5: stayed when this roll offers better | 42 / 782 (5%) | 105 / 955 (11%) | -6 +- 1 |
| Table 1: stretches starting with pair: higher that are "centre" | 98 / 213 (46%) | 20 / 90 (22%) | +24 +- 6 |
| Table 1: stretches starting with pair: TT that are "centre" | 29 / 116 (25%) | 13 / 201 (6%) | +19 +- 4 |
| Table 1: stretches starting with pair: none that are "stayed" | 83 / 537 (15%) | 192 / 839 (23%) | -7 +- 2 |
| Table 1: stretches starting with pair: TT that are "stayed" | 10 / 116 (9%) | 39 / 201 (19%) | -11 +- 4 |
| Table 1: stretches starting with pair: higher that are "stayed" | 18 / 213 (8%) | 19 / 90 (21%) | -13 +- 5 |
| Table 1: stretches starting with pair: LL that are "centre" | 42 / 159 (26%) | 26 / 169 (15%) | +11 +- 4 |
| Table 7b: moves onto a centre land in reach of an enemy with the pair | 21 / 165 (13%) | 24 / 94 (26%) | -13 +- 5 |
| Table 5: stayed when 2 of six rolls would muster better | 101 / 424 (24%) | 147 / 472 (31%) | -7 +- 3 |
| Table 3: mustered the second Lion when on offer | 74 / 101 (73%) | 82 / 139 (59%) | +14 +- 6 |
| Table 1: stretches starting with pair: none that are "centre" | 35 / 537 (7%) | 35 / 839 (4%) | +2 +- 1 |
| Table 7b: moves onto a entry land in reach of an enemy with the pair | 31 / 254 (12%) | 39 / 217 (18%) | -6 +- 3 |
| Table 5: stayed when 0 of six rolls would muster better | 346 / 1281 (27%) | 523 / 1757 (30%) | -3 +- 2 |
| Table 4: Jungle legions' moves that end on the outer ring | 186 / 571 (33%) | 300 / 822 (36%) | -4 +- 3 |
| Table 1: stretches starting with height 7 that are "centre" | 5 / 34 (15%) | 5 / 93 (5%) | +9 +- 7 |
| Table 1: stretches starting with pair: LL that are "stayed" | 24 / 159 (15%) | 34 / 169 (20%) | -5 +- 4 |
| Table 2: with the pair, entered the centre when the roll let it | 119 / 226 (53%) | 47 / 103 (46%) | +7 +- 6 |
| Table 5: stayed when this roll does not | 706 / 2284 (31%) | 960 / 2970 (32%) | -1 +- 1 |
| Table 2: with no Troll or Lion, entered the centre when the roll let it | 12 / 81 (15%) | 11 / 112 (10%) | +5 +- 5 |
| Table 7c: small legions in the centre in reach of an enemy, moved by the owner | 9 / 22 (41%) | 11 / 20 (55%) | -14 +- 15 |
| Table 1: stretches starting with height 7 that are "outer" | 7 / 34 (21%) | 13 / 93 (14%) | +7 +- 8 |
| Table 3: mustered the second Troll when on offer | 64 / 93 (69%) | 95 / 146 (65%) | +4 +- 6 |
| Table 2: in the centre, went out (any roll) | 162 / 294 (55%) | 79 / 137 (58%) | -3 +- 5 |
| Table 1: stretches starting with pair: TT that are "outer" | 15 / 116 (13%) | 29 / 201 (14%) | -1 +- 4 |
| Table 7a: on an entry land, Titan, way in free: entered | 40 / 89 (45%) | 17 / 41 (41%) | +3 +- 9 |
| Table 7a: on an entry land, with the pair, way in free: entered | 107 / 217 (49%) | 42 / 89 (47%) | +2 +- 6 |
| Table 1: stretches starting with pair: higher that are "outer" | 29 / 213 (14%) | 11 / 90 (12%) | +1 +- 4 |
| Table 2: in the centre, went out on a 4 | 29 / 62 (47%) | 9 / 21 (43%) | +4 +- 13 |
| Table 1: stretches starting with pair: none that are "outer" | 69 / 537 (13%) | 112 / 839 (13%) | -1 +- 2 |
| Table 1: stretches starting with pair: LL that are "outer" | 25 / 159 (16%) | 25 / 169 (15%) | +1 +- 4 |
| Table 5: stayed when 1 of six rolls would muster better | 135 / 475 (28%) | 164 / 588 (28%) | +1 +- 3 |
| Table 2: in the centre, went out on a 1 | 35 / 46 (76%) | 23 / 31 (74%) | +2 +- 10 |
| Table 5: stayed when 3 of six rolls would muster better | 107 / 467 (23%) | 123 / 534 (23%) | -0 +- 3 |
| Table 1: stretches starting with all that are "outer" | 156 / 1132 (14%) | 203 / 1478 (14%) | +0 +- 1 |

