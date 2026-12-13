Candidates from E012 (docs/experiments/E012-mined-positions.md): three-player
midgame positions where the planner alone and the standard lookahead make
different turns and the two turns, played out 300 times each, differ by 8
points or more. **Not yet verified or labelled**: at 300 games a gap of 8 to
14 points is two to four standard errors, picked from 42 positions, so some
are chance. Verify with `tools/mine.py 3000 OUT tests/positions/mined-planner/*.behemoth`,
then isolate the move and write `want:` / `avoid:` lines as E011 describes.
