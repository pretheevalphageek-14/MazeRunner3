#pragma once

#include "Types.h"

#include <array>
#include <cstddef>
#include <cstdint>

namespace mr {

enum class EngineAction : std::uint8_t {
    ToggleDebugOverlay = 0,
    ToggleSolverMode,
    TogglePause,
    ResetMatch,
    Count
};

// Buffers directional intents for two local runners (WASD + Arrow keys) and
// edge-triggered debug/control actions across variable render frames into fixed 60 Hz ticks.
class InputBuffer {
public:
    static constexpr std::size_t kPlayerCount = 2;
    static constexpr std::uint32_t kDefaultBufferTtlTicks = 12; // 200 ms at 60 Hz

    void pushDirection(std::size_t playerIndex, Direction dir,
                       std::uint32_t ttlTicks = kDefaultBufferTtlTicks) noexcept;
    void setHeldDirection(std::size_t playerIndex, Direction dir) noexcept;

    Direction peekDirection(std::size_t playerIndex) const noexcept;
    void consumeDirection(std::size_t playerIndex) noexcept;

    void advanceTick() noexcept;

    void triggerAction(EngineAction action) noexcept;
    bool consumeAction(EngineAction action) noexcept;

    void clear() noexcept;

private:
    struct BufferedDir {
        Direction dir = Direction::None;
        std::uint32_t ttlTicks = 0;
    };

    std::array<BufferedDir, kPlayerCount> m_bufferedDirs{};
    std::array<Direction, kPlayerCount> m_heldDirs{};
    std::array<bool, static_cast<std::size_t>(EngineAction::Count)> m_actions{};
};

} // namespace mr
