#pragma once

#include <glm/glm.hpp>
#include <string>
#include <vector>

class Texture {
public:
    bool LoadFromFile(const std::string& path, bool srgb);
    bool LoadFromMemoryRGBA(const unsigned char* data, int width, int height, bool srgb);
    [[nodiscard]] glm::vec4 Sample(const glm::vec2& uv) const;
    [[nodiscard]] bool IsValid() const { return !m_pixels.empty(); }

private:
    std::vector<glm::vec4> m_pixels;
    int m_width = 1;
    int m_height = 1;
};
