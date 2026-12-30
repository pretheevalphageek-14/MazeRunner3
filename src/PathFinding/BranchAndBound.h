#pragma once
#include <vector>

struct Point {
    int r, c;
    bool operator==(const Point& other) const {
        return r == other.r && c == other.c;
    }
    bool operator!=(const Point& other) const {
        return !(*this == other);
    }
    bool operator<(const Point& other) const {
        return (r != other.r) ? (r < other.r) : (c < other.c);
    }
};

struct SearchResult {
    std::vector<Point> path;           // Optimal shortest path
    std::vector<Point> exploredCells;  // Cells actually expanded (for debug overlay)
    std::vector<Point> prunedCells;    // Cells/branches cut off by the bound
};

// Heuristic (Lower Bound): Manhattan distance between two grid tiles
int manhattanDistance(Point a, Point b);

// Grid convention: 0 = open, 1 = wall, 2 = pellet, 3 = temporary barrier
SearchResult findPathBranchAndBound(
    const std::vector<std::vector<int>>& grid,
    Point start,
    Point target
);