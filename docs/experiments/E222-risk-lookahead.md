# E222: the planner's risk term in the lookahead player

## Question

`risk_model=1,risk_titan=1` is worth +6.7 ± 1.05 planner against planner (E219). The lookahead player ranks its
candidate moves with the same planner before the judge picks among them. Is the risk term worth anything there?
Not on record: E207 and E209 measured it only in the planner-only player.

## Test (one machine; pull and rebuild first; about 10 hours, stops early if three errors behind)

    TRIAL_CHUNKS=2 tools/trial.sh E222-risk "risk_model=1,risk_titan=1,risk_vacate=1" 1000 ai+r+h
    TRIAL_CHUNKS=2 tools/trial.sh E222-risk-s9 "risk_model=1,risk_titan=1,risk_vacate=1" 1000 ai+r+h --seed 9

Record both line-ups' seat shares, first out, mean length and seconds a game. Numbers only.

## What would mean what

1,000 games a line-up sees 4 points; both seed sets together about 3. Ahead by two errors on the two together: confirm at
twice the games, then the default and the Lookahead AI. Level: the judge already sees what the risk term sees; it stays
in the Planner AI only.

## Results

## Verdict

(open)
