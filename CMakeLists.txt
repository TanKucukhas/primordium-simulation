cmake_minimum_required(VERSION 3.16)
project(Primordium)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

# Find SDL2
find_package(SDL2 REQUIRED)
find_package(SDL2_image REQUIRED)
find_package(SDL2_mixer REQUIRED)

# Include directories
include_directories(src)
include_directories(${SDL2_INCLUDE_DIRS})
include_directories(${SDL2_IMAGE_INCLUDE_DIRS})
include_directories(${SDL2_MIXER_INCLUDE_DIRS})

# Source files
set(SOURCES
    src/main.cpp
    src/world.cpp
    src/ecs.cpp
    src/agent.cpp
    src/dsl_vm.cpp
    src/rules.cpp
    src/renderer.cpp
    src/save_system.cpp
    # src/audio_system.cpp # Temporarily disabled
)

# Create executable
add_executable(primordium ${SOURCES})

# Link libraries
target_link_libraries(primordium 
    ${SDL2_LIBRARIES} 
    ${SDL2_IMAGE_LIBRARIES}
    # ${SDL2_MIXER_LIBRARIES} # Temporarily disabled
    nlohmann_json::nlohmann_json
)

# Compiler flags
target_compile_options(primordium PRIVATE -Wall -Wextra -O2)

# Find nlohmann/json
find_package(nlohmann_json REQUIRED)
