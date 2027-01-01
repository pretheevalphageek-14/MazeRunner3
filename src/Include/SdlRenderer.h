#pragma once

#include "IRenderer.h"

struct SDL_Window;
struct SDL_Renderer;

namespace mr {

class SdlRenderer final : public IRenderer {
public:
    SdlRenderer() = default;
    ~SdlRenderer() override;

    SdlRenderer(const SdlRenderer&) = delete;
    SdlRenderer& operator=(const SdlRenderer&) = delete;

    bool initialize(const char* title, int windowWidth, int windowHeight) override;
    void shutdown() override;

    void pollEvents(InputBuffer& inputBuffer, bool& quitRequested) override;
    void render(const GameState& state) override;

private:
    void renderMaze(const GameState& state, float originX, float originY, float tileSize);
    void renderDebugOverlay(const GameState& state, float originX, float originY, float tileSize);
    void renderEntities(const GameState& state, float originX, float originY, float tileSize);
    void renderHud(const GameState& state);

    SDL_Window* m_window = nullptr;
    SDL_Renderer* m_renderer = nullptr;
    int m_windowWidth = 800;
    int m_windowHeight = 760;
    bool m_initialized = false;
};

} // namespace mr
