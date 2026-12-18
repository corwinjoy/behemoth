# E077 — the Titan's legion: no idle splits, and staying in a threatened Tower

**From play (17 December).** Red, losing (3% standing), split its Titan's seven 5-2 out of the Tower
for no gain and left both halves exposed. The person's rules: (a) do not split the Titan's legion if
there is nothing better it could then muster; (b) when strong legions surround the Titan, keep it in
the Tower and come out only to score.

**Settings (off).**
- `titan_split=1`: the split rule skips a pair from the Titan's legion unless the legion left could
  muster, in some terrain, a creature worth more than the better of the two it sheds.
- `titan_tower=D`: a move of the Titan's legion out of a Tower, not an attack, while an enemy legion
  worth at least 0.8 of it can reach that Tower, must beat staying by D standard errors in the
  lookahead (the usual is 1; an attack by the Titan's legion keeps its own rule).

Laptop, 48 games: the split rule turned away about 770 pairs, the Tower rule marked about 115 moves.
Default play unchanged on fixed games.

## Decision (17 December)

Both on (`titan_split=1`, `titan_tower=2`) at the person's request, without a trial; the queue block
is withdrawn. If a later trial of the old values (`--x titan_split=0,titan_tower=0`) has them
ahead, that is the case for taking these out.
