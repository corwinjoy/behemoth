# E122 — the game played on from the person's turn and from the lookahead's

Second machine, build `aa64a68` (ctest passed), 23 December 2026, 13:42 to 20:55 UTC (7 h 13 min).
Command as queued, all six directories on this machine:

    tools/review_playon.sh E122-playon 300 tests/positions/play-1223/g1 ... g6

For each of the 109 turns where the person's turn and the lookahead's differ, the game was played on
300 times from the position after each, the AI (`ai+r`) in every seat, seed 7. Shares are the person's
seat's wins, per cent; one share is +- about 2.8, so one difference is +- about 4.0, and 8 is about two
standard errors of a difference. Nothing failed; every turn has both shares. Log:
`results/E122-playon.log`.

| Dir | Saved game |
|---|---|
| g1 | turn 68, 2026-12-23T01-36-25 |
| g2 | turn 84, 2026-12-23T00-27-41 |
| g3 | turn 67, 2026-12-22T21-53-41 |
| g4 | turn 47, 2026-12-22T20-42-22 |
| g5 | turn 73, 2026-12-22T18-43-03 |
| g6 | turn 48, 2026-12-22T17-31-55 |

## Counts

Difference = the person's share after their turn less after the lookahead's. The mean's error is from
the spread of the turns' differences.

| Turns | Count | Person ahead by 8+ | Lookahead ahead by 8+ | Neither | Mean difference |
|---|---|---|---|---|---|
| All | 109 | 9 | 13 | 87 | -0.7 +- 0.8 |
| Marked PLAYED BEHIND | 76 | 5 | 10 | 61 | -1.3 +- 1.0 |
| Not marked | 33 | 4 | 3 | 26 | +0.6 +- 1.2 |
| g1 | 25 | 2 | 1 | 22 | +1.0 +- 1.4 |
| g2 | 21 | 4 | 1 | 16 | +1.9 +- 1.7 |
| g3 | 21 | 1 | 5 | 15 | -3.8 +- 2.4 |
| g4 | 12 | 0 | 1 | 11 | -1.3 +- 1.2 |
| g5 | 18 | 1 | 1 | 16 | -0.5 +- 1.0 |
| g6 | 12 | 1 | 4 | 7 | -3.1 +- 2.8 |

Largest differences: g3 move 1357 (53.7 against 96.3, -42.6); g2 move 1541 (86.0 against 61.0, +25.0);
g6 move 507 (21.0 against 39.7, -18.7); g1 move 1621 (79.3 against 61.3, +18.0); g6 move 596 (32.3
against 16.0, +16.3); g6 move 564 (34.0 against 49.0, -15.0; the laptop's own run of this turn gave
30.3 against 45.0).

## Every turn

