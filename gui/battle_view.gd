# A battleland: 27 hexes with their hazards, and the creatures fighting on it.
extends Control

const Marks := preload("res://marks.gd")
const STRIKES_WIDTH := 380.0
# Which cells of a 3 by 3 grid (0..8, row by row) carry a spot, by face.
const PIPS := {1: [4], 2: [0, 8], 3: [0, 4, 8], 4: [0, 2, 6, 8], 5: [0, 2, 4, 6, 8], 6: [0, 2, 3, 5, 6, 8]}

signal hex_clicked(index: int)
signal unit_clicked(id: int)

const SQRT3 := 1.7320508
const HEX_COLOR := {
	"Plains": Color("dfe0b2"), "Tree": Color("3f7a3f"), "Brambles": Color("9ac46a"), "Drift": Color("e6f1f7"),
	"Volcano": Color("d9634a"), "Bog": Color("7c8c6a"), "Sand": Color("ecd28a"), "Tower": Color("c4c6cc"),
}
const SIDE_COLOR := [Color.TRANSPARENT, Color("9c6a3c"), Color("7a2f22"), Color("6b4a2a"), Color("2c2f36")]
const SIDE_NAME := ["", "dune", "cliff", "slope", "wall"]
# What each hazard does (docs/rules/RULES.md 8.5), for the note shown under the mouse.
const HEX_EFFECT := {
	"Tree": "Tree: nobody may enter, and flyers cannot land. Blocks line of fire.",
	"Brambles": "Bramble (natives: Gargoyle, Cyclops, Gorgon, Behemoth, Serpent): slows everyone else. A stranger striking or shooting a native here needs one more; a stranger striking out of bramble is at skill -1.",
	"Drift": "Drift (natives: Troll, Warbear, Giant, Colossus): slows everyone else, and a stranger standing here takes one hit at the start of each strike phase.",
	"Volcano": "Volcano: only a Dragon may enter. From here it strikes and shoots with two more dice, and shots at it need one more.",
	"Bog": "Bog (natives: Ogre, Troll, Ranger, Wyvern, Hydra): nobody else may enter, and other flyers cannot land.",
	"Sand": "Sand (natives: Lion, Griffon, Hydra): slows everyone else on foot.",
	"Tower": "Tower: the high ground inside the walls.",
}
const SIDE_EFFECT := ["",
	"Dune on its edge (natives: Lion, Griffon, Hydra): a native striking down across it rolls two more dice; a stranger striking up rolls one fewer. A shot may cross one dune only if the shooter or the target stands in the dune's hex, two only if each stands in one.",
	"Cliff on its edge: cannot be crossed on foot or struck across - creatures either side are not in contact. A shot may cross it only from or to the hex atop it, and then any number of slopes besides; a creature at its foot does not block that shot.",
	"Slope on its edge (natives: Ogre, Lion, Minotaur, Unicorn, Dragon, Colossus): slows strangers on foot going up; a native striking down rolls one more die; a stranger striking up is at skill -1. A shot may cross one or two slopes only if the shooter or the target stands atop one of them, three only if both do.",
	"Wall on its edge: slows creatures on foot going up; striking down is at skill +1, striking up at skill -1, and shots lose skill for each wall crossed going up."]
const PLAYER_COLOR := [Color("d64545"), Color("3f74d1"), Color("3fa35a"), Color("d6ac2f"), Color("707070"), Color("8a5a36")]

var hexes: Array = []
var units: Array = []
var attacker_owner := 0
var defender_owner := 1
var attacker_side := 3
var highlight_hexes: Dictionary = {}
var highlight_units: Dictionary = {}
var hover_hex := -1
var acting_attacker := true   # whose creatures are being moved or are striking now
var striking := false
var battle_round := 0            # the battle's round, 1 to 7; 0: not shown
var battle_phase := ""          # whose phase of the round it is: "defender's maneuver", "attacker's strikes"
var defender_musters: Array = []  # what the defender could muster in round 4 of this battle
var can_act: Dictionary = {}  # unit id -> true: it still has a move or a strike to make
var hint_hex := -1    # where the AI would move the selected creature
var hold_slots: Array = []  # with the AI's plan to hold a position: the hexes it could be struck from
var hint_unit := -1   # whom it would strike with it
var strikes: Array = []   # this phase's strikes, for _draw_strikes
var selected_unit := -1
var _centers: Array = []
var _radius := 40.0
var _unit_rects: Dictionary = {}
var _textures: Dictionary = {}


