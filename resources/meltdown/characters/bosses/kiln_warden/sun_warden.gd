@tool
extends "res://resources/meltdown/characters/lacquer_rig.gd"

@onready var body: Node3D = $Rig/Furnace
@onready var mask: Node3D = $Rig/Furnace/Mask
@onready var wheel: Node3D = $Rig/Furnace/Wheel
@onready var heart: Node3D = $Rig/Furnace/Heart
@onready var hands := [$Rig/Furnace/Left, $Rig/Furnace/Right]

var last_time := -1.0
var was_slam := false
var was_firing := false
var last_step := 0
var struck_at := -1.0
var fired_at := -1.0
var casting := 0.0

func pose_warden(time: float, warning: bool, slam: bool, lift: float, step: int,
        flash: float, vitality: float, muzzle_height: float) -> void:
    if last_time == time:
        return
    var dt := clampf(time - last_time, 0.0, 0.1)
    last_time = time
    var firing := warning and not slam
    if was_slam and not slam:
        struck_at = time
    if was_firing and (not firing or step > last_step):
        fired_at = time
    was_slam = slam
    was_firing = firing
    last_step = step
    casting = move_toward(casting, float(firing), dt * 4.5)
    var shock := pow(maxf(0.0, 1.0 - (time - struck_at) / 0.38), 2.0)
    var pulse := pow(maxf(0.0, 1.0 - (time - fired_at) / 0.19), 2.0)
    var fury := 1.0 - smoothstep(0.18, 0.55, vitality)
    var breathe := sin(time * 2.9)
    var raised := smoothstep(0.0, 0.86, lift)
    body.position.y = 0.87 + 0.045 * breathe - 0.12 * shock
    body.rotation.x = -0.15 * shock + 0.08 * pulse + 0.07 * raised
    mask.rotation = Vector3(-0.048 * breathe + 0.14 * raised - 0.055 * casting + 0.11 * pulse,
        sin(time * 1.93) * 0.043, 0.05 * sin(time * 2.37) + 0.016 * casting)
    mask.get_node("Jaw").rotation.x = -0.05 - 0.13 * casting - 0.39 * pulse - 0.47 * raised
    wheel.rotation.z += dt * (0.16 + 0.55 * casting + 1.1 * raised + 0.55 * fury)
    wheel.scale = Vector3.ONE * (0.98 + 0.06 * casting + 0.07 * raised + 0.024 * pulse + 0.09 * fury)
    body.get_node("Vents").scale.y = 0.88 + 0.15 * sin(23.0 * time) + 0.34 * raised
    heart.rotation.z -= dt * (0.65 + casting * 2.6 + pulse * 5.0)
    heart.scale = Vector3.ONE * (1.0 + 0.11 * casting + 0.13 * pulse)
    for i in 2:
        var side := i * 2.0 - 1.0
        var arm: Node3D = hands[i]
        var sway := 0.061 * sin(time * 3.1 + side)
        var aim := clampf((muzzle_height - 0.65) * 0.36, 0.0, 0.43)
        arm.rotation.z = side * (0.055 + sway + casting * 0.28 + raised * 1.64)
        arm.rotation.x = 0.14 + sway + casting * (0.33 + aim) + 0.14 * pulse - 0.3 * shock
        arm.get_child(0).rotation.x = 0.08 + casting * 0.21 + 0.18 * pulse + 0.42 * raised
    enamel.set_shader_parameter("flash", clampf(flash * 5.2, 0.0, 0.72))
    enamel.set_shader_parameter("radiance", 0.65 + casting + 1.8 * pulse + 1.65 * raised + fury)
    enamel.set_shader_parameter("awaken", fury)

# A final heat wave consumes the empty shell after combat has stopped.
func play_defeat() -> void:
    var burst := create_tween().set_parallel()
    burst.tween_property(mask, "rotation:x", 0.42, 0.24).set_trans(Tween.TRANS_BACK)
    burst.tween_property(wheel, "scale", Vector3.ONE * 1.22, 0.42)
    burst.tween_property(wheel, "rotation:z", wheel.rotation.z + PI, 0.95)
    burst.tween_property(body, "position:y", 0.36, 0.8).set_trans(Tween.TRANS_QUAD)
    burst.tween_method(func(value: float): enamel.set_shader_parameter("flash", value), 0.84, 0.0, 0.32)
    burst.tween_method(func(value: float): enamel.set_shader_parameter("burn_height", value), -0.5, 4.6, 0.85)
    burst.chain().tween_callback(hide)
