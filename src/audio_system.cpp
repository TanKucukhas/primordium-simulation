#include "audio_system.h"
#include <iostream>
#include <cmath>

AudioSystem::AudioSystem() {
    sound_effects.resize(SOUND_COUNT, nullptr);
}

AudioSystem::~AudioSystem() {
    cleanup();
}

bool AudioSystem::initialize() {
    if (audio_initialized) return true;
    
    // Initialize SDL_mixer
    if (Mix_OpenAudio(22050, MIX_DEFAULT_FORMAT, 2, 1024) < 0) {
        std::cout << "[TIMESTAMP] Could not initialize audio: " << Mix_GetError() << std::endl;
        return false;
    }
    
    // Generate procedural sound effects
    generateClickSound();
    generateReproductionSound();
    generateDeathSound();
    generateMutationSound();
    generateSpeedChangeSound();
    generateNutrientConsumeSound();
    
    audio_initialized = true;
    std::cout << "[TIMESTAMP] Audio system initialized successfully" << std::endl;
    return true;
}

void AudioSystem::playClick() {
    if (sound_effects[SOUND_CLICK]) {
        Mix_PlayChannel(-1, sound_effects[SOUND_CLICK], 0);
    }
}

void AudioSystem::playReproduction() {
    if (sound_effects[SOUND_REPRODUCTION]) {
        Mix_PlayChannel(-1, sound_effects[SOUND_REPRODUCTION], 0);
    }
}

void AudioSystem::playDeath() {
    if (sound_effects[SOUND_DEATH]) {
        Mix_PlayChannel(-1, sound_effects[SOUND_DEATH], 0);
    }
}

void AudioSystem::playMutation() {
    if (sound_effects[SOUND_MUTATION]) {
        Mix_PlayChannel(-1, sound_effects[SOUND_MUTATION], 0);
    }
}

void AudioSystem::playSpeedChange() {
    if (sound_effects[SOUND_SPEED_CHANGE]) {
        Mix_PlayChannel(-1, sound_effects[SOUND_SPEED_CHANGE], 0);
    }
}

void AudioSystem::playNutrientConsume() {
    if (sound_effects[SOUND_NUTRIENT_CONSUME]) {
        Mix_PlayChannel(-1, sound_effects[SOUND_NUTRIENT_CONSUME], 0);
    }
}

void AudioSystem::generateClickSound() {
    sound_effects[SOUND_CLICK] = generateClick();
}

void AudioSystem::generateReproductionSound() {
    // Rising tone for reproduction
    sound_effects[SOUND_REPRODUCTION] = generateTone(440, 100, 0.3f);
}

void AudioSystem::generateDeathSound() {
    // Falling tone for death
    sound_effects[SOUND_DEATH] = generateTone(220, 200, 0.4f);
}

void AudioSystem::generateMutationSound() {
    // Quick chirp for mutation
    sound_effects[SOUND_MUTATION] = generateTone(880, 50, 0.2f);
}

void AudioSystem::generateSpeedChangeSound() {
    // Short beep for speed change
    sound_effects[SOUND_SPEED_CHANGE] = generateBeep(660);
}

void AudioSystem::generateNutrientConsumeSound() {
    // Soft pop for nutrient consumption
    sound_effects[SOUND_NUTRIENT_CONSUME] = generateTone(330, 30, 0.1f);
}

void AudioSystem::cleanup() {
    for (auto* chunk : sound_effects) {
        if (chunk) {
            Mix_FreeChunk(chunk);
        }
    }
    sound_effects.clear();
    
    if (audio_initialized) {
        Mix_CloseAudio();
        audio_initialized = false;
    }
}

Mix_Chunk* AudioSystem::generateTone(int frequency, int duration, float volume) {
    int sample_rate = 22050;
    int samples = (sample_rate * duration) / 1000;
    
    Uint8* buffer = new Uint8[samples * 2]; // 16-bit stereo
    
    for (int i = 0; i < samples; i++) {
        float time = static_cast<float>(i) / sample_rate;
        float amplitude = sin(2.0f * M_PI * frequency * time) * volume;
        
        // Convert to 16-bit signed
        Sint16 sample = static_cast<Sint16>(amplitude * 32767);
        
        // Stereo (left and right channels)
        buffer[i * 2] = sample & 0xFF;         // Low byte
        buffer[i * 2 + 1] = (sample >> 8) & 0xFF; // High byte
    }
    
    Mix_Chunk* chunk = new Mix_Chunk;
    chunk->allocated = 1;
    chunk->abuf = buffer;
    chunk->alen = samples * 2;
    chunk->volume = static_cast<Uint8>(volume * 128);
    
    return chunk;
}

Mix_Chunk* AudioSystem::generateClick() {
    int sample_rate = 22050;
    int samples = (sample_rate * 50) / 1000; // 50ms click
    
    Uint8* buffer = new Uint8[samples * 2];
    
    for (int i = 0; i < samples; i++) {
        float time = static_cast<float>(i) / sample_rate;
        float amplitude = exp(-time * 20.0f) * sin(2.0f * M_PI * 800 * time) * 0.3f;
        
        Sint16 sample = static_cast<Sint16>(amplitude * 32767);
        buffer[i * 2] = sample & 0xFF;
        buffer[i * 2 + 1] = (sample >> 8) & 0xFF;
    }
    
    Mix_Chunk* chunk = new Mix_Chunk;
    chunk->allocated = 1;
    chunk->abuf = buffer;
    chunk->alen = samples * 2;
    chunk->volume = 64;
    
    return chunk;
}

Mix_Chunk* AudioSystem::generateBeep(int frequency) {
    return generateTone(frequency, 100, 0.4f);
}

Mix_Chunk* AudioSystem::generateWhoosh() {
    int sample_rate = 22050;
    int samples = (sample_rate * 200) / 1000; // 200ms whoosh
    
    Uint8* buffer = new Uint8[samples * 2];
    
    for (int i = 0; i < samples; i++) {
        float time = static_cast<float>(i) / sample_rate;
        float frequency = 200 + (800 * time); // Rising frequency
        float amplitude = (1.0f - time) * 0.2f; // Fading amplitude
        float wave = sin(2.0f * M_PI * frequency * time) * amplitude;
        
        Sint16 sample = static_cast<Sint16>(wave * 32767);
        buffer[i * 2] = sample & 0xFF;
        buffer[i * 2 + 1] = (sample >> 8) & 0xFF;
    }
    
    Mix_Chunk* chunk = new Mix_Chunk;
    chunk->allocated = 1;
    chunk->abuf = buffer;
    chunk->alen = samples * 2;
    chunk->volume = 64;
    
    return chunk;
}