func _ready() -> void:
	resized.connect(_layout)


func set_hexes(h: Array) -> void:
	hexes = h
	_layout()


func _texture(path: String) -> Texture2D:
	if not _textures.has(path):
		_textures[path] = load(path) if ResourceLoader.exists(path) else null
	return _textures[path]


func _layout() -> void:
	if hexes.is_empty():
		return
	var raw: Array = []
	var lo := Vector2(INF, INF)
	var hi := Vector2(-INF, -INF)
	for h in hexes:
		var col := int(h["col"])
		var p := Vector2(col * 1.5, (int(h["row"]) + 0.5 * (col & 1)) * SQRT3)
		raw.append(p)
		lo = lo.min(p)
		hi = hi.max(p)
	var span := hi - lo + Vector2(2, SQRT3)
	# Room is left above and below for creatures that have yet to enter.
	# The right-hand strip is kept for the strike list when there is the width.
	var room := Vector2(size.x - (STRIKES_WIDTH + 12.0 if size.x > 800.0 else 0.0), size.y)
	_radius = min(room.x / (span.x + 0.5), (room.y * 0.74) / span.y)
	var origin := (room - (hi - lo) * _radius) / 2.0 - lo * _radius
	_centers.clear()
	for p in raw:
		_centers.append(origin + p * _radius)
	queue_redraw()


# The hexes a side comes on by (the engine's kEntryHexes), per entry side.
const ENTRY_HEXES := [[12, 18, 23], [23, 24, 25, 26], [26, 22, 17], [17, 11, 6, 2], [2, 1, 0], [0, 3, 7, 12]]

# Where creatures still waiting come on: their side's entry hexes ringed in
# its colour, each with an arrow pointing in from outside the field.
func _draw_entry(entry: Array, color: Color, arrows: bool = true) -> void:
	if _centers.size() < 27:
		return
	var middle := Vector2.ZERO
	for c in _centers:
		middle += Vector2(c) / _centers.size()
	var bright := color.lightened(0.25)
	for h in entry:
		var centre: Vector2 = _centers[h]
		var ring := PackedVector2Array()
		for k in 7:
			ring.append(centre + (_corner(centre, k % 6) - centre) * 0.9)
		draw_polyline(ring, Color(0, 0, 0, 0.7), 8.0, true)
		draw_polyline(ring, bright, 5.0, true)
		if not arrows:
			continue
		var out := (centre - middle).normalized()
		var across := Vector2(-out.y, out.x)
		var tip := centre + out * _radius * 0.95
		var tail := centre + out * _radius * 1.7
		draw_line(tail, tip + out * _radius * 0.2, bright, _radius * 0.16, true)
		draw_colored_polygon(PackedVector2Array([tip, tip + out * _radius * 0.38 + across * _radius * 0.26, tip + out * _radius * 0.38 - across * _radius * 0.26]), bright)


func _corner(center: Vector2, k: int) -> Vector2:
	# Flat-topped hexagon; corner 0 is the left end of the top side.
	return center + Vector2(cos(deg_to_rad(-120 + 60 * k)), sin(deg_to_rad(-120 + 60 * k))) * _radius


