#include "meltdown_arena.h"

#include <godot_cpp/classes/array_mesh.hpp>
#include <godot_cpp/classes/box_mesh.hpp>
#include <godot_cpp/classes/engine.hpp>
#include <godot_cpp/classes/input.hpp>
#include <godot_cpp/classes/input_event_key.hpp>
#include <godot_cpp/classes/input_event_mouse_button.hpp>
#include <godot_cpp/classes/input_event_mouse_motion.hpp>
#include <godot_cpp/classes/input_map.hpp>
#include <godot_cpp/classes/viewport.hpp>
#include <godot_cpp/core/class_db.hpp>

using namespace godot;

namespace
{
    Ref<StandardMaterial3D> material(Color color, bool unshaded = false)
    {
        Ref<StandardMaterial3D> result;
        result.instantiate();
        result->set_albedo(color);
        result->set_roughness(0.7f);
        result->set_diffuse_mode(BaseMaterial3D::DIFFUSE_TOON);
        result->set_specular_mode(BaseMaterial3D::SPECULAR_DISABLED);
        result->set_cull_mode(BaseMaterial3D::CULL_DISABLED);
        if (unshaded)
            result->set_shading_mode(BaseMaterial3D::SHADING_MODE_UNSHADED);
        return result;
    }

    Vector3 world(meltdown::Vec value, float y = 0)
    {
        return Vector3(value.x, y, value.z);
    }

    Color heat_color(int tier)
    {
        const Color colors[] = {Color(0.33, 0.77, 0.86), Color(0.95, 0.7, 0.25),
            Color(1, 0.35, 0.12), Color(1, 0.17, 0.08), Color(1, 0.94, 0.76)};
        return colors[tier];
    }

    Ref<AudioStreamWAV> tone(float frequency, float duration)
    {
        Ref<AudioStreamWAV> result;
        result.instantiate();
        result->set_format(AudioStreamWAV::FORMAT_16_BITS);
        result->set_mix_rate(22050);
        const int samples = static_cast<int>(22050 * duration);
        PackedByteArray bytes;
        bytes.resize(samples * 2);
        for (int i = 0; i < samples; ++i)
        {
            const float progress = static_cast<float>(i) / samples;
            const float phase = 2 * meltdown::pi * frequency * i / 22050 * (1 - 0.3f * progress);
            const auto sample = static_cast<int16_t>(std::sin(phase) * (1 - progress) * (1 - progress) * 6500);
            bytes.set(i * 2, static_cast<uint8_t>(sample & 255));
            bytes.set(i * 2 + 1, static_cast<uint8_t>((static_cast<uint16_t>(sample) >> 8) & 255));
        }
        result->set_data(bytes);
        return result;
    }
}

void MeltdownArena::_bind_methods()
{
    ClassDB::bind_method(D_METHOD("get_snapshot"), &MeltdownArena::get_snapshot);
    ClassDB::bind_method(D_METHOD("set_actor_visual", "slot", "scene"), &MeltdownArena::set_actor_visual);
    ClassDB::bind_method(D_METHOD("get_actor_visual", "slot"), &MeltdownArena::get_actor_visual);
    const char *slots[] = {"training_target_visual", "spark_hound_visual", "blast_node_visual",
        "forge_gunner_visual", "molten_brute_visual", "player_visual", "kiln_warden_visual"};
    for (int slot = 0; slot <= warden_slot; ++slot)
    {
        ADD_PROPERTYI(PropertyInfo(Variant::OBJECT, slots[slot], PROPERTY_HINT_RESOURCE_TYPE, "PackedScene"),
            "set_actor_visual", "get_actor_visual", slot);
    }
    ClassDB::bind_method(D_METHOD("set_dungeon_material", "material"), &MeltdownArena::set_dungeon_material);
    ClassDB::bind_method(D_METHOD("get_dungeon_material"), &MeltdownArena::get_dungeon_material);
    ADD_PROPERTY(PropertyInfo(Variant::OBJECT, "dungeon_material", PROPERTY_HINT_RESOURCE_TYPE, "Material"),
        "set_dungeon_material", "get_dungeon_material");
    ClassDB::bind_method(D_METHOD("set_test_collision_boxes", "boxes"), &MeltdownArena::set_test_collision_boxes);
    ClassDB::bind_method(D_METHOD("get_test_collision_boxes"), &MeltdownArena::get_test_collision_boxes);
    ADD_PROPERTY(PropertyInfo(Variant::PACKED_VECTOR3_ARRAY, "test_collision_boxes"),
        "set_test_collision_boxes", "get_test_collision_boxes");
    ClassDB::bind_method(D_METHOD("restart"), &MeltdownArena::restart);
    ClassDB::bind_method(D_METHOD("set_training", "enabled"), &MeltdownArena::set_training);
    ClassDB::bind_method(D_METHOD("set_blast_node_pattern", "pattern"), &MeltdownArena::set_blast_node_pattern);
    ClassDB::bind_method(D_METHOD("get_blast_node_pattern"), &MeltdownArena::get_blast_node_pattern);
    ADD_PROPERTY(PropertyInfo(Variant::OBJECT, "blast_node_pattern", PROPERTY_HINT_RESOURCE_TYPE, "MeltdownBarragePattern"),
        "set_blast_node_pattern", "get_blast_node_pattern");
    ClassDB::bind_method(D_METHOD("set_forge_gunner_pattern", "pattern"), &MeltdownArena::set_forge_gunner_pattern);
    ClassDB::bind_method(D_METHOD("get_forge_gunner_pattern"), &MeltdownArena::get_forge_gunner_pattern);
    ADD_PROPERTY(PropertyInfo(Variant::OBJECT, "forge_gunner_pattern", PROPERTY_HINT_RESOURCE_TYPE, "MeltdownBarragePattern"),
        "set_forge_gunner_pattern", "get_forge_gunner_pattern");
    ClassDB::bind_method(D_METHOD("set_boss_barrage_duration_multiplier", "value"), &MeltdownArena::set_boss_barrage_duration_multiplier);
    ClassDB::bind_method(D_METHOD("get_boss_barrage_duration_multiplier"), &MeltdownArena::get_boss_barrage_duration_multiplier);
    ADD_PROPERTY(PropertyInfo(Variant::FLOAT, "boss_barrage_duration_multiplier", PROPERTY_HINT_RANGE, "0.5,4,0.1"),
        "set_boss_barrage_duration_multiplier", "get_boss_barrage_duration_multiplier");
    ClassDB::bind_method(D_METHOD("set_boss_patterns", "patterns"), &MeltdownArena::set_boss_patterns);
    ClassDB::bind_method(D_METHOD("get_boss_patterns"), &MeltdownArena::get_boss_patterns);
    ADD_PROPERTY(PropertyInfo(Variant::ARRAY, "boss_patterns", PROPERTY_HINT_ARRAY_TYPE, "MeltdownBarragePattern"),
        "set_boss_patterns", "get_boss_patterns");
    ClassDB::bind_method(D_METHOD("set_start_at_boss", "enabled"), &MeltdownArena::set_start_at_boss);
    ClassDB::bind_method(D_METHOD("get_start_at_boss"), &MeltdownArena::get_start_at_boss);
    ADD_PROPERTY(PropertyInfo(Variant::BOOL, "start_at_boss"), "set_start_at_boss", "get_start_at_boss");
    ClassDB::bind_method(D_METHOD("set_muted", "enabled"), &MeltdownArena::set_muted);
    ClassDB::bind_method(D_METHOD("set_pipe_visual", "scene"), &MeltdownArena::set_pipe_visual);
    ClassDB::bind_method(D_METHOD("get_pipe_visual"), &MeltdownArena::get_pipe_visual);
    ClassDB::bind_method(D_METHOD("set_wall_visual", "scene"), &MeltdownArena::set_wall_visual);
    ClassDB::bind_method(D_METHOD("get_wall_visual"), &MeltdownArena::get_wall_visual);
    ADD_PROPERTY(PropertyInfo(Variant::OBJECT, "pipe_visual", PROPERTY_HINT_RESOURCE_TYPE, "PackedScene"), "set_pipe_visual", "get_pipe_visual");
    ADD_PROPERTY(PropertyInfo(Variant::OBJECT, "wall_visual", PROPERTY_HINT_RESOURCE_TYPE, "PackedScene"), "set_wall_visual", "get_wall_visual");
    ClassDB::bind_method(D_METHOD("set_pillar_block_visual", "scene"), &MeltdownArena::set_pillar_block_visual);
    ClassDB::bind_method(D_METHOD("get_pillar_block_visual"), &MeltdownArena::get_pillar_block_visual);
    ADD_PROPERTY(PropertyInfo(Variant::OBJECT, "pillar_block_visual", PROPERTY_HINT_RESOURCE_TYPE, "PackedScene"),
        "set_pillar_block_visual", "get_pillar_block_visual");
    ClassDB::bind_method(D_METHOD("set_environment_warning_sound", "sound"), &MeltdownArena::set_environment_warning_sound);
    ClassDB::bind_method(D_METHOD("get_environment_warning_sound"), &MeltdownArena::get_environment_warning_sound);
    ClassDB::bind_method(D_METHOD("set_environment_burst_sound", "sound"), &MeltdownArena::set_environment_burst_sound);
    ClassDB::bind_method(D_METHOD("get_environment_burst_sound"), &MeltdownArena::get_environment_burst_sound);
    ADD_PROPERTY(PropertyInfo(Variant::OBJECT, "environment_warning_sound", PROPERTY_HINT_RESOURCE_TYPE, "AudioStream"),
        "set_environment_warning_sound", "get_environment_warning_sound");
    ADD_PROPERTY(PropertyInfo(Variant::OBJECT, "environment_burst_sound", PROPERTY_HINT_RESOURCE_TYPE, "AudioStream"),
        "set_environment_burst_sound", "get_environment_burst_sound");
}

void MeltdownArena::set_environment_warning_sound(const Ref<AudioStream> &sound)
{
    environment_warning_sound = sound;
}

Ref<AudioStream> MeltdownArena::get_environment_warning_sound() const
{
    return environment_warning_sound;
}

void MeltdownArena::set_environment_burst_sound(const Ref<AudioStream> &sound)
{
    environment_burst_sound = sound;
}

