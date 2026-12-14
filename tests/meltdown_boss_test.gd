extends "res://tests/meltdown_playthrough.gd"

func check(ok: bool, label: String) -> void:
    if not ok:
        failures += 1
        push_error(label)

func capture(label: String) -> void:
    if "capture" in OS.get_cmdline_user_args():
        await RenderingServer.frame_post_draw
        check(root.get_texture().get_image().save_png("res://cpp/.cache/kiln-" + label + ".png") == OK,
            "Boss room screenshot saved")

func run() -> void:
    game = load("res://scenes/kiln_boss.tscn").instantiate()
    root.add_child(game)
    game.set_muted(true)
    await process_frame
    var state: Dictionary = game.get_snapshot()
    check(state.wave == 5 and state.enemies.size() == 1 and state.enemies[0].hp == 260,
        "Standalone room starts the campaign boss at full health")
    var hud: Label = game.get_node("HUD/Boss")
    var drake: Node3D = game.find_child("Drake", true, false)
    check(drake != null and (-drake.global_basis.z).dot(state.player - drake.global_position) > 0.0,
        "Drake faces the player before locking the first barrage")
    check(game.get_node("Kiln").visible and hud.visible and hud.text.contains("NYXARA / ASTRAL DRAKE"),
        "Chamber scenery and the drake's health are visible")
    check(game.has_node("Player/VisualRoot/Rig/Stance/Torso/Helm"), "Knight is equipped")
    var wing: Node3D = drake.get_node("WingR")
    var wing_start := wing.rotation
    await capture("arrival")
    for i in 180:
        if hud.text.contains("VOLLEY"):
            break
        await process_frame
    check(hud.text.contains("VOLLEY"), "Distant boss telegraphs volley")
    check(not wing.rotation.is_equal_approx(wing_start), "Wings move while approaching")
    await capture("volley")
    var saw_slam := false
    var saw_breath := false
    var saw_lift := false
    for i in 3600:
        state = game.get_snapshot()
        if state.finished:
            break
        if hud.text.contains("VOLLEY") and drake.get_node("Skull/Breath").visible:
            saw_breath = true
        if hud.text.contains("SLAM") and drake.get_node("ShoulderR").rotation.z > 0.45:
            saw_lift = true
        if not saw_slam and hud.text.contains("SLAM"):
            saw_slam = true
            var tell: MeshInstance3D = game.get_node("WardenTelegraph")
            var vertices: PackedVector3Array = tell.mesh.surface_get_arrays(0)[Mesh.ARRAY_VERTEX]
            var edge := tell.global_transform.basis * vertices[1]
            check(is_equal_approx(edge.length(), 3.4), "Slam telegraph matches the 3.4m world-space hit radius")
            await capture("slam")
        drive(state, 0)
        await process_frame
    release_controls()
    check(saw_breath and saw_lift, "Breath and raised claws signal distinct attacks")
    check(saw_slam and state.finished and state.won and not hud.visible,
        "Player approaches, fights through the close-range pattern and clears the room")
    check(not game.get_node("WardenTelegraph").visible, "Defeat immediately clears the attack preview")
    await create_timer(1.1).timeout
    check(is_instance_valid(drake) and not drake.is_visible_in_tree(), "The drake burns away on victory")
    game.restart()
    check(game.get_snapshot().enemies[0].hp == 260 and hud.visible, "Standalone retry restores the Warden")
    Mouse.aim_reticle(game, Vector3(5.5, 1, 4.5))
    Input.action_press("md_grapple")
    await process_frame
    await process_frame
    Input.action_release("md_grapple")
    check(game.get_snapshot().grappling, "Boss arena baffle accepts the wire")
    Input.action_press("md_fire")
    for frame in 1500:
        state = game.get_snapshot()
        if state.finished:
            break
        Mouse.aim_reticle(game, state.enemies[0].position + Vector3.UP)
        await process_frame
    Input.action_release("md_fire")
    check(state.won, "Player can fire during the pull and defeat the Warden with the base gun")
    game.set_training(true)
    check(not game.get_node("Kiln").visible and not hud.visible and game.get_snapshot().environment.size() == 4,
        "Training restores dungeon scenery and removes boss HUD")
    game.queue_free()
    await process_frame
    game = load("res://scenes/moonfire_boss.tscn").instantiate()
    root.add_child(game)
    game.set_muted(true)
    await process_frame
    check(game.get_node("HUD/Boss").text.contains("DOKKAEBI") and game.find_child("Furnace", true, false)
        and game.has_node("Player/VisualRoot/Rig/Stride/Coat/Head"), "Moonfire pair still loads with its title")
    game.queue_free()
    await process_frame
    print("MELTDOWN_BOSS_TEST: %d failures" % failures)
    quit(0 if failures == 0 else 1)
