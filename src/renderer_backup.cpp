#include "renderer.h"
#include <iostream>
#include <cmath>
#include <iomanip>
#include <sstream>

Renderer::Renderer(int width, int height) 
    : window_width(width), window_height(height), sdl_renderer(nullptr), sdl_window(nullptr) {
    
    // Initialize SDL
    if (SDL_Init(SDL_INIT_VIDEO) < 0) {
        std::cerr << "SDL could not initialize! SDL_Error: " << SDL_GetError() << std::endl;
        return;
    }
    
    // Initialize SDL_ttf
    if (TTF_Init() == -1) {
        std::cerr << "SDL_ttf could not initialize! TTF_Error: " << TTF_GetError() << std::endl;
        return;
    }
    
    // Create window
    // Use linear scaling for crisp text rendering
    SDL_SetHint(SDL_HINT_RENDER_SCALE_QUALITY, "1"); // linear
    sdl_window = SDL_CreateWindow("Primordium", SDL_WINDOWPOS_UNDEFINED, SDL_WINDOWPOS_UNDEFINED, 
                                  window_width, window_height, SDL_WINDOW_SHOWN | SDL_WINDOW_ALLOW_HIGHDPI | SDL_WINDOW_RESIZABLE);
    
    // Start in windowed mode (not fullscreen)
    // SDL_SetWindowFullscreen(sdl_window, SDL_WINDOW_FULLSCREEN_DESKTOP);
    if (!sdl_window) {
        std::cerr << "Window could not be created! SDL_Error: " << SDL_GetError() << std::endl;
        return;
    }
    
    // Create renderer
    sdl_renderer = SDL_CreateRenderer(sdl_window, -1, SDL_RENDERER_ACCELERATED | SDL_RENDERER_PRESENTVSYNC);
    if (!sdl_renderer) {
        std::cerr << "Renderer could not be created! SDL_Error: " << SDL_GetError() << std::endl;
        return;
    }
    
    // Load fonts
    if (!loadFonts()) {
        std::cerr << "Failed to load fonts!" << std::endl;
        return;
    }
    
    // Calculate tile size to fit world in window
    recalcTileSize();
    
    std::cout << "[TIMESTAMP] Renderer initialized successfully" << std::endl;
}

Renderer::~Renderer() {
    cleanupFonts();
    if (sdl_renderer) {
        SDL_DestroyRenderer(sdl_renderer);
    }
    if (sdl_window) {
        SDL_DestroyWindow(sdl_window);
    }
    TTF_Quit();
    SDL_Quit();
}

void Renderer::clear() {
    SDL_SetRenderDrawColor(sdl_renderer, 0, 0, 0, 255);
    SDL_RenderClear(sdl_renderer);
}

void Renderer::present() {
    SDL_RenderPresent(sdl_renderer);
}

void Renderer::renderWorld(const World& world) {
    int max_x = world.getWidth();
    int max_y = world.getHeight();
    
    // Calculate how many tiles fit on screen
    int tiles_x = window_width / tile_size;
    int tiles_y = window_height / tile_size;
    
    // Render the full world if it fits, otherwise render as much as possible
    int render_x = std::min(max_x, tiles_x);
    int render_y = std::min(max_y, tiles_y);
    
    // Debug: Print tile size and world dimensions
    static int debug_counter = 0;
    if (debug_counter++ % 100 == 0) {
        std::cout << "[DEBUG] Rendering world: " << render_x << "x" << render_y << ", tile_size: " << tile_size 
                  << ", Screen tiles: " << tiles_x << "x" << tiles_y << ", Window: " << window_width << "x" << window_height << std::endl;
    }
    
    for (int y = 0; y < render_y; ++y) {
        for (int x = 0; x < render_x; ++x) {
            auto& tile = world.getTile(x, y);
            
            // Color based on temperature and nutrients
            int r = static_cast<int>(tile.temperature * 255);
            int g = static_cast<int>(tile.nutrient_density * 255);
            int b = static_cast<int>(tile.temperature * 128);
            
            SDL_SetRenderDrawColor(sdl_renderer, r, g, b, 255);
            
            SDL_Rect rect = {x * tile_size, y * tile_size, tile_size, tile_size};
            SDL_RenderFillRect(sdl_renderer, &rect);
        }
    }
}

