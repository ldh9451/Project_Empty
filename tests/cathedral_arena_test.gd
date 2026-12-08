extends SceneTree

const Mouse = preload("res://tests/meltdown_mouse.gd")
var failures := 0

func check(ok: bool, message: String) -> void:
    print("PASS: " if ok else "FAIL: ", message)
    if not ok:
        failures += 1

func _initialize() -> void:
    run.call_deferred()

func release_movement() -> void:
    for action in ["md_forward", "md_back", "md_left", "md_right"]:
        Input.action_release(action)

func walk_to(game: Node3D, target: Vector3, frames: int = 360) -> void:
    for i in frames:
        var position: Vector3 = game.get_snapshot().player
        var direction := target - position
        direction.y = 0
        if direction.length() < 0.12:
            break
        direction = direction.normalized()
        var camera: Camera3D = game.get_node("Camera")
        var right := camera.basis.x
        var back := camera.basis.z
        right.y = 0
        back.y = 0
        var x := direction.dot(right.normalized())
        var z := direction.dot(back.normalized())
        release_movement()
        Input.action_press("md_right" if x > 0 else "md_left", absf(x))
        Input.action_press("md_back" if z > 0 else "md_forward", absf(z))
        await physics_frame
    release_movement()
    await physics_frame

func run() -> void:
    for filename in ["pillar_tall", "pillar_broken", "gothic_arch", "stone_bridge", "stone_stairs", "grapple_anchor", "combat_plaza", "cathedral_arena"]:
        check(load("res://resources/meltdown/maps/cathedral/assets/" + filename + ".glb") is PackedScene, filename + " imported")
    var game = load("res://scenes/cathedral_arena.tscn").instantiate()
    root.add_child(game)
    game.set_muted(true)
    await physics_frame
    await physics_frame
    check(game.get_snapshot().training and game.get_snapshot().static_box_count > 50, "Native test geometry active")
    check(game.get_snapshot().enemy_count == 3 and game.get_snapshot().environment.is_empty(), "Original targets retained; original obstacles replaced")
    check(not game.get_node("PalaceCourtyard").visible, "Original palace hidden only in test scene")
    var marker: Label = game.get_node("HUD/Aim")
    var pixel := marker.get_global_rect().get_center()
    Mouse.aim_reticle(game, Vector3(-8, 2.9, -0.85))
    Input.action_press("md_grapple")
    for i in 5:
        await physics_frame
    check(game.get_snapshot().grappling and game.get_snapshot().player.y > 0.1, "Real RMB input pulls toward cathedral ring")
    check(game.get_node("GrappleWire").visible and marker.get_global_rect().get_center().is_equal_approx(pixel), "Wire visible and crosshair stable")
    var endpoint: Vector3 = game.get_snapshot().wire_target
    check(endpoint.x < -7 and endpoint.y > 2 and endpoint.z > -1.5, "Wire endpoint lies on the ring proxy")
    if "capture" in OS.get_cmdline_user_args():
        await RenderingServer.frame_post_draw
        root.get_texture().get_image().save_png(OS.get_cmdline_user_args()[-1] + "/cathedral-grapple.png")
    Input.action_release("md_grapple")
    game.restart()
    await walk_to(game, Vector3(-9, 0, 0))
    await walk_to(game, Vector3(-9, 0, -9), 180)
    print("STAIR_END: ", game.get_snapshot().player)
    check(game.get_snapshot().player.y > 1.3 and game.get_snapshot().player.z < -7.5, "Walk up GLB staircase onto bridge")
    if "capture" in OS.get_cmdline_user_args():
        await RenderingServer.frame_post_draw
        root.get_texture().get_image().save_png(OS.get_cmdline_user_args()[-1] + "/cathedral-bridge.png")
    game.restart()
    Mouse.aim_reticle(game, Vector3(0, 0.65, -2))
    Input.action_press("md_fire")
    for i in 12:
        await physics_frame
    Input.action_release("md_fire")
    check(game.get_snapshot().hits >= 1 and game.get_snapshot().heat > 0, "Original shooting and heat work")
    game.restart()
    check(game.get_snapshot().player.is_zero_approx() and game.get_snapshot().static_box_count > 50, "Restart restores test arena")
    game.set_training(false)
    check(game.get_snapshot().training, "F1 cannot accidentally enter default waves with test geometry")
    Mouse.move(game, Vector2(1256, -1000))
    Input.action_press("md_jump")
    for i in 6:
        await physics_frame
    Input.action_release("md_jump")
    Input.action_press("md_grapple")
    for i in 2:
        await physics_frame
    check(game.get_snapshot().air_anchor, "Existing air-anchor movement remains available")
    var rune_visible := false
    for node in game.get_children():
        if node is MeshInstance3D and str(node.name).begins_with("DungeonChunk_") and node.mesh != null:
            rune_visible = true
    check(rune_visible, "Temporary air anchor is rendered over imported architecture")
    Input.action_release("md_grapple")
    for i in 30:
        if not game.get_snapshot().grappling:
            break
        await physics_frame
    Input.action_press("md_boost")
    for i in 3:
        await physics_frame
    check(game.get_snapshot().boosting and game.get_snapshot().censer_heat > 0, "C air boost and its heat remain active")
    Input.action_release("md_boost")
    game.restart()
    await walk_to(game, Vector3(2, 0, 0))
    await walk_to(game, Vector3(2, 0, -14))
    await walk_to(game, Vector3(0, 0, -14))
    await walk_to(game, Vector3(0, 0, -21))
    check(game.get_snapshot().player.z < -20.5, "Gothic arch opening remains traversable")
    game.restart()
    if "capture" in OS.get_cmdline_user_args():
        var camera: Camera3D = game.get_node("Camera")
        game.set_physics_process(false)
        camera.position = Vector3(27, 25, 31)
        camera.look_at(Vector3(0, 1, -3))
        await RenderingServer.frame_post_draw
        root.get_texture().get_image().save_png(OS.get_cmdline_user_args()[-1] + "/cathedral-overview.png")
    game.queue_free()
    await process_frame
    print("CATHEDRAL_ARENA_TEST: ", failures, " failures")
    quit(1 if failures else 0)
