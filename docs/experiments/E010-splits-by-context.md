# E010 — Splits by context

Status: running (13 December). Off by default.

## Question
The split rule is a recipe: only a seven splits, and it sheds its cheapest
pair. The person in E001 did two things it cannot: split at six while
there was room, and shed three of a kind from a seven (three Lions from
three Lions and four Rangers: a growth legion and an attack legion). The
blanket forms of both lost badly when every such legion did them
(design/history 6.4: a six splitting 19.5%, three from seven 25.1%,
against 33.3). Do they pay when done only where it is safe?

## Change
Two settings in `choose_split` (`ai/master_ai.cpp`), read with `--x`:

- `split_safe=S`: a seven may also shed three of a kind. Allowed only
  where neither half would expect to lose more than the share S of its
  worth to the enemies in reach (the planner's `exposure`, taken where
  the legion stands). A whole triple is credited with the best creature
  it can muster anywhere, so three Lions kept whole beat two shed.
- `split_six=1` (with `split_safe`): a six may split, a pair or three of
  a kind, under the same test.

The Titan's legion does neither. Where the test fails the old rule
stands.

Known shortcuts: safety is judged where the legion stands, before either
half moves; "room" is not measured apart from enemies in reach.

## Check
A hand-made position (three Lions and four Rangers; a six of three
Centaurs and three Lions): with `split_safe=1` the Lions leave whole,
with `split_six=1` as well the six parts into Centaurs and Lions, and
with `split_safe=0.02` (enemies near) the old rule's pair is shed.

## Small run
[results/E010-splits.log](results/E010-splits.log): 1,000 three-player
games a line-up, `ai+r` (± 1.5; an even seat is about 32.5 with draws).

| Setting | Lone trial seat | Two trial seats | Lone plain seat |
|---|---|---|---|
| `split_safe=0.1` | 31.5 | 30.6 / 33.5 | 32.9 |
| `split_safe=0.1,split_six=1` | 28.9 | 27.8 / 31.8 | 37.6 |

Three of a kind from a seven: level (it may be rare; not counted yet). A
six splitting where safe: behind by three to five points, far less than
the blanket rule's fourteen but still a loss. Either "safe where it
stands" is not safe enough, or a four and a two are worth less than a six
whatever the danger. Next: count how often each fires, and try a stricter
test for the six (nothing in reach of either half at all, and a recruit
for each half within a roll or two).

## Big run
Queued in [BIG_MACHINE.md](BIG_MACHINE.md).

## Verdict
None yet.
