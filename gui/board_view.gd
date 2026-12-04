# The masterboard: 96 lands, their signs, and the legions on them.
extends Control

const Marks := preload("res://marks.gd")

signal land_clicked(index: int)
signal land_inspected(index: int)  # right click: look, don't act

const SQRT3 := 1.7320508
const TERRAIN_COLOR := {
	"Brush": Color("7fbf5a"), "Desert": Color("e8a94f"), "Hills": Color("b08a5a"), "Jungle": Color("3f9a52"),
	"Marsh": Color("c9a36e"), "Mountains": Color("d06456"), "Plains": Color("ecd96a"), "Swamp": Color("5f8fd0"),
	"Tower": Color("b9bcc4"), "Tundra": Color("a9d6ea"), "Woods": Color("9aa857"),
}
const PLAYER_COLOR := [Color("d64545"), Color("3f74d1"), Color("3fa35a"), Color("d6ac2f"), Color("3a3a3a"), Color("8a5a36")]
const MARKER_SET := ["Rd", "Bu", "Gr", "Gd", "Bk", "Br"]

var lands: Array = []          # from Behemoth.lands()
var legions: Array = []        # from state()["legions"]
var highlight: Dictionary = {} # land index -> Color
var selected_legion := -1
var muster_hint: Dictionary = {}  # land index -> names of what the selected legion could muster there
var hover_land := -1
var muster_chart: Dictionary = {} # terrain -> steps, to show under the land the mouse is over
var hint_legion := -1             # the legion the AI's suggestion is about: its marker is ringed
var hint_moves: Array = []          # [from land, to land, number]: the same moves, drawn as arrows
var notes: Dictionary = {}        # land index -> short text drawn on it (hints: odds of an attack, the AI's pick)
var pinned_land := -1             # contents stay shown here (right click)
var recent: Dictionary = {}       # legion id -> creature it mustered in the last round
var hidden_owner := {}            # owners whose legions are shown only as far as known
var known: Dictionary = {}        # legion id -> Array of creature names known to be in it
var guess: Dictionary = {}        # legion id -> Array of creature names thought likeliest to be the rest
var _markers: Dictionary = {}     # legion id -> [owner, number of its marker among the owner's]
var _polys: Array = []         # per land: PackedVector2Array
var _centers: Array = []
var _scale := 16.0
var _origin := Vector2.ZERO
var _textures: Dictionary = {}


# A place in the AI's order of moves: a number on a cyan disc with a dark rim.
func _draw_order(spot: Vector2, n: int, font: Font) -> void:
	var r := _scale * 0.8
	draw_circle(spot, r + 2.0, Color(0.05, 0.08, 0.12))
	draw_circle(spot, r, Color("7df9ff"))
	draw_string(font, spot + Vector2(-r, r * 0.5), str(n), HORIZONTAL_ALIGNMENT_CENTER, r * 2.0, int(r * 1.4), Color(0.05, 0.08, 0.12))


# The moves the AI would make, as arrows from legion to land, each with its number at the head.
func _draw_hint_moves(font: Font) -> void:
	for mv in hint_moves:
		if int(mv[0]) < 0 or int(mv[1]) < 0:
			continue
		var a := Vector2(_centers[int(mv[0])])
		var b := Vector2(_centers[int(mv[1])])
		var dir := (b - a).normalized()
		var tip := b - dir * _scale * 1.2
		draw_line(a + dir * _scale * 1.6, tip, Color(0.05, 0.08, 0.12, 0.8), 6.0, true)
		draw_line(a + dir * _scale * 1.6, tip, Color("7df9ff"), 3.0, true)
		var side := dir.orthogonal() * _scale * 0.7
		draw_colored_polygon(PackedVector2Array([tip + dir * _scale * 1.0, tip + side, tip - side]), Color("7df9ff"))
		_draw_order((a + dir * _scale * 1.6 + tip) / 2.0, int(mv[2]), font)


