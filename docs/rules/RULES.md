# Rules reference (implementation spec)

A restatement, in our own words, of the rules the engine must implement.
Section numbers in brackets (e.g. [7.1]) refer to the original rulebook
("The Law of Titan", Avalon Hill 1982) so any point can be checked against
the source. The verbatim rulebook is **not** in this repo (copyright); a local
text extraction may live at `docs/rules/TitanRules.txt` (git-ignored).

Two further sources have been checked against this document:

- The 2008 third edition rulebook (Valley Games). Its rules text is the 1982
  text with a few clarifications, cited here as [v3 n.n] where it adds
  something; it renumbers the battle sections (rangestriking is 12, striking
  13) and calls arches "spheres". Its character chart has misprints (Cyclops
  is given the Dragon's line; Hydra loses its rangestrike), so the 1982 chart
  is the one followed — Colossus' data agrees with it, and the tests check
  that.
- Bruno Wolff's errata and clarifications, collected in §11.

Terminology used in code: *land* = masterboard space, *legion* = stack,
*creature* = any character counter (lords and demi-lords included, unless a
rule distinguishes them), *muster* = recruit.

Items marked **VERIFY** were not recoverable from the rulebook text (they are
printed charts/maps) and must be checked against a physical copy or the
Colossus data files before they are trusted. Colossus keeps all of them in
`variants/Default/` of https://github.com/cleka/colossus-titan (GPLv2):
`DefaultMap.xml` (board + signs), `DefaultCre.xml` (stats, natives, stack
counts), `DefaultTer.xml` (muster trees), `Battlelands/*.xml` (battle maps).

---

## 1. Components and static data

### 1.1 Creatures [3.x, Character Chart 3.5]

| Creature | Class | Power | Skill | Rangestrike | Flies | Value |
|---|---|---|---|---|---|---|
| Titan | Lord | 6 + score/100 | 4 | no | no | power × 4 |
| Angel | Lord | 6 | 4 | no | yes | 24 |
| Archangel | Lord | 9 | 4 | no | yes | 36 |
| Guardian | Demi-lord | 12 | 2 | no | yes | 24 |
| Warlock | Demi-lord | 5 | 4 | yes (magic) | no | 20 |
| Behemoth | Creature | 8 | 3 | no | no | 24 |
| Centaur | Creature | 3 | 4 | no | no | 12 |
| Colossus | Creature | 10 | 4 | no | no | 40 |
| Cyclops | Creature | 9 | 2 | no | no | 18 |
| Dragon | Creature | 9 | 3 | yes | yes | 27 |
| Gargoyle | Creature | 4 | 3 | no | yes | 12 |
| Giant | Creature | 7 | 4 | yes | no | 28 |
| Gorgon | Creature | 6 | 3 | yes | yes | 18 |
| Griffon | Creature | 5 | 4 | no | yes | 20 |
| Hydra | Creature | 10 | 3 | yes | no | 30 |
| Lion | Creature | 5 | 3 | no | no | 15 |
| Minotaur | Creature | 4 | 4 | yes | no | 16 |
| Ogre | Creature | 6 | 2 | no | no | 12 |
| Ranger | Creature | 4 | 4 | yes | yes | 16 |
| Serpent | Creature | 18 | 2 | no | no | 36 |
| Troll | Creature | 8 | 2 | no | no | 16 |
| Unicorn | Creature | 6 | 4 | no | no | 24 |
| Warbear | Creature | 6 | 3 | no | no | 18 |
| Wyvern | Creature | 7 | 3 | no | yes | 21 |

- Value = power × skill. Range strength = power / 2 rounded down.
- Power = dice rolled when striking = hits needed to kill. Skill = battle
  movement allowance and input to the strike number.
- Slain **creatures** are gone for the rest of the game. Slain **lords and
  demi-lords** go back to the caretaker and can be acquired/mustered again
  [3.2, 9.5] — but not until the engagement in which they died is over [12.6].
- Caretaker stack sizes (from Colossus): Titan 6, Angel 18, Archangel 6,
  Guardian 6, Warlock 6, Behemoth 18, Centaur 25, Colossus 10, Cyclops 28,
  Dragon 18, Gargoyle 21, Giant 18, Gorgon 25, Griffon 18, Hydra 10, Lion 28,
  Minotaur 21, Ogre 25, Ranger 28, Serpent 10, Troll 28, Unicorn 12,
  Warbear 21, Wyvern 18.

### 1.2 Masterboard [2.1, 7.3–7.5]

96 lands, 11 terrain types (Brush, Desert, Hills, Jungle, Marsh, Mountains,
Plains, Swamp, Tundra, Woods, Tower). Each border between adjacent lands may
carry signs that gate movement. Board topology and sign placement are taken
from Colossus (`engine/data_generated.inc`); the tests confirm 96 lands, six
towers, the sign-pairing rule of [7.3] and full connectivity.

### 1.3 Muster trees [18.2, Mastercharts]

Read left to right: "Gargoyle x 2 --> Cyclops" means two Gargoyles in the
legion qualify it to muster a Cyclops. Holding any creature on the chain also
lets the legion muster that creature or anything to its left (§6).

| Terrain | Tree |
|---|---|
| Brush | Gargoyle x 2 --> Cyclops x 2 --> Gorgon |
| Desert | Lion x 3 --> Griffon x 2 --> Hydra |
| Hills | Ogre x 3 --> Minotaur x 2 --> Unicorn |
| Jungle | Gargoyle x 2 --> Cyclops x 3 --> Behemoth x 2 --> Serpent |
| Marsh | Ogre x 2 --> Troll x 2 --> Ranger |
| Mountains | Lion x 2 --> Minotaur x 2 --> Dragon x 2 --> Colossus |
| Plains | Centaur x 2 --> Lion x 2 --> Ranger |
| Swamp | Troll x 3 --> Wyvern x 2 --> Hydra |
| Tundra | Troll x 2 --> Warbear x 2 --> Giant x 2 --> Colossus |
| Woods | Centaur x 3 --> Warbear x 2 --> Unicorn |
| Tower | see §6.3 |

### 1.4 Battlelands [2.2]

One 27-hex map per terrain, with per-hex hazards, elevations and hexside
hazards, taken from Colossus (`engine/data_generated.inc`). Not yet checked
against the printed sheets — **VERIFY** by eye once the battle lab can draw
them.

---

## 2. Setup [5.x]

- 2–6 players. Each gets 12 legion markers and one Titan.
- Each player is assigned a distinct Tower at random (die roll, rerolling
  clashes). Highest tower number plays first; play then proceeds clockwise
  round the table [5.1, 6.0]. Seating is not otherwise defined by the rules,
  so the engine takes the turn order as an input (default: towers in
  descending order).
- Each player starts with two legions on their Tower: 2 Centaurs, 2 Gargoyles,
  2 Ogres, 1 Titan, 1 Angel, divided so each legion has one lord and three
  creatures. The division is the player's choice and is secret.
- Starting legions cannot split until the player's second turn [5.2].
- A player never has more than one Titan, and it cannot be replaced [3.1,
  19.0].
- Winner: last Titan standing [1.1].

## 3. Legions [4.x]

- At most one legion per land (except transiently during a split, and during
  an engagement).
- Max 7 creatures. A 7-high legion cannot muster, be reinforced, acquire or
  summon an angel; it can still move and teleport [4.1].
- A player can have at most as many legions as they hold markers (12, plus
  markers captured from eliminated players) [4.2].
- **Split** [4.3, 6.1]: only in the Commencement phase, i.e. before the
  movement roll [6.2], and not on the player's first turn [5.2].
  - Needs a spare legion marker [4.2]. Every resulting legion must have at
    least 2 creatures, so the legion being split needs at least 4. A legion
    of 6 or 7 may split three ways.
  - Which creatures go where is secret.
  - The parts start the movement phase stacked in the same land. At least one
    of them must move this turn if any of them has a legal move; several may
    move, but not to the same land.
  - "Legal move" includes a move that attacks: if the only legal move for
    the stack is into an enemy legion, it must be made.
  - The mover is **not** obliged to move some other legion out of the way to
    create a legal move for the split legions [7.1]. A player may even use
    this deliberately, parking another legion on the only free destination.
  - Legions still stacked together when movement ends recombine into one
    legion and the spare marker goes back to the player. So a split where
    nothing could move is undone entirely, and a three-way split where only
    one part moved becomes a two-way split [4.3; see §11.1 for which marker
    is kept].
- A legion with no creatures is removed and its marker returns to its owner
  [4.4].
- Legion contents are hidden from other players except where a rule forces a
  reveal (mustering, teleport, battle) [4.5]. No trading or transferring
  creatures between legions except by split or summoning [4.6].
- A legion stays in play until it is eliminated; a player cannot disband one,
  nor swap or change markers of legions in play [4.6, 4.7].

## 4. Turn structure [6.x]

A turn belongs to one player (the *mover*) and has four phases in order:

1. **Commencement** — optional splits.
2. **Movement** — roll one die; move legions (§5). At least one legion must
   move if any has a legal non-teleport move; if none has, nothing need move.
3. **Engagement** — resolve every engagement the mover created, in the
   mover's chosen order, each one fully before the next (§7).
4. **Enlistment** — each legion that moved and survived may muster one
   creature (§6). Room is judged now, not when the legion moved: a 7-high
   legion that had its angel summoned away during the engagement phase can
   muster [6.4].

Stack shortages: a legion that defended successfully has first call on
scarce creatures, ahead of the mover's own musters [6.4].

**Mulligan** [7.6]: on a player's very first turn only, a player unhappy
with the movement roll may roll once more; the second roll is binding. The
option does not carry over to later turns, and the starting division of the
two legions cannot be changed because of it.

## 5. Masterboard movement [7.x, 8.x]

- Legions move one at a time, each at most once per turn, as a whole [7.0].
- A moving legion must travel exactly the number of lands rolled, unless it
  enters a land holding an enemy legion, where it stops and an engagement
  begins [7.1].
- It may pass through lands holding the mover's own legions but not end
  there, unless that legion moves away first. The mover is never forced to
  move a legion just to make room [7.1].
- Nothing may move into or through a land where an engagement is already
  pending this turn (teleport excepted) [7.1].

### 5.1 Signs [7.3–7.5]

Signs sit on the border between two lands and point at the land they lead to.

| Sign | First step of a move | Continuing through |
|---|---|---|
| **Block** | *Must* leave in this direction, whatever other signs the land has [v3 7.4] | no effect |
| **Arch** | *May* leave in this direction | no effect |
| **Arrow** | From a Tower, may leave along any of its arrows | May continue along an arrow, but never back the way it came |
| **Triple arrow** | May leave in this direction, unless the land also has a Block | *Must* continue in this direction |

Blocks and arches only affect the first step of a move; arrows and triple
arrows also govern passing through.

On the standard board single arrows appear in just two places: on the six
Towers (three each, so a legion can leave a Tower three ways) and on the six
innermost lands (1000–6000), which carry a Block plus two arrows — a legion
*starting* there must leave by the Block, while one *passing through* picks
either arrow. No land has both single and triple arrows, so "must continue"
is never in conflict with "may continue".

### 5.2 Teleportation [8.x]

Only on a movement roll of 6, at most one teleporting legion per turn,
always optional.

- **Tower teleport** [8.1]: a legion containing a lord that starts its move
  on a Tower may go to any other unoccupied Tower, or to any unoccupied land
  within 6 lands of its Tower counted along adjacent lands, ignoring signs
  and any legions on the way (engaged or not). It cannot end where it began.
  The player must reveal the lord that enables it.
- **Titan teleport** [8.2]: once the player's score is ≥ 400 (Titan power
  ≥ 10), the Titan's legion may teleport from anywhere to any land holding an
  enemy legion and attack it — except a land where another of the mover's
  legions is already engaged. It cannot go to an empty land. The Titan must
  be revealed. The attacker then chooses its entry side (§8.2).
