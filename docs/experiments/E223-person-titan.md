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
    tail -qn1 docs/experiments/results/E223-*.log

Record the last line of each of the twelve logs in a table (rows by suite, opponent and setting). Numbers only; the
laptop reads the per-scenario lines against the games' outcomes.

## What would mean what

A Titan-dead share over 41 scenarios of 300 fights is about ± 0.5 from the dice; the spread between scenarios is the
larger error, so settings are compared scenario by scenario (paired).

- The AI attacker kills the Titan much less often than the person did in the ten the person won: build `--a-script` and
  replay the person's opening rounds; the hunter is then mended to match.
- A setting ahead by two paired errors on `defend` against both opponents and not behind on `attack`: screen on
  `sampled-titan.txt`, then a game trial.

## Pilot (laptop, 24 fights a scenario, `titan_kill=1000`)

## Results

## Verdict

(open)
