@tool
extends "res://resources/meltdown/characters/lacquer_rig.gd"

@onready var stride: Node3D = $Rig/Stride
@onready var coat: Node3D = $Rig/Stride/Coat
@onready var head: Node3D = $Rig/Stride/Coat/Head
@onready var focus: Node3D = $Rig/Stride/Coat/SleeveRight/BracerRight/Focus
@onready var muzzle: Node3D = $Rig/Stride/Coat/SleeveRight/BracerRight/Focus/Flash

var last_time := -1.0
var last_position := Vector3.ZERO
var gait := 0.0
var run := 0.0
var jump := 0.0
var lean := 0.0
var shot_time := -1.0
var draw := 0.0

func _ready() -> void:
    super()
    $Rig/TrailProfile.hide()
    muzzle.hide()
    stride.get_node("Crown").hide()

func fire_pulse() -> void:
    shot_time = last_time

# Sample the simulation clock, so pause, hit stops and restarts also stop the cloth.
func pose_runner(time: float, dash: bool, tethered: bool, boost: bool, cooling: bool,
        winding: bool, slash: float, heat: Color, overdrive: bool, hurt: bool, pitch: float) -> void:
    if time == last_time:
        return
    if last_time < 0.0 or time < last_time:
        last_time = time
        last_position = global_position
    var dt := clampf(time - last_time, 0.0, 0.1)
    var travel := global_basis.inverse() * (global_position - last_position)
    last_position = global_position
    last_time = time
    var distance := Vector2(travel.x, travel.z).length()
    var speed := distance / maxf(dt, 0.001)
    var moving := speed > 0.1 and distance < 1.0
    run = move_toward(run, float(moving), dt * 9.0)
    jump = move_toward(jump, float(absf(travel.y) > 0.001 or tethered or boost), dt * 14.0)
    lean = move_toward(lean, float(dash or boost), dt * 12.0)
    draw = move_toward(draw, float(winding), 10.0 * dt)
    if moving:
        gait = fmod(gait + distance * 4.3, TAU)
    var step := sin(gait) * run * (1.0 - jump)
    var breath := sin(time * 3.7)
    var recoil := clampf(1.0 - (time - shot_time) / 0.16, 0.0, 1.0)
    var twist := 1.03 * draw
    if slash > 0.0:
        twist = lerpf(-1.16, 0.97, clampf(slash / 0.14, 0.0, 1.0))
    var lateral := clampf(travel.x / maxf(0.001, distance), -1.0, 1.0)
    var forward := -travel.z / maxf(0.001, distance)
    stride.position.y = 0.032 * absf(step) - 0.085 * lean
    coat.position.y = 0.69 + 0.011 * breath
    coat.rotation = Vector3(-0.105 * run - 0.42 * lean + 0.08 * recoil,
        0.115 * step + 0.54 * twist, -0.09 * lateral * run - 0.05 * step)
    head.rotation = Vector3(pitch * 0.46 + 0.08 * lean, -0.45 * twist, 0.036 * step)
    var eye_open := 0.1 + 0.9 * smoothstep(0.0, 0.07, absf(fmod(time, 3.64) - 1.4))
    head.get_node("EyeLeft").scale.y = eye_open
    head.get_node("EyeRight").scale.y = eye_open
    var air := maxf(run, jump)
    for index in 2:
        var side := -1.0 if index == 0 else 1.0
        var leg: Node3D = stride.get_node("HipLeft" if index == 0 else "HipRight")
        var stride_angle := side * step * 0.62
        leg.rotation = Vector3(stride_angle * forward + jump * (0.29 + side * 0.44),
            0.0, side * 0.057 + stride_angle * lateral)
        leg.get_child(0).rotation.x = -0.06 - 0.66 * maxf(0.0, side * cos(gait)) * run - jump * 0.62
        var hem: Node3D = coat.get_node("TailLeft" if index == 0 else "TailRight")
        hem.rotation.x = -air * 0.46 - 0.08 * sin(5.0 * time + side) - 0.14 * side * step
        var silk: Node3D = coat.get_node("Silk0" if index == 0 else "Silk1")
        silk.rotation = Vector3(0.12 * sin(time * 6.3 + side), 0.13 * sin(time * 4.8 + side) + 0.93 * air,
            0.09 * sin(time * 5.3 + side) - 0.21 * lean)
    coat.get_node("Head/Braid").rotation.x = -0.23 * air + 0.12 * sin(time * 5.6)
    coat.get_node("SleeveLeft").rotation.x = 0.28 * step + 1.1 * float(tethered) - 0.42 * lean
    coat.get_node("SleeveRight").rotation = Vector3(0.17 + 0.14 * recoil + 0.24 * draw,
        0.56 * twist, 0.12 + 0.26 * draw)
    coat.get_node("SleeveRight/BracerRight").rotation.x = pitch * 0.81 - 0.18 + recoil * 0.29
    focus.rotation.z = 0.41 * twist
    muzzle.visible = recoil > 0.55
    muzzle.scale = Vector3.ONE * maxf(0.01, recoil)
    var intensity := 2.3 if boost else (0.16 if cooling else 1.0)
    coat.get_node("Censer/Flame").scale.y = intensity * (0.99 + 0.12 * sin(time * 23.0))
    stride.get_node("Crown").visible = overdrive
    stride.get_node("Crown").rotation.y = time * 1.6
    enamel.set_shader_parameter("spirit", heat)
    enamel.set_shader_parameter("radiance", 2.3 if overdrive else 1.0)
    enamel.set_shader_parameter("flash", 0.31 if hurt else 0.12 * lean)
