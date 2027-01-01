#pragma once

#include "Types.h"

#include <cstdint>
#include <vector>

namespace mr {

// Grid convention shared across engine, rendering, and AI solvers:
//   0 = Walkable empty corridor
//   1 = Solid wall
//   2 = Walkable corridor containing a pellet
//   3 = Optional temporary barrier (blocks movement & AI pathing)
enum class TileType : std::uint8_t {
    Walkable = 0,
    Wall     = 1,
    Pellet   = 2,
    Barrier  = 3
};

class Maze {
public:
    Maze() = default;
    explicit Maze(std::vector<std::vector<int>> grid);

    static Maze fromGrid(std::vector<std::vector<int>> grid);

    int rows() const noexcept { return m_rows; }
    int cols() const noexcept { return m_cols; }
    bool empty() const noexcept { return m_rows == 0 || m_cols == 0; }

    bool inBounds(GridCoord tile) const noexcept;
    TileType at(GridCoord tile) const noexcept;
    int rawAt(GridCoord tile) const noexcept;

    bool isWalkable(GridCoord tile) const noexcept;
    bool isTunnelRow(int r) const noexcept;
    bool isTunnelCol(int c) const noexcept;

    bool tryStep(GridCoord from, Direction dir, GridCoord& outNext) const noexcept;
    Vec2 wrapWorldPos(Vec2 pos) const noexcept;
    GridCoord worldToTile(Vec2 pos) const noexcept;

    static constexpr Vec2 tileCenter(GridCoord tile) noexcept {
        return {static_cast<float>(tile.c) + 0.5f, static_cast<float>(tile.r) + 0.5f};
    }

    void setTile(GridCoord tile, TileType type);
    bool consumePellet(GridCoord tile);

    int remainingPellets() const noexcept { return m_remainingPellets; }
    int totalPellets() const noexcept { return m_totalPellets; }

    const std::vector<std::vector<int>>& rawGrid() const noexcept { return m_grid; }

private:
    void recountPellets() noexcept;
    static bool isPassableInt(int value) noexcept {
        return value == static_cast<int>(TileType::Walkable) ||
               value == static_cast<int>(TileType::Pellet);
    }

    std::vector<std::vector<int>> m_grid;
    int m_rows = 0;
    int m_cols = 0;
    int m_remainingPellets = 0;
    int m_totalPellets = 0;
};

} // namespace mr
