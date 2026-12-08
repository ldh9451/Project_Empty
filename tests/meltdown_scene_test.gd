extends SceneTree

const Mouse = preload("res://tests/meltdown_mouse.gd")

var failures := 0

func check(condition: bool, message: String) -> void:
    if not condition:
        failures += 1
        push_error(message)

func _initialize() -> void:
    run.call_deferred()

func key_event(code: Key, pressed: bool) -> void:
    var event := InputEventKey.new()
    event.physical_keycode = code
    event.pressed = pressed
    Input.parse_input_event(event)

func mouse_button(button: MouseButton, pressed: bool) -> void:
    var event := InputEventMouseButton.new()
    event.button_index = button
    event.pressed = pressed
    Input.parse_input_event(event)

func run() -> void:
    var packed := load("res://scenes/meltdown.tscn") as PackedScene
    check(packed != null, "MELTDOWN scene loads")
    if packed == null:
        quit(1)
        return
    var game = packed.instantiate()
    root.add_child(game)
    game.set_muted(true)
    game.set_training(true)
    await physics_frame
    await physics_frame
    check(game.get_node("Camera").is_current(), "Player camera is active")
    check(game.get_snapshot().enemy_count == 3, "Combat and pillar training targets spawn")
    var start: Vector3 = game.get_snapshot().player
    var camera: Camera3D = game.get_node("Camera")
    var camera_offset := camera.position - start
    var initial_view := camera.transform
    var marker: Label = game.get_node("HUD/Aim")
    var fixed_pixel := marker.get_global_rect().get_center()
    check((fixed_pixel / root.get_visible_rect().size).distance_to(Vector2(0.5, 0.48)) < 0.002 and
        fixed_pixel.x > camera.unproject_position(start).x, "Reticle is anchored to the right of the player")
    var windowed := DisplayServer.get_name() != "headless"
    if windowed:
        check(Input.mouse_mode == Input.MOUSE_MODE_CAPTURED, "Combat captures the mouse")
        Input.mouse_mode = Input.MOUSE_MODE_VISIBLE
        await physics_frame
        await physics_frame
        check(Input.mouse_mode == Input.MOUSE_MODE_CAPTURED, "Combat repairs lost mouse capture")
    Mouse.move(game, Vector2(TAU / 0.0025, 0))
    check(camera.transform.is_equal_approx(initial_view), "A full orbit returns to the same shoulder framing")
    Mouse.move(game, Vector2(640, 0))
    var turn := Basis(Vector3.UP, -1.6)
    check(camera.basis.is_equal_approx(turn * initial_view.basis) and
        camera.position.is_equal_approx(start + turn * camera_offset), "Right mouse motion orbits horizontally at fixed height and pitch")
    var turned := camera.transform
    Mouse.move(game, Vector2(0, -2000))
    var up := camera.transform
    check(is_equal_approx(camera.basis.get_euler().x, deg_to_rad(6)) and camera.position.y > 0,
        "Looking up stops at six degrees above horizontal and stays above the floor")
    Mouse.move(game, Vector2(0, -1000))
    check(camera.transform.is_equal_approx(up), "Excess upward movement stays clamped")
    Mouse.move(game, Vector2(0, 2000))
    check(is_equal_approx(camera.basis.get_euler().x, deg_to_rad(-38)), "Looking down stops at 38 degrees")
    Input.action_press("md_forward")
    for i in 10:
        await physics_frame
    Input.action_release("md_forward")
    var forward := -turned.basis.z
    forward.y = 0
    var displacement: Vector3 = game.get_snapshot().player - start
    var facing: Vector3 = -game.get_node("Player").basis.z
    check(facing.dot(forward.normalized()) > 0.999, "Combat aim follows the rotated view")
    check(displacement.length() > 0.3 and displacement.normalized().dot(forward.normalized()) > 0.999,
        "W follows the rotated view")
    check(fixed_pixel.is_equal_approx(marker.get_global_rect().get_center()), "Moving and pitching preserve the HUD anchor")
    game.restart()
    check(camera.transform.is_equal_approx(initial_view), "Restart restores the authored view")
    key_event(KEY_SPACE, true)
    for i in 8:
        await physics_frame
    check(game.get_node("Player").position.y > 0.3 and game.get_snapshot().dash_left == 0,
        "Physical Space lifts the body without triggering dash")
    check(camera.position.is_equal_approx(start + camera_offset), "Camera stays steady during jump")
    for i in 40:
        await physics_frame
    check(game.get_snapshot().player.y == 0, "Held Space lands without repeated jumps")
    key_event(KEY_SPACE, false)
    key_event(KEY_SHIFT, true)
    for i in 3:
        await physics_frame
    check(game.get_snapshot().dash_left > 0 and game.get_snapshot().player.y == 0,
        "Physical Shift dashes without triggering jump")
    key_event(KEY_SHIFT, false)
    game.restart()
    var anchor := camera.unproject_position(start) / root.get_visible_rect().size
    check(camera.projection == Camera3D.PROJECTION_PERSPECTIVE and camera_offset.x > 0 and
        anchor.x < 0.5 and anchor.x > 0.3 and anchor.y > 0.55 and anchor.y < 0.8,
        "Right shoulder framing leaves room in front of the player")
    Input.action_press("md_right")
    for i in 30:
        await physics_frame
    Input.action_release("md_right")
    var finish: Vector3 = game.get_snapshot().player
    check(finish.distance_to(start) > 2.0, "Real input moves the native player")
    check((camera.position - finish).is_equal_approx(camera_offset), "Camera tracks player with fixed rotation and offset")
    check(camera.unproject_position(finish).distance_to(camera.unproject_position(start)) > 30, "Movement remains visible against the ground")
    game.restart()
    Mouse.move(game, Vector2(860, 0))
    Mouse.aim_at(game, Vector3(0, 0, -2))
    Input.action_press("md_heavy")
    for i in 20:
        await physics_frame
    Input.action_release("md_heavy")
    check(game.get_snapshot().hits == 1 and game.get_snapshot().heat == 20, "Mouse aim and real heavy input damage target and charge heat")
    game.restart()
    Mouse.aim_reticle(game, Vector3(0, 0.65, -2))
    mouse_button(MOUSE_BUTTON_LEFT, true)
    for i in 10:
        await physics_frame
    mouse_button(MOUSE_BUTTON_LEFT, false)
    check(game.get_snapshot().hits == 1 and game.get_snapshot().heat == 10, "Physical left button shoots a round")
    Mouse.aim_reticle(game, Vector3(-3.5, 1.65, -1.5))
    var launch_camera := camera.global_transform
    var pillar_face = AABB(Vector3(-4, 0, -2), Vector3(1, 5, 1)).intersects_ray(
        launch_camera.origin, camera.project_ray_normal(fixed_pixel))
    check(pillar_face != null, "Fixed screen ray points at the pillar face")
    mouse_button(MOUSE_BUTTON_RIGHT, true)
    for i in 4:
        await physics_frame
    check(game.get_snapshot().grappling and game.get_node("GrappleWire").visible and game.get_snapshot().player.y > 0.1,
        "Physical right button attaches to the pillar and pulls upward with a visible cable")
    check(fixed_pixel.is_equal_approx(marker.get_global_rect().get_center()), "Grapple and target depth leave the reticle fixed")
    var cable: MeshInstance3D = game.get_node("GrappleWire")
    var endpoint := cable.to_global(Vector3(0, 0, -0.5))
    check(pillar_face != null and endpoint.distance_to(pillar_face) < 0.025, "Cable ends at the surface selected on screen")
    if "capture" in OS.get_cmdline_user_args():
        await RenderingServer.frame_post_draw
        check(root.get_texture().get_image().save_png("res://cpp/.cache/meltdown-wire.png") == OK, "Grapple capture saves")
    for i in 40:
        await physics_frame
    mouse_button(MOUSE_BUTTON_RIGHT, false)
    check(not game.get_snapshot().grappling and not game.get_node("GrappleWire").visible, "Holding RMB does not refire")
    await physics_frame
    game.restart()
    Mouse.aim_reticle(game, Vector3(6.01, 1.4, -4.35))
    key_event(KEY_CTRL, true)
    mouse_button(MOUSE_BUTTON_RIGHT, true)
    for i in 3:
        await physics_frame
    check(game.get_snapshot().hauling and game.get_node("HauledStone").visible,
        "Ctrl and right mouse reel an upper stone from the wall")
    mouse_button(MOUSE_BUTTON_RIGHT, false)
    key_event(KEY_CTRL, false)
    for i in 90:
        await physics_frame
    check(not game.get_snapshot().hauling and game.get_snapshot().player.is_equal_approx(start),
        "Haul finishes without dragging the player")
    game.restart()
    key_event(KEY_SPACE, true)
    for i in 4:
        await physics_frame
    key_event(KEY_SPACE, false)
    Mouse.move(game, Vector2(0, -1200))
    mouse_button(MOUSE_BUTTON_RIGHT, true)
    for i in 3:
        await physics_frame
    check(game.get_snapshot().air_anchor, "Airborne cast into the sky summons a rune")
    mouse_button(MOUSE_BUTTON_RIGHT, false)
    for i in 15:
        await physics_frame
    key_event(KEY_C, true)
    for i in 8:
        await physics_frame
    check(game.get_snapshot().boosting and game.get_snapshot().censer_heat > 0, "C boosts during the recoil leap")
    if "capture" in OS.get_cmdline_user_args():
        await RenderingServer.frame_post_draw
        check(root.get_texture().get_image().save_png("res://cpp/.cache/shrine-boost.png") == OK, "Censer capture saves")
    for i in 80:
        await physics_frame
    check(game.get_snapshot().censer_cooling > 0 and game.get_node("HUD/Censer").text.contains("COOLING"),
        "Overheating locks the boost and displays its cooldown")
    key_event(KEY_C, false)
    game.restart()
    game.notification(Node.NOTIFICATION_APPLICATION_FOCUS_OUT)
    if windowed:
        check(Input.mouse_mode == Input.MOUSE_MODE_VISIBLE, "Losing focus releases the mouse")
    var paused_view := camera.transform
    Mouse.move(game, Vector2(300, -200))
    check(camera.transform.is_equal_approx(paused_view), "Focus loss stops camera rotation")
    var before_pause: Dictionary = game.get_snapshot()
    await physics_frame
    await physics_frame
    check(game.get_snapshot().paused and game.get_snapshot().elapsed == before_pause.elapsed, "Focus loss pauses simulation")
    game.notification(Node.NOTIFICATION_APPLICATION_FOCUS_IN)
    check(not game.get_snapshot().paused, "Returning focus resumes an automatically paused fight")
    if windowed:
        check(Input.mouse_mode == Input.MOUSE_MODE_CAPTURED, "Returning focus immediately captures the mouse")
    key_event(KEY_ESCAPE, true)
    for i in 3:
        await physics_frame
    key_event(KEY_ESCAPE, false)
    await physics_frame
    game.notification(Node.NOTIFICATION_APPLICATION_FOCUS_OUT)
    game.notification(Node.NOTIFICATION_APPLICATION_FOCUS_IN)
    check(game.get_snapshot().paused, "A manual pause survives switching windows")
    if windowed:
        check(Input.mouse_mode == Input.MOUSE_MODE_VISIBLE, "A manual pause keeps the cursor free")
    key_event(KEY_ESCAPE, true)
    for i in 3:
        await physics_frame
    key_event(KEY_ESCAPE, false)
    Mouse.move(game, Vector2(-200, 0))
    check(not game.get_snapshot().paused and not camera.transform.is_equal_approx(paused_view),
        "Escape resumes mouse turning")
    if windowed:
        check(Input.mouse_mode == Input.MOUSE_MODE_CAPTURED, "Resuming captures the mouse again")
    for i in 3:
        game.restart()
        await physics_frame
        check(game.get_snapshot().hp == 100 and game.get_snapshot().hits == 0, "Repeated restart resets combat")
    game.queue_free()
    await process_frame
    print("MELTDOWN_SCENE_TEST: %s failures" % failures)
    quit(0 if failures == 0 else 1)
