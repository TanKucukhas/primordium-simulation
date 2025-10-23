#include "renderer.h"
#include <iostream>
#include <algorithm>

Renderer::Renderer(int width, int height) 
    : window_width(width), window_height(height) {
    
    // Calculate tile size to fit world in window
    tile_size = std::min(width / 128, height / 128);
    if (tile_size < 4) tile_size = 4; // Minimum tile size
    if (tile_size > 16) tile_size = 16; // Maximum tile size
    
    if (SDL_Init(SDL_INIT_VIDEO) < 0) {
        std::cerr << "SDL could not initialize: " << SDL_GetError() << std::endl;
        return;
    }
    
    window = SDL_CreateWindow("Primordium - Digital Life Simulation",
                             SDL_WINDOWPOS_UNDEFINED, SDL_WINDOWPOS_UNDEFINED,
                             window_width, window_height, SDL_WINDOW_SHOWN);
    
    if (!window) {
        std::cerr << "Window could not be created: " << SDL_GetError() << std::endl;
        return;
    }
    
    sdl_renderer = SDL_CreateRenderer(window, -1, SDL_RENDERER_ACCELERATED);
    if (!sdl_renderer) {
        std::cerr << "Renderer could not be created: " << SDL_GetError() << std::endl;
        return;
    }
    
    std::cout << "[TIMESTAMP] Renderer initialized successfully" << std::endl;
}

Renderer::~Renderer() {
    if (sdl_renderer) SDL_DestroyRenderer(sdl_renderer);
    if (window) SDL_DestroyWindow(window);
    SDL_Quit();
}

void Renderer::clear() {
    SDL_SetRenderDrawColor(sdl_renderer, 0, 0, 0, 255);
    SDL_RenderClear(sdl_renderer);
}

void Renderer::renderWorld(const World& world) {
    // Only render the visible area
    int max_x = std::min(world.getWidth(), 128);
    int max_y = std::min(world.getHeight(), 128);
    
    for (int y = 0; y < max_y; ++y) {
        for (int x = 0; x < max_x; ++x) {
            const auto& tile = world.getTile(x, y);
            renderTile(x, y, tile);
        }
    }
}

void Renderer::renderAgents(const ECS& ecs) {
    auto agents = ecs.getAllComponents<Agent>();
    for (const auto* agent : agents) {
        renderAgent(*agent);
    }
}

void Renderer::present() {
    SDL_RenderPresent(sdl_renderer);
}

bool Renderer::handleEvents() {
    SDL_Event event;
    while (SDL_PollEvent(&event)) {
        if (event.type == SDL_QUIT) {
            should_close = true;
            return false;
        }
        else if (event.type == SDL_KEYDOWN) {
            if (event.key.keysym.sym == SDLK_f || event.key.keysym.sym == SDLK_F11) {
                toggleFullscreen();
            }
            else if (event.key.keysym.sym == SDLK_ESCAPE) {
                should_close = true;
                return false;
            }
            // Speed controls
            else if (event.key.keysym.sym == SDLK_PLUS || event.key.keysym.sym == SDLK_EQUALS) {
                setSpeedMultiplier(speed_multiplier * 1.5f);
            }
            else if (event.key.keysym.sym == SDLK_MINUS) {
                setSpeedMultiplier(speed_multiplier / 1.5f);
            }
            else if (event.key.keysym.sym == SDLK_1) {
                setSpeedMultiplier(1.0f);
            }
            else if (event.key.keysym.sym == SDLK_2) {
                setSpeedMultiplier(2.0f);
            }
            else if (event.key.keysym.sym == SDLK_5) {
                setSpeedMultiplier(5.0f);
            }
            else if (event.key.keysym.sym == SDLK_0) {
                setSpeedMultiplier(0.5f);
            }
        }
        else if (event.type == SDL_MOUSEBUTTONDOWN) {
            if (event.button.button == SDL_BUTTON_LEFT) {
                mouse_clicked = true;
                mouse_click_x = event.button.x;
                mouse_click_y = event.button.y;
            }
        }
    }
    return true;
}

