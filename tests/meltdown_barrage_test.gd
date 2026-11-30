extends SceneTree

var failures := 0

func check(ok: bool, message: String) -> void:
    if not ok:
        failures += 1
        push_error(message)

func _initialize() -> void:
    run.call_deferred()

func run() -> void:
    var game = load("res://scenes/kiln_boss.tscn").instantiate()
    root.add_child(game)
    game.set_muted(true)
    var patterns: Array = game.boss_patterns
    check(patterns.size() == 10, "Ten Inspector presets are assigned to the boss")
    var names := {}
    for pattern in patterns:
        names[pattern.resource_name] = true
    check(names.size() == 10, "All preset names are distinct")
    var tell: MeshInstance3D = game.get_node("WardenTelegraph")
    var hud: Label = game.get_node("HUD/Boss")
    var known := {}
    var pattern_index := 0
    var step_index := 0
    var total_bolts := 0
    var total_steps := 0
    var wrapped := false
    var capture := "capture" in OS.get_cmdline_user_args()
    for frame in 4800:
        var pattern: Resource = patterns[pattern_index % patterns.size()]
        var step: Resource = pattern.steps[step_index]
        var angles: PackedFloat32Array = step.angles_degrees
        var previewed := tell.visible and hud.text.contains(pattern.resource_name)
        var vertices := PackedVector3Array()
        var origin := tell.position
        if previewed:
            vertices = tell.mesh.surface_get_arrays(0)[Mesh.ARRAY_VERTEX]
            if capture and pattern.resource_name == "TWIN SPIRAL" and step_index == 5:
                await RenderingServer.frame_post_draw
                check(root.get_texture().get_image().save_png("res://cpp/.cache/twin-spiral.png") == OK,
                    "Spiral preview saved")
                capture = false
        await process_frame
        var state: Dictionary = game.get_snapshot()
        var born: Array[Vector3] = []
        for id in state.boss_bolts:
            if not known.has(id):
                born.append(state.boss_bolts[id])
                known[id] = true
        if born.is_empty():
            if state.finished:
                break
            continue
        check(previewed, "Pattern shown before firing: " + pattern.resource_name)
        check(born.size() == angles.size() and vertices.size() == angles.size() * 6,
            "Actual and telegraphed shot count matches " + pattern.resource_name)
        check(origin.is_equal_approx(Vector3(-step.muzzle_offset_m, 0.06, -2)), "Telegraph uses authored muzzle")
        for i in mini(born.size(), angles.size()):
            var angle := deg_to_rad(angles[i])
            var direction := Vector3(sin(angle), 0, cos(angle))
            check(born[i].is_equal_approx(direction * pattern.speed_mps), "Authored velocity matches live shot")
            if vertices.size() >= i * 6 + 6:
                var tip := (vertices[i * 6 + 2] + vertices[i * 6 + 5]) * 0.5
                check(tip.normalized().dot(direction) > 0.999, "Ground tell matches live shot direction")
        if pattern_index == patterns.size():
            wrapped = true
            break
        total_bolts += born.size()
        total_steps += 1
        step_index += 1
        if step_index == pattern.steps.size():
            pattern_index += 1
            step_index = 0
    check(wrapped, "All ten patterns fired and rotation returned to the first preset")
    game.restart()
    for index in patterns.size():
        var key := InputEventKey.new()
        key.physical_keycode = KEY_0 if index == 9 else KEY_1 + index
        key.pressed = true
        root.push_input(key, true)
        await process_frame
        var label := "%d/%d   %s" % [index + 1, patterns.size(), patterns[index].resource_name]
        check(hud.text.contains(label), "Keyboard selects and identifies " + label)
        key.pressed = false
        root.push_input(key, true)
        check(game.get_snapshot().boss_bolts.is_empty(), "Preview clears the previous barrage")
        for tick in 120:
            await process_frame
            if game.get_snapshot().projectiles > 0:
                break
        check(game.get_snapshot().projectiles == patterns[index].steps[0].angles_degrees.size(),
            "Selected pattern fires its own first stage: " + label)
    game.boss_patterns = [patterns.back()]
    game.restart()
    for frame in 180:
        if hud.text.contains(patterns.back().resource_name):
            break
        await process_frame
    check(hud.text.contains(patterns.back().resource_name), "Restart applies an edited one-pattern loadout")
    game.notification(Node.NOTIFICATION_APPLICATION_FOCUS_OUT)
    var paused_state: Dictionary = game.get_snapshot()
    for frame in 90:
        await process_frame
    check(game.get_snapshot() == paused_state, "Paused barrage leaves its pending stage frozen")
    game.boss_patterns = []
    game.restart()
    for frame in 180:
        if game.get_snapshot().projectiles > 0:
            break
        await process_frame
    check(game.get_snapshot().projectiles == 5, "Restart discards pending shots and empty loadout uses default fan")
    game.queue_free()
    await process_frame
    print("MELTDOWN_BARRAGE_TEST: %d failures / %d steps / %d bolts" % [failures, total_steps, total_bolts])
    quit(0 if failures == 0 else 1)
