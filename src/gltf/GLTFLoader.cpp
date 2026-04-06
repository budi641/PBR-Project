#include "gltf/GLTFLoader.h"

#define TINYGLTF_IMPLEMENTATION
#define TINYGLTF_NO_STB_IMAGE_WRITE
#include <tiny_gltf.h>

#include <glm/gtc/matrix_transform.hpp>
#include <glm/gtc/type_ptr.hpp>
#include <glm/gtx/quaternion.hpp>
#include <mikktspace.h>

#include <filesystem>
#include <functional>
#include <iostream>
#include <limits>

namespace {
template <typename T>
const T* AccessorData(const tinygltf::Model& model, int accessorIndex) {
    const tinygltf::Accessor& accessor = model.accessors[static_cast<size_t>(accessorIndex)];
    const tinygltf::BufferView& view = model.bufferViews[static_cast<size_t>(accessor.bufferView)];
    const tinygltf::Buffer& buffer = model.buffers[static_cast<size_t>(view.buffer)];
    return reinterpret_cast<const T*>(buffer.data.data() + view.byteOffset + accessor.byteOffset);
}

glm::mat4 NodeTransform(const tinygltf::Node& node) {
    glm::mat4 transform(1.0f);
    if (node.matrix.size() == 16) {
        transform = glm::make_mat4(node.matrix.data());
    } else {
        if (node.translation.size() == 3) {
            transform = glm::translate(transform, glm::vec3(
                static_cast<float>(node.translation[0]),
                static_cast<float>(node.translation[1]),
                static_cast<float>(node.translation[2])));
        }
        if (node.rotation.size() == 4) {
            const glm::quat q(
                static_cast<float>(node.rotation[3]),
                static_cast<float>(node.rotation[0]),
                static_cast<float>(node.rotation[1]),
                static_cast<float>(node.rotation[2]));
            transform *= glm::mat4_cast(q);
        }
        if (node.scale.size() == 3) {
            transform = glm::scale(transform, glm::vec3(
                static_cast<float>(node.scale[0]),
                static_cast<float>(node.scale[1]),
                static_cast<float>(node.scale[2])));
        }
    }
    return transform;
}

void ComputeNormals(MeshPrimitive& prim) {
    for (auto& v : prim.vertices) {
        v.normal = glm::vec3(0.0f);
    }
    for (size_t i = 0; i + 2 < prim.indices.size(); i += 3) {
        Vertex& a = prim.vertices[prim.indices[i + 0]];
        Vertex& b = prim.vertices[prim.indices[i + 1]];
        Vertex& c = prim.vertices[prim.indices[i + 2]];
        const glm::vec3 n = glm::cross(b.position - a.position, c.position - a.position);
        a.normal += n;
        b.normal += n;
        c.normal += n;
    }
    for (auto& v : prim.vertices) {
        const float len2 = glm::dot(v.normal, v.normal);
        v.normal = (len2 > 1e-12f) ? glm::normalize(v.normal) : glm::vec3(0.0f, 1.0f, 0.0f);
    }
}

struct MikkContext {
    MeshPrimitive* prim;
};

int GetNumFaces(const SMikkTSpaceContext* ctx) {
    auto* m = static_cast<MikkContext*>(ctx->m_pUserData);
    return static_cast<int>(m->prim->indices.size() / 3);
}

int GetNumVertsOfFace(const SMikkTSpaceContext*, int) {
    return 3;
}

void GetPosition(const SMikkTSpaceContext* ctx, float outPos[3], int face, int vert) {
    auto* m = static_cast<MikkContext*>(ctx->m_pUserData);
    const uint32_t idx = m->prim->indices[static_cast<size_t>(face * 3 + vert)];
    const glm::vec3 p = m->prim->vertices[idx].position;
    outPos[0] = p.x; outPos[1] = p.y; outPos[2] = p.z;
}

void GetNormal(const SMikkTSpaceContext* ctx, float outNrm[3], int face, int vert) {
    auto* m = static_cast<MikkContext*>(ctx->m_pUserData);
    const uint32_t idx = m->prim->indices[static_cast<size_t>(face * 3 + vert)];
    const glm::vec3 n = m->prim->vertices[idx].normal;
    outNrm[0] = n.x; outNrm[1] = n.y; outNrm[2] = n.z;
}

void GetTexCoord(const SMikkTSpaceContext* ctx, float outUv[2], int face, int vert) {
    auto* m = static_cast<MikkContext*>(ctx->m_pUserData);
    const uint32_t idx = m->prim->indices[static_cast<size_t>(face * 3 + vert)];
    const glm::vec2 uv = m->prim->vertices[idx].uv;
    outUv[0] = uv.x; outUv[1] = uv.y;
}

void SetTSpaceBasic(const SMikkTSpaceContext* ctx, const float tangent[3], float sign, int face, int vert) {
    auto* m = static_cast<MikkContext*>(ctx->m_pUserData);
    const uint32_t idx = m->prim->indices[static_cast<size_t>(face * 3 + vert)];
    m->prim->vertices[idx].tangent = glm::vec4(tangent[0], tangent[1], tangent[2], sign);
}

void GenerateTangents(MeshPrimitive& prim) {
    MikkContext user{&prim};
    SMikkTSpaceInterface iface{};
    iface.m_getNumFaces = GetNumFaces;
    iface.m_getNumVerticesOfFace = GetNumVertsOfFace;
    iface.m_getPosition = GetPosition;
    iface.m_getNormal = GetNormal;
    iface.m_getTexCoord = GetTexCoord;
    iface.m_setTSpaceBasic = SetTSpaceBasic;
    SMikkTSpaceContext ctx{};
    ctx.m_pInterface = &iface;
    ctx.m_pUserData = &user;
    genTangSpaceDefault(&ctx);
}
}

