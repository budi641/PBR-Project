#pragma once

#include <SDL3/SDL.h>
#include <string>

class Window {
public:
    bool Create(const std::string& title, int width, int height);
    void Destroy();
    [[nodiscard]] SDL_Window* GetHandle() const { return m_window; }
    [[nodiscard]] SDL_Renderer* GetRenderer() const { return m_renderer; }
    [[nodiscard]] bool IsValid() const { return m_window != nullptr && m_renderer != nullptr; }
    void PresentTexture(SDL_Texture* texture);

private:
    SDL_Window* m_window = nullptr;
    SDL_Renderer* m_renderer = nullptr;
};
