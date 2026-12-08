#include "meltdown_sim.h"

namespace meltdown
{
    void Simulation::create_dungeon()
    {
        dungeon.create_floor(floor_half_size());
        set_trial_floor(true, false);
        if (in_boss_room())
        {
            // Short baffles flank the open approach and intercept the Warden's volley.
            for (int x : {-6, 5})
            {
                for (int z : {-5, 3})
                {
                    for (int length = 0; length < 3; ++length)
                    {
                        for (int y = 0; y < 2; ++y)
                        {
                            dungeon.set({x, y, z + length}, {VoxelKind::Stone});
                        }
                    }
                }
            }
            return;
        }
        // Short, open-ended walls leave the original combat routes and camera readable.
        for (const auto origin : {CellPosition{6, 0, -5}, CellPosition{-12, 0, 6}, CellPosition{10, 0, 10}})
        {
            for (int x = 0; x < 6; ++x)
            {
                for (int y = 0; y < 3; ++y)
                    dungeon.set(origin + CellPosition{x, y, 0}, {VoxelKind::Stone});
            }
        }
        for (const auto &object : environment)
        {
            if (object.kind != EnvironmentKind::Pillar)
                continue;
            for (int y = 0; y < pillar_block_count; ++y)
            {
                dungeon.set(DungeonGrid::world_cell(object.position.x, float(y), object.position.z),
                    {VoxelKind::Pillar, object.hp, object.id});
            }
        }
    }

    void Simulation::set_trial_floor(bool present, bool warning)
    {
        for (int x = 2; x < 5; ++x)
        {
            for (int z = -9; z < -6; ++z)
            {
                dungeon.set({x, -1, z}, present ? DungeonCell{VoxelKind::Floor, 44, -1, warning} : DungeonCell{});
            }
        }
    }

    bool Simulation::can_deposit(CellPosition cell) const
    {
        const Vec center{cell.x + 0.5f, cell.z + 0.5f};
        if (dungeon.get(cell).solid() || dungeon.get({cell.x, -1, cell.z}).kind != VoxelKind::Floor ||
            std::abs(center.x) > floor_half_size() - 1 || std::abs(center.z) > floor_half_size() - 1 ||
            (center - player).length() < 1.18f)
        {
            return false;
        }
        return std::none_of(enemies.begin(), enemies.end(), [&](const Enemy &enemy)
        {
            return enemy.hp > 0 && (enemy.position - center).length() < enemy.radius + 0.71f;
        });
    }

    void Simulation::start_haul(CellPosition source)
    {
        const auto stone = dungeon.get(source);
        const Vec front = player + aim * 2.0f;
        const CellPosition dest = DungeonGrid::world_cell(front.x, 0, front.z);
        if (hauling || stone.kind != VoxelKind::Stone || stone.warning || !can_deposit(dest))
        {
            return;
        }
        const std::array<float, 3> a{source.x + 0.5f, source.y + 0.5f, source.z + 0.5f};
        const std::array<float, 3> b{dest.x + 0.5f, 0.5f, dest.z + 0.5f};
        const std::array<float, 3> above{b[0], a[1], b[2]};
        dungeon.set(source, {});
        if (dungeon.sweep(a, above, {0.48f, 0.48f, 0.48f}, 0, true).fraction <= 1 ||
            dungeon.sweep(above, b, {0.48f, 0.48f, 0.48f}, 0, true).fraction <= 1)
        {
            dungeon.set(source, stone);
            return;
        }
        hauled_stone = stone;
        haul_from = source;
        haul_to = dest;
        haul_distance = std::hypot(b[0] - a[0], b[2] - a[2]) + std::abs(a[1] - b[1]);
        haul_progress = 0;
        hauling = true;
        warn_unsupported();
    }

    void Simulation::advance_relics(float delta)
    {
        const bool over_trial = player.x >= 2 && player.x < 5 && player.z >= -9 && player.z < -6;
        if (dungeon.static_boxes.empty() && !trial_open && trial_timer == 0 && over_trial && player_height < 0.12f)
        {
            set_trial_floor(true, true);
            trial_timer = 0.55f;
        }
        if (trial_timer > 0 || trial_open)
        {
            trial_timer = std::max(0.0f, trial_timer - delta);
            if (trial_timer == 0 && !trial_open)
            {
                set_trial_floor(false, false);
                trial_open = true;
                trial_timer = 3;
                warn_unsupported();
            }
            else if (trial_timer == 0 && (!over_trial || player_height > 0))
            {
                set_trial_floor(true, false);
                trial_open = false;
            }
        }
        if (hauling)
        {
            haul_progress = std::min(1.0f, haul_progress + delta * 9.0f / haul_distance);
            if (haul_progress >= 1)
            {
                hauling = false;
                if (can_deposit(haul_to))
                {
                    dungeon.set(haul_to, hauled_stone);
                }
                else
                {
                    burst({haul_to.x + 0.5f, haul_to.z + 0.5f}, 5);
                }
            }
        }
    }

