# One creature counter as a control: the picture on a frame of the owner's
# colour, with the counter's numbers and marks along the bottom.
extends Control

const Marks := preload("res://marks.gd")

# The picture is loaded when the creature is named, not while drawing: a
# texture first loaded inside _draw is not there yet for that frame.
var creature := "":
	set(value):
		creature = value
		var path := "res://assets/creatures/%s.png" % value
		texture = load(path) if ResourceLoader.exists(path) else null
		queue_redraw()
var color := Color.WHITE
var texture: Texture2D


# A counter of the usual size, with its name as the tooltip.
static func of(name: String, owner_color: Color) -> Control:
	var chit := new()
	chit.creature = name
	chit.color = owner_color
	chit.custom_minimum_size = Vector2(48, 48)
	chit.tooltip_text = name
	return chit


func _draw() -> void:
	var rect := Rect2(Vector2.ZERO, size)
	draw_rect(rect, color)
	var inner := rect.grow(-2.0)
	draw_rect(inner, Color.WHITE)
	if texture:
		draw_texture_rect(texture, inner, false)
	Marks.band_for(self, inner, creature, get_theme_default_font())
