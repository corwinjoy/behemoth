# E001 — A human's game gone over against the AI
Status: done (a measuring tool and a position suite, not a change)      Date: 2026-12-12

## Question
Where does a good human player move differently from the AI, and can
those turns serve as positions to tune against? Aimed at all of W1 to W5:
self-play cannot show them.

## What was done
`game_sim --review GAME [--review-out DIR] [--at N]` (new) plays a
recorded game over. At every movement phase it takes three whole turns
from the same position and roll - the one played, the lookahead player's
and the one-turn planner's - and compares where they leave the mover by
paired rollouts (`MasterAi::compare`: everything seen, the turn's battles
fought by quick players). Turns that differ by two standard errors are
written out as positions.

The game: `tests/games/Ethan1.behemoth`, two players, Blue a person (a
fairly expert one), Red the GUI's AI (`strong()`, hidden). 44
player-turns. Blue won: Red's Titan was caught alone.

    build/release/game_sim --review tests/games/Ethan1.behemoth --rollouts 128 --horizon 4 --review-out tests/positions/ethan1 --at 1150

Full output: [E001-review.txt](E001-review.txt) (1 minute 48 seconds).

## Results

| Player | Movement phases | Lookahead plays the same | Played ahead by 2 errors | Behind by 2 errors | Mean gain where different |
|---|---|---|---|---|---|
| Red (the AI, hidden, as it played) | 21 | 10 | 1 | 4 | −16 thousandths |
| Blue (the person) | 21 | 4 | 2 | 11 | −64 |

**The AI thinks the player who beat it played badly.** By its own
rollouts the person's turn was worse than its own in 11 of 17 turns that
differed, by 6 points of standing on average, and its estimate of Blue's
standing was low to the end. Since Blue won without needing luck, most of
those eleven are the judge's errors, not the person's. (Some of the −16
for Red against itself is the comparison's own bias: the lookahead's turn
was chosen by the same kind of rollouts that then judge it.)

### The decisive sequence (W1, W2, W4 in one)

1. **Move 1135, Blue rolls 3: the bait.** Blue puts Guardian, three
   Rangers and a Wyvern on land 134, three lands in front of Red's Titan
   legion (Cyclops ×2, Gorgon ×3, Titan on 33), and brings its own Titan
   legion (Angel, Minotaur ×2, Unicorn) round to 42. The AI rates the turn
   **−271 ± 20**: its worst mark of the game. `behind-1135.behemoth`.
2. **Move 1150, Red rolls 3: the Titan takes it.** The planner scores the
   Titan's attack on 134 at **+272, its top move**, and the lookahead
   keeps it. The estimate behind that: attacker wins 81%, both destroyed
   12%, and what the attacker keeps is worth 51 of about 130. Red, hidden,
   also took the stack for weaker than it was (it drew Trolls where there
   were Rangers). In the game the Titan won and was left with one summoned
   Angel. `behind-1150.behemoth`.
3. **Moves 1279 and 1396: the hunt.** Blue walks its Titan legion toward
   the cripple (42 → 39 → 134). The AI would have left it standing both
   times (−69 ± 10, −54 ± 18): it does not go after a Titan.
   `behind-1279`, `behind-1396`.
4. **Move 1418:** Blue's six attack the lone Titan on 128. Here the AI
   agrees.

So: a stack left in the way on purpose, a win that leaves the winner
prey, and a hunt, each judged a mistake or not seen. In step 2 the attack
is not even close in the AI's eyes. The +272 is the planner's sum for the
attacking legion alone; nothing in it asks what the remnant is worth to
Blue's Titan legion two lands away, and a rollout whose battle is drawn
from the outcome model cannot ask it either.

### Other turns worth a look

| Position | What Blue did | AI's mark | Likely reading |
|---|---|---|---|
| `behind-342` | Titan legion (7) attacks Angel, Cyclops ×3, Gorgon ×2 | −193 ± 40 | A real gamble by the person; won, and was attacked by three Trolls next turn (`behind-499`: Red's lookahead would not have) |
| `behind-578` | Moves six legions, the Titan's remnant away | −209 ± 18; the lookahead moves one legion | Unclear: needs the player's word |
| `behind-229` | Moves three small legions, holds the big ones | −71 ± 15; the AI attacks two Trolls and advances the Titan | Position over a small gain? |
| `behind-79`, `behind-308`, `behind-867`, `behind-944`, `behind-977` | Differences of one legion's destination | −27 to −70 | Mostly where a legion goes to muster next: W3 |
| `ahead-119`, `ahead-253` | One small legion sent elsewhere, or a legion kept at home | +17 ± 8, +48 ± 11 | The AI's own rollouts prefer the person's turn: it never tried it. A candidate problem (E002) |

### Splits

Blue split twelve times: seven as the AI's rule does (a seven sheds its
two cheapest), **two at six high** (Ogre Ogre off Angel, Gargoyle, Ogre
×2, Troll ×2; Ogre Ogre off Minotaur ×2, Ogre ×3, Troll), and **three
times a seven shed three of a kind** - Centaur ×3, Lion ×3, Troll ×3 -
leaving a four that fights (four Rangers; Guardian, Ranger ×2, Wyvern)
and a three that musters on its own. The AI's rule cannot do either.
DESIGN §6.4 measured "split at six" and "shed three from seven" as
blanket rules and both lost badly; what the person does is conditional:
room to grow, nothing near that beats the halves, and a three that is its
own recruiter. That is E010.

## Verdict
The review is a usable measure: it found the bait, the bad Titan attack
and the missing hunt without being told what to look for, and a change
that fixes them will show as these marks moving. The positions are in
`tests/positions/ethan1/` (see its README). One game is thin: every game
against the AI that is saved should be added.

Each *behind* position needs the player's word on whether the played turn
was right. For the first four above the game itself answers.

Next: E002 (candidates), then E003 (the remnant), which step 2 says is
the more urgent of the two.
