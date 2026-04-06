#include "acceleration/BVH.h"
#include <algorithm>
#include <array>
#include <stack>
#include <cmath>

void AABB::Expand(const glm::vec3& p) {
    min = glm::min(min, p);
    max = glm::max(max, p);
}

void AABB::Expand(const AABB& b) {
    Expand(b.min);
    Expand(b.max);
}

bool AABB::Intersect(const Ray& ray, float tMin, float tMax) const {
    for (int axis = 0; axis < 3; ++axis) {
        const float invD = 1.0f / ray.direction[axis];
        float t0 = (min[axis] - ray.origin[axis]) * invD;
        float t1 = (max[axis] - ray.origin[axis]) * invD;
        if (invD < 0.0f) {
            std::swap(t0, t1);
        }
        tMin = std::max(tMin, t0);
        tMax = std::min(tMax, t1);
        if (tMax <= tMin) {
            return false;
        }
    }
    return true;
}

void BVH::Build(const Scene& scene) {
    m_triangles.clear();
    m_nodes.clear();

    for (int p = 0; p < static_cast<int>(scene.primitives.size()); ++p) {
        const auto& prim = scene.primitives[static_cast<size_t>(p)];
        for (size_t i = 0; i + 2 < prim.indices.size(); i += 3) {
            TriangleRef tri{};
            tri.prim = p;
            tri.i0 = prim.indices[i + 0];
            tri.i1 = prim.indices[i + 1];
            tri.i2 = prim.indices[i + 2];
            const glm::vec3 p0 = prim.vertices[tri.i0].position;
            const glm::vec3 p1 = prim.vertices[tri.i1].position;
            const glm::vec3 p2 = prim.vertices[tri.i2].position;
            tri.bounds.Expand(p0);
            tri.bounds.Expand(p1);
            tri.bounds.Expand(p2);
            tri.centroid = (p0 + p1 + p2) / 3.0f;
            m_triangles.push_back(tri);
        }
    }

    if (!m_triangles.empty()) {
        BuildNode(0, static_cast<int>(m_triangles.size()));
    }
}

int BVH::BuildNode(int start, int count) {
    Node node{};
    for (int i = 0; i < count; ++i) {
        node.bounds.Expand(m_triangles[static_cast<size_t>(start + i)].bounds);
    }
    const int nodeIndex = static_cast<int>(m_nodes.size());
    m_nodes.push_back(node);

    if (count <= 4) {
        m_nodes[static_cast<size_t>(nodeIndex)].start = start;
        m_nodes[static_cast<size_t>(nodeIndex)].count = count;
        return nodeIndex;
    }

    AABB centroidBounds;
    for (int i = 0; i < count; ++i) {
        centroidBounds.Expand(m_triangles[static_cast<size_t>(start + i)].centroid);
    }
    const glm::vec3 extent = centroidBounds.max - centroidBounds.min;
    int axis = 0;
    if (extent.y > extent.x && extent.y > extent.z) {
        axis = 1;
    } else if (extent.z > extent.x) {
        axis = 2;
    }

    // Median split keeps the tree balanced and cheap to build for dynamic scene reloads.
    const int mid = start + count / 2;
    std::nth_element(
        m_triangles.begin() + start,
        m_triangles.begin() + mid,
        m_triangles.begin() + start + count,
        [axis](const TriangleRef& a, const TriangleRef& b) {
            return a.centroid[axis] < b.centroid[axis];
        });

    const int left = BuildNode(start, mid - start);
    const int right = BuildNode(mid, count - (mid - start));
    m_nodes[static_cast<size_t>(nodeIndex)].left = left;
    m_nodes[static_cast<size_t>(nodeIndex)].right = right;
    return nodeIndex;
}

