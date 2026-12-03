# Behemoth GUI

A [Godot 4](https://godotengine.org) front end. The rules engine and the AI
are compiled into a Godot extension (`extension/`), which the scripts use
through one class, `Behemoth`; the scripts themselves know no rules.

## Build and run

    # 1. Build the extension (downloads godot-cpp the first time; about a minute)
    cmake -S gui/extension -B build/gui -DCMAKE_BUILD_TYPE=Release
    cmake --build build/gui -j

    # 2. Run (Godot 4.5 or later)
    godot --path gui

Pick the number of players and whether to play one seat against the AI,
watch the AI play itself, or play every seat yourself, then *New game*.

- **Masterboard**: click one of your legions (outlined in white when it can
  act), then a land outlined in yellow (move) or red (attack). Clicking any
  land shows the legions in it. Choices that are not places - splitting,
  mustering, fleeing, taking an Angel - are buttons on the right.
- **Battle simulator** (button, top right): any battle on its own. Eleven
  are set up, one per terrain, each picked to show what that ground does -
  holding the Tower's walls, bog dwellers, the Dragon's volcano, drift,
  bramble, trees, dunes, slopes - shown as cards with the terrain's picture
  and both legions. Click one (double-click starts it), or write your own:
  `plains left A: lion lion ogre | D: troll troll centaur` (terrain, the
  side the attacker enters by, the two legions). Attack, defend, play both
  sides or watch; the AI plays its slower, stronger game. Each card
  gives the odds for the side suggested: how often it won over 200 battles
  between two copies of that AI (30-55%: hard but winnable; where it is
  close, either side is worth taking). Titan power is
  fixed at 6 and there are no summons or reinforcements yet.
- **When a simulated battle ends** a panel over the field says who won, shows
  the creatures left standing and the points scored; if you won, they
  cheer. "Fight it again" and "Choose another battle" are on the right.
- **Your own battles**: under the cards is an editor - name, terrain, the
  side the attacker enters by, and the two legions, built by clicking the
  creature palette (left click adds to the attacker, right click to the
  defender; click a creature in a legion to take it out). "Save" keeps the
  battle as a card of its own (in `battles.json` in Godot's user data
  folder; "Delete" on the card removes it). "Copy to share" puts it on the
  clipboard as one line - `Hydra in the reeds :: swamp right A: hydra troll
  troll | D: ranger ranger ranger` - and "Paste" takes such a line in.
- **Battlefield terrain** is drawn as on the printed battlelands (Colossus'
  artwork and the rulebook's signs): each hazard hex has its own pattern,
  and hexside hazards run along the edge of the higher hex - hatching for a
  slope, teeth for a cliff, dots for a dune, battlements for a wall. Higher
  ground is darker. A legend in the corner names what is on this field;
  hover over a hex for what its hazard, height and edges do.
- **Creature counters** everywhere (legion contents, the split editor, the
  muster chart, the simulator's cards) carry the numbers and marks printed
  on the pieces: power, skill, a star for a flyer, a bolt for a rangestriker.
- **Splitting**: click a legion and its creatures appear in two rows, "Stays"
  and "New legion"; click a creature or drag it to move it across, then
  "Split off the new legion". Each legion is split on its own. "Finish
  splitting - all legions" ends the phase and asks first, listing every
  legion's height; until then splits can be undone. The starting eight are
  divided the same way.
- **Seeing what is where**: the selected legion's creatures are shown beside
  it on the board, and hovering over any land shows the legions there. With
  a legion selected, each land it can move to shows what it could muster on
  arriving (the best two; nothing if it has to fight first).
- **Keys**: Space or Enter presses the gold button - the step that moves
  the game on (end movement, end a maneuver, clear the strikes, make the
  split set up in the editor), or with AI hints on the AI's suggestion when
  it is one of the buttons; Escape
  drops the selection; Ctrl+Z takes the last move back; H turns AI hints on
  and off; M, when mustering, musters for every legion at once - the
  strongest creature on offer, or with AI hints on what the AI would
  muster (each can still be undone). Starting a new game over one in
  progress asks first.
- **Taking moves back**: splits, moves and musters can be undone ("Undo
  last", "Undo all") until the phase is ended. Ending movement asks for
  confirmation and says which legions moved and where the attacks are;
  battles come next, then mustering.
- **Muster trees**: hover over a land and its terrain's tree appears below
  it - each creature and how many of the one before it muster it. The
  "Muster chart" button shows the whole chart over the board's corner.
- **The board** uses the terrain pictures of the printed board, without the names
  (Colossus' artwork) on the terrain colours. Signs sit on the borders in
  white: an arrow points the way, three arrows are three, a half ring is an
  arch, a square a block. Where both lands have a sign on a border the two
  are side by side, as on the printed board.
- **Looking at other legions**: right-click a land to pin its legions'
  contents on the board (right-click again to unpin). A creature a legion
  mustered in the last round sits on the corner of its marker, and the side
  panel lists the round's musters.
- **"Show all legions' contents"** (on by default, since the AI also plays
  with open information): turn it off and opponents' legions show only what
  everyone has seen of them, with blanks for the rest, and the log stops
  naming their creatures. What counts as seen follows Colossus: the
  creatures a legion shows in order to muster and the one it musters (the
  round's musters list says "showing 2 Gargoyle"); an Angel it acquires or
  is sent; the lord that teleports; and the whole legion once it fights - a
  legion about to fight one of yours is shown to you at once. A split hides
  both halves again: Colossus keeps an estimate of who took what, which is
  still to come here.
- Muster choices are listed strongest first. Against the AI, the game ends
  for you when you are eliminated.
- **Before a battle** (flee, concede or fight): the panel shows both legions
  creature by creature, the land and the side the attacker enters by, what
  each legion is worth in points, what fleeing costs, and the AI's estimate
  of who would win, from battles it plays out.
- **Strikes** are listed beside the battle map as they happen: who strikes
  whom, how many dice and what number is needed and why (the two skills,
  the terrain, a number raised for the sake of a carry), then the dice,
  with the hits ringed in red. When a strike phase ends the list stays up
  and play waits until you click "Continue" or the battlefield; the slain
  stay where they fell, crossed out, until then. The engine works in hits, so the faces shown
  are drawn to give that many.
- **"AI hints"** (off by default): the panel says what the AI would do in
  your place and stars the matching button (musters, flee or fight, splits
  and battle moves included). On the board, the legion it would move is
  outlined in light blue; with a legion selected, a star marks where the
  AI would send that legion (by the same lookahead as its overall choice;
  no star means it would leave it), and each land it could attack shows the
  estimated chance of winning. In a battle, select a creature and the hex the
  AI would move it to is outlined in blue (its plan for the whole maneuver
  is made once, so the hexes do not shift as you move); in a strike phase
  the target it would strike with that creature is ringed in blue.
- **Battle**: click one of your creatures, then a hex outlined in yellow or
  an enemy outlined in red. Creatures yet to enter wait below (attacker) or
  above (defender) the map. Each counter shows power-skill along the
  bottom, as printed on the pieces - power is both the dice it strikes with
  and the hits it can take - with a star between the numbers for a flyer
  and a lightning bolt for a rangestriker; and, once wounded, the hits it has taken in a
  red disc, as hit markers are laid on a counter. On the side whose turn it
  is, a creature that can still move or strike has a bright frame and one
  that has is greyed and marked "moved" or "struck".
- A player with only one legal action has it taken for them.

Every legion's contents are visible to everyone for now: the AI plays with
open information (DESIGN.md 6.4) and so does the table.

## Checks

    godot --headless --path gui --script res://selftest.gd      # extension loads, AI plays a whole game
    godot --headless --path gui --script res://monkey_test.gd   # a game played through the click handlers
    godot --path gui -- --shot board.png --steps 150            # screenshot after 150 actions (add --battle)

## Files

| | |
|---|---|
| `extension/behemoth_gd.cpp` | the `Behemoth` class: state, legal actions, apply, AI and dice |
| `main.gd` | the table: turn flow, side panel, what a click means |
| `board_view.gd`, `battle_view.gd` | drawing and hit-testing of the masterboard and the battleland |
| `assets/` | artwork from Colossus (see `assets/README.md`) |
