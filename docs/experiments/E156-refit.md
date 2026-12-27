# E156: refit the judging network on the reply-search player's games

The block is in `BIG_MACHINE.md`. Second machine, loop `R2`, build `6ce140c`, ctest passed, started
27 December 05:27 UTC for 60 hours. No verdict here.

## Timing of the first 1,000 games (noted 06:00 UTC 27 December)

The first batch is the 8,000 two-player games (20% of 40,000). `game_sim` prints nothing until a batch
ends, so the count is read from the size of `g0-2p.pos`, at 270.7 bytes a game (E145's 20,000 two-player
games made 5,413,968 bytes). It is an estimate: the new player's games may differ in length.

- **About 1,000 two-player games after 1,628 s**: 1.6 s a game, 0.62 games a second, 192 threads.
- The rate was the same over the next four minutes (0.63 games a second).

At that rate the 8,000 two-player games take about 3.6 hours (to about 09:00 UTC). The three-player
(24,000) and four-player (8,000) games are not timed yet. If three seats cost 3 to 5 s a game as the
block expects, the three-player batch alone takes 20 to 33 hours, and the first generation's recording
35 to 50 of the 60 hours, more if four players are slower still. The three-player rate will be added
here once that batch has run for half an hour.
