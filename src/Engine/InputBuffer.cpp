#include "../Include/InputBuffer.h"

namespace mr {

void InputBuffer::pushDirection(std::size_t playerIndex, Direction dir, std::uint32_t ttlTicks) noexcept {
    if (playerIndex >= kPlayerCount || dir == Direction::None) {
        return;
    }
    m_bufferedDirs[playerIndex] = BufferedDir{dir, ttlTicks};
}

void InputBuffer::setHeldDirection(std::size_t playerIndex, Direction dir) noexcept {
    if (playerIndex >= kPlayerCount) {
        return;
    }
    m_heldDirs[playerIndex] = dir;
    if (dir != Direction::None) {
        m_bufferedDirs[playerIndex] = BufferedDir{dir, kDefaultBufferTtlTicks};
    }
}

Direction InputBuffer::peekDirection(std::size_t playerIndex) const noexcept {
    if (playerIndex >= kPlayerCount) {
        return Direction::None;
    }
    if (m_bufferedDirs[playerIndex].ttlTicks > 0 &&
        m_bufferedDirs[playerIndex].dir != Direction::None) {
        return m_bufferedDirs[playerIndex].dir;
    }
    return m_heldDirs[playerIndex];
}

void InputBuffer::consumeDirection(std::size_t playerIndex) noexcept {
    if (playerIndex >= kPlayerCount) {
        return;
    }
    m_bufferedDirs[playerIndex] = BufferedDir{Direction::None, 0};
}

void InputBuffer::advanceTick() noexcept {
    for (std::size_t i = 0; i < kPlayerCount; ++i) {
        if (m_bufferedDirs[i].ttlTicks > 0) {
            --m_bufferedDirs[i].ttlTicks;
            if (m_bufferedDirs[i].ttlTicks == 0) {
                m_bufferedDirs[i].dir = Direction::None;
            }
        }
        if (m_bufferedDirs[i].dir == Direction::None && m_heldDirs[i] != Direction::None) {
            m_bufferedDirs[i] = BufferedDir{m_heldDirs[i], 1};
        }
    }
}

void InputBuffer::triggerAction(EngineAction action) noexcept {
    const auto idx = static_cast<std::size_t>(action);
    if (idx < m_actions.size()) {
        m_actions[idx] = true;
    }
}

bool InputBuffer::consumeAction(EngineAction action) noexcept {
    const auto idx = static_cast<std::size_t>(action);
    if (idx >= m_actions.size()) {
        return false;
    }
    const bool triggered = m_actions[idx];
    m_actions[idx] = false;
    return triggered;
}

void InputBuffer::clear() noexcept {
    m_bufferedDirs.fill(BufferedDir{});
    m_heldDirs.fill(Direction::None);
    m_actions.fill(false);
}

} // namespace mr
