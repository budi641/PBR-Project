#include "rendering/Integrator.h"
#include "rendering/BRDF.h"
#include <cmath>
#include <glm/gtc/constants.hpp>

namespace BRDF {
glm::vec3 FresnelSchlick(float cosTheta, const glm::vec3& f0) {
    return f0 + (glm::vec3(1.0f) - f0) * std::pow(1.0f - glm::clamp(cosTheta, 0.0f, 1.0f), 5.0f);
}

float DistributionGGX(const glm::vec3& n, const glm::vec3& h, float roughness) {
    const float a = roughness * roughness;
    const float a2 = a * a;
    const float nDotH = glm::max(glm::dot(n, h), 0.0f);
    const float nDotH2 = nDotH * nDotH;
    const float denom = (nDotH2 * (a2 - 1.0f) + 1.0f);
    return a2 / (glm::pi<float>() * denom * denom + 1e-6f);
}

float GeometrySchlickGGX(float nDotV, float roughness) {
    const float r = roughness + 1.0f;
    const float k = (r * r) / 8.0f;
    return nDotV / (nDotV * (1.0f - k) + k + 1e-6f);
}

float GeometrySmith(const glm::vec3& n, const glm::vec3& v, const glm::vec3& l, float roughness) {
    const float nDotV = glm::max(glm::dot(n, v), 0.0f);
    const float nDotL = glm::max(glm::dot(n, l), 0.0f);
    return GeometrySchlickGGX(nDotV, roughness) * GeometrySchlickGGX(nDotL, roughness);
}

glm::vec3 EvaluateCookTorrance(
    const glm::vec3& n,
    const glm::vec3& v,
    const glm::vec3& l,
    const glm::vec3& albedo,
    float metallic,
    float roughness) {
    // Microfacet Cook-Torrance BRDF: GGX NDF + Schlick Fresnel + Smith masking-shadowing.
    const glm::vec3 h = glm::normalize(v + l);
    const glm::vec3 f0 = glm::mix(glm::vec3(0.04f), albedo, metallic);
    const float ndf = DistributionGGX(n, h, roughness);
    const float g = GeometrySmith(n, v, l, roughness);
    const glm::vec3 f = FresnelSchlick(glm::max(glm::dot(h, v), 0.0f), f0);
    const float nDotV = glm::max(glm::dot(n, v), 0.0f);
    const float nDotL = glm::max(glm::dot(n, l), 0.0f);
    const glm::vec3 spec = (ndf * g * f) / (4.0f * nDotV * nDotL + 1e-6f);
    const glm::vec3 kd = (glm::vec3(1.0f) - f) * (1.0f - metallic);
    const glm::vec3 diff = kd * albedo / glm::pi<float>();
    return diff + spec;
}
}

static glm::vec3 ToneMapAndGamma(const glm::vec3& color) {
    const glm::vec3 mapped = color / (color + glm::vec3(1.0f));
    return glm::pow(glm::clamp(mapped, 0.0f, 1.0f), glm::vec3(1.0f / 2.2f));
}