bool Renderer::shouldClose() const {
    return should_close;
}

void Renderer::toggleFullscreen() {
    static bool is_fullscreen = false;
    is_fullscreen = !is_fullscreen;
    SDL_SetWindowFullscreen(window, is_fullscreen ? SDL_WINDOW_FULLSCREEN_DESKTOP : 0);
}

void Renderer::setSpeedMultiplier(float multiplier) {
    speed_multiplier = std::max(0.1f, std::min(10.0f, multiplier));
}

float Renderer::getSpeedMultiplier() const {
    return speed_multiplier;
}

void Renderer::renderTile(int x, int y, const Tile& tile) {
    SDL_Color color = getTileColor(tile);
    SDL_SetRenderDrawColor(sdl_renderer, color.r, color.g, color.b, color.a);
    
    SDL_Rect rect = {
        x * tile_size,
        y * tile_size,
        tile_size,
        tile_size
    };
    
    SDL_RenderFillRect(sdl_renderer, &rect);
}

void Renderer::renderAgent(const Agent& agent) {
    SDL_Color color = getAgentColor(agent);
    SDL_SetRenderDrawColor(sdl_renderer, color.r, color.g, color.b, color.a);
    
    SDL_Rect rect = {
        agent.x * tile_size + tile_size / 4,
        agent.y * tile_size + tile_size / 4,
        tile_size / 2,
        tile_size / 2
    };
    
    SDL_RenderFillRect(sdl_renderer, &rect);
}

SDL_Color Renderer::getTileColor(const Tile& tile) {
    SDL_Color color;
    
    // Base color from nutrient density
    float nutrient = tile.nutrient_density;
    float temp = tile.temperature;
    float light = tile.light_exposure;
    
    // Water areas (high nutrients) are blue
    if (nutrient > 0.6f) {
        color.r = 0;
        color.g = static_cast<Uint8>(nutrient * 100);
        color.b = static_cast<Uint8>(nutrient * 150);
    }
    // Land areas (low nutrients) are brown/green
    else {
        color.r = static_cast<Uint8>(nutrient * 100);
        color.g = static_cast<Uint8>(nutrient * 150);
        color.b = static_cast<Uint8>(nutrient * 50);
    }
    
    // Temperature affects color (red for hot, blue for cold)
    color.r = std::min(255, color.r + static_cast<int>(temp * 100));
    color.b = std::min(255, color.b + static_cast<int>((1.0f - temp) * 100));
    
    // Light exposure affects brightness
    float brightness = 0.5f + light * 0.5f;
    color.r = static_cast<Uint8>(color.r * brightness);
    color.g = static_cast<Uint8>(color.g * brightness);
    color.b = static_cast<Uint8>(color.b * brightness);
    
    color.a = 255;
    return color;
}

SDL_Color Renderer::getAgentColor(const Agent& agent) {
    SDL_Color color;
    
    // Color based on genome traits
    float photosynthesis = agent.genome[3];
    float aggression = agent.genome[4];
    
    // Base color from photosynthesis trait
    if (photosynthesis > 0.5f) {
        // Photosynthetic organisms are green
        color.r = 0;
        color.g = static_cast<Uint8>(photosynthesis * 255);
        color.b = 0;
    } else {
        // Non-photosynthetic organisms are red/pink
        color.r = static_cast<Uint8>((1.0f - photosynthesis) * 255);
        color.g = static_cast<Uint8>((1.0f - photosynthesis) * 100);
        color.b = static_cast<Uint8>((1.0f - photosynthesis) * 150);
    }
    
    // Energy affects brightness
    float brightness = 0.3f + agent.energy * 0.7f;
    color.r = static_cast<Uint8>(color.r * brightness);
    color.g = static_cast<Uint8>(color.g * brightness);
    color.b = static_cast<Uint8>(color.b * brightness);
    
    // Aggression affects color intensity
    float intensity = 0.5f + aggression * 0.5f;
    color.r = static_cast<Uint8>(color.r * intensity);
    color.g = static_cast<Uint8>(color.g * intensity);
    color.b = static_cast<Uint8>(color.b * intensity);
    
    color.a = 255;
    return color;
}

