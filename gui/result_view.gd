# How a simulated battle ended, over the battlefield: who won, the creatures
# left standing and the points. If the player won, the survivors cheer.
extends Control

const Marks := preload("res://marks.gd")

var title := ""
var lines: Array = []       # text under the survivors
var creatures: Array = []   # the winner's survivors
var color := Color.WHITE    # the winner's colour
var cheer := false
var _time := 0.0
var _textures: Dictionary = {}


func show_result(new_title: String, new_lines: Array, survivors: Array, winner_color: Color, cheering: bool) -> void:
	title = new_title
	lines = new_lines
	creatures = survivors
	color = winner_color
	cheer = cheering
	_time = 0.0
	for name in creatures:  # loaded now, not while drawing
		var path := "res://assets/creatures/%s.png" % name
		if not _textures.has(name) and ResourceLoader.exists(path):
			_textures[name] = load(path)
	visible = true
	queue_redraw()


func _process(delta: float) -> void:
	if visible:
		_time += delta
		queue_redraw()


func _gui_input(event: InputEvent) -> void:
	if event is InputEventMouseButton and event.pressed:
		visible = false


func _draw() -> void:
	var font := get_theme_default_font()
	draw_rect(Rect2(Vector2.ZERO, size), Color(0, 0, 0, 0.55))
	var box := Rect2((size - Vector2(820, 430)) / 2.0, Vector2(820, 430))
	draw_rect(box, Color(0.09, 0.09, 0.12, 0.96))
	draw_rect(box, color, false, 4.0)
	if cheer:  # streamers falling behind everything
		for k in 70:
			var seed_x := fmod(k * 97.31, 1.0)
			var speed := 90.0 + fmod(k * 53.7, 110.0)
			var x := box.position.x + 10.0 + seed_x * (box.size.x - 20.0) + sin(_time * 2.0 + k) * 8.0
			var y := box.position.y + fmod(_time * speed + k * 37.0, box.size.y - 14.0)
			draw_rect(Rect2(x, y, 7, 11), Color.from_hsv(fmod(k * 0.137, 1.0), 0.75, 1.0, 0.85))
	# The headline, swelling a little when there is something to celebrate.
	var fs: int = 46 + (int(4.0 * abs(sin(_time * 3.0))) if cheer else 0)
	var tw := font.get_string_size(title, HORIZONTAL_ALIGNMENT_LEFT, -1, fs).x
	draw_string_outline(font, Vector2(box.get_center().x - tw / 2.0, box.position.y + 70), title, HORIZONTAL_ALIGNMENT_LEFT, -1, fs, 8, Color.BLACK)
	draw_string(font, Vector2(box.get_center().x - tw / 2.0, box.position.y + 70), title, HORIZONTAL_ALIGNMENT_LEFT, -1, fs, color.lightened(0.35))
	# The survivors, jumping for joy one after another.
	var side: float = min(92.0, (box.size.x - 60.0) / float(max(1, creatures.size())) - 8.0)
	var total: float = creatures.size() * (side + 8.0) - 8.0
	for k in creatures.size():
		var hop: float = -abs(sin(_time * 6.0 + k * 0.9)) * 30.0 if cheer else 0.0
		var rect := Rect2(box.get_center().x - total / 2.0 + k * (side + 8.0), box.position.y + 150.0 + hop, side, side)
		draw_rect(Rect2(rect.position.x + 6.0, box.position.y + 150.0 + side + 4.0, side - 12.0, 5.0), Color(0, 0, 0, 0.5 + hop / 80.0))  # its shadow
		draw_rect(rect, color)
		draw_rect(rect.grow(-3.0), Color.WHITE)
		if _textures.has(creatures[k]):
			draw_texture_rect(_textures[creatures[k]], rect.grow(-3.0), false)
		Marks.band_for(self, rect.grow(-3.0), creatures[k], font)
	if creatures.is_empty():
		var none := "Nobody is left standing."
		var nw := font.get_string_size(none, HORIZONTAL_ALIGNMENT_LEFT, -1, 22).x
		draw_string(font, Vector2(box.get_center().x - nw / 2.0, box.position.y + 200), none, HORIZONTAL_ALIGNMENT_LEFT, -1, 22, Color(1, 1, 1, 0.8))
	var y := box.position.y + 300.0
	for line in lines:
		var lw := font.get_string_size(line, HORIZONTAL_ALIGNMENT_LEFT, -1, 22).x
		draw_string(font, Vector2(box.get_center().x - lw / 2.0, y), line, HORIZONTAL_ALIGNMENT_LEFT, -1, 22, Color.WHITE)
		y += 32.0
	var hint := "click to close"
	var hw := font.get_string_size(hint, HORIZONTAL_ALIGNMENT_LEFT, -1, 14).x
	draw_string(font, Vector2(box.get_center().x - hw / 2.0, box.end.y - 14), hint, HORIZONTAL_ALIGNMENT_LEFT, -1, 14, Color(1, 1, 1, 0.5))
