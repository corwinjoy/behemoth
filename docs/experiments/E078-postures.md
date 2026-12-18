# E078 — keeping a plan's posture through the playouts (laptop, battle_lab)

**Idea (17 December).** Long-term planning guiding short-term moves: each candidate placement is made
under a posture (press, hold back, keep away, gang up on one enemy); `postures=1` kept that posture for
the candidate's side through its playouts, `postures=2` also tried the other side in three postures
and scored the worst. Same playout budget.

**Result** (`--compare`, the `+x` player against the present battle AI, each way round):

| set | postures=1, edge in wins | postures=2 |
|---|---|---|
| GUI lab presets and Marsh 140 (12, 20 each) | -2.5% +- 1.8 | -1.9% +- 2.0 |
| outmatched (10) | 0.0 +- 0.4 | -0.6 +- 0.4 |
| battles (15) | -0.3 +- 1.2 | -1.2 +- 1.3 |
| sampled (300, 2 each) | -0.7 +- 0.8 | -1.2 +- 0.9 |

Marsh 140 with the AI defending, 200 battles: defender wins 3.0% (postures 0), 4.5% (1), 3.5% (2).
Level or slightly behind everywhere; the option is removed. The postures are the one-move player's
style weights, which do not hold a shape or wait to strike first; a playout player that follows them
for the rest of the battle plays no differently in kind.

**Marsh 140 is not the test it seemed.** The person's own maneuvers, scripted against the present
AI attacker: their first round, defender wins 3.0%; their first two rounds, 1.5% (one Ogre move of
round 2 did not take). Raising the defender's fear of reach: 6% (threat x2), 1% (x4). Against today's
attacker the defence is a few percent whoever plays its opening; the win in the game owed much to
that day's timid attacker (since improved, E069/E074) and to the dice.

`tests/scenarios/challenges.txt` (the GUI lab's 11 presets and Marsh 140) is kept as a test set.
