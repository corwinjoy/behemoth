# Rules reference (implementation spec)

A restatement, in our own words, of the rules the engine must implement.
Section numbers in brackets (e.g. [7.1]) refer to the original rulebook
("The Law of Titan", Avalon Hill 1982) so any point can be checked against
the source. The verbatim rulebook is **not** in this repo (copyright); a local
text extraction may live at `docs/rules/TitanRules.txt` (git-ignored).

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

Number = how many of the previous creature are needed to muster this one.

| Terrain | Tree |
|---|---|
| Brush | Gargoyle → 2 Cyclops → 2 Gorgon |
| Desert | Lion → 3 Griffon → 2 Hydra |
| Hills | Ogre → 3 Minotaur → 2 Unicorn |
| Jungle | Gargoyle → 2 Cyclops → 3 Behemoth → 2 Serpent |
| Marsh | Ogre → 2 Troll → 2 Ranger |
| Mountains | Lion → 2 Minotaur → 2 Dragon → 2 Colossus |
| Plains | Centaur → 2 Lion → 2 Ranger |
| Swamp | Troll → 3 Wyvern → 2 Hydra |
| Tundra | Troll → 2 Warbear → 2 Giant → 2 Colossus |
| Woods | Centaur → 3 Warbear → 2 Unicorn |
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
  clashes). Highest tower number plays first; play proceeds clockwise.
- Each player starts with two legions on their Tower: 2 Centaurs, 2 Gargoyles,
  2 Ogres, 1 Titan, 1 Angel, divided so each legion has one lord and three
  creatures. The division is secret.
- Starting legions cannot split until the player's second turn [5.2].
- Winner: last Titan standing [1.1].

## 3. Legions [4.x]

- At most one legion per land (except transiently during a split, and during
  an engagement).
- Max 7 creatures. A 7-high legion cannot muster, be reinforced, acquire or
  summon an angel; it can still move and teleport [4.1].
- A player can have at most as many legions as they hold markers (12, plus
  markers captured from eliminated players) [4.2].
- **Split** [4.3, 6.1]: only in the Commencement phase (before the movement
  roll). Each resulting legion needs ≥ 2 creatures. Three-way splits are
  allowed. Contents of each part stay secret. After a split at least one of
  the co-located legions must move this turn if it can; they may not end in
  the same land. If none of them can move, the split is undone.
- A legion with no creatures is removed and its marker returns to its owner
  [4.4].
- Legion contents are hidden from other players except where a rule forces a
  reveal (mustering, teleport, battle) [4.5]. No trading or transferring
  creatures between legions except by split or summoning [4.6].

## 4. Turn structure [6.x]

A turn belongs to one player (the *mover*) and has four phases in order:

1. **Commencement** — optional splits.
2. **Movement** — roll one die; move legions (§5). At least one legion must
   move if any can.
3. **Engagement** — resolve every engagement the mover created, in the
   mover's chosen order, each one fully before the next (§7).
4. **Enlistment** — each legion that moved and survived may muster one
   creature (§6).

Stack shortages: a defender's reinforcement has priority over the mover's
musters for scarce creatures [6.4].

**Mulligan** [7.6]: on a player's very first turn only, they may reroll the
movement die once; the second roll is binding.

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
| **Block** | *Must* leave in this direction | no effect |
| **Arch** | *May* leave in this direction | no effect |
| **Arrow** | From a Tower, may leave along any of its arrows | May continue along an arrow, but never back the way it came |
| **Triple arrow** | May leave in this direction, unless the land also has a Block | *Must* continue in this direction |

Blocks and arches only affect the first step of a move; arrows and triple
arrows also govern passing through.

### 5.2 Teleportation [8.x]

Only on a movement roll of 6, at most one teleporting legion per turn,
always optional.

- **Tower teleport** [8.1]: a legion containing a lord that starts its move
  on a Tower may go to any unoccupied Tower, or to any unoccupied land within
  6 lands of its Tower, ignoring signs and enemy legions on the way. The
  player must reveal the lord that enables it.
- **Titan teleport** [8.2]: once the player's score is ≥ 400 (Titan power
  ≥ 10), the Titan's legion may teleport from anywhere to any land holding an
  enemy legion and attack it. It cannot go to an empty land. The Titan must
  be revealed.

## 6. Mustering [18.x]

- **Eligible**: the legion moved this turn and survived any engagement, or it
  is the defender in a battle (reinforcement, §8.7). Not 7-high. One muster
  per legion per turn.
- **Qualified** (non-Tower terrain), using that terrain's tree (§1.3):
  - holding any creature on the tree lets you muster that creature or any
    earlier one on the tree;
  - holding the required number of a creature lets you muster the next one up;
  - steps cannot be skipped (2 Lions in Mountains give a Minotaur, not a
    Dragon).
- The player reveals the creature(s) that qualify the muster — only as many
  as needed, and may choose which qualifying set to show [18.4].
