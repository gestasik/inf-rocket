cmake_minimum_required(VERSION 3.20)

project(RocketMoonSimulation LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

include(FetchContent)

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
    src/InputController.cpp
    src/Renderer.cpp
    src/Rocket.cpp
    src/Simulation.cpp
)

target_include_directories(RocketMoonSim PRIVATE include)
target_link_libraries(RocketMoonSim PRIVATE sfml-graphics)

if(MSVC)
    target_compile_options(RocketMoonSim PRIVATE /W4 /permissive-)
else()
    target_compile_options(RocketMoonSim PRIVATE -Wall -Wextra -Wpedantic)
endif()

add_custom_command(TARGET RocketMoonSim POST_BUILD
    COMMAND ${CMAKE_COMMAND} -E copy_directory
    ${CMAKE_SOURCE_DIR}/assets
    $<TARGET_FILE_DIR:RocketMoonSim>/assets
)
