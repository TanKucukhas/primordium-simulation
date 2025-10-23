#pragma once

#include <SDL2/SDL_mixer.h>
#include <vector>
#include <memory>

class AudioSystem {
private:
    bool audio_initialized = false;
    std::vector<Mix_Chunk*> sound_effects;
    
    // Sound effect indices
    enum SoundEffect {
        SOUND_CLICK = 0,
        SOUND_REPRODUCTION = 1,
        SOUND_DEATH = 2,
        SOUND_MUTATION = 3,
        SOUND_SPEED_CHANGE = 4,
        SOUND_NUTRIENT_CONSUME = 5,
        SOUND_COUNT
    };
    
public:
    AudioSystem();
    ~AudioSystem();
    
    // Initialize audio system
    bool initialize();
    
    // Play sound effects
    void playClick();
    void playReproduction();
    void playDeath();
    void playMutation();
    void playSpeedChange();
    void playNutrientConsume();
    
    // Generate procedural sounds
    void generateClickSound();
    void generateReproductionSound();
    void generateDeathSound();
    void generateMutationSound();
    void generateSpeedChangeSound();
    void generateNutrientConsumeSound();
    
    // Cleanup
    void cleanup();
    
private:
    // Generate a simple tone
    Mix_Chunk* generateTone(int frequency, int duration, float volume = 0.5f);
    
    // Generate a click sound
    Mix_Chunk* generateClick();
    
    // Generate a beep sound
    Mix_Chunk* generateBeep(int frequency);
    
    // Generate a whoosh sound
    Mix_Chunk* generateWhoosh();
};
