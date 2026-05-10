cmake_minimum_required(VERSION 3.20)

project(RocketMoonSimulation LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

include(FetchContent)

# SFML is downloaded and built by CMake during the first configure step.
# Static build makes launching from VS Code simpler on Windows because no SFML DLLs are needed.
set(BUILD_SHARED_LIBS OFF CACHE BOOL "" FORCE)
set(SFML_BUILD_AUDIO OFF CACHE BOOL "" FORCE)
set(SFML_BUILD_NETWORK OFF CACHE BOOL "" FORCE)
set(SFML_BUILD_EXAMPLES OFF CACHE BOOL "" FORCE)
set(SFML_BUILD_DOC OFF CACHE BOOL "" FORCE)

FetchContent_Declare(
    SFML
    GIT_REPOSITORY https://github.com/SFML/SFML.git
    GIT_TAG 2.6.1
)

FetchContent_MakeAvailable(SFML)

add_executable(RocketMoonSim
    src/main.cpp
)

target_link_libraries(RocketMoonSim PRIVATE sfml-graphics)

if(MSVC)
    target_compile_options(RocketMoonSim PRIVATE /W4 /permissive-)
else()
    target_compile_options(RocketMoonSim PRIVATE -Wall -Wextra -Wpedantic)
endif()

# Copy image assets next to the executable after build.
add_custom_command(TARGET RocketMoonSim POST_BUILD
    COMMAND ${CMAKE_COMMAND} -E copy_directory
    ${CMAKE_SOURCE_DIR}/assets
    $<TARGET_FILE_DIR:RocketMoonSim>/assets
)
