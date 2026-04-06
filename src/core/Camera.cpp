#include "core/Camera.h"
#include <glm/gtc/constants.hpp>
#include <glm/gtc/matrix_transform.hpp>
#include <cmath>

void Camera::SetPerspective(float verticalFovDegrees, float aspectRatio, float nearPlane, float farPlane) {
    m_fovYDeg = glm::clamp(verticalFovDegrees, 15.0f, 120.0f);
    m_aspect = glm::max(aspectRatio, 0.01f);
    m_near = nearPlane;
    m_far = farPlane;
}

void Camera::SetPosition(const glm::vec3& position) {
    m_position = position;
}

void Camera::SetYawPitch(float yawDeg, float pitchDeg) {
    m_yawDeg = yawDeg;
    m_pitchDeg = glm::clamp(pitchDeg, -89.0f, 89.0f);
}

void Camera::AddYawPitch(float yawDeltaDeg, float pitchDeltaDeg) {
    m_yawDeg += yawDeltaDeg;
    m_pitchDeg = glm::clamp(m_pitchDeg + pitchDeltaDeg, -89.0f, 89.0f);
}

void Camera::MoveLocal(const glm::vec3& localDelta, float deltaTimeSeconds) {
    const glm::vec3 worldDelta =
        Right() * localDelta.x + Up() * localDelta.y + Forward() * localDelta.z;
    m_position += worldDelta * m_moveSpeed * deltaTimeSeconds;
}

void Camera::Zoom(float deltaFovDegrees) {
    m_fovYDeg = glm::clamp(m_fovYDeg + deltaFovDegrees, 15.0f, 120.0f);
}

Ray Camera::GenerateRay(float pixelX, float pixelY, int width, int height) const {
    const float ndcX = (2.0f * ((pixelX + 0.5f) / static_cast<float>(width)) - 1.0f);
    const float ndcY = (1.0f - 2.0f * ((pixelY + 0.5f) / static_cast<float>(height)));

    const float tanHalfFov = std::tan(glm::radians(m_fovYDeg) * 0.5f);
    const glm::vec3 dirView = glm::normalize(glm::vec3(
        ndcX * m_aspect * tanHalfFov,
        ndcY * tanHalfFov,
        -1.0f));
    const glm::vec3 dirWorld =
        glm::normalize(Right() * dirView.x + Up() * dirView.y + Forward() * (-dirView.z));
    return Ray{m_position, dirWorld};
}

glm::vec3 Camera::Forward() const {
    const float yaw = glm::radians(m_yawDeg);
    const float pitch = glm::radians(m_pitchDeg);
    return glm::normalize(glm::vec3(
        std::cos(yaw) * std::cos(pitch),
        std::sin(pitch),
        std::sin(yaw) * std::cos(pitch)));
}

glm::vec3 Camera::Right() const {
    return glm::normalize(glm::cross(Forward(), glm::vec3(0.0f, 1.0f, 0.0f)));
}

glm::vec3 Camera::Up() const {
    return glm::normalize(glm::cross(Right(), Forward()));
}
