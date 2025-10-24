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
    
    // Load fonts (continue even if fonts fail)
    if (!loadFonts()) {
        std::cerr << "Failed to load fonts! Continuing without text rendering..." << std::endl;
        // Don't return - continue without fonts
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
    SDL_SetRenderDrawColor(sdl_renderer, UITheme::BACKGROUND_DEEP_EARTH.r, UITheme::BACKGROUND_DEEP_EARTH.g, UITheme::BACKGROUND_DEEP_EARTH.b, 255);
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
    
    // Debug output (reduced frequency)
    static int debug_counter = 0;
    if (debug_counter++ % 60 == 0) { // Only print every 60 frames
        std::cout << "[DEBUG] Rendering world: " << render_x << "x" << render_y 
                  << " (tile_size: " << tile_size << ")" << std::endl;
    }
    
    for (int y = 0; y < render_y; ++y) {
        for (int x = 0; x < render_x; ++x) {
            auto& tile = world.getTile(x, y);
            
            // Apply pond color theme
            SDL_Color tile_color = getTileColor(tile);
            SDL_SetRenderDrawColor(sdl_renderer, tile_color.r, tile_color.g, tile_color.b, tile_color.a);
            
            SDL_Rect rect = {x * tile_size, y * tile_size, tile_size, tile_size};
            SDL_RenderFillRect(sdl_renderer, &rect);
        }
    }
}

void Renderer::renderAgents(const ECS& ecs) {
    auto agents = ecs.getAllComponents<Agent>();
    
    for (auto* agent : agents) {
        if (agent) {
            renderAgent(*agent);
        }
    }
}

