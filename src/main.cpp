#include <iostream>
#include <memory>
#include <chrono>
#include "world.h"
#include "renderer.h"
#include "ecs.h"
#include "agent.h"
#include "dsl_vm.h"
#include "rules.h"
#include "save_system.h"
// #include "audio_system.h" // Temporarily disabled

class Primordium {
private:
    std::unique_ptr<World> world;
    std::unique_ptr<Renderer> renderer;
    std::unique_ptr<ECS> ecs;
    std::unique_ptr<DSLVM> dsl_vm;
    std::unique_ptr<Rules> rules;
    std::unique_ptr<SaveSystem> save_system;
    // std::unique_ptr<AudioSystem> audio_system; // Temporarily disabled
    
    bool running = true;
    int tick_count = 0;
    const int TARGET_FPS = 60;
    const int TICKS_PER_SECOND = 2; // Much slower simulation
    
public:
    Primordium() {
        std::cout << "[TIMESTAMP] Initializing Primordium..." << std::endl;
        
        // Initialize core systems
        world = std::make_unique<World>(128, 128);
        ecs = std::make_unique<ECS>();
        dsl_vm = std::make_unique<DSLVM>();
        rules = std::make_unique<Rules>(*dsl_vm);
        renderer = std::make_unique<Renderer>(1024, 1024);
        save_system = std::make_unique<SaveSystem>();
        // audio_system = std::make_unique<AudioSystem>();
        
        // Initialize audio
        // audio_system->initialize();
        
        // Load initial rules
        rules->loadFromFile("data/rules.prm");
        
        // Seed the world with initial life
        seedInitialLife();
        
        std::cout << "[TIMESTAMP] Primordium initialized successfully" << std::endl;
    }
    
    void seedInitialLife() {
        std::cout << "[TIMESTAMP] Seeding initial life..." << std::endl;
        
        // Create initial agents in the center of the pond
        int center_x = world->getWidth() / 2;
        int center_y = world->getHeight() / 2;
        
        for (int i = 0; i < 10; ++i) {
            auto agent = ecs->createEntity();
            Agent agent_data;
            agent_data.x = center_x + (rand() % 20 - 10);
            agent_data.y = center_y + (rand() % 20 - 10);
            agent_data.energy = 0.8f;
            agent_data.age = 0;
            agent_data.genome = {0.5f, 0.3f, 0.1f, 0.4f, 0.2f}; // Initial genome
            ecs->addComponent<Agent>(agent, agent_data);
        }
        
        std::cout << "[TIMESTAMP] Seeded 10 initial organisms" << std::endl;
    }
    
    void run() {
        std::cout << "[TIMESTAMP] Starting simulation loop..." << std::endl;
        
        auto last_frame = std::chrono::high_resolution_clock::now();
        auto last_tick = std::chrono::high_resolution_clock::now();
        
        while (running) {
            auto now = std::chrono::high_resolution_clock::now();
            
            // Handle input
            handleInput();
            
            // Update simulation with speed multiplier
            auto tick_duration = std::chrono::duration_cast<std::chrono::milliseconds>(now - last_tick);
            float speed_multiplier = renderer->getSpeedMultiplier();
            int target_interval = 1000 / (TICKS_PER_SECOND * speed_multiplier);
            
            if (tick_duration.count() >= target_interval) {
                updateSimulation();
                last_tick = now;
            }
            
            // Render
            auto frame_duration = std::chrono::duration_cast<std::chrono::milliseconds>(now - last_frame);
            if (frame_duration.count() >= 1000 / TARGET_FPS) {
                render();
                last_frame = now;
            }
            
            // Save checkpoint every 1000 ticks
            if (tick_count % 1000 == 0 && tick_count > 0) {
                saveSystem();
            }
        }
    }
    
    void handleInput() {
        // Handle SDL events
        renderer->handleEvents();
        if (renderer->shouldClose()) {
            running = false;
        }
        
        // Handle mouse clicks
        if (renderer->hasMouseClick()) {
            auto [x, y] = renderer->getMouseClick();
            handleMouseClick(x, y);
        }
    }
    
    void handleMouseClick(int x, int y) {
        // Convert screen coordinates to world coordinates
        int world_x = x / renderer->tile_size;
        int world_y = y / renderer->tile_size;
        
        // Check if click is within world bounds
        if (world_x >= 0 && world_x < world->getWidth() && 
            world_y >= 0 && world_y < world->getHeight()) {
            
            // Play click sound
            // audio_system->playClick();
            
            // Add nutrients at clicked location
            auto& tile = world->getTile(world_x, world_y);
            tile.nutrient_density = std::min(1.0f, tile.nutrient_density + 0.3f);
            
            // Create a small explosion effect
            createExplosionEffect(world_x, world_y);
            
            std::cout << "[TIMESTAMP] Clicked at (" << world_x << ", " << world_y 
                      << ") - Added nutrients" << std::endl;
        }
    }
    