Ref<AudioStream> MeltdownArena::get_environment_burst_sound() const
{
    return environment_burst_sound;
}

void MeltdownArena::clear_environment_visuals()
{
    for (const auto &entry : block_visuals)
    {
        for (Node3D *node : {entry.second.body, static_cast<Node3D *>(entry.second.shadow), static_cast<Node3D *>(entry.second.landing)})
        {
            remove_child(node);
            node->queue_free();
        }
    }
    block_visuals.clear();
    for (const auto &entry : environment_visuals)
    {
        for (Node3D *node : {entry.second.body, static_cast<Node3D *>(entry.second.danger),
            static_cast<Node3D *>(entry.second.health), static_cast<Node3D *>(entry.second.direction)})
        {
            remove_child(node);
            node->queue_free();
        }
    }
    environment_visuals.clear();
}

void MeltdownArena::set_pipe_visual(const Ref<PackedScene> &scene)
{
    pipe_visual = scene;
    clear_environment_visuals();
}

Ref<PackedScene> MeltdownArena::get_pipe_visual() const
{
    return pipe_visual;
}

void MeltdownArena::set_wall_visual(const Ref<PackedScene> &scene)
{
    wall_visual = scene;
    clear_environment_visuals();
}

Ref<PackedScene> MeltdownArena::get_wall_visual() const
{
    return wall_visual;
}

void MeltdownArena::set_pillar_block_visual(const Ref<PackedScene> &scene)
{
    pillar_block_visual = scene;
    clear_environment_visuals();
}

Ref<PackedScene> MeltdownArena::get_pillar_block_visual() const
{
    return pillar_block_visual;
}

void MeltdownArena::setup_input()
{
    InputMap *map = InputMap::get_singleton();
    const char *names[] = {"md_left", "md_right", "md_forward", "md_back", "md_dodge", "md_restart",
        "md_vent", "md_overdrive", "md_training", "md_pause", "md_upgrade_1", "md_upgrade_2", "md_upgrade_3", "md_mute",
        "md_pickup", "md_use_gear", "md_jump", "md_light", "md_heavy", "md_haul", "md_boost"};
    const Key keys[] = {KEY_A, KEY_D, KEY_W, KEY_S, KEY_SHIFT, KEY_R, KEY_Q, KEY_E, KEY_F1, KEY_ESCAPE, KEY_1, KEY_2, KEY_3, KEY_M,
        KEY_F, KEY_G, KEY_SPACE, KEY_Z, KEY_X, KEY_CTRL, KEY_C};
    for (size_t i = 0; i < std::size(keys); ++i)
    {
        if (map->has_action(names[i]))
            continue;
        map->add_action(names[i]);
        Ref<InputEventKey> key;
        key.instantiate();
        key->set_physical_keycode(keys[i]);
        map->action_add_event(names[i], key);
    }
    for (int i = 0; i < 2; ++i)
    {
        const char *name = i == 0 ? "md_fire" : "md_grapple";
        if (map->has_action(name))
            continue;
        map->add_action(name);
        Ref<InputEventMouseButton> mouse;
        mouse.instantiate();
        mouse->set_button_index(i == 0 ? MOUSE_BUTTON_LEFT : MOUSE_BUTTON_RIGHT);
        map->action_add_event(name, mouse);
    }
}

MeshInstance3D *MeltdownArena::box(Node3D *parent, Vector3 position, Vector3 size, const Ref<StandardMaterial3D> &surface)
{
    MeshInstance3D *node = memnew(MeshInstance3D);
    Ref<BoxMesh> mesh;
    mesh.instantiate();
    mesh->set_size(size);
    node->set_mesh(mesh);
    node->set_material_override(surface);
    parent->add_child(node);
    node->set_position(position);
    return node;
}

void MeltdownArena::_ready()
{
    if (Engine::get_singleton()->is_editor_hint())
        return;
    camera = Object::cast_to<Camera3D>(get_node_or_null("Camera"));
    status = Object::cast_to<Label>(get_node_or_null("HUD/Status"));
    message = Object::cast_to<Label>(get_node_or_null("HUD/Message"));
    center_message = Object::cast_to<Label>(get_node_or_null("HUD/Center"));
    skills = Object::cast_to<Label>(get_node_or_null("HUD/Skills"));
    enemy_direction = Object::cast_to<Label>(get_node_or_null("HUD/EnemyDirection"));
    environment_hint = Object::cast_to<Label>(get_node_or_null("HUD/EnvironmentHint"));
    heat_bar = get_node_or_null("HUD/Heat");
    hp_bar = get_node_or_null("HUD/Health");
    if (!camera || !status || !message)
    {
        set_physics_process(false);
        return;
    }
    setup_input();
    camera_home = camera->get_transform();
    aim_marker = Object::cast_to<Label>(get_node_or_null("HUD/Aim"));
    cyan = material(Color(0.33, 0.77, 0.86));
    orange = material(Color(0.96, 0.37, 0.16));
    white = material(Color(1.0, 0.94, 0.76), true);
    pink = material(Color(1.0, 0.12, 0.42), true);
    gold = material(Color(0.96, 0.63, 0.27));
    warning_material = material(Color(0.85, 0.06, 0.24, 0.38f), true);
    warning_material->set_transparency(BaseMaterial3D::TRANSPARENCY_ALPHA);
    environment_active_material = material(Color(1, 0.65, 0.12, 0.6f), true);
    environment_active_material->set_transparency(BaseMaterial3D::TRANSPARENCY_ALPHA);
    slash_material = material(Color(0.85, 0.96, 1, 0.3f), true);
    slash_material->set_transparency(BaseMaterial3D::TRANSPARENCY_ALPHA);
    player_material = material(Color(0.33, 0.77, 0.86));
    player_material->set_feature(BaseMaterial3D::FEATURE_EMISSION, true);
    vent_material = material(Color(0.45, 0.95, 1, 0.2f), true);
    vent_material->set_transparency(BaseMaterial3D::TRANSPARENCY_ALPHA);
    vent_ring_material = material(Color(0.65, 1, 1, 0.9f), true);
    vent_ring_material->set_transparency(BaseMaterial3D::TRANSPARENCY_ALPHA);
    heat_ring_material = material(Color(1, 0.8, 0.3), true);
    steam_material = material(Color(0.65, 0.95, 1, 0.3f), true);
    steam_material->set_transparency(BaseMaterial3D::TRANSPARENCY_ALPHA);
    const float half = meltdown::arena_half_size;
    boundary = memnew(Node3D);
    add_child(boundary);
    kiln = Object::cast_to<Node3D>(get_node_or_null("Kiln"));
    boss_status = Object::cast_to<Label>(get_node_or_null("HUD/Boss"));
    for (int side : {-1, 1})
    {
        box(boundary, Vector3(side * (half - 0.3f), 0.2, 0), Vector3(0.2, 0.4, half * 2 - 0.4f), cyan);
        box(boundary, Vector3(0, 0.2, side * (half - 0.3f)), Vector3(half * 2 - 0.4f, 0.4, 0.2), cyan);
    }
    player = memnew(Node3D);
    player->set_name("Player");
    add_child(player);
    gear_hint = Object::cast_to<Label>(get_node_or_null("HUD/Gear"));
    held_cannon = Object::cast_to<MeshInstance3D>(get_node_or_null("Loadout/Cannon"));
    held_shield = Object::cast_to<MeshInstance3D>(get_node_or_null("Loadout/Shield"));
    if (held_cannon && held_shield)
    {
        held_cannon->get_parent()->reparent(player, false);
    }
    heat_core = box(player, Vector3(0, 1.3, 0), Vector3(0.22, 0.8, 0.22), white);
    heat_core->set_name("OverdriveCore");
    wire = memnew(MeshInstance3D);
    add_child(wire);
    wire->set_name("GrappleWire");
    wire->set_visible(false);
    auto *link = Object::cast_to<MeshInstance3D>(get_node_or_null("ChainLink"));
    if (link)
    {
        for (auto &piece : chain_links)
        {
            piece = memnew(MeshInstance3D);
            piece->set_mesh(link->get_mesh());
            add_child(piece);
            piece->hide();
        }
    }
    hauled_block = Object::cast_to<MeshInstance3D>(get_node_or_null("HauledStone"));
    censer_status = Object::cast_to<Label>(get_node_or_null("HUD/Censer"));
    spirit_bolt = Object::cast_to<MeshInstance3D>(get_node_or_null("SpiritBolt"));
    attack_mesh = memnew(MeshInstance3D);
    add_child(attack_mesh);
    attack_mesh->set_material_override(slash_material);
    vent_mesh = memnew(MeshInstance3D);
    add_child(vent_mesh);
    vent_mesh->set_material_override(vent_material);
    vent_ring = memnew(MeshInstance3D);
    vent_ring->set_name("VentShockwave");
    add_child(vent_ring);
    vent_ring->set_material_override(vent_ring_material);
    heat_ring = memnew(MeshInstance3D);
    heat_ring->set_name("HeatTimer");
    add_child(heat_ring);
    heat_ring->set_material_override(heat_ring_material);
    heat_ring_background = memnew(MeshInstance3D);
    add_child(heat_ring_background);
    heat_ring_background->set_material_override(material(Color(0.15, 0.22, 0.28), true));
    for (auto &steam : steam_meshes)
        steam = box(this, {}, Vector3(0.18, 0.35, 0.18), steam_material);
    for (auto &trail : trails)
    {
        const auto surface = material(Color(1, 0.83, 0.4, 0.2f), true);
        surface->set_transparency(BaseMaterial3D::TRANSPARENCY_ALPHA);
        trail.mesh = box(this, {}, Vector3(0.65, 1.1, 0.65), surface);
    }
    default_trail = trails.front().mesh->get_mesh();
    swing_audio = memnew(AudioStreamPlayer);
    hit_audio = memnew(AudioStreamPlayer);
    add_child(swing_audio);
    add_child(hit_audio);
    swing_audio->set_volume_db(-12);
    hit_audio->set_volume_db(-10);
    swing_sound = tone(380, 0.09f);
    hit_sound = tone(140, 0.13f);
    heat_sound = tone(740, 0.28f);
    vent_sound = tone(85, 0.35f);
    cooling_sound = tone(190, 0.4f);
    warning_sound = tone(1100, 0.12f);
    restart();
}

