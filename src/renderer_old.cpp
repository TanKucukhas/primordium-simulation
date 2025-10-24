#include "renderer.h"
#include <iostream>
#include <algorithm>
#include <sstream>
#include <iomanip>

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
    
    // Initialize TTF (temporarily disabled)
    /*
    if (TTF_Init() == -1) {
        std::cout << "[TIMESTAMP] Could not initialize TTF: " << TTF_GetError() << std::endl;
        return;
    }
    
    // Load default font (we'll use a system font)
    font = TTF_OpenFont("/System/Library/Fonts/Arial.ttf", 16);
    if (!font) {
        // Try alternative font paths
        font = TTF_OpenFont("/System/Library/Fonts/Helvetica.ttc", 16);
        if (!font) {
            font = TTF_OpenFont("/usr/share/fonts/truetype/dejavu/DejaVuSans.ttf", 16);
        }
    }
    
    if (!font) {
        std::cout << "[TIMESTAMP] Could not load font: " << TTF_GetError() << std::endl;
        std::cout << "[TIMESTAMP] Text rendering will be disabled" << std::endl;
    } else {
        std::cout << "[TIMESTAMP] Font loaded successfully" << std::endl;
    }
    */
    
    std::cout << "[TIMESTAMP] Renderer initialized successfully" << std::endl;
}

