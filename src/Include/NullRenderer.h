#pragma once

#include "IRenderer.h"

namespace mr {

// Headless no-op renderer for automated simulation tests, benchmarks, and future server builds.
class NullRenderer final : public IRenderer {
public:
    bool initialize(const char* /*title*/, int /*windowWidth*/, int /*windowHeight*/) override {
        return true;
    }

    void shutdown() override {}

    void pollEvents(InputBuffer& /*inputBuffer*/, bool& /*quitRequested*/) override {}

    void render(const GameState& /*state*/) override {}
};

} // namespace mr
