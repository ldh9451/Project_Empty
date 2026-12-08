#include "meltdown_sim.h"
#include <queue>

namespace meltdown
{
    namespace
    {
        void position_pillar_block(FallingBlock &block, const EnvironmentObject &pillar, float lean)
        {
            const float elevation = block.layer * pillar_layer_spacing;
            block.position = pillar.position + pillar.direction * (elevation * std::sin(lean));
            block.height = block_half_height + elevation * std::cos(lean);
        }

        float circle_entry(Vec start, Vec end, Vec center, float radius)
        {
            const Vec offset = start - center;
            const Vec direction = end - start;
            const float c = offset.dot(offset) - radius * radius;
            if (c <= 0)
                return 0;
            const float a = direction.dot(direction);
            const float b = offset.dot(direction);
            const float discriminant = b * b - a * c;
            if (a < 0.000001f || discriminant < 0)
                return 2;
            const float t = (-b - std::sqrt(discriminant)) / a;
            return t >= 0 && t <= 1 ? t : 2;
        }

        float body_entry(Vec start, Vec end, float height, float end_height, float radius,
            Vec center, float body_radius, float body_height)
        {
            float begin = 0, finish = 1;
            const float bottom = -radius;
            const float top = body_height + radius;
            const float dy = end_height - height;
            if (std::abs(dy) > 0.00001f)
            {
                const float a = (bottom - height) / dy;
                const float b = (top - height) / dy;
                begin = std::max(begin, std::min(a, b));
                finish = std::min(finish, std::max(a, b));
            }
            else if (height < bottom || height > top)
            {
                return 2;
            }
            if (begin > finish)
            {
                return 2;
            }
            const Vec motion = end - start;
            const float t = circle_entry(start + motion * begin, start + motion * finish,
                center, radius + body_radius);
            return t <= 1 ? begin + t * (finish - begin) : 2;
        }

        float enemy_entry(Vec start, Vec end, float height, float end_height, float radius, const Enemy &enemy)
        {
            return body_entry(start, end, height, end_height, radius, enemy.position, enemy.radius,
                enemy.kind == warden_kind ? 2.6f : 1.3f);
        }

        bool block_contact(Vec start, Vec end, float y_start, float y_end,
            Vec actor_start, Vec actor_end, float actor_radius, float actor_height)
        {
            float enter = 0;
            float leave = 1;
            const float dy = y_end - y_start;
            if (std::abs(dy) < 0.000001f)
            {
                if (y_start < -block_half_height || y_start > actor_height + block_half_height)
                    return false;
            }
            else
            {
                float a = (-block_half_height - y_start) / dy;
                float b = (actor_height + block_half_height - y_start) / dy;
                if (a > b)
                    std::swap(a, b);
                enter = std::max(enter, a);
                leave = std::min(leave, b);
                if (enter > leave)
                    return false;
            }
            const Vec relative_start = start - actor_start;
            const Vec relative_delta = end - actor_end - relative_start;
            const float origin[] = {relative_start.x, relative_start.z};
            const float movement[] = {relative_delta.x, relative_delta.z};
            const float extent = 0.5f + actor_radius;
            for (int axis = 0; axis < 2; ++axis)
            {
                if (std::abs(movement[axis]) < 0.000001f)
                {
                    if (std::abs(origin[axis]) > extent)
                        return false;
                    continue;
                }
                float a = (-extent - origin[axis]) / movement[axis];
                float b = (extent - origin[axis]) / movement[axis];
                if (a > b)
                    std::swap(a, b);
                enter = std::max(enter, a);
                leave = std::min(leave, b);
            }
            return enter <= leave;
        }

        // Earliest segment entry into an axis-aligned wall; 2 means no intersection.
        float wall_entry(Vec start, Vec end, const EnvironmentObject &wall, float padding,
            float height = muzzle_height, float end_height = muzzle_height)
        {
            float enter = 0;
            float leave = 1;
            const Vec a = start - wall.position;
            const Vec d = end - start;
            const float half_height = wall.kind == EnvironmentKind::Pillar ? pillar_block_count * pillar_layer_spacing * 0.5f : 0.7f;
            const float origin[] = {a.x, a.z, height - half_height};
            const float direction[] = {d.x, d.z, end_height - height};
            const float extent[] = {wall.half_size.x + padding, wall.half_size.z + padding, half_height + padding};
            for (int axis = 0; axis < 3; ++axis)
            {
                if (std::abs(direction[axis]) < 0.000001f)
                {
                    if (std::abs(origin[axis]) > extent[axis])
                        return 2;
                    continue;
                }
                float near = (-extent[axis] - origin[axis]) / direction[axis];
                float far = (extent[axis] - origin[axis]) / direction[axis];
                if (near > far)
                    std::swap(near, far);
                enter = std::max(enter, near);
                leave = std::min(leave, far);
                if (enter > leave)
                    return 2;
            }
            return enter;
        }
    }

    float Simulation::barrage_obstacle_fraction(Vec start, Vec end, float height, float end_height, float radius) const
    {
        float nearest = dungeon.sweep({start.x, height, start.z}, {end.x, end_height, end.z},
            {radius, radius, radius}, 0, true).fraction;
        for (const auto &object : environment)
        {
            if (object.blocking() && object.kind != EnvironmentKind::Pillar)
            {
                nearest = std::min(nearest, wall_entry(start, end, object, radius, height, end_height));
            }
        }
        return nearest;
    }

    bool Simulation::wall_between(Vec start, Vec end, float padding, int ignore_id) const
    {
        if (dungeon.sweep({start.x, 0.65f, start.z}, {end.x, 0.65f, end.z},
            {padding, padding > 0 ? 0.55f : 0.0f, padding}, ignore_id).fraction <= 1)
            return true;
        for (const auto &object : environment)
        {
            if (object.blocking() && object.id != ignore_id && wall_entry(start, end, object, padding) <= 1)
                return true;
        }
        return false;
    }

    Vec Simulation::constrain_walls(Vec position, float radius, float foot_height) const
    {
        const auto lo = DungeonGrid::world_cell(position.x - radius, foot_height + 0.0001f, position.z - radius);
        const auto hi = DungeonGrid::world_cell(position.x + radius, foot_height + 1.2f - 0.0001f, position.z + radius);
        for (const auto p : dungeon.occupied(lo, hi))
        {
            if (dungeon.get(p).kind != VoxelKind::Stone)
                continue;
            const Vec closest{std::clamp(position.x, float(p.x), p.x + 1.0f),
                std::clamp(position.z, float(p.z), p.z + 1.0f)};
            const Vec away = position - closest;
            const float distance = away.length();
            if (distance > 0.00001f && distance < radius)
                position = closest + away * (radius / distance);
            else if (distance <= 0.00001f)
            {
                const Vec local = position - Vec{p.x + 0.5f, p.z + 0.5f};
                if (std::abs(local.x) > std::abs(local.z))
                    position.x = p.x + 0.5f + (local.x < 0 ? -1 : 1) * (0.5f + radius);
                else
                    position.z = p.z + 0.5f + (local.z < 0 ? -1 : 1) * (0.5f + radius);
            }
        }
        for (const auto &object : environment)
        {
            if (!object.blocking() || (object.kind == EnvironmentKind::Pillar &&
                foot_height >= pillar_block_count * pillar_layer_spacing))
            {
                continue;
            }
            const Vec local = position - object.position;
            const Vec closest = {std::clamp(local.x, -object.half_size.x, object.half_size.x),
                std::clamp(local.z, -object.half_size.z, object.half_size.z)};
            const Vec away = local - closest;
            const float distance = away.length();
            if (distance >= radius)
                continue;
            if (distance > 0.00001f)
                position = object.position + closest + away * (radius / distance);
            else if (object.half_size.x - std::abs(local.x) < object.half_size.z - std::abs(local.z))
                position.x = object.position.x + (local.x < 0 ? -1 : 1) * (object.half_size.x + radius);
            else
                position.z = object.position.z + (local.z < 0 ? -1 : 1) * (object.half_size.z + radius);
        }
        for (const auto &box : dungeon.static_boxes)
        {
            if (foot_height >= box.high[1] - 0.0001f || foot_height + 1.2f <= box.low[1] + 0.0001f)
            {
                continue;
            }
            const Vec closest{std::clamp(position.x, box.low[0], box.high[0]),
                std::clamp(position.z, box.low[2], box.high[2])};
            const Vec away = position - closest;
            const float distance = away.length();
            if (distance > 0.00001f && distance < radius)
            {
                position = closest + away * (radius / distance);
            }
            else if (distance <= 0.00001f)
            {
                const Vec center{(box.low[0] + box.high[0]) * 0.5f, (box.low[2] + box.high[2]) * 0.5f};
                const float x_gap = std::min(position.x - box.low[0], box.high[0] - position.x);
                const float z_gap = std::min(position.z - box.low[2], box.high[2] - position.z);
                if (x_gap < z_gap)
                {
                    position.x = position.x < center.x ? box.low[0] - radius : box.high[0] + radius;
                }
                else
                {
                    position.z = position.z < center.z ? box.low[2] - radius : box.high[2] + radius;
                }
            }
        }
        const float limit = floor_half_size() - 1.0f;
        return {std::clamp(position.x, -limit, limit), std::clamp(position.z, -limit, limit)};
    }

