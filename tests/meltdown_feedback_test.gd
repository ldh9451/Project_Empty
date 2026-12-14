extends SceneTree

const Mouse = preload("res://tests/meltdown_mouse.gd")

var game: Node3D
var failures := 0

func check(condition: bool, message: String) -> void:
    if not condition:
        failures += 1
        push_error(message)

func _initialize() -> void:
    run.call_deferred()

func capture(name: String) -> void:
    if not OS.get_cmdline_user_args().has("capture"):
        return
    await RenderingServer.frame_post_draw
    var error := root.get_texture().get_image().save_png("res://cpp/.cache/meltdown-v012-%s.png" % name)
    check(error == OK, "Feedback screenshot saves")

func charge_heat(amount: float) -> void:
    for frame in 400:
        if game.get_snapshot().heat >= amount:
            break
        Mouse.aim_at(game, Vector3(0, 0, -2))
        Input.action_press("md_heavy")
        await process_frame
    Input.action_release("md_heavy")
    check(game.get_snapshot().heat >= amount, "Training strikes supply heat through real input")

func tap_gear_action(action: String) -> void:
    Input.action_press(action)
    await process_frame
    await process_frame
    Input.action_release(action)
    await process_frame

func run() -> void:
    game = load("res://scenes/meltdown.tscn").instantiate()
    root.add_child(game)
    game.set_training(true)
    game.set_muted(true)
    await process_frame
    await capture("camera")
    check(game.get_node("HUD/Gear").text.contains("[F] TAKE CANNON"), "Nearest gear is named before taking it")
    await tap_gear_action("md_pickup")
    check(game.get_node("Player/Loadout/Cannon").visible and game.get_snapshot().gear_charges == 3,
        "Taking the barrel equips its mesh and three shots")
    check(not game.get_node("Player/VisualRoot").find_child("Aegis", true, false).visible,
        "Knight stows the decorative buckler while carrying gear")
    await tap_gear_action("md_use_gear")
    check(game.get_snapshot().gear_charges == 2 and game.get_snapshot().projectiles > 0,
        "Using the barrel fires a shot")
    await tap_gear_action("md_pickup")
    check(game.get_node("Player/Loadout/Shield").visible and not game.get_node("Player/Loadout/Cannon").visible,
        "Picking up the plate swaps held models")
    for frame in 18:
        await process_frame
    await tap_gear_action("md_use_gear")
    check(game.get_snapshot().guard_time > 0 and game.get_node("HUD/Gear").text.contains("GUARDING"),
        "Guard stance is active and shown in HUD")
    await capture("gear-guard")
    game.restart()
    check(game.get_snapshot().gear == 0 and game.get_snapshot().gear_drops == 4, "Restart restores practice loadout")
    check(game.get_node("Player/VisualRoot").find_child("Aegis", true, false).visible,
        "Knight restores the buckler with an empty hand")
    await charge_heat(40)
    Input.action_press("md_vent")
    await process_frame
    await process_frame
    Input.action_release("md_vent")
    check(game.get_snapshot().heat == 0, "Q still costs exactly 40")
    check(game.get_node("VentShockwave").visible, "Q creates a visible shockwave")
    check(game.get_node("HUD/Skills").text.contains("-40"), "Q consumption is readable")
    for frame in 12:
        await process_frame
    check(game.get_node("VentShockwave").visible, "Q effect persists beyond initial impact")
    await capture("vent")
    for frame in 20:
        await process_frame
    check(not game.get_node("VentShockwave").visible, "Q shockwave expires")
    game.restart()
    await charge_heat(80)
    Input.action_press("md_overdrive")
    await process_frame
    await process_frame
    Input.action_release("md_overdrive")
    check(game.get_snapshot().heat_mode == 1, "E enters overdrive")
    check(game.get_node("HeatTimer").visible and game.get_node("Player/OverdriveCore").visible,
        "Overdrive has persistent timer ring and core")
    check(game.get_node("HUD/Skills").text.contains("ACTIVE"), "E slot displays remaining time")
    Input.action_press("md_right")
    for frame in 20:
        await process_frame
    Input.action_release("md_right")
    check(game.get_node("HeatTimer").position.distance_to(game.get_snapshot().player) < 0.11,
        "Timer ring follows moving player")
    await capture("overdrive")
    var wing: Node3D = game.get_node("Player/VisualRoot").find_child("PinionL", true, false)
    check(wing.visible and wing.scale.x > 0.95, "Mantle fully unfolds in overdrive")
    for frame in 310:
        await process_frame
    check(game.get_snapshot().heat_mode == 2 and not game.get_node("Player/OverdriveCore").visible,
        "Overdrive shuts off at cooling transition")
    check(game.get_node("HeatTimer").visible and game.get_node("HUD/Skills").text.contains("COOLING"),
        "Cooling is distinct and timed")
    await capture("cooling")
    check(not wing.visible, "Mantle retracts during cooling")
    game.restart()
    check(not game.get_node("HeatTimer").visible and not game.get_node("VentShockwave").visible,
        "Restart clears skill effects")
    var camera: Camera3D = game.get_node("Camera")
    var camera_offset: Vector3 = camera.position - game.get_snapshot().player
    Input.action_press("md_left")
    for frame in 600:
        await process_frame
    Input.action_release("md_left")
    var position: Vector3 = game.get_snapshot().player
    check(is_equal_approx(position.x, -23.0) and absf(position.z) <= 23.001,
        "Player traverses enlarged map and stops inside boundary")
    check((camera.position - position).is_equal_approx(camera_offset), "Camera keeps following at far map boundary")
    check(not game.get_node("HUD/EnemyDirection").text.is_empty(), "Offscreen targets remain discoverable")
    await capture("boundary")
    game.restart()
    check(camera.position.is_equal_approx(camera_offset), "Restart recenters camera")
    Input.action_press("md_forward")
    for frame in 450:
        await process_frame
    Input.action_release("md_forward")
    check(camera.is_position_behind(Vector3(0, 0, -2)) and
        game.get_node("HUD/EnemyDirection").text.contains("BELOW"),
        "Training targets behind the perspective camera are indicated below")
    game.queue_free()
    await process_frame
    print("MELTDOWN_FEEDBACK_TEST: %d failures" % failures)
    quit(0 if failures == 0 else 1)