| Game | Move | Turn | Marked behind | After the person's turn | After the lookahead's | Difference |
|---|---|---|---|---|---|---|
| g1 | 41 | 6 | yes | 31.0 | 38.3 | -7.3 |
| g1 | 153 | 18 | yes | 28.7 | 28.3 | +0.4 |
| g1 | 276 | 24 |  | 46.3 | 52.7 | -6.4 |
| g1 | 454 | 26 | yes | 65.0 | 62.3 | +2.7 |
| g1 | 479 | 28 |  | 67.7 | 64.7 | +3.0 |
| g1 | 500 | 30 | yes | 65.3 | 65.3 | +0.0 |
| g1 | 529 | 32 | yes | 56.7 | 50.7 | +6.0 |
| g1 | 548 | 34 | yes | 54.7 | 58.0 | -3.3 |
| g1 | 573 | 36 |  | 53.3 | 48.7 | +4.6 |
| g1 | 703 | 38 | yes | 30.7 | 44.3 | -13.6 |
| g1 | 729 | 40 |  | 23.3 | 24.3 | -1.0 |
| g1 | 762 | 42 |  | 31.3 | 32.7 | -1.4 |
| g1 | 789 | 44 |  | 27.0 | 29.3 | -2.3 |
| g1 | 872 | 46 |  | 19.0 | 23.7 | -4.7 |
| g1 | 1126 | 48 | yes | 32.3 | 28.3 | +4.0 |
| g1 | 1153 | 50 | yes | 42.0 | 34.7 | +7.3 |
| g1 | 1176 | 52 |  | 50.7 | 36.7 | +14.0 |
| g1 | 1351 | 54 |  | 56.3 | 61.3 | -5.0 |
| g1 | 1568 | 56 | yes | 67.3 | 59.7 | +7.6 |
| g1 | 1594 | 58 | yes | 76.3 | 71.7 | +4.6 |
| g1 | 1621 | 60 |  | 79.3 | 61.3 | +18.0 |
| g1 | 1713 | 62 | yes | 75.7 | 72.3 | +3.4 |
| g1 | 1809 | 64 | yes | 82.7 | 80.7 | +2.0 |
| g1 | 1836 | 66 |  | 86.7 | 92.3 | -5.6 |
| g1 | 1858 | 68 | yes | 89.3 | 91.3 | -2.0 |
| g2 | 111 | 14 | yes | 19.7 | 19.3 | +0.4 |
| g2 | 313 | 23 | yes | 33.0 | 34.0 | -1.0 |
| g2 | 350 | 26 |  | 31.0 | 18.0 | +13.0 |
| g2 | 426 | 32 |  | 12.0 | 21.0 | -9.0 |
| g2 | 564 | 35 |  | 21.7 | 20.7 | +1.0 |
| g2 | 592 | 38 |  | 25.0 | 23.3 | +1.7 |
| g2 | 718 | 41 |  | 24.0 | 21.7 | +2.3 |
| g2 | 962 | 44 |  | 20.3 | 22.7 | -2.4 |
| g2 | 1041 | 47 | yes | 26.3 | 32.7 | -6.4 |
| g2 | 1270 | 53 | yes | 13.7 | 21.0 | -7.3 |
| g2 | 1292 | 56 | yes | 31.3 | 20.7 | +10.6 |
| g2 | 1324 | 59 | yes | 15.0 | 12.3 | +2.7 |
| g2 | 1353 | 62 |  | 52.3 | 38.7 | +13.6 |
| g2 | 1541 | 68 | yes | 86.0 | 61.0 | +25.0 |
| g2 | 1577 | 72 | yes | 87.7 | 88.0 | -0.3 |
| g2 | 1599 | 74 | yes | 90.3 | 93.0 | -2.7 |
| g2 | 1713 | 76 | yes | 95.0 | 96.7 | -1.7 |
| g2 | 1734 | 78 |  | 98.0 | 98.3 | -0.3 |
| g2 | 1754 | 80 | yes | 97.0 | 97.7 | -0.7 |
| g2 | 1778 | 82 |  | 99.3 | 99.3 | +0.0 |
| g2 | 1805 | 84 | yes | 99.7 | 98.7 | +1.0 |
| g3 | 50 | 7 | yes | 18.3 | 24.0 | -5.7 |
| g3 | 262 | 19 | yes | 19.0 | 16.7 | +2.3 |
| g3 | 295 | 22 | yes | 17.0 | 16.0 | +1.0 |
| g3 | 330 | 25 | yes | 14.7 | 15.3 | -0.6 |
| g3 | 399 | 28 | yes | 13.7 | 13.3 | +0.4 |
| g3 | 523 | 34 | yes | 13.0 | 14.3 | -1.3 |
| g3 | 556 | 37 | yes | 13.3 | 17.0 | -3.7 |
| g3 | 594 | 40 | yes | 14.3 | 25.0 | -10.7 |
| g3 | 867 | 43 |  | 24.7 | 37.0 | -12.3 |
| g3 | 983 | 45 | yes | 32.0 | 28.0 | +4.0 |
| g3 | 1011 | 47 |  | 32.0 | 26.0 | +6.0 |
| g3 | 1357 | 49 | yes | 53.7 | 96.3 | -42.6 |
| g3 | 1458 | 51 | yes | 67.3 | 70.3 | -3.0 |
| g3 | 1480 | 53 | yes | 67.3 | 69.3 | -2.0 |
| g3 | 1513 | 55 | yes | 72.3 | 72.0 | +0.3 |
| g3 | 1541 | 57 | yes | 66.0 | 67.0 | -1.0 |
| g3 | 1659 | 59 | yes | 62.0 | 52.7 | +9.3 |
| g3 | 1683 | 61 | yes | 49.0 | 60.0 | -11.0 |
| g3 | 1705 | 63 | yes | 58.3 | 50.7 | +7.6 |
| g3 | 1725 | 65 | yes | 53.0 | 57.0 | -4.0 |
| g3 | 1747 | 67 | yes | 45.0 | 57.3 | -12.3 |
| g4 | 175 | 21 | yes | 46.0 | 45.3 | +0.7 |
| g4 | 206 | 24 | yes | 40.7 | 42.0 | -1.3 |
| g4 | 355 | 27 | yes | 44.7 | 51.0 | -6.3 |
| g4 | 521 | 29 |  | 68.3 | 65.7 | +2.6 |
| g4 | 549 | 31 |  | 60.3 | 61.0 | -0.7 |
| g4 | 800 | 33 | yes | 49.7 | 52.7 | -3.0 |
| g4 | 822 | 35 | yes | 27.0 | 37.0 | -10.0 |
| g4 | 841 | 37 | yes | 30.0 | 26.7 | +3.3 |
| g4 | 1024 | 39 |  | 47.0 | 43.7 | +3.3 |
| g4 | 1044 | 41 | yes | 39.7 | 38.7 | +1.0 |
| g4 | 1057 | 43 |  | 41.7 | 42.3 | -0.6 |
| g4 | 1078 | 45 | yes | 41.0 | 45.3 | -4.3 |
| g5 | 84 | 12 | yes | 34.7 | 35.7 | -1.0 |
| g5 | 166 | 15 | yes | 25.7 | 29.7 | -4.0 |
| g5 | 362 | 24 | yes | 38.7 | 42.0 | -3.3 |
| g5 | 458 | 33 | yes | 24.3 | 26.0 | -1.7 |
| g5 | 784 | 39 |  | 22.3 | 19.3 | +3.0 |
| g5 | 806 | 42 | yes | 27.3 | 27.7 | -0.4 |
| g5 | 834 | 45 | yes | 32.0 | 30.0 | +2.0 |
| g5 | 1100 | 51 | yes | 9.3 | 14.7 | -5.4 |
| g5 | 1232 | 55 | yes | 14.3 | 14.7 | -0.4 |
| g5 | 1342 | 57 |  | 24.7 | 27.0 | -2.3 |
| g5 | 1364 | 59 | yes | 33.0 | 28.3 | +4.7 |
| g5 | 1386 | 61 | yes | 24.3 | 28.7 | -4.4 |
| g5 | 1533 | 63 |  | 19.3 | 21.0 | -1.7 |
| g5 | 1655 | 65 |  | 17.0 | 17.0 | +0.0 |
| g5 | 1681 | 67 | yes | 55.0 | 63.3 | -8.3 |
| g5 | 1704 | 69 | yes | 66.3 | 54.7 | +11.6 |
| g5 | 1723 | 71 | yes | 48.7 | 46.0 | +2.7 |
| g5 | 1958 | 73 | yes | 83.7 | 83.7 | +0.0 |
| g6 | 99 | 13 | yes | 35.0 | 44.0 | -9.0 |
| g6 | 183 | 16 |  | 22.3 | 33.3 | -11.0 |
| g6 | 204 | 19 | yes | 24.3 | 32.3 | -8.0 |
| g6 | 324 | 22 | yes | 38.3 | 38.0 | +0.3 |
| g6 | 352 | 25 | yes | 45.0 | 39.7 | +5.3 |
| g6 | 376 | 28 |  | 44.0 | 41.0 | +3.0 |
| g6 | 507 | 31 | yes | 21.0 | 39.7 | -18.7 |
| g6 | 537 | 34 | yes | 38.3 | 42.0 | -3.7 |
| g6 | 564 | 37 | yes | 34.0 | 49.0 | -15.0 |
| g6 | 596 | 40 | yes | 32.3 | 16.0 | +16.3 |
| g6 | 623 | 43 |  | 34.3 | 36.0 | -1.7 |
| g6 | 692 | 46 | yes | 13.7 | 9.0 | +4.7 |

## Verdict (23 December)

Played on by the AI, the person's turns and the lookahead's come out level: -0.7 +- 0.8 over all
109, and -1.3 +- 1.0 over the 76 the lookahead had marked as behind by two of its own standard
errors. In 87 of 109 neither is ahead by 8. So the lookahead's low ratings of the person's turns
are mostly not real differences: its 16 rollouts share their dice and one turn of play, and its
error bars are far narrower than what the turn is worth in the game's outcome. It is not that the
person's turns are worse, nor that the lookahead's are; most turns where they differ do not matter
much. The few that do go both ways (g3 move 1357, the attack on a Tower, -42.6; g2 move 1541,
+25.0), and those are worth reading one by one. With the AI playing the person's seat afterwards
this cannot show a plan the person would have carried through better.
