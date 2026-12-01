# Headless check that the extension loads and can play a whole game:
#   godot --headless --path gui --script res://selftest.gd
extends SceneTree

func _init() -> void:
	var game = ClassDB.instantiate("Behemoth")
	if game == null:
		print("FAIL: Behemoth class not found")
		quit(1)
		return
	game.new_game(PackedInt32Array([600, 400, 200]), 7)
	assert(game.lands().size() == 96)
	assert(game.battle_hexes("Tower").size() == 27)
	var steps := 0
	var battles := 0
	var last_stage := ""
	while game.state()["stage"] != "Over" and steps < 200000:
		var s: Dictionary = game.state()
		if s["stage"] == "Battle" and last_stage != "Battle":
			battles += 1
		last_stage = s["stage"]
		var actions: Array = game.actions()
		if actions.is_empty():
			print("FAIL: no actions in stage ", s["stage"])
			quit(1)
			return
		game.apply(game.chance_choice() if s["actor"] == -1 else game.ai_choice())
		steps += 1
	var end: Dictionary = game.state()
	print("OK: game over after ", end["turn"], " turns, ", steps, " actions, ", battles, " battles; winner ", end["winner"])
	quit(0)
