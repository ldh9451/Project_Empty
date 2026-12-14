extends "res://tests/meltdown_playthrough.gd"

const SLOTS := ["training_target_visual", "spark_hound_visual", "blast_node_visual",
    "forge_gunner_visual", "molten_brute_visual", "kiln_warden_visual", "player_visual"]
const DEFAULT_SCENES := [
    preload("res://resources/meltdown/objects/props/training_target/training_target.tscn"),
    preload("res://resources/meltdown/characters/enemies/spark_hound/spark_hound.tscn"),
    preload("res://resources/meltdown/characters/enemies/blast_node/blast_node.tscn"),
    preload("res://resources/meltdown/characters/enemies/forge_gunner/forge_gunner.tscn"),
    preload("res://resources/meltdown/characters/enemies/molten_brute/molten_brute.tscn"),
    preload("res://resources/meltdown/characters/bosses/astral_drake/kiln_warden.tscn"),
    preload("res://resources/meltdown/characters/player/astral_knight/player.tscn")
]

func check(condition: bool, message: String) -> void:
    if not condition:
        failures += 1
        push_error(message)

func replacement(slot: String) -> PackedScene:
    var model := MeshInstance3D.new()
    model.mesh = SphereMesh.new()
    model.set_meta("slot", slot)
    var packed := PackedScene.new()
    check(packed.pack(model) == OK, "Replacement model packs")
    model.free()
    return packed

func verify_slots(state: Dictionary) -> void:
    var expected := {}
    for enemy in state.enemies:
        var slot: String = SLOTS[enemy.kind]
        expected[slot] = expected.get(slot, 0) + 1
    var found := {}
    for actor in game.get_children():
        if actor.is_queued_for_deletion() or actor.name == &"Player":
            continue
        var model := actor.get_node_or_null("VisualRoot")
        if model and model.has_meta("slot"):
            var slot: String = model.get_meta("slot")
            found[slot] = found.get(slot, 0) + 1
    check(found == expected, "Assigned models: expected %s, found %s" % [expected, found])

func run() -> void:
    game = load("res://scenes/meltdown.tscn").instantiate()
    for slot in SLOTS:
        var assigned: PackedScene = game.get(slot)
        check(assigned != null and assigned.resource_path.get_file() == slot.trim_suffix("_visual") + ".tscn",
            "Default model assigned to " + slot)
    root.add_child(game)
    game.set_muted(true)
    for index in SLOTS.size():
        check(game.get(SLOTS[index]) == DEFAULT_SCENES[index], "Default scene assigned: " + SLOTS[index])
    await process_frame
    var campaign := []
    var boss := []
    var coverage := {}
    for variant in 2:
        if variant == 1:
            for slot in SLOTS:
                var packed := replacement(slot)
                game.set(slot, packed)
                check(game.get(slot) == packed, "Inspector property assigned: " + slot)
        game.set_training(true)
        if variant == 1:
            check(game.get_node("Player/VisualRoot").get_meta("slot") == "player_visual", "Player model replaced")
            verify_slots(game.get_snapshot())
        # The campaign pilot may die before wave five. Always compare the boss room too.
        game.start_at_boss = false
        await replay(campaign, variant == 1, coverage)
        game.start_at_boss = true
        await replay(boss, variant == 1, coverage)
        check(game.get_snapshot().won, "Standalone replay clears the Warden with both skins")
    check(coverage.size() == 5, "Four ordinary enemies and the Warden all used replacement visuals")
    game.queue_free()
    await process_frame
    print("MELTDOWN_ACTOR_VISUAL_TEST: %d failures / %d campaign + %d boss frames" % [
        failures, campaign.size(), boss.size()])
    quit(0 if failures == 0 else 1)

func replay(baseline: Array, replaced: bool, coverage: Dictionary) -> void:
    game.set_training(false)
    var last_wave := 0
    for frame in 6000:
        var state: Dictionary = game.get_snapshot()
        if not replaced:
            baseline.append(hash(state))
        elif frame >= baseline.size() or hash(state) != baseline[frame]:
            check(false, "Simulation diverged on frame %d" % frame)
            break
        if replaced and state.wave != last_wave:
            verify_slots(state)
            for enemy in state.enemies:
                coverage[enemy.kind] = true
            last_wave = state.wave
        if state.finished:
            if replaced:
                check(frame + 1 == baseline.size(), "Both replays finish together")
            break
        drive(state, 0)
        await process_frame
    check(game.get_snapshot().finished, "Replay reaches the result screen")
    release_controls()
    await process_frame