# One hexside hazard, from corner a to corner b of the hex centred at `centre` (its high side).
func _draw_side(a: Vector2, b: Vector2, centre: Vector2, kind: int, r: float) -> void:
	var along := (b - a).normalized()
	var out := ((a + b) / 2.0 - centre).normalized()
	var length := a.distance_to(b)
	var color: Color = SIDE_COLOR[kind]
	if kind == 3:      # slope: hatching
		draw_line(a, b, color, max(2.0, r * 0.035), true)
		var n := 9
		for t in n:
			var p := a + along * length * (t + 0.5) / n
			draw_line(p, p + out * r * 0.13, color, max(1.5, r * 0.03), true)
	elif kind == 2:    # cliff: teeth
		draw_line(a, b, color, max(3.0, r * 0.05), true)
		var n := 5
		for t in n:
			var p := a + along * length * (t + 0.5) / n
			var half := length / n * 0.42
			draw_colored_polygon(PackedVector2Array([p - along * half, p + along * half, p + out * r * 0.17]), color)
	elif kind == 1:    # dune: two rows of dots
		draw_line(a, b, color, max(2.0, r * 0.035), true)
		var n := 9
		for t in n:
			var p := a + along * length * (t + 0.5) / n
			draw_circle(p + out * r * 0.07, r * 0.035, color, true, -1.0, true)
			if t < n - 1:
				draw_circle(p + along * length / n * 0.5 + out * r * 0.14, r * 0.028, color, true, -1.0, true)
	else:              # wall: battlements
		draw_line(a, b, color, max(4.0, r * 0.07), true)
		var n := 5
		for t in n:
			var p := a + along * length * (t + 0.5) / n
			var half := length / n * 0.27
			draw_colored_polygon(PackedVector2Array([p - along * half, p + along * half, p + along * half + out * r * 0.12, p - along * half + out * r * 0.12]), color)


# What the signs on this battlefield mean: only those that are on it.
# The clock: seven rounds, the one being played in gold, those gone dimmed.
# The defender's muster comes in round 4; after round 7 the attacker is lost.
func _a(creature: String) -> String:
	return ("an " if creature.left(1) in "AEIOU" else "a ") + creature


func _draw_rounds(font: Font) -> void:
	if battle_round <= 0:
		return
	var box := 30.0
	var gold := Color("d6a53a")
	for n in range(1, 8):
		var r := Rect2(8.0 + (n - 1) * (box + 4.0), 30.0, box, box)
		draw_rect(r, gold if n == battle_round else Color(0.08, 0.08, 0.1, 0.85))
		if n == 4 and battle_round <= 4 and not defender_musters.is_empty():  # the round the defender musters in
			draw_rect(r, Color("7df9ff"), false, 2.0)
		var ink := Color("1d1710") if n == battle_round else Color(1, 1, 1, 0.3 if n < battle_round else 0.9)
		draw_string(font, r.position + Vector2(0, 22), str(n), HORIZONTAL_ALIGNMENT_CENTER, box, 18, ink)
	var note := "Round %d of 7, %s. " % [battle_round, battle_phase]
	if battle_round <= 4 and defender_musters.is_empty():
		note += "The defender has nothing to muster on this ground."
	elif battle_round < 4:
		note += "The defender may muster %s in round 4." % " or ".join(defender_musters.map(_a))
	elif battle_round == 4:
		note += "The defender may muster %s now." % " or ".join(defender_musters.map(_a))
	elif battle_round == 7:
		note += "The attacker's last."
	else:
		note += "The attacker has until the end of round 7."
	var at := Vector2(8.0, 80.0)
	draw_string_outline(font, at, note, HORIZONTAL_ALIGNMENT_LEFT, -1, 14, 4, Color(0, 0, 0, 0.8))
	draw_string(font, at, note, HORIZONTAL_ALIGNMENT_LEFT, -1, 14, Color("ece3cf"))


