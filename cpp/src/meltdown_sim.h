#pragma once

#include "dungeon_grid.h"

#include <algorithm>
#include <cmath>
#include <cstdint>
#include <memory>
#include <string>
#include <vector>

namespace meltdown
{
    constexpr float pi = 3.14159265359f;
    constexpr float arena_half_size = 24.0f;
    constexpr float arena_limit = arena_half_size - 1.0f;
    constexpr int boss_wave = 5;
    constexpr int warden_kind = 5;
    constexpr float warden_slam_radius = 3.4f;
    constexpr float warden_slam_windup = 0.85f;
    constexpr float vent_radius = 3.2f;
    constexpr float vent_effect_duration = 0.4f;
    constexpr int pillar_block_count = 5;
    constexpr float pillar_layer_spacing = voxel_size;
    constexpr float pillar_lean_angle = 0.22f;
    constexpr float block_gravity = 12.0f;
    constexpr float block_radius = 0.68f;
    constexpr float block_half_height = voxel_size * 0.5f;
    constexpr float block_damage = 18.0f;
    constexpr float muzzle_height = 0.65f;
    constexpr float wire_range = 16.0f;

    struct Vec
    {
        float x = 0;
        float z = 0;
        Vec operator+(Vec b) const
        {
            return {x + b.x, z + b.z};
        }
        Vec operator-(Vec b) const
        {
            return {x - b.x, z - b.z};
        }
        Vec operator*(float s) const
        {
            return {x * s, z * s};
        }
        float dot(Vec b) const
        {
            return x * b.x + z * b.z;
        }
        float length() const
        {
            return std::sqrt(dot(*this));
        }
        Vec normalized() const
        {
            const float n = length();
            return n > 0.00001f ? *this * (1.0f / n) : Vec{};
        }
    };

    struct BarrageShot
    {
        float angle = 0;
        float speed_scale = 1;
        float offset = 0;
        float turn_degrees_per_second = 0;
        float pitch_degrees = 0;
        float radius = 0.16f;
    };

    struct BarrageStep
    {
        float delay = 0.95f;
        float muzzle_offset = 0;
        std::vector<BarrageShot> shots = {{-30}, {-15}, {0}, {15}, {30}};

        Vec origin(Vec center, Vec aim) const
        {
            return center + Vec{-aim.z, aim.x} * muzzle_offset;
        }
    };

    struct Barrage
    {
        std::string name = "FAN VOLLEY";
        float speed = 6;
        float damage = 10;
        float recovery = 1.25f;
        std::vector<BarrageStep> steps = {BarrageStep()};
        float bolt_lifetime = 5;

        void stretch_attack(float factor)
        {
            speed /= factor;
            bolt_lifetime *= factor;
            for (auto &step : steps)
            {
                step.delay *= factor;
                for (auto &shot : step.shots)
                {
                    shot.turn_degrees_per_second /= factor;
                }
            }
        }
    };

    inline Vec bolt_direction(Vec aim, float degrees)
    {
        const float angle = std::atan2(aim.x, aim.z) + degrees * pi / 180.0f;
        return {std::sin(angle), std::cos(angle)};
    }

    // Exact displacement on a constant-speed circular arc, also used for the ground tell.
    inline Vec advance_bolt(Vec &velocity, float turn_degrees_per_second, float seconds)
    {
        if (turn_degrees_per_second == 0)
        {
            return velocity * seconds;
        }
        const float radians = turn_degrees_per_second * pi / 180.0f * seconds;
        const float half = radians * 0.5f;
        const float scale = std::abs(half) < 0.0001f ? 1.0f : std::sin(half) / half;
        const Vec perpendicular{velocity.z, -velocity.x};
        const Vec displacement = (velocity * std::cos(half) + perpendicular * std::sin(half)) * (seconds * scale);
        velocity = velocity * std::cos(radians) + perpendicular * std::sin(radians);
        return displacement;
    }

    inline bool in_sector(Vec offset, Vec direction, float radius, float degrees)
    {
        const float distance = offset.length();
        return distance <= radius && (distance < 0.001f ||
            offset.dot(direction) >= distance * std::cos(degrees * pi / 360.0f));
    }

    inline float segment_distance(Vec point, Vec start, Vec end)
    {
        const Vec segment = end - start;
        const float length_squared = segment.dot(segment);
        const float t = length_squared > 0.000001f ?
            std::clamp((point - start).dot(segment) / length_squared, 0.0f, 1.0f) : 0;
        return (point - (start + segment * t)).length();
    }

    enum class HeatMode
    {
        Normal, Overdrive, Cooling
    };

    struct Heat
    {
        float value = 0;
        float remaining = 0;
        float cooling_duration = 4;
        float overdrive_duration = 5;
        unsigned generation = 0;
        HeatMode mode = HeatMode::Normal;
        int tier() const;
        void gain(float amount, unsigned attack_generation);
        bool vent();
        bool overdrive();
        void tick(float delta);
    };

