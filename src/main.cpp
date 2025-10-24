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
#include "audio_system.h"
#include "ai_controller.h"

class Primordium {
private:
    std::unique_ptr<World> world;
    std::unique_ptr<Renderer> renderer;
    std::unique_ptr<ECS> ecs;
    std::unique_ptr<DSLVM> dsl_vm;
    std::unique_ptr<Rules> rules;
    std::unique_ptr<SaveSystem> save_system;
    std::unique_ptr<AudioSystem> audio_system;
    std::unique_ptr<AIController> ai_controller;
    
    // AI HUD data
    std::string last_ai_action = "No action yet";
    int ai_phase_progress = 0;
    
    // Phase system - The First Pond
    int current_phase = 1; // 1: Soup, 2: Competition, 3: Early Ecology
    int phase_transition_tick = 1000; // When to transition to Phase 2
    int phase3_transition_tick = 2000; // When to transition to Phase 3
    bool creature_formed = false;
    bool competition_emerged = false;
    int creature_formation_threshold = 5; // Minimum agents to form creature
    int competition_threshold = 20; // Minimum agents for competition
    
    bool running = true;
    int tick_count = 0;
    const int TARGET_FPS = 60;
    const int TICKS_PER_SECOND = 2; // Much slower simulation
    
public:
    Primordium() {
        std::cout << "[TIMESTAMP] Initializing Primordium..." << std::endl;
        
        // Initialize core systems - The First Pond (512x512)
        world = std::make_unique<World>(512, 512);
        ecs = std::make_unique<ECS>();
        dsl_vm = std::make_unique<DSLVM>();
        rules = std::make_unique<Rules>(*dsl_vm);
        renderer = std::make_unique<Renderer>(1024, 1024);
        save_system = std::make_unique<SaveSystem>();
        audio_system = std::make_unique<AudioSystem>();
        
        // Initialize audio
        audio_system->initialize();
        
        // Initialize AI controller
        ai_controller = std::make_unique<AIController>();
        ai_controller->initialize("llama3.2:1b");
        ai_controller->setActionCallback([this](const AIAction& action) {
            executeAIAction(action);
        });
        ai_controller->start();
        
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
            if (audio_system) audio_system->playClick();
        }
        
