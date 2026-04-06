#pragma once

#include <SDL3/SDL.h>
#include <glm/glm.hpp>

struct InputState {
    bool quitRequested = false;
    bool keyW = false;
    bool keyA = false;
    bool keyS = false;
    bool keyD = false;
    bool keyQ = false;
    bool keyE = false;
    bool takeScreenshot = false;
    bool rightMouseDown = false;
    float mouseDeltaX = 0.0f;
    float mouseDeltaY = 0.0f;
    float scrollDelta = 0.0f;
};

class Input {
public:
    void BeginFrame(InputState& state);
    void ProcessEvent(const SDL_Event& event, InputState& state);
};
