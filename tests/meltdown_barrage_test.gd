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
    # Keep the stationary observer alive for a complete rotation.
    var rotation: Array = patterns.duplicate()
    for i in rotation.size():
        rotation[i] = patterns[i].duplicate()
        rotation[i].resource_name = patterns[i].resource_name
        rotation[i].damage = 0.1
    game.boss_patterns = rotation
    game.restart()
    check(catalog.size() == 22, "All 22 Inspector presets are assigned")
    var names := {}
    for pattern in catalog:
        names[pattern.resource_name] = true
    check(names.size() == 22, "All preset names are distinct")
    var original_speeds := [6.0, 5.5, 4.2, 5.4, 7.0, 5.0, 5.8, 4.4, 5.0, 5.2]
    for i in catalog.size():
        var speed: float = original_speeds[i] if i < 10 else 4.5
        check(is_equal_approx(catalog[i].speed_mps, 2 * speed), "Preset uses twice its original speed")
        var elevations := {}
        for pitch in catalog[i].pitch_offsets_degrees:
            elevations[pitch] = true
        check(elevations.size() >= 2, "Every boss preset has multiple elevations")
    var tell: MeshInstance3D = game.get_node("WardenTelegraph")
    var hud: Label = game.get_node("HUD/Boss")
    var known := {}
    var pattern_index := 0
    var step_index := 0
    var total_bolts := 0
    var total_steps := 0
    var wrapped := false
    var capture := "capture" in OS.get_cmdline_user_args()
    for frame in 12000:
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
        check(origin.is_equal_approx(Vector3(-step.muzzle_offset_m, 0.65, -2)), "Telegraph uses authored muzzle")
        for i in mini(born.size(), angles.size()):
            var angle := deg_to_rad(angles[i])
            var pitches: PackedFloat32Array = pattern.pitch_offsets_degrees
            var pitch := 0.0 if pitches.is_empty() else deg_to_rad(pitches[(i + step_index) % pitches.size()])
            var direction := Vector3(sin(angle) * cos(pitch), sin(pitch), cos(angle) * cos(pitch))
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
    check(total_steps == 124 and total_bolts == 1208, "Legacy presets fire four full sequences")
    game.boss_patterns = patterns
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
    await test_sizes(game, catalog)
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
    var per_volley := [40, 33, 37, 40, 37, 12, 32, 24, 18, 30, 24, 24]
    var volley_counts := [12, 12, 12, 12, 12, 36, 16, 20, 20, 16, 24, 12]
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
        var live_pitches := {}
        var sample_delay := 0
        for frame in 1050:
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
            for k in born.size():
                var live: Vector3 = state.boss_bolts[born[k]]
                var seed: Vector3 = pattern.stamp[k % pattern.stamp.size()]
                check(is_equal_approx(live.length(), seed.y * 9.0), "Every generated shot uses twice its original speed")
                live_pitches[roundi(1000 * live.y / live.length())] = true
            if not born.is_empty() and vertices.size() >= 6:
                var id: int = born[0]
                var seed: Vector3 = pattern.stamp[0]
                var heading := deg_to_rad(seed.x + volleys * pattern.rotation_per_volley)
                var pitches: PackedFloat32Array = pattern.pitch_offsets_degrees
                var pitch := 0.0 if pitches.is_empty() else deg_to_rad(pitches[volleys % pitches.size()])
                var dir := Vector3(sin(heading) * cos(pitch), sin(pitch), cos(heading) * cos(pitch))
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
                        old_heading.y = 0
                        new_heading.y = 0
                        var turn := rad_to_deg(old_heading.signed_angle_to(new_heading, Vector3.UP))
                        check(absf(turn - pattern.turn_degrees_per_second * pattern.interval_seconds) < 1.5,
                            "Curvature rotates live velocity while preserving speed")
            fired += born.size()
            stages += 1
            volleys += 1
        check(live_pitches.size() >= 2, "Multiple elevations actually fire for " + pattern.resource_name)
        check(sampled and volleys == volley_counts[n], "Complete generated pattern " + pattern.resource_name)
    press(KEY_BRACKETRIGHT)
    await process_frame
    check(hud.text.contains("1/22"), "Next wraps to first")
    press(KEY_BRACKETLEFT)
    await process_frame
    check(hud.text.contains("22/22"), "Previous wraps to last")
    for frame in 1050:
        await process_frame
        if hud.text.contains("1/22"):
            break
    check(hud.text.contains("1/22"), "Rotation after the final generated pattern returns to the first preset")
    check(game.blast_node_pattern.resource_name == "BLAST NODE RING" and
        game.forge_gunner_pattern.resource_name == "FORGE GUNNER FAN", "Ordinary shooters use Inspector resources")
    for pattern: Resource in [game.blast_node_pattern, game.forge_gunner_pattern]:
        game.boss_patterns = [pattern]
        game.restart()
        press(KEY_1)
        var is_ring: bool = pattern == game.blast_node_pattern
        var expected := 64 if is_ring else 36
        var speed := 9.0 if is_ring else 12.0
        var seen := {}
        var elevations := {}
        for frame in 145:
            await process_frame
            var bolts: Dictionary = game.get_snapshot().boss_bolts
            for id in bolts:
                if not seen.has(id):
                    seen[id] = true
                    var velocity: Vector3 = bolts[id]
                    check(is_equal_approx(velocity.length(), speed), "Ordinary enemy preset speed")
                    elevations[roundi(velocity.y * 100)] = true
            if seen.size() >= expected:
                break
        check(seen.size() == expected and elevations.size() >= 2, "Ordinary enemy preset count and elevations")
    if "atlas" in OS.get_cmdline_user_args():
        var file := FileAccess.open("res://cpp/.cache/barrage-atlas.json", FileAccess.WRITE)
        file.store_string(JSON.stringify(atlas))
    check(fired == 5372 and stages == 204, "Generated presets fire all authored lanes across four cycles")
    print("GENERATED_BARRAGES: %d complete patterns / %d stages / %d bolts" % [atlas.size(), stages, fired])

