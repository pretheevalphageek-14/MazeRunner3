#include "../../Include/CatcherCoordinator.h"

#include <cstddef>

namespace mr {
namespace {

GridCoord computeAmbushTile(
    const std::vector<std::vector<int>>& grid,
    const RunnerAgentView& runner,
    int steps
) {
    if (runner.dir.r == 0 && runner.dir.c == 0) {
        return runner.pos;
    }

    const int rows = static_cast<int>(grid.size());
    const int cols = static_cast<int>(grid[0].size());
    GridCoord best = runner.pos;

    for (int s = 1; s <= steps; ++s) {
        const int nr = runner.pos.r + runner.dir.r * s;
        const int nc = runner.pos.c + runner.dir.c * s;

        if (nr < 0 || nr >= rows || nc < 0 || nc >= cols) {
            break;
        }
        const int cell = grid[static_cast<std::size_t>(nr)][static_cast<std::size_t>(nc)];
        if (cell == 1 || cell == 3) {
            break;
        }
        best = {nr, nc};
    }

    return best;
}

} // namespace

std::vector<CatcherPlan> coordinateCatchers(
    const ISolver& solver,
    const std::vector<std::vector<int>>& grid,
    const std::vector<GridCoord>& catchers,
    const std::vector<RunnerAgentView>& runners,
    int ambushSteps
) {
    std::vector<CatcherPlan> plans;
    if (grid.empty() || grid[0].empty() || catchers.empty() || runners.empty()) {
        return plans;
    }

    plans.reserve(catchers.size());

    for (std::size_t i = 0; i < catchers.size(); ++i) {
        const RunnerAgentView& assignedRunner = runners[(i / 2) % runners.size()];
        const bool isAmbushCatcher = (i % 2 == 1);

        const GridCoord target = isAmbushCatcher
            ? computeAmbushTile(grid, assignedRunner, ambushSteps)
            : assignedRunner.pos;

        PathResult result = solver.findPath(grid, catchers[i], target);
        plans.push_back({static_cast<int>(i), target, std::move(result)});
    }

    return plans;
}

} // namespace mr