- A legion that could teleport may instead move normally, or not move [8.3].

## 6. Mustering [18.x]

- **Eligible**: the legion moved this turn and survived any engagement, or it
  is the defender in a battle (reinforcement, §8.7). Not 7-high. At most one
  muster per legion per game-turn [18.0] — so a legion can be reinforced as a
  defender in another player's turn and muster again in its own.
- **Qualified** (non-Tower terrain), using that terrain's tree (§1.3). A
  legion may muster a creature on the tree in any of three ways:
  - **Up**: it holds the required number of the creature one step to the
    left (2 Ogres in Marsh --> Troll).
  - **Same**: it holds one of that creature (1 Troll in Marsh --> Troll).
  - **Down**: it holds one of any creature further right on the same tree
    (1 Ranger in Marsh --> Troll or Ogre; 1 Colossus in Mountains -->
    Dragon, Minotaur or Lion). One is enough, whatever the numbers on the
    tree say.
- Steps cannot be skipped going up (2 Lions in Mountains give a Minotaur,
  not a Dragon).
- Down-mustering matters in play: it is how a legion of big creatures picks
  up the mid-tree creature it needs a second or third of, how a legion
  recruits something when the top creature's stack is exhausted, and — since
  the recruiter must be on this terrain's tree — why a Colossus musters in
  Tundra and Mountains but nothing in Brush.
