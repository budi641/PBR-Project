#pragma once

#include "core/Ray.h"
#include <glm/glm.hpp>

class Camera {
public:
    void SetPerspective(float verticalFovDegrees, float aspectRatio, float nearPlane, float farPlane);
    void SetPosition(const glm::vec3& position);
    void SetYawPitch(float yawDeg, float pitchDeg);
    void AddYawPitch(float yawDeltaDeg, float pitchDeltaDeg);
    void MoveLocal(const glm::vec3& localDelta, float deltaTimeSeconds);
    void Zoom(float deltaFovDegrees);

    [[nodiscard]] Ray GenerateRay(float pixelX, float pixelY, int width, int height) const;
    [[nodiscard]] glm::vec3 Forward() const;
    [[nodiscard]] glm::vec3 Right() const;
    [[nodiscard]] glm::vec3 Up() const;
    [[nodiscard]] const glm::vec3& Position() const { return m_position; }
    [[nodiscard]] glm::vec2 YawPitch() const { return {m_yawDeg, m_pitchDeg}; }

private:
    float m_fovYDeg = 60.0f;
    float m_aspect = 16.0f / 9.0f;
    float m_near = 0.1f;
    float m_far = 1000.0f;
    glm::vec3 m_position{5.0f, 0.0f, 0.0f};
    float m_yawDeg = 180.0f;
    float m_pitchDeg = 0.0f;
    float m_moveSpeed = 3.5f;
};
