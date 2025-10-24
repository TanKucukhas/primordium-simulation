#pragma once

#include <SDL2/SDL.h>
#include <SDL2/SDL_ttf.h>
#include "world.h"
#include "ecs.h"
#include "ui_theme.h"
#include <memory>
#include <map>

class Renderer {
private:
    SDL_Window* sdl_window;
    SDL_Renderer* sdl_renderer;
    int window_width, window_height;
    bool should_close = false;
    float speed_multiplier = 1.0f;
    
    // Mouse interaction
    bool mouse_clicked = false;
    bool mouse_dragging = false;
    int mouse_click_x = 0, mouse_click_y = 0;
    int mouse_drag_x = 0, mouse_drag_y = 0;
    
    // Font system
    std::map<FontSize, TTF_Font*> fonts;
    bool fonts_loaded = false;
    
public:
    Renderer(int width, int height);
    ~Renderer();
    
    void clear();
    void renderWorld(const World& world);
    void renderAgents(const ECS& ecs);
    void present();
    
    // Input handling
    void handleEvents();
    
    // Check if window should close
    bool shouldClose() const;
    
    // Toggle fullscreen
    void toggleFullscreen();
    
    // Speed control
    void setSpeedMultiplier(float multiplier);
    float getSpeedMultiplier() const;
    
    // HUD rendering
    void renderHUD(int tick_count, int agent_count, float avg_energy);
    void renderText(const std::string& text, int x, int y, SDL_Color color = UITheme::PRIMARY_TEXT, FontSize size = FontSize::NORMAL);
    void renderTextCentered(const std::string& text, int x, int y, int width, SDL_Color color = UITheme::PRIMARY_TEXT, FontSize size = FontSize::NORMAL);
    void renderTextRightAligned(const std::string& text, int x, int y, int width, SDL_Color color = UITheme::PRIMARY_TEXT, FontSize size = FontSize::NORMAL);
    void renderTextMultiLine(const std::string& text, int x, int y, int max_width, SDL_Color color = UITheme::PRIMARY_TEXT, FontSize size = FontSize::NORMAL);
    void renderAIHUD(const std::string& current_phase, const std::string& last_ai_action, 
                    float world_temp, float world_nutrients, int ai_phase_progress);
    
    // Mouse interaction
    void handleMouseClick(int x, int y);
    bool hasMouseClick() const;
    std::pair<int, int> getMouseClick();
    
    // Mouse drag methods
    bool hasMouseDrag() const;
    std::pair<int, int> getMouseDrag();
    
    // Public access to tile size
    int tile_size;
    
private:
    void renderTile(int x, int y, const Tile& tile);
    void renderAgent(const Agent& agent);
    void recalcTileSize();
    
    // Font management
    bool loadFonts();
    void cleanupFonts();
    TTF_Font* getFont(FontSize size);
    
    // UI rendering helpers
    void renderTransparentPanel(int x, int y, int w, int h, SDL_Color bg, uint8_t alpha);
    void renderProgressBar(int x, int y, int width, int height, float progress, SDL_Color fill_color, SDL_Color bg_color);
    
    // Color utilities
    SDL_Color getTileColor(const Tile& tile);
    SDL_Color getAgentColor(const Agent& agent);
};
