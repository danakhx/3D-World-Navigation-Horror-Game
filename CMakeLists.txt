cmake_minimum_required(VERSION 3.14)
project(AsylumHorror C CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

# The Lab 4 template's .lib files are MSVC builds and cannot be linked by
# MinGW, so GLFW and Assimp are built from source instead.
# (The first build takes a few minutes because of Assimp.)
include(FetchContent)

# ---------- GLFW (window + input) ----------
set(GLFW_BUILD_DOCS OFF CACHE BOOL "" FORCE)
set(GLFW_BUILD_TESTS OFF CACHE BOOL "" FORCE)
set(GLFW_BUILD_EXAMPLES OFF CACHE BOOL "" FORCE)
set(GLFW_INSTALL OFF CACHE BOOL "" FORCE)
FetchContent_Declare(glfw
    URL https://github.com/glfw/glfw/archive/refs/tags/3.4.tar.gz
)
FetchContent_MakeAvailable(glfw)
# ---------- Dear ImGui (GUI buttons) ----------
FetchContent_Declare(imgui
    GIT_REPOSITORY https://github.com/ocornut/imgui.git
    GIT_TAG v1.90.9-docking
)

FetchContent_MakeAvailable(imgui)

# ---------- Assimp (3D model loading) ----------
# Only the importers we need (.obj, .fbx, .gltf/.glb, .dae) to keep the build fast.
set(BUILD_SHARED_LIBS OFF CACHE BOOL "" FORCE)
set(ASSIMP_BUILD_TESTS OFF CACHE BOOL "" FORCE)
set(ASSIMP_BUILD_ASSIMP_TOOLS OFF CACHE BOOL "" FORCE)
set(ASSIMP_INSTALL OFF CACHE BOOL "" FORCE)
set(ASSIMP_NO_EXPORT ON CACHE BOOL "" FORCE)
set(ASSIMP_WARNINGS_AS_ERRORS OFF CACHE BOOL "" FORCE)
# Use the computer's own zlib if it has one (Mac/Linux), otherwise build Assimp's copy (Windows)
find_package(ZLIB QUIET)
if(ZLIB_FOUND)
    set(ASSIMP_BUILD_ZLIB OFF CACHE BOOL "" FORCE)
else()
    set(ASSIMP_BUILD_ZLIB ON CACHE BOOL "" FORCE)
endif()
set(ASSIMP_BUILD_ALL_IMPORTERS_BY_DEFAULT OFF CACHE BOOL "" FORCE)
set(ASSIMP_BUILD_OBJ_IMPORTER ON CACHE BOOL "" FORCE)
set(ASSIMP_BUILD_FBX_IMPORTER ON CACHE BOOL "" FORCE)
set(ASSIMP_BUILD_GLTF_IMPORTER ON CACHE BOOL "" FORCE)
set(ASSIMP_BUILD_COLLADA_IMPORTER ON CACHE BOOL "" FORCE)
FetchContent_Declare(assimp
    URL https://github.com/assimp/assimp/archive/refs/tags/v5.4.3.tar.gz
)
FetchContent_MakeAvailable(assimp)

find_package(OpenGL REQUIRED)

file(GLOB SOURCES CONFIGURE_DEPENDS Template/src/*.cpp)

add_executable(AsylumHorror
    ${SOURCES}
    Template/src/glad.c

    # Dear ImGui core
    ${imgui_SOURCE_DIR}/imgui.cpp
    ${imgui_SOURCE_DIR}/imgui_draw.cpp
    ${imgui_SOURCE_DIR}/imgui_tables.cpp
    ${imgui_SOURCE_DIR}/imgui_widgets.cpp

    # GLFW and OpenGL rendering backends
    ${imgui_SOURCE_DIR}/backends/imgui_impl_glfw.cpp
    ${imgui_SOURCE_DIR}/backends/imgui_impl_opengl3.cpp
)

# Template/include: camera.h, shader.h, mesh.h, model.h, glad, KHR, glm
# Template/lib:     stb_image.h
target_include_directories(AsylumHorror PRIVATE
    Template/include
    Template/lib
    ${imgui_SOURCE_DIR}
    ${imgui_SOURCE_DIR}/backends
)
target_link_libraries(AsylumHorror PRIVATE glfw assimp OpenGL::GL)

# Absolute path to Template/src/ so shaders and models load no matter which
# directory the exe is launched from (e.g. build/).
# Use it in code like:  RESOURCES_DIR "model.vert"
target_compile_definitions(AsylumHorror PRIVATE
    RESOURCES_DIR="${CMAKE_SOURCE_DIR}/Template/src/"
)

# Bundle the MinGW runtime into the .exe so it runs on every teammate's PC.
if(MINGW)
    target_link_options(AsylumHorror PRIVATE -static-libgcc -static-libstdc++)
endif()
# Temporary Joker FBX diagnostic tool (disabled: inspect_joker.cpp is not in the repo)
# add_executable(InspectJoker inspect_joker.cpp)
# target_link_libraries(InspectJoker PRIVATE assimp)