# The line along the bottom of a creature counter, as printed on the
# pieces: power, skill, and between them a star for a flyer, a lightning
# bolt for a rangestriker, both for both, else a dash.
extends RefCounted

# name -> {"power", "skill", "flies", "rangestrikes"}, from Behemoth.creatures(); set once by main.gd.
static var info: Dictionary = {}
static var _textures: Dictionary = {}


# A picture by its path, loaded once for every view (null if there is none).
static func texture(path: String) -> Texture2D:
	if not _textures.has(path):
		_textures[path] = load(path) if ResourceLoader.exists(path) else null
	return _textures[path]


static func band(canvas: CanvasItem, rect: Rect2, power: int, skill: int, flies: bool, ranged: bool, font: Font) -> void:
	var tall: float = 0.28 if rect.size.y >= 44.0 else 0.36   # small counters give the numbers more room
	var strip := Rect2(rect.position + Vector2(0, rect.size.y * (1.0 - tall)), Vector2(rect.size.x, rect.size.y * tall))
	canvas.draw_rect(strip, Color(0, 0, 0, 0.74))
	var fs := int(max(9.0, strip.size.y * 0.86))
	var p := str(power)
	var s := str(skill)
	var star := fs * 0.3
	var bolt := fs * 0.85
	var dash := font.get_string_size("-", HORIZONTAL_ALIGNMENT_LEFT, -1, fs).x
	var middle: float = (star * 2.0 + 2.0 if flies else 0.0) + (bolt + 2.0 if ranged else 0.0)
	if middle == 0.0:
		middle = dash + 2.0
	var width: float = font.get_string_size(p, HORIZONTAL_ALIGNMENT_LEFT, -1, fs).x + 2.0 + middle + font.get_string_size(s, HORIZONTAL_ALIGNMENT_LEFT, -1, fs).x
	var x: float = strip.position.x + max(2.0, min(rect.size.x * 0.05, (rect.size.x - width) / 2.0))
	var base_y := strip.position.y + strip.size.y * 0.82
	var mid_y := base_y - fs * 0.34
	canvas.draw_string(font, Vector2(x, base_y), p, HORIZONTAL_ALIGNMENT_LEFT, -1, fs, Color.WHITE)
	x += font.get_string_size(p, HORIZONTAL_ALIGNMENT_LEFT, -1, fs).x + 2.0
	if flies:
		var c := Vector2(x + star, mid_y)
		for k in 3:  # a six-pointed star: three strokes through the centre
			var d := Vector2(cos(PI * k / 3.0 + PI / 2.0), sin(PI * k / 3.0 + PI / 2.0)) * star
			canvas.draw_line(c - d, c + d, Color("ffe45c"), max(1.5, fs * 0.12), true)
		x += star * 2.0 + 2.0
	if ranged:
		var h := fs * 0.22
		canvas.draw_polyline(PackedVector2Array([Vector2(x, mid_y - h), Vector2(x + bolt * 0.42, mid_y + h * 0.6),
			Vector2(x + bolt * 0.52, mid_y - h * 0.6), Vector2(x + bolt, mid_y + h)]), Color("7df9ff"), max(1.6, fs * 0.13), true)
		x += bolt + 2.0
	if not flies and not ranged:
		canvas.draw_string(font, Vector2(x, base_y), "-", HORIZONTAL_ALIGNMENT_LEFT, -1, fs, Color.WHITE)
		x += dash + 2.0
	canvas.draw_string(font, Vector2(x, base_y), s, HORIZONTAL_ALIGNMENT_LEFT, -1, fs, Color.WHITE)


# The same for a creature known only by name (nothing for the Titan, whose power varies and whose counter says so).
static func band_for(canvas: CanvasItem, rect: Rect2, creature: String, font: Font) -> void:
	if creature == "Titan" or not info.has(creature) or rect.size.y < 28.0:
		return
	var i: Dictionary = info[creature]
	band(canvas, rect, int(i["power"]), int(i["skill"]), bool(i["flies"]), bool(i["rangestrikes"]), font)
