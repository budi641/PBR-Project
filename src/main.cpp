#include "acceleration/BVH.h"
#include "core/Camera.h"
#include "core/Renderer.h"
#include "gltf/GLTFLoader.h"
#include "platform/Input.h"
#include "platform/Window.h"
#include "ui/ImGuiLayer.h"

#include <stb_image_write.h>

#include <SDL3/SDL.h>
#include <array>
#include <cmath>
#include <filesystem>
#include <iostream>

namespace {
bool SaveScreenshot(const std::string& filePath, int width, int height, const std::vector<uint32_t>& framebuffer) {
    return stbi_write_png(filePath.c_str(), width, height, 4, framebuffer.data(), width * 4) != 0;
}

std::filesystem::path ResolveScenePath(const std::string& sceneFile, const std::filesystem::path& exeDir) {
    const std::array<std::filesystem::path, 6> candidates{
        std::filesystem::current_path() / "test-scenes" / sceneFile,
        std::filesystem::current_path() / ".." / "test-scenes" / sceneFile,
        std::filesystem::current_path() / ".." / ".." / "test-scenes" / sceneFile,
        exeDir / "test-scenes" / sceneFile,
        exeDir / ".." / "test-scenes" / sceneFile,
        exeDir / ".." / ".." / "test-scenes" / sceneFile
    };
    for (const auto& c : candidates) {
        std::error_code ec;
        const std::filesystem::path normalized = std::filesystem::weakly_canonical(c, ec);
        if (!ec && std::filesystem::exists(normalized)) {
            return normalized;
        }
    }
    return std::filesystem::current_path() / "test-scenes" / sceneFile;
}
}