- The player reveals the creature(s) that qualify the muster — only as many
  as needed, and may choose which qualifying set to show [18.4] (e.g. show
  one Troll rather than two Ogres to take a Troll).
- Mustering is optional, and the legion need not take the best creature it
  qualifies for.
- The creature must be available in the caretaker's stacks. If the stack is
  empty the legion may take any other creature it qualifies for; it may turn
  out that there is nothing it can take [v3 18.3].
- Mustering and summoning or acquiring an angel are separate acts: one does
  not use up the other [v3 18.0].

### 6.3 Tower mustering [18.5]

- Any eligible legion may take a Centaur, Gargoyle or Ogre regardless of
  contents.
- Warlock: legion contains the player's Titan, or already contains a Warlock.
- Guardian: legion contains three identical non-lords, or already contains a
  Guardian. (Following Colossus, demi-lords count: three Warlocks qualify.
  The rulebook says "three identical Creatures".)

## 7. Engagements [9.x]

An engagement starts when a moving legion enters a land holding an enemy
legion. Mover = attacker. It must end with at least one of the two legions
eliminated. Both players see each other's legion before deciding [9.1].
Resolution options, in order:

1. **Flee** [9.2] — defender only, only as its first response (not after
   proposing an agreement or accepting battle), and only if the legion has no
   lord. Defender is eliminated; attacker takes no losses and scores **half**
   the defender's value (rounded down). Those points can still earn an Angel
   (§9), but no angel may be *summoned* afterwards [15.2].
