# PRIMORDIUM - Digital Life Simulation

"From a single pond, existence begins."

## Overview

Primordium is a persistent simulation of digital life that begins with a pond of simple proto-organisms that adapt and evolve under physical and chemical laws. A small on-device AI model proposes changes to these laws, effectively rewriting the "physics" of the world over time.

## Features

- **Emergent Evolution**: Life, physics, and AI logic evolve through rule mutation
- **Perpetual Simulation**: The world persists indefinitely; time never resets
- **Indirect Control**: Influence through temperature, radiation, and nutrient flow
- **AI Self-Adaptation**: Embedded AI refines or rewrites rulesets through observed telemetry
- **Transparency**: Every change is logged, testable, and reversible

## Building

### Prerequisites

- CMake 3.16+
- C++17 compatible compiler
- SDL2
- SDL2_image
- nlohmann/json

### macOS (Apple Silicon)

```bash
# Install dependencies
brew install sdl2 sdl2_image cmake

# Build
mkdir build
cd build
cmake ..
make

# Run
./primordium
```

### Linux

```bash
# Install dependencies (Ubuntu/Debian)
sudo apt-get install libsdl2-dev libsdl2-image-dev cmake build-essential

# Build
mkdir build
cd build
cmake ..
make

# Run
./primordium
```

## Project Structure

```
primordium/
├── src/
│   ├── main.cpp          # Main game loop
│   ├── world.h/cpp       # World grid and physics
│   ├── ecs.h/cpp         # Entity Component System
│   ├── agent.h/cpp       # Agent behaviors
│   ├── dsl_vm.h/cpp      # DSL Virtual Machine
│   ├── rules.h/cpp       # Rule system
│   ├── renderer.h/cpp    # SDL2 rendering
│   └── save_system.h/cpp # Save/load system
├── data/
│   └── rules.prm         # Initial rules
├── saves/                # Save files
└── CMakeLists.txt
```

## Core Systems

### World Grid
- 128×128 to 512×512 tile world
- Each tile stores: nutrient density, temperature, light exposure, radiation, fluid flow
- Physical simulation with diffusion and environmental effects

### Organisms
- Each agent has a compact genome: [metabolism, movement_bias, mutation_rate, photosynthesis, aggression]
- Genomes mutate slightly upon reproduction
- Agents consume nutrients, reproduce, and die based on energy

### Rules Engine
- Rules written in a tiny DSL
- Hot-swappable at runtime
- Validated before application
- Examples:
  - `rule nutrient_regen(tile) = clamp(0.01 + rain(tile)*0.2, 0, 1)`
  - `rule reproduction(agent) = energy(agent) > 0.8`

### AI Integration
- External process reads telemetry
- Proposes rule patches as JSON
- Engine validates patches before applying
- Supports rollback and testing

## Usage

1. Run the simulation: `./primordium`
2. Watch the digital life evolve
3. Use hot-reload to modify rules during simulation
4. Save/load world states
5. Export telemetry for AI analysis

## Development Roadmap

- [x] Core engine and world grid
- [x] Agents with genomes and metabolism
- [x] Basic mutation and reproduction
- [x] DSL rule interpreter
- [x] Hot reloadable rules
- [x] SDL2 visualization
- [x] Save/load system
- [ ] AI patch prototype
- [ ] Validation gates
- [ ] UI polish
- [ ] Timelapse viewer

## License

MIT License - See LICENSE file for details.
