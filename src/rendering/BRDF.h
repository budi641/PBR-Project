#pragma once

#include <glm/glm.hpp>

namespace BRDF {
glm::vec3 FresnelSchlick(float cosTheta, const glm::vec3& f0);
float DistributionGGX(const glm::vec3& n, const glm::vec3& h, float roughness);
float GeometrySchlickGGX(float nDotV, float roughness);
float GeometrySmith(const glm::vec3& n, const glm::vec3& v, const glm::vec3& l, float roughness);
glm::vec3 EvaluateCookTorrance(
    const glm::vec3& n,
    const glm::vec3& v,
    const glm::vec3& l,
    const glm::vec3& albedo,
    float metallic,
    float roughness);
}
