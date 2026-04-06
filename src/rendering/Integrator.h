#pragma once

#include "acceleration/BVH.h"
#include "scene/Scene.h"
#include <glm/glm.hpp>

enum class DebugView {
    FinalShading,
    Normal,
    UV,
    Albedo,
    LightingOnly
};

struct IntegratorSettings {
    bool useBVH = true;
    DebugView debugView = DebugView::FinalShading;
};

class Integrator {
public:
    [[nodiscard]] glm::vec3 Trace(const Scene& scene, const BVH& bvh, const Ray& ray, const IntegratorSettings& settings, uint64_t& rayCounter) const;

private:
    bool IntersectScene(const Scene& scene, const BVH& bvh, const Ray& ray, HitInfo& hit, bool useBVH) const;
    bool IsShadowed(const Scene& scene, const BVH& bvh, const glm::vec3& origin, const glm::vec3& dir, float maxDistance, bool useBVH) const;
    glm::vec3 EvaluateMaterial(const Scene& scene, const HitInfo& hit) const;
};