# Every legion keeps one marker of its owner's while it lives, and no two of a
# player's legions share one: a new legion takes the lowest number not in use.
# ponytail: kept here, not in the saved game - after a load they are dealt afresh.
func _assign_markers() -> void:
	var used: Dictionary = {}  # owner -> {number: true}
	var alive: Dictionary = {}
	for l in legions:
		var id := int(l["id"])
		alive[id] = true
		if _markers.has(id) and _markers[id][0] != int(l["owner"]):
			_markers.erase(id)
		if _markers.has(id):
			used.get_or_add(int(l["owner"]), {})[_markers[id][1]] = true
	for id in _markers.keys():
		if not alive.has(id):
			_markers.erase(id)
	for l in legions:
		if not _markers.has(int(l["id"])):
			var mine: Dictionary = used.get_or_add(int(l["owner"]), {})
			var k := 0
			while mine.has(k):
				k += 1
			mine[k] = true
			_markers[int(l["id"])] = [int(l["owner"]), k]


func _ready() -> void:
	resized.connect(_layout)
	mouse_exited.connect(func() -> void:
		hover_land = -1
		queue_redraw())


func set_lands(l: Array) -> void:
	lands = l
	_layout()


func _texture(path: String) -> Texture2D:
	if not _textures.has(path):
		_textures[path] = load(path) if ResourceLoader.exists(path) else null
	return _textures[path]


func _inverted(land: Dictionary) -> bool:
	for k in [0, 2, 4]:
		if land["neighbors"][k] >= 0:
			return true
	return false


func _layout() -> void:
	if lands.is_empty():
		return
	# Colossus' layout: hexagons on a grid that tile like triangles.
	var first: Dictionary = lands[0]
	var parity := (int(first["x"]) + int(first["y"])) & 1
	if not _inverted(first):
		parity = 1 - parity
	var raw: Array = []
	var lo := Vector2(INF, INF)
	var hi := Vector2(-INF, -INF)
	for land in lands:
		var i := int(land["x"])
		var j := int(land["y"])
		var cx := 3.0 + 4.0 * i
		var cy := (3 * j + ((i + parity) & 1) * (1 + 2 * (j / 2)) + ((i + 1 + parity) & 1) * 2 * ((j + 1) / 2)) * SQRT3
		var v: PackedVector2Array
		if ((i + j) & 1) == parity:
			v = PackedVector2Array([Vector2(cx - 1, cy), Vector2(cx + 3, cy), Vector2(cx + 4, cy + SQRT3),
				Vector2(cx + 2, cy + 3 * SQRT3), Vector2(cx, cy + 3 * SQRT3), Vector2(cx - 2, cy + SQRT3)])
		else:
			v = PackedVector2Array([Vector2(cx, cy), Vector2(cx + 2, cy), Vector2(cx + 4, cy + 2 * SQRT3),
				Vector2(cx + 3, cy + 3 * SQRT3), Vector2(cx - 1, cy + 3 * SQRT3), Vector2(cx - 2, cy + 2 * SQRT3)])
		raw.append(v)
		for p in v:
			lo = lo.min(p)
			hi = hi.max(p)
	var span := hi - lo
	_scale = min(size.x / (span.x + 1.0), size.y / (span.y + 1.0))
	_origin = (size - span * _scale) / 2.0 - lo * _scale
	_polys.clear()
	_centers.clear()
	for v in raw:
		var poly := PackedVector2Array()
		var c := Vector2.ZERO
		for p in v:
			poly.append(_origin + p * _scale)
			c += _origin + p * _scale
		_polys.append(poly)
		_centers.append(c / 6.0)
	queue_redraw()


func land_center(index: int) -> Vector2:
	return _centers[index]


