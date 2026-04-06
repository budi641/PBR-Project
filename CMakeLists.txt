cmake_minimum_required(VERSION 3.20)
project(Phase1CpuWhittedRayTracer LANGUAGES C CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

option(RT_USE_SYSTEM_IMGUI "Use installed imgui package" OFF)

if (EXISTS "${CMAKE_CURRENT_SOURCE_DIR}/third_party/SDL/CMakeLists.txt")
    set(SDL_TEST_LIBRARY OFF CACHE BOOL "" FORCE)
    set(SDL_TESTS OFF CACHE BOOL "" FORCE)
    set(SDL_SHARED OFF CACHE BOOL "" FORCE)
    set(SDL_STATIC ON CACHE BOOL "" FORCE)
    add_subdirectory("${CMAKE_CURRENT_SOURCE_DIR}/third_party/SDL" EXCLUDE_FROM_ALL)
else()
    find_package(SDL3 REQUIRED)
endif()

if (EXISTS "${CMAKE_CURRENT_SOURCE_DIR}/third_party/glm/CMakeLists.txt")
    add_subdirectory("${CMAKE_CURRENT_SOURCE_DIR}/third_party/glm" EXCLUDE_FROM_ALL)
else()
    find_package(glm CONFIG REQUIRED)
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
    third_party/mikktspace/mikktspace.c
)

add_executable(raytracer ${SOURCES})

target_compile_definitions(raytracer PRIVATE
    GLM_ENABLE_EXPERIMENTAL
    _CRT_SECURE_NO_WARNINGS
)

target_include_directories(raytracer PRIVATE
    ${CMAKE_CURRENT_SOURCE_DIR}/src
    ${CMAKE_CURRENT_SOURCE_DIR}/third_party
    ${CMAKE_CURRENT_SOURCE_DIR}/third_party/stb
    ${CMAKE_CURRENT_SOURCE_DIR}/third_party/tinygltf
    ${CMAKE_CURRENT_SOURCE_DIR}/third_party/mikktspace
)

target_link_libraries(raytracer PRIVATE SDL3::SDL3 glm::glm)

if (RT_USE_SYSTEM_IMGUI)
    find_package(imgui CONFIG REQUIRED)
    target_link_libraries(raytracer PRIVATE imgui::imgui)
else()
    set(IMGUI_DIR "${CMAKE_CURRENT_SOURCE_DIR}/third_party/imgui")
    target_sources(raytracer PRIVATE
        ${IMGUI_DIR}/imgui.cpp
        ${IMGUI_DIR}/imgui_draw.cpp
        ${IMGUI_DIR}/imgui_tables.cpp
        ${IMGUI_DIR}/imgui_widgets.cpp
        ${IMGUI_DIR}/backends/imgui_impl_sdl3.cpp
        ${IMGUI_DIR}/backends/imgui_impl_sdlrenderer3.cpp
    )
    target_include_directories(raytracer PRIVATE
        ${IMGUI_DIR}
        ${IMGUI_DIR}/backends
    )
endif()

if (MSVC)
    target_compile_options(raytracer PRIVATE /W4 /permissive-)
else()
    target_compile_options(raytracer PRIVATE -Wall -Wextra -Wpedantic)
endif()
