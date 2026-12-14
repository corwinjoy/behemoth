# The table: masterboard or battle on the left, and on the right who is to
# act, what they may do, and what has happened.
#
# Everything the rules allow comes from the engine as a list of actions; this
# script only decides which of them a click means. A player with a single
# legal action has it taken for them.
extends Control

const BoardView := preload("res://board_view.gd")
const BattleView := preload("res://battle_view.gd")
const Chit := preload("res://chit.gd")
const ResultView := preload("res://result_view.gd")
const Marks := preload("res://marks.gd")
const PLAYER_NAME := ["Red", "Blue", "Green", "Gold", "Black", "Brown"]
const PLAYER_COLOR := [Color("d64545"), Color("3f74d1"), Color("3fa35a"), Color("d6ac2f"), Color("a0a0a0"), Color("b07a4a")]

var game: Object
var humans: Array = []
var state: Dictionary = {}
var actions: Array = []
var selected_legion := -1
var selected_unit := -1
var narrowed: Array = []       # action indices to choose between after an ambiguous click
var inspected_land := -1
var clock := 0.0
var battle_terrain := ""

var board: Control
var battle: Control
var status: Label
var players_box: RichTextLabel
var inspect_box: VBoxContainer
var buttons: VBoxContainer
var log_box: RichTextLabel
var count_box: SpinBox
var mode_box: OptionButton
var chart: PanelContainer
var stock_panel: PanelContainer   # the caretaker's stacks: what is left of every creature
var stock_wanted := false
var stock_note: Label             # under the scores: which stacks are running low or out
var chart_wanted := false     # the whole chart, over the board's corner; hovering a land shows that land's tree
var confirm: ConfirmationDialog
var confirm_moves := true      # ask before ending the movement phase (the click test turns this off)
var table: Control
var open_box: CheckBox         # show every legion's contents, or only what has been seen
var mark_seen: Dictionary = {}  # `seen` as the battle that can be fought over began
var mark_live := false         # the battle on the field is one that can be fought over
var restart_button: Button     # on the battlefield: fight this battle over
var versus := -1               # an enemy legion clicked with one of mine selected: the battle between them is estimated
var seen: Dictionary = {}      # legion id -> Array of {"creature", "turn"}: what it has been seen to muster
var human_seat := -1
var log_text := ""             # the log as written (with its colours), for a saved game
var file_dialog: FileDialog
var last_struck := -1          # the creature the latest strike was aimed at
var strikes_held := false      # a strike phase has ended: its strikes stay up, and play waits, until dismissed
var result: Control            # the end of a simulated battle, over the field
var result_shown := false
var lab_last := ""             # the battle being fought in the simulator, and who plays it
var lab_who := 0
var lab := false               # a battle on its own, from the battle simulator
var lab_dialog: AcceptDialog
var lab_text: LineEdit
var lab_side: OptionButton
# One battle per terrain, each chosen to show what is peculiar to it, and
# balanced by play: "odds" is how often the side given in "who" (0 attack,
# 1 defend) won over 200 battles between two copies of the deep battle AI
# (a time loss counts for the defender). Hard but winnable; where it is
# close either side is worth taking.
const LAB_BATTLES := [
	{"title": "Hold the Tower", "who": 1, "odds": 53,
		"line": "tower bottom A: lion lion ranger ranger troll angel | D: titan warlock centaur gargoyle ogre ogre",
		"blurb": "A weak garrison behind walls: striking down a wall is at skill +1, up at -1, and shots lose skill for every wall. Hold for seven rounds and the attacker is gone - most wins here are on the clock."},
	{"title": "Bog dwellers", "who": 1, "odds": 47,
		"line": "marsh left A: lion lion lion centaur centaur gargoyle | D: troll troll ogre ogre ranger",
		"blurb": "Only Ogres, Trolls and Rangers (and Wyverns, Hydras) may stand in a bog; nobody else can enter, and flyers cannot land. Fight from where they cannot follow."},
	{"title": "The Dragon's volcano", "who": 1, "odds": 41,
		"line": "mountains bottom A: giant warbear warbear troll troll ranger ranger | D: dragon minotaur minotaur lion lion lion",
		"blurb": "Only a Dragon may enter the volcano; from it, it strikes and shoots with two more dice and is harder to shoot. Slopes favour Lions and Minotaurs striking down. You have the Dragon; seven heavy, slow attackers are climbing towards it."},
	{"title": "Frozen out", "who": 0, "odds": 43,
		"line": "tundra right A: lion lion minotaur minotaur ranger ranger griffon | D: troll troll warbear warbear warbear giant",
		"blurb": "Drift costs a stranger one hit at the start of every strike phase it stands there, and slows it. Trolls, Warbears and Giants are at home: fight them on the open ground."},
	{"title": "Into the brambles", "who": 0, "odds": 47,
		"line": "brush left A: lion lion troll troll ranger centaur centaur | D: cyclops cyclops gorgon gorgon gargoyle",
		"blurb": "Gargoyles, Cyclopes and Gorgons in bramble are harder to hit (one more needed), and a stranger striking out of bramble is at skill -1. Numbers against cover."},
	{"title": "No clear shot", "who": 0, "odds": 43,
		"line": "jungle bottom A: ranger ranger ranger gorgon gorgon lion lion | D: behemoth behemoth behemoth cyclops cyclops gargoyle",
		"blurb": "Trees cannot be entered and block every line of fire; brambles shelter the natives. Five shooters must find an angle or come to blows with three Behemoths."},
	{"title": "Down the dunes", "who": 1, "odds": 44,
		"line": "desert left A: troll troll cyclops cyclops gorgon ogre ogre | D: lion lion lion griffon griffon",
		"blurb": "Sand slows strangers on foot. A Lion or Griffon striking down across a dune rolls two more dice; a stranger striking up rolls one fewer. Five natives against seven heavier strangers."},
	{"title": "King of the hill", "who": 1, "odds": 44,
		"line": "hills right A: centaur centaur warbear ranger ranger troll | D: minotaur minotaur ogre ogre unicorn",
		"blurb": "Slopes: a native (Ogre, Lion, Minotaur, Unicorn) striking down rolls one more die, a stranger striking up is at skill -1 and climbs slowly. Trees break the field up."},
	{"title": "Nowhere to land", "who": 0, "odds": 41,
		"line": "swamp bottom A: griffon griffon gargoyle gargoyle lion lion cyclops | D: wyvern wyvern wyvern troll troll troll",
		"blurb": "Bogs and trees leave little firm ground. Flyers that are not native cannot land in a bog, so four pairs of wings count for less than they should."},
	{"title": "Among the trees", "who": 0, "odds": 30,
		"line": "woods left A: ranger ranger ranger lion lion troll troll | D: warbear warbear warbear unicorn unicorn centaur",
		"blurb": "Trees block movement and shots: few lanes, few targets. Rangers lose most of their fire, and the fight is settled hand to hand against Warbears and Unicorns. The hardest of the set."},
	{"title": "Guard the Titan", "who": 1, "odds": 43,
		"line": "plains left A: angel lion lion lion ranger ranger ranger | D: titan troll troll lion lion ogre ogre",
		"blurb": "Open ground and nothing to hide behind. An Angel flies over the line and three Rangers shoot past it; keep both off the Titan for seven rounds. The defender all but never wins by killing - only by lasting."},
]
const LAB_TERRAINS := ["Brush", "Desert", "Hills", "Jungle", "Marsh", "Mountains", "Plains", "Swamp", "Tower", "Tundra", "Woods"]
var lab_grid: GridContainer
var lab_title: LineEdit
var lab_terrain: OptionButton
var lab_entry: OptionButton
var lab_rows: Array = []        # the editor's two rows of counters
var lab_legions: Array = [[], []]
var lab_saved: Array = []       # the player's own battles: {"title", "line", "who"}
const TABLE := Color("15131a")   # the table the board lies on
const PANEL := Color("211c18")   # the player's side of it
const IVORY := Color("ece3cf")
const GOLD := Color("d6a53a")
var serif: SystemFont
var split_ready := false       # the split editor holds a split that can be made: that is the next step
var primary := Callable()      # what Space does now: the button that moves the game on
var hints_box: CheckBox        # show what the AI would do
var battle_moves: Dictionary = {}  # in a battle's maneuver: unit -> the hex the AI would move it to
var battle_hold: Dictionary = {}   # the AI's plan for this maneuver, if it is to hold a position: "slots", "engaged"
var hint := -1                 # the action the AI would take here, or -1
var hint_pending := false      # it is still being worked out (game.hint_start)
var legion_hints: Dictionary = {}  # legion id -> the move the AI would make with it (-1: none), for this position
var offer_dialog: AcceptDialog     # a reinforcement or an Angel to be had: asked once, as the maneuver begins
var offer_key := ""                # the maneuver it was last asked in
var move_order: Variant = null     # the legions the AI would move, in its order, for this position (null: not asked yet)
# The split being put together: which legion (-2: the starting eight), and the creatures on each side.
var split_of := -1
var split_stay: Array = []
var split_go: Array = []

# For automated screenshots:  godot --path gui -- --shot out.png --steps 400 [--battle]
var shot_path := ""
var shot_steps := 0
var shot_battle := false
var steps := 0


