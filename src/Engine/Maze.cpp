#include "../Include/Maze.h"

#include <algorithm>
#include <cmath>
#include <utility>

namespace mr {

Maze::Maze(std::vector<std::vector<int>> grid)
    : m_grid(std::move(grid)) {
    m_rows = static_cast<int>(m_grid.size());
    m_cols = (m_rows > 0) ? static_cast<int>(m_grid[0].size()) : 0;

    for (auto& row : m_grid) {
        if (static_cast<int>(row.size()) != m_cols) {
            row.resize(static_cast<std::size_t>(m_cols), static_cast<int>(TileType::Wall));
        }
    }

    recountPellets();
}

Maze Maze::fromGrid(std::vector<std::vector<int>> grid) {
    return Maze(std::move(grid));
}

bool Maze::inBounds(GridCoord tile) const noexcept {
    return tile.r >= 0 && tile.r < m_rows && tile.c >= 0 && tile.c < m_cols;
}

TileType Maze::at(GridCoord tile) const noexcept {
    if (!inBounds(tile)) {
        return TileType::Wall;
    }
    const int v = m_grid[static_cast<std::size_t>(tile.r)][static_cast<std::size_t>(tile.c)];
    switch (v) {
        case 0:  return TileType::Walkable;
        case 2:  return TileType::Pellet;
        case 3:  return TileType::Barrier;
        case 1:
        default: return TileType::Wall;
    }
}

int Maze::rawAt(GridCoord tile) const noexcept {
    if (!inBounds(tile)) {
        return static_cast<int>(TileType::Wall);
    }
    return m_grid[static_cast<std::size_t>(tile.r)][static_cast<std::size_t>(tile.c)];
}

bool Maze::isWalkable(GridCoord tile) const noexcept {
    return inBounds(tile) && isPassableInt(rawAt(tile));
}

bool Maze::isTunnelRow(int r) const noexcept {
    if (r < 0 || r >= m_rows || m_cols < 2) {
        return false;
    }
    return isPassableInt(m_grid[static_cast<std::size_t>(r)][0]) &&
           isPassableInt(m_grid[static_cast<std::size_t>(r)][static_cast<std::size_t>(m_cols - 1)]);
}

bool Maze::isTunnelCol(int c) const noexcept {
    if (c < 0 || c >= m_cols || m_rows < 2) {
        return false;
    }
    return isPassableInt(m_grid[0][static_cast<std::size_t>(c)]) &&
           isPassableInt(m_grid[static_cast<std::size_t>(m_rows - 1)][static_cast<std::size_t>(c)]);
}

bool Maze::tryStep(GridCoord from, Direction dir, GridCoord& outNext) const noexcept {
    if (dir == Direction::None || !inBounds(from)) {
        return false;
    }

    const GridCoord delta = directionDelta(dir);
    GridCoord next{from.r + delta.r, from.c + delta.c};

    if (next.c < 0 || next.c >= m_cols) {
        if (!isTunnelRow(from.r)) {
            return false;
        }
        next.c = (next.c + m_cols) % m_cols;
    }

    if (next.r < 0 || next.r >= m_rows) {
        if (!isTunnelCol(from.c)) {
            return false;
        }
        next.r = (next.r + m_rows) % m_rows;
    }

    if (!isWalkable(next)) {
        return false;
    }

    outNext = next;
    return true;
}

Vec2 Maze::wrapWorldPos(Vec2 pos) const noexcept {
    if (empty()) {
        return pos;
    }

    const float width = static_cast<float>(m_cols);
    const float height = static_cast<float>(m_rows);

    const int row = std::clamp(static_cast<int>(std::floor(pos.y)), 0, m_rows - 1);
    const int col = std::clamp(static_cast<int>(std::floor(pos.x)), 0, m_cols - 1);

    if (isTunnelRow(row)) {
        while (pos.x < 0.0f) pos.x += width;
        while (pos.x >= width) pos.x -= width;
    } else {
        pos.x = std::clamp(pos.x, 0.5f, width - 0.5f);
    }

    if (isTunnelCol(col)) {
        while (pos.y < 0.0f) pos.y += height;
        while (pos.y >= height) pos.y -= height;
    } else {
        pos.y = std::clamp(pos.y, 0.5f, height - 0.5f);
    }

    return pos;
}

GridCoord Maze::worldToTile(Vec2 pos) const noexcept {
    if (empty()) {
        return {0, 0};
    }
    const Vec2 wrapped = wrapWorldPos(pos);
    const int r = std::clamp(static_cast<int>(std::floor(wrapped.y)), 0, m_rows - 1);
    const int c = std::clamp(static_cast<int>(std::floor(wrapped.x)), 0, m_cols - 1);
    return {r, c};
}

void Maze::setTile(GridCoord tile, TileType type) {
    if (!inBounds(tile)) {
        return;
    }
    const TileType prev = at(tile);
    if (prev == type) {
        return;
    }
    if (prev == TileType::Pellet) {
        m_remainingPellets = std::max(0, m_remainingPellets - 1);
    }
    if (type == TileType::Pellet) {
        ++m_remainingPellets;
        ++m_totalPellets;
    }
    m_grid[static_cast<std::size_t>(tile.r)][static_cast<std::size_t>(tile.c)] = static_cast<int>(type);
}

bool Maze::consumePellet(GridCoord tile) {
    if (!inBounds(tile) || at(tile) != TileType::Pellet) {
        return false;
    }
    m_grid[static_cast<std::size_t>(tile.r)][static_cast<std::size_t>(tile.c)] =
        static_cast<int>(TileType::Walkable);
    m_remainingPellets = std::max(0, m_remainingPellets - 1);
    return true;
}

void Maze::recountPellets() noexcept {
    m_totalPellets = 0;
    for (int r = 0; r < m_rows; ++r) {
        for (int c = 0; c < m_cols; ++c) {
            if (m_grid[static_cast<std::size_t>(r)][static_cast<std::size_t>(c)] ==
                static_cast<int>(TileType::Pellet)) {
                ++m_totalPellets;
            }
        }
    }
    m_remainingPellets = m_totalPellets;
}

} // namespace mr