2. **Negotiated agreement** [9.3] — any mutually agreed outcome that
   eliminates at least one legion and only involves creatures present.
   Winner scores the loser's full value; mutual elimination scores nothing.
   Either side may refuse and insist on battle.
3. **Concession** [9.4] — once fleeing is declined, either player may concede
   at any time (including mid-battle). The conceder's legion is eliminated,
   the winner takes no further losses and scores full value. Any legion may
   be conceded, including the Titan's — which eliminates the player (§9).
4. **Battle** (§8).

After any resolution [9.5, 16.x]: loser's value is added to the winner's
score (§9); slain creatures are removed permanently, lords/demi-lords return
to the caretaker; survivors stay in the land.

## 8. Battle [10.x–15.x]

Fought on the battleland for the land's terrain. Perfect information: both
legions are fully revealed.

### 8.1 Structure [10.0, 10.3, 10.5]

- Up to 7 rounds. Each round: defender maneuver → strike phase → attacker
  maneuver → strike phase.
- In every strike phase **both** sides strike; the side that just maneuvered
  strikes first and only that side may rangestrike. Strikes are simultaneous
  in effect: creatures killed in a phase still make their strikes and are
  removed at the end of the phase [10.6, 12.0].
- **Time loss**: if the battle is not over when the defender's 8th maneuver
  would begin, the attacker's legion is eliminated and the defender scores
  **nothing** [10.5].

### 8.2 Entry [10.1, 10.2, 10.4, 11.1]

- The attacker enters on the side of the battleland corresponding to the
  side of the land its legion moved in through; the defender enters on the
  opposite side. Attacker always gets a wide (4-hex) side, defender a narrow
  (3-hex) side.
- A creature's first hex on entering must be on its entry side and costs
  movement as usual. Creatures not brought on during their side's first
  maneuver are eliminated (and count for scoring). A summoned angel or a
  reinforcement must also enter in the maneuver in which it arrives; if it
  does not, the summon or muster simply did not happen (§11).
- **Tower**: attacker always enters from the fixed lower-left side. The
  defender is deployed directly inside the walls in place of its first
  maneuver and does not move that phase. A later reinforcement enters from
  the side opposite the attacker, as usual [10.2]. The third edition words
  this as the defender deploying before the battle and skipping its first
  maneuver, so that the first real maneuver is the attacker's [v3 10.2,
  10.3]; the sequence and the round count are the same either way.
- **Titan teleport** attack: attacker picks any wide side (except in a Tower).

### 8.3 Maneuver [11.x]

- Creatures move one at a time, each at most once per phase, up to skill
  hexes. Any number may stay put. Nothing may leave the map.
- A creature that starts the phase adjacent to an enemy is *in contact* and
  cannot move. Moving past enemies is free — contact only binds at the start
  of a phase [11.3]. (Cliffs break contact, §8.6.)
