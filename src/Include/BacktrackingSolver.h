#pragma once

#include "ISolver.h"

namespace mr {

// Depth-First Backtracking pathfinder.
class BacktrackingSolver final : public ISolver {
public:
    const char* name() const noexcept override { return "Backtracking"; }
    SolverMode mode() const noexcept override { return SolverMode::Backtracking; }

    PathResult findPath(
        const std::vector<std::vector<int>>& grid,
        GridCoord start,
        GridCoord target
    ) const override;
};

PathResult findPathBacktracking(
    const std::vector<std::vector<int>>& grid,
    GridCoord start,
    GridCoord target
);

} // namespace mr