    Vec Simulation::move_body(Vec position, Vec displacement, float radius, float foot_height) const
    {
        const int steps = std::max(1, static_cast<int>(std::ceil(displacement.length() / 0.15f)));
        for (int i = 0; i < steps; ++i)
            position = constrain_walls(position + displacement * (1.0f / steps), radius, foot_height);
        return position;
    }

    Vec Simulation::steer(Enemy &enemy, Vec target) const
    {
        const Vec position = enemy.position;
        const float radius = enemy.radius;
        if (!wall_between(position, target, radius))
        {
            enemy.has_waypoint = false;
            return (target - position).normalized();
        }
        if (enemy.has_waypoint && (enemy.waypoint - position).length() > 0.08f &&
            !wall_between(position, enemy.waypoint, radius))
            return (enemy.waypoint - position).normalized();
        enemy.has_waypoint = false;
        // Bounded A* on the same 1m occupancy grid; destruction opens routes immediately.
        if (dungeon.sweep({position.x, 0.65f, position.z}, {target.x, 0.65f, target.z},
            {radius, 0.55f, radius}).fraction <= 1)
        {
            // An occupied endpoint cannot be reached by any ground-level route.
            if (wall_between(target, target, radius))
            {
                return {};
            }
            const auto start = DungeonGrid::world_cell(position.x, 0, position.z);
            const auto goal = DungeonGrid::world_cell(target.x, 0, target.z);
            auto inside = [](CellPosition p)
            {
                return p.x >= -23 && p.x < 23 && p.z >= -23 && p.z < 23;
            };
            std::map<CellPosition, float> costs;
            std::map<CellPosition, CellPosition> parent;
            using Visit = std::pair<float, CellPosition>;
            std::priority_queue<Visit, std::vector<Visit>, std::greater<Visit>> open;
            costs[start] = 0;
            open.push({0.0f, start});
            bool found = false;
            while (!open.empty())
            {
                const auto current = open.top().second;
                open.pop();
                if (current == goal)
                {
                    found = true;
                    break;
                }
                for (const auto direction : {CellPosition{1, 0, 0}, CellPosition{-1, 0, 0},
                    CellPosition{0, 0, 1}, CellPosition{0, 0, -1}})
                {
                    const auto next = current + direction;
                    if (!inside(next))
                        continue;
                    const Vec from = current == start ? position : Vec{current.x + 0.5f, current.z + 0.5f};
                    const Vec to = next == goal ? target : Vec{next.x + 0.5f, next.z + 0.5f};
                    if (wall_between(from, to, radius))
                        continue;
                    const float cost = costs[current] + (to - from).length();
                    const auto old = costs.find(next);
                    if (old != costs.end() && old->second <= cost)
                        continue;
                    costs[next] = cost;
                    parent[next] = current;
                    const float estimate = float(std::abs(next.x - goal.x) + std::abs(next.z - goal.z));
                    open.push({cost + estimate, next});
                }
            }
            if (found && !(start == goal))
            {
                auto next = goal;
                while (!(parent[next] == start))
                    next = parent[next];
                enemy.waypoint = next == goal ? target : Vec{next.x + 0.5f, next.z + 0.5f};
                enemy.has_waypoint = true;
                return (enemy.waypoint - position).normalized();
            }
            return {};
        }
        Vec waypoint = position;
        float best = 1e9f;
        // shortcut: local corner steering for separated short walls, use navigation for maze layouts.
        for (const auto &object : environment)
        {
            if (!object.blocking() || wall_entry(position, target, object, radius) > 1)
                continue;
            for (int x : {-1, 1})
            {
                for (int z : {-1, 1})
                {
                    const Vec corner = object.position + Vec{x * (object.half_size.x + radius + 0.2f),
                        z * (object.half_size.z + radius + 0.2f)};
                    const float distance = (corner - position).length();
                    float remaining = (target - corner).length();
                    if (wall_between(corner, target, radius))
                    {
                        remaining = 1e9f;
                        for (int next_x : {-1, 1})
                        {
                            for (int next_z : {-1, 1})
                            {
                                const Vec next = object.position + Vec{next_x * (object.half_size.x + radius + 0.2f),
                                    next_z * (object.half_size.z + radius + 0.2f)};
                                if (!wall_between(corner, next, radius) && !wall_between(next, target, radius))
                                    remaining = std::min(remaining, (next - corner).length() + (target - next).length());
                            }
                        }
                    }
                    const float cost = distance + remaining;
                    if (distance > 0.08f && cost < best && !wall_between(position, corner, radius))
                    {
                        best = cost;
                        waypoint = corner;
                    }
                }
            }
        }
        return (waypoint - position).normalized();
    }

    void Simulation::damage_environment(EnvironmentObject &object, float damage, const std::shared_ptr<AttackRecord> &record)
    {
        if (object.state >= EnvironmentState::Warning)
            return;
        if (record)
        {
            if (std::find(record->hit_ids.begin(), record->hit_ids.end(), object.id) != record->hit_ids.end())
                return;
            record->hit_ids.push_back(object.id);
        }
        object.hp = std::max(0.0f, object.hp - damage);
        object.state = object.hp > 0 ? EnvironmentState::Damaged : EnvironmentState::Warning;
        object.remaining = object.hp > 0 ? 0 : object.warning_duration;
        burst(object.position, 3);
    }

