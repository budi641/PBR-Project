#pragma once

#include "core/Camera.h"
#include "rendering/Integrator.h"
#include <SDL3/SDL.h>
#include <array>
#include <cstdint>
#include <string>

struct UiState {
    int selectedScene = 0;
    bool requestLoadScene = false;
    bool useBVH = true;
    DebugView debugView = DebugView::FinalShading;
};

class ImGuiLayer {
public:
    bool Initialize(SDL_Window* window, SDL_Renderer* renderer);
    void Shutdown();
    void BeginFrame();
    void Draw(UiState& uiState, const Camera& camera, float frameTimeMs, uint64_t raysThisFrame);
    void EndFrame(SDL_Renderer* renderer);
    void ProcessEvent(const SDL_Event& event);
    [[nodiscard]] bool WantsMouseCapture() const;
    [[nodiscard]] bool WantsKeyboardCapture() const;

private:
    std::array<std::string, 3> m_sceneNames{
        "cornell-box-1.glb",
        "cornell-box-2.glb",
        "sponza.glb"
    };
};
