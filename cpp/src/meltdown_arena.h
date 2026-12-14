#pragma once

#include "meltdown_sim.h"
#include "meltdown_barrage.h"
#include <godot_cpp/classes/camera3d.hpp>
#include <godot_cpp/classes/audio_stream_player.hpp>
#include <godot_cpp/classes/audio_stream_wav.hpp>
#include <godot_cpp/classes/input_event.hpp>
#include <godot_cpp/classes/label.hpp>
#include <godot_cpp/classes/mesh_instance3d.hpp>
#include <godot_cpp/classes/node3d.hpp>
#include <godot_cpp/classes/packed_scene.hpp>
#include <godot_cpp/classes/standard_material3d.hpp>
#include <godot_cpp/variant/dictionary.hpp>
#include <map>
#include <array>

namespace godot
{
    class MeltdownArena : public Node3D
    {
        GDCLASS(MeltdownArena, Node3D)

        meltdown::Simulation simulation;
        Camera3D *camera = nullptr;
        Transform3D camera_home;
        double orbit_yaw = 0;
        float orbit_pitch = 0;
        bool mouse_captured = false;
        Label *aim_marker = nullptr;
        Node3D *player = nullptr;
        Node3D *weapon_pivot = nullptr;
        MeshInstance3D *attack_mesh = nullptr;
        MeshInstance3D *wire = nullptr;
        std::array<MeshInstance3D *, 48> chain_links{};
        MeshInstance3D *hauled_block = nullptr;
        MeshInstance3D *censer_flame = nullptr;
        Label *censer_status = nullptr;
        MeshInstance3D *spirit_bolt = nullptr;
        Label *status = nullptr;
        Label *message = nullptr;
        Label *center_message = nullptr;
        Label *skills = nullptr;
        Label *gear_hint = nullptr;
        MeshInstance3D *held_cannon = nullptr;
        MeshInstance3D *held_shield = nullptr;
        std::map<int, MeshInstance3D *> drop_meshes;
        void present_gear();
        Label *enemy_direction = nullptr;
        Node *heat_bar = nullptr;
        Node *hp_bar = nullptr;
        MeshInstance3D *player_body = nullptr;
        MeshInstance3D *vent_mesh = nullptr;
        MeshInstance3D *vent_ring = nullptr;
        MeshInstance3D *heat_ring = nullptr;
        MeshInstance3D *heat_ring_background = nullptr;
        std::map<float, Ref<Mesh>> sector_meshes;
        std::map<std::pair<float, float>, Ref<Mesh>> full_ring_meshes;
        Ref<Mesh> charge_mesh;
        MeshInstance3D *heat_core = nullptr;
        Node3D *weapon = nullptr;
        Vector3 weapon_scale;
        Node3D *player_skin = nullptr;
        bool animated_runner = false;
        // Slots 0..4 match the simulation's enemy kinds, slot 5 is the player.
        static constexpr int player_slot = 5;
        static constexpr int warden_slot = 6;
        std::array<Ref<PackedScene>, warden_slot + 1> actor_scenes;
        decltype(actor_scenes) active_actor_scenes;
        void create_player_skin();
        Node3D *create_actor_skin(int slot, Node3D *parent);
        std::array<MeshInstance3D *, 8> steam_meshes = {};
        struct Trail
        {
            MeshInstance3D *mesh = nullptr;
            float life = 0;
        };
        std::array<Trail, 6> trails;
        Ref<Mesh> default_trail;
        float trail_clock = 0;
        float steam_left = 0;
        float heat_spent_left = 0;
        meltdown::Vec steam_origin;
        bool ignition = false;
        Vector3 last_trail_position;
        struct EnemyVisual
        {
            Node3D *root = nullptr;
            Node3D *animated_warden = nullptr;
            bool defeated = false;
            MeshInstance3D *body = nullptr;
            Ref<Material> rest_material;
            MeshInstance3D *health = nullptr;
            MeshInstance3D *warning = nullptr;
            std::array<Node3D *, 8> armor = {};
        };
        std::map<int, EnemyVisual> enemy_visuals;
        std::map<int, MeshInstance3D *> projectile_meshes;
        std::map<int, MeshInstance3D *> fragment_meshes;
        struct EnvironmentVisual
        {
            Node3D *body = nullptr;
            MeshInstance3D *danger = nullptr;
            MeshInstance3D *health = nullptr;
            MeshInstance3D *direction = nullptr;
            meltdown::EnvironmentState state = meltdown::EnvironmentState::Intact;
        };
        std::map<int, EnvironmentVisual> environment_visuals;
        Ref<PackedScene> pipe_visual;
        Ref<PackedScene> wall_visual;
        Ref<PackedScene> pillar_block_visual;
        Ref<Material> dungeon_material;
        struct DungeonVisual
        {
            MeshInstance3D *mesh = nullptr;
            unsigned revision = 0;
        };
        std::map<meltdown::CellPosition, DungeonVisual> dungeon_visuals;
        void present_dungeon();
        void clear_dungeon_visuals();
        struct BlockVisual
        {
            Node3D *body = nullptr;
            MeshInstance3D *shadow = nullptr;
            MeshInstance3D *landing = nullptr;
            bool settled = false;
        };
        std::map<int, BlockVisual> block_visuals;
        Ref<AudioStream> environment_warning_sound;
        Ref<AudioStream> environment_burst_sound;
        Ref<StandardMaterial3D> environment_active_material;
        Label *environment_hint = nullptr;
        Ref<StandardMaterial3D> cyan;
        Ref<StandardMaterial3D> orange;
        Ref<StandardMaterial3D> white;
        Ref<StandardMaterial3D> pink;
        Ref<StandardMaterial3D> gold;
        Ref<StandardMaterial3D> warning_material;
        Ref<StandardMaterial3D> slash_material;
        Ref<StandardMaterial3D> player_material;
        Ref<StandardMaterial3D> vent_material;
        Ref<StandardMaterial3D> vent_ring_material;
        Ref<StandardMaterial3D> heat_ring_material;
        Ref<StandardMaterial3D> steam_material;
        PackedVector3Array test_collision_boxes;
        bool practice = false;
        bool start_at_boss = false;
        Ref<MeltdownBarragePattern> blast_node_pattern;
        Ref<MeltdownBarragePattern> forge_gunner_pattern;
        float boss_barrage_duration_multiplier = 1;
        TypedArray<MeltdownBarragePattern> boss_patterns;
        Node3D *boundary = nullptr;
        Node3D *kiln = nullptr;
        Label *boss_status = nullptr;
        String boss_title;
        void refresh_room();
        bool paused = false;
    bool resume_on_focus_in = false;
        bool muted = false;
        AudioStreamPlayer *swing_audio = nullptr;
        AudioStreamPlayer *hit_audio = nullptr;
        Ref<AudioStreamWAV> swing_sound;
        Ref<AudioStreamWAV> hit_sound;
        Ref<AudioStreamWAV> heat_sound;
        Ref<AudioStreamWAV> vent_sound;
        Ref<AudioStreamWAV> cooling_sound;
        Ref<AudioStreamWAV> warning_sound;
        void setup_input();
        void update_camera();
        std::array<float, 3> reticle_target(bool include_enemies, bool *empty = nullptr) const;
        void capture_mouse(bool capture);
        void present();
        void present_player();
        void present_enemies();
        void present_attacks();
        void present_projectiles();
        void present_fragments();
        void present_hud();
        MeshInstance3D *box(Node3D *parent, Vector3 position, Vector3 size, const Ref<StandardMaterial3D> &material);
        void draw_sector(MeshInstance3D *target, meltdown::Vec position, meltdown::Vec direction, float radius, float angle);
        void draw_charge(MeshInstance3D *target, const meltdown::Enemy &enemy);
        void draw_barrage_volley(MeshInstance3D *target, const meltdown::Enemy &enemy);
        void draw_ring(MeshInstance3D *target, meltdown::Vec position, float radius, float width, float fraction);
        void update_feedback(float delta);
        void present_environment();
        void present_blocks();
        void clear_environment_visuals();
        Node3D *instantiate_visual(const Ref<PackedScene> &scene, Node3D *parent = nullptr);

