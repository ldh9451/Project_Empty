@tool
extends Node3D

var enamel := ShaderMaterial.new()

func _ready() -> void:
    enamel.shader = preload("res://resources/meltdown/characters/lacquer.gdshader")
    for surface: MeshInstance3D in $Rig.find_children("*", "MeshInstance3D", true, false):
        surface.material_override = enamel
