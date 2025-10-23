#pragma once

#include <SDL2/SDL.h>
#include "world.h"
#include "ecs.h"
#include <memory>

class Renderer {
private:
    SDL_Window* window;
    SDL_Renderer* sdl_renderer;
    int window_width, window_height;
    bool should_close = false;
    float speed_multiplier = 1.0f;
    
    // Mouse interaction
    bool mouse_clicked = false;
    int mouse_click_x = 0, mouse_click_y = 0;
    
public:
    Renderer(int width, int height);
    ~Renderer();
    
    void clear();
    void renderWorld(const World& world);
    void renderAgents(const ECS& ecs);
    void present();
    
    // Input handling
    bool handleEvents();
    
    // Check if window should close
    bool shouldClose() const;
    
    // Toggle fullscreen
    void toggleFullscreen();
    
    // Speed control
    void setSpeedMultiplier(float multiplier);
    float getSpeedMultiplier() const;
    
    // HUD rendering
    void renderHUD(int tick_count, int agent_count, float avg_energy);
    
    // Mouse interaction
    void handleMouseClick(int x, int y);
    bool hasMouseClick() const;
    std::pair<int, int> getMouseClick();
    
    // Public access to tile size
    int tile_size;
    
private:
    void renderTile(int x, int y, const Tile& tile);
    void renderAgent(const Agent& agent);
    
    // Color utilities
    SDL_Color getTileColor(const Tile& tile);
    SDL_Color getAgentColor(const Agent& agent);
};
