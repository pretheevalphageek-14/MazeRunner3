#include "Include/BacktrackingSolver.h"
#include "Include/BranchAndBoundSolver.h"
#include "Include/DefaultMaps.h"
#include "Include/Engine.h"
#include "Include/InputBuffer.h"
#include "Include/SdlRenderer.h"

#include <algorithm>
#include <chrono>
#include <memory>

int main() {
    mr::Engine engine(mr::createDefaultArenaConfig());
    engine.registerSolver(mr::SolverMode::Backtracking, std::make_shared<mr::BacktrackingSolver>());
    engine.registerSolver(mr::SolverMode::BranchAndBound, std::make_shared<mr::BranchAndBoundSolver>());
    engine.setSolverMode(mr::SolverMode::BranchAndBound);
    engine.setDebugOverlayEnabled(true);
    engine.runAiPlanning();

    mr::SdlRenderer renderer;
    if (!renderer.initialize("MazeRunner3 - Review 1 Engine Prototype", 820, 820)) {
        return 1;
    }

    mr::InputBuffer inputBuffer;
    bool quitRequested = false;

    using Clock = std::chrono::steady_clock;
    auto previousTime = Clock::now();
    double accumulator = 0.0;
    constexpr double kMaxFrameDelta = 0.25;

    while (!quitRequested) {
        const auto now = Clock::now();
        const double frameDelta = std::min(
            kMaxFrameDelta,
            std::chrono::duration<double>(now - previousTime).count()
        );
        previousTime = now;
        accumulator += frameDelta;

        renderer.pollEvents(inputBuffer, quitRequested);
        if (quitRequested) {
            break;
        }

        while (accumulator >= mr::Engine::kFixedDtSeconds) {
            engine.stepFixed(inputBuffer);
            accumulator -= mr::Engine::kFixedDtSeconds;
        }

        renderer.render(engine.state());
    }

    renderer.shutdown();
    return 0;
}
