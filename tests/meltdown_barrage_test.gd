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
    var catalog: Array = game.boss_patterns
    var patterns: Array = catalog.slice(0, 10)
    game.boss_patterns = patterns
    game.restart()
    check(catalog.size() == 22, "All 22 Inspector presets are assigned")
    var names := {}
    for pattern in catalog:
        names[pattern.resource_name] = true
    check(names.size() == 22, "All preset names are distinct")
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
    await test_stamp_catalog(game, catalog, hud)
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
    var invalid: Resource = catalog[10].duplicate()
    invalid.radial_copies = 64
    game.boss_patterns = [invalid, catalog[10]]
    game.restart()
    press(KEY_1)
    await process_frame
    check(hud.text.contains("1/1   " + catalog[10].resource_name), "Over-capacity stamp skipped without a partial volley")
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

func press(code: Key) -> void:
    var key := InputEventKey.new()
    key.physical_keycode = code
    key.pressed = true
    root.push_input(key, true)
    key.pressed = false
    root.push_input(key, true)

func test_stamp_catalog(game: Node, catalog: Array, hud: Label) -> void:
    # Independent counts in reference-sheet order, so edits cannot silently drop an arm or a volley.
    var per_volley := [20, 11, 19, 25, 25, 4, 16, 12, 6, 15, 12, 12]
    var volley_counts := [3, 3, 3, 3, 3, 9, 4, 5, 5, 4, 6, 3]
    var fired := 0
    var stages := 0
    var atlas := []
    for n in 12:
        game.boss_patterns = catalog
        game.restart()
        var tell: MeshInstance3D = game.get_node("WardenTelegraph")
        press(KEY_0)
        for k in n + 1:
            press(KEY_BRACKETRIGHT)
        await process_frame
        var pattern: Resource = catalog[n + 10]
        check(hud.text.contains("%d/22   %s" % [n + 11, pattern.resource_name]), "Select " + pattern.resource_name)
        var prior := {}
        var volleys := 0
        var sampled := false
        var velocities := {}
        var sample_delay := 0
        for frame in 350:
            var warning := tell.visible and hud.text.contains(pattern.resource_name)
            var vertices := PackedVector3Array()
            if warning:
                vertices = tell.mesh.surface_get_arrays(0)[Mesh.ARRAY_VERTEX]
            await process_frame
            var state: Dictionary = game.get_snapshot()
            var born := []
            for id in state.boss_bolts:
                if not prior.has(id):
                    prior[id] = true
                    born.append(id)
            if volleys == volley_counts[n]:
                sample_delay += 1
                if sample_delay == 22:
                    var points := []
                    for id in state.boss_bolt_positions:
                        var pos: Vector3 = state.boss_bolt_positions[id]
                        points.append([pos.x, pos.z + 2])
                    atlas.append({"name": pattern.resource_name, "points": points})
                    sampled = true
                    break
            if born.is_empty():
                continue
            check(warning and vertices.size() >= born.size() * 6, "Visible ground tell for " + pattern.resource_name)
            check(born.size() == per_volley[n], "Live volley size for " + pattern.resource_name)
            if not born.is_empty() and vertices.size() >= 6:
                var id: int = born[0]
                var seed: Vector3 = pattern.stamp[0]
                var heading := deg_to_rad(seed.x + volleys * pattern.rotation_per_volley)
                var dir := Vector3(sin(heading), 0, cos(heading))
                var velocity: Vector3 = state.boss_bolts[id]
                check(is_equal_approx(velocity.length(), seed.y * pattern.speed_mps), "Data controls shot speed")
                check(dir.dot(velocity.normalized()) > 0.999, "Live shot follows generated angle")
                var origin := (vertices[0] + vertices[1]) * 0.5 + tell.position
                var tip := (vertices[2] + vertices[5]) * 0.5 + tell.position
                check(origin.distance_to(state.boss_bolt_positions[id]) < 0.22, "Telegraph starts at the live muzzle")
                check((tip - origin).normalized().dot(dir) > 0.997, "Telegraph points along the live path")
                if volleys == 0 and pattern.turn_degrees_per_second != 0:
                    velocities[id] = velocity
                if volleys == 1 and not velocities.is_empty():
                    var first: int = velocities.keys()[0]
                    check(state.boss_bolts.has(first), "Lead curved shot is still in flight")
                    if state.boss_bolts.has(first):
                        var old_heading: Vector3 = velocities[first]
                        var new_heading: Vector3 = state.boss_bolts[first]
                        var turn := rad_to_deg(old_heading.signed_angle_to(new_heading, Vector3.UP))
                        check(absf(turn - pattern.turn_degrees_per_second * pattern.interval_seconds) < 1.5,
                            "Curvature rotates live velocity while preserving speed")
            fired += born.size()
            stages += 1
            volleys += 1
        check(sampled and volleys == volley_counts[n], "Complete generated pattern " + pattern.resource_name)
    press(KEY_BRACKETRIGHT)
    await process_frame
    check(hud.text.contains("1/22"), "Next wraps to first")
    press(KEY_BRACKETLEFT)
    await process_frame
    check(hud.text.contains("22/22"), "Previous wraps to last")
    for frame in 400:
        await process_frame
        if hud.text.contains("1/22"):
            break
    check(hud.text.contains("1/22"), "Rotation after the final generated pattern returns to the first preset")
    check(game.blast_node_pattern.resource_name == "BLAST NODE RING" and
        game.forge_gunner_pattern.resource_name == "FORGE GUNNER FAN", "Ordinary shooters use Inspector resources")
    if "atlas" in OS.get_cmdline_user_args():
        var file := FileAccess.open("res://cpp/.cache/barrage-atlas.json", FileAccess.WRITE)
        file.store_string(JSON.stringify(atlas))
    print("GENERATED_BARRAGES: %d complete patterns / %d stages / %d bolts" % [atlas.size(), stages, fired])
