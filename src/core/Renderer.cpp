#include "core/Renderer.h"
#include <glm/glm.hpp>

namespace {
uint32_t PackRGBA8(const glm::vec3& c) {
    const uint8_t r = static_cast<uint8_t>(glm::clamp(c.r, 0.0f, 1.0f) * 255.0f);
    const uint8_t g = static_cast<uint8_t>(glm::clamp(c.g, 0.0f, 1.0f) * 255.0f);
    const uint8_t b = static_cast<uint8_t>(glm::clamp(c.b, 0.0f, 1.0f) * 255.0f);
    const uint8_t a = 255;
    return (static_cast<uint32_t>(a) << 24u) |
           (static_cast<uint32_t>(b) << 16u) |
           (static_cast<uint32_t>(g) << 8u) |
           (static_cast<uint32_t>(r));
}
}

void Renderer::Resize(int width, int height) {
    m_width = glm::max(1, width);
    m_height = glm::max(1, height);
    m_framebuffer.resize(static_cast<size_t>(m_width) * static_cast<size_t>(m_height), 0);
}

void Renderer::SetScene(const Scene* scene, const BVH* bvh) {
    m_scene = scene;
    m_bvh = bvh;
}

void Renderer::SetSettings(const IntegratorSettings& settings) {
    m_settings = settings;
}

void Renderer::Render(const Camera& camera) {
    if (m_scene == nullptr || m_bvh == nullptr) {
        return;
    }
    m_raysThisFrame = 0;

    for (int y = 0; y < m_height; ++y) {
        for (int x = 0; x < m_width; ++x) {
            const Ray ray = camera.GenerateRay(static_cast<float>(x), static_cast<float>(y), m_width, m_height);
            const glm::vec3 color = m_integrator.Trace(*m_scene, *m_bvh, ray, m_settings, m_raysThisFrame);
            m_framebuffer[static_cast<size_t>(y) * static_cast<size_t>(m_width) + static_cast<size_t>(x)] = PackRGBA8(color);
        }
    }
}
