#pragma once
#include "BranchAndBound.h"
#include <vector>

struct RunnerState {
    Point pos;
    Point dir; // Movement direction: e.g. {-1,0} Up, {1,0} Down, {0,-1} Left, {0,1} Right, {0,0} Idle
};

struct CatcherPlan {
    int catcherIndex;
    Point assignedTarget;
    SearchResult search;
};

// Coordinates 4 catchers against 2 runners using Branch & Bound:
//   - Catcher 0 -> Direct chase on Runner 0
//   - Catcher 1 -> Ambush ahead of Runner 0
//   - Catcher 2 -> Direct chase on Runner 1
//   - Catcher 3 -> Ambush ahead of Runner 1
std::vector<CatcherPlan> coordinateCatchers(
    const std::vector<std::vector<int>>& grid,
    const std::vector<Point>& catchers,
    const std::vector<RunnerState>& runners,
    int ambushSteps = 3
);