- Non-flyers cannot enter occupied hexes. Flyers can cross occupied hexes
  and ignore hazards in flight (except Volcano), but must end in a legal,
  empty hex [11.5].
- *Slowing* hazards make the hex cost 2 to enter; with only 1 movement left
  the hex cannot be entered. A flyer landing in a hex that would slow it pays
  2 for that hex [11.4]. Slowing effects on the same hex do not add up.
  *(Colossus default)*
- Hazards affect entering a hex, never leaving it — except that a cliff
  cannot be crossed in either direction [11.4].
- Unused movement is lost [11.6].

### 8.4 Striking [12.x]

- Every creature adjacent to a living enemy must strike once per strike
  phase; the owner chooses order and targets.
- Roll dice = power. Each die ≥ strike number is a hit.
- **Strike number** = 4 − attacker skill + defender skill, clamped to 1..6
  (matches the rulebook examples — skill 2 vs 3 → 5, skill 2 vs 4 → 6 — the
  printed Strike Chart of the third edition, and Colossus'
  `BattleStrike.getStrikeNumber`).
- Hazards may modify dice and skill (§8.6).
- Hits accumulate for the whole battle; a creature dies when hits ≥ power.
  Damage does not reduce ability. Survivors heal fully after the battle
  [12.3].
- **Carry-over** [12.4]: excess hits beyond what kills the target may be
  applied to another adjacent enemy, provided that enemy's strike number is
  not higher than the one used. The striker may *declare a higher strike
  number than needed* before rolling to make carry-over to a harder target
  possible. Carry-over is optional.
- A striker using a hazard bonus cannot carry over to a target against which
  the bonus would not apply, but may forgo the bonus to enable carry-over
  [12.5].

### 8.5 Rangestriking [13.x]

- Only by the side that just maneuvered, only by creatures with the ability,
  only at non-adjacent targets, never while in contact. No carry-over.
  A creature next to an enemy only across a cliff is not in contact and may
  rangestrike something else [v3 13.5 example].
- A creature killed by a rangestrike while not adjacent to any enemy gets no
  strike of its own that phase [v3 12.0].
- Dice = power / 2 rounded down.
- Range counts both end hexes. Max range = skill, and never more than 4.
  Range 3 strikes at normal skill; range 4 at skill − 1.
- Line of fire: straight line between hex centres. If it runs exactly along
  a hexside, the striker picks which of the two hexes it passes through (so
  it is blocked only if both are). Blocked by intervening creatures of either
  side and by certain hazards (§8.6).
- **Lords** are immune to rangestrikes, except from a Warlock.
- **Warlock**: rangestrike is never blocked or modified by hazards or
  creatures, and reaches range 4 at full skill. Still cannot rangestrike in
  contact.
- Rangestrikes and normal strikes may be interleaved in any order [13.4].

### 8.6 Hazards [Hazards Chart 11.7]

"Native" = listed for that hazard. Hex hazards:

