#include "../../Include/BacktrackingSolver.h"

#include <chrono>
#include <cstddef>
#include <vector>

namespace mr {
namespace {

bool isBlockedTile(int cellValue) noexcept {
    return cellValue == 1 || cellValue == 3;
}

bool inGridBounds(const std::vector<std::vector<int>>& grid, GridCoord p) noexcept {
    const int rows = static_cast<int>(grid.size());
    const int cols = rows > 0 ? static_cast<int>(grid[0].size()) : 0;
    return p.r >= 0 && p.r < rows && p.c >= 0 && p.c < cols;
}

bool dfsBacktrack(
    const std::vector<std::vector<int>>& grid,
    int r,
    int c,
    GridCoord target,
    std::vector<std::vector<bool>>& visited,
    std::vector<GridCoord>& path,
    std::vector<GridCoord>& explored
) {
    const int rows = static_cast<int>(grid.size());
    const int cols = static_cast<int>(grid[0].size());

    if (r < 0 || r >= rows || c < 0 || c >= cols) {
        return false;
    }
    const auto ur = static_cast<std::size_t>(r);
    const auto uc = static_cast<std::size_t>(c);
    if (isBlockedTile(grid[ur][uc]) || visited[ur][uc]) {
        return false;
    }

    visited[ur][uc] = true;
    path.push_back({r, c});
    explored.push_back({r, c});

    if (r == target.r && c == target.c) {
        return true;
    }

    constexpr int dr[4] = {-1, 1, 0, 0};
    constexpr int dc[4] = {0, 0, -1, 1};
    for (int i = 0; i < 4; ++i) {
        if (dfsBacktrack(grid, r + dr[i], c + dc[i], target, visited, path, explored)) {
            return true;
        }
    }

    path.pop_back();
    return false;
}

} // namespace

PathResult BacktrackingSolver::findPath(
    const std::vector<std::vector<int>>& grid,
    GridCoord start,
    GridCoord target
) const {
    return findPathBacktracking(grid, start, target);
}

PathResult findPathBacktracking(
    const std::vector<std::vector<int>>& grid,
    GridCoord start,
    GridCoord target
) {
    PathResult result;
    if (grid.empty() || grid[0].empty()) {
        return result;
    }
    if (!inGridBounds(grid, start) || !inGridBounds(grid, target)) {
        return result;
    }
    if (isBlockedTile(grid[static_cast<std::size_t>(start.r)][static_cast<std::size_t>(start.c)]) ||
        isBlockedTile(grid[static_cast<std::size_t>(target.r)][static_cast<std::size_t>(target.c)])) {
        return result;
    }

    const auto rows = grid.size();
    const auto cols = grid[0].size();
    std::vector<std::vector<bool>> visited(rows, std::vector<bool>(cols, false));

    const auto startTime = std::chrono::steady_clock::now();
    result.found = dfsBacktrack(grid, start.r, start.c, target, visited, result.path, result.exploredCells);
    const auto endTime = std::chrono::steady_clock::now();

    result.nodesExpanded = result.exploredCells.size();
    result.timeMs = std::chrono::duration<double, std::milli>(endTime - startTime).count();
    return result;
}

} // namespace mr
