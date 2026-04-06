#include "ui/ImGuiLayer.h"

#include <imgui.h>
#include <backends/imgui_impl_sdl3.h>
#include <backends/imgui_impl_sdlrenderer3.h>

bool ImGuiLayer::Initialize(SDL_Window* window, SDL_Renderer* renderer) {
    IMGUI_CHECKVERSION();
    ImGui::CreateContext();
    ImGui::StyleColorsDark();
    return ImGui_ImplSDL3_InitForSDLRenderer(window, renderer) &&
           ImGui_ImplSDLRenderer3_Init(renderer);
}

void ImGuiLayer::Shutdown() {
    ImGui_ImplSDLRenderer3_Shutdown();
    ImGui_ImplSDL3_Shutdown();
    ImGui::DestroyContext();
}

void ImGuiLayer::BeginFrame() {
    ImGui_ImplSDLRenderer3_NewFrame();
    ImGui_ImplSDL3_NewFrame();
    ImGui::NewFrame();
}

void ImGuiLayer::Draw(UiState& uiState, const Camera& camera, float frameTimeMs, uint64_t raysThisFrame) {
    ImGui::Begin("Ray Tracer Debug");

    ImGui::Text("Scene Selection");
    const char* current = m_sceneNames[static_cast<size_t>(uiState.selectedScene)].c_str();
    if (ImGui::BeginCombo("Scene", current)) {
        for (int i = 0; i < static_cast<int>(m_sceneNames.size()); ++i) {
            bool selected = (uiState.selectedScene == i);
            if (ImGui::Selectable(m_sceneNames[static_cast<size_t>(i)].c_str(), selected)) {
                uiState.selectedScene = i;
            }
            if (selected) {
                ImGui::SetItemDefaultFocus();
            }
        }
        ImGui::EndCombo();
    }
    if (ImGui::Button("Load Scene")) {
        uiState.requestLoadScene = true;
    }

    ImGui::Separator();
    ImGui::Text("Render Settings");
    ImGui::Checkbox("Use BVH", &uiState.useBVH);
    const char* modes[] = {"Final", "Normals", "UV", "Albedo", "Lighting"};
    int modeIndex = static_cast<int>(uiState.debugView);
    if (ImGui::Combo("Debug View", &modeIndex, modes, IM_ARRAYSIZE(modes))) {
        uiState.debugView = static_cast<DebugView>(modeIndex);
    }

    ImGui::Separator();
    ImGui::Text("Camera");
    const glm::vec3 pos = camera.Position();
    const glm::vec3 fwd = camera.Forward();
    ImGui::Text("Pos: %.2f %.2f %.2f", pos.x, pos.y, pos.z);
    ImGui::Text("Dir: %.2f %.2f %.2f", fwd.x, fwd.y, fwd.z);

    ImGui::Separator();
    ImGui::Text("Performance");
    ImGui::Text("Frame time: %.2f ms", frameTimeMs);
    ImGui::Text("Rays/frame: %llu", static_cast<unsigned long long>(raysThisFrame));

    ImGui::End();
}

void ImGuiLayer::EndFrame(SDL_Renderer* renderer) {
    ImGui::Render();
    ImGui_ImplSDLRenderer3_RenderDrawData(ImGui::GetDrawData(), renderer);
}

void ImGuiLayer::ProcessEvent(const SDL_Event& event) {
    ImGui_ImplSDL3_ProcessEvent(&event);
}

bool ImGuiLayer::WantsMouseCapture() const {
    return ImGui::GetIO().WantCaptureMouse;
}

bool ImGuiLayer::WantsKeyboardCapture() const {
    return ImGui::GetIO().WantCaptureKeyboard;
}