func _draw_legend(font: Font) -> void:
	var hazards: Array = []
	var edges: Array = []
	var heights := false
	for h in hexes:
		if h["terrain"] != "Plains" and h["terrain"] != "Tower" and not hazards.has(h["terrain"]):
			hazards.append(h["terrain"])
		if int(h["elevation"]) > 0:
			heights = true
		for side in h["sides"]:
			if int(side) != 0 and not edges.has(int(side)):
				edges.append(int(side))
	edges.sort()
	var rows: int = hazards.size() + edges.size() + (1 if heights else 0)
	if rows == 0:
		return
	var line := 30.0
	var box := Rect2(8.0, 96.0, 168.0, rows * line + 26.0)
	draw_rect(box, Color(0.08, 0.08, 0.1, 0.85))
	draw_string(font, box.position + Vector2(8, 17), "Legend (hover a hex)", HORIZONTAL_ALIGNMENT_LEFT, -1, 12, Color(1, 1, 1, 0.7))
	var y := box.position.y + 26.0
	for name in hazards:
		var swatch := Rect2(box.position.x + 8, y, 34, line - 4)
		draw_rect(swatch, HEX_COLOR.get(name, Color.GRAY))
		var art := _texture("res://assets/hazards/%s_Hazard.png" % name)
		if art:
			draw_texture_rect_region(art, swatch, Rect2(art.get_width() * 0.25, art.get_height() * 0.25, art.get_width() * 0.5, art.get_height() * 0.4), Color(1, 1, 1, 0.9))
		draw_string(font, Vector2(box.position.x + 50, y + 18), name, HORIZONTAL_ALIGNMENT_LEFT, -1, 14, Color.WHITE)
		y += line
	for kind in edges:
		var swatch := Rect2(box.position.x + 8, y, 34, line - 4)
		draw_rect(swatch, HEX_COLOR["Plains"])
		_draw_side(swatch.position + Vector2(2, 9), swatch.position + Vector2(32, 9), swatch.position + Vector2(17, -40), kind, 62.0)
		draw_string(font, Vector2(box.position.x + 50, y + 18), "%s (high side above)" % String(SIDE_NAME[kind]).capitalize(), HORIZONTAL_ALIGNMENT_LEFT, -1, 13, Color.WHITE)
		y += line
	if heights:
		for step in 3:
			draw_rect(Rect2(box.position.x + 8 + step * 11.5, y, 11.5, line - 4), HEX_COLOR["Plains"].darkened(0.08 * step))
		draw_string(font, Vector2(box.position.x + 50, y + 18), "Darker: higher", HORIZONTAL_ALIGNMENT_LEFT, -1, 13, Color.WHITE)


# The strikes of this phase, newest last: who struck whom, what was needed
# and why, and the dice, with the hits ringed in red.
# What the ground under the mouse does.
func _draw_hover(font: Font) -> void:
	if hover_hex < 0 or hover_hex >= hexes.size():
		return
	var h: Dictionary = hexes[hover_hex]
	var lines: Array = []
	if HEX_EFFECT.has(h["terrain"]):
		lines.append(HEX_EFFECT[h["terrain"]])
	if int(h["elevation"]) > 0 and h["terrain"] != "Tree":
		lines.append("Height %d. Height itself does not stop a shot - slopes and cliffs do - but a creature in the way blocks one unless it stands lower than both shooter and target." % int(h["elevation"]))
	var seen_sides: Dictionary = {}
	for side in h["sides"]:
		if int(side) != 0 and not seen_sides.has(side):
			seen_sides[side] = true
			lines.append(SIDE_EFFECT[int(side)])
	if lines.is_empty():
		lines.append("Open ground: no effect.")
	var text := "%s  -  %s" % [h["label"], "\n".join(lines)]
	# In the strip beside the map, at its foot (the strikes are listed from its top).
	var width: float = STRIKES_WIDTH if size.x > 800.0 else min(620.0, size.x - 24.0)
	var box := font.get_multiline_string_size(text, HORIZONTAL_ALIGNMENT_LEFT, width - 16.0, 14)
	var at := Vector2(size.x - width - 8.0, size.y - box.y - 24.0)
	draw_rect(Rect2(at, Vector2(width, box.y + 12.0)), Color(0.08, 0.08, 0.1, 0.93))
	draw_rect(Rect2(at, Vector2(width, box.y + 12.0)), Color(1, 1, 1, 0.5), false, 1.0)
	draw_multiline_string(font, at + Vector2(8, 20), text, HORIZONTAL_ALIGNMENT_LEFT, width - 16.0, 14, -1, Color.WHITE)
	var ring := PackedVector2Array()
	for k in 7:
		ring.append(_corner(_centers[hover_hex], k % 6))
	draw_polyline(ring, Color(1, 1, 1, 0.55), 2.0, true)


