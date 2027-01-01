#pragma once

#include <cstdint>

namespace mr {

enum class Direction : std::uint8_t {
    None = 0,
    Up,
    Down,
    Left,
    Right
};

struct GridCoord {
    int r = 0;
    int c = 0;

    constexpr bool operator==(const GridCoord& other) const noexcept {
        return r == other.r && c == other.c;
    }

    constexpr bool operator!=(const GridCoord& other) const noexcept {
        return !(*this == other);
    }

    constexpr bool operator<(const GridCoord& other) const noexcept {
        return (r != other.r) ? (r < other.r) : (c < other.c);
    }
};

struct Vec2 {
    float x = 0.0f;
    float y = 0.0f;

    constexpr Vec2 operator+(const Vec2& rhs) const noexcept {
        return {x + rhs.x, y + rhs.y};
    }

    constexpr Vec2 operator-(const Vec2& rhs) const noexcept {
        return {x - rhs.x, y - rhs.y};
    }

    constexpr Vec2 operator*(float scalar) const noexcept {
        return {x * scalar, y * scalar};
    }
};

constexpr GridCoord directionDelta(Direction d) noexcept {
    switch (d) {
        case Direction::Up:    return {-1, 0};
        case Direction::Down:  return {1, 0};
        case Direction::Left:  return {0, -1};
        case Direction::Right: return {0, 1};
        case Direction::None:
        default:               return {0, 0};
    }
}

constexpr Vec2 directionVec(Direction d) noexcept {
    switch (d) {
        case Direction::Up:    return {0.0f, -1.0f};
        case Direction::Down:  return {0.0f, 1.0f};
        case Direction::Left:  return {-1.0f, 0.0f};
        case Direction::Right: return {1.0f, 0.0f};
        case Direction::None:
        default:               return {0.0f, 0.0f};
    }
}

constexpr bool isOpposite(Direction a, Direction b) noexcept {
    return (a == Direction::Up && b == Direction::Down) ||
           (a == Direction::Down && b == Direction::Up) ||
           (a == Direction::Left && b == Direction::Right) ||
           (a == Direction::Right && b == Direction::Left);
}

constexpr bool isHorizontal(Direction d) noexcept {
    return d == Direction::Left || d == Direction::Right;
}

constexpr bool isVertical(Direction d) noexcept {
    return d == Direction::Up || d == Direction::Down;
}

constexpr const char* toString(Direction d) noexcept {
    switch (d) {
        case Direction::Up:    return "Up";
        case Direction::Down:  return "Down";
        case Direction::Left:  return "Left";
        case Direction::Right: return "Right";
        case Direction::None:
        default:               return "None";
    }
}

} // namespace mr