func _ready() -> void:
	Marks.info = ClassDB.instantiate("Behemoth").creatures()
	var row := HBoxContainer.new()
	row.set_anchors_preset(Control.PRESET_FULL_RECT)
	row.add_theme_constant_override("separation", 0)
	add_child(row)

	table = Control.new()
	table.size_flags_horizontal = Control.SIZE_EXPAND_FILL
	table.clip_contents = true
	row.add_child(table)
	board = BoardView.new()
	board.set_anchors_preset(Control.PRESET_FULL_RECT)
	board.land_clicked.connect(_on_land_clicked)
	board.land_inspected.connect(func(index: int) -> void:
		inspected_land = index
		_update_panel())
	table.add_child(board)
	battle = BattleView.new()
	battle.set_anchors_preset(Control.PRESET_FULL_RECT)
	battle.hex_clicked.connect(_on_hex_clicked)
	battle.unit_clicked.connect(_on_unit_clicked)
	battle.visible = false
	table.add_child(battle)
	restart_button = Button.new()
	restart_button.text = "Restart the battle"
	restart_button.tooltip_text = "Go back to the start of this battle and fight it over, with new dice"
	restart_button.focus_mode = Control.FOCUS_NONE
	restart_button.visible = false
	restart_button.pressed.connect(func() -> void:
		_ask("Restart the battle?", "Restart the battle", "Carry on", "The battle goes back to its first round. The dice will fall differently.", _restart_battle))
	battle.add_child(restart_button)
	result = ResultView.new()
	result.set_anchors_preset(Control.PRESET_FULL_RECT)
	result.visible = false
	table.add_child(result)

	theme = _make_theme()
	var side_panel := PanelContainer.new()
	side_panel.custom_minimum_size = Vector2(390, 0)
	side_panel.add_theme_stylebox_override("panel", _box(PANEL, 0, 0))
	RenderingServer.set_default_clear_color(TABLE)
	row.add_child(side_panel)
	var margin := MarginContainer.new()
	for side in ["left", "right", "top", "bottom"]:
		margin.add_theme_constant_override("margin_" + side, 14)
	side_panel.add_child(margin)
	var panel := VBoxContainer.new()
	panel.add_theme_constant_override("separation", 6)
	margin.add_child(panel)

	# Three rows of controls, each of a kind: a new game and its settings; files and tools;
	# and, under the scores, what is shown (`options`).
	var games := HBoxContainer.new()
	panel.add_child(games)
	var setup := games
	var options := HBoxContainer.new()
	count_box = SpinBox.new()
	count_box.min_value = 2
	count_box.max_value = 6
	count_box.value = 3
	count_box.suffix = "players"
	count_box.custom_minimum_size = Vector2(100, 0)
	setup.add_child(count_box)
	mode_box = OptionButton.new()
	for item in ["You against the AI", "Watch the AI play", "You play every seat"]:
		mode_box.add_item(item)
	mode_box.tooltip_text = "You against the AI: one seat is yours, drawn at random.\nWatch the AI play: every seat is the AI's.\nYou play every seat: all the moves are yours - for trying things out, or for several people at one screen."
	mode_box.fit_to_longest_item = false  # the row must not widen the panel: the board has the room
	mode_box.clip_text = true
	mode_box.size_flags_horizontal = Control.SIZE_EXPAND_FILL
	setup.add_child(mode_box)
	var start := Button.new()
	start.text = "New game"
	start.pressed.connect(func() -> void:
		# A game under way is not thrown away by one stray click.
		if state.is_empty() or state["stage"] == "Over" or int(state["turn"]) <= 1 or lab or not humans.has(true):
			_new_game()
		else:
			_ask("Start a new game?", "Start a new game", "Keep playing", "The game in progress (turn %d) will be lost." % int(state["turn"]), _new_game))
	games.add_child(start)
	games.move_child(start, 0)
	start.focus_mode = Control.FOCUS_NONE
	var lab_button := Button.new()
	lab_button.text = "Simulator"
	lab_button.tooltip_text = "Set up any battle and play it or watch it"
	lab_button.pressed.connect(func() -> void: lab_dialog.popup_centered(Vector2i(1190, 900)))
	var setup2 := HBoxContainer.new()  # a second row, so that the panel stays narrow and the board wide
	panel.add_child(setup2)
	setup2.add_child(lab_button)
	lab_button.focus_mode = Control.FOCUS_NONE
	_build_lab_dialog()
	var chart_button := Button.new()
	chart_button.text = "Chart"
	chart_button.toggle_mode = true
	chart_button.tooltip_text = "Show or hide the muster chart: what is mustered in each terrain, and from what"
	chart_button.pressed.connect(func() -> void:
		chart_wanted = not chart_wanted
		if chart:
			chart.visible = chart_wanted
			chart.position = Vector2(4, 4) if board.visible else Vector2(table.size.x - chart.size.x - 8, 4))
	options.add_child(chart_button)
	chart_button.focus_mode = Control.FOCUS_NONE
	confirm = ConfirmationDialog.new()
	confirm.title = "End movement?"
	confirm.ok_button_text = "End movement"
	confirm.cancel_button_text = "Keep moving"
	add_child(confirm)

	panel.add_child(HSeparator.new())
	status = Label.new()
	status.autowrap_mode = TextServer.AUTOWRAP_WORD_SMART
	status.add_theme_font_size_override("font_size", 23)
	status.add_theme_font_override("font", serif)
	status.add_theme_color_override("font_color", GOLD)
	panel.add_child(status)
	players_box = RichTextLabel.new()
	players_box.bbcode_enabled = true
	players_box.fit_content = true
	players_box.autowrap_mode = TextServer.AUTOWRAP_OFF  # a table: its rows are never broken
	panel.add_child(players_box)
	stock_note = Label.new()
	stock_note.autowrap_mode = TextServer.AUTOWRAP_WORD_SMART
	stock_note.add_theme_color_override("font_color", Color("ffa64d"))
	stock_note.visible = false
	panel.add_child(stock_note)
	var stock_button := Button.new()
	stock_button.text = "Caretaker"
	stock_button.toggle_mode = true
	stock_button.tooltip_text = "Show or hide the caretaker's stacks: how many of each creature are left to muster"
	stock_button.focus_mode = Control.FOCUS_NONE
	stock_button.pressed.connect(func() -> void:
		stock_wanted = not stock_wanted
		_refresh())
	options.add_child(stock_button)
	open_box = CheckBox.new()
	open_box.tooltip_text = "Show what every legion holds. Off: opponents' legions show what they have been seen to hold, and a guess (marked ?) at the rest"
	open_box.button_pressed = false
	open_box.toggled.connect(func(_on: bool) -> void: _update_panel())
	open_box.text = "Reveal"
	panel.add_child(options)
	options.add_child(open_box)
	open_box.focus_mode = Control.FOCUS_NONE  # a clicked box would keep the focus, and Space would then untick it
	var snap := Button.new()
	snap.text = "Snapshot"
	snap.tooltip_text = "Save this position - a picture, the state and the log - to report a questionable move"
	snap.pressed.connect(_snapshot)
	setup2.add_child(snap)
	snap.focus_mode = Control.FOCUS_NONE
	file_dialog = FileDialog.new()
	file_dialog.access = FileDialog.ACCESS_FILESYSTEM
	file_dialog.use_native_dialog = true
	file_dialog.filters = PackedStringArray(["*.behemoth ; Behemoth games"])
	file_dialog.file_selected.connect(func(path: String) -> void:
		if file_dialog.file_mode == FileDialog.FILE_MODE_SAVE_FILE:
			_save_game(path if path.ends_with(".behemoth") else path + ".behemoth")
		else:
			_load_game(path))
	add_child(file_dialog)
	for saving in [true, false]:
		var b := Button.new()
		b.text = "Save game" if saving else "Load game"
		b.tooltip_text = "Save this game to a file, to take it up again later" if saving else "Take up a saved game"
		b.focus_mode = Control.FOCUS_NONE
		b.pressed.connect(_pick_file.bind(saving))
		setup2.add_child(b)
		setup2.move_child(b, 0 if saving else 1)
	hints_box = CheckBox.new()
	hints_box.tooltip_text = "Show what the AI would do: its move (starred), the odds of each attack, its muster"
	hints_box.toggled.connect(func(on: bool) -> void:
		if game:
			game.set_hints(on)
			_refresh())
	hints_box.text = "Hints (H)"
	options.add_child(hints_box)
	hints_box.focus_mode = Control.FOCUS_NONE
	panel.add_child(HSeparator.new())
	# Everything that changes with the position scrolls as one, so that the
	# panel never grows past the window (and pushes the board out of it):
	# what to do and the buttons first, then the legions looked at, then news.
	var scroll := ScrollContainer.new()
	scroll.size_flags_vertical = Control.SIZE_EXPAND_FILL
	scroll.horizontal_scroll_mode = ScrollContainer.SCROLL_MODE_DISABLED
	panel.add_child(scroll)
	var middle := VBoxContainer.new()
	middle.size_flags_horizontal = Control.SIZE_EXPAND_FILL
	middle.add_theme_constant_override("separation", 8)
	scroll.add_child(middle)
	buttons = VBoxContainer.new()
	buttons.size_flags_horizontal = Control.SIZE_EXPAND_FILL
	middle.add_child(buttons)
	inspect_box = VBoxContainer.new()
	middle.add_child(inspect_box)
	# The log: one block at the foot of the panel, of a fixed height, scrolling within itself. The
	# buttons above have the rest. (What a legion showed to muster is in the log's own line for it.)
	panel.add_child(HSeparator.new())
	var log_title := Label.new()
	log_title.text = "Log"
	log_title.add_theme_font_size_override("font_size", 13)
	log_title.modulate = Color(1, 1, 1, 0.55)
	panel.add_child(log_title)
	log_box = RichTextLabel.new()
	log_box.bbcode_enabled = true
	log_box.scroll_following = true
	log_box.custom_minimum_size = Vector2(0, 150)
	log_box.add_theme_font_size_override("normal_font_size", 13)
	log_box.add_theme_color_override("default_color", Color(0.78, 0.8, 0.84))
	panel.add_child(log_box)

	var args := OS.get_cmdline_user_args()
	for i in args.size():
		if args[i] == "--shot" and i + 1 < args.size():
			shot_path = args[i + 1]
		if args[i] == "--steps" and i + 1 < args.size():
			shot_steps = int(args[i + 1])
		if args[i] == "--battle":
			shot_battle = true
	if shot_path != "":
		mode_box.select(1)
	_new_game()


func _box(color: Color, radius := 6, pad := 8) -> StyleBoxFlat:
	var box := StyleBoxFlat.new()
	box.bg_color = color
	box.set_corner_radius_all(radius)
	box.content_margin_left = pad
	box.content_margin_right = pad
	box.content_margin_top = pad * 0.6
	box.content_margin_bottom = pad * 0.6
	return box


# One look for the whole window, taken from the game's own box: a dark table
# so that the board's colours carry, ivory print, and gold for the one thing
# to do next. A schoolbook serif, as in the rulebook, for the turn and titles.
func _make_theme() -> Theme:
	serif = SystemFont.new()
	serif.font_names = PackedStringArray(["C059", "Century Schoolbook", "Palatino Linotype", "Palatino", "Book Antiqua", "Georgia", "Noto Serif", "DejaVu Serif"])
	var t := Theme.new()
	t.default_font_size = 15
	for look in [["normal", "342c25"], ["hover", "463b31"], ["pressed", "26201b"], ["disabled", "29241f"], ["focus", "342c25"]]:
		t.set_stylebox(look[0], "Button", _box(Color(look[1]), 4))
		t.set_stylebox(look[0], "OptionButton", _box(Color(look[1]), 4))
	for kind in ["Button", "OptionButton", "CheckBox", "Label"]:
		t.set_color("font_color", kind, IVORY)
	t.set_color("default_color", "RichTextLabel", IVORY)
	t.set_constant("separation", "VBoxContainer", 6)
	var rule := StyleBoxLine.new()
	rule.color = Color("4a4036")
	t.set_stylebox("separator", "HSeparator", rule)
	return t


# The button for the step that moves the game on: gold, and Space presses it.
func _primary(button: Button, action: Callable) -> void:
	_gold(button)
	button.alignment = HORIZONTAL_ALIGNMENT_CENTER
	button.text += "   (Space)"
	primary = action


func _gold(button: Button) -> void:
	button.add_theme_stylebox_override("normal", _box(GOLD, 4))
	button.add_theme_stylebox_override("hover", _box(GOLD.lightened(0.18), 4))
	button.add_theme_stylebox_override("pressed", _box(GOLD.darkened(0.2), 4))
	for look in ["font_color", "font_hover_color", "font_pressed_color"]:
		button.add_theme_color_override(look, Color("1d1710"))
	button.add_theme_color_override("font_focus_color", Color("1d1710"))
	button.add_theme_stylebox_override("focus", StyleBoxEmpty.new())


# Space or Enter: the step that moves the game on. Escape: drop the selection.
# Ctrl+Z: take the last move back. H: AI hints on and off. M: every legion musters its strongest.
func _unhandled_key_input(event: InputEvent) -> void:
	if not (event is InputEventKey) or not event.pressed or event.echo or game == null or state.is_empty():
		return
	if get_viewport().gui_get_focus_owner() is LineEdit or lab_dialog.visible:
		return
	var key: int = event.keycode
	if key == KEY_SPACE or key == KEY_ENTER or key == KEY_KP_ENTER:
		if primary.is_valid():
			primary.call()
	elif key == KEY_ESCAPE:
		if strikes_held:
			_dismiss_strikes()
		else:
			_deselect()
			_update_panel()
	elif key == KEY_Z and event.ctrl_pressed:
		if _human_to_act() and game.undo_depth() > 0:
			_undo()
	elif key == KEY_M:
		_muster_all()
	elif key == KEY_H:
		hints_box.button_pressed = not hints_box.button_pressed
	else:
		return
	get_viewport().set_input_as_handled()


func _build_lab_dialog() -> void:
	lab_dialog = AcceptDialog.new()
	lab_dialog.title = "Battle simulator"
	lab_dialog.ok_button_text = "Fight this battle"
	_gold(lab_dialog.get_ok_button())
	lab_dialog.min_size = Vector2(1190, 600)
	var box := VBoxContainer.new()
	lab_dialog.add_child(box)
	var scroll := ScrollContainer.new()
	scroll.size_flags_vertical = Control.SIZE_EXPAND_FILL
	scroll.custom_minimum_size = Vector2(1160, 300)
	box.add_child(scroll)
	lab_grid = GridContainer.new()
	lab_grid.columns = 3
	lab_grid.add_theme_constant_override("h_separation", 8)
	lab_grid.add_theme_constant_override("v_separation", 8)
	scroll.add_child(lab_grid)

	# The editor: build a battle of your own, keep it, pass it on.
	var editor := PanelContainer.new()
	box.add_child(editor)
	var form := VBoxContainer.new()
	editor.add_child(form)
	var top := HBoxContainer.new()
	form.add_child(top)
	var heading := Label.new()
	heading.text = "Your own battle:"
	top.add_child(heading)
	lab_title = LineEdit.new()
	lab_title.placeholder_text = "a name for it"
	lab_title.custom_minimum_size = Vector2(240, 0)
	top.add_child(lab_title)
	lab_terrain = OptionButton.new()
	for name in LAB_TERRAINS:
		lab_terrain.add_item(name)
	lab_terrain.item_selected.connect(func(_i: int) -> void: _lab_to_text())
	top.add_child(lab_terrain)
	lab_entry = OptionButton.new()
	for name in ["attacker enters from the left", "attacker enters from below", "attacker enters from the right"]:
		lab_entry.add_item(name)
	lab_entry.item_selected.connect(func(_i: int) -> void: _lab_to_text())
	top.add_child(lab_entry)
	for item in [["Save", _lab_save, "Keep this battle: it joins the cards above (stored in %s)" % ProjectSettings.globalize_path("user://battles.json")],
			["Copy to share", _lab_copy, "Copy this battle as one line of text to send to someone"],
			["Paste", _lab_paste, "Take a battle from the clipboard: a line someone sent you"]]:
		var button := Button.new()
		button.text = item[0]
		button.pressed.connect(item[1])
		button.tooltip_text = item[2]
		top.add_child(button)
	for side in 2:
		var row := HBoxContainer.new()
		row.custom_minimum_size = Vector2(0, 40)
		var tag := Label.new()
		tag.text = "Attacker (click to remove):" if side == 0 else "Defender (click to remove):"
		tag.custom_minimum_size = Vector2(190, 0)
		row.add_child(tag)
		var chits := HBoxContainer.new()
		chits.add_theme_constant_override("separation", 2)
		row.add_child(chits)
		lab_rows.append(chits)
		form.add_child(row)
	var palette_row := HBoxContainer.new()
	var palette_tag := Label.new()
	palette_tag.text = "Add: left click to the attacker,\nright click to the defender"
	palette_tag.add_theme_font_size_override("font_size", 12)
	palette_tag.custom_minimum_size = Vector2(190, 0)
	palette_row.add_child(palette_tag)
	var palette := HFlowContainer.new()
	palette.size_flags_horizontal = Control.SIZE_EXPAND_FILL
	palette.add_theme_constant_override("h_separation", 2)
	var names: Array = Marks.info.keys()
	names.sort_custom(func(a: String, b: String) -> bool:
		return int(Marks.info[a]["power"]) * int(Marks.info[a]["skill"]) < int(Marks.info[b]["power"]) * int(Marks.info[b]["skill"]))
	for name in names:
		var chit := _chit(name, Color(0.3, 0.3, 0.3))
		chit.custom_minimum_size = Vector2(38, 38)
		chit.mouse_default_cursor_shape = Control.CURSOR_POINTING_HAND
		chit.gui_input.connect(func(event: InputEvent) -> void:
			if event is InputEventMouseButton and event.pressed and event.button_index in [MOUSE_BUTTON_LEFT, MOUSE_BUTTON_RIGHT]:
				var side := 0 if event.button_index == MOUSE_BUTTON_LEFT else 1
				if lab_legions[side].size() < 7:
					lab_legions[side].append(String(name).to_lower())
					_lab_to_text())
		palette.add_child(chit)
	palette_row.add_child(palette)
	form.add_child(palette_row)

	var help := Label.new()
	help.text = "Click a card (double-click to start it), build a battle above, or type one:  <terrain> <left | bottom | right>  A: creature ...  |  D: creature ...   One to seven creatures a side."
	help.autowrap_mode = TextServer.AUTOWRAP_WORD_SMART
	help.custom_minimum_size = Vector2(1150, 0)  # an autowrapped label with no width asks for endless height
	help.add_theme_font_size_override("font_size", 12)
	box.add_child(help)
	lab_text = LineEdit.new()
	lab_text.text_submitted.connect(func(_t: String) -> void: _lab_from_text())
	lab_text.focus_exited.connect(_lab_from_text)
	box.add_child(lab_text)
	lab_side = OptionButton.new()
	for item in ["You attack, the AI defends", "You defend, the AI attacks", "You play both sides", "Watch the AI play both"]:
		lab_side.add_item(item)
	box.add_child(lab_side)
	if FileAccess.file_exists("user://battles.json"):
		var stored: Variant = JSON.parse_string(FileAccess.get_file_as_string("user://battles.json"))
		if stored is Array:
			lab_saved = stored
	_lab_rebuild_cards()
	_lab_pick(LAB_BATTLES[0])
	lab_dialog.confirmed.connect(func() -> void: _start_battle(lab_text.text, lab_side.selected))
	add_child(lab_dialog)