void MeltdownArena::_notification(int what)
{
    if (!player)
        return;
    if (what == NOTIFICATION_APPLICATION_FOCUS_OUT)
    {
        if (!paused)
            resume_on_focus_in = true;
        paused = true;
        capture_mouse(false);
    }
    else if (what == NOTIFICATION_APPLICATION_FOCUS_IN && resume_on_focus_in)
    {
        resume_on_focus_in = false;
        paused = false;
        capture_mouse(!simulation.finished && !simulation.choosing_upgrade);
    }
}

void MeltdownArena::capture_mouse(bool capture)
{
    mouse_captured = capture;
    Input *input = Input::get_singleton();
    const auto mode = capture ? Input::MOUSE_MODE_CAPTURED : Input::MOUSE_MODE_VISIBLE;
    if (input->get_mouse_mode() != mode)
    {
        input->set_mouse_mode(mode);
    }
}

void MeltdownArena::update_camera()
{
    const Vector3 shoulder(0, 1.25f, 0);
    Transform3D view = camera_home;
    view.origin -= shoulder;
    view = view.rotated(camera_home.basis.get_column(0).normalized(), orbit_pitch);
    view.origin += shoulder;
    view = view.rotated(Vector3(0, 1, 0), orbit_yaw);
    view.origin += world(simulation.player, std::max(0.0f, simulation.player_height - 1.0f));
    camera->set_transform(view);
}

std::array<float, 3> MeltdownArena::reticle_target(bool include_enemies, bool *empty) const
{
    const Vector2 pixel = aim_marker ? aim_marker->get_global_rect().get_center() :
        get_viewport()->get_visible_rect().get_center();
    const Vector3 origin = camera->project_ray_origin(pixel);
    const Vector3 end = to_local(origin + camera->project_ray_normal(pixel) * 40.0f);
    const Vector3 eye = to_local(origin);
    const Vector3 direction = (end - eye).normalized();
    const Vector3 muzzle = world(simulation.player, simulation.player_height + meltdown::muzzle_height);
    // The shoulder camera can be behind cover. Only select targets ahead of the player.
    const Vector3 start = eye + direction * std::max(0.0f, (muzzle - eye).dot(direction));
    const float fraction = simulation.sight_fraction({start.x, start.y, start.z}, {end.x, end.y, end.z}, include_enemies);
    if (empty)
    {
        *empty = fraction >= 1;
    }
    const Vector3 target = start.lerp(end, fraction);
    return {target.x, target.y, target.z};
}

void MeltdownArena::_input(const Ref<InputEvent> &event)
{
    const Ref<InputEventKey> key = event;
    if (start_at_boss && !paused && simulation.in_boss_room() && key.is_valid() && key->is_pressed() && !key->is_echo())
    {
        const Key code = key->get_physical_keycode();
        if (code >= KEY_0 && code <= KEY_9)
        {
            simulation.preview_barrage(code == KEY_0 ? 9 : code - KEY_1);
        }
        else if ((code == KEY_BRACKETLEFT || code == KEY_BRACKETRIGHT) && !simulation.enemies.empty())
        {
            const int count = simulation.barrage_count();
            const int current = simulation.enemies.front().barrage_index;
            const int next = code == KEY_BRACKETRIGHT ? current + 1 : std::max(0, current) - 1;
            simulation.preview_barrage((next + count) % count);
        }
    }
    const Ref<InputEventMouseMotion> motion = event;
    if (mouse_captured && motion.is_valid())
    {
        constexpr double radians_per_pixel = 0.0025;
        orbit_yaw = std::remainder(orbit_yaw - motion->get_screen_relative().x * radians_per_pixel, Math::TAU);
        orbit_pitch = std::clamp(orbit_pitch - motion->get_screen_relative().y * 0.002f,
            Math::deg_to_rad(-24.0f), Math::deg_to_rad(test_collision_boxes.is_empty() ? 20.0f : 40.0f));
        update_camera();
    }
}

void MeltdownArena::_exit_tree()
{
    capture_mouse(false);
    if (swing_audio)
        swing_audio->stop();
    if (hit_audio)
        hit_audio->stop();
}

void MeltdownArena::set_test_collision_boxes(const PackedVector3Array &value)
{
    ERR_FAIL_COND_MSG(value.size() % 2 != 0, "Test collision boxes require low/high pairs.");
    for (int i = 0; i < value.size(); i += 2)
    {
        const Vector3 low = value[i], high = value[i + 1];
        ERR_FAIL_COND_MSG(!low.is_finite() || !high.is_finite() || low.x >= high.x ||
            low.y >= high.y || low.z >= high.z, "Test collision box bounds must be finite and ordered.");
    }
    test_collision_boxes = value;
}

void MeltdownArena::restart()
{
    for (const auto &entry : drop_meshes)
    {
        entry.second->queue_free();
    }
    drop_meshes.clear();
    std::vector<meltdown::Barrage> patterns;
    for (int i = 0; i < boss_patterns.size(); ++i)
    {
        Ref<MeltdownBarragePattern> resource = boss_patterns[i];
        meltdown::Barrage pattern;
        if (resource.is_valid() && resource->read_pattern(pattern))
        {
            patterns.push_back(std::move(pattern));
        }
        else
        {
            WARN_PRINT("Skipped invalid boss pattern in slot " + String::num_int64(i));
        }
    }
    if (!test_collision_boxes.is_empty())
    {
        practice = true;
    }
    if (patterns.empty())
    {
        patterns.emplace_back();
    }
    for (auto &pattern : patterns)
    {
        pattern.stretch_attack(boss_barrage_duration_multiplier);
    }
    simulation.reset(practice, start_at_boss, std::move(patterns));
    auto load_enemy_pattern = [](const Ref<MeltdownBarragePattern> &resource, meltdown::Barrage &target)
    {
        if (resource.is_valid())
        {
            meltdown::Barrage pattern;
            if (resource->read_pattern(pattern))
            {
                target = std::move(pattern);
            }
            else
            {
                WARN_PRINT("Invalid enemy barrage: " + resource->get_name());
            }
        }
    };
    load_enemy_pattern(blast_node_pattern, simulation.blast_node_pattern);
    load_enemy_pattern(forge_gunner_pattern, simulation.forge_gunner_pattern);
    if (!test_collision_boxes.is_empty())
    {
        std::vector<meltdown::StaticBox> boxes;
        for (int i = 0; i < test_collision_boxes.size(); i += 2)
        {
            const Vector3 low = test_collision_boxes[i], high = test_collision_boxes[i + 1];
            boxes.push_back({{low.x, low.y, low.z}, {high.x, high.y, high.z}});
        }
        simulation.set_test_geometry(std::move(boxes));
    }
    refresh_room();
    paused = false;
    resume_on_focus_in = false;
    steam_left = 0;
    heat_spent_left = 0;
    trail_clock = 0;
    ignition = false;
    last_trail_position = Vector3();
    for (auto &trail : trails)
    {
        trail.life = 0;
        if (trail.mesh)
            trail.mesh->hide();
    }
    for (const auto &entry : enemy_visuals)
    {
        entry.second.root->queue_free();
        remove_child(entry.second.warning);
        entry.second.warning->queue_free();
    }
    enemy_visuals.clear();
    active_actor_scenes = actor_scenes;
    if (player)
    {
        create_player_skin();
    }
    for (const auto &entry : projectile_meshes)
        entry.second->queue_free();
    projectile_meshes.clear();
    for (const auto &entry : fragment_meshes)
        entry.second->queue_free();
    fragment_meshes.clear();
    if (player)
        present();
}

void MeltdownArena::set_training(bool enabled)
{
    practice = enabled;
    restart();
}

void MeltdownArena::refresh_room()
{
    clear_dungeon_visuals();
    clear_environment_visuals();
    orbit_yaw = 0;
    orbit_pitch = 0;
    if (kiln)
    {
        kiln->set_visible(simulation.in_boss_room());
    }
    if (boundary)
    {
        const float scale = simulation.floor_half_size() / meltdown::arena_half_size;
        boundary->set_scale(Vector3(scale, 1, scale));
    }
    for (auto &trail : trails)
    {
        trail.life = 0;
    }
    steam_left = 0;
    last_trail_position = world(simulation.player);
}

void MeltdownArena::set_muted(bool enabled)
{
    muted = enabled;
    if (muted)
    {
        if (swing_audio)
            swing_audio->stop();
        if (hit_audio)
            hit_audio->stop();
    }
}

