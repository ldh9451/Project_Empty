extends SceneTree

const Mouse = preload("res://tests/meltdown_mouse.gd")

func _initialize() -> void:
    run.call_deferred()

func run() -> void:
    var game = load("res://scenes/meltdown.tscn").instantiate()
    root.add_child(game)
    game.set_muted(true)
    game.set_training(false)
    var player: Node3D = game.get_node("Player")
    var launch := Vector3(15, 0, -2.45)
    Mouse.aim_at(game, launch)
    Input.action_press("md_forward")
    for step in 205:
        await physics_frame
        if player.position.distance_to(launch) < 0.1:
            break
    Input.action_release("md_forward")
    Mouse.aim_at(game, player.position + Vector3.LEFT)
    Mouse.move(game, Vector2(0, -1200))
    Input.action_press("md_jump")
    for step in 17:
        await physics_frame
    Input.action_release("md_jump")
    Input.action_press("md_grapple")
    await physics_frame
    Input.action_release("md_grapple")
    for step in 85:
        await physics_frame
        # Turn across the wall at the crest of the rune leap, then land on it.
        if step == 23:
            Mouse.aim_at(game, player.position + Vector3.FORWARD)
            Input.action_press("md_boost")
        if player.position.z < -4.4:
            Input.action_release("md_boost")
    Input.action_release("md_boost")
    var perch := player.position
    if absf(perch.y - 3.0) > 0.02 or game.get_snapshot().finished:
        push_error("Combat replay failed to reach the 3m wall: %s" % perch)
        quit(1)
        return

    var intervals := PackedInt64Array()
    var previous := 0
    var duration := 300 if "realtime" in OS.get_cmdline_user_args() else 60
    var until_tick := Engine.get_physics_frames() + duration
    while Engine.get_physics_frames() < until_tick:
        await process_frame
        var now := Time.get_ticks_usec()
        if previous > 0:
            intervals.append(now - previous)
        previous = now
    if intervals.is_empty():
        push_error("No rendered frame intervals recorded during wall pursuit")
        quit(1)
        return
    intervals.sort()
    var slow := 0
    var missed_refresh := 0
    for interval in intervals:
        if interval > 16667:
            slow += 1
        if interval > 33333:
            missed_refresh += 1
    print("WALL_FRAME_MS n=%d p50=%.2f p95=%.2f max=%.2f over16=%d over33=%d pos=%s" % [intervals.size(),
        intervals[intervals.size() / 2] / 1000.0, intervals[ceili(intervals.size() * 0.95) - 1] / 1000.0,
        intervals[-1] / 1000.0, slow, missed_refresh, perch])
    var stayed: bool = player.position.distance_to(perch) < 0.02 and not game.get_snapshot().finished
    Input.action_press("md_back")
    for step in 68:
        await physics_frame
    Input.action_release("md_back")
    var ground := player.position
    var before: Array = game.get_snapshot().enemies
    for step in 30:
        await physics_frame
    var after: Array = game.get_snapshot().enemies
    var resumed := false
    for i in mini(before.size(), after.size()):
        if ground.distance_to(after[i].position) < ground.distance_to(before[i].position) - 0.1:
            resumed = true
    var passed := stayed and is_zero_approx(ground.y) and resumed
    if not passed:
        push_error("Enemies must resume pursuing the player after they descend from the wall")
    game.queue_free()
    await process_frame
    quit(0 if passed else 1)
