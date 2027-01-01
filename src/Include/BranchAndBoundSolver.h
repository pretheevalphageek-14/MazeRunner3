#pragma once

#include "ISolver.h"

namespace mr {

// Lower-bound Manhattan Branch & Bound pathfinder.
class BranchAndBoundSolver final : public ISolver {
public:
    const char* name() const noexcept override { return "Branch & Bound"; }
    SolverMode mode() const noexcept override { return SolverMode::BranchAndBound; }

    PathResult findPath(
        const std::vector<std::vector<int>>& grid,
        GridCoord start,
        GridCoord target
    ) const override;
};

int manhattanDistance(GridCoord a, GridCoord b) noexcept;

PathResult findPathBranchAndBound(
    const std::vector<std::vector<int>>& grid,
    GridCoord start,
    GridCoord target
);

} // namespace mr