void MeltdownArena::_physics_process(double delta)
{
    if (!player)
        return;
    Input *input = Input::get_singleton();
    if (input->is_action_just_pressed("md_training"))
        set_training(!practice);
    if (input->is_action_just_pressed("md_pause"))
    {
        resume_on_focus_in = false;
        paused = !paused;
    }
    if (input->is_action_just_pressed("md_mute"))
        set_muted(!muted);
    if (input->is_action_just_pressed("md_restart") && (simulation.finished || practice))
        restart();
    if (paused)
    {
        present();
        return;
    }
    meltdown::Input command;
    const Vector2 movement = input->get_vector("md_left", "md_right", "md_forward", "md_back");
    Vector3 right = camera->get_basis().get_column(0);
    Vector3 back = camera->get_basis().get_column(2);
    right.y = 0;
    back.y = 0;
    const Vector3 motion = right.normalized() * movement.x + back.normalized() * movement.y;
    command.move = {motion.x, motion.z};
    const Vector3 forward = -back.normalized();
    command.aim = {forward.x, forward.z};
    command.fire = input->is_action_pressed("md_fire");
    command.grapple = input->is_action_just_pressed("md_grapple");
    command.chain_held = input->is_action_pressed("md_grapple");
    command.haul = input->is_action_pressed("md_haul");
    command.boost = input->is_action_pressed("md_boost");
    if (command.fire)
    {
        command.fire_target = reticle_target(true);
    }
    if (command.grapple)
    {
        command.wire_target = reticle_target(false, &command.empty_sight);
    }
    command.light = input->is_action_pressed("md_light");
    command.heavy = input->is_action_pressed("md_heavy");
    command.dodge = input->is_action_just_pressed("md_dodge");
    command.jump = input->is_action_just_pressed("md_jump");
    command.vent = input->is_action_just_pressed("md_vent");
    command.overdrive = input->is_action_just_pressed("md_overdrive");
    command.pickup = input->is_action_just_pressed("md_pickup");
    command.use_gear = input->is_action_just_pressed("md_use_gear");
    for (int i = 1; i <= 3; ++i)
    {
        if (input->is_action_just_pressed("md_upgrade_" + String::num_int64(i)))
            command.upgrade = i;
    }
    const int old_attack = simulation.attack.id;
    const int old_hits = simulation.hits;
    const auto old_mode = simulation.heat.mode;
    const float old_vent = simulation.vent_flash;
    const float old_remaining = simulation.heat.remaining;
    const float old_elapsed = simulation.elapsed;
    const bool was_boss_room = simulation.in_boss_room();
    simulation.tick(static_cast<float>(delta), command);
    if (animated_runner && command.fire && simulation.attack.id != 0 && simulation.attack.id != old_attack)
    {
        player_skin->call("fire_pulse");
    }
    if (simulation.in_boss_room() != was_boss_room)
    {
        refresh_room();
    }
    const bool vented = simulation.vent_flash > old_vent;
    const bool changed_mode = old_mode != simulation.heat.mode;
    const bool ending = old_mode == meltdown::HeatMode::Overdrive && old_remaining > 1 && simulation.heat.remaining <= 1;
    update_feedback(simulation.elapsed - old_elapsed);
    if (vented || changed_mode)
    {
        steam_left = 0.45f;
        steam_origin = vented ? simulation.vent_position : simulation.player;
        ignition = simulation.heat.mode == meltdown::HeatMode::Overdrive;
    }
    if (vented)
        heat_spent_left = 0.65f;
    if (!muted && old_attack != simulation.attack.id && simulation.attack.id != 0)
    {
        swing_audio->set_stream(swing_sound);
        swing_audio->play();
    }
    if (!muted && (old_hits != simulation.hits || changed_mode || vented || ending))
    {
        hit_audio->set_stream(vented ? vent_sound : changed_mode ?
            (simulation.heat.mode == meltdown::HeatMode::Overdrive ? heat_sound : cooling_sound) : ending ? warning_sound : hit_sound);
        hit_audio->play();
    }
    present();
}

void MeltdownArena::update_feedback(float delta)
{
    steam_left = std::max(0.0f, steam_left - delta);
    heat_spent_left = std::max(0.0f, heat_spent_left - delta);
    for (auto &trail : trails)
    {
        trail.life = std::max(0.0f, trail.life - delta);
        trail.mesh->set_visible(trail.life > 0);
        if (trail.life > 0)
        {
            Ref<StandardMaterial3D> surface = trail.mesh->get_material_override();
            surface->set_albedo(Color(1, 0.83, 0.4, 0.26f * trail.life / 0.3f));
        }
    }
    trail_clock += delta;
    const Vector3 position = world(simulation.player, simulation.player_height + 0.65f);
    if (simulation.heat.mode == meltdown::HeatMode::Overdrive && delta > 0 &&
        trail_clock >= 0.05f && position.distance_to(last_trail_position) >= 0.18f)
    {
        auto &trail = *std::min_element(trails.begin(), trails.end(),
            [](const Trail &a, const Trail &b)
            {
                return a.life < b.life;
            });
        trail.life = 0.3f;
        trail.mesh->set_position(position);
        trail.mesh->set_rotation(player->get_rotation());
        trail.mesh->show();
        last_trail_position = position;
        trail_clock = 0;
    }
}

void MeltdownArena::draw_ring(MeshInstance3D *target, meltdown::Vec position, float radius, float width, float fraction)
{
    target->set_position(world(position, 0.09f));
    const bool reusable = fraction == 1 && target != vent_ring;
    const auto key = std::make_pair(radius, width);
    if (reusable && full_ring_meshes.count(key))
    {
        target->set_mesh(full_ring_meshes.at(key));
        return;
    }
    PackedVector3Array vertices;
    const float inner = std::max(0.0f, radius - width);
    for (int i = 0; i < 64; ++i)
    {
        const float a = i * 2 * meltdown::pi * fraction / 64;
        const float b = (i + 1) * 2 * meltdown::pi * fraction / 64;
        const Vector3 u(std::sin(a), 0, std::cos(a));
        const Vector3 v(std::sin(b), 0, std::cos(b));
        vertices.push_back(u * inner);
        vertices.push_back(u * radius);
        vertices.push_back(v * radius);
        vertices.push_back(u * inner);
        vertices.push_back(v * radius);
        vertices.push_back(v * inner);
    }
    Array arrays;
    arrays.resize(Mesh::ARRAY_MAX);
    arrays[Mesh::ARRAY_VERTEX] = vertices;
    Ref<ArrayMesh> mesh;
    mesh.instantiate();
    mesh->add_surface_from_arrays(Mesh::PRIMITIVE_TRIANGLES, arrays);
    target->set_mesh(mesh);
    if (reusable)
    {
        full_ring_meshes[key] = mesh;
    }
}

void MeltdownArena::draw_sector(MeshInstance3D *target, meltdown::Vec position, meltdown::Vec direction, float radius, float angle)
{
    target->set_position(world(position, 0.06f));
    target->set_rotation(Vector3(0, std::atan2(direction.x, direction.z), 0));
    target->set_scale(Vector3(radius, 1, radius));
    if (sector_meshes.count(angle))
    {
        target->set_mesh(sector_meshes.at(angle));
        return;
    }
    PackedVector3Array vertices;
    const float half = angle * meltdown::pi / 360.0f;
    for (int i = 0; i < 32; ++i)
    {
        const float a = -half + 2 * half * i / 32;
        const float b = -half + 2 * half * (i + 1) / 32;
        vertices.push_back(Vector3());
        vertices.push_back(Vector3(std::sin(a), 0, std::cos(a)));
        vertices.push_back(Vector3(std::sin(b), 0, std::cos(b)));
    }
    Array arrays;
    arrays.resize(Mesh::ARRAY_MAX);
    arrays[Mesh::ARRAY_VERTEX] = vertices;
    Ref<ArrayMesh> mesh;
    mesh.instantiate();
    mesh->add_surface_from_arrays(Mesh::PRIMITIVE_TRIANGLES, arrays);
    sector_meshes[angle] = mesh;
    target->set_mesh(mesh);
}

void MeltdownArena::draw_barrage_volley(MeshInstance3D *target, const meltdown::Enemy &enemy)
{
    target->set_scale(Vector3(1, 1, 1));
    target->set_rotation(Vector3());
    PackedVector3Array vertices;
    const auto &pattern = simulation.current_barrage(enemy);
    const auto &step = pattern.steps[enemy.barrage_step];
    const auto start = step.origin(enemy.position, enemy.direction);
    const float edge = simulation.floor_half_size();
    for (const auto &shot : step.shots)
    {
        const auto bolt = meltdown::barrage_bolt(enemy, pattern, step, shot);
        auto point = bolt.position;
        auto velocity = bolt.velocity;
        float height = bolt.height;
        // Keep arc chords within six degrees. Straight tells need just one sweep.
        const int segments = std::max(1, static_cast<int>(std::ceil(std::abs(shot.turn_degrees_per_second) * pattern.bolt_lifetime / 6)));
        for (int i = 0; i < segments; ++i)
        {
            const auto movement = meltdown::advance_bolt(velocity, shot.turn_degrees_per_second, pattern.bolt_lifetime / segments);
            const auto dir = movement.normalized();
            float range = movement.length();
            if (std::abs(dir.x) > 0.001f)
            {
                range = std::min(range, (std::copysign(edge, dir.x) - point.x) / dir.x);
            }
            if (std::abs(dir.z) > 0.001f)
            {
                range = std::min(range, (std::copysign(edge, dir.z) - point.z) / dir.z);
            }
            const auto end = point + dir * range;
            const float rise = bolt.vertical_speed * (pattern.bolt_lifetime / segments) * (range / movement.length());
            const float hit = simulation.barrage_obstacle_fraction(point, end, height, height + rise, bolt.radius);
            const Vector3 from = world(point - start, height - bolt.height);
            const Vector3 tip = from + world(dir * range, rise) * std::min(1.0f, hit);
            const Vector3 side(-dir.z * bolt.radius, 0, dir.x * bolt.radius);
            for (const auto &vertex : {from - side, from + side, tip + side, from - side, tip + side, tip - side})
            {
                vertices.push_back(vertex);
            }
            if (hit <= 1 || range < movement.length())
            {
                break;
            }
            point = end;
            height += rise;
        }
    }
    Array arrays;
    arrays.resize(Mesh::ARRAY_MAX);
    arrays[Mesh::ARRAY_VERTEX] = vertices;
    Ref<ArrayMesh> mesh;
    mesh.instantiate();
    mesh->add_surface_from_arrays(Mesh::PRIMITIVE_TRIANGLES, arrays);
    target->set_mesh(mesh);
    target->set_position(world(start, enemy.barrage_muzzle_height));
}

void MeltdownArena::draw_charge(MeshInstance3D *target, const meltdown::Enemy &enemy)
{
    target->set_position(world(enemy.position, 0.06f));
    target->set_rotation(Vector3(0, std::atan2(enemy.direction.x, enemy.direction.z), 0));
    if (charge_mesh.is_valid())
    {
        target->set_mesh(charge_mesh);
        return;
    }
    PackedVector3Array outline;
    for (int i = 0; i <= 16; ++i)
    {
        const float angle = -meltdown::pi / 2 + i * meltdown::pi / 16;
        outline.push_back(Vector3(std::sin(angle) * 1.05f, 0, 6 + std::cos(angle) * 1.05f));
    }
    for (int i = 0; i <= 16; ++i)
    {
        const float angle = meltdown::pi / 2 + i * meltdown::pi / 16;
        outline.push_back(Vector3(std::sin(angle) * 1.05f, 0, std::cos(angle) * 1.05f));
    }
    PackedVector3Array vertices;
    for (int i = 0; i < outline.size(); ++i)
    {
        vertices.push_back(Vector3(0, 0, 3));
        vertices.push_back(outline[i]);
        vertices.push_back(outline[(i + 1) % outline.size()]);
    }
    Array arrays;
    arrays.resize(Mesh::ARRAY_MAX);
    arrays[Mesh::ARRAY_VERTEX] = vertices;
    Ref<ArrayMesh> mesh;
    mesh.instantiate();
    mesh->add_surface_from_arrays(Mesh::PRIMITIVE_TRIANGLES, arrays);
    charge_mesh = mesh;
    target->set_mesh(mesh);
}

