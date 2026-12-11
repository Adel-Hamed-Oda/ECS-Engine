cmake_minimum_required(VERSION 3.20)
project(ECS_Engine VERSION 0.1.0
    DESCRIPTION "Entity Component System Engine"
    LANGUAGES CXX
)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

set(GLFW_BUILD_DOCS OFF CACHE BOOL "" FORCE)
set(GLFW_BUILD_TESTS OFF CACHE BOOL "" FORCE)
set(GLFW_BUILD_EXAMPLES OFF CACHE BOOL "" FORCE)

set(FT_DISABLE_ZLIB     ON CACHE BOOL "" FORCE)
set(FT_DISABLE_BZIP2    ON CACHE BOOL "" FORCE)
set(FT_DISABLE_PNG      ON CACHE BOOL "" FORCE)
set(FT_DISABLE_HARFBUZZ ON CACHE BOOL "" FORCE)
set(FT_DISABLE_BROTLI   ON CACHE BOOL "" FORCE)

set(ASSIMP_BUILD_TESTS          OFF CACHE BOOL "" FORCE)
set(ASSIMP_NO_EXPORT            ON  CACHE BOOL "" FORCE)
set(ASSIMP_INSTALL              OFF CACHE BOOL "" FORCE)
set(ASSIMP_BUILD_ASSIMP_TOOLS   OFF CACHE BOOL "" FORCE)
set(ASSIMP_BUILD_SAMPLES        OFF CACHE BOOL "" FORCE)
set(ASSIMP_WARNINGS_AS_ERRORS   OFF CACHE BOOL "" FORCE)

add_subdirectory(external/glfw)
add_subdirectory(external/glm)
add_subdirectory(external/freetype)
add_subdirectory(external/assimp)

add_library(Engine STATIC
    "Engine.cpp"
    "core/window/Window.cpp"
    "core/scenes/Scene.cpp"
    "core/inbuilt/scenes/DebugScene.cpp"
    "core/inbuilt/components/MeshRenderer.cpp"
    "core/inbuilt/components/TextRenderer.cpp"
    "core/inbuilt/components/ImageRenderer.cpp"
    "core/inbuilt/components/AudioSource.cpp"
    "core/inbuilt/components/BoxCollider3D.cpp"
    "core/inbuilt/components/SphereCollider3D.cpp"
    "core/inbuilt/systems/ButtonSystem.cpp"
    "core/inbuilt/systems/AnimatorSystem.cpp"
    "core/inbuilt/systems/PhysicsSystem.cpp"
    "core/inbuilt/systems/Collider3DHandler.cpp"
    "core/inbuilt/systems/LightCollectionSystem.cpp"
    "core/inbuilt/systems/ShadowMapSystem.cpp"
    "core/inbuilt/systems/SkyboxRenderSystem.cpp"
    "core/inbuilt/systems/WorldSpaceRenderSystem.cpp"
    "core/inbuilt/systems/ScreenSpaceRenderSystem.cpp"
    "core/rendering/Renderer.cpp"
    "core/rendering/material/WorldspaceMaterial.cpp"
    "core/rendering/buffers/VBO.cpp"
    "core/rendering/buffers/EBO.cpp"
    "core/rendering/buffers/VAO.cpp"
    "core/rendering/shader/Shader.cpp"
    "core/rendering/font/Font.cpp"
    "core/rendering/texture/Texture.cpp"
    "core/rendering/texture/TextureMap.cpp"
    "core/rendering/texture/TextureUtils.cpp"
    "core/asset_management/ModelLoader/ModelLoader.cpp"
    "core/asset_management/ModelLoader/MeshLoader.cpp"
    "core/asset_management/ModelLoader/MaterialLoader.cpp"
    "core/asset_management/ModelLoader/TextureLoader.cpp"
    "peripherals/KeyBoard.cpp"
    "peripherals/Mouse.cpp"
    "external/implementations/glad.cpp"
    "external/implementations/stb.cpp"
    "external/implementations/miniaudio.cpp"
)

target_include_directories(Engine PUBLIC
    ${CMAKE_CURRENT_SOURCE_DIR}
    ${CMAKE_CURRENT_SOURCE_DIR}/external
    ${CMAKE_CURRENT_SOURCE_DIR}/external/glm
    ${CMAKE_CURRENT_SOURCE_DIR}/external/glad/include
    ${CMAKE_CURRENT_SOURCE_DIR}/external/glfw/include
    ${CMAKE_CURRENT_SOURCE_DIR}/external/freetype/include
    ${CMAKE_CURRENT_SOURCE_DIR}/external/assimp/include
    ${CMAKE_CURRENT_SOURCE_DIR}/external/stb
    ${CMAKE_CURRENT_SOURCE_DIR}/external/miniaudio
)

find_package(OpenGL REQUIRED)

if(MSVC)
    target_compile_options(Engine PUBLIC /MP)
endif()

target_link_libraries(Engine PUBLIC 
    OpenGL::GL
    glfw
    freetype
    assimp
)