    struct Input
    {
        Vec move;
        Vec aim = {0, -1};
        bool light = false;
        bool heavy = false;
        bool dodge = false;
        bool vent = false;
        bool overdrive = false;
        int upgrade = 0;
        bool pickup = false;
        bool use_gear = false;
        bool jump = false;
        bool fire = false;
        bool grapple = false;
        std::array<float, 3> fire_target{};
        std::array<float, 3> wire_target{};
        bool haul = false;
        bool boost = false;
        bool empty_sight = false;
        bool chain_held = false;
    };

    enum class GearKind
    {
        None, Cannon, Shield
    };

    struct GearDrop
    {
        int id;
        GearKind kind;
        Vec position;
    };

    struct Enemy
    {
        int id = 0;
        Vec position;
        float hp = 100;
        float flash = 0;
        int kind = 0;
        float max_hp = 100;
        float timer = 1;
        bool warning = false;
        bool slam = false;
        int barrage_index = -1;
        int barrage_step = 0;
        Vec direction = {0, -1};
        float charge_left = 0;
        bool charge_hit = false;
        float radius = 0.4f;
        Vec previous_position;
        Vec waypoint;
        bool has_waypoint = false;
        float barrage_muzzle_height = muzzle_height;
        float barrage_pitch = 0;

        void lock_barrage_height(float feet, float distance)
        {
            const float lift = std::clamp(feet, 0.0f, kind == warden_kind ? 1.4f : 0.4f);
            barrage_muzzle_height = muzzle_height + lift;
            barrage_pitch = std::atan2(feet - lift, std::max(distance, 0.1f));
        }
    };

    struct AttackRecord
    {
        int id = 0;
        unsigned generation = 0;
        float heat = 0;
        bool charged = false;
        std::vector<int> hit_ids;
        std::vector<CellPosition> hit_cells;
    };

    struct Attack
    {
        int id = 0;
        Vec direction;
        float radius = 0;
        float angle = 0;
        float damage = 0;
        float delay = 0;
        bool pending = false;
        int tier = 0;
        std::shared_ptr<AttackRecord> record;
    };

    struct Slash
    {
        Vec position;
        Vec direction;
        float radius = 0;
        float angle = 0;
        float life = 0;
    };

    struct Projectile
    {
        int id = 0;
        Vec position;
        Vec velocity;
        float life = 0;
        float radius = 0.16f;
        float damage = 8;
        std::shared_ptr<AttackRecord> record;
        float height = muzzle_height;
        float vertical_speed = 0;
        bool gun_round = false;
        float turn_degrees_per_second = 0;
    };

    inline Projectile barrage_bolt(const Enemy &enemy, const Barrage &pattern, const BarrageStep &step, const BarrageShot &shot)
    {
        const float pitch = std::clamp(enemy.barrage_pitch + shot.pitch_degrees * pi / 180.0f, -1.55f, 1.55f);
        const float speed = pattern.speed * shot.speed_scale;
        const auto origin = step.origin(enemy.position, enemy.direction) + Vec{-enemy.direction.z, enemy.direction.x} * shot.offset;
        const auto velocity = bolt_direction(enemy.direction, shot.angle) * (speed * std::cos(pitch));
        return {0, origin, velocity, pattern.bolt_lifetime, shot.radius, pattern.damage, nullptr,
            enemy.barrage_muzzle_height, speed * std::sin(pitch), false, shot.turn_degrees_per_second};
    }

    struct Fragment
    {
        int id = 0;
        Vec position;
        Vec velocity;
        float life = 0;
    };

    enum class EnvironmentState
    {
        Intact, Damaged, Warning, Active, Spent
    };

    enum class EnvironmentKind
    {
        Pipe, Wall, Pillar
    };

    struct EnvironmentObject
    {
        int id = 0;
        EnvironmentKind kind = EnvironmentKind::Pipe;
        Vec position;
        Vec direction = {0, -1};
        Vec half_size = {1.5f, 0.35f};
        float hp = 20;
        float max_hp = 20;
        float radius = 4.5f;
        float angle = 70;
        float damage = 30;
        float warning_duration = 0.85f;
        float remaining = 0;
        EnvironmentState state = EnvironmentState::Intact;
        bool blocking() const
        {
            return kind != EnvironmentKind::Pipe && state < EnvironmentState::Active;
        }
    };

    struct FallingBlock
    {
        int id = 0;
        int owner_id = 0;
        int layer = 0;
        Vec position;
        float height = block_half_height;
        Vec velocity;
        float vertical_speed = 0;
        Vec landing;
        float landing_height = block_half_height;
        float yaw = 0;
        bool falling = false;
        bool settled = false;
        std::vector<int> hit_ids;
    };

