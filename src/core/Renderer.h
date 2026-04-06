#pragma once

#include "acceleration/BVH.h"
#include "core/Camera.h"
#include "rendering/Integrator.h"
#include "scene/Scene.h"
#include <cstdint>
#include <vector>

class Renderer {
public:
    void Resize(int width, int height);
    void SetScene(const Scene* scene, const BVH* bvh);
    void SetSettings(const IntegratorSettings& settings);
    void Render(const Camera& camera);

    [[nodiscard]] const std::vector<uint32_t>& Framebuffer() const { return m_framebuffer; }
    [[nodiscard]] int Width() const { return m_width; }
    [[nodiscard]] int Height() const { return m_height; }
    [[nodiscard]] uint64_t RaysThisFrame() const { return m_raysThisFrame; }

private:
    int m_width = 1280;
    int m_height = 720;
    const Scene* m_scene = nullptr;
    const BVH* m_bvh = nullptr;
    Integrator m_integrator;
    IntegratorSettings m_settings;
    std::vector<uint32_t> m_framebuffer;
    uint64_t m_raysThisFrame = 0;
};
