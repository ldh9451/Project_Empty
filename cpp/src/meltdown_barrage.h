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

        String pattern_type = "sequence";
        float diameter_m = 0.32f;
        PackedFloat32Array shot_diameters_m;
        PackedFloat32Array pitch_offsets_degrees;
        PackedVector3Array stamp;
        int radial_copies = 1;
        int volleys = 1;
        float windup_seconds = 0.8f;
        float interval_seconds = 0.25f;
        float rotation_per_volley = 0;
        float turn_degrees_per_second = 0;
        float speed_mps = 6;
        float damage = 10;
        float recovery_seconds = 1.25f;
        TypedArray<MeltdownBarrageStep> steps;

    protected:
        static void _bind_methods();

    public:
        void set_pattern_type(const String &value)
        {
            pattern_type = value;
        }
        String get_pattern_type() const
        {
            return pattern_type;
        }
        void set_stamp(const PackedVector3Array &value)
        {
            stamp = value;
        }
        PackedVector3Array get_stamp() const
        {
            return stamp;
        }
        void set_radial_copies(int value)
        {
            radial_copies = value;
        }
        int get_radial_copies() const
        {
            return radial_copies;
        }
        void set_volleys(int value)
        {
            volleys = value;
        }
        int get_volleys() const
        {
            return volleys;
        }
        void set_windup_seconds(float value)
        {
            windup_seconds = value;
        }
        float get_windup_seconds() const
        {
            return windup_seconds;
        }
        void set_interval_seconds(float value)
        {
            interval_seconds = value;
        }
        float get_interval_seconds() const
        {
            return interval_seconds;
        }
        void set_rotation_per_volley(float value)
        {
            rotation_per_volley = value;
        }
        float get_rotation_per_volley() const
        {
            return rotation_per_volley;
        }
        void set_turn_degrees_per_second(float value)
        {
            turn_degrees_per_second = value;
        }
        float get_turn_degrees_per_second() const
        {
            return turn_degrees_per_second;
        }
        void set_pitch_offsets_degrees(const PackedFloat32Array &value)
        {
            pitch_offsets_degrees = value;
        }
        PackedFloat32Array get_pitch_offsets_degrees() const
        {
            return pitch_offsets_degrees;
        }
        void set_diameter_m(float value)
        {
            diameter_m = value;
        }
        float get_diameter_m() const
        {
            return diameter_m;
        }
        void set_shot_diameters_m(const PackedFloat32Array &value)
        {
            shot_diameters_m = value;
        }
        PackedFloat32Array get_shot_diameters_m() const
        {
            return shot_diameters_m;
        }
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