glm::vec3 Integrator::Trace(const Scene& scene, const BVH& bvh, const Ray& ray, const IntegratorSettings& settings, uint64_t& rayCounter) const {
    ++rayCounter;
    HitInfo hit{};
    hit.t = 1e30f;
    if (!IntersectScene(scene, bvh, ray, hit, settings.useBVH)) {
        return glm::vec3(0.0f);
    }

    const Material mat = (hit.materialIndex >= 0 && hit.materialIndex < static_cast<int>(scene.materials.size()))
        ? scene.materials[static_cast<size_t>(hit.materialIndex)]
        : Material{};

    glm::vec3 albedo = glm::vec3(mat.baseColorFactor);
    float metallic = mat.metallicFactor;
    float roughness = glm::clamp(mat.roughnessFactor, 0.04f, 1.0f);
    if (mat.baseColorTexture >= 0 && mat.baseColorTexture < static_cast<int>(scene.textures.size())) {
        albedo *= glm::vec3(scene.textures[static_cast<size_t>(mat.baseColorTexture)].Sample(hit.uv));
    }
    if (mat.metallicRoughnessTexture >= 0 && mat.metallicRoughnessTexture < static_cast<int>(scene.textures.size())) {
        const glm::vec4 mr = scene.textures[static_cast<size_t>(mat.metallicRoughnessTexture)].Sample(hit.uv);
        roughness *= glm::clamp(mr.g, 0.04f, 1.0f);
        metallic *= mr.b;
    }

    glm::vec3 n = glm::normalize(hit.shadingNormal);
    if (mat.normalTexture >= 0 && mat.normalTexture < static_cast<int>(scene.textures.size())) {
        const glm::vec3 tangentSample = glm::vec3(scene.textures[static_cast<size_t>(mat.normalTexture)].Sample(hit.uv)) * 2.0f - 1.0f;
        const glm::vec3 t = glm::normalize(glm::vec3(hit.tangent));
        const glm::vec3 b = glm::normalize(glm::cross(n, t) * hit.tangent.w);
        const glm::mat3 tbn(t, b, n);
        n = glm::normalize(tbn * tangentSample);
    }

    if (settings.debugView == DebugView::Normal) {
        return n * 0.5f + 0.5f;
    }
    if (settings.debugView == DebugView::UV) {
        return glm::vec3(hit.uv, 0.0f);
    }
    if (settings.debugView == DebugView::Albedo) {
        return glm::clamp(albedo, 0.0f, 1.0f);
    }

    glm::vec3 lighting(0.0f);
    const glm::vec3 v = glm::normalize(-ray.direction);
    for (const Light& light : scene.lights) {
        glm::vec3 l(0.0f);
        float attenuation = 1.0f;
        float maxDist = 1e30f;

        if (light.type == LightType::Directional) {
            l = glm::normalize(-light.direction);
        } else {
            const glm::vec3 toLight = light.position - hit.position;
            maxDist = glm::length(toLight);
            if (maxDist <= 1e-5f) {
                continue;
            }
            l = toLight / maxDist;
            attenuation = 1.0f / glm::max(maxDist * maxDist, 1e-3f);
            if (light.range > 0.0f) {
                const float r = glm::clamp(1.0f - maxDist / light.range, 0.0f, 1.0f);
                attenuation *= r * r;
            }
            if (light.type == LightType::Spot) {
                const float cosTheta = glm::dot(-l, glm::normalize(light.direction));
                const float smooth = glm::clamp((cosTheta - light.outerConeAngle) / glm::max(light.innerConeAngle - light.outerConeAngle, 1e-4f), 0.0f, 1.0f);
                attenuation *= smooth;
            }
        }

        const float nDotL = glm::max(glm::dot(n, l), 0.0f);
        if (nDotL <= 0.0f) {
            continue;
        }
        if (IsShadowed(scene, bvh, hit.position + n * 1e-3f, l, maxDist - 1e-3f, settings.useBVH)) {
            continue;
        }

        const glm::vec3 brdf = BRDF::EvaluateCookTorrance(n, v, l, albedo, metallic, roughness);
        lighting += brdf * nDotL * light.color * light.intensity * attenuation;
    }

    glm::vec3 emissive = mat.emissiveFactor;
    if (mat.emissiveTexture >= 0 && mat.emissiveTexture < static_cast<int>(scene.textures.size())) {
        emissive *= glm::vec3(scene.textures[static_cast<size_t>(mat.emissiveTexture)].Sample(hit.uv));
    }

    if (settings.debugView == DebugView::LightingOnly) {
        return ToneMapAndGamma(lighting);
    }
    return ToneMapAndGamma(lighting + emissive);
}

bool Integrator::IntersectScene(const Scene& scene, const BVH& bvh, const Ray& ray, HitInfo& hit, bool useBVH) const {
    if (useBVH && bvh.IsBuilt()) {
        return bvh.Intersect(scene, ray, 1e-4f, 1e30f, hit);
    }

    // Fallback brute-force traversal for validation/debug comparisons against BVH mode.
    bool any = false;
    for (const auto& prim : scene.primitives) {
        for (size_t i = 0; i + 2 < prim.indices.size(); i += 3) {
            const Vertex& v0 = prim.vertices[prim.indices[i + 0]];
            const Vertex& v1 = prim.vertices[prim.indices[i + 1]];
            const Vertex& v2 = prim.vertices[prim.indices[i + 2]];
            const glm::vec3 e1 = v1.position - v0.position;
            const glm::vec3 e2 = v2.position - v0.position;
            const glm::vec3 pvec = glm::cross(ray.direction, e2);
            const float det = glm::dot(e1, pvec);
            if (std::abs(det) < 1e-8f) {
                continue;
            }
            const float invDet = 1.0f / det;
            const glm::vec3 tvec = ray.origin - v0.position;
            const float u = glm::dot(tvec, pvec) * invDet;
            if (u < 0.0f || u > 1.0f) {
                continue;
            }
            const glm::vec3 qvec = glm::cross(tvec, e1);
            const float v = glm::dot(ray.direction, qvec) * invDet;
            if (v < 0.0f || u + v > 1.0f) {
                continue;
            }
            const float t = glm::dot(e2, qvec) * invDet;
            if (t < 1e-4f || t > hit.t) {
                continue;
            }
            const float w = 1.0f - u - v;
            hit.hit = true;
            hit.t = t;
            hit.position = ray.origin + t * ray.direction;
            hit.geometricNormal = glm::normalize(glm::cross(e1, e2));
            hit.shadingNormal = glm::normalize(w * v0.normal + u * v1.normal + v * v2.normal);
            hit.uv = w * v0.uv + u * v1.uv + v * v2.uv;
            hit.tangent = glm::normalize(w * v0.tangent + u * v1.tangent + v * v2.tangent);
            hit.materialIndex = prim.materialIndex;
            any = true;
        }
    }
    return any;
}

bool Integrator::IsShadowed(const Scene& scene, const BVH& bvh, const glm::vec3& origin, const glm::vec3& dir, float maxDistance, bool useBVH) const {
    const Ray shadowRay{origin, dir};
    if (useBVH && bvh.IsBuilt()) {
        return bvh.Occluded(scene, shadowRay, 1e-4f, maxDistance);
    }
    HitInfo h{};
    h.t = maxDistance;
    return IntersectScene(scene, bvh, shadowRay, h, false) && h.t < maxDistance;
}
