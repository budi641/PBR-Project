#pragma once

#include "core/Camera.h"
#include "scene/Scene.h"
#include <string>

class GLTFLoader {
public:
    bool Load(const std::string& path, Scene& outScene, Camera& ioCamera);
};
