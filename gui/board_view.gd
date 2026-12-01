# The masterboard: 96 lands, their signs, and the legions on them.
extends Control

signal land_clicked(index: int)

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
var _polys: Array = []         # per land: PackedVector2Array
var _centers: Array = []
var _scale := 16.0
var _origin := Vector2.ZERO
var _textures: Dictionary = {}


func _ready() -> void:
	resized.connect(_layout)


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
	for i in lands.size():
		var land: Dictionary = lands[i]
		var poly: PackedVector2Array = _polys[i]
		draw_colored_polygon(poly, TERRAIN_COLOR.get(land["terrain"], Color.GRAY))
		var outline := poly.duplicate()
		outline.append(poly[0])
		draw_polyline(outline, Color(0, 0, 0, 0.55), 1.5, true)
		if highlight.has(i):
			draw_polyline(outline, highlight[i], 5.0, true)
	# Signs: drawn on the border, pointing at the land they lead to.
	for i in lands.size():
		var exits: PackedInt32Array = lands[i]["exits"]
		var poly: PackedVector2Array = _polys[i]
		for k in 6:
			if exits[k] == 0:
				continue
			var a: Vector2 = poly[k]
			var b: Vector2 = poly[(k + 1) % 6]
			var out: Vector2 = ((a + b) / 2.0 - _centers[i]).normalized()
			var along := (b - a).normalized()
			var count := 3 if exits[k] == 4 else 1
			for n in count:
				var mid := a.lerp(b, 0.5 if count == 1 else 0.25 + 0.25 * n)
				var w := _scale * 0.42
				if exits[k] == 1:      # block
					draw_colored_polygon(PackedVector2Array([mid - along * w - out * w * 0.5, mid + along * w - out * w * 0.5,
						mid + along * w + out * w * 0.5, mid - along * w + out * w * 0.5]), Color(0.1, 0.1, 0.1))
				elif exits[k] == 2:    # arch
					draw_arc(mid - out * w * 0.3, w * 0.8, out.angle() - PI / 2, out.angle() + PI / 2, 10, Color(0.1, 0.1, 0.1), 2.5, true)
				else:                  # arrow(s)
					draw_colored_polygon(PackedVector2Array([mid - along * w * 0.7 - out * w * 0.5, mid + along * w * 0.7 - out * w * 0.5,
						mid + out * w * 0.8]), Color(0.1, 0.1, 0.1))
	for i in lands.size():
		var c: Vector2 = _centers[i]
		var label := str(lands[i]["label"])
		var fs := int(max(9.0, _scale * 0.8))
		var w := font.get_string_size(label, HORIZONTAL_ALIGNMENT_LEFT, -1, fs).x
		draw_string(font, c + Vector2(-w / 2.0, -_scale * 1.25), label, HORIZONTAL_ALIGNMENT_LEFT, -1, fs, Color(0, 0, 0, 0.8))
		var name: String = String(lands[i]["terrain"]).substr(0, 3)
		var w2 := font.get_string_size(name, HORIZONTAL_ALIGNMENT_LEFT, -1, fs - 2).x
		draw_string(font, c + Vector2(-w2 / 2.0, _scale * 1.9), name, HORIZONTAL_ALIGNMENT_LEFT, -1, fs - 2, Color(0, 0, 0, 0.55))
	# Legions: a marker each, side by side where several share a land.
	var by_land: Dictionary = {}
	for l in legions:
		if not by_land.has(l["land"]):
			by_land[l["land"]] = []
		by_land[l["land"]].append(l)
	var m := _scale * 1.9
	for land_index in by_land:
		var stack: Array = by_land[land_index]
		for n in stack.size():
			var l: Dictionary = stack[n]
			var pos: Vector2 = Vector2(_centers[land_index]) + Vector2((n - (stack.size() - 1) / 2.0) * m * 0.8, 0) - Vector2(m, m) / 2.0
			var rect := Rect2(pos, Vector2(m, m))
			var tex := _texture("res://assets/markers/%s%02d.png" % [MARKER_SET[int(l["owner"]) % 6], (int(l["id"]) % 12) + 1])
			if tex:
				draw_texture_rect(tex, rect, false, PLAYER_COLOR[int(l["owner"]) % 6].lightened(0.25))
			else:
				draw_rect(rect, PLAYER_COLOR[int(l["owner"]) % 6])
			draw_rect(rect, Color.WHITE if int(l["id"]) == selected_legion else Color(0, 0, 0, 0.8), false, 3.0 if int(l["id"]) == selected_legion else 1.0)
			var h := str(l["height"])
			var fs2 := int(_scale * 0.95)
			draw_string_outline(font, pos + Vector2(m * 0.62, m * 1.02), h, HORIZONTAL_ALIGNMENT_LEFT, -1, fs2, 4, Color.BLACK)
			draw_string(font, pos + Vector2(m * 0.62, m * 1.02), h, HORIZONTAL_ALIGNMENT_LEFT, -1, fs2, Color.WHITE)


func _gui_input(event: InputEvent) -> void:
	if event is InputEventMouseButton and event.pressed and event.button_index == MOUSE_BUTTON_LEFT:
		for i in _polys.size():
			if Geometry2D.is_point_in_polygon(event.position, _polys[i]):
				land_clicked.emit(i)
				return
