cmake_minimum_required(VERSION 4.0)

project(
  panlid2
  LANGUAGES CXX
)

set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

find_package(Catch2 3 REQUIRED)
find_path(MINIAUDIO_INCLUDE_DIRS "miniaudio.h" REQUIRED)
find_package(glm REQUIRED)
find_package(magic_enum REQUIRED)
find_package(SDL3 REQUIRED)
find_package(SDL3_image REQUIRED)
find_package(spdlog CONFIG REQUIRED)
find_package(Stb REQUIRED)

include(${PROJECT_SOURCE_DIR}/cmake/copy_assets.cmake)
include(${PROJECT_SOURCE_DIR}/cmake/project_helpers.cmake)
include(${PROJECT_SOURCE_DIR}/cmake/slang_shaders.cmake)

enable_testing()

add_subdirectory(src)
add_subdirectory(tests)

add_subdirectory(examples)
