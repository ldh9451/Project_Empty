@tool
extends "res://resources/meltdown/characters/lacquer_rig.gd"

@onready var body: Node3D = $Rig/Drake
@onready var head: Node3D = $Rig/Drake/Skull
@onready var jaw: Node3D = $Rig/Drake/Skull/Jaw
@onready var breath: Node3D = $Rig/Drake/Skull/Breath
@onready var heart: Node3D = $Rig/Drake/Heart
@onready var tail: Node3D = $Rig/Drake/Tail
@onready var wings := [$Rig/Drake/WingL, $Rig/Drake/WingR]
@onready var arms := [$Rig/Drake/ShoulderL, $Rig/Drake/ShoulderR]
@onready var claws := [$Rig/Drake/ShoulderL/ClawL, $Rig/Drake/ShoulderR/ClawR]

var previous_time := -1.0
var previous_step := 0
var was_slam := false
var was_casting := false
var flap := 0.0
var charge := 0.0
var last_impact := -1.0
var last_volley := -1.0

func _ready() -> void:
    super()
    breath.hide()

func pose_warden(time: float, warning: bool, slam: bool, lift: float, step: int,
        flash: float, vitality: float, muzzle_height: float) -> void:
    if time == previous_time:
        return
    var dt := clampf(time - previous_time, 0.0, 0.1)
    previous_time = time
    var casting := warning and not slam
    if was_slam and not slam:
        last_impact = time
    if was_casting and (not casting or step > previous_step):
        last_volley = time
    previous_step = step
    was_slam = slam
    was_casting = casting
    var impact := pow(maxf(0.0, 1.0 - (time - last_impact) / 0.43), 2.0)
    var release := pow(maxf(0.0, 1.0 - (time - last_volley) / 0.24), 2.0)
    var rise := smoothstep(0.0, 0.85, lift)
    var rage := 1.0 - smoothstep(0.15, 0.58, vitality)
    charge = move_toward(charge, float(casting), 4.1 * dt)
    flap = fmod(flap + dt * (3.7 + 1.2 * rage + 1.9 * rise), TAU)
    var wind := sin(flap)
    body.position.y = 1.22 + 0.067 * cos(flap) + 0.08 * rise - 0.17 * impact
    body.rotation.x = 0.043 * wind + 0.14 * rise - 0.13 * impact + 0.055 * release
    var aim := clampf((muzzle_height - 1.55) * 0.16, -0.20, 0.18)
    head.rotation = Vector3(-0.09 + 0.031 * sin(time * 2.8) + 0.21 * rise + aim * charge + 0.1 * release,
        0.098 * sin(time * 1.84) * (1.0 - charge), 0.06 * sin(time * 2.02))
    jaw.rotation.x = -0.062 - 0.048 * wind - 0.42 * charge - 0.24 * release - 0.58 * rise
    breath.visible = charge + release > 0.05
    breath.scale = Vector3.ONE * maxf(0.01, 1.13 * charge + 0.58 * release)
    heart.scale = Vector3.ONE * (1.04 + 0.045 * sin(time * 5.6) + 0.19 * charge + 0.26 * release)
    tail.rotation = Vector3(0.079 * sin(flap - 0.8), 0.29 * sin(time * 2.13), 0.064 * wind)
    tail.get_node("Spur").rotation.z = 0.31 * sin(time * 3.41)
    for i in 2:
        var side := 2.0 * i - 1.0
        var wing: Node3D = wings[i]
        var arm: Node3D = arms[i]
        var claw: Node3D = claws[i]
        wing.rotation = Vector3(-0.056 * cos(flap), side * (-0.27 + 0.21 * cos(flap) + 0.24 * charge),
            side * (0.132 * wind - 0.059 + 0.24 * rise - 0.39 * impact))
        arm.rotation = Vector3(0.05 + 0.072 * sin(flap + side) + 0.28 * charge + 0.89 * rise,
            -side * 0.21 * charge, side * (0.062 * wind + 0.78 * rise + 0.14 * charge))
        claw.rotation.x = 0.08 * wind + 0.49 * rise + 0.29 * charge - 0.21 * impact
    enamel.set_shader_parameter("radiance", 0.69 + 0.51 * rage + charge + 1.57 * release + 0.73 * rise)
    enamel.set_shader_parameter("awaken", rage)
    enamel.set_shader_parameter("flash", clampf(flash * 4.8, 0.0, 0.65))

func play_defeat() -> void:
    breath.hide()
    var fall := create_tween().set_parallel()
    fall.tween_property(head, "rotation:x", -0.67, 0.58).set_trans(Tween.TRANS_BACK)
    fall.tween_property(jaw, "rotation:x", -0.56, 0.22)
    fall.tween_property(body, "position:y", 0.58, 0.81).set_trans(Tween.TRANS_QUAD)
    for i in 2:
        var wing: Node3D = wings[i]
        var side := 2.0 * i - 1.0
        fall.tween_property(wing, "rotation:z", -side * 0.68, 0.74)
        fall.tween_property(wing, "rotation:y", -side * 0.91, 0.8)
    fall.tween_method(func(value: float): enamel.set_shader_parameter("flash", value), 0.82, 0.0, 0.38)
    fall.tween_method(func(value: float): enamel.set_shader_parameter("burn_height", value), -0.7, 5.4, 0.94)
    fall.chain().tween_callback(hide)