    void createExplosionEffect(int center_x, int center_y) {
        // Create temporary visual effect
        int radius = 3;
        for (int dy = -radius; dy <= radius; ++dy) {
            for (int dx = -radius; dx <= radius; ++dx) {
                int x = center_x + dx;
                int y = center_y + dy;
                
                if (x >= 0 && x < world->getWidth() && y >= 0 && y < world->getHeight()) {
                    float distance = sqrt(dx*dx + dy*dy);
                    if (distance <= radius) {
                        auto& tile = world->getTile(x, y);
                        tile.nutrient_density = std::min(1.0f, tile.nutrient_density + 0.1f);
                    }
                }
            }
        }
    }
    
    void updateSimulation() {
        tick_count++;
        
        // Update world physics
        world->update();
        
        // Apply rules first (for nutrient regeneration)
        rules->applyRules(*world, *ecs);
        
        // Update agents
        updateAgents();
        
        // Output telemetry every 100 ticks
        if (tick_count % 100 == 0) {
            outputTelemetry();
        }
    }
    
    void updateAgents() {
        auto agents = ecs->getAllComponents<Agent>();
        
        for (auto* agent : agents) {
            // Age the agent
            agent->age++;
            
            // Consume energy based on metabolism
            float metabolism = agent->genome[0];
            agent->energy -= metabolism * 0.001f; // Much slower energy consumption
            
            // Try to consume nutrients from current tile (much slower)
            float nutrient_density = world->getNutrientDensity(agent->x, agent->y);
            if (nutrient_density > 0.1f) {
                float consumption = std::min(0.001f, nutrient_density); // Much smaller consumption
                agent->energy += consumption * 0.1f; // Much smaller energy gain
                world->consumeNutrients(agent->x, agent->y, consumption);
            }
            
            // Check for reproduction (very restrictive)
            if (agent->energy > 0.95f && agent->age > 500) {
                reproduce(*agent);
                // audio_system->playReproduction(); // Play reproduction sound
            }
            
            // Random movement
            if (agent->energy > 0.1f) {
                float movement_bias = agent->genome[1];
                if (rand() % 100 < movement_bias * 100) {
                    agent->x += (rand() % 3) - 1;
                    agent->y += (rand() % 3) - 1;
                    
                    // Keep within bounds
                    agent->x = std::max(0, std::min(world->getWidth() - 1, agent->x));
                    agent->y = std::max(0, std::min(world->getHeight() - 1, agent->y));
                }
            }
            
            // Remove dead agents
            if (agent->energy <= 0) {
                ecs->removeEntity(agent->entity_id);
                // audio_system->playDeath(); // Play death sound
            }
        }
    }
    
    void reproduce(Agent& parent) {
        auto child = ecs->createEntity();
        Agent child_agent = parent;
        child_agent.entity_id = child;
        child_agent.energy = 0.5f;
        child_agent.age = 0;
        child_agent.x += (rand() % 3) - 1;
        child_agent.y += (rand() % 3) - 1;
        
        // Mutate genome
        float mutation_rate = parent.genome[2];
        bool mutated = false;
        for (int i = 0; i < 5; ++i) {
            if (rand() % 100 < mutation_rate * 100) {
                child_agent.genome[i] += (rand() % 200 - 100) / 1000.0f;
                child_agent.genome[i] = std::max(0.0f, std::min(1.0f, child_agent.genome[i]));
                mutated = true;
            }
        }
        
        if (mutated) {
            // audio_system->playMutation(); // Play mutation sound
        }
        
        ecs->addComponent<Agent>(child, child_agent);
        parent.energy *= 0.3f; // Parent loses more energy
    }
    
    void outputTelemetry() {
        auto agents = ecs->getAllComponents<Agent>();
        std::cout << "[TIMESTAMP] Tick " << tick_count 
                  << " - Agents: " << agents.size() 
                  << " - Avg Energy: " << calculateAverageEnergy() << std::endl;
    }
    
    float calculateAverageEnergy() {
        auto agents = ecs->getAllComponents<Agent>();
        if (agents.empty()) return 0.0f;
        
        float total_energy = 0.0f;
        for (const auto* agent : agents) {
            total_energy += agent->energy;
        }
        return total_energy / agents.size();
    }
    
    void render() {
        renderer->clear();
        renderer->renderWorld(*world);
        renderer->renderAgents(*ecs);
        
        // Render HUD with current stats
        auto agents = ecs->getAllComponents<Agent>();
        float avg_energy = calculateAverageEnergy();
        renderer->renderHUD(tick_count, agents.size(), avg_energy);
        
        renderer->present();
    }
    
    void saveSystem() {
        std::cout << "[TIMESTAMP] Saving system state..." << std::endl;
        save_system->saveWorld(*world, *ecs, tick_count);
    }
    
    ~Primordium() {
        std::cout << "[TIMESTAMP] Shutting down Primordium..." << std::endl;
    }
};

int main() {
    std::cout << "PRIMORDIUM - Digital Life Simulation" << std::endl;
    std::cout << "From a single pond, existence begins." << std::endl;
    
    try {
        Primordium game;
        game.run();
    } catch (const std::exception& e) {
        std::cerr << "Error: " << e.what() << std::endl;
        return 1;
    }
    
    return 0;
}
