#pragma once

#include "AiTypes.h"
#include "Maze.h"
#include "Types.h"

#include <array>
#include <cstddef>
#include <cstdint>

namespace mr {

inline constexpr std::size_t kMaxRunners = 2;
inline constexpr std::size_t kMaxCatchers = 4;

struct Runner {
    std::uint8_t id = 0; // 0 = P1 (WASD), 1 = P2 (Arrow keys)
    Vec2 pos{};          // Continuous world position in tile units (tile center = c + 0.5, r + 0.5)
    GridCoord tile{};
    Direction dir = Direction::None;
    Direction bufferedDir = Direction::None;
    float speedTilesPerSec = 5.5f;
    int score = 0;
    int pelletsCollected = 0;
    bool alive = true;
};

struct Catcher {
    std::uint8_t id = 0; // 0..3
    Vec2 pos{};
    GridCoord tile{};
    Direction dir = Direction::None;
    GridCoord targetTile{};
    float speedTilesPerSec = 4.6f;
    bool active = true;
};

// Single snapshot struct passed to IRenderer, Member 4's rule/benchmark evaluators,
// and Review 2's LAN packet serializer.
struct GameState {
    std::uint64_t tick = 0;
    double elapsedSeconds = 0.0;

    Maze maze;
    std::array<Runner, kMaxRunners> runners{};
    std::array<Catcher, kMaxCatchers> catchers{};

    bool paused = false;
    bool debugOverlayEnabled = false;

    AiBenchmarkMetrics aiMetrics{};
    std::array<CatcherPlan, kMaxCatchers> catcherPlans{};
};

} // namespace mr
