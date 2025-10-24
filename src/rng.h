#pragma once

#include <random>
#include <unordered_map>
#include <string>
#include <cstdint>

/**
 * Deterministic RNG with substreams for controlled randomness
 * Rules cannot create new streams - only use predefined ones
 */
class RNG {
private:
    uint64_t master_seed;
    std::unordered_map<std::string, std::mt19937_64> streams;
    bool initialized = false;

public:
    /**
     * Initialize RNG with master seed
     * Creates all predefined substreams
     */
    void init(uint64_t seed);
    
    /**
     * Get a substream by name
     * Only predefined streams are allowed
     * Throws if stream doesn't exist
     */
    std::mt19937_64& stream(const std::string& name);
    
    /**
     * Check if a stream exists
     */
    bool has_stream(const std::string& name) const;
    
    /**
     * Get list of available streams
     */
    std::vector<std::string> get_available_streams() const;
    
    /**
     * Reset all streams to initial state
     */
    void reset();
    
    /**
     * Get current master seed
     */
    uint64_t get_master_seed() const { return master_seed; }
    
    /**
     * Check if RNG is initialized
     */
    bool is_initialized() const { return initialized; }

private:
    /**
     * Create all predefined substreams
     * Rules cannot add new streams
     */
    void create_predefined_streams();
};

// Global RNG instance
extern RNG g_rng;
