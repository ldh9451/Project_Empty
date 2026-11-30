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
        !(damage >= 0.1f && damage <= 100) || !(recovery_seconds >= 0.1f && recovery_seconds <= 10) ||
        steps.is_empty() || steps.size() > 64)
    {
        return false;
    }
    pattern.name = get_name().utf8().get_data();
    pattern.speed = speed_mps;
    pattern.damage = damage;
    pattern.recovery = recovery_seconds;
    pattern.steps.clear();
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
            step.angles.push_back(degrees);
        }
        pattern.steps.push_back(std::move(step));
    }
    return true;
}
