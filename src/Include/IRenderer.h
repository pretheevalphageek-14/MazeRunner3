#pragma once

#include "GameState.h"
#include "InputBuffer.h"

namespace mr {

// Pure rendering & platform input interface; keeps core simulation decoupled from SDL3.
class IRenderer {
public:
    virtual ~IRenderer() = default;

    virtual bool initialize(const char* title, int windowWidth, int windowHeight) = 0;
    virtual void shutdown() = 0;

    virtual void pollEvents(InputBuffer& inputBuffer, bool& quitRequested) = 0;
    virtual void render(const GameState& state) = 0;
};

} // namespace mr
