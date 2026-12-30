#include <vector>
#pragma once

struct Point {
    int r ,c;
    bool operator == (const Point& other) const{
        return r == other.r && c == other.c ;

    }
};

struct PathResult {
    std::vector<Point> path;
    std::vector<Point> explored;
    double time_ms = 0.0;

};

PathResult findPathBacktracking(const std::vector<std::vector<int>>& grid,Point start,Point target);