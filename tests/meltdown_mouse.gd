extends RefCounted

static func move(game: Node3D, pixels: Vector2) -> void:
    var event := InputEventMouseMotion.new()
    event.screen_relative = pixels
    game.get_viewport().push_input(event, true)

static func aim_at(game: Node3D, target: Vector3) -> void:
    var camera: Camera3D = game.get_node("Camera")
    var forward := -camera.basis.z
    var direction := target - (game.get_node("Player") as Node3D).position
    forward.y = 0
    direction.y = 0
    var angle := forward.signed_angle_to(direction, Vector3.UP)
    move(game, Vector2(-angle / 0.0025, 0))

static func aim_reticle(game: Node3D, target: Vector3) -> void:
    aim_at(game, target)
    var camera: Camera3D = game.get_node("Camera")
    var marker: Label = game.get_node("HUD/Aim")
    var pivot: Vector3 = game.get_node("Player").position + Vector3.UP * 1.25
    for i in 20:
        var ray := camera.project_ray_normal(marker.get_global_rect().get_center())
        var desired := camera.global_position.direction_to(target)
        var yaw := Vector3(ray.x, 0, ray.z).signed_angle_to(Vector3(desired.x, 0, desired.z), Vector3.UP)
        var pitch := asin(desired.y) - asin(ray.y)
        var gain := clampf(camera.position.distance_to(target) / maxf(1, pivot.distance_to(target)), 1, 5)
        if absf(yaw) + absf(pitch) < 0.0002:
            break
        move(game, Vector2(-yaw / 0.0025, -pitch / 0.002) * gain * 0.8)