# The cards: the battles that come with the game, then the player's own.
func _lab_rebuild_cards() -> void:
	for child in lab_grid.get_children():
		child.queue_free()
	for b in LAB_BATTLES:
		lab_grid.add_child(_lab_card(b, -1))
	for i in lab_saved.size():
		lab_grid.add_child(_lab_card(lab_saved[i], i))


func _lab_pick(b: Dictionary) -> void:
	lab_text.text = b["line"]
	lab_title.text = b["title"] if not b.has("odds") else ""
	lab_side.select(int(b.get("who", 0)))
	_lab_from_text()


func _lab_card(b: Dictionary, saved_index: int) -> Control:
	var parsed := _lab_parse(b["line"])
	var terrain: String = String(parsed["terrain"]).capitalize()
	var card := PanelContainer.new()
	card.custom_minimum_size = Vector2(376, 150)
	card.mouse_default_cursor_shape = Control.CURSOR_POINTING_HAND
	card.gui_input.connect(func(event: InputEvent) -> void:
		if event is InputEventMouseButton and event.pressed and event.button_index == MOUSE_BUTTON_LEFT:
			_lab_pick(b)
			if event.double_click:
				lab_dialog.hide()
				_start_battle(lab_text.text, lab_side.selected))
	var column := VBoxContainer.new()
	column.mouse_filter = Control.MOUSE_FILTER_IGNORE
	card.add_child(column)
	var head := HBoxContainer.new()
	head.mouse_filter = Control.MOUSE_FILTER_PASS
	var swatch := ColorRect.new()  # the terrain: its colour and its picture
	swatch.color = BoardView.TERRAIN_COLOR.get(terrain, Color.GRAY)
	swatch.custom_minimum_size = Vector2(64, 46)
	swatch.mouse_filter = Control.MOUSE_FILTER_IGNORE
	if ResourceLoader.exists("res://assets/lands/%s_icon.png" % terrain):
		var icon := TextureRect.new()
		icon.texture = load("res://assets/lands/%s_icon.png" % terrain)
		icon.expand_mode = TextureRect.EXPAND_IGNORE_SIZE
		icon.stretch_mode = TextureRect.STRETCH_KEEP_ASPECT_CENTERED
		icon.set_anchors_preset(Control.PRESET_FULL_RECT)
		icon.modulate = Color(0, 0, 0, 0.65)
		icon.mouse_filter = Control.MOUSE_FILTER_IGNORE
		swatch.add_child(icon)
	head.add_child(swatch)
	var title := Label.new()
	if b.has("odds"):
		var odds := int(b["odds"])
		title.text = "%s  (%s)\nYou %s: %d%% - %s" % [b["title"], terrain, "attack" if int(b["who"]) == 0 else "defend", odds, "close, either side works" if odds >= 40 else "uphill"]
	else:
		title.text = "%s  (%s)\nyour own" % [b["title"], terrain]
	title.autowrap_mode = TextServer.AUTOWRAP_WORD_SMART
	title.custom_minimum_size = Vector2(250 if saved_index >= 0 else 296, 0)
	title.add_theme_font_size_override("font_size", 14)
	title.mouse_filter = Control.MOUSE_FILTER_IGNORE
	head.add_child(title)
	if saved_index >= 0:
		var remove := Button.new()
		remove.text = "Delete"
		remove.pressed.connect(func() -> void:
			lab_saved.remove_at(saved_index)
			_lab_store()
			_lab_rebuild_cards())
		head.add_child(remove)
	column.add_child(head)
	for side in 2:
		var row := HBoxContainer.new()
		row.add_theme_constant_override("separation", 2)
		row.mouse_filter = Control.MOUSE_FILTER_IGNORE
		var tag := Label.new()
		tag.text = "Attack" if side == 0 else "Defend"
		tag.custom_minimum_size = Vector2(52, 0)
		tag.add_theme_font_size_override("font_size", 12)
		tag.mouse_filter = Control.MOUSE_FILTER_IGNORE
		row.add_child(tag)
		for name in parsed["legions"][side]:
			var chit := _chit(String(name).capitalize(), PLAYER_COLOR[side])
			chit.custom_minimum_size = Vector2(36, 36)
			chit.mouse_filter = Control.MOUSE_FILTER_IGNORE
			row.add_child(chit)
		column.add_child(row)
	if b.has("blurb"):
		var blurb := Label.new()
		blurb.text = b["blurb"]
		blurb.autowrap_mode = TextServer.AUTOWRAP_WORD_SMART
		blurb.custom_minimum_size = Vector2(360, 0)
		blurb.add_theme_font_size_override("font_size", 12)
		blurb.modulate = Color(1, 1, 1, 0.8)
		blurb.mouse_filter = Control.MOUSE_FILTER_IGNORE
		column.add_child(blurb)
	return card


# "plains left A: lion lion | D: troll ogre" taken apart. Scores and options in
# the battle lab's notation ("A[300]:", "| summon=angel") are ignored.
func _lab_parse(line: String) -> Dictionary:
	var parts := line.split("|")
	var legions: Array = [[], []]
	var head := PackedStringArray()
	for side in min(2, parts.size()):
		var halves := parts[side].split(":")
		if halves.size() < 2:
			break
		if side == 0:
			head = halves[0].strip_edges().split(" ", false)
		for name in halves[1].strip_edges().split(" ", false):
			legions[side].append(String(name).to_lower())
	return {"terrain": head[0].to_lower() if head.size() > 0 else "", "side": head[1].to_lower() if head.size() > 1 else "bottom", "legions": legions}


# The line of text is the battle; the editor shows it and rewrites it.
func _lab_from_text() -> void:
	var parsed := _lab_parse(lab_text.text)
	lab_legions = parsed["legions"]
	var t := LAB_TERRAINS.find(String(parsed["terrain"]).capitalize())
	if t >= 0:
		lab_terrain.select(t)
	lab_entry.select(max(0, ["left", "bottom", "right"].find(parsed["side"])))
	for side in 2:
		for child in lab_rows[side].get_children():
			child.queue_free()
		for k in lab_legions[side].size():
			var name: String = String(lab_legions[side][k]).capitalize()
			var chit := _chit(name, PLAYER_COLOR[side])
			chit.custom_minimum_size = Vector2(38, 38)
			chit.mouse_default_cursor_shape = Control.CURSOR_POINTING_HAND
			chit.gui_input.connect(func(event: InputEvent) -> void:
				if event is InputEventMouseButton and event.pressed and event.button_index == MOUSE_BUTTON_LEFT:
					lab_legions[side].remove_at(k)
					_lab_to_text())
			lab_rows[side].add_child(chit)


func _lab_to_text() -> void:
	lab_text.text = "%s %s A: %s | D: %s" % [LAB_TERRAINS[lab_terrain.selected].to_lower(), ["left", "bottom", "right"][lab_entry.selected],
		" ".join(lab_legions[0]), " ".join(lab_legions[1])]
	_lab_from_text()


func _lab_store() -> void:
	var file := FileAccess.open("user://battles.json", FileAccess.WRITE)
	if file:
		file.store_string(JSON.stringify(lab_saved, "  "))


func _lab_save() -> void:
	var parsed := _lab_parse(lab_text.text)
	if parsed["legions"][0].is_empty() or parsed["legions"][1].is_empty():
		return
	lab_saved.append({"title": lab_title.text if lab_title.text.strip_edges() != "" else "Battle %d" % (lab_saved.size() + 1), "line": lab_text.text, "who": lab_side.selected})
	_lab_store()
	_lab_rebuild_cards()


# One line of text carries a battle: "<name> :: <battle>".
func _lab_copy() -> void:
	DisplayServer.clipboard_set("%s :: %s" % [lab_title.text if lab_title.text.strip_edges() != "" else "Battle", lab_text.text])


func _lab_paste() -> void:
	var text := DisplayServer.clipboard_get().strip_edges()
	if text == "":
		return
	var pieces := text.split("::")
	lab_text.text = pieces[pieces.size() - 1].strip_edges()
	if pieces.size() > 1:
		lab_title.text = pieces[0].strip_edges()
	_lab_from_text()


# Starts the battle a line describes (_lab_parse) with `who` playing.
func _start_battle(scenario: String, who: int) -> void:
	var parsed := _lab_parse(scenario)
	var entry: int = {"right": 1, "bottom": 3, "left": 5}.get(parsed["side"], 3)
	var fresh: Object = ClassDB.instantiate("Behemoth")
	if parsed["terrain"] == "" or not fresh.new_battle(parsed["terrain"], entry, PackedStringArray(parsed["legions"][0]), PackedStringArray(parsed["legions"][1]), randi()):
		_log("[color=#ff6b5e]Battle simulator: could not read \"%s\" - check the terrain and creature names, one to seven a side.[/color]" % scenario)
		return
	game = fresh
	game.set_hints(hints_box.button_pressed)
	lab = true
	lab_last = scenario
	lab_who = who
	humans = [who == 0 or who == 2, who == 1 or who == 2]
	human_seat = -1
	_reset_table()
	_refresh()
	if humans.has(true):
		_mark_battle()
	_log("Battle simulator: %s" % scenario)


# A fresh table: nothing of the last game or battle is left on it (strikes
# being read, a result, what was seen of the legions, the log).
func _reset_table() -> void:
	result.visible = false
	result_shown = false
	strikes_held = false
	mark_live = false
	offer_key = ""
	battle.strikes = []
	battle_terrain = ""
	seen.clear()
	log_box.clear()
	log_text = ""
	steps = 0
	_deselect()


func _new_game() -> void:
	lab = false
	game = ClassDB.instantiate("Behemoth")
	var n := int(count_box.value)
	var towers := [100, 200, 300, 400, 500, 600]
	if shot_path == "":
		towers.shuffle()
	towers.resize(n)
	game.new_game(PackedInt32Array(towers), 12345 if shot_path != "" else randi())
	game.set_hints(hints_box.button_pressed)
	board.set_lands(game.lands())
	if chart == null:
		_build_chart()
		for entry in game.muster_chart():
			board.muster_chart[entry["terrain"]] = entry["steps"]
	humans.clear()
	human_seat = randi() % n if mode_box.selected == 0 else -1
	for p in n:
		humans.append(mode_box.selected == 2 or (mode_box.selected == 0 and p == human_seat))
	_reset_table()
	_refresh()
	if mode_box.selected == 0:
		_log("You are [color=#%s]%s[/color]." % [PLAYER_COLOR[human_seat].to_html(false), PLAYER_NAME[human_seat]])


