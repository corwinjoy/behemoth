# E180: what the position after a costly win is worth

OVERVIEW section 8, item 2. The flagged attack on 21 is a 95% win that the lookahead puts 30 +- 7 thousandths ahead
and play-ons put 8.7 points behind (E158, E160); the judge was found not to charge a thinned Titan legion (E015) and
to underrate thin Titan legions in two-player games (E156); it is calibrated on its own games in every slice tried
(E148), but "attacks won at a cost" was not one of the slices. Margins in standard errors cannot fix an attack rated
four errors ahead (E160), and uniform margins were level (E119, E135).

Two parts.

**A. Measurement** (`--record-attacks`, as E102): for attacks that were won, the judge's standing of the attacker
when its turn was over against how often that player went on to win, by the share of the legion's worth kept.
If the judge is right in every slice, part B has nothing to correct and a level result is expected.

**B. `costly`**: in the lookahead an attack candidate is charged
`costly x max(0, P(win) x worth - mean worth left) / (worth of all the mover's legions)`, in standing. At 0.1 an
attack expected to lose a third of the player's whole worth in winning is charged 33 thousandths. A rule that fires
in some positions: a position test at 0.1 and 0.2.

- Part A shows the judge high after costly wins by x points, and B ahead by two errors over 48 positions: adopt at
  the better value, then a game trial on two seed sets.
- A level and B level: the fault in the flagged attack is not general; it stays a case in `cases.txt`.
- B behind: delete.

## Results

(the first machine fills this in)
