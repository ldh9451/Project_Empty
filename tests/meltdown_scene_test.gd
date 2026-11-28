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
    var windowed := DisplayServer.get_name() != "headless"
    if windowed:
        check(Input.mouse_mode == Input.MOUSE_MODE_CAPTURED, "Combat captures the mouse")
    Mouse.move(game, Vector2(TAU / 0.0025, 0))
    check(camera.transform.is_equal_approx(initial_view), "A full orbit returns to the same shoulder framing")
    Mouse.move(game, Vector2(640, 250))
    var turn := Basis(Vector3.UP, -1.6)
    check(camera.basis.is_equal_approx(turn * initial_view.basis) and
        camera.position.is_equal_approx(start + turn * camera_offset), "Right mouse motion orbits horizontally at fixed height and pitch")
    var turned := camera.transform
    Mouse.move(game, Vector2(0, -900))
    check(camera.transform.is_equal_approx(turned), "Vertical mouse motion leaves the camera level")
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