- Mustering is optional, and a lesser creature may be taken.
- The creature must be available in the caretaker's stacks.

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

1. **Flee** [9.2] — defender only, only immediately, and only if the legion
   has no lord. Defender is eliminated; attacker takes no losses and scores
   **half** the defender's value (rounded down). No angel may be summoned
   afterwards [15.2].
2. **Negotiated agreement** [9.3] — any mutually agreed outcome that
   eliminates at least one legion and only involves creatures present.
   Winner scores the loser's full value; mutual elimination scores nothing.
   Either side may refuse and insist on battle.
3. **Concession** [9.4] — once fleeing is declined, either player may concede
   at any time (including mid-battle). The conceder's legion is eliminated,
   the winner takes no further losses and scores full value.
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
  maneuver are eliminated (and count for scoring).
- **Tower**: attacker always enters from the fixed lower-left side. The
  defender is deployed directly inside the walls in place of its first
  maneuver and does not move that phase.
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
  2 for that hex [11.4].

### 8.4 Striking [12.x]

- Every creature adjacent to a living enemy must strike once per strike
  phase; the owner chooses order and targets.
- Roll dice = power. Each die ≥ strike number is a hit.
- **Strike number** = 4 − attacker skill + defender skill, clamped to 1..6
  (matches the rulebook examples — skill 2 vs 3 → 5, skill 2 vs 4 → 6 — and
  Colossus' `BattleStrike.getStrikeNumber`).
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
| Cliff | – | Non-flyers cannot cross | No striking across; creatures separated by a cliff are **not in contact** | Only if the shooter is atop the cliff and the target is not at its base, or vice versa. Combination rules with slopes/dunes per chart |
| Slope | Ogre, Lion, Minotaur, Unicorn, Dragon, Colossus | Slows non-native non-flyers moving up | Native striking down: +1 die. Non-native striking up: skill −1 | 1–2 slopes: only if shooter or target occupies the slope's hex; 3: only if one is directly atop the third |
| Wall (Tower) | – | Slows non-flyers moving up | Striking down: skill +1. Striking up: skill −1 (any creature) | Skill −1 per wall crossed going up. One wall: shooter or target must be in the wall's hex. Two walls: one must be in the centre hex and neither directly beneath an outer wall |

Elevation: an intervening creature does not block a rangestrike if it is
lower than both shooter and target, or if it is at the base of a cliff that
the shooter or target is directly atop.

The exact line-of-fire rules for combined hexside hazards are the fiddliest
part of the game; implement them table-driven and test against Colossus.

### 8.7 Reinforcement (defender) [14.x]

- At the start of the defender's **4th** maneuver the defender may muster one
  creature (normal qualification for the land, §6), if not 7-high (living
  creatures only). It must enter the map that phase from the defender's side.
- If the defender wins without having taken a reinforcement (won early, or
  was 7-high / blocked at round 4), it may muster after the battle.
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
  and stays with the new legion afterwards.
- If the attacker wins (by battle, agreement or defender's concession) and
  has not summoned this phase, it may summon after the fight. Not if the
  defender fled.

## 9. Scoring, angels and the Titan [16.x, 17.x, 19.x]

- Winner scores the sum of power × skill of the losing legion (creatures
  eliminated for failing to enter count too). Winner's own losses score
  nothing for anyone. Mutual elimination scores nothing. Fleeing scores half.
  Time loss scores nothing. Points cannot be refused.
- **Acquiring angels** [17.x]: each multiple of 100 the score crosses through
  an engagement win grants one Angel to the winning legion, immediately, if
  it has room and one is available. A multiple of 500 grants an Archangel
  instead (an Angel if no Archangel is available). Several multiples crossed
  at once grant several. Optional; competes with post-battle muster for room.
- **Titan power** = 6 + score / 100 (integer division) [19.1]. Titan teleport
  unlocks at power 10.
- **Titan slain** [19.3–19.4]: the Titan is removed at the end of that strike
  phase and the battle ends at once. The slayer, if any of its creatures
  survive, scores the Titan plus the Titan-legion creatures already slain
  (survivors of that legion don't count), and may take angels for it. Then
  all the dead player's other legions are removed: each scores **half** value
  to the player it is currently engaged with, otherwise to the slayer. These
  half points raise Titan power but do **not** grant angels or
  reinforcements. The slayer takes over the dead player's legion markers.
- If both Titans die in the same strike phase neither scores (mutual
  elimination) — both players are out. If that leaves no Titans, the game is
  a draw.

## 10. Out of scope for the engine (v1)

- Negotiated agreements [9.3] — only flee / concede / fight are modelled.
- Table etiquette, dice mishaps, player resignation mid-game [20.x].
- Timed play and the short "TITANplus" variant [21.x].
- Over-7 legion correction [4.1] — the engine never creates such a legion.
