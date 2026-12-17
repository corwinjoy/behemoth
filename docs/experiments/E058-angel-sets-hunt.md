# E058 - the Angel by the judge, sets in battle, the hunt again

**Asked** (17 December): the user's ideas of judging when to summon an Angel and of targeting
key musters were each tried as a rule (E003, E014) and dropped. The judge has since taken over
the split, the flight and most of the lookahead. Three settings, all off:

- `summon_judge=1`. The Angel is summoned only if the judge prefers the game with it moved to
  the attacking legion, and from the legion it prefers to take it from. It replaces the height
  rule for the Titan's legion (`titan_keeps`). The judge does not know a battle is on, so what
  the Angel does for the battle itself is not weighed; the battle player still chooses whether
  to call for one.
- `stake_sets=1`. A creature's stake in a battle is how far the judge's standing moves if it
  dies. With this it is no less than its share of the move if all of its kind in the legion
  die: the second Warbear is worth what the pair is, not what one more creature is.
- `prospect` (restored as E003 had it) and `hunt` (kept, off): the planner's credit for
  standing within a roll of an enemy Titan, or of a short legion with a ladder ahead of it.

Laptop: all four build, pass the tests and play 96 games. Trials: BIG_MACHINE.md, E058.
