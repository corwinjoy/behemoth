# E003 — The remnant after a win, and the hunt for it

Status: running (13 December). Weaknesses W2 and W4 in [PLAN.md](PLAN.md).

## Question
In the Ethan1 game (E001) the AI's Titan legion attacked a bait, won, was
left as Titan and Angel, and was hunted down three turns later. Is that
attack a mistake the AI can be shown to make, and what stops it?

## A new measure: games played out from a position

    build/release/game_sim --players ai+r,ai+r --from POSITION.behemoth [--first "MOVE; MOVE"] --games N

plays every game from the position (after the moves given, written as
the game record writes them; a wrong one lists the possible ones). Every
legion is seen: a position carries no record of who saw what. To hold a
legion where it is, mark it `moved mustered` in a copy of the file. This
is a truer mark of a turn than the lookahead's own rollouts of a round
or two, and costs minutes.

## Findings

> **Correction, 13 December.** Findings 1 to 3 below were measured with a
> fault in `--from`: the seats took turns at the players from game to
> game, as they should only in games from the start, so each line mixed
> Red's games with Blue's and everything came out near even. **Their
> numbers mean nothing** and are being measured again (fixed in the
> commit after a1e5e8a; a position with Red cut down to its Titan's
> legion now gives Red 0% and Blue 99%). Finding 4, read off the game
> record, stands.

**1. Between two AIs the attack costs nothing.** From
`tests/positions/ethan1/behind-1150` (Red to move, roll 3), Red's share
of 2,000 games (± 1.1), `ai+r` in both seats:

| Red's Titan legion | Red wins | Blue wins |
|---|---|---|
| attacks the bait (`--first "Red 33 (Cyclops Cyclops Gorgon Gorgon Gorgon Titan): Move to 134, attacking from below"`) | 48.5 | 47.6 |
| is held (`moved mustered`) | 49.8 | 48.0 |
| as the AI chooses | 49.4 | 46.4 |

Level. So no self-play trial can find fault with it, which is why
`remnant_risk` came out level before (design/history §6.4). (The network
gives Red 0.27 here; between two AIs it is an even game. One of the two
is wrong about Blue's lead, and the next finding says which.)

**2. The AI does not finish a crippled Titan.** From
`ethan1/behind-1279` - Red's Titan legion is Titan and Angel, Blue's
Titan legion (five strong) and a Dragon legion two turns off - Blue, to
move, wins 52.1% of 1,000 games (± 1.6) between two AIs. The person won
it in three turns.

**3. A planner term for it does nothing.** `hunt` (off by default):
credit, in `titan_kill`s, for standing where the legion's next roll may
carry it onto an enemy Titan's legion it would beat. Blue with it, from
the same position, 1,000 games each: 47.9% at `hunt=0.5`, 49.6% at
`hunt=1`, against 52.1% without. In the games looked at Blue's Titan
legion does walk after the Titan, and the Titan walks away: one legion
following is a chase, not a trap. Catching it takes the lands it can
flee to being covered - several legions, and so E005 and E007.

**4. What the person's hunt needed was three mistakes by the AI**, read
off the record (moves 1150 to 1425):

1. the attack on the bait (move 1150);
2. at move 1352 another Red legion, attacking, **summoned the Angel out
   of the Titan's legion**, leaving the Titan alone. The battle AI
   decides a summon by the battle alone, and the Angel is taken from the
   first legion in the list that has one;
3. the lone Titan then moved (130 to 128) to a land Blue's Titan legion
   reached on its next roll.

## Changes under trial

- `titan_keeps` (0: off): an Angel is not summoned out of the Titan's
  own legion if that would leave it fewer creatures than this, and is
  taken from another legion that has one by preference. For mistake 2.
  Not yet done: the estimate of an attack still counts on the Angel.
- `hunt`: as above. Kept in the code for E005/E007 to build on; no
  evidence for it alone.
- `prospect` (0: off; added on the user's word, 13 December): the hunt
  is not for Titans only. Early and in the middle of a game the legions
  to go after are the short or weak ones with a strong muster ahead of
  them - Warbears, Minotaurs, Behemoths on the way - before they muster
  up. With `prospect` an enemy legion with room counts, to its attacker,
  for its creatures and also for `prospect` times its ladder (what it is
  on the way to mustering: the measure the standing network already
  uses); and with `hunt` as well, such a legion is a prize to stand a
  roll away from, as a Titan is. Not done: aiming at those creatures
  *on the battlefield* in a battle that will not be won outright (the
  battle AI's stakes know the legion's worth, not which creature is the
  recruiter) - a battle-AI experiment of its own.

## Small run
The three tables above. `titan_keeps=4` runs (48 games, to see that it
does); its trial needs thousands of games and is in the big machine's
queue.

## Big run
[BIG_MACHINE.md](BIG_MACHINE.md), items 12 to 15. Results go here:

(none yet)

## Verdict
(none yet)

## What this changes in the plan
- Self-play cannot see W2 until something hunts. The order becomes:
  mistakes of the Titan's own keeping that need no hunter (`titan_keeps`,
  then the Titan's legion staying out of reach two turns ahead when it is
  thin); then the trap (E005, E007); only then the remnant as a term.
- Played-out positions (`--from`) are the measure for these, with the
  person's games as the source of positions.