    void Simulation::update_environment(float delta)
    {
        // Open all walls whose warning ends this tick before resolving any environmental damage.
        std::vector<int> activated;
        for (auto &object : environment)
        {
            if (object.state != EnvironmentState::Warning && object.state != EnvironmentState::Active)
                continue;
            if (object.kind == EnvironmentKind::Pillar && object.state == EnvironmentState::Active)
                continue;
            object.remaining -= delta;
            if (object.remaining > 0)
                continue;
            if (object.state == EnvironmentState::Active)
                object.state = EnvironmentState::Spent;
            else
            {
                object.state = EnvironmentState::Active;
                if (object.kind == EnvironmentKind::Pillar)
                {
                    for (int y = 0; y < pillar_block_count; ++y)
                        dungeon.set(DungeonGrid::world_cell(object.position.x, float(y), object.position.z), {});
                    warn_unsupported();
                }
                object.remaining = object.kind == EnvironmentKind::Pillar ? 0.0f : 0.4f;
                if (object.kind != EnvironmentKind::Pillar)
                    activated.push_back(object.id);
            }
        }
        for (const auto &object : environment)
        {
            if (std::find(activated.begin(), activated.end(), object.id) == activated.end())
                continue;
            if (in_sector(player - object.position, object.direction, object.radius, object.angle) &&
                !wall_between(object.position, player))
                damage_player(object.damage);
            for (auto &enemy : enemies)
            {
                if (in_sector(enemy.position - object.position, object.direction, object.radius, object.angle) &&
                    !wall_between(object.position, enemy.position))
                    damage_enemy(enemy, object.damage, nullptr);
            }
            burst(object.position, 12);
        }
    }

    void Simulation::update_falling_blocks(float delta, Vec old_player)
    {
        for (auto &block : falling_blocks)
        {
            auto owner = std::find_if(environment.begin(), environment.end(), [&](const EnvironmentObject &object)
            {
                return object.id == block.owner_id && object.kind == EnvironmentKind::Pillar;
            });
            if ((owner == environment.end() && block.owner_id != 0) || block.settled)
                continue;
            if (owner != environment.end() && owner->state < EnvironmentState::Active)
            {
                const float progress = owner->state == EnvironmentState::Warning ?
                    std::clamp(1 - owner->remaining / owner->warning_duration, 0.0f, 1.0f) : 0;
                position_pillar_block(block, *owner, pillar_lean_angle * progress);
                if (progress > 0)
                    predict_landing(block);
                continue;
            }
            if (!block.falling && owner != environment.end())
            {
                position_pillar_block(block, *owner, pillar_lean_angle);
                block.falling = true;
            }
            // Ballistic blocks with cylinder proxies; upgrade to rigid bodies for block-to-block piles.
            const float impact_time = (block.vertical_speed + std::sqrt(block.vertical_speed * block.vertical_speed +
                2 * block_gravity * std::max(0.0f, block.height - block_half_height))) / block_gravity;
            float step = std::min(delta, impact_time);
            const Vec start = block.position;
            const float y_start = block.height;
            const float y_end = y_start + block.vertical_speed * step - 0.5f * block_gravity * step * step;
            const auto hit = dungeon.sweep({start.x, y_start, start.z},
                {start.x + block.velocity.x * step, y_end,
                    start.z + block.velocity.z * step}, {0.5f, 0.5f, 0.5f}, 0, true);
            const bool terrain_hit = hit.fraction <= 1;
            if (terrain_hit)
                step *= hit.fraction;
            block.position = block.position + block.velocity * step;
            block.height += block.vertical_speed * step - 0.5f * block_gravity * step * step;
            if (terrain_hit)
                block.height = y_start + (y_end - y_start) * hit.fraction;
            block.vertical_speed -= block_gravity * step;
            // Axis-aligned 1m rubble keeps the visual and static terrain sweep consistent.
            block.yaw = 0;
            const float fraction = step / delta;
            if (step > 0 && std::find(block.hit_ids.begin(), block.hit_ids.end(), 0) == block.hit_ids.end() &&
                block_contact(start, block.position, y_start - previous_height,
                    block.height - (previous_height + (player_height - previous_height) * fraction), old_player,
                    old_player + (player - old_player) * fraction, 0.35f, 1.2f))
            {
                block.hit_ids.push_back(0);
                const float previous_hp = hp;
                damage_player(block_damage);
                if (hp < previous_hp)
                    move_player(block.velocity.normalized() * 0.7f);
            }
            for (auto &enemy : enemies)
            {
                if (step <= 0 || enemy.hp <= 0 ||
                    std::find(block.hit_ids.begin(), block.hit_ids.end(), enemy.id) != block.hit_ids.end())
                    continue;
                if (block_contact(start, block.position, y_start, block.height, enemy.previous_position,
                    enemy.previous_position + (enemy.position - enemy.previous_position) * fraction,
                    enemy.radius, enemy.kind == 1 ? 0.7f : 1.3f))
                {
                    block.hit_ids.push_back(enemy.id);
                    damage_enemy(enemy, block_damage, nullptr);
                    enemy.position = move_body(enemy.position, block.velocity.normalized() * 0.6f, enemy.radius);
                }
            }
            if (impact_time <= delta || terrain_hit)
            {
                block.height = std::max(block_half_height, block.height);
                block.settled = true;
                block.vertical_speed = 0;
                block.velocity = {};
                burst(block.position, 4);
            }
            else
                predict_landing(block);
        }
        for (auto &object : environment)
        {
            if (object.kind == EnvironmentKind::Pillar && object.state == EnvironmentState::Active &&
                std::none_of(falling_blocks.begin(), falling_blocks.end(), [&](const FallingBlock &block)
                {
                    return block.owner_id == object.id && !block.settled;
                }))
            {
                object.state = EnvironmentState::Spent;
                object.remaining = 0;
            }
        }
    }

    int Heat::tier() const
    {
        if (mode == HeatMode::Overdrive)
            return 4;
        if (mode == HeatMode::Cooling)
            return 0;
        return value >= 80 ? 3 : value >= 50 ? 2 : value >= 25 ? 1 : 0;
    }

    void Heat::gain(float amount, unsigned attack_generation)
    {
        if (mode != HeatMode::Normal || generation != attack_generation)
            return;
        value = std::min(100.0f, value + amount);
        if (value >= 100)
        {
            value = 0;
            mode = HeatMode::Cooling;
            remaining = cooling_duration;
            ++generation;
        }
    }

    bool Heat::vent()
    {
        if (mode != HeatMode::Normal || value < 40)
            return false;
        value -= 40;
        return true;
    }

    bool Heat::overdrive()
    {
        if (mode != HeatMode::Normal || value < 80 || value >= 100)
            return false;
        mode = HeatMode::Overdrive;
        remaining = overdrive_duration;
        ++generation;
        return true;
    }

    void Heat::tick(float delta)
    {
        while (mode != HeatMode::Normal && delta > 0)
        {
            const float step = std::min(delta, remaining);
            remaining -= step;
            delta -= step;
            if (remaining > 0.00001f)
                break;
            value = 0;
            mode = mode == HeatMode::Overdrive ? HeatMode::Cooling : HeatMode::Normal;
            remaining = mode == HeatMode::Cooling ? cooling_duration : 0.0f;
            ++generation;
        }
    }

    void Simulation::spawn_enemy(int kind, Vec position)
    {
        Enemy enemy;
        enemy.id = next_id++;
        enemy.position = position;
        enemy.kind = kind;
        enemy.radius = kind == warden_kind ? 1.0f : kind == 4 ? 0.65f : 0.4f;
        enemy.position = constrain_walls(position, enemy.radius + 0.1f);
        enemy.hp = enemy.max_hp = kind == 0 ? 100.0f : kind == 1 ? 20.0f :
            kind == 2 ? 35.0f : kind == 3 ? 30.0f : kind == warden_kind ? 260.0f : 120.0f;
        enemy.timer = 1.0f + (enemy.id % 5) * 0.2f;
        enemies.push_back(enemy);
    }

