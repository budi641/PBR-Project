#pragma once

#include "core/Ray.h"
#include "scene/Scene.h"
#include <glm/glm.hpp>
#include <vector>

struct HitInfo {
    bool hit = false;
    float t = 1e30f;
    glm::vec3 position{0.0f};
    glm::vec3 geometricNormal{0.0f, 1.0f, 0.0f};
    glm::vec3 shadingNormal{0.0f, 1.0f, 0.0f};
    glm::vec2 uv{0.0f};
    glm::vec4 tangent{1.0f, 0.0f, 0.0f, 1.0f};
    int materialIndex = -1;
};

struct AABB {
    glm::vec3 min{1e30f};
    glm::vec3 max{-1e30f};
    void Expand(const glm::vec3& p);
    void Expand(const AABB& b);
    [[nodiscard]] bool Intersect(const Ray& ray, float tMin, float tMax) const;
};

class BVH {
public:
    void Build(const Scene& scene);
    [[nodiscard]] bool Intersect(const Scene& scene, const Ray& ray, float tMin, float tMax, HitInfo& outHit) const;
    [[nodiscard]] bool Occluded(const Scene& scene, const Ray& ray, float tMin, float tMax) const;
    [[nodiscard]] bool IsBuilt() const { return !m_nodes.empty(); }

private:
    struct TriangleRef {
        int prim = -1;
        uint32_t i0 = 0;
        uint32_t i1 = 0;
        uint32_t i2 = 0;
        AABB bounds;
        glm::vec3 centroid{0.0f};
    };

    struct Node {
        AABB bounds;
        int left = -1;
        int right = -1;
        int start = 0;
        int count = 0;
        [[nodiscard]] bool IsLeaf() const { return left < 0 && right < 0; }
    };

    int BuildNode(int start, int count);
    bool IntersectTriangle(const Scene& scene, const TriangleRef& triRef, const Ray& ray, float tMin, float tMax, HitInfo& hit) const;
    bool OccludedTriangle(const Scene& scene, const TriangleRef& triRef, const Ray& ray, float tMin, float tMax) const;

    std::vector<TriangleRef> m_triangles;
    std::vector<Node> m_nodes;
};
