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