    void Simulation::spawn_wave()
    {
        if (air_anchor)
        {
            dungeon.set(wire_cell, {});
        }
        air_anchor = boosting = false;
        recoil_left = 0;
        pulling = false;
        if (in_boss_room())
        {
            environment.clear();
            falling_blocks.clear();
            collapses.clear();
            drops.clear();
            player = {0, 6};
            aim = {0, -1};
            player_height = previous_height = jump_speed = 0;
            hauling = trial_open = anchor_spent = false;
            trial_timer = 0;
            create_dungeon();
            spawn_enemy(warden_kind, {0, -2});
            return;
        }
        const int counts[boss_wave - 1][4] =
        {
            {6, 0, 0, 0},
            {6, 2, 0, 0},
            {4, 2, 2, 0},
            {5, 2, 2, 1}
        };
        int index = 0;
        for (int kind = 1; kind <= 4; ++kind)
        {
            for (int i = 0; i < counts[wave - 1][kind - 1]; ++i)
            {
                const float angle = index++ * 2.399963f + wave;
                Vec position;
                for (int attempt = 0; attempt < 64; ++attempt)
                {
                    const float candidate_angle = angle + attempt * 2.399963f;
                    position = player + Vec{std::sin(candidate_angle) * 8.5f, std::cos(candidate_angle) * 8.5f};
                    position.x = std::clamp(position.x, -arena_limit, arena_limit);
                    position.z = std::clamp(position.z, -arena_limit, arena_limit);
                    if ((position - player).length() < 5 ||
                        (constrain_walls(position, kind == 4 ? 0.75f : 0.5f) - position).length() > 0.001f)
                        continue;
                    const bool danger = std::any_of(environment.begin(), environment.end(),
                        [&](const EnvironmentObject &object)
                        {
                            return (object.state == EnvironmentState::Warning ||
                                (object.kind == EnvironmentKind::Pillar && object.state == EnvironmentState::Active)) &&
                                in_sector(position - object.position, object.direction, object.radius + 1, object.angle + 20);
                        });
                    if (!danger)
                        break;
                }
                spawn_enemy(kind, position);
            }
        }
    }

    void Simulation::create_environment()
    {
        const Vec positions[] = {{-3.5f, -1.5f}, {5.5f, 3.5f}, {-9.5f, -9.5f}, {12.5f, -7.5f}};
        for (int i = 0; i < 4; ++i)
        {
            EnvironmentObject object;
            object.id = next_id++;
            object.position = positions[i];
            object.direction = i % 2 ? Vec{0, -1} : Vec{0, 1};
            object.kind = EnvironmentKind::Pillar;
            object.hp = object.max_hp = 44;
            object.half_size = {0.5f, 0.5f};
            object.radius = 6;
            object.angle = 110;
            object.damage = 0;
            object.warning_duration = 1;
            environment.push_back(object);
            for (int layer = 0; layer < pillar_block_count; ++layer)
            {
                FallingBlock block;
                block.id = next_id++;
                block.owner_id = object.id;
                block.layer = layer;
                const Vec side = {-object.direction.z, object.direction.x};
                block.velocity = object.direction * (1.4f + layer * 0.55f) +
                    side * ((layer % 2 ? 1 : -1) * (0.2f + layer * 0.1f));
                position_pillar_block(block, object, pillar_lean_angle);
                block.landing = block.position + block.velocity *
                    std::sqrt(2 * (block.height - block_half_height) / block_gravity);
                position_pillar_block(block, object, 0);
                falling_blocks.push_back(block);
            }
        }
    }

    void Simulation::reset(bool practice, bool start_at_boss, std::vector<Barrage> patterns)
    {
        *this = Simulation();
        if (!patterns.empty())
        {
            barrages = std::move(patterns);
        }
        training = practice;
        if (!practice && start_at_boss)
        {
            wave = boss_wave;
            spawn_wave();
            return;
        }
        create_environment();
        create_dungeon();
        if (training)
        {
            spawn_enemy(0, {0, -2});
            spawn_enemy(0, {4, -3});
            spawn_enemy(0, {-3.5f, 1.3f});
            drops.push_back({-1, GearKind::Cannon, {0.9f, -0.45f}});
            drops.push_back({-2, GearKind::Shield, {-1.4f, -0.45f}});
            drops.push_back({-3, GearKind::Cannon, {2.8f, -0.45f}});
            drops.push_back({-4, GearKind::Shield, {-2.8f, -0.45f}});
        }
        else
        {
            spawn_wave();
        }
    }

    void Simulation::set_test_geometry(std::vector<StaticBox> boxes)
    {
        environment.clear();
        falling_blocks.clear();
        collapses.clear();
        dungeon.create_floor(floor_half_size());
        dungeon.static_boxes = std::move(boxes);
        trial_open = false;
        trial_timer = 0;
    }

    void Simulation::move_player(Vec displacement)
    {
        const int steps = std::max(1, static_cast<int>(std::ceil(displacement.length() / 0.15f)));
        for (int i = 0; i < steps; ++i)
        {
            Vec candidate = player + displacement * (1.0f / steps);
            candidate.x = std::clamp(candidate.x, -arena_limit, arena_limit);
            candidate.z = std::clamp(candidate.z, -arena_limit, arena_limit);
            for (const Enemy &enemy : enemies)
            {
                if (enemy.hp <= 0)
                    continue;
                Vec away = candidate - enemy.position;
                const float separation = enemy.radius + 0.45f;
                if (away.length() < separation)
                    candidate = enemy.position + (away.length() > 0.001f ? away.normalized() : Vec{1, 0}) * separation;
            }
            // Only authored static steps opt into step-up; voxel combat keeps its original movement.
            if (!dungeon.static_boxes.empty() && !pulling && standing())
            {
                float step_height = player_height;
                for (const auto &box : dungeon.static_boxes)
                {
                    const Vec closest{std::clamp(candidate.x, box.low[0], box.high[0]),
                        std::clamp(candidate.z, box.low[2], box.high[2])};
                    if ((candidate - closest).length() < 0.44f && box.high[1] > player_height &&
                        box.high[1] <= player_height + 0.3f)
                    {
                        step_height = std::max(step_height, box.high[1]);
                    }
                }
                if (step_height > player_height &&
                    dungeon.sweep({player.x, player_height + 0.6f, player.z},
                        {player.x, step_height + 0.6f, player.z}, {0.44f, 0.599f, 0.44f}, 0, true).fraction > 1 &&
                    dungeon.sweep({player.x, step_height + 0.6f, player.z},
                        {candidate.x, step_height + 0.6f, candidate.z}, {0.44f, 0.599f, 0.44f}, 0, true).fraction > 1)
                {
                    player_height = step_height;
                }
            }
            player = move_body(player, candidate - player, 0.45f, player_height);
        }
    }

    bool Simulation::standing() const
    {
        if (jump_speed != 0)
        {
            return false;
        }
        if (player_height == 0 && !trial_open)
        {
            return true;
        }
        return dungeon.sweep({player.x, player_height + 0.01f, player.z}, {player.x, player_height - 0.01f, player.z},
            {0.44f, 0.0f, 0.44f}, 0, true).fraction <= 1;
    }