bool GLTFLoader::Load(const std::string& path, Scene& outScene, Camera& ioCamera) {
    outScene = Scene{};

    tinygltf::Model model;
    tinygltf::TinyGLTF loader;
    std::string err;
    std::string warn;
    const bool isGlb = std::filesystem::path(path).extension() == ".glb";
    const bool ok = isGlb ? loader.LoadBinaryFromFile(&model, &err, &warn, path) : loader.LoadASCIIFromFile(&model, &err, &warn, path);
    if (!warn.empty()) {
        std::cout << "GLTF warning: " << warn << "\n";
    }
    if (!err.empty()) {
        std::cout << "GLTF error: " << err << "\n";
    }
    if (!ok) {
        return false;
    }

    const std::filesystem::path baseDir = std::filesystem::path(path).parent_path();
    outScene.textures.reserve(model.images.size());
    for (const tinygltf::Image& image : model.images) {
        Texture tex;
        if (!image.image.empty() && image.component == 4) {
            tex.LoadFromMemoryRGBA(image.image.data(), image.width, image.height, true);
        } else if (!image.uri.empty()) {
            tex.LoadFromFile((baseDir / image.uri).string(), true);
        }
        outScene.textures.push_back(std::move(tex));
    }

    outScene.materials.reserve(model.materials.size());
    for (const tinygltf::Material& m : model.materials) {
        Material mat{};
        if (m.values.count("baseColorFactor") > 0) {
            const auto& f = m.values.at("baseColorFactor").ColorFactor();
            mat.baseColorFactor = glm::vec4(static_cast<float>(f[0]), static_cast<float>(f[1]), static_cast<float>(f[2]), static_cast<float>(f[3]));
        }
        if (m.values.count("roughnessFactor") > 0) {
            mat.roughnessFactor = static_cast<float>(m.values.at("roughnessFactor").Factor());
        }
        if (m.values.count("metallicFactor") > 0) {
            mat.metallicFactor = static_cast<float>(m.values.at("metallicFactor").Factor());
        }
        if (m.values.count("baseColorTexture") > 0) {
            mat.baseColorTexture = m.values.at("baseColorTexture").TextureIndex();
        }
        if (m.values.count("metallicRoughnessTexture") > 0) {
            mat.metallicRoughnessTexture = m.values.at("metallicRoughnessTexture").TextureIndex();
        }
        if (m.additionalValues.count("normalTexture") > 0) {
            mat.normalTexture = m.additionalValues.at("normalTexture").TextureIndex();
        }
        if (m.additionalValues.count("occlusionTexture") > 0) {
            mat.occlusionTexture = m.additionalValues.at("occlusionTexture").TextureIndex();
        }
        if (m.additionalValues.count("emissiveTexture") > 0) {
            mat.emissiveTexture = m.additionalValues.at("emissiveTexture").TextureIndex();
        }
        outScene.materials.push_back(mat);
    }
    if (outScene.materials.empty()) {
        outScene.materials.emplace_back();
    }

    std::function<void(const tinygltf::Primitive&, const glm::mat4&)> appendPrimitive =
        [&](const tinygltf::Primitive& prim, const glm::mat4& world) {
            MeshPrimitive outPrim{};
            outPrim.materialIndex = (prim.material >= 0) ? prim.material : 0;

            auto pIt = prim.attributes.find("POSITION");
            if (pIt == prim.attributes.end()) {
                return;
            }
            const auto& posAcc = model.accessors[static_cast<size_t>(pIt->second)];
            const int vertexCount = posAcc.count;
            outPrim.vertices.resize(static_cast<size_t>(vertexCount));

            const glm::vec3* positions = AccessorData<glm::vec3>(model, pIt->second);
            for (int i = 0; i < vertexCount; ++i) {
                outPrim.vertices[static_cast<size_t>(i)].position = glm::vec3(world * glm::vec4(positions[i], 1.0f));
            }

            auto nIt = prim.attributes.find("NORMAL");
            const bool hasNormals = (nIt != prim.attributes.end());
            if (hasNormals) {
                const glm::vec3* normals = AccessorData<glm::vec3>(model, nIt->second);
                const glm::mat3 normalMat = glm::mat3(glm::transpose(glm::inverse(world)));
                for (int i = 0; i < vertexCount; ++i) {
                    outPrim.vertices[static_cast<size_t>(i)].normal = glm::normalize(normalMat * normals[i]);
                }
            }

            auto uvIt = prim.attributes.find("TEXCOORD_0");
            if (uvIt != prim.attributes.end()) {
                const glm::vec2* uvs = AccessorData<glm::vec2>(model, uvIt->second);
                for (int i = 0; i < vertexCount; ++i) {
                    outPrim.vertices[static_cast<size_t>(i)].uv = uvs[i];
                }
            }

            auto tIt = prim.attributes.find("TANGENT");
            if (tIt != prim.attributes.end()) {
                const glm::vec4* tangents = AccessorData<glm::vec4>(model, tIt->second);
                for (int i = 0; i < vertexCount; ++i) {
                    const glm::vec3 t = glm::normalize(glm::mat3(world) * glm::vec3(tangents[i]));
                    outPrim.vertices[static_cast<size_t>(i)].tangent = glm::vec4(t, tangents[i].w);
                }
            }

            const tinygltf::Accessor& indexAccessor = model.accessors[static_cast<size_t>(prim.indices)];
            outPrim.indices.resize(static_cast<size_t>(indexAccessor.count));
            const tinygltf::BufferView& indexView = model.bufferViews[static_cast<size_t>(indexAccessor.bufferView)];
            const tinygltf::Buffer& indexBuffer = model.buffers[static_cast<size_t>(indexView.buffer)];
            const unsigned char* indexData = indexBuffer.data.data() + indexView.byteOffset + indexAccessor.byteOffset;
            if (indexAccessor.componentType == TINYGLTF_COMPONENT_TYPE_UNSIGNED_SHORT) {
                const auto* inds = reinterpret_cast<const uint16_t*>(indexData);
                for (size_t i = 0; i < outPrim.indices.size(); ++i) {
                    outPrim.indices[i] = inds[i];
                }
            } else if (indexAccessor.componentType == TINYGLTF_COMPONENT_TYPE_UNSIGNED_INT) {
                const auto* inds = reinterpret_cast<const uint32_t*>(indexData);
                for (size_t i = 0; i < outPrim.indices.size(); ++i) {
                    outPrim.indices[i] = inds[i];
                }
            } else if (indexAccessor.componentType == TINYGLTF_COMPONENT_TYPE_UNSIGNED_BYTE) {
                const auto* inds = reinterpret_cast<const uint8_t*>(indexData);
                for (size_t i = 0; i < outPrim.indices.size(); ++i) {
                    outPrim.indices[i] = inds[i];
                }
            }

            if (!hasNormals) {
                ComputeNormals(outPrim);
            }

            if (tIt == prim.attributes.end()) {
                GenerateTangents(outPrim);
            }

            outScene.primitives.push_back(std::move(outPrim));
        };

    std::function<void(int, const glm::mat4&)> collectNodeMeshes = [&](int nodeIndex, const glm::mat4& parent) {
        const tinygltf::Node& node = model.nodes[static_cast<size_t>(nodeIndex)];
        const glm::mat4 world = parent * NodeTransform(node);
        if (node.mesh >= 0 && node.mesh < static_cast<int>(model.meshes.size())) {
            const tinygltf::Mesh& mesh = model.meshes[static_cast<size_t>(node.mesh)];
            for (const tinygltf::Primitive& prim : mesh.primitives) {
                appendPrimitive(prim, world);
            }
        }
        for (int child : node.children) {
            collectNodeMeshes(child, world);
        }
    };
    if (model.defaultScene >= 0 && model.defaultScene < static_cast<int>(model.scenes.size())) {
        for (int nodeIndex : model.scenes[static_cast<size_t>(model.defaultScene)].nodes) {
            collectNodeMeshes(nodeIndex, glm::mat4(1.0f));
        }
    } else if (!model.scenes.empty()) {
        for (int nodeIndex : model.scenes.front().nodes) {
            collectNodeMeshes(nodeIndex, glm::mat4(1.0f));
        }
    }

    // KHR_lights_punctual
    std::vector<Light> gltfLights;
    auto extIt = model.extensions.find("KHR_lights_punctual");
    if (extIt != model.extensions.end()) {
        const tinygltf::Value::Object& obj = extIt->second.Get<tinygltf::Value::Object>();
        auto lightsIt = obj.find("lights");
        if (lightsIt != obj.end()) {
            const auto& lights = lightsIt->second.Get<tinygltf::Value::Array>();
            for (const auto& l : lights) {
                Light light{};
                const std::string type = l.Get("type").Get<std::string>();
                if (type == "directional") {
                    light.type = LightType::Directional;
                } else if (type == "spot") {
                    light.type = LightType::Spot;
                } else {
                    light.type = LightType::Point;
                }
                if (l.Has("color")) {
                    const auto& c = l.Get("color").Get<tinygltf::Value::Array>();
                    light.color = glm::vec3(static_cast<float>(c[0].Get<double>()), static_cast<float>(c[1].Get<double>()), static_cast<float>(c[2].Get<double>()));
                }
                if (l.Has("intensity")) {
                    light.intensity = static_cast<float>(l.Get("intensity").Get<double>());
                }
                if (l.Has("range")) {
                    light.range = static_cast<float>(l.Get("range").Get<double>());
                }
                gltfLights.push_back(light);
            }
        }
    }
    std::function<void(int, const glm::mat4&)> collectNodeLights = [&](int nodeIndex, const glm::mat4& parent) {
        const tinygltf::Node& node = model.nodes[static_cast<size_t>(nodeIndex)];
        const glm::mat4 world = parent * NodeTransform(node);
        auto nodeExtIt = node.extensions.find("KHR_lights_punctual");
        if (nodeExtIt != node.extensions.end() && nodeExtIt->second.IsObject()) {
            const auto& extObj = nodeExtIt->second.Get<tinygltf::Value::Object>();
            auto lightIdxIt = extObj.find("light");
            if (lightIdxIt != extObj.end()) {
                const int lightIndex = lightIdxIt->second.Get<int>();
                if (lightIndex >= 0 && lightIndex < static_cast<int>(gltfLights.size())) {
                    Light light = gltfLights[static_cast<size_t>(lightIndex)];
                    light.position = glm::vec3(world * glm::vec4(0, 0, 0, 1));
                    light.direction = glm::normalize(glm::vec3(world * glm::vec4(0, 0, -1, 0)));
                    outScene.lights.push_back(light);
                }
            }
        }
        for (int child : node.children) {
            collectNodeLights(child, world);
        }
    };
    if (model.defaultScene >= 0 && model.defaultScene < static_cast<int>(model.scenes.size())) {
        for (int nodeIndex : model.scenes[static_cast<size_t>(model.defaultScene)].nodes) {
            collectNodeLights(nodeIndex, glm::mat4(1.0f));
        }
    }
    if (outScene.lights.empty()) {
        glm::vec3 boundsMin(std::numeric_limits<float>::max());
        glm::vec3 boundsMax(std::numeric_limits<float>::lowest());
        for (const auto& prim : outScene.primitives) {
            for (const auto& v : prim.vertices) {
                boundsMin = glm::min(boundsMin, v.position);
                boundsMax = glm::max(boundsMax, v.position);
            }
        }
        const bool hasGeometry =
            boundsMin.x <= boundsMax.x && boundsMin.y <= boundsMax.y && boundsMin.z <= boundsMax.z;
        const glm::vec3 center = hasGeometry ? (boundsMin + boundsMax) * 0.5f : glm::vec3(0.0f);
        const glm::vec3 extent = hasGeometry ? (boundsMax - boundsMin) : glm::vec3(2.0f);
        const float radius = glm::max(glm::length(extent), 2.0f);

        Light fallback{};
        fallback.type = LightType::Point;
        fallback.position = center + glm::vec3(0.0f, glm::max(extent.y, 1.0f) * 0.35f, 0.0f);
        fallback.color = glm::vec3(1.0f);
        fallback.intensity = 80.0f;
        fallback.range = radius * 2.0f;
        outScene.lights.push_back(fallback);
    }

    if (!model.cameras.empty()) {
        const auto& cam = model.cameras.front();
        if (cam.type == "perspective") {
            ioCamera.SetPerspective(glm::degrees(static_cast<float>(cam.perspective.yfov)), 16.0f / 9.0f, static_cast<float>(cam.perspective.znear), static_cast<float>(cam.perspective.zfar));
        }
    }
    return true;
}
