#pragma once

#include <SDL2/SDL.h>

// Natural Ecosystem Theme Colors
namespace UITheme {
    // Background colors - Natural earth tones
    const SDL_Color BACKGROUND_DEEP_EARTH = {20, 30, 15, 255};      // #141E0F - Deep forest green
    const SDL_Color HUD_BACKGROUND = {40, 50, 35, 217};              // #283223 @ 85% opacity - Forest green
    
    // Text colors - Natural and readable
    const SDL_Color PRIMARY_TEXT = {200, 220, 180, 255};           // #C8DCB4 - Soft green
    const SDL_Color SECONDARY_TEXT = {150, 180, 140, 255};         // #96B48C - Muted green
    const SDL_Color ACCENT_TEXT = {100, 160, 120, 255};            // #64A078 - Forest green
    
    // Status colors - Natural indicators
    const SDL_Color WARNING = {220, 180, 80, 255};                // #DCB450 - Golden yellow
    const SDL_Color SUCCESS = {80, 160, 100, 255};                // #50A064 - Healthy green
    const SDL_Color BORDER = {120, 140, 100, 255};                // #788C64 - Moss green
    
    // Agent energy colors - Life energy representation
    const SDL_Color AGENT_HIGH_ENERGY = {120, 200, 120, 255};      // #78C878 - Vibrant green
    const SDL_Color AGENT_MEDIUM_ENERGY = {180, 160, 100, 255};   // #B4A064 - Olive green
    const SDL_Color AGENT_LOW_ENERGY = {200, 120, 80, 255};       // #C87850 - Rust orange
    
    // Pond environment colors - The First Pond
    const SDL_Color POND_DEEP = {15, 35, 45, 255};               // #0F232D - Deep pond water
    const SDL_Color POND_MEDIUM = {25, 55, 65, 255};             // #193741 - Medium pond water
    const SDL_Color POND_SURFACE = {35, 75, 85, 255};           // #234B55 - Surface pond water
    const SDL_Color SEDIMENT = {45, 35, 25, 255};               // #2D2319 - Sediment particles
    const SDL_Color LIGHT_BEAM = {80, 120, 100, 255};          // #507864 - Light filtering through water
    const SDL_Color NUTRIENT_CLOUD = {60, 100, 80, 255};        // #3C6450 - Nutrient clouds
    const SDL_Color BUBBLE = {120, 160, 180, 255};             // #78A0B4 - Rising bubbles
    
    // Organism pixel cluster colors
    const SDL_Color ORGANISM_PHOTO = {80, 160, 100, 255};        // #50A064 - Photosynthetic (green)
    const SDL_Color ORGANISM_PRED = {160, 80, 80, 255};         // #A05050 - Predatory (red)
    const SDL_Color ORGANISM_CHEMO = {80, 120, 160, 255};       // #5078A0 - Chemosynthetic (blue)
    const SDL_Color ORGANISM_SOFT = {120, 180, 140, 255};       // #78B48C - Soft membrane (cyan)
    const SDL_Color ORGANISM_TOUGH = {180, 120, 180, 255};      // #B478B4 - Tough membrane (magenta)
    const SDL_Color ORGANISM_TRAIL = {100, 140, 120, 255};      // #648C78 - Chemical trail
    const SDL_Color ORGANISM_WASTE = {140, 100, 80, 255};      // #8C6450 - Waste particles
    
    // Phase colors
    const SDL_Color PHASE_FORMATION = {100, 160, 200, 255};       // #64A0C8 - Formation blue
    const SDL_Color PHASE_CONTROL = {160, 200, 100, 255};        // #A0C864 - Control green
}

// Font size enumeration
enum class FontSize {
    TITLE = 18,     // Main headers
    NORMAL = 14,    // Regular text
    SMALL = 12,     // Secondary info
    TINY = 10       // Fine details
};

// UI Layout constants
namespace UILayout {
    const int HUD_MARGIN = 20;
    const int HUD_WIDTH = 240;
    const int HUD_BORDER_WIDTH = 2;
    const int HUD_PADDING = 12;
    const int LINE_HEIGHT = 20;
    const int TITLE_HEIGHT = 24;
}
