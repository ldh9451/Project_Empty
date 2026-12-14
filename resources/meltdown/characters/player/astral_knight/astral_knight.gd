@tool
extends "res://resources/meltdown/characters/lacquer_rig.gd"

@onready var stance: Node3D = $Rig/Stance
@onready var torso: Node3D = $Rig/Stance/Torso
@onready var helm: Node3D = $Rig/Stance/Torso/Helm
@onready var cape: Node3D = $Rig/Stance/Torso/Mantle
@onready var brand: Node3D = $Rig/Stance/Torso/ArmR/GauntletR/Brand
@onready var flash: Node3D = $Rig/Stance/Torso/ArmR/GauntletR/Brand/Flash
@onready var halo: Node3D = $Rig/Stance/Halo
@onready var pinions := [$Rig/Stance/Torso/Mantle/PinionL, $Rig/Stance/Torso/Mantle/PinionR]
@onready var buckler: Node3D = $Rig/Stance/Torso/ArmL/GauntletL/Aegis
@onready var equipment := get_node_or_null("../Loadout")

var last_time := -1.0
var last_position := Vector3.ZERO
var stride := 0.0
var running := 0.0
var airborne := 0.0
var lunge := 0.0
var winding_up := 0.0
var cast_at := -1.0
var spread := 0.0

func _ready() -> void:
    super()
    $Rig/TrailProfile.hide()
    flash.hide()
    halo.hide()
    for wing in pinions:
        wing.hide()
    if equipment and not Engine.is_editor_hint():
        for item in equipment.get_children():
            if item is Node3D:
                item.visibility_changed.connect(_show_free_hand)
        _show_free_hand()

func _show_free_hand() -> void:
    for item in equipment.get_children():
        if item is Node3D and item.visible:
            buckler.hide()
            return
    buckler.show()

func fire_pulse() -> void:
    cast_at = last_time

func pose_runner(time: float, dash: bool, tethered: bool, boost: bool, cooling: bool,
        winding: bool, slash: float, heat: Color, overdrive: bool, hurt: bool, pitch: float) -> void:
    if time == last_time:
        return
    if last_time < 0.0 or time < last_time:
        last_position = global_position
        last_time = time
        cast_at = -1.0
        stride = 0.0
        running = 0.0
        airborne = 0.0
        lunge = 0.0
        winding_up = 0.0
        spread = 0.0
    var dt := minf(time - last_time, 0.1)
    var travel := global_basis.inverse() * (global_position - last_position)
    last_time = time
    last_position = global_position
    var motion := Vector2(travel.x, -travel.z)
    var distance := motion.length()
    var moving := distance > dt * 0.15 and distance < 1.0
    running = move_toward(running, float(moving), 11.0 * dt)
    airborne = move_toward(airborne, float(absf(travel.y) > 0.001 or tethered or boost), 12.0 * dt)
    lunge = move_toward(lunge, float(dash or boost), 12.0 * dt)
    winding_up = move_toward(winding_up, float(winding), 11.0 * dt)
    if moving:
        stride = fmod(stride + distance * 4.7, TAU)
    var walk := sin(stride) * running * (1.0 - airborne)
    var direction := motion.normalized()
    var breathing := sin(time * 3.1)
    var recoil := clampf(1.0 - (time - cast_at) / 0.20, 0.0, 1.0)
    var sweep := winding_up
    if slash > 0.0:
        sweep = lerpf(-1.07, 1.0, clampf(slash / 0.14, 0.0, 1.0))
    stance.position.y = 0.031 * absf(walk) - 0.074 * lunge
    torso.position.y = 0.64 + 0.009 * breathing
    torso.rotation = Vector3(-0.14 * running - 0.33 * lunge + 0.11 * recoil,
        0.12 * walk + 0.58 * sweep, -0.11 * direction.x * running - 0.043 * walk)
    helm.rotation = Vector3(0.54 * pitch + 0.08 * lunge, -0.45 * sweep, 0.029 * walk)
    var wind := maxf(airborne, running)
    helm.get_node("Crest").rotation = Vector3(0.11 * sin(time * 5.2) + wind * 0.32,
        0.09 * sin(time * 3.9) + wind * 0.82, -0.065 * breathing)
    cape.rotation = Vector3(-0.054 * breathing - wind * 0.60 - lunge * 0.24,
        -0.09 * sin(time * 4.4) - 0.11 * walk, 0.08 * walk)
    spread = move_toward(spread, float(overdrive or boost), dt * 6.0)
    for i in 2:
        var side := i * 2.0 - 1.0
        var wing: Node3D = pinions[i]
        wing.visible = spread > 0.01
        wing.scale = Vector3.ONE * maxf(0.01, spread)
        wing.rotation.z = side * (0.14 * sin(time * 7.2) - (1.0 - spread) * 0.93)
        var leg: Node3D = stance.get_node("ThighL" if i == 0 else "ThighR")
        var bend := walk * side * 0.70
        leg.rotation = Vector3(bend * direction.y + airborne * (0.28 + side * 0.46),
            0, side * 0.07 + bend * direction.x)
        leg.get_child(0).rotation.x = -0.06 - maxf(0, side * cos(stride)) * running * 0.68 - airborne * 0.55
    torso.get_node("ArmL").rotation.x = 0.25 * walk + float(tethered) * 1.2 + 0.29 * lunge
    torso.get_node("ArmR").rotation = Vector3(0.21 + recoil * 0.23 + 0.49 * winding_up,
        0.41 * sweep, 0.09 + 0.30 * winding_up)
    torso.get_node("ArmR/GauntletR").rotation.x = pitch * 0.84 - 0.17
    brand.rotation = Vector3(-recoil * 0.74, recoil * 0.53 + sweep * 0.38, 0.034 * breathing + sweep * 0.62)
    flash.visible = recoil > 0.45
    flash.scale = Vector3.ONE * maxf(0.01, recoil)
    halo.visible = overdrive
    halo.rotation.y = time * 2.1
    cape.get_node("Compass").scale = Vector3.ONE * (1.0 + 0.09 * breathing + 0.23 * lunge)
    enamel.set_shader_parameter("spirit", heat)
    enamel.set_shader_parameter("radiance", 2.15 if overdrive or boost else (0.15 if cooling else 0.82))
    enamel.set_shader_parameter("flash", 0.38 if hurt else 0.12 * lunge)