bool BVH::IntersectTriangle(const Scene& scene, const TriangleRef& triRef, const Ray& ray, float tMin, float tMax, HitInfo& hit) const {
    const auto& prim = scene.primitives[static_cast<size_t>(triRef.prim)];
    const Vertex& v0 = prim.vertices[triRef.i0];
    const Vertex& v1 = prim.vertices[triRef.i1];
    const Vertex& v2 = prim.vertices[triRef.i2];

    const glm::vec3 e1 = v1.position - v0.position;
    const glm::vec3 e2 = v2.position - v0.position;
    const glm::vec3 pvec = glm::cross(ray.direction, e2);
    const float det = glm::dot(e1, pvec);
    if (std::abs(det) < 1e-8f) {
        return false;
    }

    const float invDet = 1.0f / det;
    const glm::vec3 tvec = ray.origin - v0.position;
    const float u = glm::dot(tvec, pvec) * invDet;
    if (u < 0.0f || u > 1.0f) {
        return false;
    }
    const glm::vec3 qvec = glm::cross(tvec, e1);
    const float v = glm::dot(ray.direction, qvec) * invDet;
    if (v < 0.0f || u + v > 1.0f) {
        return false;
    }
    const float t = glm::dot(e2, qvec) * invDet;
    if (t < tMin || t > tMax || t > hit.t) {
        return false;
    }

    const float w = 1.0f - u - v;
    hit.hit = true;
    hit.t = t;
    hit.position = ray.origin + ray.direction * t;
    hit.geometricNormal = glm::normalize(glm::cross(e1, e2));
    hit.shadingNormal = glm::normalize(w * v0.normal + u * v1.normal + v * v2.normal);
    hit.uv = w * v0.uv + u * v1.uv + v * v2.uv;
    hit.tangent = glm::normalize(w * v0.tangent + u * v1.tangent + v * v2.tangent);
    hit.materialIndex = prim.materialIndex;
    return true;
}

bool BVH::OccludedTriangle(const Scene& scene, const TriangleRef& triRef, const Ray& ray, float tMin, float tMax) const {
    HitInfo h{};
    h.t = tMax;
    return IntersectTriangle(scene, triRef, ray, tMin, tMax, h);
}

bool BVH::Intersect(const Scene& scene, const Ray& ray, float tMin, float tMax, HitInfo& outHit) const {
    if (m_nodes.empty()) {
        return false;
    }

    std::array<int, 1024> stack{};
    int stackTop = 0;
    stack[stackTop++] = 0;
    bool anyHit = false;
    outHit.t = tMax;

    // Iterative traversal avoids recursion overhead and stack growth for large scenes.
    while (stackTop > 0) {
        const int nodeIdx = stack[--stackTop];
        const Node& node = m_nodes[static_cast<size_t>(nodeIdx)];
        if (!node.bounds.Intersect(ray, tMin, outHit.t)) {
            continue;
        }

        if (node.IsLeaf()) {
            for (int i = 0; i < node.count; ++i) {
                anyHit |= IntersectTriangle(scene, m_triangles[static_cast<size_t>(node.start + i)], ray, tMin, tMax, outHit);
            }
            continue;
        }
        stack[stackTop++] = node.left;
        stack[stackTop++] = node.right;
    }
    return anyHit;
}

bool BVH::Occluded(const Scene& scene, const Ray& ray, float tMin, float tMax) const {
    if (m_nodes.empty()) {
        return false;
    }

    std::array<int, 1024> stack{};
    int stackTop = 0;
    stack[stackTop++] = 0;

    while (stackTop > 0) {
        const int nodeIdx = stack[--stackTop];
        const Node& node = m_nodes[static_cast<size_t>(nodeIdx)];
        if (!node.bounds.Intersect(ray, tMin, tMax)) {
            continue;
        }
        if (node.IsLeaf()) {
            for (int i = 0; i < node.count; ++i) {
                if (OccludedTriangle(scene, m_triangles[static_cast<size_t>(node.start + i)], ray, tMin, tMax)) {
                    return true;
                }
            }
            continue;
        }
        stack[stackTop++] = node.left;
        stack[stackTop++] = node.right;
    }
    return false;
}
