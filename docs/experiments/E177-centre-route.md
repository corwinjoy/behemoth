# E177: toward the centre - the route credit, the seven's land, the centre trip

From E174 (30 saved games): a person's legions holding the pair (two Trolls, two Lions, or a centre creature) enter the
centre 39% of the time, the AI's 19%; offered the way in, the two enter about as often (53% and 46%), so the gap is in
reaching the six lands the centre is entered from (1, 8, 15, 22, 29, 36). And a person's sevens sit two turns of three
6% of the time, the AI's 38%.

Three settings, one change each, all off by default:

| Setting | What it does |
|---|---|
| `route_entry=0.5` | A legion that would muster a Warbear, Minotaur or better in the centre is credited that share of the creature's worth times `entry_near(land)`: the chance, discounted 0.8 a turn, of reaching an entry land from where it stands (1 on the entry lands). In the land value, so the lookahead's own players follow it too. |
| `seven_ground=1` | A full legion's land is valued for the five it will be after its split. Before, a land was worth nothing to a seven. |
| `centre_rung=2` | Existing (E137, -1.0, level alone): a legion the roll lets into a free Tundra or Mountains to muster there goes. Here because the AI enters with two Trolls on 34% of chances, a person on 54%. |

Shown to act (laptop, 6 games at 8 rollouts, seed 3): `route_entry=0.5` differs in 6 of 6, `seven_ground=1` in 5 of 6,
`route_entry=0` in none.

## What result would mean what

- Each alone and the three together, as game trials if the mining says so (300 or more of 400 differ, median turn 15
  or under), else as position tests.
- Ahead by two errors over both seed sets: adopt. Level: delete, unless the three together are ahead (then the parts
  are kept as one). Behind: delete, and the route goes back to the tables of E174 for a better rule.
- A position test here understates a route: the play-on's players have the setting off. If the game trial is level
  and the position test level, the next step is the play-on with the setting on in every seat (`--base-x`).

## Results

Third machine, 29 December, build 99732e3 (faster build), 192 threads.

### Mining (400 games, seed 3, all seats `ai+r+h`)

| Setting | Games that differed | Split | Move | Flee | Median turn (range) | Seconds |
|---|---|---|---|---|---|---|
| `route_entry=0.5` | 396 | 40 | 355 | 1 | 16 (4 to 46) | 245 |
| `seven_ground=1` | 380 | 37 | 341 | 2 | 19 (8 to 74) | 504 |
| `centre_rung=2` | 382 | 55 | 326 | 1 | 19 (4 to 68) | 565 |
| all three | 396 | 36 | 357 | 3 | 13 (4 to 40) | 206 |

Counts are the positions saved (`g*.behemoth`); the turn is the save's `game turn=`. By the CLAUDE.md rule
(300 or more differ, median 15 or under) only the three together is clearly a game trial; the three alone differ
in as many games but later (median 16 to 19). The trials run as queued.

### Game trials

(running: the three together first)

**Timing note (10:50 UTC).** The first 250-game part took 2,384 s: about 380 games an hour, not the 1,200 the
queue assumed. `trial.sh` plays 250-game parts, and 250 games on 192 threads run as one full wave and a second of 58,
so most cores sit idle for the second half of each part. At this rate a 1,000-game trial (both line-ups) takes about
5.3 hours and the four about 21; the seed 9 reruns and the play-on would come on top. Running on unless the laptop
cuts it down. So far: the three together, lone `+x` seat 37.2 +- 3.0 after 250 games.

So far (13:52 UTC): the three together, first line-up done (1,000 games, 10,897 s): lone `+x` seat 32.4 +- 1.5.
Second line-up after 250 games: lone plain seat 26.8 +- 3.0.
