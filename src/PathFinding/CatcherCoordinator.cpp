#include "CatcherCoordinator.h"

namespace {
    // Picks a valid open tile up to `steps` ahead of the runner's movement direction.
    // Falls back to the runner's current tile if the ahead tile is blocked or out of bounds.
    Point computeAmbushTile(
        const std::vector<std::vector<int>>& grid,
        const RunnerState& runner,
        int steps
    ) {
        if (runner.dir.r == 0 && runner.dir.c == 0) {
            return runner.pos;
        }

        int rows = static_cast<int>(grid.size());
        int cols = static_cast<int>(grid[0].size());
        Point best = runner.pos;

        for (int s = 1; s <= steps; ++s) {
            int nr = runner.pos.r + runner.dir.r * s;
            int nc = runner.pos.c + runner.dir.c * s;

            if (nr < 0 || nr >= rows || nc < 0 || nc >= cols) break;
            if (grid[nr][nc] == 1 || grid[nr][nc] == 3) break;

            best = {nr, nc};
        }

        return best;
    }
}

std::vector<CatcherPlan> coordinateCatchers(
    const std::vector<std::vector<int>>& grid,
    const std::vector<Point>& catchers,
    const std::vector<RunnerState>& runners,
    int ambushSteps
) {
    std::vector<CatcherPlan> plans;
    if (grid.empty() || grid[0].empty() || catchers.empty() || runners.empty()) {
        return plans;
    }

    for (size_t i = 0; i < catchers.size(); ++i) 
    {
        // Split catchers across available runners (0,1 -> Runner 0; 2,3 -> Runner 1)
        const RunnerState& assignedRunner = runners[(i / 2) % runners.size()];
        bool isAmbushCatcher = (i % 2 == 1);

        Point target = isAmbushCatcher
            ? computeAmbushTile(grid, assignedRunner, ambushSteps)
            : assignedRunner.pos;

        SearchResult result = findPathBranchAndBound(grid, catchers[i], target);

        plans.push_back({static_cast<int>(i), target, result});
    }

    return plans;
}