Renderer::~Renderer() {
    // if (font) TTF_CloseFont(font); // Temporarily disabled
    if (sdl_renderer) SDL_DestroyRenderer(sdl_renderer);
    if (window) SDL_DestroyWindow(window);
    // TTF_Quit(); // Temporarily disabled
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
    
    // Text labels using pixel text
    SDL_Color white = {255, 255, 255, 255};
    SDL_Color green = {0, 255, 0, 255};
    SDL_Color blue = {0, 100, 255, 255};
    SDL_Color yellow = {255, 255, 0, 255};
    SDL_Color red = {255, 0, 0, 255};
    
    renderPixelText("SPEED", 60, 80, green);
    renderPixelText("AGENTS", 60, 95, blue);
    renderPixelText("ENERGY", 60, 110, yellow);
    renderPixelText("TICK", 60, 125, red);
    
    // Control instructions
    renderPixelText("CONTROLS:", 10, 140, white);
    renderPixelText("+/- SPEED", 10, 155, white);
    renderPixelText("F FULLSCREEN", 10, 170, white);
    renderPixelText("CLICK NUTRIENTS", 10, 185, white);
    
    // Render text labels (temporarily disabled due to SDL2_ttf link issues)
    // TODO: Fix SDL2_ttf linking
    /*
    SDL_Color white = {255, 255, 255, 255};
    SDL_Color green = {0, 255, 0, 255};
    SDL_Color blue = {0, 150, 255, 255};
    SDL_Color yellow = {255, 255, 0, 255};
    SDL_Color red = {255, 100, 100, 255};
    
    // Speed text
    std::stringstream speed_text;
    speed_text << "Speed: " << std::fixed << std::setprecision(1) << speed_multiplier << "x";
    renderText(speed_text.str(), 10, 10, white);
    
    // Agent count text
    std::stringstream agent_text;
    agent_text << "Agents: " << agent_count;
    renderText(agent_text.str(), 10, 30, green);
    
    // Energy text
    std::stringstream energy_text;
    energy_text << "Energy: " << std::fixed << std::setprecision(3) << avg_energy;
    renderText(energy_text.str(), 10, 50, blue);
    
    // Tick text
    std::stringstream tick_text;
    tick_text << "Tick: " << tick_count;
    renderText(tick_text.str(), 10, 70, yellow);
    
    // Controls text
    renderText("Controls: +/- Speed, F Fullscreen, ESC Exit", 10, window_height - 20, white);
    */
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

void Renderer::renderText(const std::string& text, int x, int y, SDL_Color color) {
    // Temporarily disabled due to SDL2_ttf link issues
    // TODO: Fix SDL2_ttf linking
    /*
    if (!font) return;
    
    SDL_Surface* text_surface = TTF_RenderText_Solid(font, text.c_str(), color);
    if (!text_surface) return;
    
    SDL_Texture* text_texture = SDL_CreateTextureFromSurface(sdl_renderer, text_surface);
    if (!text_texture) {
        SDL_FreeSurface(text_surface);
        return;
    }
    
    SDL_Rect dest_rect = {x, y, text_surface->w, text_surface->h};
    SDL_RenderCopy(sdl_renderer, text_texture, nullptr, &dest_rect);
    
    SDL_DestroyTexture(text_texture);
    SDL_FreeSurface(text_surface);
    */
}

void Renderer::renderPixelText(const std::string& text, int x, int y, SDL_Color color) {
    // Simple bitmap font rendering - draw pixels for each character
    int char_width = 5;
    int char_height = 7;
    
    for (size_t i = 0; i < text.length(); ++i) {
        char c = text[i];
        int char_x = x + (i * (char_width + 1));
        
        SDL_SetRenderDrawColor(sdl_renderer, color.r, color.g, color.b, color.a);
        
        // Draw character using simple pixel patterns
        switch (c) {
            case 'A': {
                // A pattern: 5x7 pixels
                for (int py = 0; py < char_height; py++) {
                    for (int px = 0; px < char_width; px++) {
                        bool pixel = false;
                        if (py == 0 && (px == 2)) pixel = true;
                        else if (py == 1 && (px == 1 || px == 3)) pixel = true;
                        else if (py == 2 && (px == 0 || px == 4)) pixel = true;
                        else if (py >= 3 && (px == 0 || px == 2 || px == 4)) pixel = true;
                        
                        if (pixel) {
                            SDL_RenderDrawPoint(sdl_renderer, char_x + px, y + py);
                        }
                    }
                }
                break;
            }
            case 'I': {
                // I pattern
                for (int py = 0; py < char_height; py++) {
                    for (int px = 0; px < char_width; px++) {
                        if (px == 2) {
                            SDL_RenderDrawPoint(sdl_renderer, char_x + px, y + py);
                        }
                    }
                }
                break;
            }
            case 'S': {
                // S pattern
                for (int py = 0; py < char_height; py++) {
                    for (int px = 0; px < char_width; px++) {
                        bool pixel = false;
                        if (py == 0 && px >= 1 && px <= 3) pixel = true;
                        else if (py == 1 && px == 0) pixel = true;
                        else if (py == 2 && px >= 1 && px <= 3) pixel = true;
                        else if (py == 3 && px == 4) pixel = true;
                        else if (py == 4 && px >= 1 && px <= 3) pixel = true;
                        else if (py == 5 && px == 0) pixel = true;
                        else if (py == 6 && px >= 1 && px <= 3) pixel = true;
                        
                        if (pixel) {
                            SDL_RenderDrawPoint(sdl_renderer, char_x + px, y + py);
                        }
                    }
                }
                break;
            }
            case 'T': {
                // T pattern
                for (int py = 0; py < char_height; py++) {
                    for (int px = 0; px < char_width; px++) {
                        if (py == 0 && px >= 0 && px <= 4) {
                            SDL_RenderDrawPoint(sdl_renderer, char_x + px, y + py);
                        } else if (px == 2) {
                            SDL_RenderDrawPoint(sdl_renderer, char_x + px, y + py);
                        }
                    }
                }
                break;
            }
            case 'U': {
                // U pattern
                for (int py = 0; py < char_height; py++) {
                    for (int px = 0; px < char_width; px++) {
                        if ((px == 0 || px == 4) && py < 6) {
                            SDL_RenderDrawPoint(sdl_renderer, char_x + px, y + py);
                        } else if (py == 6 && px >= 1 && px <= 3) {
                            SDL_RenderDrawPoint(sdl_renderer, char_x + px, y + py);
                        }
                    }
                }
                break;
            }
            case ' ': {
                // Space - do nothing
                break;
            }
            case ':': {
                // Colon
                SDL_RenderDrawPoint(sdl_renderer, char_x + 2, y + 2);
                SDL_RenderDrawPoint(sdl_renderer, char_x + 2, y + 4);
                break;
            }
            case '0': {
                // 0 pattern
                for (int py = 0; py < char_height; py++) {
                    for (int px = 0; px < char_width; px++) {
                        if ((px == 0 || px == 4) && py >= 1 && py <= 5) {
                            SDL_RenderDrawPoint(sdl_renderer, char_x + px, y + py);
                        } else if ((py == 0 || py == 6) && px >= 1 && px <= 3) {
                            SDL_RenderDrawPoint(sdl_renderer, char_x + px, y + py);
                        }
                    }
                }
                break;
            }
            case '1': {
                // 1 pattern
                for (int py = 0; py < char_height; py++) {
                    for (int px = 0; px < char_width; px++) {
                        if (px == 2) {
                            SDL_RenderDrawPoint(sdl_renderer, char_x + px, y + py);
                        } else if (py == 1 && px == 1) {
                            SDL_RenderDrawPoint(sdl_renderer, char_x + px, y + py);
                        }
                    }
                }
                break;
            }
            case '2': {
                // 2 pattern
                for (int py = 0; py < char_height; py++) {
                    for (int px = 0; px < char_width; px++) {
                        bool pixel = false;
                        if (py == 0 && px >= 1 && px <= 3) pixel = true;
                        else if (py == 1 && px == 4) pixel = true;
                        else if (py == 2 && px >= 1 && px <= 3) pixel = true;
                        else if (py == 3 && px == 0) pixel = true;
                        else if (py == 4 && px >= 1 && px <= 3) pixel = true;
                        else if (py == 5 && px == 0) pixel = true;
                        else if (py == 6 && px >= 0 && px <= 4) pixel = true;
                        
                        if (pixel) {
                            SDL_RenderDrawPoint(sdl_renderer, char_x + px, y + py);
                        }
                    }
                }
                break;
            }
            case '3': {
                // 3 pattern
                for (int py = 0; py < char_height; py++) {
                    for (int px = 0; px < char_width; px++) {
                        bool pixel = false;
                        if (py == 0 && px >= 1 && px <= 3) pixel = true;
                        else if (py == 1 && px == 4) pixel = true;
                        else if (py == 2 && px >= 1 && px <= 3) pixel = true;
                        else if (py == 3 && px == 4) pixel = true;
                        else if (py == 4 && px >= 1 && px <= 3) pixel = true;
                        else if (py == 5 && px == 4) pixel = true;
                        else if (py == 6 && px >= 1 && px <= 3) pixel = true;
                        
                        if (pixel) {
                            SDL_RenderDrawPoint(sdl_renderer, char_x + px, y + py);
                        }
                    }
                }
                break;
            }
            case '4': {
                // 4 pattern
                for (int py = 0; py < char_height; py++) {
                    for (int px = 0; px < char_width; px++) {
                        if ((px == 0 && py >= 0 && py <= 3) || 
                            (px == 3 && py >= 0 && py <= 6) ||
                            (py == 3 && px >= 1 && px <= 4)) {
                            SDL_RenderDrawPoint(sdl_renderer, char_x + px, y + py);
                        }
                    }
                }
                break;
            }
            case '5': {
                // 5 pattern
                for (int py = 0; py < char_height; py++) {
                    for (int px = 0; px < char_width; px++) {
                        bool pixel = false;
                        if (py == 0 && px >= 0 && px <= 4) pixel = true;
                        else if (py == 1 && px == 0) pixel = true;
                        else if (py == 2 && px >= 0 && px <= 3) pixel = true;
                        else if (py == 3 && px == 4) pixel = true;
                        else if (py == 4 && px >= 1 && px <= 3) pixel = true;
                        else if (py == 5 && px == 0) pixel = true;
                        else if (py == 6 && px >= 1 && px <= 4) pixel = true;
                        
                        if (pixel) {
                            SDL_RenderDrawPoint(sdl_renderer, char_x + px, y + py);
                        }
                    }
                }
                break;
            }
            case '6': {
                // 6 pattern
                for (int py = 0; py < char_height; py++) {
                    for (int px = 0; px < char_width; px++) {
                        bool pixel = false;
                        if (py == 0 && px >= 1 && px <= 3) pixel = true;
                        else if (py == 1 && px == 0) pixel = true;
                        else if (py == 2 && px >= 0 && px <= 3) pixel = true;
                        else if (py == 3 && (px == 0 || px == 4)) pixel = true;
                        else if (py == 4 && (px == 0 || px == 4)) pixel = true;
                        else if (py == 5 && px == 0) pixel = true;
                        else if (py == 6 && px >= 1 && px <= 3) pixel = true;
                        
                        if (pixel) {
                            SDL_RenderDrawPoint(sdl_renderer, char_x + px, y + py);
                        }
                    }
                }
                break;
            }
            case '7': {
                // 7 pattern
                for (int py = 0; py < char_height; py++) {
                    for (int px = 0; px < char_width; px++) {
                        if (py == 0 && px >= 0 && px <= 4) {
                            SDL_RenderDrawPoint(sdl_renderer, char_x + px, y + py);
                        } else if (px == 4 && py >= 1) {
                            SDL_RenderDrawPoint(sdl_renderer, char_x + px, y + py);
                        }
                    }
                }
                break;
            }
            case '8': {
                // 8 pattern
                for (int py = 0; py < char_height; py++) {
                    for (int px = 0; px < char_width; px++) {
                        if ((py == 0 || py == 3 || py == 6) && px >= 1 && px <= 3) {
                            SDL_RenderDrawPoint(sdl_renderer, char_x + px, y + py);
                        } else if ((px == 0 || px == 4) && (py >= 1 && py <= 2 || py >= 4 && py <= 5)) {
                            SDL_RenderDrawPoint(sdl_renderer, char_x + px, y + py);
                        }
                    }
                }
                break;
            }
            case '9': {
                // 9 pattern
                for (int py = 0; py < char_height; py++) {
                    for (int px = 0; px < char_width; px++) {
                        bool pixel = false;
                        if (py == 0 && px >= 1 && px <= 3) pixel = true;
                        else if (py == 1 && (px == 0 || px == 4)) pixel = true;
                        else if (py == 2 && (px == 0 || px == 4)) pixel = true;
                        else if (py == 3 && px >= 1 && px <= 4) pixel = true;
                        else if (py == 4 && px == 4) pixel = true;
                        else if (py == 5 && px == 0) pixel = true;
                        else if (py == 6 && px >= 1 && px <= 3) pixel = true;
                        
                        if (pixel) {
                            SDL_RenderDrawPoint(sdl_renderer, char_x + px, y + py);
                        }
                    }
                }
                break;
            }
            case 'G': {
                // G pattern
                for (int py = 0; py < char_height; py++) {
                    for (int px = 0; px < char_width; px++) {
                        bool pixel = false;
                        if (py == 0 && px >= 1 && px <= 3) pixel = true;
                        else if (py == 1 && px == 0) pixel = true;
                        else if (py == 2 && px == 0) pixel = true;
                        else if (py == 3 && (px == 0 || px == 2 || px == 4)) pixel = true;
                        else if (py == 4 && (px == 0 || px == 4)) pixel = true;
                        else if (py == 5 && px == 0) pixel = true;
                        else if (py == 6 && px >= 1 && px <= 3) pixel = true;
                        
                        if (pixel) {
                            SDL_RenderDrawPoint(sdl_renderer, char_x + px, y + py);
                        }
                    }
                }
                break;
            }
            case 'E': {
                // E pattern
                for (int py = 0; py < char_height; py++) {
                    for (int px = 0; px < char_width; px++) {
                        if (px == 0 || (py == 0 || py == 3 || py == 6) && px <= 3) {
                            SDL_RenderDrawPoint(sdl_renderer, char_x + px, y + py);
                        }
                    }
                }
                break;
            }
            case 'N': {
                // N pattern
                for (int py = 0; py < char_height; py++) {
                    for (int px = 0; px < char_width; px++) {
                        if ((px == 0 || px == 4) || (py == px && py >= 1 && py <= 5)) {
                            SDL_RenderDrawPoint(sdl_renderer, char_x + px, y + py);
                        }
                    }
                }
                break;
            }
            case 'R': {
                // R pattern
                for (int py = 0; py < char_height; py++) {
                    for (int px = 0; px < char_width; px++) {
                        bool pixel = false;
                        if (px == 0) pixel = true;
                        else if (py == 0 && px >= 1 && px <= 3) pixel = true;
                        else if (py == 1 && px == 4) pixel = true;
                        else if (py == 2 && px >= 1 && px <= 3) pixel = true;
                        else if (py == 3 && px == 4) pixel = true;
                        else if (py == 4 && (px == 0 || px == 4)) pixel = true;
                        else if (py == 5 && (px == 0 || px == 4)) pixel = true;
                        else if (py == 6 && (px == 0 || px == 4)) pixel = true;
                        
                        if (pixel) {
                            SDL_RenderDrawPoint(sdl_renderer, char_x + px, y + py);
                        }
                    }
                }
                break;
            }
            case 'O': {
                // O pattern
                for (int py = 0; py < char_height; py++) {
                    for (int px = 0; px < char_width; px++) {
                        if ((px == 0 || px == 4) && py >= 1 && py <= 5) {
                            SDL_RenderDrawPoint(sdl_renderer, char_x + px, y + py);
                        } else if ((py == 0 || py == 6) && px >= 1 && px <= 3) {
                            SDL_RenderDrawPoint(sdl_renderer, char_x + px, y + py);
                        }
                    }
                }
                break;
            }
            case 'C': {
                // C pattern
                for (int py = 0; py < char_height; py++) {
                    for (int px = 0; px < char_width; px++) {
                        if (px == 0 || (py == 0 || py == 6) && px >= 1 && px <= 3) {
                            SDL_RenderDrawPoint(sdl_renderer, char_x + px, y + py);
                        }
                    }
                }
                break;
            }
            case 'L': {
                // L pattern
                for (int py = 0; py < char_height; py++) {
                    for (int px = 0; px < char_width; px++) {
                        if (px == 0 || (py == 6 && px <= 3)) {
                            SDL_RenderDrawPoint(sdl_renderer, char_x + px, y + py);
                        }
                    }
                }
                break;
            }
            case 'D': {
                // D pattern
                for (int py = 0; py < char_height; py++) {
                    for (int px = 0; px < char_width; px++) {
                        if (px == 0 || (px == 4 && py >= 1 && py <= 5) || 
                            (py == 0 || py == 6) && px >= 1 && px <= 3) {
                            SDL_RenderDrawPoint(sdl_renderer, char_x + px, y + py);
                        }
                    }
                }
                break;
            }
            case 'H': {
                // H pattern
                for (int py = 0; py < char_height; py++) {
                    for (int px = 0; px < char_width; px++) {
                        if ((px == 0 || px == 4) || (py == 3 && px >= 1 && px <= 3)) {
                            SDL_RenderDrawPoint(sdl_renderer, char_x + px, y + py);
                        }
                    }
                }
                break;
            }
            case 'P': {
                // P pattern
                for (int py = 0; py < char_height; py++) {
                    for (int px = 0; px < char_width; px++) {
                        if (px == 0 || ((py == 0 || py == 3) && px >= 1 && px <= 3) ||
                            ((py == 1 || py == 2) && px == 4)) {
                            SDL_RenderDrawPoint(sdl_renderer, char_x + px, y + py);
                        }
                    }
                }
                break;
            }
            case 'Y': {
                // Y pattern
                for (int py = 0; py < char_height; py++) {
                    for (int px = 0; px < char_width; px++) {
                        if ((py == 0 && (px == 0 || px == 4)) ||
                            (py == 1 && (px == 1 || px == 3)) ||
                            (py == 2 && px == 2) ||
                            (py >= 3 && px == 2)) {
                            SDL_RenderDrawPoint(sdl_renderer, char_x + px, y + py);
                        }
                    }
                }
                break;
            }
            case 'X': {
                // X pattern
                for (int py = 0; py < char_height; py++) {
                    for (int px = 0; px < char_width; px++) {
                        if ((px == py || px == 4 - py) && py >= 1 && py <= 5) {
                            SDL_RenderDrawPoint(sdl_renderer, char_x + px, y + py);
                        }
                    }
                }
                break;
            }
            case 'W': {
                // W pattern
                for (int py = 0; py < char_height; py++) {
                    for (int px = 0; px < char_width; px++) {
                        if ((px == 0 || px == 4) || 
                            (py >= 3 && (px == 1 || px == 3)) ||
                            (py == 5 && px == 2)) {
                            SDL_RenderDrawPoint(sdl_renderer, char_x + px, y + py);
                        }
                    }
                }
                break;
            }
            case 'F': {
                // F pattern
                for (int py = 0; py < char_height; py++) {
                    for (int px = 0; px < char_width; px++) {
                        if (px == 0 || (py == 0 || py == 3) && px <= 3) {
                            SDL_RenderDrawPoint(sdl_renderer, char_x + px, y + py);
                        }
                    }
                }
                break;
            }
            case 'B': {
                // B pattern
                for (int py = 0; py < char_height; py++) {
                    for (int px = 0; px < char_width; px++) {
                        if (px == 0 || ((py == 0 || py == 3 || py == 6) && px >= 1 && px <= 3) ||
                            ((py == 1 || py == 2 || py == 4 || py == 5) && px == 4)) {
                            SDL_RenderDrawPoint(sdl_renderer, char_x + px, y + py);
                        }
                    }
                }
                break;
            }
            case 'M': {
                // M pattern
                for (int py = 0; py < char_height; py++) {
                    for (int px = 0; px < char_width; px++) {
                        if ((px == 0 || px == 4) || 
                            (py >= 1 && py <= 2 && (px == 1 || px == 3)) ||
                            (py == 3 && px == 2)) {
                            SDL_RenderDrawPoint(sdl_renderer, char_x + px, y + py);
                        }
                    }
                }
                break;
            }
            case 'V': {
                // V pattern
                for (int py = 0; py < char_height; py++) {
                    for (int px = 0; px < char_width; px++) {
                        if (((px == 0 || px == 4) && py <= 4) ||
                            (py == 5 && (px == 1 || px == 3)) ||
                            (py == 6 && px == 2)) {
                            SDL_RenderDrawPoint(sdl_renderer, char_x + px, y + py);
                        }
                    }
                }
                break;
            }
            case 'Z': {
                // Z pattern
                for (int py = 0; py < char_height; py++) {
                    for (int px = 0; px < char_width; px++) {
                        if ((py == 0 || py == 6) && px >= 0 && px <= 4) ||
                            (py == 1 && px == 4) ||
                            (py == 2 && px == 3) ||
                            (py == 3 && px == 2) ||
                            (py == 4 && px == 1) ||
                            (py == 5 && px == 0)) {
                            SDL_RenderDrawPoint(sdl_renderer, char_x + px, y + py);
                        }
                    }
                }
                break;
            }
            case 'J': {
                // J pattern
                for (int py = 0; py < char_height; py++) {
                    for (int px = 0; px < char_width; px++) {
                        if ((py == 0 && px >= 0 && px <= 4) ||
                            (py >= 1 && py <= 4 && px == 2) ||
                            (py == 5 && px == 0) ||
                            (py == 6 && px >= 1 && px <= 2)) {
                            SDL_RenderDrawPoint(sdl_renderer, char_x + px, y + py);
                        }
                    }
                }
                break;
            }
            case 'K': {
                // K pattern
                for (int py = 0; py < char_height; py++) {
                    for (int px = 0; px < char_width; px++) {
                        if (px == 0 || (py == 3 && px == 1) ||
                            (py == 2 && px == 2) || (py == 4 && px == 2) ||
                            (py == 1 && px == 3) || (py == 5 && px == 3) ||
                            (py == 0 && px == 4) || (py == 6 && px == 4)) {
                            SDL_RenderDrawPoint(sdl_renderer, char_x + px, y + py);
                        }
                    }
                }
                break;
            }
            case 'Q': {
                // Q pattern
                for (int py = 0; py < char_height; py++) {
                    for (int px = 0; px < char_width; px++) {
                        if ((py == 0 || py == 6) && px >= 1 && px <= 3) ||
                            (px == 0 || px == 4) && py >= 1 && py <= 5) ||
                            (py == 4 && px == 3) ||
                            (py == 5 && px == 4)) {
                            SDL_RenderDrawPoint(sdl_renderer, char_x + px, y + py);
                        }
                    }
                }
                break;
            }
            case '%': {
                // % pattern
                for (int py = 0; py < char_height; py++) {
                    for (int px = 0; px < char_width; px++) {
                        if ((py == 0 && (px == 0 || px == 1)) ||
                            (py == 1 && px == 0) ||
                            (py == 2 && px == 1) ||
                            (py == 3 && px == 2) ||
                            (py == 4 && px == 3) ||
                            (py == 5 && px == 4) ||
                            (py == 6 && (px == 3 || px == 4))) {
                            SDL_RenderDrawPoint(sdl_renderer, char_x + px, y + py);
                        }
                    }
                }
                break;
            }
            default: {
                // For unknown characters, draw a simple rectangle
                for (int py = 0; py < char_height; py++) {
                    for (int px = 0; px < char_width; px++) {
                        if (px == 0 || px == char_width-1 || py == 0 || py == char_height-1) {
                            SDL_RenderDrawPoint(sdl_renderer, char_x + px, y + py);
                        }
                    }
                }
                break;
            }
        }
    }
}

