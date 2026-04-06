#include "scene/Texture.h"

#include <stb_image.h>

#include <glm/common.hpp>
#include <cmath>

namespace {
float SrgbToLinear(float x) {
    if (x <= 0.04045f) {
        return x / 12.92f;
    }
    return std::pow((x + 0.055f) / 1.055f, 2.4f);
}
}

bool Texture::LoadFromFile(const std::string& path, bool srgb) {
    int comp = 0;
    unsigned char* data = stbi_load(path.c_str(), &m_width, &m_height, &comp, STBI_rgb_alpha);
    if (data == nullptr) {
        m_pixels.clear();
        return false;
    }

    m_pixels.resize(static_cast<size_t>(m_width) * static_cast<size_t>(m_height));
    for (int y = 0; y < m_height; ++y) {
        for (int x = 0; x < m_width; ++x) {
            const int idx = (y * m_width + x) * 4;
            glm::vec4 px(
                data[idx + 0] / 255.0f,
                data[idx + 1] / 255.0f,
                data[idx + 2] / 255.0f,
                data[idx + 3] / 255.0f);
            if (srgb) {
                px.r = SrgbToLinear(px.r);
                px.g = SrgbToLinear(px.g);
                px.b = SrgbToLinear(px.b);
            }
            m_pixels[static_cast<size_t>(y) * static_cast<size_t>(m_width) + static_cast<size_t>(x)] = px;
        }
    }
    stbi_image_free(data);
    return true;
}

bool Texture::LoadFromMemoryRGBA(const unsigned char* data, int width, int height, bool srgb) {
    if (data == nullptr || width <= 0 || height <= 0) {
        return false;
    }
    m_width = width;
    m_height = height;
    m_pixels.resize(static_cast<size_t>(m_width) * static_cast<size_t>(m_height));
    for (int y = 0; y < m_height; ++y) {
        for (int x = 0; x < m_width; ++x) {
            const int idx = (y * m_width + x) * 4;
            glm::vec4 px(
                data[idx + 0] / 255.0f,
                data[idx + 1] / 255.0f,
                data[idx + 2] / 255.0f,
                data[idx + 3] / 255.0f);
            if (srgb) {
                px.r = SrgbToLinear(px.r);
                px.g = SrgbToLinear(px.g);
                px.b = SrgbToLinear(px.b);
            }
            m_pixels[static_cast<size_t>(y) * static_cast<size_t>(m_width) + static_cast<size_t>(x)] = px;
        }
    }
    return true;
}

glm::vec4 Texture::Sample(const glm::vec2& uv) const {
    if (m_pixels.empty()) {
        return glm::vec4(1.0f);
    }
    const float u = uv.x - std::floor(uv.x);
    const float v = uv.y - std::floor(uv.y);
    const int x = glm::clamp(static_cast<int>(u * static_cast<float>(m_width)), 0, m_width - 1);
    const int y = glm::clamp(static_cast<int>((1.0f - v) * static_cast<float>(m_height)), 0, m_height - 1);
    return m_pixels[static_cast<size_t>(y) * static_cast<size_t>(m_width) + static_cast<size_t>(x)];
}
