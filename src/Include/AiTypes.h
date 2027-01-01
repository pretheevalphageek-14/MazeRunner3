#pragma once

#include "Types.h"

#include <cstddef>
#include <cstdint>
#include <vector>

namespace mr {

enum class SolverMode : std::uint8_t {
    Backtracking = 0,
    BranchAndBound = 1
};

constexpr const char* toString(SolverMode mode) noexcept {
    switch (mode) {
        case SolverMode::Backtracking:   return "Backtracking";
        case SolverMode::BranchAndBound: return "Branch & Bound";
        default:                         return "Unknown";
    }
}

// Unified AI search output consumed by Engine, debug overlay, and Member 4 benchmarks.
struct PathResult {
    std::vector<GridCoord> path;          // Optimal/selected path from start to target (inclusive)
    std::vector<GridCoord> exploredCells; // Cells expanded/visited during search
    std::vector<GridCoord> prunedCells;   // Cells/branches pruned by lower bound (B&B)
    double timeMs = 0.0;                  // Wall-clock solve duration in milliseconds
    std::size_t nodesExpanded = 0;        // Total expanded nodes
    bool found = false;                   // True if target was reached
};

// Lightweight runner view passed to CatcherCoordinator without coupling to Engine internals.
struct RunnerAgentView {
    GridCoord pos{};
    GridCoord dir{}; // {-1,0} Up, {1,0} Down, {0,-1} Left, {0,1} Right, {0,0} Idle
    bool alive = true;
};

struct CatcherPlan {
    int catcherIndex = 0;
    GridCoord assignedTarget{};
    PathResult search;
};

struct AiBenchmarkMetrics {
    SolverMode activeSolver = SolverMode::BranchAndBound;
    double totalSolveTimeMs = 0.0;
    std::size_t totalExploredCells = 0;
    std::size_t totalPrunedCells = 0;
    std::size_t totalPathLength = 0;
    std::uint64_t lastSolveTick = 0;
};

} // namespace mr