    void Simulation::update_jump(bool pressed, float delta)
    {
        previous_height = player_height;
        const bool pit = trial_open && player.x > 2.44f && player.x < 4.56f && player.z > -8.56f && player.z < -6.44f;
        if (pressed && standing())
        {
            jump_speed = 6;
        }
        if (player_height == 0 && jump_speed == 0 && !pit)
        {
            return;
        }
        constexpr float gravity = 20;
        float next = player_height + jump_speed * delta - 0.5f * gravity * delta * delta;
        jump_speed -= gravity * delta;
        if (next > player_height)
        {
            for (const auto &box : dungeon.static_boxes)
            {
                const Vec closest{std::clamp(player.x, box.low[0], box.high[0]),
                    std::clamp(player.z, box.low[2], box.high[2])};
                if ((closest - player).length() < 0.45f && box.low[1] >= player_height + 1.2f - 0.0001f &&
                    box.low[1] < next + 1.2f)
                {
                    next = box.low[1] - 1.2f;
                    jump_speed = 0;
                }
            }
            // Check the player's circular footprint against the underside of overhead stone.
            constexpr float radius = 0.45f;
            constexpr float body_height = 1.2f;
            const auto lo = DungeonGrid::world_cell(player.x - radius, player_height + body_height, player.z - radius);
            const auto hi = DungeonGrid::world_cell(player.x + radius, next + body_height, player.z + radius);
            for (const auto cell : dungeon.occupied(lo, hi))
            {
                const Vec closest = {std::clamp(player.x, float(cell.x), cell.x + 1.0f),
                    std::clamp(player.z, float(cell.z), cell.z + 1.0f)};
                if ((closest - player).length() < radius && cell.y >= player_height + body_height - 0.0001f)
                {
                    next = std::min(next, cell.y - body_height);
                    jump_speed = 0;
                }
            }
        }
        if (next < player_height && player_height > 0)
        {
            const auto landing = dungeon.sweep({player.x, player_height + 0.001f, player.z},
                {player.x, next, player.z}, {0.44f, 0.0f, 0.44f}, 0, true);
            if (landing.fraction <= 1)
            {
                next = landing.static_box >= 0 ? dungeon.static_boxes[landing.static_box].high[1] : float(landing.cell.y + 1);
                jump_speed = 0;
            }
        }
        player_height = pit ? next : std::max(0.0f, next);
        if (player_height < -3.0f)
        {
            player = in_boss_room() ? Vec{0, 6} : Vec{};
            player_height = previous_height = 0;
            damage_player(12);
            recoil_left = 0;
        }
        if (player_height == 0)
        {
            jump_speed = 0;
        }
    }

    GridHit Simulation::trace_wire(const std::array<float, 3> &target, std::array<float, 3> &point) const
    {
        const std::array<float, 3> start = {player.x, player_height + muzzle_height, player.z};
        const float distance = std::hypot(target[0] - start[0], target[1] - start[1], target[2] - start[2]);
        if (distance < 0.001f || distance > wire_range + 0.001f)
        {
            return {};
        }
        // Reach slightly inside the selected face so floor and negative-facing surfaces are included.
        const float reach = std::min(wire_range, distance + 0.005f) / distance;
        for (int axis = 0; axis < 3; ++axis)
        {
            point[axis] = start[axis] + (target[axis] - start[axis]) * reach;
        }
        const auto hit = dungeon.sweep(start, point, {0, 0, 0}, 0, true);
        if (hit.fraction <= 1)
        {
            for (int axis = 0; axis < 3; ++axis)
            {
                point[axis] = start[axis] + (point[axis] - start[axis]) * hit.fraction;
            }
            // A nearer obstruction must not pull the player to a different spot than the reticle.
            if (std::hypot(point[0] - target[0], point[1] - target[1], point[2] - target[2]) > 0.02f)
            {
                return {};
            }
        }
        return hit;
    }

    float Simulation::sight_fraction(const std::array<float, 3> &start, const std::array<float, 3> &end, bool include_enemies) const
    {
        float nearest = std::min(1.0f, dungeon.sweep(start, end, {0, 0, 0}, 0, true).fraction);
        if (!include_enemies)
        {
            return nearest;
        }
        for (const auto &enemy : enemies)
        {
            if (enemy.hp > 0)
            {
                nearest = std::min(nearest, enemy_entry({start[0], start[2]}, {end[0], end[2]}, start[1], end[1], 0, enemy));
            }
        }
        return nearest;
    }

    void Simulation::pull_wire(float delta, const Input &input)
    {
        if (wire_static_box < 0 && !dungeon.get(wire_cell).solid())
        {
            pulling = false;
            return;
        }
        const Vec offset = Vec{wire_anchor[0], wire_anchor[2]} - player;
        const float rise = std::max(0.0f, wire_anchor[1] - muzzle_height) - player_height;
        const float distance = std::hypot(offset.length(), rise);
        if (distance <= 0.5f)
        {
            pulling = false;
            return;
        }
        const Vec radial = offset.normalized();
        const Vec side = input.move - radial * input.move.dot(radial);
        if (input.chain_held && !air_anchor)
        {
            swing_velocity = swing_velocity - radial * swing_velocity.dot(radial);
            swing_velocity = swing_velocity + side * (26 * delta);
            if (swing_velocity.length() > 8)
            {
                swing_velocity = swing_velocity.normalized() * 8;
            }
        }
        else if (!air_anchor && swing_velocity.length() > 0.6f)
        {
            recoil_direction = swing_velocity * 0.1f;
            recoil_left = 0.35f;
            jump_speed = 4.5f;
            pulling = false;
            return;
        }
        const float reel_speed = swing_velocity.length() > 0.6f ? 7.0f : 18.0f;
        const float step = std::min(reel_speed * delta, distance - 0.48f) / distance;
        const Vec end = player + offset * step;
        const auto hit = dungeon.sweep({player.x, player_height + 0.6f, player.z},
            {end.x, player_height + 0.6f + rise * step, end.z}, {0.45f, 0.599f, 0.45f}, 0, true);
        const float fraction = step * std::min(1.0f, hit.fraction);
        const Vec before = player;
        player_height += rise * fraction;
        move_player(offset * fraction);
        if (hit.fraction <= 1 || ((player - before) - offset * fraction).length() > 0.01f)
        {
            pulling = false;
            if (air_anchor && hit.fraction <= 1 && hit.cell == wire_cell)
            {
                jump_speed = 7.2f;
                recoil_left = 0.42f;
            }
        }
        else if (pulling && !air_anchor)
        {
            move_player(swing_velocity * delta);
        }
    }

    void Simulation::fire_round(const std::array<float, 3> &target)
    {
        const Vec horizontal = Vec{target[0], target[2]} - player;
        const float rise = target[1] - (player_height + muzzle_height);
        const float distance = std::hypot(horizontal.length(), rise);
        if (projectiles.size() >= 256 || distance < 0.001f)
        {
            return;
        }
        attack = {};
        attack.id = next_id++;
        auto record = std::make_shared<AttackRecord>();
        record->id = attack.id;
        record->generation = heat.generation;
        record->heat = 10;
        const float speed = 24;
        projectiles.push_back({next_id++, player, horizontal * (speed / distance),
            0.75f * (1 + 0.15f * range_upgrades), 0.12f, heat.tier() == 4 ? 15.0f : 10.0f,
            record, player_height + muzzle_height, speed * rise / distance, true});
        cooldown = 0.28f;
    }

    void Simulation::start_attack(bool heavy)
    {
        const int tier = heat.tier();
        const float range[] = {1, 1.25f, 1.4f, 1.6f, 2};
        attack = {};
        attack.id = next_id++;
        attack.direction = aim;
        attack.radius = (heavy ? 2.6f : 1.8f) * range[tier] * (1 + 0.15f * range_upgrades);
        attack.angle = heavy ? 130.0f : 100.0f;
        attack.damage = (heavy ? 22.0f : 10.0f) * (tier == 4 ? 1.5f : 1.0f);
        attack.delay = heavy ? 0.18f : 0.0f;
        attack.pending = true;
        attack.tier = tier;
        attack.record = std::make_shared<AttackRecord>();
        attack.record->id = attack.id;
        attack.record->generation = heat.generation;
        attack.record->heat = heavy ? 20.0f : 10.0f;
        cooldown = heavy ? 0.8f : 0.35f;
    }

    void Simulation::burst(Vec position, int count)
    {
        for (int i = 0; i < count && fragments.size() < 128; ++i)
        {
            const float angle = i * 2 * pi / count;
            fragments.push_back({next_id++, position, {std::sin(angle) * 2.5f, std::cos(angle) * 2.5f}, 0.45f});
        }
    }

