# Positions from games against people

Each file is a position at the start of a movement phase (the roll made),
written by `game_sim --review GAME --review-out DIR` from a game in
`tests/games/`. The notes at the top say what was played, what the
lookahead player would have played, and how the AI's rollouts marked the
difference. Open one in the GUI (Load game) or look at it with

    build/release/game_sim --explain tests/positions/ethan1/behind-1135.behemoth

- `ahead-N`: the AI's own rollouts prefer the turn the person played. It
  failed to find it.
- `behind-N`: they prefer the AI's turn. Either the person erred or the AI
  misjudges; a `# verdict:` line in the notes says which, once someone has
  looked.

To see whether a change to the AI moves these, run the review again and
compare the marks (docs/experiments/E001-review-ethan1.md has the first
run). The ones that matter most:

| File | What it shows |
|---|---|
| `ethan1/behind-1135` | A stack left in front of the enemy Titan as bait; the AI marks it −271 |
| `ethan1/behind-1150` | The AI's Titan takes the bait: its top-scored move, and it loses the game |
| `ethan1/behind-1279`, `behind-1396` | The hunt for the crippled Titan, which the AI would not make |
| `ethan1/ahead-119`, `ahead-253` | Turns the AI rates above its own but did not consider |
