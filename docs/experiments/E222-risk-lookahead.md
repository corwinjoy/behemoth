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

Third machine, build cecb52d, started 2 Jan 09:02 UTC.

Shares are the mean of the two 500-game parts. The margin is the lone `+x` seat less the lone plain seat.

**Usual seeds** (`results/E222-risk.log`, 09:02 to 14:47 UTC):

| Line-up (1,000 games) | Seat 1 | Seat 2 | Seat 3 | Draws | First out (seats 1/2/3) | Mean length | Seconds a game |
|---|---|---|---|---|---|---|---|
| `+x`, plain, plain | **30.3** | 35.1 | 31.4 | 3.2 | 32.3 / 30.1 / 37.6 | 72.5 | 9.6 |
| `+x`, `+x`, plain | 31.1 | 32.8 | **33.5** | 2.6 | 35.5 / 30.6 / 33.9 | 70.5 | 11.1 |

Margin on the usual seeds: 30.3 - 33.5 = **-3.2 +- 2.1**. Lone `+x` by part: 27.8, 32.8; lone plain by part: 31.6, 35.4.

**Seed 9** (`results/E222-risk-s9.log`): running since 14:47 UTC.

## Verdict

(open)
