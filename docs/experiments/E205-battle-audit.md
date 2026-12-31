# E205: does the battle model overrate the attacks the lookahead's own player makes a turn further on?

31 December 2026. Step 4 of [PLAN_SEARCH.md](PLAN_SEARCH.md), after E203 (a turn further loses 6 points in two
players; not noise, not mended by searching the mover's next move).

## Question

In the further turn the chooser's own attacks are picked by the planner on the battle model's estimate and then
settled by a draw from the same model. An attack picked because the model overrates it is then paid out at the
overrated chance (selection bias). If so, the two-turn player would be drawn to positions with attacks that do not
pay.

## Test

A measurement, not a way of playing: one in 16 of the rollouts' model-settled battles was also played eight times
by the quick battle player (`estimate_battle`), and the attacker's chance of winning compared, by the chooser's part.
Laptop, 12 two-player games a row, every seat `ai+r+h`, seed 3. The code is not kept (it was 12 lines in
`MasterAi::rollout` and a print in `game_sim`).

## Results

| Lookahead | Chooser | Battles sampled | Attacker wins, model | Attacker wins, eight quick playouts |
|---|---|---|---|---|
| `horizon=1` | attacks | 490 | 82.3% | 79.4% |
| `horizon=1` | defends | 374 | 67.4% | 70.0% |
| `horizon=2` | attacks | 5,002 | 82.5% | 83.3% |
| `horizon=2` | defends | 665 | 81.9% | 83.6% |

## Verdict

**No.** At two turns the model gives the chooser's own attacks 82.5% and playouts of the same battles 83.3%: no
overrating in the chance of winning. (What is left of each legion was not compared, and the quick player is itself
the yardstick the one-turn player uses.) The battle model is not what makes a turn further lose.

What the table does show: at two turns the rollouts hold ten times as many battles in which the chooser attacks
(5,002 against 490 sampled), at 83% for the attacker. The further turn is mostly the chooser's own planner attacking
and winning. Left as suspects: the planner's move in that turn, and the judge on the positions after it.
