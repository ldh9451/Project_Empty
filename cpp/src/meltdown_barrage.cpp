#include "meltdown_barrage.h"

using namespace godot;

void MeltdownBarrageStep::_bind_methods()
{
    ClassDB::bind_method(D_METHOD("set_delay_seconds", "value"), &MeltdownBarrageStep::set_delay_seconds);
    ClassDB::bind_method(D_METHOD("get_delay_seconds"), &MeltdownBarrageStep::get_delay_seconds);
    ADD_PROPERTY(PropertyInfo(Variant::FLOAT, "delay_seconds", PROPERTY_HINT_RANGE, "0.1,10,0.05"),
        "set_delay_seconds", "get_delay_seconds");
    ClassDB::bind_method(D_METHOD("set_muzzle_offset_m", "value"), &MeltdownBarrageStep::set_muzzle_offset_m);
    ClassDB::bind_method(D_METHOD("get_muzzle_offset_m"), &MeltdownBarrageStep::get_muzzle_offset_m);
    ADD_PROPERTY(PropertyInfo(Variant::FLOAT, "muzzle_offset_m", PROPERTY_HINT_RANGE, "-1,1,0.05"),
        "set_muzzle_offset_m", "get_muzzle_offset_m");
    ClassDB::bind_method(D_METHOD("set_angles_degrees", "value"), &MeltdownBarrageStep::set_angles_degrees);
    ClassDB::bind_method(D_METHOD("get_angles_degrees"), &MeltdownBarrageStep::get_angles_degrees);
    ADD_PROPERTY(PropertyInfo(Variant::PACKED_FLOAT32_ARRAY, "angles_degrees"),
        "set_angles_degrees", "get_angles_degrees");
}

