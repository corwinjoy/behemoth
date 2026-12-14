# The battle simulator's dialog: the battles that come with the game as cards,
# an editor for the player's own (kept in user://battles.json), and the line of
# text that is the battle. `fight` says which to start and who plays it.
extends AcceptDialog

signal fight(line: String, who: int)

const BoardView := preload("res://board_view.gd")
const Chit := preload("res://chit.gd")
const Marks := preload("res://marks.gd")

var colors: Array = []          # the attacker's and the defender's, set before the dialog enters the tree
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


func _ready() -> void:
	title = "Battle simulator"
	ok_button_text = "Fight this battle"
	min_size = Vector2(1190, 600)
	var box := VBoxContainer.new()
	add_child(box)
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
		var chit := Chit.of(name, Color(0.3, 0.3, 0.3))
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
	confirmed.connect(func() -> void: fight.emit(lab_text.text, lab_side.selected))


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
	var parsed := parse(b["line"])
	var terrain: String = String(parsed["terrain"]).capitalize()
	var card := PanelContainer.new()
	card.custom_minimum_size = Vector2(376, 150)
	card.mouse_default_cursor_shape = Control.CURSOR_POINTING_HAND
	card.gui_input.connect(func(event: InputEvent) -> void:
		if event is InputEventMouseButton and event.pressed and event.button_index == MOUSE_BUTTON_LEFT:
			_lab_pick(b)
			if event.double_click:
				hide()
				fight.emit(lab_text.text, lab_side.selected))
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
			var chit := Chit.of(String(name).capitalize(), colors[side])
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
static func parse(line: String) -> Dictionary:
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
	var parsed := parse(lab_text.text)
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
			var chit := Chit.of(name, colors[side])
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
	var parsed := parse(lab_text.text)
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