    class Simulation
    {
        int next_id = 1;
        std::vector<Barrage> barrages = {Barrage()};
        Vec dash_direction;
        float jump_speed = 0;
        float previous_height = 0;
        void update_jump(bool pressed, float delta);
        bool standing() const;
        void move_player(Vec displacement);
        void start_attack(bool heavy);
        void fire_round(const std::array<float, 3> &target);
        void pull_wire(float delta, const Input &input);
        void start_air_anchor();
        void advance_relics(float delta);
        void start_haul(CellPosition source);
        void set_trial_floor(bool present, bool warning);
        bool can_deposit(CellPosition cell) const;
        void resolve_attack();
        void update_gear(const Input &input, float delta);
        void damage_enemy(Enemy &enemy, float damage, const std::shared_ptr<AttackRecord> &record);
        void damage_player(float damage);
        void update_enemies(float delta);
        void update_warden(Enemy &enemy);
        void start_barrage(Enemy &enemy, int index);
        bool fire_barrage_step(Enemy &enemy);
        void update_projectiles(float delta, Vec old_player);
        void burst(Vec position, int count);
        void spawn_enemy(int kind, Vec position);
        void spawn_wave();
        void create_environment();
        void create_dungeon();
        void damage_voxel(CellPosition cell, float damage, const std::shared_ptr<AttackRecord> &record);
        void warn_unsupported();
        void update_dungeon(float delta);
        void predict_landing(FallingBlock &block) const;
        void damage_environment(EnvironmentObject &object, float damage, const std::shared_ptr<AttackRecord> &record);
        void update_environment(float delta);
        void update_falling_blocks(float delta, Vec old_player);
        Vec constrain_walls(Vec position, float radius, float foot_height = 0) const;
        Vec move_body(Vec position, Vec displacement, float radius, float foot_height = 0) const;
        Vec steer(Enemy &enemy, Vec target) const;

    public:
        Barrage blast_node_pattern{"BLAST NODE RING", 4.5f, 8, 2,
            {{0.5f, 0, {{0}, {45}, {90}, {135}, {180}, {225}, {270}, {315}}}}};
        Barrage forge_gunner_pattern{"FORGE GUNNER FAN", 6, 8, 1.55f,
            {{0.45f, 0, {{-0.36f * 180 / pi}, {-0.18f * 180 / pi}, {0}, {0.18f * 180 / pi}, {0.36f * 180 / pi}}}}};
        Vec player;
        float player_height = 0;
        bool pulling = false;
        bool air_anchor = false;
        bool anchor_spent = false;
        float recoil_left = 0;
        Vec recoil_direction;
        Vec swing_velocity;
        bool boosting = false;
        float censer_heat = 0;
        float censer_cooling = 0;
        bool hauling = false;
        float haul_progress = 0;
        float haul_distance = 0;
        CellPosition haul_from, haul_to;
        DungeonCell hauled_stone;
        float trial_timer = 0;
        bool trial_open = false;
        int wire_static_box = -1;
        CellPosition wire_cell;
        std::array<float, 3> wire_anchor{};
        GridHit trace_wire(const std::array<float, 3> &target, std::array<float, 3> &point) const;
        float sight_fraction(const std::array<float, 3> &start, const std::array<float, 3> &end, bool include_enemies) const;
        Vec aim = {0, -1};
        float hp = 100;
        float cooldown = 0;
        float dash_left = 0;
        float dash_cooldown = 0;
        int hits = 0;
        int kills = 0;
        int broken_bullets = 0;
        float elapsed = 0;
        float hurt_left = 0;
        float vent_flash = 0;
        Vec vent_position;
        bool training = true;
        bool finished = false;
        bool won = false;
        bool dashing_this_tick = false;
        int wave = 1;
        bool choosing_upgrade = false;
        int range_upgrades = 0;
        int cooling_upgrades = 0;
        int overdrive_upgrades = 0;
        Heat heat;
        GearKind gear = GearKind::None;
        int cannon_rank = 0;
        int shield_rank = 0;
        int charges = 0;
        float gear_delay = 0;
        float guard_time = 0;
        int guard_hits = 0;
        std::vector<GearDrop> drops;
        const GearDrop *nearby_drop() const;
        Attack attack;
        Slash slash;
        std::vector<Enemy> enemies;
        std::vector<Projectile> projectiles;
        std::vector<Fragment> fragments;
        std::vector<EnvironmentObject> environment;
        std::vector<FallingBlock> falling_blocks;
        DungeonGrid dungeon;
        struct Collapse
        {
            std::vector<CellPosition> cells;
            float remaining = 1.0f;
        };
        std::vector<Collapse> collapses;

        bool in_boss_room() const
        {
            return !training && wave == boss_wave;
        }
        int floor_half_size() const
        {
            return in_boss_room() ? 12 : static_cast<int>(arena_half_size);
        }
        const Barrage &current_barrage(const Enemy &enemy) const
        {
            if (enemy.kind == 2)
            {
                return blast_node_pattern;
            }
            if (enemy.kind == 3)
            {
                return forge_gunner_pattern;
            }
            return barrages[enemy.barrage_index];
        }
        int barrage_count() const
        {
            return static_cast<int>(barrages.size());
        }
        void preview_barrage(int index);
        void reset(bool practice = true, bool start_at_boss = false, std::vector<Barrage> patterns = {});
        void set_test_geometry(std::vector<StaticBox> boxes);
        void tick(float delta, const Input &input);
        float barrage_obstacle_fraction(Vec start, Vec end, float height, float end_height, float radius) const;
        bool wall_between(Vec start, Vec end, float padding = 0, int ignore_id = 0) const;
    };
}