void MeltdownArena::present()
{
    capture_mouse(!paused && !simulation.finished && !simulation.choosing_upgrade);
    present_dungeon();
    present_environment();
    present_player();
    present_gear();
    present_enemies();
    present_attacks();
    present_projectiles();
    present_fragments();
    present_hud();
}

void MeltdownArena::present_gear()
{
    using meltdown::GearKind;
    if (!held_cannon || !held_shield || !gear_hint)
    {
        return;
    }
    held_cannon->set_visible(simulation.gear == GearKind::Cannon && simulation.charges > 0);
    held_shield->set_visible(simulation.gear == GearKind::Shield && (simulation.charges > 0 || simulation.guard_time > 0));
    const bool guarding = simulation.guard_time > 0;
    held_shield->set_position(guarding ? Vector3(-0.35, 0.9, -0.55) : Vector3(-0.48, 0.7, 0));
    held_shield->set_scale(guarding ? Vector3(3.2, 1.45, 0.7) : Vector3(1, 1, 1));
    const auto *nearest = simulation.nearby_drop();
    for (auto it = drop_meshes.begin(); it != drop_meshes.end();)
    {
        const bool taken = std::none_of(simulation.drops.begin(), simulation.drops.end(),
            [&](const meltdown::GearDrop &drop)
            {
                return drop.id == it->first;
            });
        if (taken)
        {
            it->second->queue_free();
            it = drop_meshes.erase(it);
        }
        else
        {
            ++it;
        }
    }
    for (const auto &drop : simulation.drops)
    {
        auto *&mesh = drop_meshes[drop.id];
        if (!mesh)
        {
            mesh = memnew(MeshInstance3D);
            mesh->set_mesh((drop.kind == GearKind::Cannon ? held_cannon : held_shield)->get_mesh());
            add_child(mesh);
        }
        mesh->set_position(world(drop.position, 0.48f + 0.08f * std::sin(simulation.elapsed * 3)));
        mesh->set_rotation(Vector3(0, simulation.elapsed, 0));
        mesh->set_material_override(&drop == nearest ? white : Ref<StandardMaterial3D>());
    }
    String text = "GEAR  EMPTY  /  [F] PICK UP";
    if (simulation.gear != GearKind::None)
    {
        const bool cannon = simulation.gear == GearKind::Cannon;
        text = String(cannon ? "CANNON" : "SHIELD") + "  Lv." +
            String::num_int64(cannon ? simulation.cannon_rank : simulation.shield_rank) +
            "  x" + String::num_int64(simulation.charges);
        if (guarding)
        {
            text += "  GUARDING";
        }
        else if (simulation.charges > 0)
        {
            text += cannon ? "  [G] FIRE" : "  [G] GUARD";
        }
    }
    if (nearest && !simulation.finished && !simulation.choosing_upgrade)
    {
        text += simulation.gear == GearKind::None ? "\n[F] TAKE " : "\n[F] REPLACE WITH ";
        text += nearest->kind == GearKind::Cannon ? "CANNON" : "SHIELD";
        const int rank = nearest->kind == GearKind::Cannon ? simulation.cannon_rank : simulation.shield_rank;
        text += rank == 0 ? "  Lv.1" : "  Lv.2";
    }
    gear_hint->set_text(text);
}

void MeltdownArena::present_player()
{
    player->set_position(world(simulation.player, simulation.player_height));
    update_camera();
    if (aim_marker)
    {
        std::array<float, 3> anchor;
        const auto hit = simulation.trace_wire(reticle_target(false), anchor);
        aim_marker->set_modulate(hit.fraction <= 1 ? Color(0.35f, 1, 0.92f) : Color(1, 1, 1));
        aim_marker->set_visible(mouse_captured);
    }
    const auto facing = simulation.attack.pending ? simulation.attack.direction :
        simulation.slash.life > 0 ? simulation.slash.direction : simulation.aim;
    player->set_rotation(Vector3(0, std::atan2(-facing.x, -facing.z), 0));
    Vector3 end;
    if (hauled_block)
    {
        hauled_block->set_visible(simulation.hauling);
    }
    if (simulation.hauling)
    {
        const auto &a = simulation.haul_from;
        const auto &b = simulation.haul_to;
        const Vector3 origin(a.x + 0.5f, a.y + 0.5f, a.z + 0.5f);
        const Vector3 above(b.x + 0.5f, a.y + 0.5f, b.z + 0.5f);
        const float travel = simulation.haul_distance * simulation.haul_progress;
        end = origin.move_toward(above, travel);
        end.y -= std::max(0.0f, travel - origin.distance_to(above));
        if (hauled_block)
        {
            hauled_block->set_position(end);
        }
    }
    else
    {
        const auto &anchor = simulation.wire_anchor;
        end = Vector3(anchor[0], anchor[1], anchor[2]);
    }
    int link_count = 0;
    const bool taut = simulation.pulling || simulation.hauling;
    wire->set_visible(taut);
    if (taut)
    {
        const Vector3 start = world(simulation.player, simulation.player_height + meltdown::muzzle_height);
        const Vector3 toward = start.direction_to(end);
        const float length = std::max(0.001f, start.distance_to(end));
        wire->set_position((start + end) * 0.5f);
        if (toward.length_squared() > 0)
        {
            wire->look_at(end, std::abs(toward.y) > 0.99f ? Vector3(1, 0, 0) : Vector3(0, 1, 0));
        }
        wire->set_scale(Vector3(1, 1, length));
        link_count = std::clamp(int(std::ceil(length / 0.24f)), 1, int(chain_links.size()));
        for (int i = 0; i < link_count && chain_links[i]; ++i)
        {
            const float t = (i + 0.5f) / link_count;
            const float sag = std::min(0.23f, length * 0.025f) * 4 * t * (1 - t);
            chain_links[i]->set_position(start.lerp(end, t) - Vector3(0, sag, 0));
            chain_links[i]->set_basis(wire->get_basis().orthonormalized() * Basis(Vector3(0, 0, 1), i % 2 ? 1.25f : 0.18f));
            chain_links[i]->set_scale(Vector3(0.67f, 1, length / link_count / 0.24f));
            chain_links[i]->show();
        }
    }
    for (int i = link_count; i < int(chain_links.size()) && chain_links[i]; ++i)
    {
        chain_links[i]->hide();
    }
    if (censer_flame)
    {
        const float intensity = simulation.boosting ? 2.7f : simulation.censer_cooling > 0 ? 0.18f : 0.8f;
        censer_flame->set_scale(Vector3(1, intensity * (1 + 0.12f * std::sin(simulation.elapsed * 23)), 1));
    }
    if (weapon_pivot)
    {
        weapon_pivot->set_rotation(Vector3(0, simulation.attack.pending ? -0.9f :
            simulation.slash.life > 0 ? (0.5f - simulation.slash.life / 0.14f) * 2.2f : 0, 0));
    }
    const Color current_color = heat_color(simulation.heat.tier());
    player_material->set_albedo(current_color);
    const bool overdrive = simulation.heat.mode == meltdown::HeatMode::Overdrive;
    const bool cooling = simulation.heat.mode == meltdown::HeatMode::Cooling;
    player_material->set_emission(current_color);
    player_material->set_emission_energy_multiplier(overdrive ? 1.6f : 0.05f);
    if (weapon)
    {
        weapon->set_scale(weapon_scale * (overdrive ? 1.4f : 1.0f));
    }
    heat_core->set_visible(overdrive);
    const float core_pulse = 1 + 0.15f * std::sin(simulation.elapsed * 12);
    heat_core->set_scale(animated_runner ? Vector3(0.41, 0.12f * core_pulse, 0.45) : Vector3(1, core_pulse, 1));
    heat_ring->set_visible(overdrive || cooling);
    heat_ring_background->set_visible(overdrive || cooling);
    if (overdrive || cooling)
    {
        const auto &heat = simulation.heat;
        const float duration = overdrive ? heat.overdrive_duration : heat.cooling_duration;
        const float pulse = overdrive && heat.remaining < 1 ? 0.6f + 0.4f * std::abs(std::sin(heat.remaining * 14)) : 1;
        heat_ring_material->set_albedo(overdrive ? Color(1, 0.82, 0.3) * pulse : Color(0.35, 0.8, 1));
        draw_ring(heat_ring_background, simulation.player, 1.08f, 0.16f, 1);
        draw_ring(heat_ring, simulation.player, 1.08f, 0.16f, std::clamp(heat.remaining / duration, 0.0f, 1.0f));
        heat_ring->set_position(world(simulation.player, 0.10f));
    }
    for (int i = 0; i < static_cast<int>(steam_meshes.size()); ++i)
    {
        auto *steam = steam_meshes[i];
        steam->set_visible(steam_left > 0);
        if (steam_left > 0)
        {
            const float progress = 1 - steam_left / 0.45f;
            const float angle = i * meltdown::pi / 4;
            const float radius = 0.65f + progress * (ignition ? 0.2f : 1.2f);
            steam->set_position(world(steam_origin + meltdown::Vec{std::sin(angle), std::cos(angle)} * radius,
                0.5f + progress * 1.6f));
            steam->set_scale(Vector3(1 + progress, ignition ? 3 : 1 + progress * 2, 1 + progress));
        }
    }
    steam_material->set_albedo(ignition ? Color(1, 0.85, 0.45, steam_left) : Color(0.65, 0.95, 1, steam_left));
    const bool hurt = simulation.hurt_left > 0 && static_cast<int>(simulation.hurt_left * 30) % 2;
    if (animated_runner)
    {
        player_skin->call("pose_runner", simulation.elapsed, simulation.dash_left > 0, taut,
            simulation.boosting, simulation.censer_cooling > 0, simulation.attack.pending,
            simulation.slash.life, current_color, overdrive, hurt, orbit_pitch);
    }
    if (player_body)
    {
        player_body->set_material_override(hurt || simulation.dash_left > 0 ? white : player_material);
    }
}

