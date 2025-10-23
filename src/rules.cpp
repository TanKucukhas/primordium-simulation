#include "rules.h"
#include <iostream>
#include <sstream>
#include <nlohmann/json.hpp>

bool Rules::loadFromFile(const std::string& filename) {
    std::ifstream file(filename);
    if (!file.is_open()) {
        std::cout << "[TIMESTAMP] Could not open rules file: " << filename << std::endl;
        return false;
    }
    
    std::string line;
    std::string rule_text;
    
    while (std::getline(file, line)) {
        // Skip comments and empty lines
        if (line.empty() || line[0] == '#') continue;
        
        rule_text += line + " ";
        
        // If line ends with semicolon, it's a complete rule
        if (line.back() == ';') {
            if (vm.compileRule(rule_text)) {
                std::cout << "[TIMESTAMP] Loaded rule: " << rule_text << std::endl;
            } else {
                std::cout << "[TIMESTAMP] Failed to load rule: " << rule_text << std::endl;
            }
            rule_text.clear();
        }
    }
    
    file.close();
    return true;
}

void Rules::applyRules(World& world, ECS& ecs) {
    // Apply nutrient regeneration
    applyNutrientRegen(world);
    
    // Apply reproduction rules
    applyReproduction(ecs);
    
    // Apply metabolism rules
    applyMetabolism(ecs, world);
}

void Rules::applyNutrientRegen(World& world) {
    if (!vm.hasRule("nutrient_regen")) return;
    
    for (int y = 0; y < world.getHeight(); ++y) {
        for (int x = 0; x < world.getWidth(); ++x) {
            auto& tile = world.getTile(x, y);
            
            std::unordered_map<std::string, float> params = {
                {"base", 0.01f},
                {"rain", tile.rain},
                {"temp", tile.temperature}
            };
            
            float regen_amount = vm.executeRule("nutrient_regen", params);
            tile.nutrient_density = std::min(1.0f, tile.nutrient_density + regen_amount);
        }
    }
}

void Rules::applyReproduction(ECS& ecs) {
    if (!vm.hasRule("reproduction")) return;
    
    auto agents = ecs.getAllComponents<Agent>();
    std::vector<Agent*> to_reproduce;
    
    for (auto* agent : agents) {
        std::unordered_map<std::string, float> params = {
            {"energy", agent->energy},
            {"age", static_cast<float>(agent->age)}
        };
        
        float can_reproduce = vm.executeRule("reproduction", params);
        if (can_reproduce > 0.5f) {
            to_reproduce.push_back(agent);
        }
    }
    
    // Handle reproduction (this would be implemented in the main loop)
    // For now, just mark agents that can reproduce
}

void Rules::applyMetabolism(ECS& ecs, World& world) {
    if (!vm.hasRule("metabolism")) return;
    
    auto agents = ecs.getAllComponents<Agent>();
    
    for (auto* agent : agents) {
        auto& tile = world.getTile(agent->x, agent->y);
        
        std::unordered_map<std::string, float> params = {
            {"metabolism_rate", agent->genome[0]},
            {"photosynthesis", agent->genome[3]},
            {"nutrient_density", tile.nutrient_density},
            {"light_exposure", tile.light_exposure},
            {"temperature", tile.temperature}
        };
        
        float energy_change = vm.executeRule("metabolism", params);
        agent->energy = std::max(0.0f, std::min(1.0f, agent->energy + energy_change));
        
        // Consume nutrients if gaining energy
        if (energy_change > 0) {
            world.consumeNutrients(agent->x, agent->y, energy_change * 0.1f);
        }
    }
}

bool Rules::applyPatch(const std::string& patch_json) {
    try {
        auto json = nlohmann::json::parse(patch_json);
        
        if (json.contains("replace_rule")) {
            auto rule_data = json["replace_rule"];
            std::string rule_name = rule_data["name"];
            std::string rule_body = rule_data["body"];
            
            // Validate the rule first
            if (!validateRule(rule_body)) {
                std::cout << "[TIMESTAMP] Rule validation failed: " << rule_body << std::endl;
                return false;
            }
            
            // Compile and apply the rule
            if (vm.compileRule(rule_body)) {
                std::cout << "[TIMESTAMP] Applied rule patch: " << rule_name << std::endl;
                return true;
            }
        }
        
        return false;
    } catch (const std::exception& e) {
        std::cout << "[TIMESTAMP] JSON parse error: " << e.what() << std::endl;
        return false;
    }
}

bool Rules::validateRule(const std::string& rule_text) {
    // Basic validation - check for syntax errors
    if (rule_text.empty()) return false;
    
    // Check for required keywords
    if (rule_text.find("rule") == std::string::npos) return false;
    if (rule_text.find("=") == std::string::npos) return false;
    
    // Try to compile the rule
    return vm.compileRule(rule_text);
}
