#pragma once

#include <string>
#include <vector>
#include <memory>
#include <thread>
#include <atomic>
#include <mutex>
#include <queue>
#include <functional>

// Forward declarations
class World;
class ECS;
struct Agent;

struct AIObservation {
    int tick_count;
    int agent_count;
    float avg_energy;
    float avg_age;
    float world_temperature;
    float world_nutrient_density;
    std::vector<float> agent_genomes;
    std::string current_phase;
};

struct AIAction {
    enum Type {
        ADJUST_TEMPERATURE,
        ADJUST_NUTRIENTS,
        MODIFY_AGENT_GENOME,
        CREATE_AGENT,
        REMOVE_AGENT,
        ADJUST_MUTATION_RATE,
        CHANGE_PHASE
    };
    
    Type type;
    float intensity;
    int target_x, target_y;
    std::vector<float> parameters;
    std::string description;
};

class AIController {
private:
    std::atomic<bool> running;
    std::thread ai_thread;
    std::mutex observation_mutex;
    std::queue<AIObservation> observation_queue;
    std::queue<AIAction> action_queue;
    
    // AI state
    std::string current_phase;
    int phase_progress;
    std::vector<float> phase_parameters;
    
    // Ollama communication
    std::string model_name;
    std::string ollama_url;
    
    // Callbacks for world interaction
    std::function<void(const AIAction&)> action_callback;
    
public:
    AIController();
    ~AIController();
    
    // Initialize AI system
    bool initialize(const std::string& model = "llama3.2:1b");
    
    // Start AI thread
    void start();
    void stop();
    
    // Observation and action interface
    void submitObservation(const AIObservation& obs);
    bool hasAction();
    AIAction getAction();
    
    // Phase management
    void setPhase(const std::string& phase);
    std::string getCurrentPhase() const;
    
    // Set world interaction callback
    void setActionCallback(std::function<void(const AIAction&)> callback);
    
private:
    // AI processing
    void aiLoop();
    AIAction processObservation(const AIObservation& obs);
    std::string generatePrompt(const AIObservation& obs);
    std::string callOllama(const std::string& prompt);
    AIAction parseAIResponse(const std::string& response);
    
    // Phase-specific logic
    AIAction processPhase1(const AIObservation& obs);
    AIAction processPhase2(const AIObservation& obs);
    AIAction processPhase3(const AIObservation& obs);
    AIAction processPhase4(const AIObservation& obs);
    AIAction processPhase5(const AIObservation& obs);
    AIAction processPhase6(const AIObservation& obs);
    AIAction processPhase7(const AIObservation& obs);
    AIAction processPhase8(const AIObservation& obs);
    AIAction processPhase9(const AIObservation& obs);
    AIAction processPhase10(const AIObservation& obs);
    
    // Utility functions
    std::string formatObservation(const AIObservation& obs);
    bool isValidAction(const AIAction& action);
    void logAI(const std::string& message);
};
