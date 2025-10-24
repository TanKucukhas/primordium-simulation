cmake_minimum_required(VERSION 3.16)
project(Primordium)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

# Find SDL2
find_package(SDL2 REQUIRED)
find_package(SDL2_image REQUIRED)
find_package(SDL2_mixer REQUIRED)
find_package(SDL2_ttf REQUIRED)

# Include directories
include_directories(src)
include_directories(${SDL2_INCLUDE_DIRS})
include_directories(${SDL2_IMAGE_INCLUDE_DIRS})
include_directories(${SDL2_MIXER_INCLUDE_DIRS})
include_directories(${SDL2_TTF_INCLUDE_DIRS})

# Source files
set(SOURCES
    src/main.cpp
    src/world.cpp
    src/ecs.cpp
    src/agent.cpp
    src/dsl_vm.cpp
    src/rules.cpp
    src/renderer.cpp
    src/audio_system.cpp
    src/save_system.cpp
    # src/audio_system.cpp # Temporarily disabled
    src/ai_controller.cpp
)

# Create executable
add_executable(primordium ${SOURCES})

# Link libraries
# SDL2 core
if(TARGET SDL2::SDL2)
    target_link_libraries(primordium SDL2::SDL2)
else()
    target_link_libraries(primordium ${SDL2_LIBRARIES})
endif()

# SDL2_image
if(TARGET SDL2_image::SDL2_image)
    target_link_libraries(primordium SDL2_image::SDL2_image)
else()
    target_link_libraries(primordium ${SDL2_IMAGE_LIBRARIES})
endif()

# SDL2_mixer
if(TARGET SDL2_mixer::SDL2_mixer)
    target_link_libraries(primordium SDL2_mixer::SDL2_mixer)
else()
    target_link_libraries(primordium ${SDL2_MIXER_LIBRARIES})
endif()

# SDL2_ttf
if(TARGET SDL2_ttf::SDL2_ttf)
    target_link_libraries(primordium SDL2_ttf::SDL2_ttf)
else()
    target_link_libraries(primordium ${SDL2_TTF_LIBRARIES})
endif()

# Other libs
target_link_libraries(primordium nlohmann_json::nlohmann_json curl)

# Compiler flags
target_compile_options(primordium PRIVATE -Wall -Wextra -O2)

# Find nlohmann/json
find_package(nlohmann_json REQUIRED)

# Find additional dependencies for tools
find_package(yaml-cpp REQUIRED)
find_package(jsoncpp REQUIRED)

# Add include directories for tools
include_directories(/opt/homebrew/include)

# Add library directories
link_directories(/opt/homebrew/lib)

# Add RNG source
set(SOURCES ${SOURCES} src/rng.cpp)

# Create tools
# Rules linter
add_executable(rules_linter tools/rules_linter.cpp src/rng.cpp)
target_link_libraries(rules_linter yaml-cpp jsoncpp)

# Sandbox simulator
add_executable(sim_sandbox tools/sim_sandbox.cpp src/rng.cpp)
target_link_libraries(sim_sandbox yaml-cpp jsoncpp)

# Judge
add_executable(judge tools/judge.cpp)
target_link_libraries(judge jsoncpp)

# Gatekeeper
add_executable(gatekeeper tools/gatekeeper.cpp)
target_link_libraries(gatekeeper jsoncpp)

# Copy data directory to build
file(COPY data DESTINATION ${CMAKE_BINARY_DIR})

# Copy fonts specifically
file(COPY data/fonts DESTINATION ${CMAKE_BINARY_DIR}/data)
