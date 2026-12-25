# Plays a hot-seat game through the same handlers a mouse would reach, picking
# legal actions at random, to check that every kind of action can be made by
# clicking and that nothing in the scripts errors:
#   godot --headless --path gui --script res://monkey_test.gd
extends SceneTree

var main: Control
var turns_wanted := 60
var done := 0
var frames := 0
var by_kind: Dictionary = {}
var undone := 0
var snapped := false
var saved := false
var muster_alls := 0
var restarts := 0
var restarts_after := 0


func _initialize() -> void:
	seed(10)
	main = load("res://main.tscn").instantiate()
	root.add_child(main)


func _process(_delta: float) -> bool:
	frames += 1
	if frames == 2:
		main.mode_box.select(2)  # hot seat: every seat is "human"
		main.confirm_moves = false
		main.hints_box.button_pressed = true  # so that the hint paths run too
		main._new_game()
	if frames < 3:
		return false
	for burst in 200:
		var s: Dictionary = main.state
		if s["stage"] == "Over" or int(s["turn"]) > turns_wanted:
			# A game that ends early skips these (the dice and the AI decide): then another seed is wanted.
			if restarts + restarts_after == 0 or not saved:
				print("FAIL: the game ended at turn %d with %d battles restarted and %s; pick another seed" % [int(s["turn"]), restarts + restarts_after, "a save and load" if saved else "no save and load"])
				quit(1)
				return true
			# The simulator: a battle started from its dialog; a new game begun over it, with
			# strikes still held, leaves nothing of it on the table.
			main.lab_dialog.fight.emit(main.lab_dialog.lab_text.text, 3)
			assert(main.lab and main.state.has("battle") and main.battle.visible)
			# The battle watched: the AI has every side and the battle is begun again; and given back.
			main.lab_dialog.fight.emit(main.lab_dialog.lab_text.text, 0)
			main._watch_battle()
			assert(not main.humans.has(true) and main.state.has("battle") and main.watch_button.text == "Play it yourself")
			main._watch_battle()
			assert(main.humans[0] and main.watch_humans.is_empty() and main.state.has("battle"))
			main.strikes_held = true
			main._new_game()
			assert(not main.lab and not main.strikes_held and main.board.visible)
			print("OK: %d actions through the click handlers (%d moves undone and redone, %d muster-alls, %d battles restarted, %s), by kind: %s" % [done, undone, muster_alls, restarts + restarts_after, "saved and loaded" if saved else "NOT saved and loaded", by_kind])
			return true
		if s["stage"] == "Move" and int(s["turn"]) == 20 and not snapped:  # the Snapshot button, once
			snapped = true
			DirAccess.remove_absolute(main._snapshot() + ".behemoth")  # written, and not left among the player's own
		# Save and load, once in the middle of a battle (after the restarts: a loaded battle has no beginning
		# to go back to): the game comes back as it was, with what has been seen of each legion.
		if not saved and (int(s["turn"]) >= 45 or restarts >= 3) and s.has("battle") and int(s["actor"]) >= 0 and not main.strikes_held:
			saved = true
			var path := OS.get_temp_dir().path_join("behemoth_monkey.behemoth")
			var was := _position() + str(main.seen) + str(main.humans)
			main._save_game(path)
			main._new_game()
			main._load_game(path)
			assert(_position() + str(main.seen) + str(main.humans) == was)
			assert(main.battle.visible and not main.restart_button.visible)
			DirAccess.remove_absolute(path)
			continue
		# The battle fought over: from the middle of it (three times), and after it has ended (twice).
		var mid: bool = int(s["turn"]) >= 30 and s.has("battle") and int(s["battle"]["round"]) >= 3 and restarts < 3 and main.mark_live
		# After the last blow the field is still shown, and the battle can still be fought over.
		var later: bool = int(s["turn"]) >= 30 and not s.has("battle") and main.strikes_held and main.restart_button.visible and restarts_after < 2
		if not s.has("battle") and not main.strikes_held:
			assert(not main.restart_button.visible)  # never from the masterboard
		if mid or later:
			assert(main.game.has_battle_mark() and main.restart_button.visible)
			main._restart_battle()
			assert(main.state.has("battle") and int(main.state["battle"]["round"]) == 1 and not main.strikes_held)
			if mid:
				restarts += 1
			else:
				restarts_after += 1
			continue
		if s["stage"] == "Muster" and randf() < 0.3:  # the M key: everything musters, and it can all be taken back
			var could: int = main.actions.filter(func(a: Dictionary) -> bool: return a["kind"] == "Muster").map(func(a: Dictionary) -> int: return int(a["legion"])).reduce(func(acc: Dictionary, l: int) -> Dictionary:
				acc[l] = true
				return acc, {}).size() if main.actions.size() > 1 else 0
			var depth: int = main.game.undo_depth()
			var plain := muster_alls % 2 == 1  # every other time without hints: the strongest for every legion
			if plain:
				main.hints_box.button_pressed = false
			main._muster_all()
			if plain:
				assert(main.game.undo_depth() == depth + could)
				assert(not main.actions.any(func(a: Dictionary) -> bool: return a["kind"] == "Muster"))
				main.hints_box.button_pressed = true
			else:  # with hints the AI may leave a legion as it is, and then suggests ending
				assert(main.game.undo_depth() <= depth + could)
				assert(main.hint < 0 or main.actions[main.hint]["kind"] != "Muster")
			muster_alls += 1
			continue
		if int(s["actor"]) < 0:
			main._apply(main.game.chance_choice())
			continue
		if main.strikes_held:  # the strikes stay up until dismissed: a click on the field does it
			main._on_hex_clicked(-1)
			assert(not main.strikes_held)
		var actions: Array = main.actions
		# Mostly sensible play, so that games get somewhere; sometimes anything legal.
		var i: int = main.game.ai_choice() if randf() < 0.8 else randi() % actions.size()
		var a: Dictionary = actions[i]
		var kind: String = a["kind"]
		# (The legal actions are part of it: declining a carry changes nothing else that shows.)
		var before := _position()
		if actions.size() == 1:
			main._apply(0)
		elif kind == "Move":
			_select_legion(int(a["legion"]))
			main._on_land_clicked(int(a["land"]))
			_narrow(i)
		elif kind == "BattleMove":
			main._on_unit_clicked(int(a["unit"]))
			assert(main.selected_unit == int(a["unit"]))
			main._on_hex_clicked(int(a["target"]))
		elif kind == "Strike":
			main._on_unit_clicked(int(a["unit"]))
			main._on_unit_clicked(int(a["target"]))
			_narrow(i)
		elif kind == "Carry":
			main._on_unit_clicked(int(a["target"]))
			_narrow(i)
		elif kind == "Engage":
			main._on_land_clicked(int(a["land"]))
		elif kind == "Split" or kind == "InitialSplit":
			# Through the split editor: move the creatures across one by one, then the button.
			if kind == "Split":
				_select_legion(int(a["legion"]))
			main._update_panel()
			for name in a["part"]:
				main._split_move(0, name)
			main._update_panel()
			var found: int = main._split_action()
			if found < 0 or str(actions[found]["part"]) != str(a["part"]):
				print("FAIL: the split editor did not find the split of %s (stay %s, go %s)" % [a["part"], main.split_stay, main.split_go])
				quit(1)
				return true
			_press("Divide like this" if kind == "InitialSplit" else "Split off the new legion")
		elif kind == "Muster" and s["stage"] == "Muster":
			_select_legion(int(a["legion"]))
			_press(main._label(i))
		elif kind == "DoneSplitting":
			_press("End splitting")
		else:
			_press(main._label(i))
		if _position() == before:
			print("FAIL: clicking did not perform '%s' (%s) in stage %s" % [a["text"], kind, s["stage"]])
			quit(1)
			return true
		# Now and then, take a move back and make it again.
		if kind == "Move" and main.game.undo_depth() > 0 and randf() < 0.2:
			var after := _position()
			main._undo()
			if _position() != before:
				print("FAIL: undo did not restore the position")
				quit(1)
				return true
			_select_legion(int(a["legion"]))
			main._on_land_clicked(int(a["land"]))
			_narrow(i)
			if _position() != after:
				print("FAIL: the move could not be made again after undo")
				quit(1)
				return true
			undone += 1
		# A maneuver likewise.
		if kind == "BattleMove" and randf() < 0.2:
			var after := _position()
			if main.game.undo_depth() == 0:
				print("FAIL: a maneuver cannot be taken back")
				quit(1)
				return true
			main._undo()
			if _position() != before:
				print("FAIL: undo did not restore the battle")
				quit(1)
				return true
			main._on_unit_clicked(int(a["unit"]))
			main._on_hex_clicked(int(a["target"]))
			if _position() != after:
				print("FAIL: the maneuver could not be made again after undo")
				quit(1)
				return true
			undone += 1
		by_kind[kind] = int(by_kind.get(kind, 0)) + 1
		done += 1
	return false


func _position() -> String:
	return str(main.game.state()) + str(main.game.actions())


func _select_legion(legion: int) -> void:
	for tries in 4:
		if main.selected_legion == legion:
			return
		main._on_land_clicked(main._land_of(legion))
	assert(main.selected_legion == legion)


# After an ambiguous click the panel offers the candidates: take the one meant.
func _narrow(i: int) -> void:
	if main.narrowed.has(i):
		main._apply(i)


# A button in the side panel, found by its text.
func _press(text: String) -> void:
	for child in main.buttons.get_children():
		if child is Button and child.text.trim_prefix("★ ").trim_suffix("   (Space)") == text and not child.is_queued_for_deletion():
			child.pressed.emit()
			return