    void Simulation::damage_enemy(Enemy &enemy, float damage, const std::shared_ptr<AttackRecord> &record)
    {
        if (enemy.hp <= 0)
            return;
        if (record)
        {
            if (std::find(record->hit_ids.begin(), record->hit_ids.end(), enemy.id) != record->hit_ids.end())
                return;
            record->hit_ids.push_back(enemy.id);
            if (!record->charged)
            {
                record->charged = true;
                heat.gain(record->heat, record->generation);
            }
        }
        enemy.hp = std::max(0.0f, enemy.hp - damage);
        enemy.flash = 0.14f;
        ++hits;
        burst(enemy.position, enemy.hp <= 0 ? 8 : 3);
        if (enemy.hp <= 0)
        {
            ++kills;
            if (enemy.kind == 3 || enemy.kind == 4)
            {
                drops.push_back({enemy.id, enemy.kind == 3 ? GearKind::Cannon : GearKind::Shield, enemy.position});
            }
        }
    }

    const GearDrop *Simulation::nearby_drop() const
    {
        const GearDrop *nearest = nullptr;
        float range = 1.5f;
        for (const auto &drop : drops)
        {
            const float distance = (drop.position - player).length();
            if (distance <= range && !wall_between(player, drop.position))
            {
                nearest = &drop;
                range = distance;
            }
        }
        return nearest;
    }

    void Simulation::update_gear(const Input &input, float delta)
    {
        gear_delay = std::max(0.0f, gear_delay - delta);
        guard_time = std::max(0.0f, guard_time - delta);
        if (input.pickup)
        {
            const auto *drop = nearby_drop();
            if (drop)
            {
                gear = drop->kind;
                drops.erase(drops.begin() + (drop - drops.data()));
                int &rank = gear == GearKind::Cannon ? cannon_rank : shield_rank;
                rank = std::min(2, rank + 1);
                charges = gear == GearKind::Cannon ? 3 : 2;
                guard_time = 0;
                guard_hits = 0;
                return;
            }
        }
        if (!input.use_gear || charges <= 0 || gear_delay > 0 || dashing_this_tick || attack.pending)
        {
            return;
        }
        if (gear == GearKind::Shield)
        {
            if (guard_time > 0)
            {
                return;
            }
            guard_time = 0.9f;
            guard_hits = shield_rank;
        }
        else if (gear == GearKind::Cannon)
        {
            const int shots = cannon_rank == 2 ? 3 : 1;
            if (projectiles.size() + shots > 256)
            {
                return;
            }
            auto volley = std::make_shared<AttackRecord>();
            volley->charged = true; // Friendly volley, no heat gain; one hit per enemy.
            for (int i = 0; i < shots; ++i)
            {
                const float angle = (i - shots / 2) * pi / 12;
                const Vec velocity = aim * (12 * std::cos(angle)) + Vec{-aim.z, aim.x} * (12 * std::sin(angle));
                projectiles.push_back({next_id++, player, velocity, 0.85f, 0.16f, 16, volley});
            }
        }
        --charges;
        gear_delay = 0.25f;
    }

    void Simulation::damage_player(float damage)
    {
        if (dashing_this_tick || hurt_left > 0 || finished)
            return;
        hp = std::max(0.0f, hp - damage);
        hurt_left = 0.45f;
        if (hp <= 0)
            finished = true;
    }

    void Simulation::resolve_attack()
    {
        slash = {player, attack.direction, attack.radius, attack.angle, 0.14f};
        for (Enemy &enemy : enemies)
        {
            if (enemy.hp > 0 && in_sector(enemy.position - player, attack.direction, attack.radius, attack.angle) &&
                !wall_between(player, enemy.position))
            {
                damage_enemy(enemy, attack.damage, attack.record);
            }
        }
        for (auto &object : environment)
        {
            const Vec target = (object.kind != EnvironmentKind::Pipe) ? object.position + Vec{
                std::clamp(player.x - object.position.x, -object.half_size.x, object.half_size.x),
                std::clamp(player.z - object.position.z, -object.half_size.z, object.half_size.z)} : object.position;
            if (in_sector(target - player, attack.direction, attack.radius, attack.angle) &&
                !wall_between(player, target, 0, object.id))
                damage_environment(object, attack.damage, attack.record);
        }
        std::vector<CellPosition> struck;
        const auto lo = DungeonGrid::world_cell(player.x - attack.radius, 0, player.z - attack.radius);
        const auto hi = DungeonGrid::world_cell(player.x + attack.radius, 1.2f, player.z + attack.radius);
        for (const auto p : dungeon.occupied(lo, hi))
        {
            if (dungeon.get(p).kind != VoxelKind::Stone)
                continue;
            const Vec target{p.x + 0.5f, p.z + 0.5f};
            const auto hit = dungeon.sweep({player.x, 0.65f, player.z}, {target.x, 0.65f, target.z}, {0, 0, 0});
            if (in_sector(target - player, attack.direction, attack.radius + 0.5f, attack.angle) &&
                (hit.fraction > 1 || (hit.cell.x == p.x && hit.cell.z == p.z)))
                struck.push_back(p);
        }
        // Collect before applying damage: one strike cannot tunnel through a newly opened front layer.
        for (const auto p : struck)
            damage_voxel(p, attack.damage, attack.record);
        if (!struck.empty())
            warn_unsupported();
        if (attack.tier >= 3 && attack.record->heat == 20)
        {
            for (auto &projectile : projectiles)
            {
                if (!projectile.record && projectile.life > 0 &&
                    in_sector(projectile.position - player, attack.direction, attack.radius, attack.angle) &&
                    !wall_between(player, projectile.position))
                {
                    projectile.life = 0;
                    ++broken_bullets;
                    burst(projectile.position, 3);
                }
            }
        }
        if (attack.tier >= 2 && projectiles.size() < 256)
        {
            projectiles.push_back({next_id++, player, attack.direction * 12, 0.5f,
                attack.tier == 4 ? 0.65f : 0.4f, attack.damage * 0.7f, attack.record});
        }
        attack.pending = false;
    }

    void Simulation::start_barrage(Enemy &enemy, int index)
    {
        enemy.slam = false;
        enemy.warning = true;
        enemy.direction = (player - enemy.position).normalized();
        enemy.lock_barrage_height(player_height, (player - enemy.position).length());
        enemy.barrage_index = index;
        enemy.barrage_step = 0;
        enemy.timer = current_barrage(enemy).steps.front().delay;
    }

    void Simulation::preview_barrage(int index)
    {
        if (!in_boss_room() || finished || enemies.empty() || index < 0 || index >= barrage_count())
        {
            return;
        }
        projectiles.erase(std::remove_if(projectiles.begin(), projectiles.end(), [](const Projectile &shot)
        {
            return !shot.record;
        }), projectiles.end());
        start_barrage(enemies.front(), index);
    }

    bool Simulation::fire_barrage_step(Enemy &enemy)
    {
        const auto &pattern = current_barrage(enemy);
        const auto &step = pattern.steps[enemy.barrage_step];
        for (const auto &shot : step.shots)
        {
            if (projectiles.size() >= 256)
            {
                break;
            }
            auto projectile = barrage_bolt(enemy, pattern, step, shot);
            projectile.id = next_id++;
            projectiles.push_back(projectile);
        }
        if (enemy.barrage_step + 1 < static_cast<int>(pattern.steps.size()))
        {
            ++enemy.barrage_step;
            enemy.timer += pattern.steps[enemy.barrage_step].delay;
            return true;
        }
        return false;
    }

