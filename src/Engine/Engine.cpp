#include "../Include/Engine.h"

#include "../Include/CatcherCoordinator.h"

#include <algorithm>
#include <cmath>
#include <vector>

namespace mr {
namespace {

constexpr float kCornerSnapTolerance = 0.18f;
constexpr int kPelletScorePoints = 10;

float signedAxisOffsetFromCenter(Vec2 pos, Vec2 center, Direction dir) noexcept {
    switch (dir) {
        case Direction::Right: return pos.x - center.x;
        case Direction::Left:  return center.x - pos.x;
        case Direction::Down:  return pos.y - center.y;
        case Direction::Up:    return center.y - pos.y;
        case Direction::None:
        default:               return 0.0f;
    }
}

Vec2 lockCrossAxisToCenter(Vec2 pos, Vec2 center, Direction dir) noexcept {
    if (isHorizontal(dir)) {
        pos.y = center.y;
    } else if (isVertical(dir)) {
        pos.x = center.x;
    }
    return pos;
}

} // namespace

Engine::Engine(LevelConfig initialLevel)
    : m_initialLevel(std::move(initialLevel)) {
    reset(m_initialLevel);
}

void Engine::reset(const LevelConfig& level) {
    m_initialLevel = level;
    const bool preserveDebug = m_state.debugOverlayEnabled;
    const SolverMode preserveSolver = m_state.aiMetrics.activeSolver;

    m_state = GameState{};
    m_state.maze = level.maze;
    m_state.debugOverlayEnabled = preserveDebug;
    m_state.aiMetrics.activeSolver = preserveSolver;

    for (std::size_t i = 0; i < kMaxRunners; ++i) {
        Runner& r = m_state.runners[i];
        r.id = static_cast<std::uint8_t>(i);
        r.tile = level.runnerSpawns[i];
        r.pos = Maze::tileCenter(r.tile);
        r.dir = Direction::None;
        r.bufferedDir = Direction::None;
        r.speedTilesPerSec = level.runnerSpeedTilesPerSec;
        r.score = 0;
        r.pelletsCollected = 0;
        r.alive = true;
    }

    for (std::size_t i = 0; i < kMaxCatchers; ++i) {
        Catcher& c = m_state.catchers[i];
        c.id = static_cast<std::uint8_t>(i);
        c.tile = level.catcherSpawns[i];
        c.pos = Maze::tileCenter(c.tile);
        c.dir = Direction::None;
        c.targetTile = c.tile;
        c.speedTilesPerSec = level.catcherSpeedTilesPerSec;
        c.active = true;
    }
}

void Engine::resetCurrentLevel() {
    reset(m_initialLevel);
    runAiPlanning();
}

void Engine::registerSolver(SolverMode mode, std::shared_ptr<const ISolver> solver) {
    if (mode == SolverMode::Backtracking) {
        m_backtrackingSolver = std::move(solver);
    } else {
        m_branchAndBoundSolver = std::move(solver);
    }
}

void Engine::setSolverMode(SolverMode mode) {
    if (m_state.aiMetrics.activeSolver != mode) {
        m_state.aiMetrics.activeSolver = mode;
        runAiPlanning();
    }
}

void Engine::toggleSolverMode() {
    const SolverMode next = (m_state.aiMetrics.activeSolver == SolverMode::BranchAndBound)
        ? SolverMode::Backtracking
        : SolverMode::BranchAndBound;
    setSolverMode(next);
}

void Engine::setAiReplanIntervalTicks(std::uint32_t ticks) noexcept {
    m_aiReplanIntervalTicks = std::max<std::uint32_t>(1u, ticks);
}

void Engine::stepFixed(InputBuffer& inputBuffer) {
    applyActions(inputBuffer);

    if (m_state.paused) {
        inputBuffer.advanceTick();
        return;
    }

    constexpr float dt = static_cast<float>(kFixedDtSeconds);
    ++m_state.tick;
    m_state.elapsedSeconds = static_cast<double>(m_state.tick) * kFixedDtSeconds;

    updateRunners(inputBuffer, dt);
    collectPellets();

    if (m_state.tick == 1 || (m_state.tick % m_aiReplanIntervalTicks) == 0) {
        runAiPlanning();
    }
    updateCatchers(dt);

    inputBuffer.advanceTick();
}

void Engine::applyActions(InputBuffer& inputBuffer) {
    if (inputBuffer.consumeAction(EngineAction::ToggleDebugOverlay)) {
        toggleDebugOverlay();
    }
    if (inputBuffer.consumeAction(EngineAction::ToggleSolverMode)) {
        toggleSolverMode();
    }
    if (inputBuffer.consumeAction(EngineAction::TogglePause)) {
        m_state.paused = !m_state.paused;
    }
    if (inputBuffer.consumeAction(EngineAction::ResetMatch)) {
        resetCurrentLevel();
    }
}

void Engine::updateRunners(InputBuffer& inputBuffer, float dt) {
    for (std::size_t i = 0; i < kMaxRunners; ++i) {
        Runner& runner = m_state.runners[i];
        if (!runner.alive) {
            continue;
        }

        const Direction buffered = inputBuffer.peekDirection(i);
        runner.bufferedDir = buffered;

        bool consumed = false;
        stepTileAlignedEntity(
            runner.pos,
            runner.tile,
            runner.dir,
            buffered,
            runner.speedTilesPerSec,
            dt,
            m_state.maze,
            consumed
        );

        if (consumed) {
            inputBuffer.consumeDirection(i);
            runner.bufferedDir = Direction::None;
        }
    }
}

void Engine::collectPellets() {
    for (std::size_t i = 0; i < kMaxRunners; ++i) {
        Runner& runner = m_state.runners[i];
        if (!runner.alive) {
            continue;
        }
        if (m_state.maze.consumePellet(runner.tile)) {
            ++runner.pelletsCollected;
            runner.score += kPelletScorePoints;
        }
    }
}

void Engine::runAiPlanning() {
    const std::shared_ptr<const ISolver>& solver =
        (m_state.aiMetrics.activeSolver == SolverMode::Backtracking)
            ? m_backtrackingSolver
            : m_branchAndBoundSolver;

    m_state.aiMetrics.totalSolveTimeMs = 0.0;
    m_state.aiMetrics.totalExploredCells = 0;
    m_state.aiMetrics.totalPrunedCells = 0;
    m_state.aiMetrics.totalPathLength = 0;
    m_state.aiMetrics.lastSolveTick = m_state.tick;

    if (!solver || m_state.maze.empty()) {
        for (auto& plan : m_state.catcherPlans) {
            plan = CatcherPlan{};
        }
        return;
    }

    std::vector<GridCoord> catcherCoords;
    catcherCoords.reserve(kMaxCatchers);
    for (const auto& c : m_state.catchers) {
        catcherCoords.push_back(c.tile);
    }

    std::vector<RunnerAgentView> runnerViews;
    runnerViews.reserve(kMaxRunners);
    for (const auto& r : m_state.runners) {
        runnerViews.push_back(RunnerAgentView{r.tile, directionDelta(r.dir), r.alive});
    }

    const std::vector<CatcherPlan> plans = coordinateCatchers(
        *solver,
        m_state.maze.rawGrid(),
        catcherCoords,
        runnerViews,
        3
    );

    for (std::size_t i = 0; i < kMaxCatchers; ++i) {
        if (i < plans.size()) {
            m_state.catcherPlans[i] = plans[i];
            m_state.catchers[i].targetTile = plans[i].assignedTarget;
            m_state.aiMetrics.totalSolveTimeMs += plans[i].search.timeMs;
            m_state.aiMetrics.totalExploredCells += plans[i].search.exploredCells.size();
            m_state.aiMetrics.totalPrunedCells += plans[i].search.prunedCells.size();
            m_state.aiMetrics.totalPathLength += plans[i].search.path.size();
        } else {
            m_state.catcherPlans[i] = CatcherPlan{static_cast<int>(i), m_state.catchers[i].tile, {}};
        }
    }
}

void Engine::updateCatchers(float dt) {
    for (std::size_t i = 0; i < kMaxCatchers; ++i) {
        Catcher& catcher = m_state.catchers[i];
        if (!catcher.active) {
            continue;
        }

        Direction desired = Direction::None;
        const auto& path = m_state.catcherPlans[i].search.path;
        for (std::size_t k = 0; k + 1 < path.size(); ++k) {
            if (path[k] == catcher.tile) {
                desired = directionBetweenAdjacent(path[k], path[k + 1], m_state.maze);
                break;
            }
        }

        bool consumed = false;
        stepTileAlignedEntity(
            catcher.pos,
            catcher.tile,
            catcher.dir,
            desired,
            catcher.speedTilesPerSec,
            dt,
            m_state.maze,
            consumed
        );
    }
}

void Engine::stepTileAlignedEntity(
    Vec2& pos,
    GridCoord& tile,
    Direction& dir,
    Direction desiredDir,
    float speedTilesPerSec,
    float dt,
    const Maze& maze,
    bool& outConsumedDesired
) {
    outConsumedDesired = false;
    if (maze.empty() || speedTilesPerSec <= 0.0f || dt <= 0.0f) {
        return;
    }

    pos = maze.wrapWorldPos(pos);
    tile = maze.worldToTile(pos);
    Vec2 center = Maze::tileCenter(tile);

    if (desiredDir != Direction::None && dir != Direction::None && isOpposite(desiredDir, dir)) {
        const float signedOffset = signedAxisOffsetFromCenter(pos, center, dir);
        GridCoord reverseNext{};
        if (signedOffset > 0.0001f || maze.tryStep(tile, desiredDir, reverseNext)) {
            dir = desiredDir;
            outConsumedDesired = true;
        }
    }

    if (dir == Direction::None) {
        pos = center;
        if (desiredDir != Direction::None) {
            GridCoord next{};
            if (maze.tryStep(tile, desiredDir, next)) {
                dir = desiredDir;
                outConsumedDesired = true;
            }
        }
        if (dir == Direction::None) {
            return;
        }
    }

    if (desiredDir != Direction::None && desiredDir != dir && !isOpposite(desiredDir, dir)) {
        const float signedOffset = signedAxisOffsetFromCenter(pos, center, dir);
        if (signedOffset > 0.0f && signedOffset <= kCornerSnapTolerance) {
            GridCoord turnNext{};
            if (maze.tryStep(tile, desiredDir, turnNext)) {
                pos = center;
                dir = desiredDir;
                outConsumedDesired = true;
            }
        }
    }

    float remaining = speedTilesPerSec * dt;
    for (int iter = 0; iter < 2 && remaining > 0.0f && dir != Direction::None; ++iter) {
        tile = maze.worldToTile(pos);
        center = Maze::tileCenter(tile);

        const float distToCenter = -signedAxisOffsetFromCenter(pos, center, dir);

        if (distToCenter > 1e-5f) {
            if (remaining < distToCenter) {
                pos = lockCrossAxisToCenter(pos + directionVec(dir) * remaining, center, dir);
                remaining = 0.0f;
                break;
            }

            pos = center;
            remaining -= distToCenter;

            if (desiredDir != Direction::None && desiredDir != dir) {
                GridCoord turnNext{};
                if (maze.tryStep(tile, desiredDir, turnNext)) {
                    dir = desiredDir;
                    outConsumedDesired = true;
                    continue;
                }
            }

            GridCoord aheadNext{};
            if (!maze.tryStep(tile, dir, aheadNext)) {
                dir = Direction::None;
                remaining = 0.0f;
                break;
            }
        } else {
            if (std::abs(distToCenter) <= 1e-5f && desiredDir != Direction::None && desiredDir != dir) {
                GridCoord turnNext{};
                if (maze.tryStep(tile, desiredDir, turnNext)) {
                    pos = center;
                    dir = desiredDir;
                    outConsumedDesired = true;
                }
            }

            GridCoord aheadNext{};
            if (!maze.tryStep(tile, dir, aheadNext)) {
                pos = center;
                dir = Direction::None;
                remaining = 0.0f;
                break;
            }

            pos = lockCrossAxisToCenter(pos + directionVec(dir) * remaining, center, dir);
            pos = maze.wrapWorldPos(pos);
            tile = maze.worldToTile(pos);
            remaining = 0.0f;
        }
    }
}

Direction Engine::directionBetweenAdjacent(GridCoord from, GridCoord to, const Maze& maze) noexcept {
    if (from == to) {
        return Direction::None;
    }
    constexpr Direction dirs[4] = {Direction::Up, Direction::Down, Direction::Left, Direction::Right};
    for (Direction d : dirs) {
        GridCoord next{};
        if (maze.tryStep(from, d, next) && next == to) {
            return d;
        }
    }
    return Direction::None;
}

} // namespace mr