void MeltdownArena::set_actor_visual(int slot, const Ref<PackedScene> &scene)
{
    ERR_FAIL_INDEX(slot, static_cast<int>(actor_scenes.size()));
    actor_scenes[slot] = scene;
}

Ref<PackedScene> MeltdownArena::get_actor_visual(int slot) const
{
    ERR_FAIL_INDEX_V(slot, static_cast<int>(actor_scenes.size()), Ref<PackedScene>());
    return actor_scenes[slot];
}

Node3D *MeltdownArena::create_actor_skin(int slot, Node3D *parent)
{
    auto *skin = instantiate_visual(active_actor_scenes[slot], parent);
    if (!skin)
    {
        if (active_actor_scenes[slot].is_valid())
        {
            WARN_PRINT("Actor visual needs a Node3D root; using the fallback body.");
        }
        skin = memnew(Node3D);
        parent->add_child(skin);
        auto *body = box(skin, Vector3(0, 0.6f, 0), Vector3(0.65f, 1.1f, 0.65f),
            slot == player_slot ? player_material : orange);
        body->set_name("FeedbackMesh");
    }
    skin->set_name("VisualRoot");
    return skin;
}

void MeltdownArena::create_player_skin()
{
    if (player_skin)
    {
        player->remove_child(player_skin);
        player_skin->queue_free();
    }
    player_skin = create_actor_skin(player_slot, player);
    animated_runner = player_skin->has_method("pose_runner") && player_skin->has_method("fire_pulse");
    auto *profile = Object::cast_to<MeshInstance3D>(player_skin->get_node_or_null("Rig/TrailProfile"));
    for (auto &trail : trails)
    {
        trail.mesh->set_mesh(profile ? profile->get_mesh() : default_trail);
    }
    heat_core->set_position(Vector3(0, animated_runner ? 1.78f : 1.3f, 0));
    heat_core->set_rotation(Vector3(0, 0, animated_runner ? Math::TAU / 8 : 0));
    player_body = Object::cast_to<MeshInstance3D>(player_skin->get_node_or_null("FeedbackMesh"));
    if (!player_body && !animated_runner)
    {
        // Plain imported models keep their materials; a small indicator carries heat and hit flashes.
        player_body = box(player_skin, Vector3(0, 1.45f, 0), Vector3(0.24f, 0.12f, 0.24f), player_material);
    }
    weapon_pivot = Object::cast_to<Node3D>(player_skin->get_node_or_null("WeaponPivot"));
    censer_flame = Object::cast_to<MeshInstance3D>(player_skin->get_node_or_null("Censer/Flame"));
    weapon = Object::cast_to<Node3D>(player_skin->get_node_or_null("WeaponPivot/Weapon"));
    if (weapon)
    {
        weapon_scale = weapon->get_scale();
    }
}

void MeltdownArena::present_enemies()
{
    for (auto it = enemy_visuals.begin(); it != enemy_visuals.end();)
    {
        const bool alive = std::any_of(simulation.enemies.begin(), simulation.enemies.end(),
            [&](const meltdown::Enemy &enemy)
            {
                return enemy.id == it->first;
            });
        auto &visual = it->second;
        if (!alive && simulation.won && visual.animated_warden && visual.animated_warden->has_method("play_defeat"))
        {
            // Retain the visual until restart. It no longer has a simulation entity.
            if (!visual.defeated)
            {
                visual.warning->hide();
                visual.animated_warden->call("play_defeat");
                visual.defeated = true;
            }
            ++it;
        }
        else if (!alive)
        {
            it->second.root->queue_free();
            it->second.warning->queue_free();
            it = enemy_visuals.erase(it);
        }
        else
        {
            ++it;
        }
    }
    for (const auto &enemy : simulation.enemies)
    {
        auto &visual = enemy_visuals[enemy.id];
        if (!visual.root)
        {
            visual.root = memnew(Node3D);
            add_child(visual.root);
            auto *skin = create_actor_skin(enemy.kind == meltdown::warden_kind ? warden_slot : enemy.kind, visual.root);
            visual.body = Object::cast_to<MeshInstance3D>(skin->get_node_or_null("FeedbackMesh"));
            if (visual.body)
            {
                visual.rest_material = visual.body->get_material_override();
            }
            if (enemy.kind == 4)
            {
                for (int i = 0; i < 8; ++i)
                {
                    visual.armor[i] = Object::cast_to<Node3D>(skin->get_node_or_null("Armor" + String::num_int64(i)));
                }
            }
            visual.health = box(visual.root, Vector3(0, enemy.kind == meltdown::warden_kind ? 3.1f : enemy.kind == 1 ? 1.35f : 1.6f, 0),
                Vector3(0.85f, 0.07f, 0.08f), cyan);
            visual.warning = memnew(MeshInstance3D);
            if (enemy.kind == meltdown::warden_kind)
            {
                visual.warning->set_name("WardenTelegraph");
                boss_title = skin->get_meta("boss_title", "DOKKAEBI / KILN WARDEN");
                if (skin->has_method("pose_warden"))
                {
                    visual.animated_warden = skin;
                    if (boss_status)
                        visual.health->hide();
                }
            }
            add_child(visual.warning);
            visual.warning->set_material_override(warning_material);
        }
        visual.root->set_visible(enemy.hp > 0);
        visual.root->set_position(world(enemy.position));
        if (enemy.kind == meltdown::warden_kind && enemy.warning && enemy.slam)
        {
            const float lift = 1.0f - enemy.timer / meltdown::warden_slam_windup;
            visual.root->set_position(world(enemy.position, 0.65f * lift));
        }
        const auto facing = visual.animated_warden && !enemy.warning ?
            (simulation.player - enemy.position).normalized() : enemy.direction;
        visual.root->set_rotation(Vector3(0, std::atan2(-facing.x, -facing.z), 0));
        const float hp_ratio = enemy.hp / enemy.max_hp;
        if (visual.animated_warden)
        {
            const bool slam = enemy.warning && enemy.slam;
            const float lift = slam ? 1.0f - enemy.timer / meltdown::warden_slam_windup : 0.0f;
            visual.animated_warden->call("pose_warden", simulation.elapsed, enemy.warning, slam,
                lift, enemy.barrage_step, enemy.flash, hp_ratio, enemy.barrage_muzzle_height);
        }
        visual.health->set_scale(Vector3(std::max(0.001f, hp_ratio), 1, 1));
        const Ref<StandardMaterial3D> flash = enemy.flash > 0 ? white : enemy.warning ? pink : Ref<StandardMaterial3D>();
        if (visual.body)
        {
            visual.body->set_material_override(flash.is_valid() ? Ref<Material>(flash) : visual.rest_material);
        }
        else
        {
            visual.health->set_material_override(flash.is_valid() ? flash : cyan);
        }
        if (enemy.kind == 4)
        {
            for (int i = 0; i < 8; ++i)
            {
                if (visual.armor[i])
                {
                    visual.armor[i]->set_visible(hp_ratio > i / 8.0f);
                }
            }
        }
        visual.warning->set_visible(enemy.warning && enemy.hp > 0);
        if (enemy.warning && enemy.kind == 4)
        {
            draw_charge(visual.warning, enemy);
        }
        else if (enemy.warning && enemy.kind == meltdown::warden_kind)
        {
            if (enemy.slam)
            {
                draw_sector(visual.warning, enemy.position, enemy.direction, meltdown::warden_slam_radius, 360);
            }
            else
            {
                draw_barrage_volley(visual.warning, enemy);
            }
        }
        else if (enemy.warning && (enemy.kind == 2 || enemy.kind == 3))
        {
            draw_barrage_volley(visual.warning, enemy);
        }
        else if (enemy.warning)
        {
            draw_sector(visual.warning, enemy.position, enemy.direction, enemy.kind == 1 ? 1.6f : enemy.kind == 3 ? 6.0f : 1.4f,
                enemy.kind == 1 ? 110.0f : enemy.kind == 3 ? 42.0f : 360.0f);
        }
    }
}

void MeltdownArena::present_attacks()
{
    const Color current_color = heat_color(simulation.heat.tier());
    attack_mesh->set_visible(simulation.attack.pending || simulation.slash.life > 0);
    if (simulation.attack.pending)
    {
        draw_sector(attack_mesh, simulation.player, simulation.attack.direction, simulation.attack.radius, simulation.attack.angle);
        slash_material->set_albedo(Color(1, 0.63, 0.27, 0.18f));
    }
    else if (simulation.slash.life > 0)
    {
        const auto &slash = simulation.slash;
        draw_sector(attack_mesh, slash.position, slash.direction, slash.radius, slash.angle);
        slash_material->set_albedo(Color(current_color.r, current_color.g, current_color.b, 0.38f));
    }
    vent_mesh->set_visible(simulation.vent_flash > meltdown::vent_effect_duration - 0.08f);
    vent_ring->set_visible(simulation.vent_flash > 0);
    if (simulation.vent_flash > 0)
    {
        const float progress = 1 - simulation.vent_flash / meltdown::vent_effect_duration;
        draw_sector(vent_mesh, simulation.vent_position, {0, -1}, meltdown::vent_radius, 360);
        draw_ring(vent_ring, simulation.vent_position, meltdown::vent_radius * (0.2f + 0.8f * progress), 0.18f, 1);
        vent_ring_material->set_albedo(Color(0.65, 1, 1, 1 - progress));
    }
}

void MeltdownArena::present_projectiles()
{
    for (auto it = projectile_meshes.begin(); it != projectile_meshes.end();)
    {
        if (std::none_of(simulation.projectiles.begin(), simulation.projectiles.end(),
            [&](const meltdown::Projectile &p)
            {
                return p.id == it->first;
            }))
        {
            it->second->queue_free();
            it = projectile_meshes.erase(it);
        }
        else
            ++it;
    }
    for (const auto &projectile : simulation.projectiles)
    {
        if (!projectile_meshes.count(projectile.id))
        {
            const Vector3 size = projectile.gun_round ? Vector3(0.14f, 0.14f, 0.48f) :
                Vector3(projectile.radius * 2, projectile.record ? 0.22f : projectile.radius * 2, projectile.radius * 2);
            projectile_meshes[projectile.id] = box(this, {}, size, projectile.gun_round ? cyan : projectile.record ? white : pink);
            if (!projectile.record && spirit_bolt)
            {
                auto *orb = projectile_meshes[projectile.id];
                orb->set_mesh(spirit_bolt->get_mesh());
                orb->set_material_override(Ref<Material>());
                orb->set_scale(Vector3(1, 1, 1) * (2 * projectile.radius));
                orb->set_instance_shader_parameter("frost", float(projectile.id % 2));
            }
        }
        auto *mesh = projectile_meshes[projectile.id];
        mesh->set_position(world(projectile.position, projectile.height));
        if ((projectile.gun_round || !projectile.record) && projectile.velocity.length() > 0.001f)
        {
            mesh->look_at(mesh->get_global_position() + world(projectile.velocity, projectile.vertical_speed));
        }
        else
        {
            mesh->set_rotation(Vector3(0, simulation.elapsed * 5, 0));
        }
    }
}

