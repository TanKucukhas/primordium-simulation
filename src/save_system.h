#pragma once

#include "world.h"
#include "ecs.h"
#include <string>
#include <fstream>
#include <nlohmann/json.hpp>

class SaveSystem {
public:
    SaveSystem() = default;
    
    // Save world and ECS state
    bool saveWorld(const World& world, const ECS& ecs, int tick_count);
    
    // Load world and ECS state
    bool loadWorld(World& world, ECS& ecs, int& tick_count);
    
    // Save to specific file
    bool saveToFile(const std::string& filename, const World& world, const ECS& ecs, int tick_count);
    
    // Load from specific file
    bool loadFromFile(const std::string& filename, World& world, ECS& ecs, int& tick_count);
    
private:
    // Helper functions for serialization
    nlohmann::json serializeWorld(const World& world);
    nlohmann::json serializeECS(const ECS& ecs);
    
    void deserializeWorld(World& world, const nlohmann::json& data);
    void deserializeECS(ECS& ecs, const nlohmann::json& data);
};
