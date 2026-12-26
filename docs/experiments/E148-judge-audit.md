# E148 — is the judge's chance what happens?

`train/standing_net.py PREFIX... --audit` prints, over held-out games and every living player, the judge's chance
against the share won, by situation. Laptop pilot, 26 December: 98,875 older three-player games
(`train/data/att`), plain recipe, 3 epochs. Gap in points, error by game.

```
audit: held-out games; gap = the judge's chance less the share won, in points; error by game
the judge's chance (tenths):
  0	51607	5.6	5.3	+0.3	+- 0.3
  1	73222	15.3	14.8	+0.5	+- 0.3
  2	104633	25.3	25.0	+0.3	+- 0.3
  3	126824	34.6	34.4	+0.2	+- 0.2
  4	73516	44.6	44.9	-0.3	+- 0.3
  5	45977	54.7	55.0	-0.3	+- 0.4
  6	34081	64.8	65.9	-1.1	+- 0.6
  7	29827	74.9	75.4	-0.5	+- 0.6
  8	27431	84.9	85.3	-0.4	+- 0.6
  9	22234	94.4	95.0	-0.6	+- 0.4
turn:
  1-10	98909	33.4	33.4	-0.0	+- 0.0
  11-20	94497	34.8	34.8	+0.0	+- 0.0
  21-40	164075	38.1	38.1	-0.0	+- 0.0
  41-80	181267	43.2	43.2	+0.0	+- 0.0
  81+	50604	47.6	47.6	+0.0	+- 0.0
players alive:
  2	207224	50.0	50.0	-0.0	+- 0.0
  3	382128	33.3	33.3	-0.0	+- 0.0
Titan legion's height:
  1	17769	28.5	28.9	-0.4	+- 0.9
  2	20676	31.7	31.1	+0.6	+- 0.7
  3	16721	36.5	35.2	+1.3	+- 0.7
  4	46365	34.8	34.8	+0.0	+- 0.3
  5	168776	36.0	36.1	-0.1	+- 0.1
  6	208063	40.3	40.3	+0.0	+- 0.1
  7	110982	47.2	47.4	-0.1	+- 0.2
legions:
  1-2	158320	28.1	28.1	+0.0	+- 0.1
  3-4	170702	29.1	28.9	+0.2	+- 0.2
  5-6	118607	40.2	39.9	+0.3	+- 0.2
  7+	141723	63.0	63.5	-0.5	+- 0.3
legions in the Mountains or Tundra:
  0	486242	37.1	37.1	+0.0	+- 0.1
  1	84593	47.2	47.2	-0.0	+- 0.3
  2+	18517	57.4	58.5	-1.1	+- 0.6
share of the creatures (1 = even):
  under 0.6	56836	11.5	11.0	+0.5	+- 0.5
  0.6-0.9	130221	23.4	22.8	+0.5	+- 0.3
  0.9-1.1	224047	35.8	35.8	-0.0	+- 0.1
  1.1-1.5	136526	58.1	58.7	-0.6	+- 0.4
  over 1.5	41722	83.1	83.3	-0.2	+- 0.6
thin Titan legion (3 or fewer) and 5 or more legions:
  no	557342	38.9	38.9	-0.0	+- 0.0
  yes	32010	44.5	43.7	+0.8	+- 0.8
Titan legion of 6 or 7 and 3 or fewer legions:
  no	473979	41.6	41.7	-0.1	+- 0.0
  yes	115373	29.1	28.8	+0.3	+- 0.2
```

## Reading

Calibrated in every slice (largest gap 1.3 points, under two errors): by the judge's own tenths, by turn,
Titan legion's height, number of legions, legions in the centre and share of the creatures. On its own
players' games the judge is not what is wrong; five refits (E064, E065, E089, E138, E145) say the same.