# The muster chart, as printed on the board: per terrain, what is mustered
# there and how many of the creature before are needed for the next.
func _build_chart() -> void:
	chart = PanelContainer.new()
	chart.position = Vector2(4, 4)  # over the board's empty top-left corner
	chart.mouse_filter = Control.MOUSE_FILTER_IGNORE
	chart.self_modulate = Color(1, 1, 1, 0.9)
	table.add_child(chart)
	chart.visible = false
	var rows := VBoxContainer.new()
	rows.add_theme_constant_override("separation", 1)
	rows.mouse_filter = Control.MOUSE_FILTER_IGNORE
	chart.add_child(rows)
	var small := 11
	for entry in game.muster_chart():
		var line := HBoxContainer.new()
		line.add_theme_constant_override("separation", 2)
		line.mouse_filter = Control.MOUSE_FILTER_IGNORE
		var swatch := ColorRect.new()
		swatch.color = BoardView.TERRAIN_COLOR.get(entry["terrain"], Color.GRAY)
		swatch.custom_minimum_size = Vector2(12, 36)
		line.add_child(swatch)
		var name := Label.new()
		name.text = entry["terrain"]
		name.custom_minimum_size = Vector2(64, 0)
		name.add_theme_font_size_override("font_size", small)
		line.add_child(name)
		var steps: Array = entry["steps"]
		if steps.is_empty():  # the Tower has no tree
			var note := Label.new()
			note.text = "Centaur, Gargoyle, Ogre;\nWarlock: Titan/Warlock;\nGuardian: 3 of a kind"
			note.add_theme_font_size_override("font_size", small - 1)
			line.add_child(note)
		for k in steps.size():
			if k > 0:
				var need := Label.new()
				need.text = "%d>" % int(steps[k]["needed"])
				need.add_theme_font_size_override("font_size", small)
				line.add_child(need)
			var back := _chit(steps[k]["creature"], Color(0.2, 0.2, 0.2))
			back.custom_minimum_size = Vector2(36, 36)
			back.mouse_filter = Control.MOUSE_FILTER_IGNORE
			line.add_child(back)
		rows.add_child(line)
	var key := Label.new()
	key.text = "n> : n of the one before\nmuster the next"
	key.add_theme_font_size_override("font_size", small - 1)
	key.modulate = Color(1, 1, 1, 0.75)
	rows.add_child(key)


# A stack counts as low with a sixth of it left, or three; the Titans are never mustered.
func _stock_low(name: String, left: int) -> bool:
	return name != "Titan" and left <= max(3, int(game.creatures()[name]["count"]) / 6)


# The caretaker's stacks: a line under the scores when any runs low, and on request
# the whole inventory over the table, low stacks in orange and empty ones in red.
func _show_stock() -> void:
	var stock: Dictionary = state.get("stock", {})
	var low: Array = []
	for name in stock:
		if _stock_low(name, int(stock[name])):
			low.append("%s %s" % [name, "none left" if int(stock[name]) == 0 else str(int(stock[name]))])
	stock_note.visible = not low.is_empty()
	stock_note.text = "Caretaker running low: " + ", ".join(low)
	if stock_panel:
		stock_panel.queue_free()
		stock_panel = null
	if not stock_wanted or stock.is_empty():
		return
	stock_panel = PanelContainer.new()
	stock_panel.mouse_filter = Control.MOUSE_FILTER_IGNORE
	var plate := StyleBoxFlat.new()  # opaque: it lies over the board
	plate.bg_color = Color(0.09, 0.08, 0.1, 0.96)
	plate.border_color = Color(1, 1, 1, 0.4)
	plate.set_border_width_all(1)
	plate.set_content_margin_all(8)
	stock_panel.add_theme_stylebox_override("panel", plate)
	table.add_child(stock_panel)
	var rows := VBoxContainer.new()
	rows.mouse_filter = Control.MOUSE_FILTER_IGNORE
	stock_panel.add_child(rows)
	var title := Label.new()
	title.text = "Caretaker: left of each creature / in the game"
	title.add_theme_font_size_override("font_size", 13)
	rows.add_child(title)
	var grid := GridContainer.new()
	grid.columns = 6
	grid.mouse_filter = Control.MOUSE_FILTER_IGNORE
	rows.add_child(grid)
	var info: Dictionary = game.creatures()
	for name in stock:
		if name == "Titan":
			continue
		var left := int(stock[name])
		var cell := VBoxContainer.new()
		cell.mouse_filter = Control.MOUSE_FILTER_IGNORE
		var chit := _chit(name, Color(0.2, 0.2, 0.2))
		chit.custom_minimum_size = Vector2(44, 44)
		chit.mouse_filter = Control.MOUSE_FILTER_IGNORE
		chit.modulate = Color(1, 1, 1, 0.35) if left == 0 else Color.WHITE
		cell.add_child(chit)
		var count := Label.new()
		count.text = "%d/%d" % [left, int(info[name]["count"])]
		count.horizontal_alignment = HORIZONTAL_ALIGNMENT_CENTER
		count.add_theme_font_size_override("font_size", 13)
		if left == 0:
			count.add_theme_color_override("font_color", Color("ff5a4d"))
		elif _stock_low(name, left):
			count.add_theme_color_override("font_color", Color("ffa64d"))
		cell.add_child(count)
		grid.add_child(cell)
	# Over the board's top right corner; in a battle, at the left under the legend.
	stock_panel.position = Vector2(table.size.x - 350.0, 4) if board.visible else Vector2(4, 220)


func _deselect() -> void:
	split_of = -1  # the split editor starts afresh
	selected_legion = -1
	selected_unit = -1
	versus = -1
	narrowed.clear()


# Playing against the AI and out of the game: nothing left to play for.
func _human_lost() -> bool:
	return human_seat >= 0 and not state.is_empty() and not state["players"][human_seat]["alive"]


func _human_to_act() -> bool:
	var actor := int(state.get("actor", -2))
	return actor >= 0 and humans[actor]


func _process(delta: float) -> void:
	if hint_pending and game != null:
		var answer: int = game.hint_poll()
		if answer != -2:
			hint_pending = false
			hint = answer
			_update_panel()
	if game == null or state.is_empty() or strikes_held or state["stage"] == "Over" or _human_lost() or (lab and not state.has("battle")):
		return
	var actor := int(state["actor"])
	# A player's only legal action is taken for them - except ending the
	# movement phase, and anything while there are moves to take back.
	if actor >= 0 and humans[actor] and (actions.size() > 1 or actions[0]["kind"] == "DoneMoving" or game.undo_depth() > 0):
		return
	clock += delta
	var watching := not humans.has(true)
	var wait := 0.02 if watching else (0.12 if actor < 0 else (0.3 if state["stage"] == "Battle" else 0.45))
	if actor >= 0 and humans[actor]:
		wait = 0.15  # a single legal action: taken for the player
	if clock < wait:
		return
	clock = 0.0
	# Screenshot runs hurry: a hidden window may get very few frames.
	for burst in (40 if shot_path != "" else 1):
		if state["stage"] == "Over" or (shot_path != "" and steps >= shot_steps and (not shot_battle or state["stage"] == "Battle")):
			break
		actor = int(state["actor"])
		if actor < 0:
			_apply(game.chance_choice())
		elif humans[actor]:
			_apply(0)
		else:
			_apply(game.ai_choice())
	if shot_path != "" and (steps >= shot_steps and (not shot_battle or state["stage"] == "Battle")):
		await RenderingServer.frame_post_draw
		get_viewport().get_texture().get_image().save_png(shot_path)
		get_tree().quit()


func _apply(index: int) -> void:
	var a: Dictionary = actions[index]
	var actor := int(state["actor"])
	var who: String = "dice"
	if actor >= 0:
		who = "[color=#%s]%s[/color]" % [PLAYER_COLOR[actor].to_html(false), PLAYER_NAME[actor]]
	if a["kind"] == "Move" or a["kind"] == "Split":
		# With contents hidden, the log does not give an opponent's legion away either.
		var what: String = game.legion_summary(int(a["legion"])) if open_box.button_pressed or humans[actor] else "%d creatures" % _height_of(int(a["legion"]))
		_log("%s: %s (from %s: %s)" % [who, a["text"] if a["kind"] == "Move" or open_box.button_pressed or humans[actor] else "Split off %d" % int(a["text"].split(" ").size() - 2), _land_label_of(int(a["legion"])), what])
	elif a["kind"] == "Muster":  # with what the legion showed to do it, which everyone sees
		_log("%s: %s%s" % [who, a["text"], "" if a["shows"] == "" else ", showing " + a["shows"]])
	elif not a["kind"] in ["DoneManeuver", "DoneStrikes", "NoCarry", "DoneSplitting", "DoneMoving", "DoneMustering", "BattleMove"]:
		_log("%s: %s" % [who, a["text"]])
	# Moves, splits and musters can be taken back until the phase is ended, and so can
	# a battle's maneuvers: nothing has been rolled and nobody else has acted.
	if actor >= 0 and humans[actor] and a["kind"] in ["Move", "Split", "Muster", "BattleMove"] and state["stage"] in ["Split", "Move", "Muster", "Battle"]:
		game.push_undo()
	else:
		game.clear_undo()
	_show_strike(a)
	if a["kind"] == "Muster":
		if not seen.has(int(a["legion"])):
			seen[int(a["legion"])] = []
		seen[int(a["legion"])].append({"creature": a["creature"], "turn": int(state["turn"]), "shows": a["shows"]})
	var was_striking: bool = state.has("battle") and state["battle"]["striking"]
	var before: Array = state["battle"]["units"] if state.has("battle") else []
	game.apply(index)
	steps += 1
	# The end of a strike phase, with someone at the table to read it: hold.
	if was_striking and not battle.strikes.is_empty() and humans.has(true):
		var after: Dictionary = game.state()
		if not after.has("battle") or not after["battle"]["striking"]:
			strikes_held = true
			# The dead leave the field as the phase ends; until the strikes are
			# dismissed they are shown where they fell, crossed out.
			var shown: Array = []
			var standing: Dictionary = {}
			if after.has("battle"):
				for u in after["battle"]["units"]:
					standing[int(u["id"])] = true
					shown.append(u)
			for u in before:
				if standing.has(int(u["id"])):
					continue
				var fallen: Dictionary = u.duplicate()
				if after.has("battle"):
					fallen["hits"] = fallen["power"]  # it is gone: it was slain
				elif a["kind"] == "Hits" and int(u["id"]) == last_struck:
					fallen["hits"] = min(int(fallen["power"]), int(fallen["hits"]) + int(a["hits"]))  # the battle's last blow
				shown.append(fallen)
			battle.units = shown
	_deselect()
	var fighting: bool = state.has("battle")
	_refresh()
	if not fighting and state.has("battle") and _human_fights():
		_mark_battle()


# Is one of the two sides of the battle a person's?
func _human_fights() -> bool:
	if humans[int(state["battle"]["defender_owner"])]:
		return true
	var attacker := _legion(int(state["attacker"]))
	return attacker and humans[int(attacker["owner"])]


# The start of a battle is remembered, so that it can be fought over.
func _mark_battle() -> void:
	game.mark_battle()
	mark_live = true
	restart_button.visible = true
	mark_seen = seen.duplicate(true)


func _restart_battle() -> void:
	offer_key = ""
	game.restart_battle()
	seen = mark_seen.duplicate(true)
	strikes_held = false
	battle.strikes = []
	result.visible = false
	result_shown = false
	_deselect()
	_refresh()
	_log("(the battle is begun again)")


# Musters for every legion at once. With AI hints on, the musters the AI
# would make (it may leave a legion as it is); without, the strongest creature
# on offer for each. The phase is not ended: each muster can still be taken back.
func _muster_all() -> void:
	for guard in 24:
		if state.is_empty() or state["stage"] != "Muster" or not _human_to_act():
			return
		var best := -1
		if hints_box.button_pressed:
			if hint >= 0 and actions[hint]["kind"] == "Muster":
				best = hint
		else:
			for i in actions.size():
				var a: Dictionary = actions[i]
				if a["kind"] != "Muster":
					continue
				if best < 0 or (int(a["legion"]) == int(actions[best]["legion"]) and int(a.get("worth", -1)) > int(actions[best].get("worth", -1))):
					best = i
		if best < 0:
			return
		_deselect()
		_apply(best)


func _undo(all := false) -> void:
	while game.undo_depth() > 0:
		game.undo()
		_log("(taken back)")
		if not all:
			break
	_deselect()
	_refresh()