func test_sizes(game: Node, catalog: Array) -> void:
    var json: JSON = load("res://resources/meltdown/combat/barrages/barrage_catalog.json")
    var data: Dictionary = json.data.duplicate(true)
    var mixed: Resource = catalog[4].duplicate()
    var row: Dictionary = data.patterns.triple_tap
    # Change only the in-memory JSON. A type default, a pattern override and one slot share the same loader.
    data.type_diameters_m.sequence = 0.24
    row.volleys = 2
    row.speed_mps = 8
    row.lane_offsets_degrees = [-5, 0, 5]
    row.shot_diameters_m = {"2": 0.6}
    check(mixed.read_catalog("triple_tap", data) and is_equal_approx(mixed.diameter_m, 0.24),
        "Type-wide default is loaded from JSON")
    row.diameter_m = 0.4
    check(mixed.read_catalog("triple_tap", data) and mixed.steps.size() == 2, "JSON controls pattern size and volley count")
    game.boss_patterns = [mixed]
    game.restart()
    press(KEY_1)
    var tell: MeshInstance3D = game.get_node("WardenTelegraph")
    var shape: Mesh = game.get_node("SpiritBolt").mesh
    var known := {}
    var widths := PackedFloat32Array()
    for frame in 170:
        if tell.visible:
            var verts: PackedVector3Array = tell.mesh.surface_get_arrays(0)[Mesh.ARRAY_VERTEX]
            widths.clear()
            for j in range(0, verts.size(), 6):
                widths.append(verts[j].distance_to(verts[j + 1]))
        await process_frame
        var state: Dictionary = game.get_snapshot()
        for id in state.boss_bolts:
            if known.has(id):
                continue
            var slot := known.size() % 3
            var expected := 0.6 if slot == 1 else 0.4
            known[id] = true
            check(slot < widths.size() and is_equal_approx(widths[slot], expected), "Telegraph has shot diameter")
            check(is_equal_approx(2.0 * state.boss_bolt_radii[id], expected), "Runtime collision radius follows JSON")
            var velocity: Vector3 = state.boss_bolts[id]
            check(is_equal_approx(velocity.length(), 8), "JSON controls live speed")
            var found := false
            for node in game.get_children():
                if node is MeshInstance3D and node.visible and node.mesh == shape and node.position.is_equal_approx(state.boss_bolt_positions[id]):
                    found = node.scale.is_equal_approx(Vector3.ONE * expected)
                    break
            check(found, "Rendered orb uses the same diameter")
        if known.size() >= 6:
            break
    check(known.size() == 6, "Changing lanes and volleys produces exactly six shots")
    check(is_equal_approx(catalog[4].shot_diameters_m[3], 0.64) and is_equal_approx(catalog[4].diameter_m, 0.32),
        "Shipped tap pattern has one large center shot")
    check(is_equal_approx(catalog[12].diameter_m, 0.46) and is_equal_approx(catalog[15].diameter_m, 0.28),
        "Pattern-wide and mirrored type diameters load")
    row.shot_diameters_m = {"9": 0.8}
    check(not mixed.read_catalog("triple_tap", data), "Invalid slot rejected")
