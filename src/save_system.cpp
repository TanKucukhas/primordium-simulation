#include "save_system.h"
#include <iostream>
#include <chrono>

bool SaveSystem::saveWorld(const World& world, const ECS& ecs, int tick_count) {
    std::string filename = "saves/primordium_" + std::to_string(tick_count) + ".json";
    return saveToFile(filename, world, ecs, tick_count);
}

bool SaveSystem::loadWorld(World& world, ECS& ecs, int& tick_count) {
    // Load the most recent save
    std::string filename = "saves/primordium_latest.json";
    return loadFromFile(filename, world, ecs, tick_count);
}

bool SaveSystem::saveToFile(const std::string& filename, const World& world, const ECS& ecs, int tick_count) {
    try {
        nlohmann::json save_data;
        
        // Add metadata
        save_data["world_seed"] = 1234; // TODO: Make this configurable
        save_data["tick_count"] = tick_count;
        save_data["timestamp"] = std::chrono::duration_cast<std::chrono::seconds>(
            std::chrono::system_clock::now().time_since_epoch()).count();
        
        // Serialize world and ECS
        save_data["world"] = serializeWorld(world);
        save_data["ecs"] = serializeECS(ecs);
        
        // Write to file
        std::ofstream file(filename);
        if (!file.is_open()) {
            std::cout << "[TIMESTAMP] Could not open save file: " << filename << std::endl;
            return false;
        }
        
        file << save_data.dump(2);
        file.close();
        
        std::cout << "[TIMESTAMP] Saved world state to: " << filename << std::endl;
        return true;
        
    } catch (const std::exception& e) {
        std::cout << "[TIMESTAMP] Save error: " << e.what() << std::endl;
        return false;
    }
}

bool SaveSystem::loadFromFile(const std::string& filename, World& world, ECS& ecs, int& tick_count) {
    try {
        std::ifstream file(filename);
        if (!file.is_open()) {
            std::cout << "[TIMESTAMP] Could not open load file: " << filename << std::endl;
            return false;
        }
        
        nlohmann::json save_data;
        file >> save_data;
        file.close();
        
        // Extract metadata
        tick_count = save_data["tick_count"];
        
        // Deserialize world and ECS
        deserializeWorld(world, save_data["world"]);
        deserializeECS(ecs, save_data["ecs"]);
        
        std::cout << "[TIMESTAMP] Loaded world state from: " << filename << std::endl;
        return true;
        
    } catch (const std::exception& e) {
        std::cout << "[TIMESTAMP] Load error: " << e.what() << std::endl;
        return false;
    }
}

nlohmann::json SaveSystem::serializeWorld(const World& world) {
    nlohmann::json world_data;
    
    world_data["width"] = world.getWidth();
    world_data["height"] = world.getHeight();
    
    nlohmann::json tiles = nlohmann::json::array();
    
    for (int y = 0; y < world.getHeight(); ++y) {
        nlohmann::json row = nlohmann::json::array();
        for (int x = 0; x < world.getWidth(); ++x) {
            const auto& tile = world.getTile(x, y);
            nlohmann::json tile_data;
            tile_data["nutrient_density"] = tile.nutrient_density;
            tile_data["temperature"] = tile.temperature;
            tile_data["light_exposure"] = tile.light_exposure;
            tile_data["radiation"] = tile.radiation;
            tile_data["fluid_flow"] = tile.fluid_flow;
            tile_data["rain"] = tile.rain;
            row.push_back(tile_data);
        }
        tiles.push_back(row);
    }
    
    world_data["tiles"] = tiles;
    return world_data;
}

nlohmann::json SaveSystem::serializeECS(const ECS& ecs) {
    nlohmann::json ecs_data;
    
    auto agents = ecs.getAllComponents<Agent>();
    nlohmann::json agents_array = nlohmann::json::array();
    
    for (const auto* agent : agents) {
        nlohmann::json agent_data;
        agent_data["entity_id"] = agent->entity_id;
        agent_data["x"] = agent->x;
        agent_data["y"] = agent->y;
        agent_data["energy"] = agent->energy;
        agent_data["age"] = agent->age;
        agent_data["genome"] = agent->genome;
        agents_array.push_back(agent_data);
    }
    
    ecs_data["agents"] = agents_array;
    return ecs_data;
}

void SaveSystem::deserializeWorld(World& world, const nlohmann::json& data) {
    // Note: This is a simplified implementation
    // In a real implementation, you'd need to reconstruct the world from the data
    std::cout << "[TIMESTAMP] Deserializing world..." << std::endl;
}

void SaveSystem::deserializeECS(ECS& ecs, const nlohmann::json& data) {
    // Note: This is a simplified implementation
    // In a real implementation, you'd need to reconstruct the ECS from the data
    std::cout << "[TIMESTAMP] Deserializing ECS..." << std::endl;
}