    protected:
        static void _bind_methods();
        void _notification(int what);

    public:
        void _ready() override;
        void _physics_process(double delta) override;
        void _input(const Ref<InputEvent> &event) override;
        void _exit_tree() override;
        Dictionary get_snapshot() const;
        void restart();
        void set_training(bool enabled);
        void set_test_collision_boxes(const PackedVector3Array &value);
        PackedVector3Array get_test_collision_boxes() const
        {
            return test_collision_boxes;
        }
        void set_blast_node_pattern(const Ref<MeltdownBarragePattern> &value)
        {
            blast_node_pattern = value;
        }
        Ref<MeltdownBarragePattern> get_blast_node_pattern() const
        {
            return blast_node_pattern;
        }
        void set_forge_gunner_pattern(const Ref<MeltdownBarragePattern> &value)
        {
            forge_gunner_pattern = value;
        }
        Ref<MeltdownBarragePattern> get_forge_gunner_pattern() const
        {
            return forge_gunner_pattern;
        }
        void set_boss_barrage_duration_multiplier(float value)
        {
            if (std::isfinite(value))
            {
                boss_barrage_duration_multiplier = std::clamp(value, 0.5f, 4.0f);
            }
        }
        float get_boss_barrage_duration_multiplier() const
        {
            return boss_barrage_duration_multiplier;
        }
        void set_boss_patterns(const TypedArray<MeltdownBarragePattern> &value)
        {
            boss_patterns = value;
        }
        TypedArray<MeltdownBarragePattern> get_boss_patterns() const
        {
            return boss_patterns;
        }
        void set_start_at_boss(bool enabled)
        {
            start_at_boss = enabled;
        }
        bool get_start_at_boss() const
        {
            return start_at_boss;
        }
        void set_muted(bool enabled);
        void set_actor_visual(int slot, const Ref<PackedScene> &scene);
        Ref<PackedScene> get_actor_visual(int slot) const;
        void set_pipe_visual(const Ref<PackedScene> &scene);
        Ref<PackedScene> get_pipe_visual() const;
        void set_wall_visual(const Ref<PackedScene> &scene);
        Ref<PackedScene> get_wall_visual() const;
        void set_pillar_block_visual(const Ref<PackedScene> &scene);
        Ref<PackedScene> get_pillar_block_visual() const;
        void set_dungeon_material(const Ref<Material> &value);
        Ref<Material> get_dungeon_material() const;
        void set_environment_warning_sound(const Ref<AudioStream> &sound);
        Ref<AudioStream> get_environment_warning_sound() const;
        void set_environment_burst_sound(const Ref<AudioStream> &sound);
        Ref<AudioStream> get_environment_burst_sound() const;
    };
}
