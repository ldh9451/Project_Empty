#pragma once

#include "meltdown_sim.h"
#include <godot_cpp/classes/resource.hpp>
#include <godot_cpp/variant/typed_array.hpp>

namespace godot
{
    class MeltdownBarrageStep : public Resource
    {
        GDCLASS(MeltdownBarrageStep, Resource)

        float delay_seconds = 0.95f;
        float muzzle_offset_m = 0;
        PackedFloat32Array angles_degrees;

    protected:
        static void _bind_methods();

    public:
        void set_delay_seconds(float value)
        {
            delay_seconds = value;
        }
        float get_delay_seconds() const
        {
            return delay_seconds;
        }
        void set_muzzle_offset_m(float value)
        {
            muzzle_offset_m = value;
        }
        float get_muzzle_offset_m() const
        {
            return muzzle_offset_m;
        }
        void set_angles_degrees(const PackedFloat32Array &value)
        {
            angles_degrees = value;
        }
        PackedFloat32Array get_angles_degrees() const
        {
            return angles_degrees;
        }
    };

    class MeltdownBarragePattern : public Resource
    {
        GDCLASS(MeltdownBarragePattern, Resource)

        float speed_mps = 6;
        float damage = 10;
        float recovery_seconds = 1.25f;
        TypedArray<MeltdownBarrageStep> steps;

    protected:
        static void _bind_methods();

    public:
        void set_speed_mps(float value)
        {
            speed_mps = value;
        }
        float get_speed_mps() const
        {
            return speed_mps;
        }
        void set_damage(float value)
        {
            damage = value;
        }
        float get_damage() const
        {
            return damage;
        }
        void set_recovery_seconds(float value)
        {
            recovery_seconds = value;
        }
        float get_recovery_seconds() const
        {
            return recovery_seconds;
        }
        void set_steps(const TypedArray<MeltdownBarrageStep> &value)
        {
            steps = value;
        }
        TypedArray<MeltdownBarrageStep> get_steps() const
        {
            return steps;
        }
        bool read_pattern(meltdown::Barrage &pattern) const;
    };
}
