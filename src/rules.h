#pragma once

#include "dsl_vm.h"
#include "world.h"
#include "ecs.h"
#include <string>
#include <fstream>

class Rules {
private:
    DSLVM& vm;
    
public:
    Rules(DSLVM& dsl_vm) : vm(dsl_vm) {}
    
    // Load rules from file
    bool loadFromFile(const std::string& filename);
    
    // Apply all rules to the world and entities
    void applyRules(World& world, ECS& ecs);
    
    // Hot-reload a rule from JSON patch
    bool applyPatch(const std::string& patch_json);
    
    // Validate a rule before applying
    bool validateRule(const std::string& rule_text);
    
private:
    // Helper functions
    void applyNutrientRegen(World& world);
    void applyReproduction(ECS& ecs);
    void applyMetabolism(ECS& ecs, World& world);
};
