#pragma once

#include "scene/Light.h"
#include "scene/Material.h"
#include "scene/Mesh.h"
#include "scene/Texture.h"
#include <vector>

struct Scene {
    std::vector<MeshPrimitive> primitives;
    std::vector<Material> materials;
    std::vector<Texture> textures;
    std::vector<Light> lights;
};