func _draw_strikes(font: Font) -> void:
	if strikes.is_empty():
		return
	var die := 32.0
	var line := 20.0
	var width := STRIKES_WIDTH
	var x := size.x - width - 8.0
	var y := 8.0
	for s in strikes:
		# Dice keep one size; more than fit in a row go on to the next.
		var step := die + 6.0
		var per_row: int = max(1, int((width - 120.0) / step))
		var dice_rows: int = (s["faces"].size() + per_row - 1) / per_row if s.has("faces") else 0
		var rows: int = 2 + (1 if s["why"] != "" else 0)
		var h: float = rows * line + (max(1, dice_rows) * step + 8.0 if s.has("faces") else 6.0)
		draw_rect(Rect2(x, y, width, h), Color(0.08, 0.08, 0.1, 0.9))
		draw_rect(Rect2(x, y, width, h), PLAYER_COLOR[int(s["owner"]) % 6], false, 2.0)
		var ty := y + line - 3.0
		draw_string(font, Vector2(x + 8, ty), s["title"], HORIZONTAL_ALIGNMENT_LEFT, width - 16, 15, Color.WHITE)
		ty += line
		draw_string(font, Vector2(x + 8, ty), s["need"], HORIZONTAL_ALIGNMENT_LEFT, width - 16, 15, Color("ffe08a"))
		if s["why"] != "":
			ty += line
			draw_string(font, Vector2(x + 8, ty), s["why"], HORIZONTAL_ALIGNMENT_LEFT, width - 16, 13, Color(1, 1, 1, 0.7))
		if s.has("faces"):
			var faces: Array = s["faces"]
			var d := die
			for k in faces.size():
				var cell := Rect2(x + 9 + (k % per_row) * step, ty + 9.0 + (k / per_row) * step, d, d)
				var hit: bool = int(faces[k]) >= int(s["number"])
				draw_rect(cell, Color(0.98, 0.98, 0.96) if hit else Color(0.7, 0.7, 0.7))
				draw_rect(cell, Color(0, 0, 0, 0.55), false, 1.0)
				if hit:
					draw_rect(cell.grow(2.5), Color("ff2d20"), false, 2.5)
				# Pips as on a die: the usual spots of a 3 by 3 grid, round and smooth.
				for spot in PIPS[int(faces[k])]:
					var at := cell.position + Vector2(d * (0.25 + 0.25 * (int(spot) % 3)), d * (0.25 + 0.25 * (int(spot) / 3)))
					draw_circle(at, d * 0.085, Color(0.05, 0.05, 0.05), true, -1.0, true)
			draw_string(font, Vector2(x + width - 104, ty + 8.0 + die - 6.0), s["result"], HORIZONTAL_ALIGNMENT_LEFT, -1, 16, Color("ff6b5e") if int(s["hits"]) > 0 else Color(1, 1, 1, 0.7))
		y += h + 6.0


