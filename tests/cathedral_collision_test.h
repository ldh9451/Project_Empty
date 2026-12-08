#pragma once

void cathedral_collision_tests()
{
    using namespace meltdown;
    Simulation game;
    game.reset(true);
    game.set_test_geometry({{{-2, 0, -4}, {2, 4, -3}}});
    game.enemies.clear();
    check(game.environment.empty() && game.falling_blocks.empty(), "Static test map replaces default obstacles");
    Input input;
    input.move = {0, -1};
    for (int i = 0; i < 120; ++i)
    {
        game.tick(1.0f / 60, input);
    }
    check(game.player.z >= -2.551f && game.player.z < -2.4f, "Player cannot walk through a static stone proxy");
    game.player = {};
    input = {};
    input.grapple = input.chain_held = true;
    input.wire_target = {0, 2.5f, -3};
    game.tick(1.0f / 60, input);
    check(game.pulling && game.wire_static_box == 0 && game.player_height > 0, "Static surface starts native grapple");
    input.grapple = false;
    for (int i = 0; i < 8; ++i)
    {
        game.tick(1.0f / 60, input);
    }
    check(game.player_height > 0.5f && game.player.z > -2.551f, "Grapple persists and respects body collision");
    game.reset(true);
    check(game.dungeon.static_boxes.empty() && game.environment.size() == 4, "Default restart has no test geometry");
    game.set_test_geometry({{{-1, 0, -1}, {1, 0.2f, 0}}, {{-1, 0, -2}, {1, 0.4f, -1}},
        {{-1, 0, -3}, {1, 0.6f, -2}}});
    game.enemies.clear();
    game.player = {0, 1};
    input = {};
    input.move = {0, -1};
    for (int i = 0; i < 34; ++i)
    {
        game.tick(1.0f / 60, input);
    }
    check(game.player.z < -1.7f && game.player_height >= 0.59f, "Authored steps climb without changing voxel jump rules");
    game.reset(true);
    game.set_test_geometry({{{-1, 1.5f, -1}, {1, 1.7f, 1}}});
    game.enemies.clear();
    input = {};
    input.jump = true;
    game.tick(1.0f / 60, input);
    input.jump = false;
    float peak = 0;
    for (int i = 0; i < 60; ++i)
    {
        game.tick(1.0f / 60, input);
        peak = std::max(peak, game.player_height);
    }
    check(peak <= 0.301f && game.player_height == 0, "Jump hits bridge underside and returns to floor");
    game.player_height = 3;
    for (int i = 0; i < 60; ++i)
    {
        game.tick(1.0f / 60, {});
    }
    check(std::abs(game.player_height - 1.7f) < 0.001f, "Landing uses exact static deck height");
    game.reset(true);
    game.set_test_geometry({{{-1, 0, -1}, {1, 2, -0.5f}}});
    const float hp = game.enemies.front().hp;
    input = {};
    input.fire = true;
    input.fire_target = {0, 0.65f, -2};
    for (int i = 0; i < 90; ++i)
    {
        game.tick(1.0f / 60, input);
    }
    check(game.enemies.front().hp == hp && game.dungeon.static_boxes.size() == 1,
        "Static architecture blocks bullets and cannot be destroyed");
}
