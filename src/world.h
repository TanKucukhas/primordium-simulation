#pragma once

#include <vector>
#include <random>

struct Tile {
    float nutrient_density = 0.5f;
    float temperature = 0.3f;
    float light_exposure = 0.7f;
    float radiation = 0.0f;
    float fluid_flow = 0.0f;
    float rain = 0.0f;
};

class World {
private:
    int width, height;
    std::vector<std::vector<Tile>> tiles;
    std::mt19937 rng;
    
public:
    World(int w, int h) : width(w), height(h), rng(std::random_device{}()) {
        tiles.resize(height, std::vector<Tile>(width));
        initializeWorld();
    }
    
    void initializeWorld() {
        // Initialize with a pond-like environment
        for (int y = 0; y < height; ++y) {
            for (int x = 0; x < width; ++x) {
                Tile& tile = tiles[y][x];
                
                // Create a circular pond effect
                float center_x = width / 2.0f;
                float center_y = height / 2.0f;
                float distance = sqrt((x - center_x) * (x - center_x) + (y - center_y) * (y - center_y));
                float max_distance = std::min(width, height) / 3.0f;
                
                if (distance < max_distance) {
                    tile.nutrient_density = 0.8f;
                    tile.temperature = 0.4f;
                    tile.light_exposure = 0.9f;
                } else {
                    tile.nutrient_density = 0.1f;
                    tile.temperature = 0.2f;
                    tile.light_exposure = 0.3f;
                }
                
                // Add some noise
                tile.nutrient_density += (rng() % 100) / 1000.0f;
                tile.temperature += (rng() % 100) / 1000.0f;
            }
        }
    }
    
    void update() {
        // Simulate nutrient diffusion
        diffuseNutrients();
        
        // Simulate temperature changes
        updateTemperature();
        
        // Simulate rain
        simulateRain();
    }
    
    void diffuseNutrients() {
        std::vector<std::vector<Tile>> new_tiles = tiles;
        
        for (int y = 1; y < height - 1; ++y) {
            for (int x = 1; x < width - 1; ++x) {
                float total_nutrients = 0.0f;
                int count = 0;
                
                // Check neighboring tiles
                for (int dy = -1; dy <= 1; ++dy) {
                    for (int dx = -1; dx <= 1; ++dx) {
                        total_nutrients += tiles[y + dy][x + dx].nutrient_density;
                        count++;
                    }
                }
                
                new_tiles[y][x].nutrient_density = total_nutrients / count;
            }
        }
        
        tiles = new_tiles;
    }
    
    void updateTemperature() {
        for (int y = 0; y < height; ++y) {
            for (int x = 0; x < width; ++x) {
                Tile& tile = tiles[y][x];
                
                // Temperature slowly changes based on light exposure
                float target_temp = tile.light_exposure * 0.5f;
                tile.temperature += (target_temp - tile.temperature) * 0.01f;
                
                // Add some random variation
                tile.temperature += (rng() % 200 - 100) / 10000.0f;
                tile.temperature = std::max(0.0f, std::min(1.0f, tile.temperature));
            }
        }
    }
    
    void simulateRain() {
        // Occasional rain events
        if (rng() % 1000 < 1) {
            int rain_x = rng() % width;
            int rain_y = rng() % height;
            int radius = 5 + rng() % 10;
            
            for (int y = std::max(0, rain_y - radius); y < std::min(height, rain_y + radius); ++y) {
                for (int x = std::max(0, rain_x - radius); x < std::min(width, rain_x + radius); ++x) {
                    float distance = sqrt((x - rain_x) * (x - rain_x) + (y - rain_y) * (y - rain_y));
                    if (distance < radius) {
                        tiles[y][x].rain = 0.5f;
                        tiles[y][x].nutrient_density += 0.1f;
                    }
                }
            }
        }
        
        // Decay rain
        for (int y = 0; y < height; ++y) {
            for (int x = 0; x < width; ++x) {
                tiles[y][x].rain *= 0.95f;
            }
        }
    }
    
    Tile& getTile(int x, int y) {
        return tiles[y][x];
    }
    
    const Tile& getTile(int x, int y) const {
        return tiles[y][x];
    }
    
    int getWidth() const { return width; }
    int getHeight() const { return height; }
    
    // Get nutrient density at position (for agents to consume)
    float getNutrientDensity(int x, int y) const {
        if (x < 0 || x >= width || y < 0 || y >= height) return 0.0f;
        return tiles[y][x].nutrient_density;
    }
    
    // Consume nutrients at position
    void consumeNutrients(int x, int y, float amount) {
        if (x < 0 || x >= width || y < 0 || y >= height) return;
        tiles[y][x].nutrient_density = std::max(0.0f, tiles[y][x].nutrient_density - amount);
    }
};
