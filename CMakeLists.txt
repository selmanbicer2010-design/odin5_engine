cmake_minimum_required(VERSION 3.15)
project(odin5
    VERSION 0.0.0
    LANGUAGES CXX
)

set(CMAKE_CXX_STANDARD 23)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

find_package(glm CONFIG REQUIRED)
find_package(glfw3 CONFIG REQUIRED)
find_package(Vulkan REQUIRED)
find_package(fastgltf CONFIG REQUIRED)

find_path(STB_INCLUDE_DIRS "stb_image.h")

add_executable(odin
    ${CMAKE_CURRENT_SOURCE_DIR}/src/main/main.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/src/main/impl.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/src/platform/graphics/vulkangraphicsapi.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/src/platform/window/glfwwindowapi.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/src/core/file.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/src/core/math/spatial.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/src/engine/runtimemanager.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/src/engine/renderutils.cpp
)

target_include_directories(odin PRIVATE
    ${CMAKE_CURRENT_SOURCE_DIR}/include/
    ${STB_INCLUDE_DIRS}
)

target_link_libraries(odin PRIVATE
    glm::glm
    glfw
    Vulkan::Vulkan
    fastgltf::fastgltf
)

if (WIN32 AND CMAKE_CXX_COMPILER_ID STREQUAL "Clang")
    execute_process(
        COMMAND ${CMAKE_CXX_COMPILER} -print-resource-dir
        OUTPUT_VARIABLE clang_resource_dir
        OUTPUT_STRIP_TRAILING_WHITESPACE
    )
    file(TO_CMAKE_PATH "${clang_resource_dir}" clang_resource_dir)
    target_link_libraries(odin PRIVATE "${clang_resource_dir}/lib/windows/clang_rt.builtins-x86_64.lib")
endif()