    void Simulation::update_warden(Enemy &enemy)
    {
        if (enemy.timer > 0)
        {
            return;
        }
        const Vec toward = player - enemy.position;
        if (!enemy.warning)
        {
            if (!enemy.slam && player_height < 0.45f && toward.length() <= warden_slam_radius)
            {
                enemy.slam = true;
                enemy.warning = true;
                enemy.direction = toward.normalized();
                enemy.timer = warden_slam_windup;
            }
            else
            {
                start_barrage(enemy, (enemy.barrage_index + 1) % barrage_count());
            }
            return;
        }
        if (enemy.slam)
        {
            burst(enemy.position, 12);
            if (toward.length() <= warden_slam_radius && player_height < 0.45f &&
                !wall_between(enemy.position, player))
            {
                damage_player(22);
            }
        }
        else
        {
            if (fire_barrage_step(enemy))
            {
                return;
            }
        }
        enemy.warning = false;
        enemy.timer = enemy.slam ? 1.65f : current_barrage(enemy).recovery;
    }

    void Simulation::update_enemies(float delta)
    {
        for (auto &enemy : enemies)
        {
            if (enemy.kind == 0 || enemy.hp <= 0)
                continue;
            enemy.timer -= delta;
            if (enemy.kind == warden_kind)
            {
                update_warden(enemy);
                continue;
            }
            const Vec toward = player - enemy.position;
            if (enemy.charge_left > 0)
            {
                const Vec start = enemy.position;
                const Vec displacement = enemy.direction * (10 * std::min(delta, enemy.charge_left));
                enemy.position = move_body(enemy.position, displacement, enemy.radius);
                if ((enemy.position - start - displacement).length() > 0.01f)
                    enemy.charge_left = 0;
                if (!enemy.charge_hit && segment_distance(player, start, enemy.position) <= 1.05f &&
                    !wall_between(start, player))
                {
                    damage_player(20);
                    enemy.charge_hit = true;
                }
                enemy.charge_left = std::max(0.0f, enemy.charge_left - delta);
                if (enemy.charge_left == 0)
                    enemy.timer = 1.4f;
            }
            else if (enemy.warning)
            {
                if (enemy.timer <= 0)
                {
                    if (enemy.kind == 1)
                    {
                        if (in_sector(player - enemy.position, enemy.direction, 1.6f, 110) &&
                            !wall_between(enemy.position, player))
                            damage_player(8);
                    }
                    else if (enemy.kind == 4)
                    {
                        enemy.charge_left = 0.6f;
                        enemy.charge_hit = false;
                    }
                    else
                    {
                        if (fire_barrage_step(enemy))
                        {
                            continue;
                        }
                    }
                    enemy.warning = false;
                    enemy.timer = enemy.kind == 1 ? 0.9f : enemy.kind == 4 ? 2.0f : current_barrage(enemy).recovery;
                }
            }
            else if (enemy.timer <= 0 && (enemy.kind == 2 || enemy.kind == 3 ||
                (toward.length() < (enemy.kind == 4 ? 7.0f : 1.5f) && !wall_between(enemy.position, player))))
            {
                enemy.warning = true;
                enemy.direction = toward.normalized();
                if (enemy.kind == 2 || enemy.kind == 3)
                {
                    enemy.lock_barrage_height(player_height, toward.length());
                    enemy.barrage_step = 0;
                    if (enemy.kind == 2)
                    {
                        enemy.direction = {0, 1};
                    }
                    enemy.timer = current_barrage(enemy).steps.front().delay;
                }
                else
                {
                    enemy.timer = enemy.kind == 1 ? 0.25f : 0.7f;
                }
            }
            else if ((enemy.kind == 1 || enemy.kind == 4) && toward.length() > 1.05f)
            {
                enemy.position = move_body(enemy.position, steer(enemy, player) *
                    ((enemy.kind == 4 ? 1.2f : 2.1f) * delta), enemy.radius);
                enemy.direction = toward.normalized();
            }
            else if (enemy.kind == 3)
            {
                const float speed = toward.length() > 6 ? 1.4f : toward.length() < 4 ? -1.4f : 0;
                enemy.position = move_body(enemy.position, steer(enemy, player) * (speed * delta), enemy.radius);
                enemy.direction = toward.normalized();
            }
        }
        for (size_t i = 0; i < enemies.size(); ++i)
        {
            auto &a = enemies[i];
            if (a.hp <= 0 || a.kind == 0)
                continue;
            for (size_t j = i + 1; j < enemies.size(); ++j)
            {
                auto &b = enemies[j];
                Vec apart = a.position - b.position;
                const float distance = apart.length();
                const float separation = a.radius + b.radius + 0.15f;
                if (b.hp > 0 && distance < separation)
                {
                    const Vec offset = (distance > 0.001f ? apart.normalized() : Vec{1, 0}) * ((separation - distance) * 0.5f);
                    if (!a.warning && a.charge_left == 0)
                        a.position = move_body(a.position, offset, a.radius);
                    if (!b.warning && b.charge_left == 0)
                        b.position = move_body(b.position, offset * -1, b.radius);
                }
            }
            a.position = constrain_walls(a.position, a.radius);
        }
    }

    void Simulation::update_projectiles(float delta, Vec old_player)
    {
        for (auto &projectile : projectiles)
        {
            if (projectile.life <= 0)
                continue;
            const Vec start = projectile.position;
            const Vec end = start + advance_bolt(projectile.velocity, projectile.turn_degrees_per_second,
                std::min(delta, projectile.life));
            const float end_height = projectile.height + projectile.vertical_speed * std::min(delta, projectile.life);
            const float travel = std::min(delta, projectile.life) / delta;
            float nearest = 2;
            EnvironmentObject *obstacle = nullptr;
            Enemy *first = nullptr;
            const auto voxel_hit = dungeon.sweep({start.x, projectile.height, start.z}, {end.x, end_height, end.z},
                {projectile.radius, projectile.radius, projectile.radius}, 0, projectile.gun_round || !projectile.record);
            bool hit_voxel = false;
            for (auto &object : environment)
            {
                if ((projectile.gun_round || !projectile.record) && object.kind == EnvironmentKind::Pillar)
                {
                    continue; // The 3D voxel hit below identifies the pillar and its owner.
                }
                float t = 2;
                if (object.blocking())
                    t = wall_entry(start, end, object, projectile.radius, projectile.height, end_height);
                else if (object.kind == EnvironmentKind::Pipe && object.state < EnvironmentState::Warning && projectile.record)
                    t = circle_entry(start, end, object.position, projectile.radius + 0.4f);
                if (t < nearest)
                {
                    nearest = t;
                    obstacle = &object;
                }
            }
            if (voxel_hit.fraction < nearest)
            {
                nearest = voxel_hit.fraction;
                hit_voxel = true;
                obstacle = nullptr;
            }
            if (projectile.record)
            {
                for (auto &enemy : enemies)
                {
                    const auto &ids = projectile.record->hit_ids;
                    if (enemy.hp <= 0 || std::find(ids.begin(), ids.end(), enemy.id) != ids.end())
                        continue;
                    const float t = enemy_entry(start, end, projectile.height, end_height, projectile.radius, enemy);
                    if (t < nearest)
                    {
                        first = &enemy;
                        obstacle = nullptr;
                        hit_voxel = false;
                        nearest = t;
                    }
                }
                if (first)
                {
                    damage_enemy(*first, projectile.damage, projectile.record);
                    projectile.life = 0;
                }
            }
            else if (body_entry(start - old_player, end - (old_player + (player - old_player) * travel),
                projectile.height - previous_height, end_height - (previous_height + (player_height - previous_height) * travel),
                projectile.radius, {}, 0.35f, 1.2f) < nearest)
            {
                if (guard_time > 0 && !dashing_this_tick && hurt_left <= 0 &&
                    aim.dot(projectile.velocity.normalized()) < -0.5f)
                {
                    burst(player, 4);
                    if (--guard_hits == 0)
                    {
                        guard_time = 0;
                    }
                }
                else
                {
                    damage_player(projectile.damage);
                }
                projectile.life = 0;
                obstacle = nullptr;
                hit_voxel = false;
            }
            if (obstacle)
            {
                damage_environment(*obstacle, projectile.damage, projectile.record);
                projectile.life = 0;
            }
            if (hit_voxel)
            {
                const auto cell = voxel_hit.static_box >= 0 ? DungeonCell{} : dungeon.get(voxel_hit.cell);
                if (cell.kind == VoxelKind::Pillar)
                {
                    for (auto &object : environment)
                    {
                        if (object.id == cell.owner)
                        {
                            damage_environment(object, projectile.damage, projectile.record);
                            break;
                        }
                    }
                }
                else if (cell.kind == VoxelKind::Stone)
                {
                    damage_voxel(voxel_hit.cell, projectile.damage, projectile.record);
                    warn_unsupported();
                }
                projectile.life = 0;
            }
            projectile.position = end;
            projectile.height = end_height;
            projectile.life -= delta;
            if (std::abs(end.x) > floor_half_size() || std::abs(end.z) > floor_half_size())
                projectile.life = 0;
        }
        projectiles.erase(std::remove_if(projectiles.begin(), projectiles.end(),
            [](const Projectile &p)
            {
                return p.life <= 0;
            }), projectiles.end());
    }