void MeltdownArena::present_fragments()
{
    for (auto it = fragment_meshes.begin(); it != fragment_meshes.end();)
    {
        if (std::none_of(simulation.fragments.begin(), simulation.fragments.end(),
            [&](const meltdown::Fragment &f)
            {
                return f.id == it->first;
            }))
        {
            it->second->queue_free();
            it = fragment_meshes.erase(it);
        }
        else
            ++it;
    }
    for (const auto &fragment : simulation.fragments)
    {
        if (!fragment_meshes.count(fragment.id))
            fragment_meshes[fragment.id] = box(this, {}, Vector3(0.12, 0.12, 0.12), gold);
        auto *mesh = fragment_meshes[fragment.id];
        mesh->set_position(world(fragment.position, 0.2f + std::sin(fragment.life / 0.45f * meltdown::pi) * 0.6f));
        mesh->set_rotation(Vector3(fragment.life * 9, fragment.life * 15, 0));
    }
}

void MeltdownArena::present_hud()
{
    if (censer_status)
    {
        String fuel = simulation.censer_cooling > 0 ? "COOLING " + String::num(simulation.censer_cooling, 1) + "s" :
            String::num(simulation.censer_heat, 0) + "%";
        censer_status->set_text("CENSER  " + fuel + "    C  AIR BOOST\n" +
            (test_collision_boxes.is_empty() ? "CTRL + RMB  HAUL STONE    AIR RMB  RUNE LEAP" : "AIR RMB  RUNE LEAP    R  RESET CATHEDRAL"));
    }
    if (boss_status)
    {
        const bool active = simulation.in_boss_room() && !simulation.enemies.empty() && !simulation.finished;
        boss_status->set_visible(active);
        if (active)
        {
            const auto &warden = simulation.enemies.front();
            String caption = boss_title + "    " + String::num(warden.hp, 0) + " / " + String::num(warden.max_hp, 0);
            if (warden.warning && warden.slam)
            {
                caption += "\nGROUND SLAM   /   JUMP";
            }
            else if (warden.barrage_index >= 0)
            {
                caption += "\n" + String::num_int64(warden.barrage_index + 1) + "/" +
                    String::num_int64(simulation.barrage_count()) + "   " +
                    String::utf8(simulation.current_barrage(warden).name.c_str());
            }
            else
            {
                caption += "\n" + String::num_int64(simulation.barrage_count()) + " PATTERNS";
            }
            if (warden.warning)
            {
                caption += "   " + String::num(warden.timer, 1) + "s";
            }
            boss_status->set_text(caption);
            if (boss_status->has_method("set_vitality"))
            {
                boss_status->call("set_vitality", warden.hp / warden.max_hp, warden.warning);
            }
        }
    }
    const bool overdrive = simulation.heat.mode == meltdown::HeatMode::Overdrive;
    const bool cooling = simulation.heat.mode == meltdown::HeatMode::Cooling;
    const auto &heat = simulation.heat;
    const char *tiers[] = {"NORMAL", "HEATING", "BURNING", "CRITICAL", "OVERDRIVE"};
    const String state = heat.mode == meltdown::HeatMode::Cooling ? "COOLING" : tiers[heat.tier()];
    const String timer = heat.mode != meltdown::HeatMode::Normal ? "  " + String::num(heat.remaining, 1) + "s" : "";
    status->set_text(String("MELTDOWN / ") + (practice ? "TRAINING" : "COMBAT PROTOTYPE") +
        "\nHP " + String::num(simulation.hp, 0) + "     HEAT " + String::num(heat.value, 0) + "  /  " + state + timer +
        "\nWAVE " + String::num_int64(simulation.wave) + "/5   KILLS " + String::num_int64(simulation.kills) + "   BREAKS " + String::num_int64(simulation.broken_bullets) +
        "   DODGE " + String::num(simulation.dash_cooldown, 1) + "   TIME " + String::num(simulation.elapsed, 0) + "s");
    message->set_text(String("WASD  MOVE   LMB  FIRE   RMB  GRAPPLE   Z / X  MELEE   SHIFT  DASH   SPACE  JUMP\nQ  VENT (40)   E  OVERDRIVE (80)   F1  TRAINING   ESC  PAUSE   M  SOUND ") + (muted ? "OFF" : "ON") +
        (start_at_boss && simulation.in_boss_room() ? "   1-9/0  SELECT    [ / ]  PREV/NEXT" : ""));
    if (skills)
    {
        const String q = heat_spent_left > 0 ? "VENT!  -40 HEAT" : overdrive || cooling ? "LOCKED" :
            simulation.attack.pending ? "WAIT FOR STRIKE" : heat.value >= 40 ? "READY / COST 40" : "NEED 40 HEAT";
        const String e = overdrive ? "ACTIVE  " + String::num(heat.remaining, 1) + "s" : cooling ?
            "COOLING  " + String::num(heat.remaining, 1) + "s" : heat.value >= 80 ?
            "READY / " + String::num(heat.overdrive_duration, 0) + "s BOOST" : "NEED 80 HEAT";
        skills->set_text("[Q]  " + q + "\n[E]  " + e);
    }
    if (enemy_direction)
    {
        float nearest = 1e9f;
        String hint;
        const Vector2 size = get_viewport()->get_visible_rect().size;
        for (const auto &enemy : simulation.enemies)
        {
            if (enemy.hp <= 0)
                continue;
            const Vector3 target = world(enemy.position);
            const bool behind = camera->is_position_behind(target);
            const Vector2 screen = behind ? Vector2() : camera->unproject_position(target);
            const float distance = (enemy.position - simulation.player).length();
            if (distance < nearest && (behind || screen.x < 0 || screen.x > size.x || screen.y < 0 || screen.y > size.y))
            {
                const Vector2 direction = behind ? Vector2(0, 1) : screen - size * 0.5f;
                hint = std::abs(direction.x) > std::abs(direction.y) ? (direction.x > 0 ? "RIGHT" : "LEFT") :
                    (direction.y > 0 ? "BELOW" : "ABOVE");
                hint = "OFFSCREEN ENEMY  " + hint + "\n" + String::num(distance, 0) + "m";
                nearest = distance;
            }
        }
        enemy_direction->set_text(simulation.finished ? "" : hint);
    }
    if (heat_bar)
        heat_bar->set("value", heat.value);
    if (hp_bar)
        hp_bar->set("value", simulation.hp);
    if (center_message)
    {
        String text;
        if (simulation.finished)
            text = String(simulation.won ? "ARENA CLEARED" : "CORE OFFLINE") + "\nR  RESTART";
        else if (paused)
            text = "PAUSED\nESC  RESUME";
        else if (simulation.choosing_upgrade)
            text = "WAVE CLEARED / CHOOSE ONE (+20 HP)\n1  RANGE +15% (" + String::num_int64(simulation.range_upgrades) +
                "/3)   2  COOLING -0.5s (" + String::num_int64(simulation.cooling_upgrades) +
                "/4)\n3  OVERDRIVE +1s (" + String::num_int64(simulation.overdrive_upgrades) + "/3)";
        else if (heat.mode == meltdown::HeatMode::Cooling)
            text = "COOLING  /  KEEP MOVING";
        else if (heat.tier() == 4)
            text = "OVERDRIVE";
        else if (heat.tier() == 3)
            text = "CRITICAL  /  E OVERDRIVE OR Q VENT\n100 HEAT FORCES COOLING";
        center_message->set_text(text);
    }
}