int main(int argc, char** argv) {
    std::filesystem::path exeDir = std::filesystem::current_path();
    if (argc > 0 && argv != nullptr && argv[0] != nullptr) {
        exeDir = std::filesystem::absolute(std::filesystem::path(argv[0])).parent_path();
    }

    if (!SDL_Init(SDL_INIT_VIDEO)) {
        std::cerr << "Failed to init SDL3\n";
        return 1;
    }

    Window window;
    if (!window.Create("Phase 1 CPU Whitted Ray Tracer", 1280, 720)) {
        std::cerr << "Failed to create SDL window/renderer\n";
        SDL_Quit();
        return 1;
    }

    ImGuiLayer imgui;
    if (!imgui.Initialize(window.GetHandle(), window.GetRenderer())) {
        std::cerr << "Failed to initialize ImGui\n";
        window.Destroy();
        SDL_Quit();
        return 1;
    }

    SDL_Texture* presentTexture = SDL_CreateTexture(
        window.GetRenderer(),
        SDL_PIXELFORMAT_RGBA32,
        SDL_TEXTUREACCESS_STREAMING,
        1280,
        720);

    Camera camera;
    camera.SetPerspective(60.0f, 1280.0f / 720.0f, 0.1f, 1000.0f);
    camera.SetPosition(glm::vec3(5.0f, 1.0f, 0.0f));
    camera.SetYawPitch(180.0f, 0.0f);

    Scene scene;
    BVH bvh;
    GLTFLoader loader;

    const std::array<std::string, 3> sceneFiles{
        "cornell-box-1.glb",
        "cornell-box-2.glb",
        "sponza.glb"
    };

    const std::filesystem::path initialScene = ResolveScenePath(sceneFiles[0], exeDir);
    if (loader.Load(initialScene.string(), scene, camera)) {
        bvh.Build(scene);
    } else {
        std::cerr << "Failed to load initial scene: " << initialScene.string() << "\n";
    }

    Renderer renderer;
    renderer.Resize(1280, 720);
    renderer.SetScene(&scene, &bvh);

    UiState uiState;
    Input input;
    InputState inputState;
    uint64_t frameCounter = 0;
    uint64_t perfFreq = SDL_GetPerformanceFrequency();
    uint64_t prevTicks = SDL_GetPerformanceCounter();
    bool running = true;

    SDL_SetWindowRelativeMouseMode(window.GetHandle(), false);
    SDL_ShowCursor();
    bool relativeMouseMode = false;

    while (running) {
        const uint64_t now = SDL_GetPerformanceCounter();
        const float dt = static_cast<float>(now - prevTicks) / static_cast<float>(perfFreq);
        prevTicks = now;
        input.BeginFrame(inputState);

        SDL_Event event;
        while (SDL_PollEvent(&event)) {
            imgui.ProcessEvent(event);
            input.ProcessEvent(event, inputState);
            if (event.type == SDL_EVENT_WINDOW_RESIZED) {
                const int w = event.window.data1;
                const int h = event.window.data2;
                renderer.Resize(w, h);
                camera.SetPerspective(60.0f, static_cast<float>(w) / static_cast<float>(h), 0.1f, 1000.0f);
                SDL_DestroyTexture(presentTexture);
                presentTexture = SDL_CreateTexture(
                    window.GetRenderer(),
                    SDL_PIXELFORMAT_RGBA32,
                    SDL_TEXTUREACCESS_STREAMING,
                    w,
                    h);
            }
        }

        if (inputState.quitRequested) {
            running = false;
        }

        const bool wantsLook = inputState.rightMouseDown && !imgui.WantsMouseCapture();
        if (wantsLook != relativeMouseMode) {
            relativeMouseMode = wantsLook;
            SDL_SetWindowRelativeMouseMode(window.GetHandle(), relativeMouseMode);
            if (relativeMouseMode) {
                SDL_HideCursor();
            } else {
                SDL_ShowCursor();
            }
        }

        if (wantsLook) {
            const float mouseSensitivity = 0.12f;
            camera.AddYawPitch(inputState.mouseDeltaX * mouseSensitivity, -inputState.mouseDeltaY * mouseSensitivity);
        }
        if (!imgui.WantsKeyboardCapture()) {
            glm::vec3 move(0.0f);
            if (inputState.keyW) { move.z += 1.0f; }
            if (inputState.keyS) { move.z -= 1.0f; }
            if (inputState.keyA) { move.x -= 1.0f; }
            if (inputState.keyD) { move.x += 1.0f; }
            if (inputState.keyQ) { move.y -= 1.0f; }
            if (inputState.keyE) { move.y += 1.0f; }
            if (glm::length(move) > 0.0f) {
                camera.MoveLocal(glm::normalize(move), dt);
            }
            if (std::abs(inputState.scrollDelta) > 0.0f) {
                camera.Zoom(-inputState.scrollDelta * 3.0f);
            }
        }

        if (uiState.requestLoadScene) {
            uiState.requestLoadScene = false;
            const std::filesystem::path scenePath = ResolveScenePath(sceneFiles[static_cast<size_t>(uiState.selectedScene)], exeDir);
            if (loader.Load(scenePath.string(), scene, camera)) {
                bvh.Build(scene);
            } else {
                std::cerr << "Failed to load scene: " << scenePath.string() << "\n";
            }
        }

        IntegratorSettings settings;
        settings.useBVH = uiState.useBVH;
        settings.debugView = uiState.debugView;
        renderer.SetSettings(settings);
        renderer.Render(camera);

        if (inputState.takeScreenshot) {
            std::filesystem::create_directories("screenshots");
            const std::string name = "screenshots/shot_" + std::to_string(frameCounter) + ".png";
            SaveScreenshot(name, renderer.Width(), renderer.Height(), renderer.Framebuffer());
        }

        SDL_UpdateTexture(
            presentTexture,
            nullptr,
            renderer.Framebuffer().data(),
            renderer.Width() * static_cast<int>(sizeof(uint32_t)));

        imgui.BeginFrame();
        imgui.Draw(uiState, camera, dt * 1000.0f, renderer.RaysThisFrame());

        window.PresentTexture(presentTexture);
        imgui.EndFrame(window.GetRenderer());
        SDL_RenderPresent(window.GetRenderer());
        ++frameCounter;
    }

    SDL_DestroyTexture(presentTexture);
    imgui.Shutdown();
    window.Destroy();
    SDL_Quit();
    return 0;
}
