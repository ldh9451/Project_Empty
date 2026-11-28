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