func _draw() -> void:
	if _polys.is_empty():
		return
	var font := get_theme_default_font()
	# Lands: the terrain colour, a lighter face inside a darker rim, and the
	# board's own name and picture for the terrain (Colossus' artwork).
	for i in lands.size():
		var land: Dictionary = lands[i]
		var poly: PackedVector2Array = _polys[i]
		var color: Color = TERRAIN_COLOR.get(land["terrain"], Color.GRAY)
		draw_colored_polygon(poly, color.darkened(0.22))
		var face := PackedVector2Array()
		for p in poly:
			face.append(p.lerp(_centers[i], 0.1))
		draw_colored_polygon(face, color.lightened(0.08))
		var outline := poly.duplicate()
		outline.append(poly[0])
		draw_polyline(outline, Color(0.05, 0.05, 0.05, 0.9), 2.0, true)
	# The terrain's picture from the printed board (Colossus' artwork), without its name.
	for i in lands.size():
		var art := _texture("res://assets/lands/%s_icon.png" % lands[i]["terrain"])
		if art:
			var fit: float = min(_scale * 3.3 / art.get_width(), _scale * 2.3 / art.get_height())
			var extent := Vector2(art.get_width(), art.get_height()) * fit
			var middle: Vector2 = Vector2(_centers[i]) + Vector2(0, _scale * (-0.35 if _inverted(lands[i]) else 0.35))
			draw_texture_rect(art, Rect2(middle - extent / 2.0, extent), false, Color(0, 0, 0, 0.5))
	for i in lands.size():
		if highlight.has(i):
			var ring: PackedVector2Array = _polys[i].duplicate()
			ring.append(_polys[i][0])
			draw_polyline(ring, Color(0, 0, 0, 0.8), 9.0, true)
			draw_polyline(ring, highlight[i], 5.5, true)
	# Signs, on the border they lead across, in white with a thin dark edge.
	# Where both lands have a sign on the same border the two sit side by
	# side, as on the printed board: each land's on its own left as it looks
	# out. An arrow points the way; three arrows are three; an arch is a half
	# ring; a block a square open on the side the legion comes from.
	var ink := Color(0, 0, 0, 0.7)
	var paper := Color(1, 1, 1, 0.92)
	for i in lands.size():
		var exits: PackedInt32Array = lands[i]["exits"]
		var poly: PackedVector2Array = _polys[i]
		for k in 6:
			if exits[k] == 0:
				continue
			var a: Vector2 = poly[k]
			var b: Vector2 = poly[(k + 1) % 6]
			var length := a.distance_to(b)
			var out: Vector2 = ((a + b) / 2.0 - _centers[i]).normalized()
			var along := (b - a).normalized()
			# Does the land across have a sign here too?
			var shared := false
			var across := int(lands[i]["neighbors"][k])
			if across >= 0:
				for kk in 6:
					if int(lands[across]["neighbors"][kk]) == i and int(lands[across]["exits"][kk]) != 0:
						shared = true
			var count := 3 if exits[k] == 4 else 1
			var room := length * (0.42 if shared else 0.8)          # of the border, for this land's signs
			var w: float = min(_scale * 0.36, room / (count * 2.4))
			var centre: Vector2 = (a + b) / 2.0 - along * (length * 0.23 if shared else 0.0)
			for n in count:
				var mid: Vector2 = centre + along * w * 2.4 * (n - (count - 1) / 2.0)
				var shape := PackedVector2Array()
				if exits[k] == 1:      # block
					# Three sides of a square: open towards the land the legion leaves, closed on the far side.
					var h := w * 0.9
					var t := w * 0.45
					for q in [[-h, -h], [-h, h], [h, h], [h, -h], [h - t, -h], [h - t, h - t], [t - h, h - t], [t - h, -h]]:
						shape.append(mid + along * q[0] + out * q[1])
				elif exits[k] == 2:    # arch: a half ring, its feet on this land's side
					for step in 9:
						var t := PI * step / 8.0
						shape.append(mid - out * w * 0.6 + (along * cos(t) + out * sin(t)) * w * 1.1)
					for step in 9:
						var t := PI * (8 - step) / 8.0
						shape.append(mid - out * w * 0.6 + (along * cos(t) + out * sin(t)) * w * 0.5)
				else:                  # arrow(s), pointing across
					shape = PackedVector2Array([mid - along * w - out * w * 0.8, mid + along * w - out * w * 0.8, mid + out * w])
				draw_colored_polygon(shape, paper)
				var edge := shape.duplicate()
				edge.append(shape[0])
				draw_polyline(edge, ink, 1.2, true)
	# The land's number, on a disc at its top.
	for i in lands.size():
		var c: Vector2 = _centers[i]
		var label := str(lands[i]["label"])
		var fs := int(max(10.0, _scale * 0.82))
		var w := font.get_string_size(label, HORIZONTAL_ALIGNMENT_LEFT, -1, fs).x
		# At the narrow end, away from the middle where the legions stand.
		var at := c + Vector2(-w / 2.0, (_scale * 1.95) if _inverted(lands[i]) else (-_scale * 1.25))
		draw_rect(Rect2(at + Vector2(-3, -fs * 0.85), Vector2(w + 6, fs * 1.05)), Color(1, 1, 1, 0.55))
		draw_string(font, at, label, HORIZONTAL_ALIGNMENT_LEFT, -1, fs, Color(0, 0, 0, 0.95))
	# Legions: a marker each, side by side where several share a land.
	_assign_markers()
	var by_land: Dictionary = {}
	for l in legions:
		if not by_land.has(l["land"]):
			by_land[l["land"]] = []
		by_land[l["land"]].append(l)
	var m := _scale * 2.5
	for land_index in by_land:
		var stack: Array = by_land[land_index]
		for n in stack.size():
			var l: Dictionary = stack[n]
			var pos: Vector2 = Vector2(_centers[land_index]) + Vector2((n - (stack.size() - 1) / 2.0) * m * 0.8, 0) - Vector2(m, m) / 2.0
			var rect := Rect2(pos, Vector2(m, m))
			var k: int = _markers[int(l["id"])][1]  # past twelve (markers won from a player put out): another set's emblems
			var tex := _texture("res://assets/markers/%s%02d.png" % [MARKER_SET[(int(l["owner"]) + k / 12) % 6], k % 12 + 1])
			# A solid counter in the player's colour, its emblem in black on top.
			draw_rect(rect, PLAYER_COLOR[int(l["owner"]) % 6].lightened(0.15))
			if tex:
				draw_texture_rect(tex, rect.grow(-m * 0.06), false, Color(0, 0, 0, 0.9))
			draw_rect(rect, Color.WHITE if int(l["id"]) == selected_legion else Color(0, 0, 0, 0.8), false, 3.0 if int(l["id"]) == selected_legion else 1.0)
			if int(l["id"]) == hint_legion:
				draw_rect(rect.grow(4.0), Color("7df9ff"), false, 3.0)
			# Its height, on a dark disc at the corner: the one number read at every glance.
			var h := str(l["height"])
			var fs2 := int(_scale * 1.0)
			var disc := pos + Vector2(m * 0.86, m * 0.86)
			draw_circle(disc, _scale * 0.72, Color(0.08, 0.07, 0.1))
			draw_arc(disc, _scale * 0.72, 0, TAU, 24, Color.WHITE, 1.2, true)
			draw_string(font, disc + Vector2(-_scale * 0.72, fs2 * 0.36), h, HORIZONTAL_ALIGNMENT_CENTER, _scale * 1.44, fs2, Color.WHITE)
			# What it mustered in the last round, on its corner.
			if recent.has(int(l["id"])):
				var badge := Rect2(pos - Vector2(m * 0.3, m * 0.3), Vector2(m * 0.7, m * 0.7))
				draw_rect(badge.grow(1.5), Color.WHITE)
				var badge_tex := _texture("res://assets/creatures/%s.png" % recent[int(l["id"])])
				if badge_tex:
					draw_texture_rect(badge_tex, badge, false)
	_draw_hint_moves(font)
	# What the selected legion would muster in each land it can move to.
	for land_index in muster_hint:
		var names: Array = muster_hint[land_index]
		var cs := _scale * 1.7
		var count: int = min(names.size(), 2)
		for k in count:
			var at: Vector2 = Vector2(_centers[land_index]) + Vector2((k - (count - 1) / 2.0) * cs * 1.05 - cs / 2.0, _scale * 0.1)
			draw_rect(Rect2(at - Vector2(1, 1), Vector2(cs + 2, cs + 2)), Color(1, 1, 1, 0.95))
			var tex := _texture("res://assets/creatures/%s.png" % names[k])
			if tex:
				draw_texture_rect(tex, Rect2(at, Vector2(cs, cs)), false)
	for land_index in notes:
		var text: String = notes[land_index]
		var nfs := int(_scale * 1.05)
		var nw := font.get_string_size(text, HORIZONTAL_ALIGNMENT_LEFT, -1, nfs).x
		var at: Vector2 = Vector2(_centers[land_index]) + Vector2(-nw / 2.0, -_scale * 0.25)
		if by_land.has(land_index) or by_land.has(float(land_index)):
			# A marker stands here: the note goes under it, on a dark plate, not across it.
			at.y = _centers[land_index].y + m / 2.0 + nfs * 1.05
			draw_rect(Rect2(at + Vector2(-5.0, -nfs * 0.95), Vector2(nw + 10.0, nfs * 1.3)), Color(0.05, 0.08, 0.12, 0.92))
			draw_rect(Rect2(at + Vector2(-5.0, -nfs * 0.95), Vector2(nw + 10.0, nfs * 1.3)), Color("7df9ff"), false, 1.5)
		draw_string_outline(font, at, text, HORIZONTAL_ALIGNMENT_LEFT, -1, nfs, 6, Color.BLACK)
		draw_string(font, at, text, HORIZONTAL_ALIGNMENT_LEFT, -1, nfs, Color("7df9ff"))
	# The muster tree of the land under the mouse, below it.
	if hover_land >= 0 and muster_chart.has(lands[hover_land]["terrain"]):
		var steps: Array = muster_chart[lands[hover_land]["terrain"]]
		var cs2 := 40.0
		var gap := 24.0
		var total: float = steps.size() * cs2 + max(0, steps.size() - 1) * gap + 8.0
		var tower: bool = steps.is_empty()
		if tower:
			total = 300.0
		var at2: Vector2 = Vector2(_centers[hover_land]) + Vector2(-total / 2.0, _scale * 2.9)
		at2.x = clamp(at2.x, 2.0, max(2.0, size.x - total - 2.0))
		at2.y = min(at2.y, size.y - cs2 - 10.0)
		draw_rect(Rect2(at2, Vector2(total, cs2 + 8.0)), Color(0.08, 0.08, 0.1, 0.92))
		draw_rect(Rect2(at2, Vector2(total, cs2 + 8.0)), TERRAIN_COLOR.get(lands[hover_land]["terrain"], Color.GRAY), false, 2.0)
		if tower:
			draw_string(font, at2 + Vector2(6, 16), "Centaur, Gargoyle or Ogre; Warlock with", HORIZONTAL_ALIGNMENT_LEFT, -1, 12, Color.WHITE)
			draw_string(font, at2 + Vector2(6, 32), "Titan or Warlock; Guardian for 3 of a kind", HORIZONTAL_ALIGNMENT_LEFT, -1, 12, Color.WHITE)
		for k in steps.size():
			var x := at2.x + 4.0 + k * (cs2 + gap)
			if k > 0:
				draw_string(font, Vector2(x - gap + 3.0, at2.y + cs2 * 0.75), "%d>" % int(steps[k]["needed"]), HORIZONTAL_ALIGNMENT_LEFT, -1, 14, Color.WHITE)
			draw_rect(Rect2(x, at2.y + 4.0, cs2, cs2), Color.WHITE)
			var mt := _texture("res://assets/creatures/%s.png" % steps[k]["creature"])
			if mt:
				draw_texture_rect(mt, Rect2(x, at2.y + 4.0, cs2, cs2), false)
				Marks.band_for(self, Rect2(x, at2.y + 4.0, cs2, cs2), steps[k]["creature"], font)
	# Contents, on top of everything: the selected legion, and whatever the mouse is over.
	var shown_rows: Dictionary = {}
	for l in legions:
		if int(l["id"]) == selected_legion or int(l["land"]) == hover_land or int(l["land"]) == pinned_land:
			var row := int(shown_rows.get(l["land"], 0))
			shown_rows[l["land"]] = row + 1
			_draw_contents(l, row)


