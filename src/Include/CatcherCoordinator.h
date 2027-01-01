#pragma once

#include "AiTypes.h"
#include "ISolver.h"

#include <vector>

namespace mr {

// Coordinates 4 catchers against 2 runners using any interchangeable ISolver:
//   - Catcher 0 -> Direct chase on Runner 0
//   - Catcher 1 -> Ambush ahead of Runner 0
//   - Catcher 2 -> Direct chase on Runner 1
//   - Catcher 3 -> Ambush ahead of Runner 1
std::vector<CatcherPlan> coordinateCatchers(
    const ISolver& solver,
    const std::vector<std::vector<int>>& grid,
    const std::vector<GridCoord>& catchers,
    const std::vector<RunnerAgentView>& runners,
    int ambushSteps = 3
);

} // namespace mr