void Renderer::renderAIHUD(const std::string& current_phase, const std::string& last_ai_action, 
                          float world_temp, float world_nutrients, int ai_phase_progress) {
    // AI HUD background
    SDL_SetRenderDrawColor(sdl_renderer, 0, 0, 0, 180);
    SDL_Rect ai_hud_rect = {window_width - 300, 10, 290, 200};
    SDL_RenderFillRect(sdl_renderer, &ai_hud_rect);
    
    // AI HUD border
    SDL_SetRenderDrawColor(sdl_renderer, 100, 100, 255, 255);
    SDL_RenderDrawRect(sdl_renderer, &ai_hud_rect);
    
    // AI Status indicators (colored bars)
    int base_x = window_width - 290;
    int base_y = 20;
    
    // Current Phase indicator (purple)
    SDL_SetRenderDrawColor(sdl_renderer, 150, 0, 255, 255);
    SDL_Rect phase_bar = {base_x, base_y, 280, 8};
    SDL_RenderFillRect(sdl_renderer, &phase_bar);
    
    // World Temperature indicator (red to blue)
    int temp_color = static_cast<int>(world_temp * 2.55f);
    SDL_SetRenderDrawColor(sdl_renderer, temp_color, 0, 255 - temp_color, 255);
    SDL_Rect temp_bar = {base_x, base_y + 15, static_cast<int>(world_temp * 2.8f), 8};
    SDL_RenderFillRect(sdl_renderer, &temp_bar);
    
    // World Nutrients indicator (green)
    SDL_SetRenderDrawColor(sdl_renderer, 0, 255, 0, 255);
    SDL_Rect nutrient_bar = {base_x, base_y + 30, static_cast<int>(world_nutrients * 280), 8};
    SDL_RenderFillRect(sdl_renderer, &nutrient_bar);
    
    // AI Phase Progress indicator (yellow)
    SDL_SetRenderDrawColor(sdl_renderer, 255, 255, 0, 255);
    SDL_Rect progress_bar = {base_x, base_y + 45, static_cast<int>(ai_phase_progress * 2.8f), 8};
    SDL_RenderFillRect(sdl_renderer, &progress_bar);
    
    // AI Action indicator (cyan)
    SDL_SetRenderDrawColor(sdl_renderer, 0, 255, 255, 255);
    SDL_Rect action_bar = {base_x, base_y + 60, 280, 8};
    SDL_RenderFillRect(sdl_renderer, &action_bar);
    
    // Legend squares
    SDL_SetRenderDrawColor(sdl_renderer, 150, 0, 255, 255);
    SDL_Rect phase_label = {base_x, base_y + 75, 4, 4};
    SDL_RenderFillRect(sdl_renderer, &phase_label);
    
    SDL_SetRenderDrawColor(sdl_renderer, 255, 0, 0, 255);
    SDL_Rect temp_label = {base_x + 10, base_y + 75, 4, 4};
    SDL_RenderFillRect(sdl_renderer, &temp_label);
    
    SDL_SetRenderDrawColor(sdl_renderer, 0, 255, 0, 255);
    SDL_Rect nutrient_label = {base_x + 20, base_y + 75, 4, 4};
    SDL_RenderFillRect(sdl_renderer, &nutrient_label);
    
    SDL_SetRenderDrawColor(sdl_renderer, 255, 255, 0, 255);
    SDL_Rect progress_label = {base_x + 30, base_y + 75, 4, 4};
    SDL_RenderFillRect(sdl_renderer, &progress_label);
    
    SDL_SetRenderDrawColor(sdl_renderer, 0, 255, 255, 255);
    SDL_Rect action_label = {base_x + 40, base_y + 75, 4, 4};
    SDL_RenderFillRect(sdl_renderer, &action_label);
    
    // Text rendering using pixel-based text
    SDL_Color white = {255, 255, 255, 255};
    SDL_Color cyan = {0, 255, 255, 255};
    SDL_Color yellow = {255, 255, 0, 255};
    
    renderPixelText("AI STATUS", base_x, base_y - 15, white);
    renderPixelText("PHASE: " + current_phase.substr(0, 10), base_x, base_y + 90, cyan);
    renderPixelText("ACTION: " + last_ai_action.substr(0, 15), base_x, base_y + 110, white);
    renderPixelText("TEMP: " + std::to_string(static_cast<int>(world_temp * 100)), base_x, base_y + 130, white);
    renderPixelText("NUTRIENTS: " + std::to_string(static_cast<int>(world_nutrients * 100)), base_x, base_y + 150, white);
    renderPixelText("PROGRESS: " + std::to_string(ai_phase_progress) + "%", base_x, base_y + 170, yellow);
}
