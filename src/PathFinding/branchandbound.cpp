#include <iostream>
#include <vector>
#include <queue>
#include <cmath>
#include <limits>
#include <algorithm>
#include <set>

using namespace std;

struct Point {
    int r, c;
    bool operator==(const Point& other) const {
        return r == other.r && c == other.c;
    }
    bool operator<(const Point& other) const {
        return (r != other.r) ? (r < other.r) : (c < other.c);
    }
};

struct Node {
    int bound;              // Lower bound = g + h (priority for min-heap)
    int g;                  // Exact cost so far (steps taken from start)
    Point pos;
    vector<Point> path;

    // Min-heap comparator (smallest bound pops first)
    bool operator>(const Node& other) const {
        return bound > other.bound;
    }
};

struct SearchResult {
    vector<Point> path;           // Optimal shortest path
    vector<Point> exploredCells;  // Cells actually expanded (for debug overlay)
    vector<Point> prunedCells;    // Cells/branches cut off by the bound
};

// Heuristic (Lower Bound): Manhattan distance between two grid tiles
int manhattan(Point a, Point b) {
    return abs(a.r - b.r) + abs(a.c - b.c);
}

// Grid convention: 0 = open, 1 = wall, 2 = pellet, 3 = temporary barrier
SearchResult findPathBranchAndBound(const vector<vector<int>>& grid, Point start, Point target) {
    int rows = grid.size();
    int cols = grid[0].size();
    SearchResult result;

    // Min-heap priority queue ordered by lowest bound
    priority_queue<Node, vector<Node>, greater<Node>> pq;

    // Track minimum known cost (g) to reach each cell
    vector<vector<int>> bestCostToNode(rows, vector<int>(cols, numeric_limits<int>::max()));
    int bestSolutionCost = numeric_limits<int>::max();

    // Directions: Up, Right, Down, Left
    int dr[] = {-1, 0, 1, 0};
    int dc[] = {0, 1, 0, -1};

    bestCostToNode[start.r][start.c] = 0;
    pq.push({manhattan(start, target), 0, start, {start}});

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
            int new_bound = new_g + manhattan({nr, nc}, target);

            // Branch only if cheaper than previous visit AND promising under current bound
            if (new_g < bestCostToNode[nr][nc] && new_bound < bestSolutionCost) {
                bestCostToNode[nr][nc] = new_g;
                vector<Point> nextPath = curr.path;
                nextPath.push_back({nr, nc});
                pq.push({new_bound, new_g, {nr, nc}, nextPath});
            } else {
                result.prunedCells.push_back({nr, nc});
            }
        }
    }

    return result;
}

// Helper to print the maze with the winning path marked as '*'
void printMazeWithResult(const vector<vector<int>>& grid, const SearchResult& res, Point start, Point target) {
    set<Point> pathSet(res.path.begin(), res.path.end());

    for (int r = 0; r < (int)grid.size(); ++r) {
        for (int c = 0; c < (int)grid[0].size(); ++c) {
            Point p{r, c};
            if (p == start) cout << "C ";       // Catcher
            else if (p == target) cout << "R "; // Runner
            else if (pathSet.count(p)) cout << "* ";
            else if (grid[r][c] == 1) cout << "# ";
            else cout << ". ";
        }
        cout << "\n";
    }
}

int main() {
    // 0 = path, 1 = wall, 2 = pellet
    vector<vector<int>> maze = {
        {1, 1, 1, 1, 1, 1, 1, 1, 1},
        {1, 0, 0, 0, 1, 0, 0, 0, 1},
        {1, 0, 1, 0, 1, 0, 1, 0, 1},
        {1, 0, 1, 0, 0, 0, 1, 0, 1},
        {1, 0, 0, 0, 1, 0, 0, 0, 1},
        {1, 1, 1, 1, 1, 1, 1, 1, 1}
    };

    Point catcher = {1, 1};
    Point runner  = {1, 7};

    SearchResult res = findPathBranchAndBound(maze, catcher, runner);

    cout << "=== Branch & Bound Pathfinding ===\n";
    printMazeWithResult(maze, res, catcher, runner);
    cout << "\nPath length:    " << (res.path.empty() ? 0 : res.path.size() - 1) << " steps\n";
    cout << "Nodes explored: " << res.exploredCells.size() << "\n";
    cout << "Nodes pruned:   " << res.prunedCells.size() << "\n";

    return 0;
}