# Strategy ideas from desJardins's guidelines

15 December. David desJardins, *Some basic guidelines for Titan play* (last updated 2000),
<http://www.desjardins.org/titan/strategy.txt>: nineteen rules, each with comments and
exceptions. Below, each is set against what the AI does now, and what is missing is ranked as
ideas to try. Nothing here is measured yet; the ranking is by how concrete the gap is, how
cheap a trial setting would be, and what earlier experiments already say.

## Where the AI already agrees

| Rule | The AI now | Evidence |
|---|---|---|
| Don't split stacks smaller than 7 | Only a seven splits | E010: splitting at six 4 to 6 points behind |
| Don't split 4-3 | A seven sheds two, never three | E010: three of a kind shed, 1 point behind |
| Lion or Troll before a third tower creature | Outside a Tower the higher creature is mustered (`muster_set` acts in Towers only) | 14 December: the general form lost 200 games |
| Brush and non-brush together (split the Gargoyles) | Standard opening | E013: both together behind at every player count |
| Don't summon Angels out of the Titan's legion | `titan_keeps=5` | E014: level; kept at the user's word |
| Don't fight if you can't win; fight where the damage matters | `should_flee`; `titan_dent=2` for a Titan's legion | E014: lone +x 34.0, off is behind |
| Strength now over recruiting potential | A Ranger (24) is mustered before a Warbear (18); `ground` values next turn's muster | E006 |
| Don't split and recruit deceptively | The split is by rule, the same whoever watches | |

## Ideas, in order