    void Simulation::tick(float delta, const Input &input)
    {
        if (!std::isfinite(delta) || delta <= 0 || delta > 0.1f || finished)
            return;
        if (choosing_upgrade)
        {
            if (input.upgrade < 1 || input.upgrade > 3)
                return;
            if ((input.upgrade == 1 && range_upgrades == 3) ||
                (input.upgrade == 2 && cooling_upgrades == 4) ||
                (input.upgrade == 3 && overdrive_upgrades == 3))
                return;
            if (input.upgrade == 1)
                range_upgrades = std::min(3, range_upgrades + 1);
            else if (input.upgrade == 2)
                cooling_upgrades = std::min(4, cooling_upgrades + 1);
            else
                overdrive_upgrades = std::min(3, overdrive_upgrades + 1);
            heat.cooling_duration = 4.0f - cooling_upgrades * 0.5f;
            heat.overdrive_duration = 5.0f + overdrive_upgrades;
            hp = std::min(100.0f, hp + 20);
            ++wave;
            choosing_upgrade = false;
            spawn_wave();
            return;
        }
        elapsed += delta;
        heat.tick(delta);
        hurt_left = std::max(0.0f, hurt_left - delta);
        vent_flash = std::max(0.0f, vent_flash - delta);
        cooldown = std::max(0.0f, cooldown - delta);
        dash_cooldown = std::max(0.0f, dash_cooldown - delta);
        slash.life = std::max(0.0f, slash.life - delta);
        for (Enemy &enemy : enemies)
        {
            enemy.previous_position = enemy.position;
            enemy.flash = std::max(0.0f, enemy.flash - delta);
        }
        for (auto &fragment : fragments)
        {
            fragment.life -= delta;
            fragment.position = fragment.position + fragment.velocity * delta;
        }
        fragments.erase(std::remove_if(fragments.begin(), fragments.end(),
            [](const Fragment &f)
            {
                return f.life <= 0;
            }), fragments.end());
        if (input.aim.length() > 0.01f)
            aim = input.aim.normalized();
        if (input.overdrive)
            heat.overdrive();
        if (input.vent && !attack.pending && heat.vent())
        {
            vent_position = player;
            vent_flash = vent_effect_duration;
            cooldown = std::max(cooldown, 0.35f);
            for (auto &enemy : enemies)
            {
                if ((enemy.position - player).length() <= vent_radius && !wall_between(player, enemy.position))
                    damage_enemy(enemy, 28, nullptr);
            }
        }
        if (input.dodge && dash_cooldown <= 0 && !attack.pending)
        {
            dash_direction = input.move.length() > 0.01f ? input.move.normalized() : aim;
            dash_left = 0.2f;
            dash_cooldown = 0.9f;
        }
        const float dash_time = std::min(dash_left, delta);
        dashing_this_tick = dash_time > 0;
        const Vec old_player = player;
        advance_relics(delta);
        const bool grounded = standing();
        if (grounded && !pulling)
        {
            anchor_spent = false;
        }
        censer_cooling = std::max(0.0f, censer_cooling - delta);
        boosting = input.boost && !grounded && !pulling && !dashing_this_tick && censer_cooling == 0;
        if (boosting)
        {
            censer_heat = std::min(100.0f, censer_heat + 80 * delta);
            jump_speed = std::max(jump_speed, 0.2f);
            if (censer_heat >= 100)
            {
                censer_cooling = 2.5f;
                boosting = false;
            }
        }
        else
        {
            censer_heat = std::max(0.0f, censer_heat - (censer_cooling > 0 ? 40 : 30) * delta);
        }
        if (dashing_this_tick)
        {
            pulling = false;
            recoil_left = 0;
        }
        else if (input.grapple && !pulling && !hauling)
        {
            swing_velocity = {};
            const auto hit = trace_wire(input.wire_target, wire_anchor);
            if (hit.fraction <= 1)
            {
                if (input.haul)
                {
                    if (hit.static_box < 0)
                    {
                        start_haul(hit.cell);
                    }
                }
                else
                {
                    wire_cell = hit.cell;
                    wire_static_box = hit.static_box;
                    pulling = true;
                    jump_speed = 0;
                    recoil_left = 0;
                }
            }
            else if (!input.haul && !grounded && (player_height < 0 || input.empty_sight))
            {
                start_air_anchor();
            }
        }
        if (pulling)
        {
            previous_height = player_height;
            pull_wire(delta, input);
        }
        else
        {
            update_jump(input.jump, delta);
            const Vec stride = boosting ? aim * 11 : input.move.normalized() * 5;
            move_player(dash_direction * (15.0f * dash_time) + stride * (delta - dash_time) +
                recoil_direction * (10 * std::min(delta, recoil_left)));
            recoil_left = std::max(0.0f, recoil_left - delta);
        }
        dash_left = std::max(0.0f, dash_left - delta);
        update_gear(input, delta);
        update_environment(delta);
        update_dungeon(delta);
        if (cooldown <= 0 && dash_time == 0 && !finished && input.fire)
        {
            fire_round(input.fire_target);
        }
        else if (cooldown <= 0 && dash_time == 0 && !finished && (input.light || input.heavy))
            start_attack(input.heavy);
        if (attack.pending)
        {
            attack.delay -= delta;
            if (attack.delay <= 0)
                resolve_attack();
        }
        update_enemies(delta);
        update_projectiles(delta, old_player);
        update_falling_blocks(delta, old_player);
        if (finished || (pulling && wire_static_box < 0 && !dungeon.get(wire_cell).solid()))
        {
            pulling = false;
        }
        if (!training)
        {
            enemies.erase(std::remove_if(enemies.begin(), enemies.end(),
                [](const Enemy &enemy)
                {
                    return enemy.hp <= 0;
                }), enemies.end());
            if (enemies.empty() && !finished)
            {
                pulling = false;
                if (in_boss_room())
                {
                    won = true;
                    finished = true;
                }
                else
                {
                    choosing_upgrade = true;
                    projectiles.clear();
                    fragments.clear();
                    attack = {};
                    slash = {};
                    cooldown = 0;
                    dash_left = 0;
                    dash_cooldown = 0;
                    hurt_left = 0;
                    vent_flash = 0;
                }
            }
        }
        if (air_anchor && !pulling)
        {
            dungeon.set(wire_cell, {});
            air_anchor = false;
        }
        if (finished || choosing_upgrade)
        {
            boosting = false;
        }
    }
}