    void Simulation::start_air_anchor()
    {
        const Vec front = player_height < 0 ? player : player + aim * 4;
        const auto cell = DungeonGrid::world_cell(front.x, std::max(1.5f, player_height + 2.6f), front.z);
        const std::array<float, 3> center{cell.x + 0.5f, cell.y + 0.5f, cell.z + 0.5f};
        if (anchor_spent || dungeon.get(cell).solid() || std::abs(front.x) > floor_half_size() - 1 ||
            std::abs(front.z) > floor_half_size() - 1 || dungeon.sweep({player.x, player_height + muzzle_height, player.z},
                center, {0.45f, 0.45f, 0.45f}).fraction <= 1)
        {
            return;
        }
        dungeon.set(cell, {VoxelKind::Rune});
        wire_anchor = center;
        wire_cell = cell;
        wire_static_box = -1;
        air_anchor = pulling = anchor_spent = true;
        recoil_direction = aim;
        jump_speed = 0;
    }

    void Simulation::damage_voxel(CellPosition p, float damage, const std::shared_ptr<AttackRecord> &record)
    {
        auto cell = dungeon.get(p);
        if (cell.kind != VoxelKind::Stone || cell.warning)
            return;
        if (record)
        {
            if (std::find(record->hit_cells.begin(), record->hit_cells.end(), p) != record->hit_cells.end())
                return;
            record->hit_cells.push_back(p);
        }
        cell.hp = std::max(0.0f, cell.hp - damage);
        dungeon.set(p, cell.hp > 0 ? cell : DungeonCell{});
        burst({p.x + 0.5f, p.z + 0.5f}, 3);
    }

    void Simulation::warn_unsupported()
    {
        auto cells = dungeon.unsupported();
        if (cells.empty())
            return;
        for (const auto p : cells)
        {
            auto cell = dungeon.get(p);
            cell.warning = true;
            dungeon.set(p, cell);
        }
        collapses.push_back({std::move(cells), 1.0f});
    }

    void Simulation::update_dungeon(float delta)
    {
        for (auto &collapse : collapses)
        {
            collapse.remaining -= delta;
            if (collapse.remaining > 0)
                continue;
            // Remove the whole unsupported group before predicting any of its trajectories.
            for (const auto p : collapse.cells)
                dungeon.set(p, {});
            for (const auto p : collapse.cells)
            {
                FallingBlock block;
                block.id = next_id++;
                block.position = {p.x + 0.5f, p.z + 0.5f};
                block.height = p.y + block_half_height;
                block.layer = p.y;
                block.falling = true;
                predict_landing(block);
                falling_blocks.push_back(block);
            }
            collapse.cells.clear();
        }
        collapses.erase(std::remove_if(collapses.begin(), collapses.end(), [](const Collapse &collapse)
        {
            return collapse.cells.empty();
        }), collapses.end());
    }

    void Simulation::predict_landing(FallingBlock &block) const
    {
        Vec position = block.position;
        float height = block.height;
        float speed = block.vertical_speed;
        // Fixed small steps for terrain-aware markers; gameplay uses swept contact each tick.
        constexpr float step = 1.0f / 60.0f;
        for (int i = 0; i < 300; ++i)
        {
            const Vec end = position + block.velocity * step;
            const float bottom = height + speed * step - 0.5f * block_gravity * step * step;
            const auto hit = dungeon.sweep({position.x, height, position.z}, {end.x, bottom, end.z},
                {0.5f, 0.5f, 0.5f}, block.owner_id, true);
            if (hit.fraction <= 1 || bottom <= block_half_height)
            {
                const float fraction = hit.fraction <= 1 ? hit.fraction :
                    std::clamp((height - block_half_height) / (height - bottom), 0.0f, 1.0f);
                block.landing = position + (end - position) * fraction;
                block.landing_height = std::max(block_half_height, height + (bottom - height) * fraction);
                return;
            }
            position = end;
            height = bottom;
            speed -= block_gravity * step;
        }
        block.landing = position;
        block.landing_height = block_half_height;
    }
}
