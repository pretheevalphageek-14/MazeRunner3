#include <vector>
#include <chrono>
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

bool dfs(const std::vector<std::vector<int>>& grid,int r, int c, Point target,std::vector<std::vector<bool>>& visited,std::vector<Point>& path,std::vector<Point>& explored){
    int rows = grid.size() ,cols = grid[0].size();

    if (r < 0 || r >= rows || c < 0 || c >= cols || grid[r][c] == 1 || visited[r][c]) {
        return false;
    }

    visited[r][c] = true;
    path.push_back({r, c});
    explored.push_back({r, c});

    if (r == target.r && c == target.c) {
        return true;
    }

    int dr[4] = {-1, 1, 0, 0};
    int dc[4] = {0, 0, -1, 1};
    for (int i = 0; i < 4; ++i) {
        if (dfs(grid, r + dr[i], c + dc[i], target, visited, path, explored)) {
            return true;
        }
    }

    path.pop_back();
    return false;
}



PathResult findPathBacktracking(const std::vector<std::vector<int>>& grid,
                                Point start,
                                Point target) {
    PathResult result;

    if (grid.empty() || grid[0].empty()) {
        return result;
    }

    int rows = grid.size();
    int cols = grid[0].size();

    // Create a 2D visited grid filled with false
    std::vector<std::vector<bool>> visited(rows, std::vector<bool>(cols, false));

    auto startTime = std::chrono::high_resolution_clock::now();

    dfs(grid, start.r, start.c, target, visited, result.path, result.explored);

    auto endTime = std::chrono::high_resolution_clock::now();
    std::chrono::duration<double, std::milli> elapsed = endTime - startTime;
    result.time_ms = elapsed.count();

    return result;
}