void Renderer::renderAgents(const ECS& ecs) {
    auto agents = ecs.getAllComponents<Agent>();
    
    // Debug: Print agent count
    static int debug_counter = 0;
    if (debug_counter++ % 100 == 0) {
        std::cout << "[DEBUG] Rendering " << agents.size() << " agents" << std::endl;
    }
    
    for (const auto& agent : agents) {
        if (agent) {
            // Color based on energy level
            int energy_color = static_cast<int>(agent->energy * 255);
            SDL_SetRenderDrawColor(sdl_renderer, energy_color, 255 - energy_color, 0, 255);
            
            int screen_x = agent->x * tile_size;
            int screen_y = agent->y * tile_size;
            
            SDL_Rect rect = {screen_x, screen_y, tile_size, tile_size};
            SDL_RenderFillRect(sdl_renderer, &rect);
            
            // Debug: Print first agent position
            if (debug_counter % 100 == 0 && agents.size() > 0) {
                std::cout << "[DEBUG] First agent at: " << agent->x << "," << agent->y << " -> " << screen_x << "," << screen_y << std::endl;
            }
        }
    }
}

void Renderer::handleEvents() {
    SDL_Event event;
    while (SDL_PollEvent(&event)) {
        if (event.type == SDL_QUIT) {
            should_close = true;
        } else if (event.type == SDL_KEYDOWN) {
            switch (event.key.keysym.sym) {
                case SDLK_PLUS:
                case SDLK_EQUALS:
                    speed_multiplier = std::min(10.0f, speed_multiplier + 0.5f);
                    break;
                case SDLK_MINUS:
                    speed_multiplier = std::max(0.1f, speed_multiplier - 0.5f);
                    break;
                case SDLK_1:
                    speed_multiplier = 1.0f;
                    break;
                case SDLK_2:
                    speed_multiplier = 2.0f;
                    break;
                case SDLK_5:
                    speed_multiplier = 5.0f;
                    break;
                case SDLK_0:
                    speed_multiplier = 0.5f;
                    break;
                case SDLK_f:
                case SDLK_F11:
                    toggleFullscreen();
                    break;
                case SDLK_ESCAPE:
                    should_close = true;
                    break;
                case SDLK_p:
                    togglePixelArtMode();
                    recalcTileSize();
                    break;
            }
        } else if (event.type == SDL_MOUSEBUTTONDOWN) {
            if (event.button.button == SDL_BUTTON_LEFT) {
                mouse_clicked = true;
                mouse_click_x = event.button.x;
                mouse_click_y = event.button.y;
            }
        }
    }
}

bool Renderer::shouldClose() const {
    return should_close;
}

void Renderer::toggleFullscreen() {
    static bool is_fullscreen = false;
    if (is_fullscreen) {
        SDL_SetWindowFullscreen(sdl_window, 0);
        SDL_SetWindowSize(sdl_window, 1280, 720);
        SDL_SetWindowPosition(sdl_window, SDL_WINDOWPOS_CENTERED, SDL_WINDOWPOS_CENTERED);
        is_fullscreen = false;
    } else {
        SDL_SetWindowFullscreen(sdl_window, SDL_WINDOW_FULLSCREEN_DESKTOP);
        is_fullscreen = true;
    }
    // Reapply scale mode after fullscreen change
    applyScaleMode();
    recalcTileSize();
}

void Renderer::setSpeedMultiplier(float multiplier) {
    speed_multiplier = multiplier;
}

float Renderer::getSpeedMultiplier() const {
    return speed_multiplier;
}

