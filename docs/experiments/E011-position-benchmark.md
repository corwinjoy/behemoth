# E011 — A benchmark of positions

Status: running (13 December). A measure, not a change to the AI.

## Why
A trial by whole games takes thousands of games to see two points of win
share, and says nothing about *where* the play went wrong. A position
where one turn is known to be far better than another answers in
seconds, and points at the cause.

## How a position gets in
1. **Find** a movement phase where two turns differ: a person's turn
   against the AI's (`game_sim --review GAME --review-out DIR`, E001), or
   a shallow player's against a deep one's (E012).
2. **Verify** by playing the game out from the position after each turn,
   thousands of times (`tools/position_study.py`; `game_sim --from FILE
   --first "MOVES"` by hand). Only a gap of several points, many standard
   errors, counts: the rollouts' own mark was wrong in sign at three of
   the eight positions below where the gap is real.
3. **Isolate** the move that carries the gap: that move forced and
   nothing else (`--first`), or that legion held (`moved mustered` on its
   line in a copy).
4. **Label** the file: `# verdict:` with the numbers, and `# want:` /
   `# avoid:` lines, regular expressions for the move as a game record
   writes it.

## Using it

    tools/bench.py [SAMPLES] [--player ai+r+x --x name=value] -- tests/positions/*/*.behemoth

has the player make each labelled position's movement phase SAMPLES (16)
times and prints the share of turns with every `want` and no `avoid`.
About a minute for the three positions here. It says whether a player
does what was found right, not whether that wins games: a change that
passes here still goes to a trial by games before it is kept.

## The Ethan1 positions, played out
5,000 games a side on the big machine, `ai+r` in every seat
([results/E011-positions-5000.log](results/E011-positions-5000.log)).
"Played" is the mover's share of wins after the turn in the record; "own"
after the turn `ai+r` makes itself. The review's mark is what the
lookahead's rollouts (128, four turns) made of the played turn, in
thousandths of standing.

| Position | Mover | Played | Own | Gap | Review's mark | |
|---|---|---|---|---|---|---|
| behind-578 | Blue (person) | 87.2 | 40.6 | **+46.6** | −209 | benchmark |
| behind-342 | Blue (person) | 40.9 | 58.0 | **−17.1** | −193 | benchmark |
| behind-1135 | Blue (person) | 62.7 | 73.9 | **−11.2** | −271 | benchmark |
| behind-499 | Red (the GUI's AI) | 22.3 | 13.7 | +8.6 | −32 | second tier |
| behind-308 | Blue (person) | 53.2 | 60.6 | −7.4 | −70 | second tier |
| ahead-119 | Blue (person) | 63.3 | 67.3 | −4.0 | +17 | |
| behind-944 | Blue (person) | 81.3 | 78.0 | +3.3 | | |
| behind-1279 | Blue (person) | 82.5 | 85.7 | −3.2 | −69 | |
| the other ten | | | | within ± 2.1 | | noise, by the user's word |

**578: the person right, by 47 points; one move.** Blue's Titan legion
(Angel Angel Minotaur Titan) stands two lands from Red's (Cyclops, four
Gorgons, Titan), which reaches it on five rolls of six; the battle is
estimated 56 to 44 for Red. The person moved it away. That move alone
gives Blue 86%; the legion held, 41%. The planner ranks the move first
by far (+497) and **the lookahead overrules it**, ending the movement
in three turns of four: in its rollouts Red is played by the planner,
which counts its own Titan's death at 1,500 and the enemy's at 400, so
the imagined Red never attacks and staying looks free. The real Red,
behind, attacks at once (8 games of 12 traced).

**342: the AI right.** The person's Titan legion attacked Angel, three
Cyclops and two Gorgons; that attack alone gives Blue 40% against 58%.

**1135, the bait: the AI right, as far as two AIs can show.** The bait
alone gives Blue 63% against 74%. It won the game it was played in
because the GUI's AI took it and then made two more mistakes (E003).
Kept as an `avoid`, with that caution: a benchmark made by AI playouts
teaches what beats this AI's play, not a person's.

## First use: `decisive` (off by default)
With two players left a Titan's death is the game. The planner then
values an attack by `decisive` x `titan` x (the chance it kills their
Titan x what I have yet to win − the chance mine dies x what I hold),
with the network's standing for "what I hold", in place of the fixed 400
and 1,500. The player behind takes an even battle between the Titans;
the player ahead does not, and - since the rollouts play the opponent by
the same planner - expects the one behind to.

| | plain | `decisive=1` |
|---|---|---|
| `bench.py`, 578: Titan legion moved away (16 turns) | 25% | 100% (also at 0.5) |
| `bench.py`, all three positions | 73% (100, 94, 25) | 100% |
| 578 played out, Blue's wins (500 games; held 41, moved 86) | 40.6 | 84.8 |
| Two-player games from the start, 1,000 (± 1.6) | 49.9 | 47.3 |

Found, tried and checked on the position inside an hour. In whole
two-player games it is level so far, a little under: the big machine has
the trial ([BIG_MACHINE.md](BIG_MACHINE.md), item 16).
Raw lines: [results/E011-decisive.log](results/E011-decisive.log).

**Big machine, item 16** (13 December; 192 threads, binary built from
49e12d7). Two-player games from the start, `decisive=1` in the first
seat only. Raw lines:
[results/E011-decisive-2p.log](results/E011-decisive-2p.log). The queue's
"the same with `ai+r+h+x,ai+r+h` and with `--rollouts 64 --horizon 4`
(8,000 games)" was read as two further runs, the second with `ai+r`
seats.

| Players | Games | `decisive=1` | plain | +x − plain |
|---|---|---|---|---|
| `ai+r+x,ai+r` | 20,000 | 47.7 | 49.7 | −2.0 ± 0.7 |
| `ai+r+h+x,ai+r+h` | 20,000 | 47.3 | 50.3 | −3.0 ± 0.7 |
| `ai+r+x,ai+r`, 64 rollouts, four turns | 8,000 | 49.6 | 47.9 | +1.7 ± 1.1 |

At 16 rollouts the `decisive` seat is behind, by nearly three standard
errors seen and over four hidden; at 64 rollouts it is level (1.5
standard errors ahead). The +x seat is always the first to move and no
run has the seats the other way round or both plain, so what the first
seat is worth by itself is not known from these.

(The seats do take turns at the players from game to game in games from the start, so the first move is shared.)

## Second use: 499 and 308 labelled; the hunt comes back
The 64-rollout pass ([results/E011-positions-64.log](results/E011-positions-64.log))
showed the same gaps at the three positions (578 +52.6, 342 −15.4, 1135
−13.9) and at two more, which were then isolated (600 games each):

- **499** (Red, the GUI's AI, right; the standard lookahead wrong): the
  Titan's legion (Cyclops, four Gorgons, Titan) to land 1, toward Blue's
  weaker Titan legion, 25.3%; to 137, away, 14.7%. The planner scores the
  approach −94.9 for its exposure and the retreat +27. Labelled `avoid`.
- **308** (the AI right, second tier): Lions and Rangers to the Tower for
  a Guardian 63.3%, to the Desert 57.7%. Labelled `want`.

499 is what `hunt` was written for, so it is not superseded. `decisive`
was also made of a piece: with two players left both Titans are weighed
by standing wherever one is put at risk (exposure) or stood near (the
hunt's prize), not in the attack alone.

| `bench.py`, 16 turns | 1135 | 308 | 342 | 499 | 578 | all five |
|---|---|---|---|---|---|---|
| `ai+r` | 100 | 100 | 94 | 6 | 25 | 65% |
| `hunt=2` | 100 | 100 | 94 | 50 | 25 | 74% |
| `decisive=1` | 100 | 100 | 100 | 12 | 100 | 82% |
| `decisive=1,hunt=0.5` (and `hunt=1`) | 100 | 100 | 100 | 75 | 100 | 95% |

Played out with `decisive=1,hunt=0.5`: at 499 Red wins 27.0% (600 games;
plain 14.5%). Two-player games from the start, 2,000: 48.1 against 49.2
(± 1.1), level. The big machine's 20,000 games (above) put the earlier `decisive=1`
two to three points *behind* at 16 rollouts and level at 64, and the
laptop's 2,000 with the hunt added do not contradict that. So the pair
mends two positions worth 45 and 10 points and yet does not win more
games, perhaps fewer: either the positions are rare, or the same weights
cost elsewhere what they gain there. Not kept. Next: find where it
loses (mine two-player positions where the `decisive` player's turn
differs from the plain one's and is worse).

## Third use: which half of `decisive` does what
`policy_decisive` sets `decisive` for the rollout policy (the players
imagined in the lookahead) apart from the root's own scoring.

| `bench.py`, 16 turns | 1135 | 308 | 342 | 499 | 578 | all five |
|---|---|---|---|---|---|---|
| root only (`decisive=1,policy_decisive=0`) | 100 | 100 | 94 | 6 | 25 | 65% |
| policy only (`policy_decisive=1`) | 100 | 100 | 100 | 12 | 100 | 82% |
| root only, with `hunt=0.5` | 100 | 100 | 100 | 94 | 25 | 84% |
| policy only, with `hunt=0.5` | 100 | 100 | 100 | 6 | 100 | 81% |
| both, with `hunt=0.5` | 100 | 100 | 100 | 75 | 100 | 95% |

Two separate faults, then:

- **578 is the imagined opponent's.** The rollout policy never sends its
  Titan's legion into an even Titan battle, so the lookahead sees no
  danger in staying. Only the policy's `decisive` mends it.
- **499 is the root's.** The planner must want to stand near a Titan it
  can beat and weigh its own risk by what it has to lose: root `decisive`
  with the hunt, and the plain policy does best (94%).

Whole games decide which half costs the two to three points; queued for
the big machine as three trials.

**Big machine, the three in whole games** (13 December; 192 threads,
binary built from 4c6cb41; the block in BIG_MACHINE.md as written). Two
players: `ai+r+x` against `ai+r`, 20,000 games, ± 0.35 a share. Three
players: `tools/trial.sh E011-decisive-hunt-3p "$x" 6000 ai+r+h`, ± 0.6 a
seat. Raw lines:
[results/E011-decisive-hunt.log](results/E011-decisive-hunt.log) (all of
it) and [results/E011-decisive-hunt-3p.log](results/E011-decisive-hunt-3p.log).

| Setting | Two players: +x / plain | Lone +x | Its two plain rivals | The pair of +x | Lone plain |
|---|---|---|---|---|---|
| `policy_decisive=1` | 47.5 / 50.1 | 32.0 | 33.1 / 32.9 | 31.8 / 33.2 | 32.9 |
| `decisive=1,policy_decisive=0,hunt=0.5` | 48.9 / 48.1 | 33.9 | 31.8 / 32.1 | 32.2 / 32.8 | 32.1 |
| `decisive=1,hunt=0.5` | 48.7 / 48.4 | 33.3 | 32.0 / 32.6 | 33.9 / 32.3 | 31.0 |

The policy's half alone is behind with two players (2.6 under the plain
seat, over three standard errors of the difference, 0.7) and level with
three. The root's half with the hunt is level with two players and with
three (lone +x 33.9, one standard error over a third). Both together are
level with two players; with three the lone +x is level and the lone
plain seat is 2.3 under a third, nearly four standard errors (2.5 from an
even share of about 32.5 once draws are counted).
These ran on the build before 700726f changed `decisive` at the root
(that commit arrived while they were running); they are run again on
that build below.

**The same three again, on the build of 700726f** (binary built from
652c939; same commands, same logs, after a marker line):

| Setting | Two players: +x / plain | Lone +x | Its two plain rivals | The pair of +x | Lone plain |
|---|---|---|---|---|---|
| `policy_decisive=1` | 47.5 / 50.1 | 32.4 | 33.0 / 32.6 | 32.0 / 33.1 | 32.6 |
| `decisive=1,policy_decisive=0,hunt=0.5` | 48.7 / 48.3 | 34.0 | 31.3 / 32.4 | 32.3 / 33.0 | 31.7 |
| `decisive=1,hunt=0.5` | 48.6 / 48.7 | 33.5 | 31.6 / 32.9 | 33.5 / 32.1 | 32.0 |

Much as before. The policy's half alone is behind with two players by
the same 2.6 and level with three. The root's half with the hunt is
level with two players; with three the lone +x seat is 34.0 (33.9
before), a little over one standard error above a third (two and a half
above an even share of about 32.5), and the lone plain seat 31.7, 2.7
standard errors under a third. Both together are level with two players
and, with three, the lone +x 33.5 and the lone plain seat 32.0 (31.0
before), 2.2 standard errors under a third.

## Where `decisive` loses: a first look
34 two-player midgame positions, the standard player's turn against the
one with `decisive=1,hunt=0.5`, 400 games a side
([results/E012-mine-decisive.log](results/E012-mine-decisive.log)): the
same turn at 21; of the 13 that differ, the setting's turn is worse at
three (−12.5, −7.0, −6.3), better at three (+8.0, +7.8, +4.5), level at
seven. About even, with one clear loss kept as
`tests/positions/mined-decisive/g14`: Red leads with 83% and the
standard player moves five legions (an attack it wins 69% of the time, a
muster for the Titan's legion); with the setting it teleports one legion
and ends the movement. At that position, turns of one or two legions
(16 samples each): standard 0, `hunt` alone 0, the policy's half alone 1
in 8, the root's half alone 6. So it is the **root's** half that turns
passive when ahead, not the hunt. Not yet explained: `--explain` does not
take `--x`, which is the next thing to mend. One suspect: the root's
`decisive` values a Titan's death in proportion to its chance where the
plain score squares it, so a long shot at the enemy Titan by a small
legion (here 25%, which the rollouts mark −59) tops the planner's list
and becomes the turn the others must beat.

### Explained and partly mended
`--explain` now takes `--x`. With the root's `decisive` the list at g14
is headed by a four-creature legion's attack on Blue's Titan in its
Tower (57.5; attacker wins 25%), which the rollouts put 37 thousandths
below every other move: it becomes the turn the rest must surely beat,
and the rest of the turn is built on it. The root's score now squares
the chance of the kill, as the plain score does; the rollout policy's
keeps it at its chance (squared there, 578 falls back to 38%, since the
imagined opponent must take a 56% battle as the real one does).

| `bench.py`, 16 turns | all five | 499 | 578 | g14: turns of one to three legions, of 16 |
|---|---|---|---|---|
| `ai+r` | 65% | 6 | 25 | 0 |
| root only, with the hunt (`decisive=1,policy_decisive=0,hunt=0.5`) | 84% | 94 | 25 | 0 |
| policy only (`policy_decisive=1`) | 82% | 12 | 100 | 2 |
| both (`decisive=1,hunt=0.5`) | 95% | 75 | 100 | 6 |

The root's half no longer turns passive. The policy's half still does
at times: the imagined trailing player throws everything at the
leader's Titan, so the leader sits still. That is right about a player
who plays so and wrong about the standard one, which is what a trial
against the standard player punishes. The three whole-game trials in the
big machine's queue are of this build.

## Big run: the root's half with the hunt, on top of whole turns
14 December, build cf1509b (whole turns on by default), item 17's third
run: `tools/trial.sh E011-on-whole-turns "decisive=1,policy_decisive=0,hunt=0.5" 12000 ai+r+h`,
four parts, ± 0.43 a seat; [results/E011-on-whole-turns.log](results/E011-on-whole-turns.log).

| Line-up | +x | Plain |
|---|---|---|
| One +x against two plain | 32.4 | 32.8 / 31.9 |
| Two +x against one plain | 32.4 / 33.0 | 31.9 |

Every seat is within two standard errors of an even 32.5.

## Limits
- Every legion is seen in these games.
- "Right" means right between two `ai+r` players. Stronger players for
  the playouts (the 64-rollout pass in the big machine's queue) are the
  check on the labels.
- Three positions from one two-player game. E012 is for more, and for
  games of three.