**1. Teleports in the risk (rule: be careful when a lord's legion is in a Tower).** The risk
to a legion counts the lands an enemy can walk to (`Reach`, `lands_entered`). Two teleports
are not counted. A Titan whose player has 400 points comes down, on a 6, on any enemy legion
anywhere: a direct attack, one roll in six. A legion with a lord in a Tower arrives, on a 6,
in any empty Tower or land near its own, and attacks from there the turn after: the guide
calls the lands beside an empty Tower the best on the board, and the worst once an enemy lord
sits in a Tower. **Trial setting `teleport_risk`** (15 December, off): the Titan's teleport
added to its reach. The Tower's is a threat two moves off, and counting those in the risk at
large lost badly (`reach2`, E014 section 9): left until 6.

**2. No Angel for a full attacker (rule: don't fight if you can't win, exception).** `should_flee`
counts every hundred the attacker's score passes as an Angel (`line`, 28). An attacker of
seven that is fled from has no room for one; one that has fought has made room.
**Trial setting `full_flee`** (15 December, off): the line a flee gives a full attacker is
worth only its point of Titan power. (The guide goes further, conceding outright to a full
attacker; the AI never concedes, and a legion with a lord cannot flee.)

**3. A seven that cannot improve does not split (rules: don't split legions which can't, or
won't, improve).** The AI splits every seven at once. The guide: stay seven until some roll
from where it stands musters something stronger, and do not split a legion that has finished
growing (a legion of Rangers is for attacking). Trial: split only if the rolls from this land
give one of the halves a recruit above what it holds, by `ground`'s count. Cheap; E010's
failures were splitting more, this is splitting less.

**4. An attack that leaves one strong stack (rule: don't make an attack if it would leave you
with only one).** The planner values an attack by what the legion keeps and takes. The guide's
cost is to the whole position: five on five early, won, leaves one viable legion and no
movement. Trial: charge an attack by the fall in the number of the mover's legions above a
worth, taken from the battle estimate. This is E003's remnant question again, counted over
legions, not within one.

**5. What an Angel's move does to both legions (rule: summon Angels into the Titan's legion;
E015).** The estimate leaves a summoned Angel out of what the attacker keeps, and nothing is
charged to the legion it came from. E015 found the lookahead turning an attack down because
the donor was then taken by a Titan's legion in half the continuations. Trial: the attack is
credited with the fall in the recipient's risk and charged the rise in the donor's, where they
stand. Medium.

**6. Blockers and screens with spare legions (rule: block enemy recruiting where you can).**
Two general forms failed here (`block`, `support`; both removed). The guide is narrower: use
*two-high split-offs with little chance to grow*, later in the game, on the lands that force a
legion onto the outer ring or shut the way into the mountains or tundra against an enemy that
musters there; and, "even more important", stand them between an enemy and what it would
attack. Trial: a credit for legions under a worth only, (a) for the muster shut off, weighted
by how far up its tree the enemy is, and (b) for the risk taken off another of my legions when
this one stands in the way. Medium to hard; needs positions to check it on first.

**7. Recruiting to a plan (rules: specialize; don't recruit down).** The AI musters whatever
is best on offer, every time. The guide: take the short payoff (Rangers, Gorgons), then follow
the one line the legion is furthest along, and do not add Lions to Rangers once Rangers have
run out, which only feeds points. Trial: decline a muster below the legion's own level when
the stacks of its line are empty and the legion is not short. Cheap, small.

**8. Forcing the issue when behind (rule: force the issue now, if later will only be worse).**
`decisive` (a Titan battle valued by standing, two players left) and `hunt` exist, off: the
root half with hunt was 1.5 points ahead in three-player games at two and a half standard
errors, and they are the only cures of two benchmark positions. The guide's case is wider: a
player who is losing slowly should take the even Titan fight, and everyone should chase the
weak Titan of a player who otherwise dominates. Trial: `decisive` by the mover's standing with
three players in, and `hunt` weighted by how far ahead the Titan's owner is.

**9. Recruiting past seven through the Angel (rule on Angels, exception).** A full Titan's
legion in good terrain attacks elsewhere with another legion, summons its own Angel out, and
musters in its place. Whole-turn search could find it only if the planner offered it. Niche;
after 5.

**10. Battle: strong on weak, the weak in reserve, and when to engage (the two battle rules).**
For the battle AI, with the passive defender (E014 section 7). Not for the masterboard queue;
a change there means the battle model fitted again.

**Not taken up:** splitting a spent legion into small ones late (blocking material and harder
to kill): wait for 6. Deceptive splits to hide a doomed Titan: the AI's opponents here do not
track lords.

## From a two-player walkthrough (15 December)

A commented game between two players who call themselves no experts (2010, nine battles
written out, the user's copy). What they do that the AI does not, as ideas only; where it
repeats desJardins it is marked. Numbered on from the list above.

**11. The third Cyclops before a Gorgon.** Both players take it always ("pretty standard"),
and do *not* take a third Lion or Troll before a Ranger. The AI takes the Gorgon: outside a
Tower the higher creature wins, and the general form of `muster_set` lost. Three Cyclops are a
Behemoth, and two Behemoths a Serpent: the one three-of-a-kind step that carried both players'
games. **Trial setting `third_cyclops`** (off). Planner alone, 600 games: lone +x 34.7 (± 1.9),
no loss; queued.

**12. What my legion gives the enemy that takes it: the muster, not only the points.** Three
times a player attacks at a loss, or will not split, because the legion sits where the enemy
would muster by taking it ("I don't want her attacking me for a serpent next turn"; "I don't
want to leave something behind to give the Spiral a minotaur"). The risk to a legion
(`exposure`) counts its value and the attacker's strength, not what the attacker then musters
in that land. Trial: add the enemy's best muster there to what is at risk. Cheap; the same
count as `ground`, from the other side.

**13. Room for the Angel.** A legion of seven earns no Angel: one player musters a Cyclops into
a legion about to be attacked at 186 points and loses the Angel by it ("getting the Cyclops was
dumb"); elsewhere a muster is declined at six to keep room for a Griffon, and the legion to
attack with is chosen by where the Angel would land. The AI always musters. Trial: decline a
first-rank muster that fills a legion when the player's score is within a battle of the next
hundred. Goes with 2 and 7.

**14. Split off what has done its job; hold the split until the next muster is near.** Their
splits are neither "a seven sheds two" nor E010's: Minotaurs go once the Dragons are in, three
Cyclops once the Behemoths are; and a full Titan's legion is *not* split "until I can get a
Colossus". The second half is idea 3 again, from play. The first is a split by tree: shed the
rung below one the legion already holds twice.

**15. The 400 line.** "Being over 400 points is huge": the Titan teleports, and both players
steer battles, flights and concessions by it, as by the hundreds. `line` values every hundred
alike. Trial: the fourth hundred worth more, to the player crossing it and in what a flight or
a stand gives the attacker. Goes with `teleport_risk`.

**16. Standing behind.** "I want to stay behind the Die: if he moves up I can attack him, but
can't be attacked myself." Movement runs one way round, so threat is not mutual. The risk side
is in the planner; the threat side only for a Titan (`hunt`), and `prospect` (hunting
recruiters) was level. No trial until the hunt has a judge that values a thinned stack (E015).

**Seen again:** screens and sacrificial legions behind the Titan or in front of a better legion
(6); a losing attack to take two creatures off a strong stack (`titan_dent`, and worth trying
for any legion that musters high); fleeing two battles in one turn to hold the attacker at 98
(`line` sees one battle at a time); conceding to a full attacker (2).

**Legion markers** are counted as a resource throughout (attacking, conceding and declining to
split "for a stack marker"); the engine has them (`markers`), the AI does not look. Small; late
game only.

**For the battle AI (10):** the defender hangs back so the attacker has no kill and so no
Angel, and to reach its own muster in round four; one creature is kept safe to muster; strikes
are massed on one creature, not spread; the Titan fights only where it cannot be pinned, with
the ring closed round it as creatures fall. The first is the user's report of the passive
defender, from the other side.

## Results so far (15 December, [E016](E016-guide-rules.md))

6,000 games a line-up, lone +x seat (even is about 32.5): `teleport_risk=1` 31.9,
`full_flee=1` 32.2, `third_cyclops=1` 32.0. All three level; they stay off.

`teleport_risk`, `full_flee` and `third_cyclops` are gone from the code (15 December). Ideas
12 and 3 are built as trial settings, off: **`feeds`** (the risk to a legion counts what its
taker would muster there) and **`split_waits`** (a seven stays whole while no roll from its
land musters anything as good as the five left would hold); queued as E017.

**Found while building 15:** the planner's value of an attack had the points but not the
hundreds they carry the score past (an Angel and a point of Titan power; only the flee rule
counted them). **Trial settings `attack_line`** (the planner credits an attack with them, by a
share of `line`) **and `line400`** (the fourth hundred counts more, there and in the flee
rule), off; laptop trials running.

**Idea 4 built: `alone`** (off): with just two strong legions (within 0.6 of the best), what an
attack costs either counts this much more. Laptop trials after `attack_line`'s.

**Laptop, planner alone** (lone +x seat; even about 32.5): `feeds=1` 32.4 (1,200 games, ± 1.3),
level; `split_waits=1` 30.2 (1,200 games), under by 1.7 standard errors. The big machine's E017
decides both with the real player.

## From a BoardGameGeek thread on splitting (2006-07; Wilbur, desJardins, Darnell, Hope and others)

Mostly agrees with what is measured here: split the Gargoyles (E013, the opening study), never
one of each (the study's seventh split, worst), a seven sheds two and not three (E010), never
below seven except for a blocker, and two-player games split more freely. What is new:

**17. A seven stays whole when it is about to fight.** "If your Titan or Angel is in a crowd and
full up to seven, don't split them. If you have good attack possibilities, don't split." "If
splitting puts the bigger of your split stacks in danger, it's a bad idea." The AI splits every
seven at once, whatever stands near. **Trial setting `split_calm`** (off): no split while an
enemy in reach would beat the five left with this chance (0.5). The attacking half ("good attack
possibilities") is not in it.

**18. Split where both halves can move, not where the seventh was mustered.** The commonest
mistake named: muster the seventh in the Tundra or Mountains and split there next turn - the
pair is left in the inner ring to be taken, and on a bad roll neither half musters. Wait until
the legion has come down (a 1 or a 3), split there, and half the rolls go back in. Stronger
than `split_waits` (which asks only that some roll musters): trial, the split waits until the
legion stands where at least two rolls muster for the five and the pair has somewhere to go.

**19. The Titan's pair by Tower.** The opening policy draws which pair goes with the Titan at
random; the study averaged over Towers. Darnell: the Titan takes the pair that matches the
land at six o'clock (so a 4 musters a second-rank creature beside the next Tower); Towers 200
and 500 favour the Gargoyle split more than the others; Wilbur: split the creature of the land
at ten o'clock. Testable from the study's own logs if they hold the Tower: win share by Tower
and split. No new play needed.

**20. Two players: a five splits three and two early** (desJardins: Titan, Lion, Centaur,
Centaur, Gargoyle "and then immediately split 3-2, in a 2-player game"; Woodson: when the
other player is mostly in another region). E010's split at six was 4 to 6 points behind, in
three-player games and with no test of distance. Trial: two players only, the nearest enemy
more than two moves off.

**21. With one other legion left, do not split it** (Wilbur's "very worst case": a 50-50 seven
split while the Titan's legion is safe and strong). Small; the planner's `alone` is the same
thought for attacks.

**For the battle AI:** a defender may leave a creature off the board, so that nothing stands
exposed and the attacker's Angel comes later (desJardins) - with the walkthrough's hanging
back, the same passive-defender fix.

**Mulligan:** Darnell takes one on any 2 and never on a 4; the measured policy here rolls again
on 2 and 3, and on 5 (three players) or 4 (more). Measured; left.

**Later in the same thread** (Nielsen 2010, Lundstrom 2014). Tower creatures end as points for
the enemy ("more tower creatures = opponents earn Angels sooner"): for 7, against mustering
down. And for two players, against the thread's own rule: split below seven early, and split
off three of a kind "when there's no immediate threat" - three Cyclops from two Gorgons and two
Behemoths, three Lions from Ranger, Griffon, Guardian. That is 14, from a second source.
**Idea 14 built: `split_rung`** (off): a seven sheds three of a kind when the four left already
hold what the three muster and neither half is threatened. (E010 shed any three of a kind, with
neither condition: 1 point behind.) Queued in E018, two and three players.

**Laptop, `attack_line` and `alone` (15 December): level, and a correction.** Planner alone,
2,000 games, lone +x seat: `attack_line` 33.6 (1), 33.9 (0.5), 33.7 (with `line400=1`);
`alone` 33.8 (1), 34.0 (0.5). The same 2,000 games with nothing changed give that seat **33.7**:
the point over 32.5 was these games' own, not the settings'. Against that baseline every one
is within 0.3. Full player, 1,000 games: `attack_line=1` 31.0, `alone=1` 30.8 (± 1.5; no
baseline run). `line400` is dropped; the other two have their big-machine lines in E017.
A laptop line with one line-up says nothing without the no-change run beside it.

## Where the list stands (15 December, after [E017](E017-guide-rules-2.md) and [E018](E018-split-thread.md))

6,000 games a line-up with the real player, lone +x seat / lone plain seat (even about 32.5):

| Idea | Setting | Lone +x | Lone plain | |
|---|---|---|---|---|
| 1 | `teleport_risk=1` | 31.9 | 32.1 | level |
| 2 | `full_flee=1` | 32.2 | 32.5 | level |
| 11 | `third_cyclops=1` | 32.0 | 33.2 | level |
| 12 | `feeds=1` / `2` | 32.1 / 32.3 | 32.6 / 33.2 | level |
| 3 | `split_waits=1` | 31.4 | 35.2 | behind |
| 13, 15 | `attack_line=1` | 32.1 | 32.6 | level |
| 17 | `split_calm=0.5` / `0.3` | 29.4 / 31.8 | - / 33.8 | behind |
| 14 | `split_rung=1` | 32.4 (two players 48.6 of 49.0) | 31.7 | level |
| 4 | `alone=1` | laptop only: level | | |

On the 59-position benchmark none moves the score (64 to 66% against 65%; all three planner
settings together 68%). All of these are gone from the code.

**The one thing found: the Titan's pair (19).** 80,000 three-player games: the Titan with the
Centaurs wins 33.6%, with the Ogres 33.1% (+0.6 ± 0.2); at Tower 100 +1.7 ± 0.5, at 200 the
other way (-0.7). The older four-player table leans the same way (+1.6). The policy draws the
pair at random; always the Centaurs would be worth about 0.3 a seat. **On from 15 December**, by home Tower, at the
user's word: Centaurs from 100, 300 and 500, either pair from 200, 400 and 600.

**What this says.** Ten rules from three sources, each a sound guideline for a person, and none
moves this player. Every split rule that holds a seven back loses: the fixed rule (a seven sheds
two, at once) is hard to beat. The planner's terms change little once the lookahead decides.
What is left of the list needs more than a term: blockers (6), the Angel's move (5), forcing the
issue (8), and the battle AI (10).

## From two more BoardGameGeek threads (Barton 2008; Wilbur's recruiting article 2006, with desJardins, Patterson, Wolff)

**22. Native ground in the risk.** "Four native creatures in the Jungle are often a match for 6
or 7 non-native"; do not move Brush creatures out of the Brush without reason; a moderately
strong legion is weaker out of its terrain. The AI's own attacks go through the battle
estimate, which knows terrain; the *risk* to a legion does not (`chance_to_beat` is a strength
ratio, with only the Tower counted). Trial: the threat to a legion from each enemy by the
fitted battle model, for the land it would stand in. The most concrete gap left; not built.

**23. Do not muster into a legion that is going to die** (it only adds points for the taker),
and do not muster what spoils the plan (a Gorgon when a Ranger or Behemoth is a roll away and
nothing threatens). The AI always musters, the best on offer. Against it, Beauchamp: one more
creature can cost the attacker its own recruiter. With 13 and 7: one trial of declining.

**24. An attack that only weakens, with a third player to finish it** ("leaving it for one of
your opponents"). The planner credits all the enemy's losses (`enemy_loss`) to the attacker,
whoever collects. Three players and up only. Trial: the credit for a defender left alive is
shared by who can reach it next.

**25. Attack more.** Wolff, desJardins, Ken: an attacker can afford losses because it summons
an Angel, earns one, and musters where it lands; "focused aggression", Rangers and Gorgons
used now rather than Serpents waited for. `attack_line` (the Angel earned) was level; the
weights on points and on the enemy's losses were fitted long ago and not since whole-turn
search. Trial: `points` and `enemy_loss` up by a quarter and a half.

**26. Where to stand.** The Brush beside a Tower and the Swamp or Desert on the inner chain
return to themselves on a 6 ("breeding machines"); Plains 34 and Marsh 13 reach a Jungle on 3,
4 and 6. This is what `ground` counts - and `ground` was found (15 December) to count every
land a roll passes through, not where it ends. **Trial setting `ground_ends`** (off): the
count as it was meant. Queued.

**27. Warlocks and Guardians are nearly always good recruits** (desJardins, against the
article), a Guardian above all for holding a Tower. To check: what the AI's `worth` gives them
against a Ranger and a Gorgon, and how often it takes them.

**Seen again:** no third Centaur or Ogre early, later it costs little (11, `muster_set`); the
third Cyclops before a Gorgon (11, level); never muster down (7); two-high blockers (6); do
not summon the Angel out of the Titan's legion (`titan_keeps`); flee when beaten unless the
attacker's best creatures can be killed (`titan_dent`). **For the battle AI:** in a lost
battle kill the creature the enemy musters with; rush a Titan; never let time run out with a
Titan that could win.

**The same thread, later (desJardins, Nielsen, Wolff, 2010).** "Everything is expendable": a
Giant is for winning a hard battle, and losing it there is fine; "you don't win by recruiting,
a legion of characters averaging 20-24 points plus a strong Titan is plenty to win any game";
a teleporting Titan's legion worth about 160 is almost always enough. Warlocks are a recruit
to take always, and a second makes Titan against Titan much safer. For 25 (attack more) and
27, and against any term that shields a recruiter: it agrees with what was measured here
(`recruiter`, `prospect`, `support` all level or behind).

## From Wilbur's article on movement (2006, with desJardins and Beauchamp)

**28. Staying is a move.** "It's not about where to move so much as when"; only one legion has
to move. The article's example: Centaur, Centaur, Lion in Brush 134 on a 4 - stay, and every
roll but a 4 musters a Lion next turn. This is `ground` exactly, and exactly what its mistake
(26) blurs: lands passed through were counted as if stopped on. A test position for
`ground_ends`: that legion, that roll.

**29. Movement options are worth something of themselves.** Towers and the lands beside them
have the most ways out; the lands that only feed the outer ring, and the outer ring between
exits, have one. A legion with one way out can be followed and caught, and its next land is
known. `ground` values the musters ahead, not the choice. Trial: a small credit for the number
of different lands the legion could stand in next turn (and the same, taken away, for an enemy
it pins - the start of 6).

**30. The bait and the ambush, as a rule.** A sacrificial legion in a land that only feeds the
outer ring: whoever takes it must go down there. Or the bait in the exit below a strong legion
of mine: an enemy coming round the ring must stop or take it, and the strong legion then
attacks it and gains the exit. This is the user's first report (leave a weak legion in the way,
come up behind). `support` credited any covered legion and was level; this is narrower: the
credit only where the *taker's* landing has one way on and a legion of mine that beats what is
left of it stands on that way. Needs the remnant from the battle estimate. Medium; the trap
term, at last with a definite shape.

**31. A spent seven blocks the ring** (seven Rangers at six o'clock of a Tower stop the traffic
past it and give the legions behind room). With 6.

**32. The Titan's teleport by standing.** A weak Titan's legion teleports onto small legions
in good mustering land; a strong one goes for Titans. Both are attacks the planner already
scores; `decisive` and `hunt` are the second half.

**Seen again:** defend in native land, and leave a Tower only for a very good reason (22, and
the Tower 200 report); come at the Mountains from the Plains, where one legion cannot shut the
way (6, from the other side).

**Idea 29 built: `mobility`** (off): a land is worth this much for each land a legion could go
on to from it, averaged over the six rolls. Laptop trials running; queued as E021.

**Idea 22 built: `risk_model`** (off): the risk to a legion takes the terrain from the fitted
battle model. The model's chance for each enemy attacking the legion in the land it would
stand in, against the plain strength ratio's chance, gives a factor on the legion's strength
(held between a half and two), so a recruit or a battle's losses still count.

**Idea 30 built: `bait`** (off): a legion an enemy can reach and beat earns credit when another
legion of mine can reach that land and beat what the battle model says the taker has left:
the taker's points, and its Titan if it has one.

**A correction (15 December).** The opening pushed in d2d2720 sent the Titan with the Centaurs
from Tower 600 as well (four Towers, not the three its message named); the three-Tower rule
was left uncommitted and is in now. E019 was played with the four-Tower form, every seat
alike. And the laptop's planner-alone figures for `ground_ends` (35.1) and `mobility` (36.2,
35.5, 35.4) were set against a 33.7 measured before the opening changed, so those are not the
same games: the baseline is being played again.

**Laptop, planner alone (2,000 games, the lone +x seat; the same games unchanged give 32.8
with either opening):** `risk_model=1` 26.9, `risk_model=0.5` 30.9 - behind; `bait=1` 32.4,
level; `bait=3` 28.0, behind. Against the right baseline the earlier figures are
`ground_ends=1` 35.1 and `mobility` 36.2 / 35.5 / 35.4 at 1 / 2 / 5: each two to three points
ahead. E024 has the real player's word on `risk_model` and `bait`.

**15 December, after E021 to E024.** On by default: the territory count corrected
(`ground_ends=1`) at 0.3, and `mobility=5` (29). Removed as behind: `risk_model` (22) and
`bait` (30). Next: the weights on attack (25), and `caution`, fitted again on the new default.

**16 December. Ideas 7 and 23 built: `muster_judge`** (off; branch `selfplay`): the position
judge chooses the muster by the standing each creature on offer leaves (1), and may decline
all of them (2). Planner alone, every seat judging by the E027 network B-g12, 1,500 games, the
lone +x seat: 31.5 unchanged, 34.9 at 1, 32.9 at 2 (+- 1.2). Queued as E029.

**Ideas 3, 17 and 18 built: `split_judge`** (off; branch `selfplay`): the rule's split of a seven
is one candidate and holding it together the other, compared by the lookahead's rollouts; the
split stands unless holding is better by the usual margin. Queued with E029.

**Laptop, the full player (`ai+r+h`, every seat judging by B-g12, 1,000 games, the lone +x seat,
+- 1.5; the same games unchanged 32.1):** `muster_judge=1` 33.1, `muster_judge=2` 31.6: level.
**`split_judge=1` 39.1** (the two plain seats 31.3 and 26.5): seven points ahead, the first
split rule of any kind to be ahead at all. E029 has the 6,000-game word on all three.

**16 December, after E027 to E029.** The built-in judge is a fitted network with the new land and
battle inputs (three players 35.1 against 30.9; two 51.7 against 46.0; four 28.5 against 20.7),
and `split_judge=1` is on (37.1 against 28.0): a seven splits unless the lookahead says holding
is surely better (ideas 3, 17, 18). `muster_judge` (7, 23) level or behind, removed. The lesson
for the rest of the list: a decision handed to the lookahead moved more than every hand term
for it together. Next of that kind: which creatures a split sheds and whether a six splits
(14, 20), and fleeing.

**22 December, from the four games of that day gone over (`--review` and `--battles`), queued
for later; nothing changed yet.** By the AI's own playouts of each battle fought, the person's 16
attacks win 78% on average (2 under half); the AI's 25 win 66% (8 under half, six of them into a
Titan legion). Two of the eight were forced (a legion just split with one land to go to).

- **The battle estimate against a strong Titan legion.** Rangers x3 Trolls x3 on Angel Minotaur x2
  Titan Unicorn x2 Warlock in the Woods (game of 18:43, move 1396): the planner's estimate gives
  the attacker 62%, fought out it wins 19%. First measure the estimate against fought-out battles
  over Titan-legion defences (late Titans especially), then refit or correct.
- **What is assumed of a legion not seen.** Cyclops x3 Gorgons x3 on the same legion (move 888):
  seeing every legion the estimate is 12% and the attack is not examined; seeing only what it
  knew, the player attacks on 3 of 3 seeds. Read what it took the legion to be; a margin on
  attacks into legions not fully known is the remedy (close to E119's `attack_doubt`).
- **The lookahead scores the person's Titan-kill attacks as large losses** (-691 for the Tower 200
  attack that won the game; AI against AI the attacking Titan dies 62%). Not acted on.
- **Splits were not compared** in these four games.

## A step back (28 December): what no patch so far reaches

**33. The lookahead values plans by how a weak player would follow them.** Its rollouts are played by players with no
lookahead, so building the Titan's legion, a blocker left in place and a seven held to strike all score low; the muster
pick, the centre credit and the hold rules are hand-written substitutes. To try: give the rollouts' players the rules
that are trusted (the hold rules, the muster plan) - they are cheap, where stronger inner players (E149-E153) were not.

**34. Denial.** Nothing credits standing on a land an enemy legion needs on its likely rolls (ideas 6, 31), covering the
rolls an enemy Titan could escape by (`hunt` takes the Titan to stand still), or keeping an enemy from its Angel
(ideas 5, 9, 13). To try: a credit by rolls denied, tuned from the positions where a person blocked.

**35. Hidden legions.** How good are the AI's guesses at what an unseen legion holds? Never measured. To do: compare
them with the truth in recorded games; a split choice changed between "sees all" and "sees what was shown" (27 December).

**36. Styles.** Every trial is the AI against itself. Two or three scripted opponents (one that turtles, one that
rushes Titans, one that blocks) as standing test partners would show weaknesses a mirror does not.

**37. Every confirmed swing becomes a case.** `tests/positions/cases.txt` has seven; the positions mined in E158, E167
and E169 with a swing beyond two standard errors go in as they are confirmed.

## Blocking in the centre (the user, 29 December; to build after the routes of E174)

**38. Blocks and gifts on the way through the centre.** A legion's route through the centre gives a blocker something
definite to deny. Three cases, in the user's order of worth:

- **In front of it.** A legion comes in through the Mountains but wants the Tundra (or the other way round). A blocking
  legion standing in the Mountains land ahead of it is "quite useful", above all against a Titan's legion.
- **Nearby.** A blocker near that path is also useful, less so.
- **The converse: do not leave a gift.** Get a weak legion out of the inner lands where it would help the enemy muster:
  a Titan's legion coming in that wants the Tundra finds a weak legion of ours there, takes it cheaply, and musters
  where it lands. The same count as idea 12 (`feeds`, level in E017), now with the enemy's route known.

To build: a credit for the rolls taken from an enemy legion's route (idea 34), larger on the land directly ahead and
for a Titan's legion, and a charge for a weak legion standing on a land an enemy route musters on. Test with routes on
in every seat. E172's level result was a block with no route behind it.