# The split editor: the legion's creatures in two rows. Click a creature, or
# drag it, to move it to the other row; then "Split".
func _build_split_editor() -> void:
	var setup: bool = state["stage"] == "Setup"
	var of := -2 if setup else selected_legion
	if split_of != of:  # a new legion: everything stays to begin with
		split_of = of
		split_go = []
		split_stay = ["Centaur", "Centaur", "Gargoyle", "Gargoyle", "Ogre", "Ogre"]
		if not setup:
			var whole := _legion(of)
			if whole:
				split_stay = whole["creatures"].duplicate()
	var actor := int(state["actor"])
	# With hints: the creatures the AI would move across are ringed, if its suggestion is about this legion.
	var ai_part: Array = []
	var ai_here := false
	if hint >= 0 and (actions[hint]["kind"] == "InitialSplit" or (actions[hint]["kind"] == "Split" and int(actions[hint]["legion"]) == of)):
		ai_part = actions[hint]["part"].duplicate()
		ai_here = true
	var title := Label.new()
	title.text = "You start in Tower %d (outlined). Divide your starting creatures: click or drag a creature to move it across." % int(state["players"][actor]["tower"]) if setup else "Splitting the legion in %s. Click or drag a creature to move it across." % _land_label_of(of)
	title.autowrap_mode = TextServer.AUTOWRAP_WORD_SMART
	buttons.add_child(title)
	for side in 2:
		var names: Array = split_stay if side == 0 else split_go
		var label := Label.new()
		if setup:
			label.text = "With the Angel (%d)" % (names.size() + 1) if side == 0 else "With the Titan (%d)" % (names.size() + 1)
		else:
			label.text = "Stays (%d)" % names.size() if side == 0 else "New legion (%d)" % names.size()
		buttons.add_child(label)
		var row := PanelContainer.new()
		row.custom_minimum_size = Vector2(0, 58)
		var can_drop := func(_at: Vector2, data: Variant) -> bool:
			return data is Dictionary and data.has("split_side") and int(data["split_side"]) != side
		var drop := func(_at: Vector2, data: Variant) -> void:
			_split_move(int(data["split_side"]), data["name"])
		row.set_drag_forwarding(Callable(), can_drop, drop)
		var chits := HBoxContainer.new()
		row.add_child(chits)
		if setup:  # the lords are not for moving
			chits.add_child(_chit("Angel" if side == 0 else "Titan", PLAYER_COLOR[actor].darkened(0.4)))
		var to_ring: Array = ai_part.duplicate()
		if side == 1:  # those already across need no ring; those across by mistake get none either
			to_ring = []
		else:
			for name in split_go:
				to_ring.erase(name)
		for name in names:
			var chit := _chit(name, PLAYER_COLOR[actor])
			if to_ring.has(name):
				to_ring.erase(name)
				var ring := ReferenceRect.new()
				ring.border_color = Color("7df9ff")
				ring.border_width = 3.0
				ring.editor_only = false
				ring.set_anchors_preset(Control.PRESET_FULL_RECT)
				ring.mouse_filter = Control.MOUSE_FILTER_IGNORE
				chit.add_child(ring)
			chit.mouse_default_cursor_shape = Control.CURSOR_POINTING_HAND
			chit.gui_input.connect(func(event: InputEvent) -> void:
				if event is InputEventMouseButton and not event.pressed and event.button_index == MOUSE_BUTTON_LEFT:
					_split_move(side, name))
			chit.set_drag_forwarding(func(_at: Vector2) -> Variant:
				chit.set_drag_preview(_chit(name, PLAYER_COLOR[actor]))
				return {"split_side": side, "name": name}, can_drop, drop)
			chits.add_child(chit)
		buttons.add_child(row)
	if hint >= 0:
		var note := Label.new()
		note.autowrap_mode = TextServer.AUTOWRAP_WORD_SMART
		note.modulate = Color("7df9ff")
		if ai_here:
			note.text = "AI: move the ringed creatures to the %s." % ("Titan" if setup else "new legion")
			var use := Button.new()
			use.text = "Set up the AI's split"
			use.pressed.connect(func() -> void:
				split_stay.append_array(split_go)
				split_go = []
				for name in ai_part:
					split_stay.erase(name)
					split_go.append(name)
				split_stay.sort()
				split_go.sort()
				_update_panel())
			buttons.add_child(note)
			buttons.add_child(use)
		else:
			note.text = "AI: it would not split this legion now."
			buttons.add_child(note)
	var index := _split_action()
	var go := Button.new()
	go.text = "Divide like this" if setup else "Split off the new legion"
	go.disabled = index < 0
	split_ready = index >= 0
	if index >= 0:
		go.pressed.connect(_apply.bind(index))
		_primary(go, _apply.bind(index))
	buttons.add_child(go)
	if index < 0:  # why not yet
		var why := Label.new()
		why.autowrap_mode = TextServer.AUTOWRAP_WORD_SMART
		why.modulate = Color(1, 1, 1, 0.7)
		why.text = "Each lord needs three creatures with it." if setup else ("Move creatures to the new legion first." if split_go.is_empty() else "Each legion needs at least two creatures, and the new one no more than the old.")
		buttons.add_child(why)


# What if the legion selected attacked the enemy legion clicked?
func _build_matchup() -> void:
	var believed: bool = not open_box.button_pressed
	var e: Dictionary = game.matchup(selected_legion, versus, believed)
	if e.is_empty():
		return
	var a_wins := float(e["attacker_wins"])
	var d_wins := float(e["defender_wins"])
	var note := Label.new()
	note.autowrap_mode = TextServer.AUTOWRAP_WORD_SMART
	note.modulate = Color("7df9ff")
	note.text = "If this legion (%s, worth %d) attacked the legion in %s (%s, worth %d): it wins %d%%, the defender %d%%%s." % [
		game.legion_summary(selected_legion), int(e["attacker_value"]), _land_label_of(versus), e["terrain"], int(e["defender_value"]),
		int(round(100.0 * a_wins)), int(round(100.0 * d_wins)), "" if a_wins + d_wins >= 0.99 else ", neither %d%%" % int(round(100.0 * (1.0 - a_wins - d_wins)))]
	# What the winner has left, in the battles it wins.
	if a_wins > 0.0:
		note.text += "\nWinning, this legion keeps about %d of its %d." % [int(round(float(e["attacker_left"]) / a_wins)), int(e["attacker_value"])]
	if d_wins > 0.0:
		note.text += "\nWhen the defender wins it keeps about %d of its %d." % [int(round(float(e["defender_left"]) / d_wins)), int(e["defender_value"])]
	note.text += "\nThe AI's estimate from played-out battles%s. Click another enemy legion to compare." % (", against what the legion is believed to hold" if believed else "")
	buttons.add_child(note)


# What is about to be fought: both legions, the ground, the stakes and the odds.
func _build_engagement() -> void:
	var e: Dictionary = game.engagement()
	if e.is_empty():
		return
	var title := Label.new()
	title.autowrap_mode = TextServer.AUTOWRAP_WORD_SMART
	title.add_theme_font_size_override("font_size", 17)
	title.text = "Battle in %s (%s). The attacker enters from %s." % [str(e["land"]), e["terrain"], e["side"]]
	buttons.add_child(title)
	for side in 2:
		var id := int(e["attacker"] if side == 0 else e["defender"])
		for l in state["legions"]:
			if int(l["id"]) != id:
				continue
			var owner := int(l["owner"])
			var label := Label.new()
			label.modulate = PLAYER_COLOR[owner].lightened(0.2)
			label.text = "%s %s%s - %d creatures, worth %d points" % [PLAYER_NAME[owner], "attacks" if side == 0 else "defends",
				" (you)" if humans[owner] else "", int(l["height"]), int(e["attacker_value"] if side == 0 else e["defender_value"])]
			buttons.add_child(label)
			var row := HBoxContainer.new()
			for name in l["creatures"]:
				row.add_child(_chit(name, PLAYER_COLOR[owner]))
			buttons.add_child(row)
	var odds := Label.new()
	odds.autowrap_mode = TextServer.AUTOWRAP_WORD_SMART
	var a_wins := int(round(100.0 * float(e["attacker_wins"])))
	var d_wins := int(round(100.0 * float(e["defender_wins"])))
	odds.text = "If fought (the AI's estimate from played-out battles): attacker wins %d%%, defender wins %d%%%s." % [a_wins, d_wins,
		"" if a_wins + d_wins >= 99 else ", neither %d%%" % (100 - a_wins - d_wins)]
	if e["summon"] != "":
		odds.text += "\nThe attacker can summon an %s after its first kill%s; the estimate counts on it." % [e["summon"], ", and the defender can muster in round 4" if e["reinforce"] else ""]
	elif e["reinforce"]:
		odds.text += "\nThe defender can muster in round 4; the estimate counts on it."
	if state["stage"] == "Flee":
		odds.text += "\nFleeing: the defender's legion is lost and the attacker scores %d points (half). Losing a battle gives the full %d." % [int(e["defender_value"]) / 2, int(e["defender_value"])]
	else:
		if e["lord"]:
			odds.text += "\nThe defender holds a lord (Titan, Angel or Archangel), so it cannot flee."
		odds.text += "\nConceding gives the other side the legion's full points without a fight."
	buttons.add_child(odds)


func _chit(name: String, color: Color) -> Control:
	var chit := Chit.new()
	chit.creature = name
	chit.color = color
	chit.custom_minimum_size = Vector2(48, 48)
	chit.tooltip_text = name
	return chit


func _split_move(from_side: int, name: String) -> void:
	var from: Array = split_stay if from_side == 0 else split_go
	var to: Array = split_go if from_side == 0 else split_stay
	if from.has(name):
		from.erase(name)
		to.append(name)
		to.sort()
	_update_panel.call_deferred()  # not while the chit that was clicked is still handling the click


# The legal split that matches the editor, or -1.
func _split_action() -> int:
	var want: Array = split_go.duplicate()
	want.sort()
	for i in actions.size():
		var a: Dictionary = actions[i]
		if a["kind"] == "InitialSplit" or (a["kind"] == "Split" and int(a["legion"]) == split_of):
			var part: Array = a["part"].duplicate()
			part.sort()
			if part == want:
				return i
	return -1


# A button was pressed. Ending the split or movement phase asks first.
func _press(index: int) -> void:
	if actions[index]["kind"] == "DoneSplitting" and confirm_moves:
		var me := int(state["actor"])
		var text := "Splitting ends for all your legions.\n"
		text += "You made %d split%s this turn.\n" % [game.undo_depth(), "" if game.undo_depth() == 1 else "s"]
		for l in state["legions"]:
			if int(l["owner"]) == me:
				text += "\nLegion in %s: %d high%s" % [str(board.lands[int(l["land"])]["label"]), int(l["height"]),
					" - full, it cannot muster" if int(l["height"]) >= 7 else ""]
		text += "\n\nSplits cannot be taken back after this."
		_ask("End splitting?", "End splitting", "Keep splitting", text, _apply.bind(index))
		return
	if actions[index]["kind"] == "DoneManeuver" and confirm_moves:
		# Ending a maneuver can throw creatures away: say so first.
		var me_attacks: bool = battle.acting_attacker
		var waiting: Array = []
		for u in state["battle"]["units"]:
			if int(u["hex"]) < 0 and bool(u["attacker"]) == me_attacks:
				waiting.append(u["creature"])
		var offered: Array = actions.filter(func(a: Dictionary) -> bool: return a["kind"] in ["Reinforce", "BattleSummon"])
		var text := ""
		if not waiting.is_empty():
			text = "Not yet on the field: %s. A creature that is not brought on in this maneuver is lost - a reinforcement or a summoned Angel is then never had at all.\nClick it beside the field, then a hex outlined in yellow." % ", ".join(waiting)
		elif not offered.is_empty():
			text = "You may %s in this maneuver and have not. The chance does not come again in this battle." % ("muster a reinforcement" if offered[0]["kind"] == "Reinforce" else "summon an Angel")
		if text != "":
			_ask("End the maneuver?", ("Lose the %s and end" % waiting[-1]) if not waiting.is_empty() else "End without it", "Go back", text, _apply.bind(index))
			return
	if actions[index]["kind"] != "DoneMoving" or not confirm_moves:
		_apply(index)
		return
	var actor := int(state["actor"])
	var moved := 0
	var stayed: Array = []
	var attacks: Array = []
	for l in state["legions"]:
		if int(l["owner"]) != actor:
			continue
		if l["moved"]:
			moved += 1
		else:
			stayed.append(str(board.lands[int(l["land"])]["label"]))
		for e in state["legions"]:
			if int(e["owner"]) != actor and int(e["land"]) == int(l["land"]):
				attacks.append(str(board.lands[int(l["land"])]["label"]))
	var text := "%d legion%s moved." % [moved, "" if moved == 1 else "s"]
	if not stayed.is_empty():
		text += "\nNot moved: in %s." % ", ".join(stayed)
	if not attacks.is_empty():
		text += "\nAttacking in %s - battles come next, then mustering." % ", ".join(attacks)
	else:
		text += "\nNo attacks - mustering comes next."
	text += "\n\nMoves cannot be taken back after this."
	_ask("End movement?", "End movement", "Keep moving", text, _apply.bind(index))


# The defender's muster in round 4, or the attacker's Angel: put to the player as the maneuver
# begins, since it is nearly always wanted and is lost if the maneuver ends without it.
func _offer(offered: Array) -> void:
	if offer_dialog == null:
		offer_dialog = AcceptDialog.new()
		offer_dialog.get_ok_button().hide()
		add_child(offer_dialog)
	for child in offer_dialog.get_children():
		if child is VBoxContainer:
			offer_dialog.remove_child(child)
			child.queue_free()
	var muster: bool = actions[offered[0]]["kind"] == "Reinforce"
	offer_dialog.title = "Muster a reinforcement" if muster else "Summon an Angel"
	var box := VBoxContainer.new()
	box.add_theme_constant_override("separation", 10)
	var text := Label.new()
	text.autowrap_mode = TextServer.AUTOWRAP_WORD_SMART
	text.custom_minimum_size = Vector2(460, 0)
	text.text = ("Round 4: your legion may muster now. " if muster else "Your legion has made its first kill and may summon now. ") + \
		"The creature appears beside the field, and must be moved onto a ringed hex before you end this maneuver, or it is lost. The chance does not come again in this battle."
	box.add_child(text)
	var mover := int(state["actor"])
	for i in offered:
		var row := HBoxContainer.new()
		row.add_child(_chit(actions[i]["creature"], PLAYER_COLOR[mover]))
		var b := Button.new()
		b.text = _label(i)
		b.size_flags_horizontal = Control.SIZE_EXPAND_FILL
		if i == offered[0]:
			_gold(b)
		b.pressed.connect(func() -> void:
			offer_dialog.hide()
			_press(i))
		row.add_child(b)
		box.add_child(row)
	var later := Button.new()
	later.text = "Not now (it stays on offer in the panel until the maneuver ends)"
	later.pressed.connect(func() -> void: offer_dialog.hide())
	box.add_child(later)
	offer_dialog.add_child(box)
	offer_dialog.popup_centered()


