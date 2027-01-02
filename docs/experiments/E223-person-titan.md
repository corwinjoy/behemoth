# E223: the Titan fights of the saved games as a suite

## Question

The Titan suites so far are constructed (E208: two of twelve fights are from a game). The saved games hold 82 battles a
person fought against an AI Titan's legion: 41 in which the person attacked it (the person put that player out in 10)
and 41 in which it attacked the person (out in 7). `tools/person_titan.py` writes them as
`tests/scenarios/person-titan-defend.tsv` and `-attack.tsv`; `tools/titan_defence.sh` now takes such rows.

1. On these real line-ups, how often does the AI's Titan die against the AI's own attack and against the hunter, and is
   that more or less than the person managed (10 of 41)? Where the AI attacker kills far less than the person did, the
   hunter is not the person's line and the recorded moves are needed (step 2, to be built: `--a-script`).
2. Do the battle settings move it: nothing, `titan_kill=1000` (the GUI's), `guard=100` beside it (E220: helped only
   against the ordinary AI)?

These are the fights that inspired the worry, so a setting tuned on them is confirmed elsewhere (E106): on
`sampled-titan.txt` and then in games.

## Test (one machine; pull and rebuild first; about 2 hours)

300 fights a scenario, stakes as in a game, four runs at a time:

    for suite in attack defend; do for opp in hunter deep; do
      side=$([ $suite = attack ] && echo attacker || echo defender)
      run() { SIDE=$side ATT=$opp STAKES=50 SUITE=tests/scenarios/person-titan-$suite.tsv tools/titan_defence.sh "E223-$suite-$opp-$1" 300 "$2" > /dev/null & }
      run plain ""; run kill "--x-titan-kill 1000"; run guard "--x-titan-kill 1000 --x-guard 100"; wait
    done; done
    for opp in hunter deep; do   # the person's first two rounds of maneuvers replayed, then the opponent plays on
      SCRIPT=1 SIDE=defender ATT=$opp STAKES=50 SUITE=tests/scenarios/person-titan-defend.tsv tools/titan_defence.sh "E223-defend-$opp-script" 300 "--x-titan-kill 1000" > /dev/null &
      SCRIPT=1 SIDE=attacker ATT=$opp STAKES=50 SUITE=tests/scenarios/person-titan-attack.tsv tools/titan_defence.sh "E223-attack-$opp-script" 300 "--x-titan-kill 1000" > /dev/null &
    done; wait
    tail -qn1 docs/experiments/results/E223-*.log

Record the last line of each of the sixteen logs in a table (rows by suite, opponent and setting). Numbers only; the
laptop reads the per-scenario lines against the games' outcomes.

## What would mean what

A Titan-dead share over 41 scenarios of 300 fights is about ± 0.5 from the dice; the spread between scenarios is the
larger error, so settings are compared scenario by scenario (paired).

- The AI attacker kills the Titan much less often than the person did in the ten the person won: build `--a-script` and
  replay the person's opening rounds; the hunter is then mended to match.
- A setting ahead by two paired errors on `defend` against both opponents and not behind on `attack`: screen on
  `sampled-titan.txt`, then a game trial.

## Pilot (laptop, 24 fights a scenario, `titan_kill=1000`)

The 41 fights in which the person attacked the AI's Titan legion (the person put that player out in 10):

| | Titan dead, hunter attacking | Titan dead, the AI attacking |
|---|---|---|
| All 41 | 52.5% | 65.8% |
| The 10 the person won | 47% | 56% |
| The 31 the person did not | 54% | 69% |
| The 10, the person's first two rounds replayed (`SCRIPT=1`), then that attacker | 34.8% | 38.3% |

240 to 984 fights a cell: about ± 3 on the rows of ten. So on the person's own line-ups the AI's attack kills the Titan
about twice as often as the person did (24%), and the person's opening, replayed and handed over, kills it less often
than the AI's own. The person's openings may misfire where the lab's defender stands differently from the game's (a
scripted move that is not legal is skipped). Reading: the defence is weak against any competent attack; it is not a
trick of the person's that the AI lacks, and the AI's own attack is the harder opponent to tune against.

## Results

### Big run (first machine)

Build b6e341b (tests passed; a two-fight pilot of one `SCRIPT=1` command ran). The Test as written, 11:30 to 14:58 UTC
2 January (3.5 hours, not 2). The last line of each of the sixteen logs (`results/E223-SUITE-OPPONENT-SETTING.log`),
each a mean over 41 battles of 300 fights:

| Suite | Opponent | Setting | Titan dead % | Creatures lost | Attacker wins % |
|---|---|---|---|---|---|
| attack | hunter | nothing | 12.7 | 2.49 | 82.3 |
| attack | hunter | `titan_kill=1000` | 10.4 | 2.59 | 83.9 |
| attack | hunter | `titan_kill=1000`, `guard=100` | 10.7 | 2.52 | 84.1 |
| attack | hunter | `titan_kill=1000`, `SCRIPT=1` | 9.3 | 2.76 | 85.0 |
| attack | deep | nothing | 12.4 | 3.04 | 80.3 |
| attack | deep | `titan_kill=1000` | 11.3 | 3.14 | 80.7 |
| attack | deep | `titan_kill=1000`, `guard=100` | 11.4 | 3.13 | 81.7 |
| attack | deep | `titan_kill=1000`, `SCRIPT=1` | 9.9 | 2.96 | 83.2 |
| defend | hunter | nothing | 56.7 | 2.81 | 48.6 |
| defend | hunter | `titan_kill=1000` | 53.3 | 2.89 | 46.5 |
| defend | hunter | `titan_kill=1000`, `guard=100` | 51.5 | 2.85 | 44.5 |
| defend | hunter | `titan_kill=1000`, `SCRIPT=1` | 48.8 | 2.97 | 43.5 |
| defend | deep | nothing | 67.0 | 3.61 | 61.2 |
| defend | deep | `titan_kill=1000` | 65.2 | 3.75 | 59.0 |
| defend | deep | `titan_kill=1000`, `guard=100` | 65.1 | 3.70 | 59.1 |
| defend | deep | `titan_kill=1000`, `SCRIPT=1` | 51.4 | 3.36 | 45.6 |

No verdict here.

## Verdict

(open)
