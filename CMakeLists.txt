cmake_minimum_required(VERSION 3.20)
project(Phase1CpuWhittedRayTracer LANGUAGES C CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

option(RT_USE_SYSTEM_IMGUI "Use installed imgui package" OFF)
option(RT_AUTO_FETCH_DEPS "Auto-download dependencies when missing" ON)

set(RT_VENDOR_DIR "${CMAKE_CURRENT_SOURCE_DIR}/third_party")

if (RT_AUTO_FETCH_DEPS)
    include(FetchContent)
endif()

# ---------------- SDL3 ----------------
find_package(SDL3 QUIET)
if (NOT TARGET SDL3::SDL3)
    if (EXISTS "${RT_VENDOR_DIR}/SDL/CMakeLists.txt")
        set(SDL_TEST_LIBRARY OFF CACHE BOOL "" FORCE)
        set(SDL_TESTS OFF CACHE BOOL "" FORCE)
        set(SDL_SHARED OFF CACHE BOOL "" FORCE)
        set(SDL_STATIC ON CACHE BOOL "" FORCE)
        add_subdirectory("${RT_VENDOR_DIR}/SDL" EXCLUDE_FROM_ALL)
    elseif (RT_AUTO_FETCH_DEPS)
        FetchContent_Declare(
            sdl3
            GIT_REPOSITORY https://github.com/libsdl-org/SDL.git
            GIT_TAG release-3.2.16
            GIT_SHALLOW TRUE
        )
        set(SDL_TEST_LIBRARY OFF CACHE BOOL "" FORCE)
        set(SDL_TESTS OFF CACHE BOOL "" FORCE)
        set(SDL_SHARED OFF CACHE BOOL "" FORCE)
        set(SDL_STATIC ON CACHE BOOL "" FORCE)
        FetchContent_MakeAvailable(sdl3)
    else()
        message(FATAL_ERROR "SDL3 not found. Install it, vendor it in third_party/SDL, or set RT_AUTO_FETCH_DEPS=ON.")
    endif()
endif()

if (NOT TARGET SDL3::SDL3)
    if (TARGET SDL3::SDL3-static)
        add_library(SDL3::SDL3 ALIAS SDL3::SDL3-static)
    else()
        message(FATAL_ERROR "SDL3 target not available after dependency resolution.")
    endif()
endif()

# ---------------- glm ----------------
find_package(glm CONFIG QUIET)
if (NOT TARGET glm::glm)
    if (EXISTS "${RT_VENDOR_DIR}/glm/CMakeLists.txt")
        add_subdirectory("${RT_VENDOR_DIR}/glm" EXCLUDE_FROM_ALL)
    elseif (RT_AUTO_FETCH_DEPS)
        FetchContent_Declare(
            glm
            GIT_REPOSITORY https://github.com/g-truc/glm.git
            GIT_TAG 1.0.1
            GIT_SHALLOW TRUE
        )
        FetchContent_MakeAvailable(glm)
    else()
        message(FATAL_ERROR "glm not found. Install it, vendor it in third_party/glm, or set RT_AUTO_FETCH_DEPS=ON.")
    endif()
endif()

# ---------------- tinygltf / stb / mikktspace / imgui source roots ----------------
set(RT_TINYGLTF_DIR "${RT_VENDOR_DIR}/tinygltf")
if (NOT EXISTS "${RT_TINYGLTF_DIR}/tiny_gltf.h")
    if (RT_AUTO_FETCH_DEPS)
        FetchContent_Declare(
            tinygltf
            GIT_REPOSITORY https://github.com/syoyo/tinygltf.git
            GIT_TAG v2.9.5
            GIT_SHALLOW TRUE
        )
        FetchContent_MakeAvailable(tinygltf)
        set(RT_TINYGLTF_DIR "${tinygltf_SOURCE_DIR}")
    else()
        message(FATAL_ERROR "tinygltf not found. Vendor it in third_party/tinygltf or set RT_AUTO_FETCH_DEPS=ON.")
    endif()
endif()

set(RT_STB_DIR "${RT_VENDOR_DIR}/stb")
if (NOT EXISTS "${RT_STB_DIR}/stb_image.h")
    if (RT_AUTO_FETCH_DEPS)
        FetchContent_Declare(
            stb
            GIT_REPOSITORY https://github.com/nothings/stb.git
            GIT_TAG master
            GIT_SHALLOW TRUE
        )
        FetchContent_MakeAvailable(stb)
        set(RT_STB_DIR "${stb_SOURCE_DIR}")
    else()
        message(FATAL_ERROR "stb not found. Vendor it in third_party/stb or set RT_AUTO_FETCH_DEPS=ON.")
    endif()
endif()

set(RT_MIKKTSPACE_DIR "${RT_VENDOR_DIR}/mikktspace")
if (NOT EXISTS "${RT_MIKKTSPACE_DIR}/mikktspace.c")
    if (RT_AUTO_FETCH_DEPS)
        FetchContent_Declare(
            mikktspace
            GIT_REPOSITORY https://github.com/mmikk/MikkTSpace.git
            GIT_TAG master
            GIT_SHALLOW TRUE
        )
        FetchContent_MakeAvailable(mikktspace)
        set(RT_MIKKTSPACE_DIR "${mikktspace_SOURCE_DIR}")
    else()
        message(FATAL_ERROR "MikkTSpace not found. Vendor it in third_party/mikktspace or set RT_AUTO_FETCH_DEPS=ON.")
    endif()
endif()
set(RT_MIKKTSPACE_C "${RT_MIKKTSPACE_DIR}/mikktspace.c")

if (RT_USE_SYSTEM_IMGUI)
    find_package(imgui CONFIG REQUIRED)
else()
    set(RT_IMGUI_DIR "${RT_VENDOR_DIR}/imgui")
    if (NOT EXISTS "${RT_IMGUI_DIR}/imgui.cpp")
        if (RT_AUTO_FETCH_DEPS)
            FetchContent_Declare(
                imgui
                GIT_REPOSITORY https://github.com/ocornut/imgui.git
                GIT_TAG v1.91.8
                GIT_SHALLOW TRUE
            )
            FetchContent_MakeAvailable(imgui)
            set(RT_IMGUI_DIR "${imgui_SOURCE_DIR}")
        else()
            message(FATAL_ERROR "ImGui not found. Vendor it in third_party/imgui or set RT_AUTO_FETCH_DEPS=ON.")
        endif()
    endif()
endif()

set(SOURCES
    src/main.cpp
    src/core/Camera.cpp
    src/core/Renderer.cpp
    src/scene/Texture.cpp
    src/scene/StbImpl.cpp
    src/gltf/GLTFLoader.cpp
    src/acceleration/BVH.cpp
    src/rendering/Integrator.cpp
    src/platform/Window.cpp
    src/platform/Input.cpp
    src/ui/ImGuiLayer.cpp
    ${RT_MIKKTSPACE_C}
)

add_executable(raytracer ${SOURCES})

target_compile_definitions(raytracer PRIVATE
    GLM_ENABLE_EXPERIMENTAL
    _CRT_SECURE_NO_WARNINGS
)

target_include_directories(raytracer PRIVATE
    src
    ${RT_STB_DIR}
    ${RT_TINYGLTF_DIR}
    ${RT_MIKKTSPACE_DIR}
)

target_link_libraries(raytracer PRIVATE SDL3::SDL3 glm::glm)

if (RT_USE_SYSTEM_IMGUI)
    target_link_libraries(raytracer PRIVATE imgui::imgui)
else()
    target_sources(raytracer PRIVATE
        ${RT_IMGUI_DIR}/imgui.cpp
        ${RT_IMGUI_DIR}/imgui_draw.cpp
        ${RT_IMGUI_DIR}/imgui_tables.cpp
        ${RT_IMGUI_DIR}/imgui_widgets.cpp
        ${RT_IMGUI_DIR}/backends/imgui_impl_sdl3.cpp
        ${RT_IMGUI_DIR}/backends/imgui_impl_sdlrenderer3.cpp
    )
    target_include_directories(raytracer PRIVATE
        ${RT_IMGUI_DIR}
        ${RT_IMGUI_DIR}/backends
    )
endif()

if (MSVC)
    target_compile_options(raytracer PRIVATE /W4 /permissive-)
else()
    target_compile_options(raytracer PRIVATE -Wall -Wextra -Wpedantic)
endif()
