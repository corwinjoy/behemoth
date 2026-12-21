# E102 — is a won attack worth what the judge says? (21 December)

**Question.** The person's report: the AI's attacks win but leave the winner weak to what follows,
and its Titan attacks are too bold. Is the judge (which values the lookahead's rollouts) too hopeful
after a won attack, and more so the weaker the winner is left?

**Method.** `game_sim --record-attacks FILE.tsv`, `tools/attack_calibration.py`: for every attack of
6,000 three-player and 4,000 two-player games of the standard player, the judge's standing of the
attacker's player when its turn was over, beside the share of those games it went on to win.
Tables: `results/E102-attacks-3.log`, `results/E102-attacks-2.log`.

**Result.** The judge is right to within about a point, in every group.

| three players | n | judge | won the game | winner gone by its next turn |
|---|---|---|---|---|
| turns with no attack | 283,905 | 37.6% | 37.6% | |
| attacks won | 71,211 | 50.2% | 49.6% | 7.5% |
| won, other legion, 1-2 left | 6,426 | 49.6% | 48.6% | 14.1% |
| won, Titan legion, 1-2 left | 1,253 | 41.1% | 41.7% | 9.7% |
| won, Titan legion, 5-7 left | 16,640 | 48.8% | 48.1% | 2.6% |
| won, under a third of the legion's value left | 1,027 | 50.0% | 48.3% | 15.7% |

Two players: the same (attacks won 64.8% against 64.7%).

**Reading.** Weak winners are destroyed twice as often as strong ones, and the judge already counts
that: against these opponents a won attack is worth what it is taken for. It does not clear the
person's point. The judge was fitted to games between AIs, and says what a weak winner is worth
against an AI. If the AIs let weak winners off more than a person does, the judge has learned
that leniency; this measurement cannot see it.
