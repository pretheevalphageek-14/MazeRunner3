#pragma once

#include "AiTypes.h"

#include <vector>

namespace mr {

// Interchangeable pathfinding contract so Backtracking, Branch & Bound, or future solvers
// plug into CatcherCoordinator and Engine without modifying the simulation or render loop.
class ISolver {
public:
    virtual ~ISolver() = default;

    virtual const char* name() const noexcept = 0;
    virtual SolverMode mode() const noexcept = 0;

    // Grid convention: 0 = walkable, 1 = wall, 2 = pellet, 3 = temporary barrier.
    virtual PathResult findPath(
        const std::vector<std::vector<int>>& grid,
        GridCoord start,
        GridCoord target
    ) const = 0;
};

} // namespace mr
