#include "platform/Input.h"

void Input::BeginFrame(InputState& state) {
    state.mouseDeltaX = 0.0f;
    state.mouseDeltaY = 0.0f;
    state.scrollDelta = 0.0f;
    state.takeScreenshot = false;
}

void Input::ProcessEvent(const SDL_Event& event, InputState& state) {
    if (event.type == SDL_EVENT_QUIT) {
        state.quitRequested = true;
    } else if (event.type == SDL_EVENT_KEY_DOWN || event.type == SDL_EVENT_KEY_UP) {
        const bool down = event.type == SDL_EVENT_KEY_DOWN;
        switch (event.key.key) {
            case SDLK_W: state.keyW = down; break;
            case SDLK_A: state.keyA = down; break;
            case SDLK_S: state.keyS = down; break;
            case SDLK_D: state.keyD = down; break;
            case SDLK_Q: state.keyQ = down; break;
            case SDLK_E: state.keyE = down; break;
            case SDLK_P: if (down) { state.takeScreenshot = true; } break;
            default: break;
        }
    } else if (event.type == SDL_EVENT_MOUSE_MOTION) {
        state.mouseDeltaX += event.motion.xrel;
        state.mouseDeltaY += event.motion.yrel;
    } else if (event.type == SDL_EVENT_MOUSE_BUTTON_DOWN || event.type == SDL_EVENT_MOUSE_BUTTON_UP) {
        const bool down = event.type == SDL_EVENT_MOUSE_BUTTON_DOWN;
        if (event.button.button == SDL_BUTTON_RIGHT) {
            state.rightMouseDown = down;
        }
    } else if (event.type == SDL_EVENT_MOUSE_WHEEL) {
        state.scrollDelta += event.wheel.y;
    }
}
