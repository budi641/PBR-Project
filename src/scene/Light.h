#pragma once

#include <glm/glm.hpp>

enum class LightType {
    Directional,
    Point,
    Spot
};

struct Light {
    LightType type = LightType::Point;
    glm::vec3 position{0.0f};
    glm::vec3 direction{0.0f, -1.0f, 0.0f};
    glm::vec3 color{1.0f};
    float intensity = 1.0f;
    float range = 1000.0f;
    float innerConeAngle = 0.2f;
    float outerConeAngle = 0.5f;
};
