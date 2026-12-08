@tool
extends MeltdownBarragePattern

const CATALOG: JSON = preload("res://resources/meltdown/combat/barrages/barrage_catalog.json")

@export var catalog_id: String:
    set(value):
        catalog_id = value
        if not read_catalog(value, CATALOG.data):
            speed_mps = 0.0
            push_error("Invalid barrage catalog entry: " + value)

# The JSON owns these values. A .tres stores the key and can still be assigned in the Inspector.
func _validate_property(property: Dictionary) -> void:
    if property.name in ["resource_name", "pattern_type", "speed_mps", "damage", "recovery_seconds",
        "pitch_offsets_degrees", "diameter_m", "shot_diameters_m", "volleys",
        "windup_seconds", "interval_seconds", "rotation_per_volley", "turn_degrees_per_second",
        "radial_copies", "steps", "stamp"]:
        property.usage = (property.usage & ~PROPERTY_USAGE_STORAGE) | PROPERTY_USAGE_READ_ONLY

func number_in(value: Variant, low: float, high: float) -> bool:
    return (value is float or value is int) and value >= low and value <= high

func numbers(values: Variant, low: float, high: float) -> bool:
    if not values is Array or values.is_empty() or values.size() > 64:
        return false
    for value in values:
        if not number_in(value, low, high):
            return false
    return true

func read_catalog(id: String, data: Variant) -> bool:
    if not data is Dictionary:
        return false
    var patterns: Variant = data.get("patterns")
    var defaults: Variant = data.get("type_diameters_m")
    if not patterns is Dictionary or not defaults is Dictionary or not patterns.get(id) is Dictionary:
        return false
    var row: Dictionary = patterns[id]
    var kind: Variant = row.get("type")
    if kind not in ["sequence", "rotating_stamp", "mirrored_stamp"] or not row.get("name") is String:
        return false
    var diameter: Variant = row.get("diameter_m", defaults.get(kind))
    var count: Variant = row.get("volleys")
    if not number_in(diameter, 0.08, 1.6) or not number_in(count, 1, 64) or count != int(count):
        return false
    if not number_in(row.get("speed_mps"), 0.1, 30) or not number_in(row.get("damage"), 0.1, 100):
        return false
    if not number_in(row.get("recovery_seconds"), 0.1, 10) or not number_in(row.get("windup_seconds"), 0.1, 10):
        return false
    if not numbers(row.get("lane_offsets_degrees"), -360, 360) or not numbers(row.get("pitch_offsets_degrees"), -60, 60):
        return false
    var lanes: Array = row.lane_offsets_degrees
    var max_slots := 0
    if kind == "sequence":
        var stages: Variant = row.get("stages")
        if not stages is Array or stages.is_empty() or stages.size() > 64:
            return false
        var sequence: Array[MeltdownBarrageStep] = []
        for volley in int(count):
            var stage: Variant = stages[volley % stages.size()]
            if not stage is Dictionary or not numbers(stage.get("angles_degrees"), -360, 360):
                return false
            if not number_in(stage.get("delay_seconds"), 0.1, 10) or not number_in(stage.get("muzzle_offset_m"), -1, 1):
                return false
            var angles := PackedFloat32Array()
            for angle in stage.angles_degrees:
                for offset in lanes:
                    angles.append(angle + offset)
            if angles.size() > 64:
                return false
            max_slots = maxi(max_slots, angles.size())
            var step := MeltdownBarrageStep.new()
            step.delay_seconds = row.windup_seconds if volley == 0 else stage.delay_seconds
            step.muzzle_offset_m = stage.muzzle_offset_m
            step.angles_degrees = angles
            sequence.append(step)
        steps = sequence
    else:
        var copies: Variant = row.get("radial_copies")
        if not number_in(copies, 1, 64) or copies != int(copies) or not row.get("stamp") is Array:
            return false
        if not number_in(row.get("interval_seconds"), 0.1, 10) or not number_in(row.get("rotation_per_volley"), -360, 360):
            return false
        if not number_in(row.get("turn_degrees_per_second"), -120, 120):
            return false
        max_slots = row.stamp.size() * lanes.size() * int(copies) * (2 if kind == "mirrored_stamp" else 1)
        if max_slots < 1 or max_slots > 64:
            return false
        var seeds := PackedVector3Array()
        for seed in row.stamp:
            if not seed is Array or seed.size() != 3 or not number_in(seed[0], -360, 360) or not number_in(seed[1], 0.1, 3) or not number_in(seed[2], -2, 2):
                return false
            for offset in lanes:
                seeds.append(Vector3(seed[0] + offset, seed[1], seed[2]))
        stamp = seeds
        radial_copies = int(copies)
        interval_seconds = row.interval_seconds
        rotation_per_volley = row.rotation_per_volley
        turn_degrees_per_second = row.turn_degrees_per_second

    var overrides: Variant = row.get("shot_diameters_m", {})
    if not overrides is Dictionary:
        return false
    var sizes := PackedFloat32Array()
    for slot: String in overrides:
        if not slot.is_valid_int() or str(int(slot)) != slot or int(slot) < 1 or int(slot) > max_slots:
            return false
        if not number_in(overrides[slot], 0.08, 1.6):
            return false
        if sizes.size() < int(slot):
            sizes.resize(int(slot))
        sizes[int(slot) - 1] = overrides[slot]
    resource_name = row.name
    pattern_type = kind
    diameter_m = diameter
    shot_diameters_m = sizes
    speed_mps = row.speed_mps
    damage = row.damage
    recovery_seconds = row.recovery_seconds
    volleys = int(count)
    windup_seconds = row.windup_seconds
    pitch_offsets_degrees = PackedFloat32Array(row.pitch_offsets_degrees)
    return true