func _ask(title: String, yes: String, no: String, text: String, action: Callable) -> void:
	confirm.title = title
	# As in the panel: the gold button goes on and Space presses it; Escape goes back.
	confirm.ok_button_text = yes + "   (Space)"
	confirm.cancel_button_text = no + "   (Esc)"
	_gold(confirm.get_ok_button())
	confirm.dialog_text = text
	for c in confirm.confirmed.get_connections():
		confirm.confirmed.disconnect(c["callable"])
	confirm.confirmed.connect(action, CONNECT_ONE_SHOT)
	confirm.popup_centered()
	confirm.get_ok_button().grab_focus()


# The simulated battle is over: who won, with what left, for how many points.
func _show_result() -> void:
	result_shown = true
	var left: Array = [[], []]
	var alive := [false, false]
	for l in state["legions"]:
		if int(l["id"]) < 2:
			alive[int(l["id"])] = true
			left[int(l["id"])] = l["creatures"]
	if alive[0] == alive[1]:
		result.show_result("Mutual destruction", ["Both legions are gone. Nobody scores."], [], Color(0.7, 0.7, 0.7), false)
		return
	var winner := 0 if alive[0] else 1
	var points := int(state["players"][winner]["score"])
	var role: String = "attacker" if winner == 0 else "defender"
	var mine: bool = humans[winner] and not humans[1 - winner]
	var theirs: bool = humans[1 - winner] and not humans[winner]
	var title: String = "Victory!" if mine else ("Defeat" if theirs else "The %s wins" % role)
	var lines: Array = ["%s creature%s left standing" % [left[winner].size(), "" if left[winner].size() == 1 else "s"]]
	if points > 0:
		lines.append("%d points scored" % points)
	elif winner == 1:
		lines.append("The attacker ran out of time: no points, but the legion is saved")
	if theirs:
		lines.append("The %s holds the field." % role)
	result.show_result(title, lines, left[winner], PLAYER_COLOR[winner], mine or not theirs)


func _dismiss_strikes() -> void:
	strikes_held = false
	battle.strikes = []
	_refresh()


# Keeps the battle view's list of this phase's strikes: the strike as it is
# declared, then its dice once they are rolled, then any carry.
func _show_strike(a: Dictionary) -> void:
	var kind: String = a["kind"]
	if kind in ["BattleMove", "DoneManeuver", "BattleSummon", "Reinforce"] or not state.has("battle"):
		if not strikes_held:  # held: they stay until the player has looked them over
			battle.strikes = []
		return
	if kind == "Strike":
		var b: Dictionary = state["battle"]
		var owner := int(state["mover"]) if a["by_attacker"] else int(b["defender_owner"])
		var why := "skill %d against skill %d" % [int(a["striker_skill"]), int(a["struck_skill"])]
		if int(a["plain_number"]) != clampi(4 - int(a["striker_skill"]) + int(a["struck_skill"]), 1, 6):
			why += ", changed by the terrain"
		if int(a["plain_dice"]) != int(a["striker_power"]):
			why += "; %d dice, not %d, for the terrain" % [int(a["plain_dice"]), int(a["striker_power"])]
		if int(a["number"]) != int(a["plain_number"]) or int(a["dice"]) != int(a["plain_dice"]):
			why += "; taken as %d dice at %d+ so that the excess can carry" % [int(a["dice"]), int(a["number"])]
		last_struck = int(a["target"])
		battle.strikes.append({"owner": owner, "number": int(a["number"]), "why": why,
			"title": "%s %s %s" % [PLAYER_NAME[owner], "shoots at" if a["ranged"] else "strikes", String(a["text"]).split(" strikes ")[1].split(":")[0]] if " strikes " in String(a["text"]) else String(a["text"]),
			"need": "%s rolls %d dice, needing %d or more" % [a["striker"], int(a["dice"]), int(a["number"])]})
		if battle.strikes.size() > 5:
			battle.strikes.pop_front()
	elif kind == "Hits" and not battle.strikes.is_empty() and not battle.strikes[-1].has("faces"):
		# The engine deals in hits, not dice: show dice that give that many.
		var s: Dictionary = battle.strikes[-1]
		var hits := int(a["hits"])
		var dice := int(String(s["need"]).split(" rolls ")[1].split(" ")[0])
		var faces: Array = []
		for k in dice:
			faces.append(randi_range(int(s["number"]), 6) if k < hits else randi_range(1, int(s["number"]) - 1))
		faces.shuffle()
		s["faces"] = faces
		s["hits"] = hits
		s["result"] = "%d hit%s" % [hits, "" if hits == 1 else "s"]
	elif kind == "Carry" and not battle.strikes.is_empty():
		battle.strikes[-1]["why"] = String(battle.strikes[-1]["why"]) + ". " + String(a["text"])


# The legion with this id, as the state has it; empty if there is none.
func _legion(id: int) -> Dictionary:
	for l in state["legions"]:
		if int(l["id"]) == id:
			return l
	return {}


func _height_of(legion: int) -> int:
	return int(_legion(legion).get("height", 0))


func _land_label_of(legion: int) -> String:
	var l := _legion(legion)
	return str(board.lands[int(l["land"])]["label"]) if l else "?"


# Saves the position for a report: the window as a picture, the engine's state
# (for tools/game_sim --explain) and, to read, the state, the choices and the log.
func _snapshot() -> String:  # where it was written, less the extension
	if game == null or state.is_empty():
		return ""
	var dir := "user://snapshots" if OS.has_feature("template") else ProjectSettings.globalize_path("res://").path_join("../snapshots").simplify_path()
	DirAccess.make_dir_recursive_absolute(dir)
	var base := dir.path_join(Time.get_datetime_string_from_system().replace(":", "-"))
	if DisplayServer.get_name() != "headless":  # no picture without a window
		get_viewport().get_texture().get_image().save_png(base + ".png")
	# The game itself, as Save game writes it (Load game and game_sim --explain read it), with what was on offer.
	var notes: Array = ["Snapshot: " + status.text, "The AI suggested: " + (actions[hint]["text"] if hint >= 0 and hint < actions.size() else "(nothing)")]
	for a in actions:
		notes.append("  on offer: " + a["text"])
	var f := FileAccess.open(base + ".behemoth", FileAccess.WRITE)
	f.store_string(_game_text(notes))
	f.close()
	_log("[color=#9cf]Snapshot saved: %s.png, .behemoth[/color]" % ProjectSettings.globalize_path(base))
	return base


func _pick_file(saving: bool) -> void:
	if saving and (game == null or state.is_empty() or lab):
		return
	var dir := "user://saves" if OS.has_feature("template") else ProjectSettings.globalize_path("res://").path_join("../saves").simplify_path()
	DirAccess.make_dir_recursive_absolute(dir)
	file_dialog.file_mode = FileDialog.FILE_MODE_SAVE_FILE if saving else FileDialog.FILE_MODE_OPEN_FILE
	file_dialog.current_dir = ProjectSettings.globalize_path(dir)
	if saving:
		file_dialog.current_file = "turn %d %s.behemoth" % [int(state["turn"]), Time.get_datetime_string_from_system().replace(":", "-")]
	file_dialog.popup_centered_ratio(0.6)


# The game as text (docs/SAVE_FORMAT.md): the engine's position with what each player has seen, then what
# this window keeps of it - who is played by a person, what legions were seen to muster, the log.
func _game_text(notes: Array = []) -> String:
	var text: String = game.save_game()
	var head := ""
	for note in notes:
		head += "# %s\n" % note
	text = text.insert(text.find("\n") + 1, head)  # after the first line, which says what the file is
	var people: Array = []
	for p in humans.size():
		if humans[p]:
			people.append(PLAYER_NAME[p])
	text += "humans %s\n" % (" ".join(people) if not people.is_empty() else "none")
	for id in seen.keys():
		for entry in seen[id]:
			text += "shown %d %s turn=%d %s\n" % [id, entry["creature"], int(entry["turn"]), entry["shows"]]
	return text + "log\n" + log_text


func _save_game(path: String) -> void:
	var f := FileAccess.open(path, FileAccess.WRITE)
	if f == null:
		_log("[color=#f88]Could not write %s[/color]" % path)
		return
	f.store_string(_game_text())
	f.close()
	_log("[color=#9cf]Game saved: %s[/color]" % path)


func _load_game(path: String) -> void:
	var text := FileAccess.get_file_as_string(path)
	var fresh: Object = ClassDB.instantiate("Behemoth")
	var error: String = "the file could not be read" if text == "" else fresh.load_game(text, randi())
	if error != "":
		_log("[color=#f88]%s was not loaded - %s[/color]" % [path, error])
		return
	game = fresh
	game.set_hints(hints_box.button_pressed)
	board.set_lands(game.lands())
	lab = false
	_reset_table()
	var n: int = game.state()["players"].size()
	count_box.value = n
	# Who is played by a person: as the file says, or (a file written by hand) as the mode box stands.
	var people: Variant = null
	var lines := text.split("\n")
	for i in lines.size():
		var words := lines[i].split(" ", false)
		if words.is_empty():
			continue
		if words[0] == "log":
			log_text = "\n".join(lines.slice(i + 1))
			break
		if words[0] == "humans":
			people = Array(words.slice(1))
		elif words[0] == "shown" and words.size() >= 4:
			var id := int(words[1])
			if not seen.has(id):
				seen[id] = []
			seen[id].append({"creature": words[2], "turn": int(words[3].trim_prefix("turn=")), "shows": " ".join(words.slice(4))})
	humans.clear()
	for p in n:
		humans.append(people.has(PLAYER_NAME[p]) if people != null else mode_box.selected == 2)
	if people == null and mode_box.selected == 0:
		humans[randi() % n] = true
	human_seat = humans.find(true) if humans.count(true) == 1 else -1
	mode_box.select(2 if not humans.has(false) else 1 if not humans.has(true) else 0)
	log_box.append_text(log_text)
	_refresh()
	_log("[color=#9cf]Game loaded: %s[/color]" % path)


func _log(text: String) -> void:
	log_text += text + "\n"
	log_box.append_text(text + "\n")


func _refresh() -> void:
	state = game.state()
	actions = game.actions()
	# What the AI would do in the player's place (the lookahead's choice: a moment's thought).
	hint = -1
	hint_pending = false
	legion_hints.clear()
	move_order = null
	battle_moves = {}
	battle_hold = {}
	if hints_box.button_pressed and _human_to_act() and actions.size() > 1 and not _human_lost():
		if state.has("battle") and not state["battle"]["striking"]:
			# A maneuver: the AI's whole plan, fixed for the phase, so that every creature has its place.
			var plan: Dictionary = game.battle_hint()
			hint = int(plan["next"])
			battle_moves = plan["moves"]
			battle_hold = plan if plan["hold"] else {}
		elif state["stage"] == "Move":
			# The lookahead over every legion's moves takes seconds: it thinks on a thread of its
			# own while the roll and the moves are shown, and _process puts its answer up.
			game.hint_start()
			hint_pending = true
		else:
			hint = game.ai_choice()
	var in_battle := state.has("battle")
	# The simulator leaves the field as it ended; so does a strike phase being read.
	board.visible = not in_battle and not lab and not strikes_held
	battle.visible = in_battle or lab or strikes_held
	# On the battlefield for as long as it is shown, whoever is to act - and after the last blow, won or lost.
	if not in_battle and not strikes_held:
		mark_live = false  # that battle is behind us
	restart_button.visible = mark_live
	restart_button.position = Vector2(10, battle.size.y - 150)
	if chart:  # over the board's empty corner; in a battle, to the right of the field
		chart.visible = chart_wanted
		chart.position = Vector2(4, 4) if board.visible else Vector2(table.size.x - chart.size.x - 8, 4)
	_show_stock()
	board.legions = state["legions"]
	# A legion that is gone takes what was known of it along (its slot may be used again).
	var present: Dictionary = {}
	for l in state["legions"]:
		present[int(l["id"])] = true
	for id in seen.keys():
		if not present.has(id):
			seen.erase(id)
	if in_battle:
		var b: Dictionary = state["battle"]
		if b["terrain"] != battle_terrain or battle.hexes.is_empty():
			battle_terrain = b["terrain"]
			battle.set_hexes(game.battle_hexes(battle_terrain))
		if not strikes_held:
			battle.units = b["units"]
		battle.attacker_owner = int(state["mover"])
		battle.striking = b["striking"]
		# Whose creatures act now: the player to act, or for dice the side whose strike it is.
		battle.acting_attacker = (int(state["actor"]) == int(state["mover"])) if int(state["actor"]) >= 0 else battle.acting_attacker
		battle.can_act = {}
		for a in (actions if not strikes_held else []):
			if a["kind"] == "BattleMove" or a["kind"] == "Strike":
				battle.can_act[int(a["unit"])] = true
		battle.defender_owner = int(b["defender_owner"])
		battle.attacker_side = int(b["attacker_side"])
		battle.battle_round = int(b["round"])
		battle.battle_phase = "%s's %s" % ["attacker" if b["attacker_turn"] else "defender", "strikes" if b["striking"] else "maneuver"]
		battle.defender_musters = Array(b["musters"])
	_update_panel()
	if lab and not in_battle and not strikes_held and not result_shown:
		_show_result()