void Renderer::renderHUD(int tick_count, int agent_count, float avg_energy) {
    // Draw semi-transparent background for HUD
    SDL_SetRenderDrawColor(sdl_renderer, 0, 0, 0, 180);
    SDL_Rect hud_rect = {10, 10, 350, 120};
    SDL_RenderFillRect(sdl_renderer, &hud_rect);
    
    // Draw border
    SDL_SetRenderDrawColor(sdl_renderer, 255, 255, 255, 255);
    SDL_RenderDrawRect(sdl_renderer, &hud_rect);
    
    // Draw simple pixel-based text representation
    // We'll use colored rectangles to represent different stats
    
    // Speed indicator (green bar)
    SDL_SetRenderDrawColor(sdl_renderer, 0, 255, 0, 255);
    SDL_Rect speed_bar = {20, 20, static_cast<int>(speed_multiplier * 20), 8};
    SDL_RenderFillRect(sdl_renderer, &speed_bar);
    
    // Agent count indicator (blue bar)
    SDL_SetRenderDrawColor(sdl_renderer, 0, 100, 255, 255);
    int agent_bar_width = std::min(200, agent_count / 10);
    SDL_Rect agent_bar = {20, 35, agent_bar_width, 8};
    SDL_RenderFillRect(sdl_renderer, &agent_bar);
    
    // Energy indicator (yellow bar)
    SDL_SetRenderDrawColor(sdl_renderer, 255, 255, 0, 255);
    int energy_bar_width = static_cast<int>(avg_energy * 200);
    SDL_Rect energy_bar = {20, 50, energy_bar_width, 8};
    SDL_RenderFillRect(sdl_renderer, &energy_bar);
    
    // Tick indicator (red bar - shows simulation progress)
    SDL_SetRenderDrawColor(sdl_renderer, 255, 0, 0, 255);
    int tick_bar_width = (tick_count % 1000) / 5; // Reset every 1000 ticks
    SDL_Rect tick_bar = {20, 65, tick_bar_width, 8};
    SDL_RenderFillRect(sdl_renderer, &tick_bar);
    
    // Draw labels as colored rectangles
    // Speed label (green)
    SDL_SetRenderDrawColor(sdl_renderer, 0, 200, 0, 255);
    SDL_Rect speed_label = {20, 80, 4, 4};
    SDL_RenderFillRect(sdl_renderer, &speed_label);
    
    // Agents label (blue)
    SDL_SetRenderDrawColor(sdl_renderer, 0, 100, 200, 255);
    SDL_Rect agent_label = {30, 80, 4, 4};
    SDL_RenderFillRect(sdl_renderer, &agent_label);
    
    // Energy label (yellow)
    SDL_SetRenderDrawColor(sdl_renderer, 200, 200, 0, 255);
    SDL_Rect energy_label = {40, 80, 4, 4};
    SDL_RenderFillRect(sdl_renderer, &energy_label);
    
    // Tick label (red)
    SDL_SetRenderDrawColor(sdl_renderer, 200, 0, 0, 255);
    SDL_Rect tick_label = {50, 80, 4, 4};
    SDL_RenderFillRect(sdl_renderer, &tick_label);
}

void Renderer::handleMouseClick(int x, int y) {
    mouse_clicked = true;
    mouse_click_x = x;
    mouse_click_y = y;
}

bool Renderer::hasMouseClick() const {
    return mouse_clicked;
}

std::pair<int, int> Renderer::getMouseClick() {
    if (mouse_clicked) {
        mouse_clicked = false; // Reset after getting
        return {mouse_click_x, mouse_click_y};
    }
    return {-1, -1};
}
