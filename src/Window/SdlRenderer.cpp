#include "../Include/SdlRenderer.h"

#include <SDL3/SDL.h>

#include <algorithm>
#include <array>
#include <cmath>
#include <cstddef>

namespace mr {
namespace {

constexpr float kHudTopHeight = 56.0f;
constexpr float kHudBottomHeight = 32.0f;
constexpr float kGridPadding = 12.0f;

struct ColorRgba {
    std::uint8_t r;
    std::uint8_t g;
    std::uint8_t b;
    std::uint8_t a;
};

constexpr std::array<ColorRgba, kMaxCatchers> kCatcherColors = {{
    {239, 68, 68, 255},   // Catcher 0: Red (Chase P1)
    {244, 114, 182, 255}, // Catcher 1: Pink (Ambush P1)
    {56, 189, 248, 255},  // Catcher 2: Cyan (Chase P2)
    {251, 146, 60, 255}   // Catcher 3: Orange (Ambush P2)
}};

constexpr std::array<ColorRgba, kMaxRunners> kRunnerColors = {{
    {250, 204, 21, 255}, // Runner 0 (P1): Yellow
    {74, 222, 128, 255}  // Runner 1 (P2): Green
}};

void setDrawColor(SDL_Renderer* renderer, ColorRgba c) {
    SDL_SetRenderDrawColor(renderer, c.r, c.g, c.b, c.a);
}

Direction activeDirectionFromKeys(const bool* keys, SDL_Scancode up, SDL_Scancode down,
                                  SDL_Scancode left, SDL_Scancode right) noexcept {
    if (keys[up])    return Direction::Up;
    if (keys[down])  return Direction::Down;
    if (keys[left])  return Direction::Left;
    if (keys[right]) return Direction::Right;
    return Direction::None;
}

} // namespace

SdlRenderer::~SdlRenderer() {
    shutdown();
}

bool SdlRenderer::initialize(const char* title, int windowWidth, int windowHeight) {
    if (m_initialized) {
        return true;
    }

    if (!SDL_Init(SDL_INIT_VIDEO)) {
        SDL_Log("SDL_Init failed: %s", SDL_GetError());
        return false;
    }

    m_windowWidth = windowWidth;
    m_windowHeight = windowHeight;

    if (!SDL_CreateWindowAndRenderer(
            title,
            windowWidth,
            windowHeight,
            SDL_WINDOW_RESIZABLE,
            &m_window,
            &m_renderer)) {
        SDL_Log("SDL_CreateWindowAndRenderer failed: %s", SDL_GetError());
        SDL_Quit();
        return false;
    }

    SDL_SetRenderDrawBlendMode(m_renderer, SDL_BLENDMODE_BLEND);
    m_initialized = true;
    return true;
}

void SdlRenderer::shutdown() {
    if (m_renderer) {
        SDL_DestroyRenderer(m_renderer);
        m_renderer = nullptr;
    }
    if (m_window) {
        SDL_DestroyWindow(m_window);
        m_window = nullptr;
    }
    if (m_initialized) {
        SDL_Quit();
        m_initialized = false;
    }
}

void SdlRenderer::pollEvents(InputBuffer& inputBuffer, bool& quitRequested) {
    SDL_Event event;
    while (SDL_PollEvent(&event)) {
        if (event.type == SDL_EVENT_QUIT) {
            quitRequested = true;
            continue;
        }
        if (event.type == SDL_EVENT_WINDOW_RESIZED) {
            m_windowWidth = event.window.data1;
            m_windowHeight = event.window.data2;
            continue;
        }
        if (event.type == SDL_EVENT_KEY_DOWN && !event.key.repeat) {
            switch (event.key.scancode) {
                case SDL_SCANCODE_ESCAPE: quitRequested = true; break;
                case SDL_SCANCODE_TAB:    inputBuffer.triggerAction(EngineAction::ToggleDebugOverlay); break;
                case SDL_SCANCODE_M:
                case SDL_SCANCODE_F1:     inputBuffer.triggerAction(EngineAction::ToggleSolverMode); break;
                case SDL_SCANCODE_P:
                case SDL_SCANCODE_SPACE:  inputBuffer.triggerAction(EngineAction::TogglePause); break;
                case SDL_SCANCODE_R:      inputBuffer.triggerAction(EngineAction::ResetMatch); break;

                case SDL_SCANCODE_W: inputBuffer.pushDirection(0, Direction::Up); break;
                case SDL_SCANCODE_S: inputBuffer.pushDirection(0, Direction::Down); break;
                case SDL_SCANCODE_A: inputBuffer.pushDirection(0, Direction::Left); break;
                case SDL_SCANCODE_D: inputBuffer.pushDirection(0, Direction::Right); break;

                case SDL_SCANCODE_UP:    inputBuffer.pushDirection(1, Direction::Up); break;
                case SDL_SCANCODE_DOWN:  inputBuffer.pushDirection(1, Direction::Down); break;
                case SDL_SCANCODE_LEFT:  inputBuffer.pushDirection(1, Direction::Left); break;
                case SDL_SCANCODE_RIGHT: inputBuffer.pushDirection(1, Direction::Right); break;
                default: break;
            }
        }
    }

    int numKeys = 0;
    const bool* keys = SDL_GetKeyboardState(&numKeys);
    if (keys && numKeys > 0) {
        inputBuffer.setHeldDirection(
            0, activeDirectionFromKeys(keys, SDL_SCANCODE_W, SDL_SCANCODE_S, SDL_SCANCODE_A, SDL_SCANCODE_D));
        inputBuffer.setHeldDirection(
            1, activeDirectionFromKeys(keys, SDL_SCANCODE_UP, SDL_SCANCODE_DOWN, SDL_SCANCODE_LEFT, SDL_SCANCODE_RIGHT));
    }
}

void SdlRenderer::render(const GameState& state) {
    if (!m_renderer) {
        return;
    }

    setDrawColor(m_renderer, {12, 16, 28, 255});
    SDL_RenderClear(m_renderer);

    const int rows = std::max(1, state.maze.rows());
    const int cols = std::max(1, state.maze.cols());

    const float availW = std::max(64.0f, static_cast<float>(m_windowWidth) - 2.0f * kGridPadding);
    const float availH = std::max(64.0f, static_cast<float>(m_windowHeight) - kHudTopHeight - kHudBottomHeight - kGridPadding);
    const float tileSize = std::floor(std::min(availW / static_cast<float>(cols), availH / static_cast<float>(rows)));

    const float gridPixelW = tileSize * static_cast<float>(cols);
    const float originX = std::floor((static_cast<float>(m_windowWidth) - gridPixelW) * 0.5f);
    const float originY = kHudTopHeight;

    renderMaze(state, originX, originY, tileSize);
    if (state.debugOverlayEnabled) {
        renderDebugOverlay(state, originX, originY, tileSize);
    }
    renderEntities(state, originX, originY, tileSize);
    renderHud(state);

    SDL_RenderPresent(m_renderer);
}

void SdlRenderer::renderMaze(const GameState& state, float originX, float originY, float tileSize) {
    const int rows = state.maze.rows();
    const int cols = state.maze.cols();

    for (int r = 0; r < rows; ++r) {
        for (int c = 0; c < cols; ++c) {
            const float x = originX + static_cast<float>(c) * tileSize;
            const float y = originY + static_cast<float>(r) * tileSize;
            const TileType tile = state.maze.at({r, c});

            if (tile == TileType::Wall) {
                const SDL_FRect wallRect{x + 1.0f, y + 1.0f, tileSize - 2.0f, tileSize - 2.0f};
                setDrawColor(m_renderer, {30, 58, 138, 255});
                SDL_RenderFillRect(m_renderer, &wallRect);
                setDrawColor(m_renderer, {59, 130, 246, 255});
                SDL_RenderRect(m_renderer, &wallRect);
            } else if (tile == TileType::Barrier) {
                const SDL_FRect barrierRect{x + 2.0f, y + 2.0f, tileSize - 4.0f, tileSize - 4.0f};
                setDrawColor(m_renderer, {146, 64, 14, 255});
                SDL_RenderFillRect(m_renderer, &barrierRect);
                setDrawColor(m_renderer, {245, 158, 11, 255});
                SDL_RenderRect(m_renderer, &barrierRect);
                SDL_RenderLine(m_renderer, x + 3.0f, y + 3.0f, x + tileSize - 3.0f, y + tileSize - 3.0f);
            } else {
                const SDL_FRect floorRect{x, y, tileSize, tileSize};
                setDrawColor(m_renderer, {17, 24, 39, 255});
                SDL_RenderFillRect(m_renderer, &floorRect);

                if (tile == TileType::Pellet) {
                    const float pSize = std::max(4.0f, tileSize * 0.22f);
                    const SDL_FRect pelletRect{
                        x + (tileSize - pSize) * 0.5f,
                        y + (tileSize - pSize) * 0.5f,
                        pSize,
                        pSize
                    };
                    setDrawColor(m_renderer, {254, 240, 138, 255});
                    SDL_RenderFillRect(m_renderer, &pelletRect);
                }
            }
        }
    }
}

void SdlRenderer::renderDebugOverlay(const GameState& state, float originX, float originY, float tileSize) {
    for (std::size_t i = 0; i < state.catcherPlans.size(); ++i) {
        const CatcherPlan& plan = state.catcherPlans[i];
        const ColorRgba color = kCatcherColors[i % kCatcherColors.size()];

        setDrawColor(m_renderer, {34, 211, 238, 55});
        for (const GridCoord& cell : plan.search.exploredCells) {
            const SDL_FRect rect{
                originX + static_cast<float>(cell.c) * tileSize + 2.0f,
                originY + static_cast<float>(cell.r) * tileSize + 2.0f,
                tileSize - 4.0f,
                tileSize - 4.0f
            };
            SDL_RenderFillRect(m_renderer, &rect);
        }

        setDrawColor(m_renderer, {244, 63, 94, 80});
        for (const GridCoord& cell : plan.search.prunedCells) {
            const SDL_FRect rect{
                originX + static_cast<float>(cell.c) * tileSize + 4.0f,
                originY + static_cast<float>(cell.r) * tileSize + 4.0f,
                tileSize - 8.0f,
                tileSize - 8.0f
            };
            SDL_RenderFillRect(m_renderer, &rect);
        }

        setDrawColor(m_renderer, color);
        for (std::size_t k = 0; k + 1 < plan.search.path.size(); ++k) {
            const GridCoord& a = plan.search.path[k];
            const GridCoord& b = plan.search.path[k + 1];
            SDL_RenderLine(
                m_renderer,
                originX + (static_cast<float>(a.c) + 0.5f) * tileSize,
                originY + (static_cast<float>(a.r) + 0.5f) * tileSize,
                originX + (static_cast<float>(b.c) + 0.5f) * tileSize,
                originY + (static_cast<float>(b.r) + 0.5f) * tileSize
            );
        }

        const SDL_FRect targetBox{
            originX + static_cast<float>(plan.assignedTarget.c) * tileSize + 3.0f,
            originY + static_cast<float>(plan.assignedTarget.r) * tileSize + 3.0f,
            tileSize - 6.0f,
            tileSize - 6.0f
        };
        SDL_RenderRect(m_renderer, &targetBox);
    }
}

void SdlRenderer::renderEntities(const GameState& state, float originX, float originY, float tileSize) {
    for (std::size_t i = 0; i < state.runners.size(); ++i) {
        const Runner& r = state.runners[i];
        if (!r.alive) {
            continue;
        }
        const float bodySize = tileSize * 0.72f;
        const float cx = originX + r.pos.x * tileSize;
        const float cy = originY + r.pos.y * tileSize;
        const SDL_FRect rect{cx - bodySize * 0.5f, cy - bodySize * 0.5f, bodySize, bodySize};
        setDrawColor(m_renderer, kRunnerColors[i % kRunnerColors.size()]);
        SDL_RenderFillRect(m_renderer, &rect);

        const Vec2 dv = directionVec(r.dir);
        setDrawColor(m_renderer, {15, 23, 42, 255});
        const SDL_FRect eye{
            cx + dv.x * bodySize * 0.22f - 2.5f,
            cy + dv.y * bodySize * 0.22f - 2.5f,
            5.0f,
            5.0f
        };
        SDL_RenderFillRect(m_renderer, &eye);
    }

    for (std::size_t i = 0; i < state.catchers.size(); ++i) {
        const Catcher& c = state.catchers[i];
        if (!c.active) {
            continue;
        }
        const float bodySize = tileSize * 0.70f;
        const float cx = originX + c.pos.x * tileSize;
        const float cy = originY + c.pos.y * tileSize;
        const SDL_FRect rect{cx - bodySize * 0.5f, cy - bodySize * 0.5f, bodySize, bodySize};
        setDrawColor(m_renderer, kCatcherColors[i % kCatcherColors.size()]);
        SDL_RenderFillRect(m_renderer, &rect);

        setDrawColor(m_renderer, {255, 255, 255, 255});
        SDL_RenderRect(m_renderer, &rect);
    }
}

void SdlRenderer::renderHud(const GameState& state) {
    setDrawColor(m_renderer, {248, 250, 252, 255});
    SDL_RenderDebugTextFormat(
        m_renderer,
        14.0f,
        10.0f,
        "P1(WASD): %d  |  P2(ARROWS): %d  |  Pellets: %d/%d  |  Tick: %llu%s",
        state.runners[0].score,
        state.runners[1].score,
        state.maze.remainingPellets(),
        state.maze.totalPellets(),
        static_cast<unsigned long long>(state.tick),
        state.paused ? "  [PAUSED]" : ""
    );

    setDrawColor(m_renderer, state.debugOverlayEnabled ? ColorRgba{34, 211, 238, 255}
                                                       : ColorRgba{148, 163, 184, 255});
    SDL_RenderDebugTextFormat(
        m_renderer,
        14.0f,
        30.0f,
        "AI: %s ([M]/[F1] Switch)  |  [Tab] Debug: %s  |  [Space] Pause  [R] Reset",
        toString(state.aiMetrics.activeSolver),
        state.debugOverlayEnabled ? "ON" : "OFF"
    );

    if (state.debugOverlayEnabled) {
        const float bottomY = static_cast<float>(m_windowHeight) - 22.0f;
        setDrawColor(m_renderer, {34, 211, 238, 255});
        SDL_RenderDebugTextFormat(
            m_renderer,
            14.0f,
            bottomY,
            "AI Metrics -> Time: %.3f ms  |  Explored: %llu  |  Pruned: %llu  |  Total Path: %llu",
            state.aiMetrics.totalSolveTimeMs,
            static_cast<unsigned long long>(state.aiMetrics.totalExploredCells),
            static_cast<unsigned long long>(state.aiMetrics.totalPrunedCells),
            static_cast<unsigned long long>(state.aiMetrics.totalPathLength)
        );
    }
}

} // namespace mr
