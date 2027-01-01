#pragma once

#include "GameState.h"
#include "ISolver.h"
#include "InputBuffer.h"

#include <array>
#include <cstdint>
#include <memory>

namespace mr {

struct LevelConfig {
    Maze maze;
    std::array<GridCoord, kMaxRunners> runnerSpawns{};
    std::array<GridCoord, kMaxCatchers> catcherSpawns{};
    float runnerSpeedTilesPerSec = 5.5f;
    float catcherSpeedTilesPerSec = 4.6f;
};

// Fixed-timestep (60 Hz) simulation engine, completely decoupled from rendering.
class Engine {
public:
    static constexpr double kFixedDtSeconds = 1.0 / 60.0;
    static constexpr std::uint32_t kDefaultAiReplanIntervalTicks = 6; // 10 Hz AI replan

    explicit Engine(LevelConfig initialLevel);

    void reset(const LevelConfig& level);
    void resetCurrentLevel();

    void registerSolver(SolverMode mode, std::shared_ptr<const ISolver> solver);
    void setSolverMode(SolverMode mode);
    void toggleSolverMode();

    void setDebugOverlayEnabled(bool enabled) noexcept { m_state.debugOverlayEnabled = enabled; }
    void toggleDebugOverlay() noexcept { m_state.debugOverlayEnabled = !m_state.debugOverlayEnabled; }

    void setAiReplanIntervalTicks(std::uint32_t ticks) noexcept;

    void stepFixed(InputBuffer& inputBuffer);
    void runAiPlanning();

    const GameState& state() const noexcept { return m_state; }
    GameState& mutableState() noexcept { return m_state; }

private:
    void applyActions(InputBuffer& inputBuffer);
    void updateRunners(InputBuffer& inputBuffer, float dt);
    void updateCatchers(float dt);
    void collectPellets();

    static void stepTileAlignedEntity(
        Vec2& pos,
        GridCoord& tile,
        Direction& dir,
        Direction desiredDir,
        float speedTilesPerSec,
        float dt,
        const Maze& maze,
        bool& outConsumedDesired
    );

    static Direction directionBetweenAdjacent(GridCoord from, GridCoord to, const Maze& maze) noexcept;

    LevelConfig m_initialLevel;
    GameState m_state;
    std::shared_ptr<const ISolver> m_backtrackingSolver;
    std::shared_ptr<const ISolver> m_branchAndBoundSolver;
    std::uint32_t m_aiReplanIntervalTicks = kDefaultAiReplanIntervalTicks;
};

} // namespace mr