Dictionary MeltdownArena::get_snapshot() const
{
    Dictionary result;
    result["player"] = world(simulation.player, simulation.player_height);
    result["grappling"] = simulation.pulling;
    result["static_box_count"] = static_cast<int>(simulation.dungeon.static_boxes.size());
    result["wire_target"] = Vector3(simulation.wire_anchor[0], simulation.wire_anchor[1], simulation.wire_anchor[2]);
    result["air_anchor"] = simulation.air_anchor;
    result["hauling"] = simulation.hauling;
    result["boosting"] = simulation.boosting;
    result["censer_heat"] = simulation.censer_heat;
    result["censer_cooling"] = simulation.censer_cooling;
    result["hp"] = simulation.hp;
    result["hits"] = simulation.hits;
    result["dash_left"] = simulation.dash_left;
    result["enemy_count"] = static_cast<int>(simulation.enemies.size());
    result["heat"] = simulation.heat.value;
    result["heat_mode"] = static_cast<int>(simulation.heat.mode);
    result["kills"] = simulation.kills;
    result["gear"] = static_cast<int>(simulation.gear);
    result["gear_charges"] = simulation.charges;
    result["cannon_rank"] = simulation.cannon_rank;
    result["shield_rank"] = simulation.shield_rank;
    result["guard_time"] = simulation.guard_time;
    result["gear_drops"] = static_cast<int>(simulation.drops.size());
    result["projectiles"] = static_cast<int>(simulation.projectiles.size());
    if (simulation.in_boss_room())
    {
        Dictionary bolts;
        Dictionary positions;
        Dictionary radii;
        for (const auto &shot : simulation.projectiles)
        {
            if (!shot.record)
            {
                bolts[shot.id] = world(shot.velocity, shot.vertical_speed);
                positions[shot.id] = world(shot.position, shot.height);
                radii[shot.id] = shot.radius;
            }
        }
        result["boss_bolt_radii"] = radii;
        result["boss_bolts"] = bolts;
        result["boss_bolt_positions"] = positions;
    }
    result["fragments"] = static_cast<int>(simulation.fragments.size());
    result["finished"] = simulation.finished;
    result["won"] = simulation.won;
    result["training"] = practice;
    result["wave"] = simulation.wave;
    result["choosing_upgrade"] = simulation.choosing_upgrade;
    result["elapsed"] = simulation.elapsed;
    result["paused"] = paused;
    result["vent_flash"] = simulation.vent_flash;
    result["heat_remaining"] = simulation.heat.remaining;
    Array enemies;
    for (const auto &enemy : simulation.enemies)
    {
        Dictionary entry;
        entry["position"] = world(enemy.position);
        entry["hp"] = enemy.hp;
        entry["kind"] = enemy.kind;
        entry["warning"] = enemy.warning;
        enemies.push_back(entry);
    }
    result["enemies"] = enemies;
    Array objects;
    for (const auto &object : simulation.environment)
    {
        Dictionary entry;
        entry["id"] = object.id;
        entry["wall"] = object.kind == meltdown::EnvironmentKind::Wall;
        entry["pillar"] = object.kind == meltdown::EnvironmentKind::Pillar;
        entry["position"] = world(object.position);
        entry["direction"] = world(object.direction);
        entry["half_size"] = world(object.half_size);
        entry["hp"] = object.hp;
        entry["state"] = static_cast<int>(object.state);
        entry["remaining"] = object.remaining;
        entry["radius"] = object.radius;
        entry["angle"] = object.angle;
        entry["blocking"] = object.blocking();
        objects.push_back(entry);
    }
    result["environment"] = objects;
    Array blocks;
    for (const auto &block : simulation.falling_blocks)
    {
        Dictionary entry;
        entry["id"] = block.id;
        entry["owner_id"] = block.owner_id;
        entry["layer"] = block.layer;
        entry["position"] = world(block.position, block.height);
        entry["landing"] = world(block.landing, block.landing_height);
        entry["falling"] = block.falling;
        entry["settled"] = block.settled;
        entry["yaw"] = block.yaw;
        entry["radius"] = meltdown::block_radius;
        entry["half_height"] = meltdown::block_half_height;
        blocks.push_back(entry);
    }
    result["blocks"] = blocks;
    Array cells;
    for (const auto p : simulation.dungeon.occupied({-24, 0, -24}, {23, 7, 23}))
    {
        const auto cell = simulation.dungeon.get(p);
        Dictionary entry;
        entry["cell"] = Vector3i(p.x, p.y, p.z);
        entry["hp"] = cell.hp;
        entry["warning"] = cell.warning;
        entry["kind"] = static_cast<int>(cell.kind);
        cells.push_back(entry);
    }
    result["voxel_cells"] = cells;
    result["voxel_size"] = meltdown::voxel_size;
    result["chunk_size"] = meltdown::dungeon_chunk_size;
    result["chunk_count"] = static_cast<int>(simulation.dungeon.chunks.size());
    return result;
}

Node3D *MeltdownArena::instantiate_visual(const Ref<PackedScene> &scene, Node3D *parent)
{
    Node *instance = scene.is_valid() ? scene->instantiate() : nullptr;
    auto *visual = Object::cast_to<Node3D>(instance);
    if (visual)
        (parent ? parent : this)->add_child(visual);
    else if (instance)
        memdelete(instance);
    return visual;
}

void MeltdownArena::present_environment()
{
    String hint;
    float nearest = 4;
    for (const auto &object : simulation.environment)
    {
        using State = meltdown::EnvironmentState;
        const bool is_pillar = object.kind == meltdown::EnvironmentKind::Pillar;
        const bool is_wall = object.kind == meltdown::EnvironmentKind::Wall;
        auto &visual = environment_visuals[object.id];
        if (!visual.body)
        {
            const Ref<PackedScene> scene = is_pillar ? Ref<PackedScene>() : is_wall ? wall_visual : pipe_visual;
            visual.body = instantiate_visual(scene);
            if (!visual.body)
            {
                visual.body = memnew(Node3D);
                add_child(visual.body);
                box(visual.body, Vector3(0, is_pillar ? 0.06 : 0.7, 0), is_pillar ? Vector3(1.2, 0.12, 1.2) :
                    is_wall ? Vector3(3, 1.4, 0.7) : Vector3(0.8, 1.3, 0.8), gold);
            }
            visual.body->set_name("Environment" + String::num_int64(object.id));
            visual.danger = memnew(MeshInstance3D);
            visual.danger->set_name("EnvironmentDanger" + String::num_int64(object.id));
            add_child(visual.danger);
            visual.health = box(this, {}, Vector3(is_wall ? 2.6 : 0.9, 0.07, 0.09), cyan);
            visual.direction = memnew(MeshInstance3D);
            add_child(visual.direction);
            visual.direction->set_material_override(material(Color(1, 0.72, 0.25), true));
        }
        const bool warning = object.state == State::Warning;
        const bool active = object.state == State::Active;
        const bool spent = object.state == State::Spent;
        if (!muted && visual.state != object.state && (warning || active))
        {
            const Ref<AudioStream> sound = warning ? environment_warning_sound : environment_burst_sound;
            hit_audio->set_stream(sound.is_valid() ? sound : Ref<AudioStream>(warning ? warning_sound : vent_sound));
            hit_audio->play();
        }
        visual.state = object.state;
        visual.body->set_position(world(object.position));
        visual.body->set_rotation(Vector3(0, std::atan2(-object.direction.x, -object.direction.z), 0));
        if (visual.body->has_method("set_environment_state"))
            visual.body->call("set_environment_state", static_cast<int>(object.state), object.hp / object.max_hp, object.remaining);
        else
            visual.body->set_visible(!active && !spent);
        visual.health->set_position(world(object.position, is_pillar ? 5.35f : 1.7f));
        visual.health->set_scale(Vector3(std::max(0.001f, object.hp / object.max_hp), 1, 1));
        visual.health->set_visible(object.hp > 0);
        visual.direction->set_visible(!spent && !active);
        draw_sector(visual.direction, object.position + object.direction * (is_wall ? 0.6f : 0.5f), object.direction, 0.65f, 48);
        visual.danger->set_visible(!is_pillar && (warning || active));
        if (!is_pillar && (warning || active))
        {
            visual.danger->set_material_override(active ? environment_active_material : warning_material);
            draw_sector(visual.danger, object.position, object.direction, object.radius, object.angle);
            visual.danger->set_position(world(object.position, 0.045f));
        }
        const float distance = (object.position - simulation.player).length();
        if (distance < nearest && !spent)
        {
            nearest = distance;
            hint = String(is_pillar ? "PILLAR" : is_wall ? "WALL" : "PRESSURE PIPE") + "  " +
                (warning ? "COLLAPSING / " + String::num(object.remaining, 1) + "s" : active ? "FALLING!" :
                "HP " + String::num(object.hp, 0) + " / ATTACK TO BREAK") +
                (is_pillar ? "\nFALLING BLOCKS HURT BOTH SIDES" : "\nGOLD ARROW: BURST / HURTS BOTH SIDES");
        }
    }
    if (environment_hint)
    {
        if (!simulation.collapses.empty())
            hint = "WALL COLLAPSING! / MOVE AWAY\nFALLING BLOCKS HURT BOTH SIDES";
        else if (hint.is_empty())
            hint = simulation.in_boss_room() ? "KILN CHAMBER\nSTONE COVER BLOCKS VOLLEYS" :
                "1m BLOCKS / ATTACK STONE WALLS\nBREAK SUPPORTS TO DROP BLOCKS";
        environment_hint->set_text(simulation.finished || simulation.choosing_upgrade ? "" : hint);
    }
    present_blocks();
}

void MeltdownArena::present_blocks()
{
    for (const auto &block : simulation.falling_blocks)
    {
        const auto owner = std::find_if(simulation.environment.begin(), simulation.environment.end(),
            [&](const meltdown::EnvironmentObject &object)
            {
                return object.id == block.owner_id;
            });
        if (owner == simulation.environment.end() && block.owner_id != 0)
            continue;
        auto &visual = block_visuals[block.id];
        if (!visual.body)
        {
            visual.body = instantiate_visual(pillar_block_visual);
            if (!visual.body)
            {
                visual.body = box(this, {}, Vector3(1, 1, 1), gold);
            }
            visual.body->set_name("PillarBlock" + String::num_int64(block.id));
            visual.shadow = memnew(MeshInstance3D);
            add_child(visual.shadow);
            visual.shadow->set_material_override(material(Color(0.025, 0.025, 0.03), true));
            visual.landing = memnew(MeshInstance3D);
            visual.landing->set_name("BlockLanding" + String::num_int64(block.id));
            add_child(visual.landing);
            visual.landing->set_material_override(material(Color(1, 0.62, 0.15), true));
            visual.settled = block.settled;
        }
        if (!visual.settled && block.settled && !muted)
        {
            hit_audio->set_stream(environment_burst_sound.is_valid() ? environment_burst_sound : Ref<AudioStream>(hit_sound));
            hit_audio->play();
        }
        visual.settled = block.settled;
        visual.body->set_position(world(block.position, block.height));
        visual.body->set_rotation(Vector3(0, block.yaw, 0));
        if (visual.body->has_method("set_environment_state"))
            visual.body->call("set_environment_state", block.settled ? 4 :
                owner == simulation.environment.end() ? 3 : static_cast<int>(owner->state),
                owner == simulation.environment.end() ? 0.0f : owner->hp / owner->max_hp,
                owner == simulation.environment.end() ? 0.0f : owner->remaining);
        const bool warning = owner != simulation.environment.end() && owner->state == meltdown::EnvironmentState::Warning;
        visual.shadow->set_visible((warning || block.falling) && !block.settled);
        if (visual.shadow->is_visible())
            draw_sector(visual.shadow, block.position, {0, -1}, meltdown::block_radius, 360);
        visual.landing->set_visible((warning || block.falling) && !block.settled && block.layer > 0);
        if (visual.landing->is_visible())
        {
            draw_ring(visual.landing, block.landing, meltdown::block_radius + 0.35f, 0.06f, 1);
            visual.landing->set_position(world(block.landing, block.landing_height - meltdown::block_half_height + 0.09f));
        }
    }
}