void Renderer::applyScaleMode() {
    if (pixel_art_mode) {
        SDL_SetHint(SDL_HINT_RENDER_SCALE_QUALITY, "0");
        SDL_RenderSetLogicalSize(sdl_renderer, logical_width, logical_height);
        SDL_RenderSetIntegerScale(sdl_renderer, SDL_TRUE);
        window_width = logical_width;
        window_height = logical_height;
    } else {
        SDL_SetHint(SDL_HINT_RENDER_SCALE_QUALITY, "1");
        SDL_RenderSetLogicalSize(sdl_renderer, 0, 0); // disable logical size
        SDL_RenderSetIntegerScale(sdl_renderer, SDL_FALSE);
        SDL_GetRendererOutputSize(sdl_renderer, &window_width, &window_height);
    }
}

void Renderer::recalcTileSize() {
    int world_size = 128;
    
    // Get actual window size (important for fullscreen)
    int actual_width, actual_height;
    SDL_GetWindowSize(sdl_window, &actual_width, &actual_height);
    
    // Get renderer output size (important for fullscreen)
    int renderer_width, renderer_height;
    SDL_GetRendererOutputSize(sdl_renderer, &renderer_width, &renderer_height);
    
    // For HiDPI/Retina displays, use window size for calculations
    // but use renderer size for rendering dimensions
    int available_width = actual_width;
    int available_height = actual_height;
    
    // Calculate tile size to fill the entire screen
    tile_size = std::max(1, std::min(available_width / world_size, available_height / world_size));
    
    // Force extremely small tile size to show more of the world
    if (tile_size > 1) {
        tile_size = 1;
    }
    
    // For fullscreen, use maximum possible tile size
    int max_tile_size = std::min(available_width / world_size, available_height / world_size);
    if (tile_size < max_tile_size) {
        tile_size = max_tile_size;
    }
    
    // Update window dimensions to use window size (not renderer size)
    window_width = actual_width;
    window_height = actual_height;
    
    // Debug output
    static int debug_counter = 0;
    if (debug_counter++ % 100 == 0) {
        std::cout << "[DEBUG] Window: " << actual_width << "x" << actual_height 
                  << ", Renderer: " << renderer_width << "x" << renderer_height
                  << ", Available: " << available_width << "x" << available_height 
                  << ", Tile size: " << tile_size << std::endl;
    }
}

void Renderer::togglePixelArtMode() {
    pixel_art_mode = !pixel_art_mode;
    applyScaleMode();
}

void Renderer::renderHUD(int tick_count, int agent_count, float avg_energy) {
    // HUD background - much smaller, positioned lower
    SDL_SetRenderDrawColor(sdl_renderer, 0, 0, 0, 180);
    SDL_Rect hud_rect = {10, window_height - 120, 150, 100};
    SDL_RenderFillRect(sdl_renderer, &hud_rect);
    
    // HUD border
    SDL_SetRenderDrawColor(sdl_renderer, 255, 255, 255, 255);
    SDL_RenderDrawRect(sdl_renderer, &hud_rect);
    
    // Speed indicator (green bar)
    SDL_SetRenderDrawColor(sdl_renderer, 0, 255, 0, 255);
    int speed_bar_width = static_cast<int>(speed_multiplier * 20);
    SDL_Rect speed_bar = {20, window_height - 110, speed_bar_width, 8};
    SDL_RenderFillRect(sdl_renderer, &speed_bar);
    
    // Agent count indicator (blue bar)
    SDL_SetRenderDrawColor(sdl_renderer, 0, 100, 255, 255);
    int agent_bar_width = std::min(200, agent_count / 10);
    SDL_Rect agent_bar = {20, window_height - 95, agent_bar_width, 8};
    SDL_RenderFillRect(sdl_renderer, &agent_bar);
    
    // Energy indicator (yellow bar)
    SDL_SetRenderDrawColor(sdl_renderer, 255, 255, 0, 255);
    int energy_bar_width = static_cast<int>(avg_energy * 200);
    SDL_Rect energy_bar = {20, window_height - 80, energy_bar_width, 8};
    SDL_RenderFillRect(sdl_renderer, &energy_bar);
    
    // Tick indicator (red bar - shows simulation progress)
    SDL_SetRenderDrawColor(sdl_renderer, 255, 0, 0, 255);
    int tick_bar_width = (tick_count % 1000) / 5; // Reset every 1000 ticks
    SDL_Rect tick_bar = {20, window_height - 65, tick_bar_width, 8};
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
    
    // Text labels using pixel text (renderPixelText draws shadow). Coordinates are in logical space.
    SDL_Color white = {255, 255, 255, 255};
    SDL_Color green = {0, 255, 0, 255};
    SDL_Color blue = {0, 100, 255, 255};
    SDL_Color yellow = {255, 255, 0, 255};
    SDL_Color red = {255, 0, 0, 255};
    renderPixelText("SPEED", 10, 10, green);
    renderPixelText("AGENTS", 10, 20, blue);
    renderPixelText("ENERGY", 10, 30, yellow);
    renderPixelText("TICK", 10, 40, red);
    
    // Control instructions
    renderPixelText("CONTROLS:", 10, 60, white);
    renderPixelText("+/- SPEED", 10, 70, white);
    renderPixelText("F FULLSCREEN", 10, 80, white);
    renderPixelText("CLICK NUTRIENTS", 10, 90, white);
}