func _status_text() -> String:
	var stage: String = state["stage"]
	if lab and not state.has("battle"):
		var alive := [false, false]
		for l in state["legions"]:
			if int(l["id"]) < 2:
				alive[int(l["id"])] = true
		var result: String = "both legions destroyed"
		if alive[0] != alive[1]:
			result = "the attacker wins, with %d points" % int(state["players"][0]["score"]) if alive[0] else "the defender wins, with %d points" % int(state["players"][1]["score"])
			if alive[1] and int(state["players"][1]["score"]) == 0:
				result = "the defender wins - the attacker ran out of time or took nothing with it"
		return "Battle over: %s" % result
	if _human_lost() and stage != "Over":
		return "Game over: you have been eliminated"
	if stage == "Over":
		var w := int(state["winner"])
		return "Game over: %s" % ("a draw" if w < 0 else PLAYER_NAME[w] + " wins")
	var actor := int(state["actor"])
	var who: String = "Dice" if actor < 0 else PLAYER_NAME[actor]
	var what: String = {
		"Setup": "divides the starting creatures", "Split": "may split legions", "Roll": "roll for movement",
		"Move": "moves (rolled %d)" % int(state["roll"]), "PickEngagement": "chooses an engagement",
		"Flee": "may flee", "AttackerConcede": "may concede", "DefenderConcede": "may concede",
		"Acquire": "may take an Angel", "Summon": "may summon an Angel", "Reinforce": "may reinforce", "Muster": "musters",
	}.get(stage, "")
	if stage == "Battle":
		var b: Dictionary = state["battle"]
		what = "%s, round %d: %s" % [b["terrain"], int(b["round"]), "strikes" if b["striking"] else "maneuvers"]
	return "Turn %d - %s %s" % [int(state["turn"]), who, what]


func _update_panel() -> void:
	status.text = _status_text()
	_show_scores()
	_show_known()
	var mine := _human_to_act() and not (lab and not state.has("battle"))  # a simulated battle ends there
	var shown: Array = []  # the actions that get a button
	var back_here := _mark_choices(mine, shown)
	# With a legion selected the suggestion on offer is the one for that legion, not the AI's next move overall.
	var focused: bool = mine and hint >= 0 and state["stage"] == "Move" and selected_legion >= 0
	var focus := _mark_hints(mine, focused)
	for child in buttons.get_children():
		child.queue_free()
	primary = Callable()
	_add_pause_buttons()
	if strikes_held:  # nothing else until they are cleared
		mine = false
		shown = []
	_add_advice(mine, focus, focused, back_here)
	_add_choices(mine, shown, focus, focused)
	# After the buttons, so that the decision itself is never scrolled out of sight.
	if state["stage"] in ["Flee", "AttackerConcede", "DefenderConcede"]:
		_build_engagement()
	if mine and versus >= 0 and selected_legion >= 0:
		_build_matchup()
	if mine and game.undo_depth() > 0:
		var back := Button.new()
		back.text = "Undo last   (Ctrl+Z)"
		back.pressed.connect(_undo)
		buttons.add_child(back)
		if game.undo_depth() > 1:
			var back_all := Button.new()
			back_all.text = "Undo all %d" % game.undo_depth()
			back_all.pressed.connect(_undo.bind(true))
			buttons.add_child(back_all)
	if mine and (selected_legion >= 0 or selected_unit >= 0 or not narrowed.is_empty()):
		var cancel := Button.new()
		cancel.text = "Cancel selection   (Esc)"
		cancel.pressed.connect(func() -> void:
			_deselect()
			_update_panel())
		buttons.add_child(cancel)
	_update_inspector()
	board.queue_redraw()
	battle.queue_redraw()


# The players' table: points, Titan, legions and creatures.
func _show_scores() -> void:
	var text := "[table=5]"
	for head in ["", "Points", "Titan", "Legions", "Creatures"]:
		text += "[cell][color=#a89f8c]%s   [/color][/cell]" % head
	for p in state["players"].size():
		var pl: Dictionary = state["players"][p]
		var legions := 0
		var creatures := 0
		for l in state["legions"]:
			if int(l["owner"]) == p:
				legions += 1
				creatures += int(l["height"])
		var name := "%s[color=#%s]■ %s[/color]%s   " % ["▸ " if int(state["mover"]) == p else "   ", PLAYER_COLOR[p].to_html(false), PLAYER_NAME[p], " (you)" if humans[p] else ""]
		if not pl["alive"]:
			text += "[cell][color=#777777]   ■ %s[/color][/cell][cell][color=#777777]out[/color][/cell][cell][/cell][cell][/cell][cell][/cell]" % PLAYER_NAME[p]
			continue
		text += "[cell]%s[/cell][cell]%d[/cell][cell]%d[/cell][cell]%d[/cell][cell]%d[/cell]" % [name, int(pl["score"]), int(pl["titan_power"]), legions, creatures]
	text += "[/table]"
	players_box.text = text


# What each legion has been seen to muster: the last round's on the board
# and in the list, all of it when contents are hidden.
func _show_known() -> void:
	var count: int = state["players"].size()
	var round_start: int = int(state["turn"]) - count
	board.recent.clear()
	board.known.clear()
	board.guess.clear()
	board.hidden_owner.clear()
	if not open_box.button_pressed:
		for p in count:
			if not humans[p]:
				board.hidden_owner[p] = true
	# What is known of each legion comes from the engine side. A legion
	# about to fight one of yours has been shown to you whole.
	var facing: Array = []
	for id in [int(state["attacker"]), int(state["defender"])]:
		for l in state["legions"]:
			if int(l["id"]) == id and humans[int(l["owner"])]:
				facing = [int(state["attacker"]), int(state["defender"])]
	for l in state["legions"]:
		board.known[int(l["id"])] = l["creatures"] if facing.has(int(l["id"])) else l["known"]
		board.guess[int(l["id"])] = [] if facing.has(int(l["id"])) else l["guess"]
	for l in state["legions"]:
		var id := int(l["id"])
		if not seen.has(id):
			continue
		for entry in seen[id]:
			if int(entry["turn"]) > round_start:
				board.recent[id] = entry["creature"]


# Lights up what the player to act can click, and puts into `shown` the actions
# that get a button. Says whether the selected legion can move round and end
# in the land it stands in.
func _mark_choices(mine: bool, shown: Array) -> bool:
	board.highlight.clear()
	board.hint_legion = -1
	board.notes.clear()
	board.muster_hint.clear()
	board.selected_legion = selected_legion
	battle.highlight_hexes.clear()
	battle.highlight_units.clear()
	battle.selected_unit = selected_unit
	# Hints for the creature selected: where the AI would move it, or whom it would strike with it, in blue.
	battle.hint_hex = int(battle_moves.get(selected_unit, -1)) if selected_unit >= 0 else -1
	battle.hold_slots = Array(battle_hold["slots"]) if not battle_hold.is_empty() and _human_to_act() else []
	battle.hint_unit = -1
	if hint >= 0 and selected_unit >= 0 and actions[hint]["kind"] == "Strike" and int(actions[hint]["unit"]) == selected_unit:
		battle.hint_unit = int(actions[hint]["target"])
	var back_here := false  # the selected legion can move round and end in the land it stands in
	if mine and state["stage"] == "Setup":  # no legions yet: show where this player starts
		var label := int(state["players"][int(state["actor"])]["tower"])
		for i in board.lands.size():
			if int(board.lands[i]["label"]) == label:
				board.highlight[i] = Color.WHITE
				board.notes[i] = "You start here"
	if mine:
		for i in actions.size():
			var a: Dictionary = actions[i]
			var kind: String = a["kind"]
			if not narrowed.is_empty():
				if narrowed.has(i):
					shown.append(i)
				continue
			if kind == "Split" or kind == "InitialSplit":
				# Put together in the split editor, not picked from a list.
				if kind == "Split" and selected_legion < 0:
					board.highlight[_land_of(int(a["legion"]))] = Color(1, 1, 1, 0.9)
				continue
			if kind == "Move" or (kind == "Muster" and state["stage"] == "Muster"):
				if int(a["legion"]) == selected_legion:
					if kind == "Move":
						board.highlight[int(a["land"])] = Color("ff3b30") if a["attack"] else Color("fff23a")
						if int(a["land"]) == _land_of(selected_legion):  # round a circle and back: easy to miss under the marker
							board.notes[int(a["land"])] = "↺ can end here"
							back_here = true
						if a.has("win"):  # hints: the estimated chance of winning the attack
							# The odds, not advice (the star is the advice): with the Titan in it, also how often the game is lost there.
							board.notes[int(a["land"])] = "win %d%%" % int(round(100.0 * float(a["win"])))
							if float(a["titan_dies"]) > 0.005:
								board.notes[int(a["land"])] += ", Titan dies %d%%" % int(round(100.0 * float(a["titan_dies"])))
						if not a["musters"].is_empty():
							board.muster_hint[int(a["land"])] = a["musters"]
					else:
						shown.append(i)
				elif selected_legion < 0:
					board.highlight[_land_of(int(a["legion"]))] = Color(1, 1, 1, 0.9)
			elif kind == "Engage":
				board.highlight[int(a["land"])] = Color("ff3b30")
				shown.append(i)
			elif kind == "BattleMove" or kind == "Strike":
				if int(a["unit"]) == selected_unit:
					if kind == "BattleMove":
						battle.highlight_hexes[int(a["target"])] = Color("fff23a")
					else:
						battle.highlight_units[int(a["target"])] = Color("ff3b30")
				elif selected_unit < 0:
					battle.highlight_units[int(a["unit"])] = Color(1, 1, 1, 0.95)
			elif kind == "Carry":
				battle.highlight_units[int(a["target"])] = Color("ff3b30")
				shown.append(i)
			else:
				shown.append(i)
	return back_here


# Hints on the board. For the legion selected: the best place for it, starred.
# If the AI's overall choice is a move of this legion, that is the place;
# otherwise the same lookahead is asked about this legion alone. Returns the
# action suggested (-1: none).
func _mark_hints(mine: bool, focused: bool) -> int:
	var focus := hint
	board.hint_moves = []
	if mine and hint >= 0 and state["stage"] == "Move" and actions[hint]["kind"] == "Move":  # none once it would end the movement
		# The legions the AI would move, numbered in its order: its next move first, then by what each stands to gain.
		if move_order == null:
			move_order = [{"legion": int(actions[hint]["legion"]), "land": int(actions[hint]["land"])}]
			for m in game.move_order():
				if int(m["legion"]) != int(move_order[0]["legion"]):
					move_order.append(m)
		for n in move_order.size():
			if selected_legion < 0:  # with a legion selected its own lands and star are the picture
				board.hint_moves.append([_land_of(int(move_order[n]["legion"])), int(move_order[n]["land"]), n + 1])
	if mine and hint >= 0 and state["stage"] == "Move" and selected_legion >= 0:
		if not legion_hints.has(selected_legion):
			var overall: Dictionary = actions[hint]
			legion_hints[selected_legion] = hint if overall["kind"] == "Move" and int(overall["legion"]) == selected_legion else game.legion_hint(selected_legion)
		var best: int = legion_hints[selected_legion]
		if best >= 0:
			var land := int(actions[best]["land"])
			board.notes[land] = "★ " + String(board.notes.get(land, ""))
		focus = best
	return focus


# The buttons while play waits: a simulated battle that is over, strikes being read.
func _add_pause_buttons() -> void:
	if lab and not state.has("battle") and not strikes_held:
		var again := Button.new()
		again.text = "Fight it again"
		again.pressed.connect(func() -> void: _start_battle(lab_last, lab_who))
		_primary(again, func() -> void: _start_battle(lab_last, lab_who))
		buttons.add_child(again)
		var other := Button.new()
		other.text = "Choose another battle"
		other.pressed.connect(func() -> void: lab_dialog.popup_centered(Vector2i(1190, 900)))
		buttons.add_child(other)
	if strikes_held:
		var ok := Button.new()
		ok.text = "Clear the strikes"
		ok.pressed.connect(_dismiss_strikes)
		_primary(ok, _dismiss_strikes)
		buttons.add_child(ok)
		var note := Label.new()
		note.autowrap_mode = TextServer.AUTOWRAP_WORD_SMART
		note.text = "The strike phase is over. The slain are still shown, crossed out, where they fell. Look the strikes over, then click here or anywhere on the battlefield."
		note.modulate = Color(1, 1, 1, 0.7)
		buttons.add_child(note)


