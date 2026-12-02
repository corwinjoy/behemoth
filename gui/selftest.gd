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
	var known_total := 0
	var held_total := 0
	var right_total := 0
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
		var pick: int = game.chance_choice() if s["actor"] == -1 else game.ai_choice()
		var mustered := ""
		var by := -1
		if actions[pick]["kind"] == "Muster":
			mustered = actions[pick]["creature"]
			by = int(actions[pick]["legion"])
		game.apply(pick)
		steps += 1
		# What is known of a legion is never more than is in it, and includes what it just mustered.
		for l in game.state()["legions"]:
			var left: Array = l["creatures"].duplicate()
			for name in l["known"]:
				if not left.has(name):
					print("FAIL: legion %d is known to hold a %s it does not have" % [int(l["id"]), name])
					quit(1)
					return
				left.erase(name)
			if int(l["id"]) == by and not l["known"].has(mustered):
				print("FAIL: a mustered %s is not known" % mustered)
				quit(1)
				return
			# The guess fills the legion at most, and counts as right where it names what is left.
			if l["known"].size() + l["guess"].size() > l["creatures"].size():
				print("FAIL: legion %d is guessed to hold more than its height" % int(l["id"]))
				quit(1)
				return
			if s["stage"] != "Battle":
				for name in l["guess"]:
					if left.has(name):
						right_total += 1
						left.erase(name)
			known_total += l["known"].size()
			held_total += l["creatures"].size()
	var end: Dictionary = game.state()
	print("OK: game over after ", end["turn"], " turns, ", steps, " actions, ", battles, " battles; winner ", end["winner"],
		"; %d%% of creatures known to all on average, %d%% known or guessed right" % [100 * known_total / max(1, held_total), 100 * (known_total + right_total) / max(1, held_total)])
	quit(0)