void Renderer::handleEvents() {
    SDL_Event event;
    while (SDL_PollEvent(&event)) {
        switch (event.type) {
            case SDL_QUIT:
                should_close = true;
                break;
            case SDL_KEYDOWN:
                switch (event.key.keysym.sym) {
                    case SDLK_ESCAPE:
                        should_close = true;
                        break;
                    case SDLK_F11:
                    case SDLK_f:
                        toggleFullscreen();
                        break;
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
                    case SDLK_3:
                        speed_multiplier = 3.0f;
                        break;
                    case SDLK_4:
                        speed_multiplier = 4.0f;
                        break;
                    case SDLK_5:
                        speed_multiplier = 5.0f;
                        break;
                    case SDLK_0:
                        speed_multiplier = 0.5f;
                        break;
                }
                break;
            case SDL_MOUSEBUTTONDOWN:
                if (event.button.button == SDL_BUTTON_LEFT) {
                    handleMouseClick(event.button.x, event.button.y);
                    mouse_dragging = true;
                    mouse_drag_x = event.button.x;
                    mouse_drag_y = event.button.y;
                }
                break;
            case SDL_MOUSEBUTTONUP:
                if (event.button.button == SDL_BUTTON_LEFT) {
                    mouse_dragging = false;
                }
                break;
            case SDL_MOUSEMOTION:
                if (mouse_dragging) {
                    mouse_drag_x = event.motion.x;
                    mouse_drag_y = event.motion.y;
                }
                break;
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
        SDL_SetWindowSize(sdl_window, 1024, 768);
        SDL_SetWindowPosition(sdl_window, SDL_WINDOWPOS_CENTERED, SDL_WINDOWPOS_CENTERED);
    } else {
        SDL_SetWindowFullscreen(sdl_window, SDL_WINDOW_FULLSCREEN_DESKTOP);
    }
    
    is_fullscreen = !is_fullscreen;
    recalcTileSize();
}

void Renderer::setSpeedMultiplier(float multiplier) {
    speed_multiplier = multiplier;
}

float Renderer::getSpeedMultiplier() const {
    return speed_multiplier;
}

void Renderer::renderHUD(int tick_count, int agent_count, float avg_energy) {
    // Position: Top left corner
    int hud_x = UILayout::HUD_MARGIN;
    int hud_y = UILayout::HUD_MARGIN;
    int hud_width = UILayout::HUD_WIDTH;
    int hud_height = 200; // Auto height based on content
    
    // Render transparent panel
    renderTransparentPanel(hud_x, hud_y, hud_width, hud_height, UITheme::HUD_BACKGROUND, UITheme::HUD_BACKGROUND.a);
    
    // Title
    renderTextCentered("PRIMORDIUM v0.1", hud_x, hud_y + 10, hud_width, UITheme::PRIMARY_TEXT, FontSize::TITLE);
    
    // Metrics
    int y_offset = hud_y + 40;
    renderText("Tick: " + std::to_string(tick_count), hud_x + 10, y_offset, UITheme::SECONDARY_TEXT, FontSize::NORMAL);
    y_offset += UILayout::LINE_HEIGHT;
    
    renderText("Agents: " + std::to_string(agent_count), hud_x + 10, y_offset, UITheme::SECONDARY_TEXT, FontSize::NORMAL);
    y_offset += UILayout::LINE_HEIGHT;
    
    renderText("Avg Energy: " + std::to_string(static_cast<int>(avg_energy * 100)) + "%", hud_x + 10, y_offset, UITheme::SECONDARY_TEXT, FontSize::NORMAL);
    y_offset += UILayout::LINE_HEIGHT;
    
    renderText("Speed: " + std::to_string(static_cast<int>(speed_multiplier)) + "x", hud_x + 10, y_offset, UITheme::SECONDARY_TEXT, FontSize::NORMAL);
    y_offset += UILayout::LINE_HEIGHT + 10;
    
    // Energy bar
    int bar_width = hud_width - 20;
    int bar_height = 20;
    renderProgressBar(hud_x + 10, y_offset, bar_width, bar_height, avg_energy, UITheme::SUCCESS, UITheme::BACKGROUND_DEEP_EARTH);
    
    // Energy percentage
    renderTextRightAligned(std::to_string(static_cast<int>(avg_energy * 100)) + "%", hud_x + 10, y_offset + 5, bar_width, UITheme::PRIMARY_TEXT, FontSize::SMALL);
}

void Renderer::renderAIHUD(const std::string& current_phase, const std::string& last_ai_action, 
                          float world_temp, float world_nutrients, int ai_phase_progress) {
    // Position: Top right corner
    int hud_x = window_width - UILayout::HUD_WIDTH - UILayout::HUD_MARGIN;
    int hud_y = UILayout::HUD_MARGIN;
    int hud_width = UILayout::HUD_WIDTH;
    int hud_height = 200; // Auto height based on content
    
    // Render transparent panel
    renderTransparentPanel(hud_x, hud_y, hud_width, hud_height, UITheme::HUD_BACKGROUND, UITheme::HUD_BACKGROUND.a);
    
    // Title
    renderTextCentered("AI CONTROLLER", hud_x, hud_y + 10, hud_width, UITheme::PRIMARY_TEXT, FontSize::TITLE);
    
    // Status
    int y_offset = hud_y + 40;
    renderText("Phase: " + current_phase, hud_x + 10, y_offset, UITheme::SECONDARY_TEXT, FontSize::NORMAL);
    y_offset += UILayout::LINE_HEIGHT;
    
    renderText("Temperature: " + std::to_string(static_cast<int>(world_temp * 100)), hud_x + 10, y_offset, UITheme::SECONDARY_TEXT, FontSize::NORMAL);
    y_offset += UILayout::LINE_HEIGHT;
    
    renderText("Nutrients: " + std::to_string(static_cast<int>(world_nutrients * 100)), hud_x + 10, y_offset, UITheme::SECONDARY_TEXT, FontSize::NORMAL);
    y_offset += UILayout::LINE_HEIGHT + 10;
    
    // Last Action
    renderText("Last Action:", hud_x + 10, y_offset, UITheme::PRIMARY_TEXT, FontSize::SMALL);
    y_offset += UILayout::LINE_HEIGHT;
    
    renderTextMultiLine(last_ai_action, hud_x + 10, y_offset, hud_width - 20, UITheme::SECONDARY_TEXT, FontSize::SMALL);
    y_offset += 40;
    
    // Progress bar
    int bar_width = hud_width - 20;
    int bar_height = 20;
    float progress = ai_phase_progress / 100.0f;
    renderProgressBar(hud_x + 10, y_offset, bar_width, bar_height, progress, UITheme::ACCENT_TEXT, UITheme::BACKGROUND_DEEP_EARTH);
    
    // Progress percentage
    renderTextRightAligned(std::to_string(ai_phase_progress) + "%", hud_x + 10, y_offset + 5, bar_width, UITheme::PRIMARY_TEXT, FontSize::SMALL);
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

bool Renderer::hasMouseDrag() const {
    return mouse_dragging;
}

std::pair<int, int> Renderer::getMouseDrag() {
    return {mouse_drag_x, mouse_drag_y};
}

// Font management functions
bool Renderer::loadFonts() {
    // Try system fonts first (fallback)
    std::vector<std::string> font_paths = {
        "data/fonts/DejaVuSansMono.ttf",
        "./data/fonts/DejaVuSansMono.ttf",
        "../data/fonts/DejaVuSansMono.ttf",
        "/System/Library/Fonts/Monaco.ttf",  // macOS system font
        "/System/Library/Fonts/Courier.ttf", // macOS system font
        "/usr/share/fonts/truetype/dejavu/DejaVuSansMono.ttf", // Linux
        "/usr/share/fonts/TTF/DejaVuSansMono.ttf" // Linux
    };
    
    std::string working_path = "";
    for (const auto& path : font_paths) {
        TTF_Font* test_font = TTF_OpenFont(path.c_str(), 14);
        if (test_font) {
            TTF_CloseFont(test_font);
            working_path = path;
            std::cout << "[TIMESTAMP] Found working font: " << path << std::endl;
            break;
        }
    }
    
    if (working_path.empty()) {
        std::cerr << "Could not find any working font file" << std::endl;
        return false;
    }
    
    // Load fonts for different sizes
    fonts[FontSize::TITLE] = TTF_OpenFont(working_path.c_str(), 18);
    fonts[FontSize::NORMAL] = TTF_OpenFont(working_path.c_str(), 14);
    fonts[FontSize::SMALL] = TTF_OpenFont(working_path.c_str(), 12);
    fonts[FontSize::TINY] = TTF_OpenFont(working_path.c_str(), 10);
    
    // Check if all fonts loaded successfully
    for (auto& pair : fonts) {
        if (!pair.second) {
            std::cerr << "Failed to load font size " << static_cast<int>(pair.first) 
                      << ": " << TTF_GetError() << std::endl;
            return false;
        }
    }
    
    fonts_loaded = true;
    std::cout << "[TIMESTAMP] Fonts loaded successfully from: " << working_path << std::endl;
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
    if (!fonts_loaded) {
        // Fallback: draw simple colored rectangles for text
        SDL_SetRenderDrawColor(sdl_renderer, color.r, color.g, color.b, color.a);
        SDL_Rect rect = {x, y, static_cast<int>(text.length() * 8), 12};
        SDL_RenderFillRect(sdl_renderer, &rect);
        return;
    }
    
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
    if (!fonts_loaded) {
        // Fallback: center the rectangle
        int rect_width = static_cast<int>(text.length() * 8);
        int centered_x = x + (width - rect_width) / 2;
        renderText(text, centered_x, y, color, size);
        return;
    }
    
    TTF_Font* font = getFont(size);
    if (!font) return;
    
    int text_width, text_height;
    TTF_SizeText(font, text.c_str(), &text_width, &text_height);
    
    int centered_x = x + (width - text_width) / 2;
    renderText(text, centered_x, y, color, size);
}

void Renderer::renderTextRightAligned(const std::string& text, int x, int y, int width, SDL_Color color, FontSize size) {
    if (!fonts_loaded) {
        // Fallback: right align the rectangle
        int rect_width = static_cast<int>(text.length() * 8);
        int right_x = x + width - rect_width;
        renderText(text, right_x, y, color, size);
        return;
    }
    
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

void Renderer::recalcTileSize() {
    int actual_width, actual_height;
    SDL_GetWindowSize(sdl_window, &actual_width, &actual_height);
    
    // Update window dimensions
    window_width = actual_width;
    window_height = actual_height;
    
    // Calculate tile size to fit world in window (no HUD reservation)
    int world_size = 512; // 512x512 world (The First Pond)
    tile_size = std::min(actual_width / world_size, actual_height / world_size);
    
    // 1.2x larger tiles for better visibility but still fit full world
    tile_size = static_cast<int>(tile_size * 1.2f);
    
    // Ensure minimum tile size for visibility but allow smaller for full world view
    if (tile_size < 1) {
        tile_size = 1; // Allow 1x1 pixel tiles to see full world
    }
    
    // Debug output
    std::cout << "[DEBUG] Window: " << actual_width << "x" << actual_height 
              << ", Tile size: " << tile_size << std::endl;
}

void Renderer::renderTile(int x, int y, const Tile& tile) {
    SDL_Color color = getTileColor(tile);
    SDL_SetRenderDrawColor(sdl_renderer, color.r, color.g, color.b, color.a);
    
    SDL_Rect rect = {x * tile_size, y * tile_size, tile_size, tile_size};
    SDL_RenderFillRect(sdl_renderer, &rect);
}

void Renderer::renderAgent(const Agent& agent) {
    SDL_Color color = getAgentColor(agent);
    SDL_SetRenderDrawColor(sdl_renderer, color.r, color.g, color.b, color.a);
    
    int agent_x = static_cast<int>(agent.x * tile_size);
    int agent_y = static_cast<int>(agent.y * tile_size);
    
    SDL_Rect rect = {agent_x, agent_y, tile_size, tile_size};
    SDL_RenderFillRect(sdl_renderer, &rect);
}

SDL_Color Renderer::getTileColor(const Tile& tile) {
    // Pond environment color theme for tiles
    float temp = tile.temperature;
    float nutrients = tile.nutrient_density;
    
    // Pond depth gradient: deep pond to surface
    int r = static_cast<int>(UITheme::POND_DEEP.r + (UITheme::POND_SURFACE.r - UITheme::POND_DEEP.r) * temp);
    int g = static_cast<int>(UITheme::POND_DEEP.g + (UITheme::POND_SURFACE.g - UITheme::POND_DEEP.g) * temp);
    int b = static_cast<int>(UITheme::POND_DEEP.b + (UITheme::POND_SURFACE.b - UITheme::POND_DEEP.b) * temp);
    
    // Add nutrient cloud effect - more nutrients = greener tint
    r = std::min(255, r + static_cast<int>(nutrients * 20));
    g = std::min(255, g + static_cast<int>(nutrients * 40));
    b = std::min(255, b + static_cast<int>(nutrients * 30));
    
    // Add sediment particles effect (subtle brown tint)
    if (nutrients < 0.3f) {
        r = std::min(255, r + 10);
        g = std::min(255, g + 5);
        b = std::max(0, b - 5);
    }
    
    return {static_cast<Uint8>(r), static_cast<Uint8>(g), static_cast<Uint8>(b), 255};
}

SDL_Color Renderer::getAgentColor(const Agent& agent) {
    // Organism pixel cluster colors based on traits
    float energy = agent.energy;
    float age = agent.age;
    
    // Determine metabolism type from genome (simplified)
    float metabolism_type = agent.genome[0]; // 0-1 range
    
    // Photosynthetic organisms (green)
    if (metabolism_type < 0.33f) {
        return UITheme::ORGANISM_PHOTO;
    }
    // Predatory organisms (red)
    else if (metabolism_type < 0.66f) {
        return UITheme::ORGANISM_PRED;
    }
    // Chemosynthetic organisms (blue)
    else {
        return UITheme::ORGANISM_CHEMO;
    }
}