# A legion's creatures in a row, on a plate of its owner's colour.
func _draw_contents(l: Dictionary, row: int) -> void:
	var creatures: Array = l["creatures"]
	var guessed_from := 99  # from here on the creatures are guesses
	if hidden_owner.has(int(l["owner"])):  # what has been seen, and blanks for the rest
		var seen: Array = known.get(int(l["id"]), [])
		creatures = seen + guess.get(int(l["id"]), [])
		guessed_from = seen.size()
		for k in int(l["height"]) - creatures.size():
			creatures.append("")
	var cs: float = clamp(_scale * 2.4, 34.0, 56.0)
	var plate := Vector2(cs * creatures.size() + 8.0, cs + 8.0)
	var anchor: Vector2 = Vector2(_centers[int(l["land"])]) + Vector2(-plate.x / 2.0, -_scale * 2.2 - plate.y * (row + 1))
	anchor.x = clamp(anchor.x, 2.0, max(2.0, size.x - plate.x - 2.0))
	if anchor.y < 2.0:  # no room above: go below the land
		anchor.y = _centers[int(l["land"])].y + _scale * 2.2 + plate.y * row
	var color: Color = PLAYER_COLOR[int(l["owner"]) % 6]
	draw_rect(Rect2(anchor, plate), color.darkened(0.25))
	draw_rect(Rect2(anchor, plate), Color.WHITE if int(l["id"]) == selected_legion else Color(0, 0, 0, 0.9), false, 2.0)
	for k in creatures.size():
		var cell := Rect2(anchor + Vector2(4.0 + cs * k, 4.0), Vector2(cs - 2.0, cs - 2.0))
		var tex: Texture2D = _texture("res://assets/creatures/%s.png" % creatures[k]) if creatures[k] != "" else null
		if tex:
			draw_rect(cell, Color.WHITE)
			draw_texture_rect(tex, cell, false)
			Marks.band_for(self, cell, creatures[k], get_theme_default_font())
			if k >= guessed_from:  # a guess: dimmed, with a question mark
				draw_rect(cell, Color(0.1, 0.1, 0.1, 0.45))
				draw_string(get_theme_default_font(), cell.position + Vector2(cs * 0.62, cs * 0.36), "?", HORIZONTAL_ALIGNMENT_LEFT, -1, int(cs * 0.4), Color(1, 0.9, 0.3))
		else:
			draw_rect(cell, Color(0.2, 0.2, 0.2))
			draw_string(get_theme_default_font(), cell.position + Vector2(cs * 0.3, cs * 0.68), "?", HORIZONTAL_ALIGNMENT_LEFT, -1, int(cs * 0.6), Color(1, 1, 1, 0.8))


func _land_at(point: Vector2) -> int:
	for i in _polys.size():
		if Geometry2D.is_point_in_polygon(point, _polys[i]):
			return i
	return -1


func _gui_input(event: InputEvent) -> void:
	if event is InputEventMouseMotion:
		var over := _land_at(event.position)
		if over != hover_land:
			hover_land = over
			queue_redraw()
	if event is InputEventMouseButton and event.pressed and event.button_index == MOUSE_BUTTON_RIGHT:
		var at := _land_at(event.position)
		pinned_land = -1 if at == pinned_land else at
		land_inspected.emit(pinned_land)
		queue_redraw()
	if event is InputEventMouseButton and event.pressed and event.button_index == MOUSE_BUTTON_LEFT:
		for i in _polys.size():
			if Geometry2D.is_point_in_polygon(event.position, _polys[i]):
				land_clicked.emit(i)
				return
