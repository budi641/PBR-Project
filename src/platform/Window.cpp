#include "platform/Window.h"

bool Window::Create(const std::string& title, int width, int height) {
    m_window = SDL_CreateWindow(title.c_str(), width, height, SDL_WINDOW_RESIZABLE);
    if (m_window == nullptr) {
        return false;
    }
    m_renderer = SDL_CreateRenderer(m_window, nullptr);
    return m_renderer != nullptr;
}

void Window::Destroy() {
    if (m_renderer != nullptr) {
        SDL_DestroyRenderer(m_renderer);
        m_renderer = nullptr;
    }
    if (m_window != nullptr) {
        SDL_DestroyWindow(m_window);
        m_window = nullptr;
    }
}

void Window::PresentTexture(SDL_Texture* texture) {
    SDL_RenderClear(m_renderer);
    SDL_RenderTexture(m_renderer, texture, nullptr, nullptr);
}
