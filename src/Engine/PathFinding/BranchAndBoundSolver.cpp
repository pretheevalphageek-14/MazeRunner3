#include "../../Include/BranchAndBoundSolver.h"

#include <algorithm>
#include <chrono>
#include <cmath>
#include <cstddef>
#include <functional>
#include <limits>
#include <queue>
#include <vector>

namespace mr {
namespace {

struct BnBNode {
    int bound = 0;
    int g = 0;
    GridCoord pos{};

    bool operator>(const BnBNode& other) const noexcept {
        return bound > other.bound;
    }
};

bool isBlockedTile(int cellValue) noexcept {
    return cellValue == 1 || cellValue == 3;
}

std::vector<GridCoord> reconstructPath(
    const std::vector<std::vector<GridCoord>>& parent,
    GridCoord start,
    GridCoord target
) {
    std::vector<GridCoord> path;
    GridCoord cur = target;
    while (cur != start) {
        path.push_back(cur);
        cur = parent[static_cast<std::size_t>(cur.r)][static_cast<std::size_t>(cur.c)];
        if (cur.r < 0 || cur.c < 0) {
            return {};
        }
    }
    path.push_back(start);
    std::reverse(path.begin(), path.end());
    return path;
}

} // namespace

int manhattanDistance(GridCoord a, GridCoord b) noexcept {
    return std::abs(a.r - b.r) + std::abs(a.c - b.c);
}

PathResult BranchAndBoundSolver::findPath(
    const std::vector<std::vector<int>>& grid,
    GridCoord start,
    GridCoord target
) const {
    return findPathBranchAndBound(grid, start, target);
}

PathResult findPathBranchAndBound(
    const std::vector<std::vector<int>>& grid,
    GridCoord start,
    GridCoord target
) {
    PathResult result;
    if (grid.empty() || grid[0].empty()) {
        return result;
    }

    const int rows = static_cast<int>(grid.size());
    const int cols = static_cast<int>(grid[0].size());

    if (start.r < 0 || start.r >= rows || start.c < 0 || start.c >= cols ||
        target.r < 0 || target.r >= rows || target.c < 0 || target.c >= cols) {
        return result;
    }
    if (isBlockedTile(grid[static_cast<std::size_t>(start.r)][static_cast<std::size_t>(start.c)]) ||
        isBlockedTile(grid[static_cast<std::size_t>(target.r)][static_cast<std::size_t>(target.c)])) {
        return result;
    }

    const auto startTime = std::chrono::steady_clock::now();

    constexpr int kInf = std::numeric_limits<int>::max();
    std::priority_queue<BnBNode, std::vector<BnBNode>, std::greater<BnBNode>> pq;
    std::vector<std::vector<int>> bestCostToNode(
        static_cast<std::size_t>(rows),
        std::vector<int>(static_cast<std::size_t>(cols), kInf)
    );
    std::vector<std::vector<GridCoord>> parent(
        static_cast<std::size_t>(rows),
        std::vector<GridCoord>(static_cast<std::size_t>(cols), {-1, -1})
    );

    int bestSolutionCost = kInf;

    constexpr int dr[4] = {-1, 0, 1, 0};
    constexpr int dc[4] = {0, 1, 0, -1};

    bestCostToNode[static_cast<std::size_t>(start.r)][static_cast<std::size_t>(start.c)] = 0;
    pq.push({manhattanDistance(start, target), 0, start});

    while (!pq.empty()) {
        const BnBNode curr = pq.top();
        pq.pop();

        const auto cr = static_cast<std::size_t>(curr.pos.r);
        const auto cc = static_cast<std::size_t>(curr.pos.c);

        if (curr.g > bestCostToNode[cr][cc] || curr.bound >= bestSolutionCost) {
            result.prunedCells.push_back(curr.pos);
            continue;
        }

        result.exploredCells.push_back(curr.pos);

        if (curr.pos == target) {
            if (curr.g < bestSolutionCost) {
                bestSolutionCost = curr.g;
                result.path = reconstructPath(parent, start, target);
                result.found = !result.path.empty();
            }
            continue;
        }

        for (int i = 0; i < 4; ++i) {
            const int nr = curr.pos.r + dr[i];
            const int nc = curr.pos.c + dc[i];

            if (nr < 0 || nr >= rows || nc < 0 || nc >= cols) {
                continue;
            }
            const auto unr = static_cast<std::size_t>(nr);
            const auto unc = static_cast<std::size_t>(nc);
            if (isBlockedTile(grid[unr][unc])) {
                continue;
            }

            const int newG = curr.g + 1;
            const int newBound = newG + manhattanDistance({nr, nc}, target);

            if (newG < bestCostToNode[unr][unc] && newBound < bestSolutionCost) {
                bestCostToNode[unr][unc] = newG;
                parent[unr][unc] = curr.pos;
                pq.push({newBound, newG, {nr, nc}});
            } else {
                result.prunedCells.push_back({nr, nc});
            }
        }
    }

    const auto endTime = std::chrono::steady_clock::now();
    result.nodesExpanded = result.exploredCells.size();
    result.timeMs = std::chrono::duration<double, std::milli>(endTime - startTime).count();
    return result;
}

} // namespace mr