        // Handle mouse drag
        if (renderer->hasMouseDrag()) {
            auto [x, y] = renderer->getMouseDrag();
            handleMouseClick(x, y);
        }
    }
    
    void handleMouseClick(int x, int y) {
        // Convert screen coordinates to world coordinates
        int world_x = x / renderer->tile_size;
        int world_y = y / renderer->tile_size;
        
        // Debug output for coordinate conversion
        std::cout << "[DEBUG] Screen click: (" << x << ", " << y 
                  << ") -> World: (" << world_x << ", " << world_y 
                  << ") [tile_size: " << renderer->tile_size 
                  << ", world_size: " << world->getWidth() << "x" << world->getHeight() << "]" << std::endl;
        
        // Check if click is within world bounds
        if (world_x >= 0 && world_x < world->getWidth() && 
            world_y >= 0 && world_y < world->getHeight()) {
            
            // Play click sound
            if (audio_system) audio_system->playClick();
            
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
    
    void executeAIAction(const AIAction& action) {
        std::cout << "[TIMESTAMP] AI Action: " << action.description << std::endl;
        
        // Update AI HUD data
        last_ai_action = action.description;
        
        switch (action.type) {
            case AIAction::ADJUST_TEMPERATURE:
                // Adjust world temperature
                for (int y = 0; y < world->getHeight(); ++y) {
                    for (int x = 0; x < world->getWidth(); ++x) {
                        auto& tile = world->getTile(x, y);
                        tile.temperature = std::max(0.0f, std::min(100.0f, tile.temperature + action.intensity * 5.0f));
                    }
                }
                break;
                
            case AIAction::ADJUST_NUTRIENTS:
                // Add nutrients at target location
                if (action.target_x >= 0 && action.target_x < world->getWidth() && 
                    action.target_y >= 0 && action.target_y < world->getHeight()) {
                    auto& tile = world->getTile(action.target_x, action.target_y);
                    tile.nutrient_density = std::min(1.0f, tile.nutrient_density + action.intensity);
                }
                break;
                
            case AIAction::CREATE_AGENT:
                // Create new agent at target location
                if (action.target_x >= 0 && action.target_x < world->getWidth() && 
                    action.target_y >= 0 && action.target_y < world->getHeight()) {
                    createAIAgent(action.target_x, action.target_y);
                }
                break;
                
            case AIAction::REMOVE_AGENT:
                // Remove random agent if population is too high
                if (action.intensity > 0.5f) {
                    auto agents = ecs->getAllComponents<Agent>();
                    if (!agents.empty()) {
                        int random_index = rand() % agents.size();
                        ecs->removeEntity(agents[random_index]->entity_id);
                    }
                }
                break;
                
            case AIAction::MODIFY_AGENT_GENOME:
                // Modify random agent's genome
                if (action.intensity > 0.0f) {
                    auto agents = ecs->getAllComponents<Agent>();
                    if (!agents.empty()) {
                        int random_index = rand() % agents.size();
                        auto& agent = agents[random_index];
                        for (int i = 0; i < 5; ++i) {
                            agent->genome[i] += (rand() % 200 - 100) / 1000.0f * action.intensity;
                            agent->genome[i] = std::max(0.0f, std::min(1.0f, agent->genome[i]));
                        }
                    }
                }
                break;
                
            case AIAction::ADJUST_MUTATION_RATE:
                // This would affect the mutation rate in the rules
                // For now, just log it
                std::cout << "[TIMESTAMP] AI adjusted mutation rate by: " << action.intensity << std::endl;
                break;
                
            case AIAction::CHANGE_PHASE:
                // Change to next phase
                std::cout << "[TIMESTAMP] AI requested phase change" << std::endl;
                break;
        }
    }
    
    void createAIAgent(int x, int y) {
        auto entity = ecs->createEntity();
        Agent agent;
        agent.entity_id = entity;
        agent.energy = 0.5f;
        agent.age = 0;
        agent.x = x;
        agent.y = y;
        
        // Random genome
        for (int i = 0; i < 5; ++i) {
            agent.genome[i] = (rand() % 1000) / 1000.0f;
        }
        
        ecs->addComponent<Agent>(entity, agent);
    }
    
    void sendObservationToAI() {
        if (!ai_controller) return;
        
        AIObservation obs;
        obs.tick_count = tick_count;
        
        auto agents = ecs->getAllComponents<Agent>();
        obs.agent_count = agents.size();
        
        if (!agents.empty()) {
            float total_energy = 0.0f;
            float total_age = 0.0f;
            for (const auto& agent : agents) {
                total_energy += agent->energy;
                total_age += agent->age;
            }
            obs.avg_energy = total_energy / agents.size();
            obs.avg_age = total_age / agents.size();
        } else {
            obs.avg_energy = 0.0f;
            obs.avg_age = 0.0f;
        }
        
        // Calculate world averages
        float total_temp = 0.0f;
        float total_nutrients = 0.0f;
        int tile_count = world->getWidth() * world->getHeight();
        
        for (int y = 0; y < world->getHeight(); ++y) {
            for (int x = 0; x < world->getWidth(); ++x) {
                auto& tile = world->getTile(x, y);
                total_temp += tile.temperature;
                total_nutrients += tile.nutrient_density;
            }
        }
        
        obs.world_temperature = total_temp / tile_count;
        obs.world_nutrient_density = total_nutrients / tile_count;
        
        // Collect agent genomes
        obs.agent_genomes.clear();
        for (const auto& agent : agents) {
            for (int i = 0; i < 5; ++i) {
                obs.agent_genomes.push_back(agent->genome[i]);
            }
        }
        
        obs.current_phase = ai_controller->getCurrentPhase();
        
        ai_controller->submitObservation(obs);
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
        
        // Update phase system
        updatePhaseSystem();
        
        // Send observation to AI every 50 ticks
        if (tick_count % 50 == 0) {
            sendObservationToAI();
        }
        
        // Update AI phase progress
        ai_phase_progress = (tick_count % 1000) / 10; // 0-100% over 1000 ticks
    }
    
    void updatePhaseSystem() {
        auto agents = ecs->getAllComponents<Agent>();
        
        // Phase 1: The Soup - Check if creature has formed
        if (!creature_formed && current_phase == 1) {
            if (agents.size() >= creature_formation_threshold) {
                // Check if agents are clustered (simple distance check)
                bool clustered = true;
                if (agents.size() > 1) {
                    float avg_x = 0, avg_y = 0;
                    for (const auto& agent : agents) {
                        avg_x += agent->x;
                        avg_y += agent->y;
                    }
                    avg_x /= agents.size();
                    avg_y /= agents.size();
                    
                    float max_distance = 0;
                    for (const auto& agent : agents) {
                        float distance = sqrt((agent->x - avg_x) * (agent->x - avg_x) + 
                                            (agent->y - avg_y) * (agent->y - avg_y));
                        max_distance = std::max(max_distance, distance);
                    }
                    
                    clustered = max_distance < 50.0f; // Within 50 tiles for pond
                }
                
                if (clustered) {
                    creature_formed = true;
                    std::cout << "[TIMESTAMP] Life emerges in the soup! Transitioning to Phase 2..." << std::endl;
                }
            }
        }
        
        // Phase 2: Competition Emerges - Check if competition has emerged
        if (!competition_emerged && current_phase == 2) {
            if (agents.size() >= competition_threshold) {
                competition_emerged = true;
                std::cout << "[TIMESTAMP] Competition emerges! Transitioning to Phase 3..." << std::endl;
            }
        }
        
        // Phase transitions
        if (current_phase == 1 && (creature_formed || tick_count >= phase_transition_tick)) {
            current_phase = 2;
            std::cout << "[TIMESTAMP] Phase 2: Competition Emerges!" << std::endl;
            last_ai_action = "Ecosystem competition begins";
        }
        else if (current_phase == 2 && (competition_emerged || tick_count >= phase3_transition_tick)) {
            current_phase = 3;
            std::cout << "[TIMESTAMP] Phase 3: Early Ecology!" << std::endl;
            last_ai_action = "Complex ecological relationships form";
        }
        
        // Update AI phase progress
        if (current_phase == 1) {
            ai_phase_progress = std::min(100, (tick_count * 100) / phase_transition_tick);
        } else if (current_phase == 2) {
            ai_phase_progress = std::min(100, ((tick_count - phase_transition_tick) * 100) / (phase3_transition_tick - phase_transition_tick));
        } else {
            ai_phase_progress = 100;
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
                if (audio_system) audio_system->playReproduction(); // Play reproduction sound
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
                if (audio_system) audio_system->playDeath(); // Play death sound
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
            if (audio_system) audio_system->playMutation(); // Play mutation sound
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
        
        // Render AI HUD
        std::string phase_desc = "The Soup";
        if (current_phase == 2) {
            phase_desc = "Competition";
        } else if (current_phase == 3) {
            phase_desc = "Early Ecology";
        }
        std::string phase_string = "Phase " + std::to_string(current_phase) + ": " + phase_desc;
        float world_temp = 0.0f, world_nutrients = 0.0f;
        
        // Calculate world averages
        int tile_count = world->getWidth() * world->getHeight();
        for (int y = 0; y < world->getHeight(); ++y) {
            for (int x = 0; x < world->getWidth(); ++x) {
                auto& tile = world->getTile(x, y);
                world_temp += tile.temperature;
                world_nutrients += tile.nutrient_density;
            }
        }
        world_temp /= tile_count;
        world_nutrients /= tile_count;
        
        renderer->renderAIHUD(phase_string, last_ai_action, world_temp, world_nutrients, ai_phase_progress);
        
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