void MeltdownBarragePattern::_bind_methods()
{
    ClassDB::bind_method(D_METHOD("set_pattern_type", "value"), &MeltdownBarragePattern::set_pattern_type);
    ClassDB::bind_method(D_METHOD("get_pattern_type"), &MeltdownBarragePattern::get_pattern_type);
    ADD_PROPERTY(PropertyInfo(Variant::STRING, "pattern_type", PROPERTY_HINT_ENUM, "sequence,rotating_stamp,mirrored_stamp"), "set_pattern_type", "get_pattern_type");
    ClassDB::bind_method(D_METHOD("set_pitch_offsets_degrees", "value"), &MeltdownBarragePattern::set_pitch_offsets_degrees);
    ClassDB::bind_method(D_METHOD("get_pitch_offsets_degrees"), &MeltdownBarragePattern::get_pitch_offsets_degrees);
    ADD_PROPERTY(PropertyInfo(Variant::PACKED_FLOAT32_ARRAY, "pitch_offsets_degrees"), "set_pitch_offsets_degrees", "get_pitch_offsets_degrees");
    ClassDB::bind_method(D_METHOD("set_diameter_m", "value"), &MeltdownBarragePattern::set_diameter_m);
    ClassDB::bind_method(D_METHOD("get_diameter_m"), &MeltdownBarragePattern::get_diameter_m);
    ADD_PROPERTY(PropertyInfo(Variant::FLOAT, "diameter_m", PROPERTY_HINT_RANGE, "0.08,1.6,0.01"), "set_diameter_m", "get_diameter_m");
    ClassDB::bind_method(D_METHOD("set_shot_diameters_m", "value"), &MeltdownBarragePattern::set_shot_diameters_m);
    ClassDB::bind_method(D_METHOD("get_shot_diameters_m"), &MeltdownBarragePattern::get_shot_diameters_m);
    ADD_PROPERTY(PropertyInfo(Variant::PACKED_FLOAT32_ARRAY, "shot_diameters_m"), "set_shot_diameters_m", "get_shot_diameters_m");
    ClassDB::bind_method(D_METHOD("set_stamp", "value"), &MeltdownBarragePattern::set_stamp);
    ClassDB::bind_method(D_METHOD("get_stamp"), &MeltdownBarragePattern::get_stamp);
    ADD_PROPERTY(PropertyInfo(Variant::PACKED_VECTOR3_ARRAY, "stamp"), "set_stamp", "get_stamp");
    ClassDB::bind_method(D_METHOD("set_radial_copies", "value"), &MeltdownBarragePattern::set_radial_copies);
    ClassDB::bind_method(D_METHOD("get_radial_copies"), &MeltdownBarragePattern::get_radial_copies);
    ADD_PROPERTY(PropertyInfo(Variant::INT, "radial_copies", PROPERTY_HINT_RANGE, "1,64,1"), "set_radial_copies", "get_radial_copies");
    ClassDB::bind_method(D_METHOD("set_volleys", "value"), &MeltdownBarragePattern::set_volleys);
    ClassDB::bind_method(D_METHOD("get_volleys"), &MeltdownBarragePattern::get_volleys);
    ADD_PROPERTY(PropertyInfo(Variant::INT, "volleys", PROPERTY_HINT_RANGE, "1,64,1"), "set_volleys", "get_volleys");
    ClassDB::bind_method(D_METHOD("set_windup_seconds", "value"), &MeltdownBarragePattern::set_windup_seconds);
    ClassDB::bind_method(D_METHOD("get_windup_seconds"), &MeltdownBarragePattern::get_windup_seconds);
    ADD_PROPERTY(PropertyInfo(Variant::FLOAT, "windup_seconds", PROPERTY_HINT_RANGE, "0.1,10,0.05"), "set_windup_seconds", "get_windup_seconds");
    ClassDB::bind_method(D_METHOD("set_interval_seconds", "value"), &MeltdownBarragePattern::set_interval_seconds);
    ClassDB::bind_method(D_METHOD("get_interval_seconds"), &MeltdownBarragePattern::get_interval_seconds);
    ADD_PROPERTY(PropertyInfo(Variant::FLOAT, "interval_seconds", PROPERTY_HINT_RANGE, "0.1,10,0.05"), "set_interval_seconds", "get_interval_seconds");
    ClassDB::bind_method(D_METHOD("set_rotation_per_volley", "value"), &MeltdownBarragePattern::set_rotation_per_volley);
    ClassDB::bind_method(D_METHOD("get_rotation_per_volley"), &MeltdownBarragePattern::get_rotation_per_volley);
    ADD_PROPERTY(PropertyInfo(Variant::FLOAT, "rotation_per_volley", PROPERTY_HINT_RANGE, "-360,360,1"), "set_rotation_per_volley", "get_rotation_per_volley");
    ClassDB::bind_method(D_METHOD("set_turn_degrees_per_second", "value"), &MeltdownBarragePattern::set_turn_degrees_per_second);
    ClassDB::bind_method(D_METHOD("get_turn_degrees_per_second"), &MeltdownBarragePattern::get_turn_degrees_per_second);
    ADD_PROPERTY(PropertyInfo(Variant::FLOAT, "turn_degrees_per_second", PROPERTY_HINT_RANGE, "-120,120,1"), "set_turn_degrees_per_second", "get_turn_degrees_per_second");
    ClassDB::bind_method(D_METHOD("set_speed_mps", "value"), &MeltdownBarragePattern::set_speed_mps);
    ClassDB::bind_method(D_METHOD("get_speed_mps"), &MeltdownBarragePattern::get_speed_mps);
    ADD_PROPERTY(PropertyInfo(Variant::FLOAT, "speed_mps", PROPERTY_HINT_RANGE, "0.1,30,0.1"),
        "set_speed_mps", "get_speed_mps");
    ClassDB::bind_method(D_METHOD("set_damage", "value"), &MeltdownBarragePattern::set_damage);
    ClassDB::bind_method(D_METHOD("get_damage"), &MeltdownBarragePattern::get_damage);
    ADD_PROPERTY(PropertyInfo(Variant::FLOAT, "damage", PROPERTY_HINT_RANGE, "0.1,100,0.1"),
        "set_damage", "get_damage");
    ClassDB::bind_method(D_METHOD("set_recovery_seconds", "value"), &MeltdownBarragePattern::set_recovery_seconds);
    ClassDB::bind_method(D_METHOD("get_recovery_seconds"), &MeltdownBarragePattern::get_recovery_seconds);
    ADD_PROPERTY(PropertyInfo(Variant::FLOAT, "recovery_seconds", PROPERTY_HINT_RANGE, "0.1,10,0.05"),
        "set_recovery_seconds", "get_recovery_seconds");
    ClassDB::bind_method(D_METHOD("set_steps", "value"), &MeltdownBarragePattern::set_steps);
    ClassDB::bind_method(D_METHOD("get_steps"), &MeltdownBarragePattern::get_steps);
    ADD_PROPERTY(PropertyInfo(Variant::ARRAY, "steps", PROPERTY_HINT_ARRAY_TYPE, "MeltdownBarrageStep"),
        "set_steps", "get_steps");
}

