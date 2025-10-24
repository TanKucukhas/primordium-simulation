#include "rng.h"
#include <stdexcept>
#include <algorithm>

// Global RNG instance
RNG g_rng;

void RNG::init(uint64_t seed) {
    master_seed = seed;
    streams.clear();
    create_predefined_streams();
    initialized = true;
}

std::mt19937_64& RNG::stream(const std::string& name) {
    if (!initialized) {
        throw std::runtime_error("RNG not initialized. Call init() first.");
    }
    
    auto it = streams.find(name);
    if (it == streams.end()) {
        throw std::runtime_error("Stream '" + name + "' not found. Only predefined streams allowed.");
    }
    
    return it->second;
}

bool RNG::has_stream(const std::string& name) const {
    return streams.find(name) != streams.end();
}

std::vector<std::string> RNG::get_available_streams() const {
    std::vector<std::string> names;
    for (const auto& pair : streams) {
        names.push_back(pair.first);
    }
    std::sort(names.begin(), names.end());
    return names;
}

void RNG::reset() {
    if (!initialized) return;
    
    // Reset all streams to initial state
    for (auto& pair : streams) {
        pair.second.seed(master_seed + std::hash<std::string>{}(pair.first));
    }
}

void RNG::create_predefined_streams() {
    // Core simulation streams
    streams["chemistry"] = std::mt19937_64(master_seed + 1);
    streams["spawning"] = std::mt19937_64(master_seed + 2);
    streams["movement"] = std::mt19937_64(master_seed + 3);
    streams["reproduction"] = std::mt19937_64(master_seed + 4);
    streams["mutation"] = std::mt19937_64(master_seed + 5);
    
    // Environmental streams
    streams["temperature"] = std::mt19937_64(master_seed + 10);
    streams["nutrients"] = std::mt19937_64(master_seed + 11);
    streams["oxygen"] = std::mt19937_64(master_seed + 12);
    streams["currents"] = std::mt19937_64(master_seed + 13);
    
    // Event streams
    streams["events"] = std::mt19937_64(master_seed + 20);
    streams["ai_decisions"] = std::mt19937_64(master_seed + 21);
    streams["story_generation"] = std::mt19937_64(master_seed + 22);
    
    // Rule evaluation streams
    streams["rule_triggers"] = std::mt19937_64(master_seed + 30);
    streams["rule_effects"] = std::mt19937_64(master_seed + 31);
    streams["rule_interactions"] = std::mt19937_64(master_seed + 32);
}