# What to click, and what the AI would do, in words.
func _add_advice(mine: bool, focus: int, focused: bool, back_here: bool) -> void:
	if mine and _hint() != "":
		var help := Label.new()
		help.autowrap_mode = TextServer.AUTOWRAP_WORD_SMART
		help.text = _hint()
		if back_here:
			help.text += " This legion can also move round and end in the land it stands in (marked ↺): click that land."
		help.modulate = Color(1, 1, 1, 0.7)
		buttons.add_child(help)
	if mine and focused:
		var own := Label.new()
		own.autowrap_mode = TextServer.AUTOWRAP_WORD_SMART
		own.modulate = Color("7df9ff")
		if focus >= 0:
			own.text = "AI suggests for this legion: %s (starred on the board)." % (String(actions[focus]["text"]).substr(0, 1).to_lower() + String(actions[focus]["text"]).substr(1))
		else:
			own.text = "AI suggests for this legion: leave it where it is."
		own.text += _order_text()
		buttons.add_child(own)
	elif mine and hint_pending:
		var thinking := Label.new()
		thinking.modulate = Color("7df9ff")
		thinking.text = "The AI is thinking about a suggestion..."
		buttons.add_child(thinking)
	elif mine and hint >= 0:
		var a: Dictionary = actions[hint]
		var advice := Label.new()
		advice.autowrap_mode = TextServer.AUTOWRAP_WORD_SMART
		advice.modulate = Color("7df9ff")
		advice.text = "AI suggests: " + String(a["text"])
		if a["kind"] in ["Move", "Split", "Muster"] and int(a["legion"]) >= 0:
			# Say which legion: two can share a land, above all after a split.
			var id := int(a["legion"])
			board.hint_legion = id
			var what: String = game.legion_summary(id)
			if a["kind"] == "Move":
				advice.text = "AI suggests: move the legion in %s with %s (ringed) %s" % [_land_label_of(id), what, String(a["text"]).substr(0, 1).to_lower() + String(a["text"]).substr(1)]
			elif a["kind"] == "Split":
				advice.text = "AI suggests: from the legion in %s with %s (ringed), split off %s. The rest stays." % [_land_label_of(id), what, ", ".join(a["part"])]
			else:
				advice.text += " - the legion with %s (ringed)" % what
			if state["stage"] == "Move" and selected_legion < 0:
				board.highlight[_land_of(id)] = Color("7df9ff")
			advice.text += _order_text()
		elif a["kind"] == "BattleMove" and selected_unit >= 0:
			# In a maneuver the advice is about the creature selected, so that words and blue hex agree.
			var mine_name := ""
			for u in state["battle"]["units"]:
				if int(u["id"]) == selected_unit:
					mine_name = u["creature"]
			if battle_moves.has(selected_unit):
				advice.text = "AI suggests: this %s to %s (outlined in blue)" % [mine_name, battle.hexes[int(battle_moves[selected_unit])]["label"]]
			else:
				advice.text = "AI suggests: leave this %s where it is" % mine_name
		elif a["kind"] == "DoneManeuver" and selected_unit >= 0 and not battle_moves.has(selected_unit):
			advice.text = "AI suggests: nothing more for this creature - it would end the maneuver"
		elif a["kind"] == "InitialSplit":
			advice.text = "AI suggests: with the Titan, %s; the rest with the Angel." % ", ".join(a["part"])
		elif a["kind"] == "DoneSplitting":
			advice.text = "AI suggests: no (more) splits."
		if state["stage"] == "Move" and selected_legion >= 0 and int(a.get("legion", -1)) != selected_legion:
			advice.text += "\nFor this legion the star marks where the AI would send it; no star: it would leave it."
		if state.has("battle") and not battle_hold.is_empty():
			# The plan is a position to stand in: say so, and why it is one.
			var slots: Array = Array(battle_hold["slots"])
			if slots.is_empty():
				advice.text += "\nIts plan is to hold a position that no enemy here can reach to strike."
			else:
				advice.text += "\nIts plan is to hold a position: at most %d of the enemy can strike it at once, from the hexes ringed in red, and it has the better of the blows there. Let them come." % int(battle_hold["engaged"])
		buttons.add_child(advice)


# A button for each action in `shown`, the AI's suggestion first and in gold;
# the split editor; a reinforcement or an Angel on offer.
func _add_choices(mine: bool, shown: Array, focus: int, focused: bool) -> void:
	if mine and state["stage"] == "Muster" and actions.any(func(a: Dictionary) -> bool: return a["kind"] == "Muster"):
		var all_button := Button.new()
		all_button.text = ("Muster as the AI suggests, every legion   (M)" if hints_box.button_pressed else "Muster the strongest for every legion   (M)")
		all_button.tooltip_text = "With AI hints on: the musters the AI would make. Without: the strongest creature on offer for each legion. Each can be undone until you end mustering."
		all_button.pressed.connect(_muster_all)
		buttons.add_child(all_button)
	# Musters: the strongest first - mustering up is the usual choice.
	shown.sort_custom(func(x: int, y: int) -> bool:
		var wx := int(actions[x].get("worth", -1))
		var wy := int(actions[y].get("worth", -1))
		return wx > wy if wx != wy else x < y)
	split_ready = false
	if mine and (state["stage"] == "Setup" or (state["stage"] == "Split" and selected_legion >= 0)):
		_build_split_editor()
	else:
		split_of = -1
	# With hints on, the AI's suggestion is always there to take, first and in gold,
	# even when it is about a legion or a creature that is not selected.
	if mine and focus >= 0 and not shown.has(focus):
		shown.insert(0, focus)
	var offer := -1  # the first reinforcement or Angel on offer
	for i in shown:
		if offer < 0 and actions[i]["kind"] in ["Reinforce", "BattleSummon"]:
			offer = i
	# Put to the player in a dialog of its own, once, as the maneuver begins (not to the click test).
	if mine and offer >= 0 and confirm_moves and state.has("battle"):
		var key := "%d/%d/%s" % [int(state["turn"]), int(state["battle"]["round"]), str(state["battle"]["attacker_turn"])]
		if key != offer_key:
			offer_key = key
			_offer(shown.filter(func(i: int) -> bool: return actions[i]["kind"] in ["Reinforce", "BattleSummon"]))
	for i in shown:
		var button := Button.new()
		button.text = _label(i)
		if i == focus:
			button.text = "★ " + button.text
		button.pressed.connect(_press.bind(i))
		# Space takes the AI's suggestion when hints are on; otherwise the
		# step that ends the phase, or the only choice.
		var take: bool = actions[i]["kind"] in ["Reinforce", "BattleSummon"] and i == offer  # nearly always wanted: it comes before ending
		if not split_ready and (i == focus or (focus < 0 and not focused and (take or (offer < 0 and (END_LABEL.has(actions[i]["kind"]) or shown.size() == 1))))):
			_primary(button, _press.bind(i))
		buttons.add_child(button)


# What a button says. The steps that end a phase are all named alike.
const END_LABEL := {"DoneSplitting": "End splitting", "DoneMoving": "End movement", "DoneMustering": "End mustering",
	"DoneManeuver": "End maneuver", "DoneStrikes": "End strikes"}

func _label(index: int) -> String:
	return END_LABEL.get(actions[index]["kind"], actions[index]["text"])


func _hint() -> String:
	match String(state["stage"]):
		"Split": return "Click a legion to split it. Splits can be undone until you end splitting."
		"Move": return "Click a legion, then a land ringed yellow (move) or red (attack); the creatures shown on a land are what it could muster there. Undo until you end movement."
		"Muster": return "Click a legion that moved to muster for it, or press M to muster for all."
		"PickEngagement": return "Choose the battle to fight next: click a land ringed red, or a button below."
		"Battle":
			var extra := ""
			for x in actions:  # easily missed among the buttons
				if x["kind"] == "BattleSummon":
					extra = "You have slain a creature: you may summon an Angel this maneuver, once in the battle - the button is below. "
				elif x["kind"] == "Reinforce":
					extra = "Round 4: you may muster a reinforcement this maneuver - the buttons are below. "
			for u in state["battle"]["units"]:
				if int(u["hex"]) < 0 and bool(u["attacker"]) == battle.acting_attacker and not state["battle"]["striking"] and int(state["battle"]["round"]) > 1:
					extra = "Your %s waits beside the field, by the ringed hexes: click it, then a hex outlined in yellow. Left there when the maneuver ends, it is lost. " % u["creature"]
			return "Click a creature, then a target ringed red." if state["battle"]["striking"] else extra + "Click a creature, then a hex ringed yellow. Undo (Ctrl+Z) until you end the maneuver."
	return ""


# The AI's order of moves in words, to go with the numbered arrows on the board.
func _order_text() -> String:
	if move_order == null or move_order.size() < 2:
		return ""
	var steps: Array = []
	for n in move_order.size():
		var to: Dictionary = board.lands[int(move_order[n]["land"])]
		steps.append("%d. the legion in %s to %s (%s)" % [n + 1, _land_label_of(int(move_order[n]["legion"])), str(to["label"]), to["terrain"]])
	return "\nIts order of moves (numbered arrows; a first look - click a legion for its considered move):\n" + "\n".join(steps)


func _land_of(legion: int) -> int:
	return int(_legion(legion).get("land", -1))


# The legions in the land last clicked, creature by creature.
func _update_inspector() -> void:
	for child in inspect_box.get_children():
		child.queue_free()
	var land := inspected_land
	if selected_legion >= 0:
		land = _land_of(selected_legion)
	if land < 0 or state.has("battle") or split_of != -1:  # the split editor shows the legion itself
		return
	for l in state["legions"]:
		if int(l["land"]) != land:
			continue
		var title := Label.new()
		var owner := int(l["owner"])
		title.text = "%s legion in %s%s%s" % [PLAYER_NAME[owner], str(board.lands[land]["label"]),
			"  (moved)" if l["moved"] else "", "   << SELECTED" if int(l["id"]) == selected_legion else ""]
		title.modulate = PLAYER_COLOR[owner].lightened(0.3) if int(l["id"]) == selected_legion else PLAYER_COLOR[owner]
		inspect_box.add_child(title)
		var chits := HBoxContainer.new()
		var listed: Array = l["creatures"]
		if board.hidden_owner.has(owner):
			listed = board.known.get(int(l["id"]), []).duplicate()
		for name in listed:
			var back := _chit(name, PLAYER_COLOR[owner])
			chits.add_child(back)
		if board.hidden_owner.has(owner) and listed.size() < int(l["height"]):
			var guessed: Array = board.guess.get(int(l["id"]), [])
			var unknown := Label.new()
			unknown.text = "  seen %d of %d; probably also:" % [listed.size(), int(l["height"])] if not guessed.is_empty() else "  + %d unseen" % (int(l["height"]) - listed.size())
			chits.add_child(unknown)
			for name in guessed:
				var back := _chit(name, PLAYER_COLOR[owner])
				back.modulate = Color(1, 1, 1, 0.5)
				back.tooltip_text = "A guess: not seen, but likely from what this player has shown and how legions are split"
				chits.add_child(back)
		inspect_box.add_child(chits)


func _matching(kind: String, key: String, value: int, key2 := "", value2 := -1) -> Array:
	var out: Array = []
	for i in actions.size():
		var a: Dictionary = actions[i]
		if a["kind"] == kind and int(a[key]) == value and (key2 == "" or int(a[key2]) == value2):
			out.append(i)
	return out


func _choose(candidates: Array) -> void:
	if candidates.size() == 1:
		_apply(candidates[0])
	elif candidates.size() > 1:
		narrowed = candidates
		_update_panel()


func _on_land_clicked(index: int) -> void:
	inspected_land = index
	if not _human_to_act():
		_update_panel()
		return
	narrowed.clear()
	if selected_legion >= 0:
		var moves := _matching("Move", "legion", selected_legion, "land", index)
		if not moves.is_empty():
			_choose(moves)
			return
	var engage := _matching("Engage", "land", index)
	if not engage.is_empty():
		_choose(engage)
		return
	# A legion of mine selected, then an enemy legion clicked: how would that battle go?
	if selected_legion >= 0:
		for l in state["legions"]:
			if int(l["land"]) == index and int(l["owner"]) != int(state["actor"]):
				versus = int(l["id"])
				_update_panel()
				return
	# Select a legion of mine here that can do something; click again for the next.
	var here: Array = []
	for l in state["legions"]:
		if int(l["land"]) != index:
			continue
		for a in actions:
			if int(a["legion"]) == int(l["id"]) and a["kind"] in ["Move", "Split", "Muster"]:
				here.append(int(l["id"]))
				break
	if here.is_empty():
		selected_legion = -1
	else:
		selected_legion = here[(here.find(selected_legion) + 1) % here.size()]
	_update_panel()


func _on_unit_clicked(id: int) -> void:
	if strikes_held:
		_dismiss_strikes()
		return
	if not _human_to_act():
		return
	narrowed.clear()
	var carry := _matching("Carry", "target", id)
	if not carry.is_empty():
		_choose(carry)
		return
	if selected_unit >= 0:
		var strikes := _matching("Strike", "unit", selected_unit, "target", id)
		if not strikes.is_empty():
			_choose(strikes)
			return
	var can_act := not _matching("BattleMove", "unit", id).is_empty() or not _matching("Strike", "unit", id).is_empty()
	selected_unit = id if can_act else -1
	_update_panel()


func _on_hex_clicked(index: int) -> void:
	if strikes_held:
		_dismiss_strikes()
		return
	if not _human_to_act() or selected_unit < 0:
		return
	_choose(_matching("BattleMove", "unit", selected_unit, "target", index))