func _draw_unit(u: Dictionary, rect: Rect2, font: Font) -> void:
	var owner := attacker_owner if u["attacker"] else defender_owner
	draw_rect(rect, PLAYER_COLOR[owner % 6])
	var tex := _texture("res://assets/creatures/%s.png" % u["creature"])
	if tex:
		draw_texture_rect(tex, rect.grow(-rect.size.x * 0.09), false)
	var id := int(u["id"])
	var border: Color = Color(0, 0, 0, 0.9)
	if id == selected_unit:
		border = Color.WHITE
	elif highlight_units.has(id):
		border = highlight_units[id]
	draw_rect(rect, border, false, 4.0 if (id == selected_unit or highlight_units.has(id)) else 1.5)
	if id == hint_unit:
		draw_rect(rect.grow(6.0), Color("2f8dff"), false, 5.0)
	Marks.band(self, rect, int(u["power"]), int(u["skill"]), bool(u.get("flies", false)), bool(u.get("rangestrikes", false)), font)
	if int(u["hits"]) > 0:
		# Hits taken, in a red disc on the corner, as hit markers are laid on
		# the counter in the board game; a slain creature is crossed out (it
		# stays, and may still strike back, until the phase ends).
		var r := rect.size.x * 0.21
		var c := rect.position + Vector2(rect.size.x - r * 0.8, r * 0.8)
		draw_circle(c, r, Color("c01818"), true, -1.0, true)
		draw_arc(c, r, 0, TAU, 24, Color.WHITE, 2.0, true)
		var t := str(int(u["hits"]))
		var tw := font.get_string_size(t, HORIZONTAL_ALIGNMENT_LEFT, -1, int(r * 1.5)).x
		draw_string(font, c + Vector2(-tw / 2.0, r * 0.52), t, HORIZONTAL_ALIGNMENT_LEFT, -1, int(r * 1.5), Color.WHITE)
		if int(u["hits"]) >= int(u["power"]):
			draw_line(rect.position, rect.end, Color("ff2d20"), 4.0, true)
			draw_line(Vector2(rect.end.x, rect.position.y), Vector2(rect.position.x, rect.end.y), Color("ff2d20"), 4.0, true)
	# Whose turn it is to do something: a creature with a move or strike still
	# to make has a bright frame; one that has moved or struck is greyed.
	if bool(u["attacker"]) == acting_attacker:
		if can_act.has(id):
			if id != selected_unit:
				draw_rect(rect.grow(3.0), Color("ffffff"), false, 3.0)
		elif (striking and u["struck"]) or (not striking and u["moved"]):
			draw_rect(rect, Color(0.1, 0.1, 0.12, 0.55))
			var done := "struck" if striking else "moved"
			var dw := font.get_string_size(done, HORIZONTAL_ALIGNMENT_LEFT, -1, int(rect.size.y * 0.2)).x
			draw_string(font, rect.position + Vector2((rect.size.x - dw) / 2.0, rect.size.y * 0.5), done, HORIZONTAL_ALIGNMENT_LEFT, -1, int(rect.size.y * 0.2), Color(1, 1, 1, 0.9))
	_unit_rects[id] = rect


