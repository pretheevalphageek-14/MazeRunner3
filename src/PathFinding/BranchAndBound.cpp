#include "BranchAndBound.h"
#include <queue>
#include <cmath>
#include <limits>

struct Node {
    int bound;              // Lower bound = g + h (priority for min-heap)
    int g;                  // Exact cost so far (steps taken from start)
    Point pos;
    std::vector<Point> path;

    bool operator>(const Node& other) const {
        return bound > other.bound;
    }
};

int manhattanDistance(Point a, Point b) {
    return std::abs(a.r - b.r) + std::abs(a.c - b.c);
}

SearchResult findPathBranchAndBound(
    const std::vector<std::vector<int>>& grid,
    Point start,
    Point target
) {
    SearchResult result;
    if (grid.empty() || grid[0].empty()) return result;

    int rows = static_cast<int>(grid.size());
    int cols = static_cast<int>(grid[0].size());

    // Guard against out-of-bounds start/target
    if (start.r < 0 || start.r >= rows || start.c < 0 || start.c >= cols ||
        target.r < 0 || target.r >= rows || target.c < 0 || target.c >= cols) {
        return result;
    }

    std::priority_queue<Node, std::vector<Node>, std::greater<Node>> pq;
    std::vector<std::vector<int>> bestCostToNode(
        rows, std::vector<int>(cols, std::numeric_limits<int>::max())
    );
    int bestSolutionCost = std::numeric_limits<int>::max();

    // Directions: Up, Right, Down, Left
    const int dr[] = {-1, 0, 1, 0};
    const int dc[] = {0, 1, 0, -1};

    bestCostToNode[start.r][start.c] = 0;
    pq.push({manhattanDistance(start, target), 0, start, {start}});

    while (!pq.empty()) {
        Node curr = pq.top();
        pq.pop();

        // PRUNE: This branch can never beat the best complete path already found
        if (curr.bound >= bestSolutionCost) {
            result.prunedCells.push_back(curr.pos);
            continue;
        }

        result.exploredCells.push_back(curr.pos);

        // Goal check: Update best complete path
        if (curr.pos == target) {
            if (curr.g < bestSolutionCost) {
                bestSolutionCost = curr.g;
                result.path = curr.path;
            }
            continue;
        }

        // Branch to valid neighbors
        for (int i = 0; i < 4; ++i) {
            int nr = curr.pos.r + dr[i];
            int nc = curr.pos.c + dc[i];

            if (nr < 0 || nr >= rows || nc < 0 || nc >= cols) continue;
            if (grid[nr][nc] == 1 || grid[nr][nc] == 3) continue; // Wall or barrier

            int new_g = curr.g + 1;
            int new_bound = new_g + manhattanDistance({nr, nc}, target);

            if (new_g < bestCostToNode[nr][nc] && new_bound < bestSolutionCost) {
                bestCostToNode[nr][nc] = new_g;
                std::vector<Point> nextPath = curr.path;
                nextPath.push_back({nr, nc});
                pq.push({new_bound, new_g, {nr, nc}, nextPath});
            } else {
                result.prunedCells.push_back({nr, nc});
            }
        }
    }
    return result;
    
}