bool MeltdownBarragePattern::read_pattern(meltdown::Barrage &pattern) const
{
    if (get_name().is_empty() || !(speed_mps >= 0.1f && speed_mps <= 30) ||
        !(damage >= 0.1f && damage <= 100) || !(recovery_seconds >= 0.1f && recovery_seconds <= 10))
    {
        return false;
    }
    pattern.name = get_name().utf8().get_data();
    pattern.speed = speed_mps;
    pattern.damage = damage;
    pattern.recovery = recovery_seconds;
    pattern.steps.clear();
    for (float pitch : pitch_offsets_degrees)
    {
        if (!(std::abs(pitch) <= 60))
        {
            return false;
        }
    }
    if (!(diameter_m >= 0.08f && diameter_m <= 1.6f) || shot_diameters_m.size() > 64)
    {
        return false;
    }
    for (float diameter : shot_diameters_m)
    {
        if (diameter != 0 && !(diameter >= 0.08f && diameter <= 1.6f))
        {
            return false;
        }
    }
    auto radius_for = [&](int index)
    {
        const float diameter = index < shot_diameters_m.size() ? shot_diameters_m[index] : 0;
        return (diameter > 0 ? diameter : diameter_m) * 0.5f;
    };
    auto pitch_for = [&](size_t shot, int volley)
    {
        return pitch_offsets_degrees.is_empty() ? 0.0f : pitch_offsets_degrees[(shot + volley) % pitch_offsets_degrees.size()];
    };
    if (pattern_type != "sequence")
    {
        const bool mirrored = pattern_type == "mirrored_stamp";
        const int sides = mirrored ? 2 : 1;
        if ((!mirrored && pattern_type != "rotating_stamp") || stamp.is_empty() ||
            radial_copies < 1 || radial_copies > 64 || stamp.size() > 64 / (radial_copies * sides) ||
            volleys < 1 || volleys > 64 || !(windup_seconds >= 0.1f && windup_seconds <= 10) ||
            !(interval_seconds >= 0.1f && interval_seconds <= 10) ||
            !(std::abs(rotation_per_volley) <= 360) || !(std::abs(turn_degrees_per_second) <= 120))
        {
            return false;
        }
        for (const Vector3 &seed : stamp)
        {
            if (!seed.is_finite() || seed.y < 0.1f || seed.y > 3 || std::abs(seed.z) > 2)
            {
                return false;
            }
        }
        for (int volley = 0; volley < volleys; ++volley)
        {
            meltdown::BarrageStep step{volley == 0 ? windup_seconds : interval_seconds, 0, {}};
            for (int copy = 0; copy < radial_copies; ++copy)
            {
                const float base = copy * 360.0f / radial_copies;
                for (int side = 0; side < sides; ++side)
                {
                    const float sign = side == 0 ? 1.0f : -1.0f;
                    for (const Vector3 &seed : stamp)
                    {
                        step.shots.push_back({base + sign * (seed.x + volley * rotation_per_volley),
                            seed.y, sign * seed.z, sign * turn_degrees_per_second, pitch_for(step.shots.size(), volley), radius_for(static_cast<int>(step.shots.size()))});
                    }
                }
            }
            pattern.steps.push_back(std::move(step));
        }
        return true;
    }
    if (steps.is_empty() || steps.size() > 64)
    {
        return false;
    }
    for (int i = 0; i < steps.size(); ++i)
    {
        Ref<MeltdownBarrageStep> resource = steps[i];
        if (resource.is_null())
        {
            return false;
        }
        const float delay = resource->get_delay_seconds();
        const float offset = resource->get_muzzle_offset_m();
        const auto angles = resource->get_angles_degrees();
        if (!(delay >= 0.1f && delay <= 10) || !(offset >= -1 && offset <= 1) ||
            angles.is_empty() || angles.size() > 64)
        {
            return false;
        }
        meltdown::BarrageStep step{delay, offset, {}};
        for (float degrees : angles)
        {
            if (!std::isfinite(degrees))
            {
                return false;
            }
            step.shots.push_back({degrees, 1, 0, 0, pitch_for(step.shots.size(), i), radius_for(static_cast<int>(step.shots.size()))});
        }
        pattern.steps.push_back(std::move(step));
    }
    return true;
}