func _draw() -> void:
	if _centers.is_empty():
		return
	var font := get_theme_default_font()
	_unit_rects.clear()
	for i in hexes.size():
		var h: Dictionary = hexes[i]
		var poly := PackedVector2Array()
		for k in 6:
			poly.append(_corner(_centers[i], k))
		var color: Color = HEX_COLOR.get(h["terrain"], Color.GRAY)
		draw_colored_polygon(poly, color.darkened(0.08 * int(h["elevation"])))
		var outline := poly.duplicate()
		outline.append(poly[0])
		draw_polyline(outline, Color(0, 0, 0, 0.5), 1.5, true)
		if highlight_hexes.has(i):
			draw_polyline(outline, highlight_hexes[i], 6.0, true)
		if hold_slots.has(i):
			draw_arc(_centers[i], _radius * 0.62, 0, TAU, 32, Color(0.95, 0.25, 0.2, 0.85), 3.0, true)
		if i == hint_hex:
			var inner := PackedVector2Array()
			for p in outline:
				inner.append(p.lerp(_centers[i], 0.12))
			draw_polyline(inner, Color("2f8dff"), 7.0, true)
		# The hazard's own pattern, as drawn on the printed battlelands (Colossus' artwork).
		var art := _texture("res://assets/hazards/%s_Hazard.png" % h["terrain"])
		if art:
			var wide := _radius * 2.0
			var high := wide * art.get_height() / art.get_width()
			draw_texture_rect(art, Rect2(_centers[i] - Vector2(wide, high) / 2.0, Vector2(wide, high)), false, Color(1, 1, 1, 0.85))
		var fs := int(_radius * 0.2)
		draw_string_outline(font, _centers[i] + Vector2(-_radius * 0.45, -_radius * 0.62), str(h["label"]), HORIZONTAL_ALIGNMENT_LEFT, -1, fs, 3, Color(1, 1, 1, 0.6))
		draw_string(font, _centers[i] + Vector2(-_radius * 0.45, -_radius * 0.62), str(h["label"]), HORIZONTAL_ALIGNMENT_LEFT, -1, fs, Color(0, 0, 0, 0.7))
	# Hexside hazards belong to the hex on their high side, and are drawn from
	# its edge outwards in the board's own signs: hatching for a slope, teeth
	# for a cliff, dots for a dune, battlements for a wall.
	for i in hexes.size():
		var sides: PackedInt32Array = hexes[i]["sides"]
		for k in 6:
			if sides[k] != 0:
				_draw_side(_corner(_centers[i], k), _corner(_centers[i], (k + 1) % 6), _centers[i], sides[k], _radius)
	_draw_rounds(font)
	_draw_legend(font)
	var chit := _radius * 1.05
	var waiting := [[], []]
	for u in units:
		if int(u["hex"]) >= 0:
			_draw_unit(u, Rect2(_centers[int(u["hex"])] - Vector2(chit, chit) / 2.0, Vector2(chit, chit)), font)
		else:
			waiting[0 if u["attacker"] else 1].append(u)
	# Creatures still to come on wait in a row, above or below the field:
	# each side on the side of the field it comes on by.
	var entry_y := [0.0, 0.0]
	for side in 2:
		var hexes_in: Array = ENTRY_HEXES[attacker_side if side == 0 else (attacker_side + 3) % 6]
		for h in hexes_in:
			entry_y[side] += _centers[h].y / hexes_in.size() if _centers.size() > h else 0.0
	for side in 2:
		var row: Array = waiting[side]
		var above: bool = entry_y[side] < entry_y[1 - side]
		for n in row.size():
			var x := size.x / 2.0 + (n - (row.size() - 1) / 2.0) * chit * 1.1 - chit / 2.0
			var y := 26.0 if above else size.y - chit - 6.0
			_draw_unit(row[n], Rect2(Vector2(x, y), Vector2(chit, chit)), font)
		if not row.is_empty():
			var color: Color = PLAYER_COLOR[(attacker_owner if side == 0 else defender_owner) % 6]
			var text: String = "%s, to come on by the ringed hexes" % ("Attacker" if side == 0 else "Defender")
			# A Tower's defender does not come on: in the first round it is set up anywhere inside the walls (rule 10.2).
			var walled: Array = []
			for h in hexes.size():
				if side == 1 and battle_round == 1 and hexes[h]["terrain"] == "Tower":
					walled.append(h)
			if walled.is_empty():
				_draw_entry(ENTRY_HEXES[attacker_side if side == 0 else (attacker_side + 3) % 6], color)
			else:
				_draw_entry(walled, color, false)
				text = "Defender, to be set up on any of the ringed hexes inside the walls"
			draw_string(font, Vector2(12, 18.0 if above else size.y - chit - 14.0), text, HORIZONTAL_ALIGNMENT_LEFT, -1, 15, Color(1, 1, 1, 0.8))
	_draw_strikes(font)
	_draw_hover(font)


func _gui_input(event: InputEvent) -> void:
	if event is InputEventMouseMotion:
		var over := -1
		for i in _centers.size():
			if event.position.distance_to(_centers[i]) < _radius * 0.86:
				over = i
		if over != hover_hex:
			hover_hex = over
			queue_redraw()
	if event is InputEventMouseButton and event.pressed and event.button_index == MOUSE_BUTTON_LEFT:
		for id in _unit_rects:
			if _unit_rects[id].has_point(event.position):
				unit_clicked.emit(id)
				return
		for i in _centers.size():
			if event.position.distance_to(_centers[i]) < _radius * 0.86:
				hex_clicked.emit(i)
				return
		hex_clicked.emit(-1)  # empty ground or the strike list: still a click