| Hazard | Natives | Movement | Strike | Rangestrike |
|---|---|---|---|---|
| Plain | – | – | – | – (elevation matters for line of fire) |
| Tree | – | No entry for non-flyers; flyers cannot land | – | Blocks line of fire |
| Bramble | Gargoyle, Cyclops, Gorgon, Behemoth, Serpent | Slows non-natives | Non-native striking a native in bramble: strike number +1. Non-native striking *out of* bramble: skill −1 | Native target in bramble vs non-native shooter: strike number +1. Non-native shooter: skill −1 per intervening bramble hex (shooter's and target's own hexes don't count) |
| Drift | Troll, Warbear, Giant, Colossus | Slows non-natives | Non-native takes 1 hit at the start of each strike phase spent in drift (may still strike if this kills it) | – |
| Volcano | Dragon only | Only Dragons may enter (flyers included) | Dragon striking from volcano: +2 dice | Dragon in volcano: +2 dice shooting out; strike number +1 for shots at it |
| Bog | Ogre, Troll, Ranger, Wyvern, Hydra | No entry for non-native non-flyers; non-native flyers cannot land | – | – |
| Sand | Lion, Griffon, Hydra | Slows non-native non-flyers | – | – |

Hexside hazards:

| Hazard | Natives | Movement | Strike | Rangestrike |
|---|---|---|---|---|
| Dune | Lion, Griffon, Hydra | – | Native striking down: +2 dice. Non-native striking up: −1 die. No carry-over up across a dune from a strike made across a non-dune side | One dune: only if shooter or target is in the dune's hex. Two: only if shooter and target occupy both dune hexes |
| Cliff | – | Non-flyers cannot cross | No striking across; creatures separated by a cliff are **not in contact** | Only if the shooter is atop the cliff and the target is not at its base, or the target is atop it and the shooter not at its base. One cliff may be combined with any number of slopes if shooter or target is in the hex atop the cliff. A cliff plus a dune only if one of them is in the dune's hex and the other in the cliff's hex |
| Slope | Ogre, Lion, Minotaur, Unicorn, Dragon, Colossus | Slows non-native non-flyers moving up | Native striking down: +1 die. Non-native striking up: skill −1 | 1–2 slopes: only if shooter or target occupies the slope's hex; 3: only if one is directly atop the third. Slopes before or after a cliff: see Cliff |
| Wall (Tower) | – | Slows non-flyers moving up | Striking down: skill +1. Striking up: skill −1 (any creature) | Skill −1 per wall crossed going up. One wall: shooter or target must be in the wall's hex. Two walls: one must be in the centre hex and neither directly beneath an outer wall |

Elevation: an intervening creature does not block a rangestrike if it is
lower than both shooter and target, or if it is at the base of a cliff that
the shooter or target is directly atop.

Warlocks are exempt from every rangestrike restriction in these tables
[13.5]. The engine's line-of-fire code is a port of Colossus' and is tested
against Colossus' own scenarios (`tests/test_battle.cpp`).

### 8.7 Reinforcement (defender) [14.x]

- At the start of the defender's **4th** maneuver the defender may muster one
  creature (normal qualification for the land, §6), if not 7-high (living
  creatures only). It must enter the map that phase from the defender's side.
- If the defender wins without having taken a reinforcement — won before
  round 4, was 7-high or could not bring it on in round 4, or simply passed
  — it may muster after the battle [14.0; §11.3 for the last case].
- One reinforcement per battle at most, and only for the defender [14.1].
- Also granted if the defender wins by agreement, or by the attacker
  conceding *after* placing creatures on the map — not if the attacker
  concedes before placing any [14.2].

### 8.8 Summoning an angel (attacker) [15.x]

- Once per player per engagement phase (across all of that turn's battles).
- In battle: only in the attacker's first maneuver after the first strike
  phase in which a defending creature was slain. If passed up, or the legion
  is 7-high then, the in-battle chance is gone.
- The Angel/Archangel comes from another of the attacker's legions that is
  not itself in an unresolved engagement; it enters from the attacker's side
  and stays with the new legion afterwards. An angel that already fought in
  a battle won earlier this phase may be summoned (it arrives healed), and
  so may one just acquired for points this phase [15.0, 17.1].
- Not if the summoning legion has 7 living creatures at that moment.
- If the attacker wins (by battle, agreement or defender's concession) and
  has not summoned this phase, it may summon after the fight. Not if the
  defender fled.

## 9. Scoring, angels and the Titan [16.x, 17.x, 19.x]

- Winner scores the sum of power × skill of the losing legion (creatures
  eliminated for failing to enter count too). Winner's own losses score
  nothing for anyone. Mutual elimination scores nothing. Fleeing scores half.
  Time loss scores nothing. Points cannot be refused.
- **Acquiring angels** [17.x]: each multiple of 100 the score crosses through
  an engagement win — by battle, concession, agreement or the defender
  fleeing — grants one Angel to the winning legion, immediately or not at
  all, if it has room and one is available. A multiple of 500 grants an
  Archangel instead (an Angel if no Archangel is available, or if the player
  prefers one, §11.6). Several multiples crossed at once grant several, as
  far as there is room. Optional. It competes with the post-battle muster or
  summon only for room: a legion of five or fewer can take both an Angel and
  a creature, a legion of six must choose one or neither [17.4, v3 17.4].
- **Titan power** = 6 + score / 100 (integer division) [19.1]. Titan teleport
  unlocks at power 10.
- **Titan slain** [19.3–19.4]: the Titan is removed at the end of that strike
  phase and the battle ends at once. The slayer, if any of its creatures
  survive, scores the Titan plus the Titan-legion creatures already slain
  (survivors of that legion don't count), and may take angels for it. If the
  slaying legion was wiped out too, nobody scores the battle. Conceding with
  the Titan's legion counts as the Titan being slain: the winner scores the
  whole legion [9.4, 20.4]. Then
  all the dead player's other legions are removed: each scores **half** value
  to the player it is currently engaged with, otherwise to the slayer. These
  half points raise Titan power but do **not** grant angels or
  reinforcements. The slayer takes over the dead player's legion markers.
- If both Titans die in the same strike phase neither scores (mutual
  elimination) — both players are out. If that leaves no Titans, the game is
  a draw.

## 10. Out of scope for the engine (v1)

- Concession during a battle [9.4] — not yet an action in the battle engine
  (M1); to be added with engagements.
- Negotiated agreements [9.3] — only flee / concede / fight are modelled.
- Table etiquette, dice mishaps, player resignation mid-game [20.x].
- Timed play and the short "TITANplus" variant [21.x].
- Over-7 legion correction [4.1] — the engine never creates such a legion.

## 11. Clarifications

From Bruno Wolff III's "Titan Errata and Clarifications"
(<http://wolff.to/titan/errata.html>, last updated 6 October 2013; restated
here in our own words, with thanks - the page itself is not in this repo, a
local copy may live at `docs/rules/errata.html`, git-ignored). The 2013 update
adds only the over-7 legion correction [4.1], which the engine never needs, and
notes on scoring that do not affect play. Wolff ran the Avaloncon Titan
tournament and answered rules questions on Avalon Hill's behalf, so these are
treated as authoritative where the rulebook is silent or ambiguous. Rulebook
sections in brackets. Points marked *(Colossus)* are not covered by Wolff and
follow Colossus' behaviour instead.

### 11.1 Splitting and movement

- The starting division into two legions of one lord and three creatures
  each is the only "split" of turn one [4.1, 5.2], and it cannot be changed
  after a mulligan [7.6]: the mulligan redoes the roll and the moves only.
- If no legion has a legal non-teleport move, the player need not move
  anything [6.2]. Teleporting is never forced, even to separate split
  legions [8.0, 4.3].
- A move that attacks is an ordinary move: if it is the only legal move for
  legions that must separate, or for the turn's one compulsory move, it must
  be made. *(Colossus)*
- A destination blocked by one of the player's own legions is not a legal
  move, and the player is never made to clear it. *(Colossus; agrees with
  rulebook 7.1)*
- On a roll of 6 a legion can loop back to the land it started on. That
  counts as having moved, both for the compulsory move and for mustering
  [6.2, 18.0].
- Split legions still together when movement ends recombine under the
  original marker. After a three-way split where the original marker moved
  away, the two left behind recombine under either of their markers [4.7].
- When several entry sides are possible for an attack, the mover chooses.
  (Table play: if they forget to say, it is picked at random [7.0] — the
  engine always requires the choice.)

### 11.2 Teleportation

- A tower teleport must end in a different land from where it started [8.1],
  and only in an unoccupied one — it cannot attack. *(Colossus for the last
  part)*
- A titan teleport cannot target a land where another of the mover's legions
  is already engaged [7.1, 8.2]. It may enter the battleland from any side,
  even one no normal move could use; a Tower is still entered from the
  bottom [10.4].
- A lord that teleported this turn may still be summoned in the same turn's
  engagement phase [8.0, 15.0].

### 11.3 Engagements

- The mover picks the next engagement after each one is resolved, not all in
  advance [9.1].
- Order within an engagement: the defender may flee before the attacker gets
  a chance to concede [9.2].
- Both legions become public knowledge once either side commits to fight.
  After a flight, an agreement or a concession before battle, the winner's
  legion is not revealed [9.1, 9.4].
- Concession [9.4]: the attacker may concede before the defender's first
  maneuver, then the defender before maneuvering. During battle either side
  may concede between strikes but not in the middle of one. Conceding
  pre-empts a time loss. Conceding after the opponent's Titan or whole
  legion is already slain is a mutual elimination [9.5].
- The defender earns the right to a reinforcement once the attacker has
  finished its first maneuver without conceding, or by winning through an
  agreement [14.2]. Passing it up in round 4 does not forfeit the muster
  after a win [14.0].
- The attacker earns the right to summon when the defender declines to flee.
  It may be passed up in battle and used after winning [15.0]. One summon
  per engagement phase in total — an Angel or an Archangel, never both.

### 11.4 Battle

- Entry hexes [2.2, 10.1]:

  | Attacker enters from | Attacker's hexes | Defender's hexes |
  |---|---|---|
  | Left | A3, B4, C5, D6 | D1, E1, F1 |
  | Right | F1, F2, F3, F4 | A1, A2, A3 |
  | Bottom | A1, B1, C1, D1 | F4, E5, D6 |
  | Tower (always bottom) | A1, B1, C1, D1 | deploys on C3, C4, D3, D4, D5, E3, E4 |

- Creatures may deliberately be left off the board in the first maneuver.
  They are slain and score normally, but they neither trigger nor prevent
  summoning: the trigger is the first defender that *entered* and died
  [10.1]. Leaving the Titan off eliminates the player.
- Entering nothing at all is not a concession; the battle ends at the end of
  that strike phase [10.1].
- A reinforcement or summoned angel must enter the board in that maneuver,
  in any order relative to the other moves. If it does not, the muster or
  summon never happened [10.1, 14.1, 15.1].
- Whether the battle is over is checked at the end of each strike phase. A
  legion wiped out before it could summon or reinforce has lost [15.0, 16.0].
- Elevation [11.7]: bog, bramble, drift and sand are at plain height; the
  volcano is as high as the highest mountain level; trees are higher than
  anything. Dunes are not elevation but do affect line of fire. A dune or
  wall hexside belongs to the hex on top of it.
- Sand slows neither flyers nor natives [11.7].
- Bramble defence is +1 to the defender's skill [11.7] (the same number as
  +1 to the strike number).
- Rangestrike *range* always uses the printed skill; hazard skill penalties
  affect only the strike number [11.7, 13.2].
- When a rangestrike has two unblocked paths, the striker chooses the path
  before rolling and takes that path's strike number [13.3]. The engine
  picks the better one automatically.
- Warlock [11.7, 13.5]: also ignores the Dragon-in-volcano defence, and can
  rangestrike between the top and base of a cliff.
- Rangestrikes are optional [13.4]. Aiming one at a lord with a non-Warlock
  is simply not legal [13.5].
- Strike numbers: a 6 always hits; a 1 does not always miss [12.7].
- Maximum effectiveness [11.7, 12.x]: a strike uses the most dice and the
  lowest strike number available, except that exactly the penalty needed to
  make a carry-over possible may be accepted — never more, and only when the
  carry-over could actually happen (more dice than the target has hits
  left).
- Carry-over [12.2–12.5]: the second target must be hittable with the same
  or a lower strike number and the same or more dice than were actually
  used. Where the hits go is chosen after the roll and is never compulsory.
  Once a carry target is chosen all remaining hits go onto it; only if it
  dies can the rest go on to another.
- Dunes [11.7]: hits carry up across a dune only if the original strike was
  itself up across a dune, natives included. Voluntarily dropping a die on a
  non-dune strike does not qualify. A wall bonus against one target does not
  prevent carry-over if dice and strike number match.
- Slain creatures cannot be chosen as targets [12.1].
- Drift damage is applied at the start of the strike phase, after the
  maneuver; a creature it kills still strikes [11.7].
- Time loss is checked after the attacker's seventh turn; the defender
  scores nothing for creatures slain in that battle [10.5].

Known deviation, inherited from Colossus' line-of-fire code: a rangestrike
from the top of a cliff across a dune should be blocked and is not.

### 11.5 Mustering

- Taking a Tower creature reveals nothing beyond the legion being non-empty
  [18.0].
- A legion whose last creature was summoned away is disbanded and cannot
  muster [18.1].
- After a Titan is killed, only the defender's reinforcement is barred;
  ordinary musters still happen. Nothing is mustered once the game is over
  [19.0, 19.4].

### 11.6 Scoring and elimination

- At a multiple of 500 the player may take an Angel instead of the
  Archangel, forfeiting that Archangel [17.0, 17.3]. The choice is made
  before an eliminated player's legions are revealed [19.4].
- Half points for an eliminated player's legions are totalled per receiving
  player and rounded once [19.4]. They never grant angels. *(the latter:
  Colossus, and rulebook 19.4)*
- Legions of an eliminated player are removed only after the victor's
  summon, so an angel in one of the victor's own engaged legions cannot be
  summoned out of it [15.3, 19.4].
- A Titan lost by time loss scores nothing for its legion; markers and the
  half points for the player's other legions are awarded as usual
  [10.5, 19.3].
- Mutual elimination where one side's Titan was slain: the survivor's owner
  gets half points for the dead player's unslain creatures, plus the markers
  [19.3, 19.4].
- Both Titans slain in the same battle: neither scores and nobody takes the
  markers; third players engaged with either one's other legions get the
  half points [19.3, 19.4].
- The eliminator inherits all of the loser's markers, including ones the
  loser had inherited [4.6].
- The game ends at the end of the final engagement [19.0].