void Renderer::renderText(const std::string& text, int x, int y, SDL_Color color) {
    // Temporarily disabled due to SDL2_ttf link issues
    // TODO: Fix SDL2_ttf linking
}

// renderPixelText function removed - using SDL2_ttf instead
void Renderer::renderPixelText(const std::string& text, int x, int y, SDL_Color color) {
    // This function is deprecated - use renderText() with SDL2_ttf instead
    renderText(text, x, y, color, FontSize::NORMAL);
}
        int char_x = x + static_cast<int>(i) * ((char_width + 1) * glyph_scale);
        
        SDL_SetRenderDrawColor(sdl_renderer, color.r, color.g, color.b, color.a);
        auto drawGlyphPixel = [&](int px, int py) {
            SDL_Color shadow = {0, 0, 0, 200};
            SDL_Rect s = { char_x + px * glyph_scale + 1, y + py * glyph_scale + 1, glyph_scale, glyph_scale };
            SDL_SetRenderDrawColor(sdl_renderer, shadow.r, shadow.g, shadow.b, shadow.a);
            SDL_RenderFillRect(sdl_renderer, &s);
            SDL_Rect r = { char_x + px * glyph_scale, y + py * glyph_scale, glyph_scale, glyph_scale };
            SDL_SetRenderDrawColor(sdl_renderer, color.r, color.g, color.b, color.a);
            SDL_RenderFillRect(sdl_renderer, &r);
        };
        
        // Draw simple patterns for each character
        switch (c) {
            case 'A':
                // Simple A shape
                for (int py = 0; py < char_height; py++) {
                    for (int px = 0; px < char_width; px++) {
                        if ((py == 0 && px == 2) ||
                            (py == 1 && (px == 1 || px == 3)) ||
                            (py == 2 && (px == 0 || px == 4)) ||
                            (py >= 3 && (px == 0 || px == 2 || px == 4))) {
                            drawGlyphPixel(px, py);
                        }
                    }
                }
                break;
            case 'G':
                // Simple G shape
                for (int py = 0; py < char_height; py++) {
                    for (int px = 0; px < char_width; px++) {
                        if ((py == 0 && px >= 1 && px <= 3) ||
                            (py == 1 && px == 0) ||
                            (py == 2 && px == 0) ||
                            (py == 3 && (px == 0 || px == 2 || px == 4)) ||
                            (py == 4 && (px == 0 || px == 4)) ||
                            (py == 5 && px == 0) ||
                            (py == 6 && px >= 1 && px <= 3)) {
                            drawGlyphPixel(px, py);
                        }
                    }
                }
                break;
            case 'E':
                // Simple E shape
                for (int py = 0; py < char_height; py++) {
                    for (int px = 0; px < char_width; px++) {
                        if (px == 0 || (py == 0 || py == 3 || py == 6) && px <= 3) {
                            drawGlyphPixel(px, py);
                        }
                    }
                }
                break;
            case 'N':
                // Simple N shape
                for (int py = 0; py < char_height; py++) {
                    for (int px = 0; px < char_width; px++) {
                        if ((px == 0 || px == 4) || (py == px && py >= 1 && py <= 5)) {
                            drawGlyphPixel(px, py);
                        }
                    }
                }
                break;
            case 'T':
                // Simple T shape
                for (int py = 0; py < char_height; py++) {
                    for (int px = 0; px < char_width; px++) {
                        if ((py == 0 && px >= 0 && px <= 4) || (px == 2)) {
                            drawGlyphPixel(px, py);
                        }
                    }
                }
                break;
            case 'S':
                // Simple S shape
                for (int py = 0; py < char_height; py++) {
                    for (int px = 0; px < char_width; px++) {
                        if ((py == 0 && px >= 1 && px <= 3) ||
                            (py == 1 && px == 0) ||
                            (py == 2 && px >= 1 && px <= 3) ||
                            (py == 3 && px == 4) ||
                            (py == 4 && px >= 1 && px <= 3) ||
                            (py == 5 && px == 0) ||
                            (py == 6 && px >= 1 && px <= 3)) {
                            drawGlyphPixel(px, py);
                        }
                    }
                }
                break;
            case 'P':
                // Simple P shape
                for (int py = 0; py < char_height; py++) {
                    for (int px = 0; px < char_width; px++) {
                        if (px == 0 || ((py == 0 || py == 3) && px >= 1 && px <= 3) ||
                            ((py == 1 || py == 2) && px == 4)) {
                            drawGlyphPixel(px, py);
                        }
                    }
                }
                break;
            case 'D':
                // Simple D shape
                for (int py = 0; py < char_height; py++) {
                    for (int px = 0; px < char_width; px++) {
                        if (px == 0 || (px == 4 && py >= 1 && py <= 5) ||
                            ((py == 0 || py == 6) && px >= 1 && px <= 3)) {
                            drawGlyphPixel(px, py);
                        }
                    }
                }
                break;
            case 'R':
                // Simple R shape
                for (int py = 0; py < char_height; py++) {
                    for (int px = 0; px < char_width; px++) {
                        if (px == 0 || (py == 0 && px >= 1 && px <= 3) ||
                            (py == 1 && px == 4) ||
                            (py == 2 && px >= 1 && px <= 3) ||
                            (py == 3 && px == 4) ||
                            (py >= 4 && (px == 0 || px == 4))) {
                            drawGlyphPixel(px, py);
                        }
                    }
                }
                break;
            case 'O':
                // Simple O shape
                for (int py = 0; py < char_height; py++) {
                    for (int px = 0; px < char_width; px++) {
                        if (((px == 0 || px == 4) && py >= 1 && py <= 5) ||
                            ((py == 0 || py == 6) && px >= 1 && px <= 3)) {
                            drawGlyphPixel(px, py);
                        }
                    }
                }
                break;
            case 'C':
                // Simple C shape
                for (int py = 0; py < char_height; py++) {
                    for (int px = 0; px < char_width; px++) {
                        if (px == 0 || ((py == 0 || py == 6) && px >= 1 && px <= 3)) {
                            drawGlyphPixel(px, py);
                        }
                    }
                }
                break;
            case 'L':
                // Simple L shape
                for (int py = 0; py < char_height; py++) {
                    for (int px = 0; px < char_width; px++) {
                        if (px == 0 || (py == 6 && px <= 3)) {
                            drawGlyphPixel(px, py);
                        }
                    }
                }
                break;
            case 'H':
                // Simple H shape
                for (int py = 0; py < char_height; py++) {
                    for (int px = 0; px < char_width; px++) {
                        if ((px == 0 || px == 4) || (py == 3 && px >= 1 && px <= 3)) {
                            drawGlyphPixel(px, py);
                        }
                    }
                }
                break;
            case 'I':
                // Simple I shape
                for (int py = 0; py < char_height; py++) {
                    for (int px = 0; px < char_width; px++) {
                        if (px == 2) {
                            SDL_RenderDrawPoint(sdl_renderer, char_x + px, y + py);
                        }
                    }
                }
                break;
            case 'U':
                // Simple U shape
                for (int py = 0; py < char_height; py++) {
                    for (int px = 0; px < char_width; px++) {
                        if ((px == 0 || px == 4) && py < 6 ||
                            (py == 6 && px >= 1 && px <= 3)) {
                            SDL_RenderDrawPoint(sdl_renderer, char_x + px, y + py);
                        }
                    }
                }
                break;
            case 'Y':
                // Simple Y shape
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
            case 'X':
                // Simple X shape
                for (int py = 0; py < char_height; py++) {
                    for (int px = 0; px < char_width; px++) {
                        if ((px == py || px == 4 - py) && py >= 1 && py <= 5) {
                            SDL_RenderDrawPoint(sdl_renderer, char_x + px, y + py);
                        }
                    }
                }
                break;
            case 'B':
                // Simple B shape
                for (int py = 0; py < char_height; py++) {
                    for (int px = 0; px < char_width; px++) {
                        if (px == 0 || ((py == 0 || py == 3 || py == 6) && px >= 1 && px <= 3) ||
                            ((py == 1 || py == 2 || py == 4 || py == 5) && px == 4)) {
                            SDL_RenderDrawPoint(sdl_renderer, char_x + px, y + py);
                        }
                    }
                }
                break;
            case 'M':
                // Simple M shape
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
            case 'V':
                // Simple V shape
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
            case 'Z':
                // Simple Z shape
                for (int py = 0; py < char_height; py++) {
                    for (int px = 0; px < char_width; px++) {
                        if ((py == 0 || py == 6) && px >= 0 && px <= 4 ||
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
            case 'J':
                // Simple J shape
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
            case 'K':
                // Simple K shape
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
            case 'Q':
                // Simple Q shape
                for (int py = 0; py < char_height; py++) {
                    for (int px = 0; px < char_width; px++) {
                        if (((py == 0 || py == 6) && px >= 1 && px <= 3) ||
                            ((px == 0 || px == 4) && py >= 1 && py <= 5) ||
                            (py == 4 && px == 3) ||
                            (py == 5 && px == 4)) {
                            SDL_RenderDrawPoint(sdl_renderer, char_x + px, y + py);
                        }
                    }
                }
                break;
            case 'W':
                // Simple W shape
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
            case '0':
            case '1':
            case '2':
            case '3':
            case '4':
            case '5':
            case '6':
            case '7':
            case '8':
            case '9':
                // Simple numbers - just draw rectangles for now
                for (int py = 0; py < char_height; py++) {
                    for (int px = 0; px < char_width; px++) {
                        if (px == 0 || px == char_width-1 || py == 0 || py == char_height-1) {
                            SDL_RenderDrawPoint(sdl_renderer, char_x + px, y + py);
                        }
                    }
                }
                break;
            case ':':
                // Colon
                drawGlyphPixel(2, 2);
                drawGlyphPixel(2, 4);
                break;
            case '%':
                // Percent sign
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
            case ' ':
                // Space - do nothing
                break;
            default:
                // For unknown characters, draw a simple rectangle
                for (int py = 0; py < char_height; py++) {
                    for (int px = 0; px < char_width; px++) {
                        if (px == 0 || px == char_width-1 || py == 0 || py == char_height-1) {
                            drawGlyphPixel(px, py);
                        }
                    }
                }
                break;
        }
    }
}

void Renderer::renderAIHUD(const std::string& current_phase, const std::string& last_ai_action, 
                          float world_temp, float world_nutrients, int ai_phase_progress) {
    // AI HUD background - much smaller, positioned at top right
    SDL_SetRenderDrawColor(sdl_renderer, 0, 0, 0, 180);
    SDL_Rect ai_hud_rect = {window_width - 160, 10, 150, 100};
    SDL_RenderFillRect(sdl_renderer, &ai_hud_rect);
    
    // AI HUD border
    SDL_SetRenderDrawColor(sdl_renderer, 100, 100, 255, 255);
    SDL_RenderDrawRect(sdl_renderer, &ai_hud_rect);
    
    // AI Status indicators (colored bars)
    int base_x = window_width - 150;
    int base_y = 20;
    
    // Current Phase indicator (purple)
    SDL_SetRenderDrawColor(sdl_renderer, 150, 0, 255, 255);
    SDL_Rect phase_bar = {base_x, base_y, 140, 8};
    SDL_RenderFillRect(sdl_renderer, &phase_bar);
    
    // World Temperature indicator (red to blue)
    int temp_color = static_cast<int>(world_temp * 2.55f);
    SDL_SetRenderDrawColor(sdl_renderer, temp_color, 0, 255 - temp_color, 255);
    SDL_Rect temp_bar = {base_x, base_y + 15, static_cast<int>(world_temp * 1.4f), 8};
    SDL_RenderFillRect(sdl_renderer, &temp_bar);
    
    // World Nutrients indicator (green)
    SDL_SetRenderDrawColor(sdl_renderer, 0, 255, 0, 255);
    SDL_Rect nutrient_bar = {base_x, base_y + 30, static_cast<int>(world_nutrients * 140), 8};
    SDL_RenderFillRect(sdl_renderer, &nutrient_bar);
    
    // AI Phase Progress indicator (yellow)
    SDL_SetRenderDrawColor(sdl_renderer, 255, 255, 0, 255);
    SDL_Rect progress_bar = {base_x, base_y + 45, static_cast<int>(ai_phase_progress * 1.4f), 8};
    SDL_RenderFillRect(sdl_renderer, &progress_bar);
    
    // AI Action indicator (cyan)
    SDL_SetRenderDrawColor(sdl_renderer, 0, 255, 255, 255);
    SDL_Rect action_bar = {base_x, base_y + 60, 140, 8};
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
    
    // Text rendering using pixel text
    SDL_Color white = {255, 255, 255, 255};
    SDL_Color cyan = {0, 255, 255, 255};
    SDL_Color yellow = {255, 255, 0, 255};
    // Draw AI text at native scale (renderPixelText handles its own shadow)
    renderPixelText("AI STATUS", base_x - 200, 10, white);
    renderPixelText("PHASE: " + current_phase.substr(0, 10), base_x - 200, 20, cyan);
    renderPixelText("ACTION: " + last_ai_action.substr(0, 15), base_x - 200, 30, white);
    renderPixelText("TEMP: " + std::to_string(static_cast<int>(world_temp * 100)), base_x - 200, 40, white);
    renderPixelText("NUTRIENTS: " + std::to_string(static_cast<int>(world_nutrients * 100)), base_x - 200, 50, white);
    renderPixelText("PROGRESS: " + std::to_string(ai_phase_progress) + "%", base_x - 200, 60, yellow);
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
    mouse_clicked = false;
    return {mouse_click_x, mouse_click_y};
}

// Font management functions
bool Renderer::loadFonts() {
    const std::string font_path = "data/fonts/DejaVuSansMono.ttf";
    
    // Load fonts for different sizes
    fonts[FontSize::TITLE] = TTF_OpenFont(font_path.c_str(), 18);
    fonts[FontSize::NORMAL] = TTF_OpenFont(font_path.c_str(), 14);
    fonts[FontSize::SMALL] = TTF_OpenFont(font_path.c_str(), 12);
    fonts[FontSize::TINY] = TTF_OpenFont(font_path.c_str(), 10);
    
    // Check if all fonts loaded successfully
    for (auto& pair : fonts) {
        if (!pair.second) {
            std::cerr << "Failed to load font size " << static_cast<int>(pair.first) 
                      << ": " << TTF_GetError() << std::endl;
            return false;
        }
    }
    
    fonts_loaded = true;
    std::cout << "[TIMESTAMP] Fonts loaded successfully" << std::endl;
    return true;
}

void Renderer::cleanupFonts() {
    for (auto& pair : fonts) {
        if (pair.second) {
            TTF_CloseFont(pair.second);
        }
    }
    fonts.clear();
    fonts_loaded = false;
}

TTF_Font* Renderer::getFont(FontSize size) {
    if (!fonts_loaded) {
        return nullptr;
    }
    auto it = fonts.find(size);
    return (it != fonts.end()) ? it->second : nullptr;
}

// New text rendering functions
void Renderer::renderText(const std::string& text, int x, int y, SDL_Color color, FontSize size) {
    TTF_Font* font = getFont(size);
    if (!font) return;
    
    SDL_Surface* surface = TTF_RenderText_Blended(font, text.c_str(), color);
    if (!surface) return;
    
    SDL_Texture* texture = SDL_CreateTextureFromSurface(sdl_renderer, surface);
    if (!texture) {
        SDL_FreeSurface(surface);
        return;
    }
    
    SDL_Rect dest = {x, y, surface->w, surface->h};
    SDL_RenderCopy(sdl_renderer, texture, nullptr, &dest);
    
    SDL_DestroyTexture(texture);
    SDL_FreeSurface(surface);
}

void Renderer::renderTextCentered(const std::string& text, int x, int y, int width, SDL_Color color, FontSize size) {
    TTF_Font* font = getFont(size);
    if (!font) return;
    
    int text_width, text_height;
    TTF_SizeText(font, text.c_str(), &text_width, &text_height);
    
    int centered_x = x + (width - text_width) / 2;
    renderText(text, centered_x, y, color, size);
}

void Renderer::renderTextRightAligned(const std::string& text, int x, int y, int width, SDL_Color color, FontSize size) {
    TTF_Font* font = getFont(size);
    if (!font) return;
    
    int text_width, text_height;
    TTF_SizeText(font, text.c_str(), &text_width, &text_height);
    
    int right_x = x + width - text_width;
    renderText(text, right_x, y, color, size);
}

void Renderer::renderTextMultiLine(const std::string& text, int x, int y, int max_width, SDL_Color color, FontSize size) {
    std::istringstream iss(text);
    std::string line;
    int line_y = y;
    
    while (std::getline(iss, line)) {
        renderText(line, x, line_y, color, size);
        line_y += UILayout::LINE_HEIGHT;
    }
}

// UI rendering helpers
void Renderer::renderTransparentPanel(int x, int y, int w, int h, SDL_Color bg, uint8_t alpha) {
    SDL_SetRenderDrawBlendMode(sdl_renderer, SDL_BLENDMODE_BLEND);
    SDL_SetRenderDrawColor(sdl_renderer, bg.r, bg.g, bg.b, alpha);
    SDL_Rect panel = {x, y, w, h};
    SDL_RenderFillRect(sdl_renderer, &panel);
    
    // Border
    SDL_SetRenderDrawColor(sdl_renderer, UITheme::BORDER.r, UITheme::BORDER.g, UITheme::BORDER.b, 255);
    SDL_RenderDrawRect(sdl_renderer, &panel);
}

void Renderer::renderProgressBar(int x, int y, int width, int height, float progress, SDL_Color fill_color, SDL_Color bg_color) {
    // Background
    SDL_SetRenderDrawColor(sdl_renderer, bg_color.r, bg_color.g, bg_color.b, bg_color.a);
    SDL_Rect bg_rect = {x, y, width, height};
    SDL_RenderFillRect(sdl_renderer, &bg_rect);
    
    // Progress fill
    int fill_width = static_cast<int>(width * progress);
    if (fill_width > 0) {
        SDL_SetRenderDrawColor(sdl_renderer, fill_color.r, fill_color.g, fill_color.b, fill_color.a);
        SDL_Rect fill_rect = {x, y, fill_width, height};
        SDL_RenderFillRect(sdl_renderer, &fill_rect);
    }
    
    // Border
    SDL_SetRenderDrawColor(sdl_renderer, UITheme::BORDER.r, UITheme::BORDER.g, UITheme::BORDER.b, 255);
    SDL_RenderDrawRect(sdl_renderer, &bg_rect);
}
