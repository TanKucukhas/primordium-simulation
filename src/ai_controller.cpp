#include "ai_controller.h"
#include <iostream>
#include <sstream>
#include <fstream>
#include <curl/curl.h>
#include <nlohmann/json.hpp>
#include <chrono>
#include <random>

AIController::AIController() 
    : running(false), model_name("llama3.2:1b"), ollama_url("http://localhost:11434/api/generate") {
}

AIController::~AIController() {
    stop();
}

bool AIController::initialize(const std::string& model) {
    model_name = model;
    current_phase = "phase1_elements";
    phase_progress = 0;
    
    // Initialize curl
    curl_global_init(CURL_GLOBAL_DEFAULT);
    
    logAI("AI Controller initialized with model: " + model_name);
    return true;
}

void AIController::start() {
    if (running) return;
    
    running = true;
    ai_thread = std::thread(&AIController::aiLoop, this);
    logAI("AI Controller started");
}

void AIController::stop() {
    if (!running) return;
    
    running = false;
    if (ai_thread.joinable()) {
        ai_thread.join();
    }
    logAI("AI Controller stopped");
}

void AIController::submitObservation(const AIObservation& obs) {
    std::lock_guard<std::mutex> lock(observation_mutex);
    observation_queue.push(obs);
}

bool AIController::hasAction() {
    std::lock_guard<std::mutex> lock(observation_mutex);
    return !action_queue.empty();
}

AIAction AIController::getAction() {
    std::lock_guard<std::mutex> lock(observation_mutex);
    if (action_queue.empty()) {
        return AIAction{AIAction::ADJUST_TEMPERATURE, 0.0f, 0, 0, {}, "No action"};
    }
    
    AIAction action = action_queue.front();
    action_queue.pop();
    return action;
}

void AIController::setPhase(const std::string& phase) {
    current_phase = phase;
    phase_progress = 0;
    logAI("Phase changed to: " + phase);
}

std::string AIController::getCurrentPhase() const {
    return current_phase;
}

void AIController::setActionCallback(std::function<void(const AIAction&)> callback) {
    action_callback = callback;
}

void AIController::aiLoop() {
    while (running) {
        std::this_thread::sleep_for(std::chrono::milliseconds(100));
        
        AIObservation obs;
        bool has_obs = false;
        
        {
            std::lock_guard<std::mutex> lock(observation_mutex);
            if (!observation_queue.empty()) {
                obs = observation_queue.front();
                observation_queue.pop();
                has_obs = true;
            }
        }
        
        if (has_obs) {
            AIAction action = processObservation(obs);
            if (isValidAction(action)) {
                {
                    std::lock_guard<std::mutex> lock(observation_mutex);
                    action_queue.push(action);
                }
                
                if (action_callback) {
                    action_callback(action);
                }
            }
        }
    }
}

AIAction AIController::processObservation(const AIObservation& obs) {
    // Phase-specific processing
    if (current_phase == "phase1_elements") {
        return processPhase1(obs);
    } else if (current_phase == "phase2_chemical") {
        return processPhase2(obs);
    } else if (current_phase == "phase3_molecules") {
        return processPhase3(obs);
    } else if (current_phase == "phase4_replication") {
        return processPhase4(obs);
    } else if (current_phase == "phase5_protocell") {
        return processPhase5(obs);
    } else if (current_phase == "phase6_evolution") {
        return processPhase6(obs);
    } else if (current_phase == "phase7_metabolism") {
        return processPhase7(obs);
    } else if (current_phase == "phase8_photosynthesis") {
        return processPhase8(obs);
    } else if (current_phase == "phase9_oxygen") {
        return processPhase9(obs);
    } else if (current_phase == "phase10_multicellular") {
        return processPhase10(obs);
    }
    
    // Default action
    return AIAction{AIAction::ADJUST_TEMPERATURE, 0.0f, 0, 0, {}, "No action"};
}

std::string AIController::generatePrompt(const AIObservation& obs) {
    std::stringstream prompt;
    
    prompt << "You are an AI controlling the evolution of life in a digital simulation.\n";
    prompt << "Current phase: " << current_phase << "\n";
    prompt << "Observation: " << formatObservation(obs) << "\n\n";
    
    prompt << "Based on the current state, suggest ONE action to optimize the evolution.\n";
    prompt << "Respond with JSON format: {\"action\": \"ACTION_TYPE\", \"intensity\": 0.5, \"x\": 0, \"y\": 0, \"description\": \"reason\"}\n";
    prompt << "Available actions: ADJUST_TEMPERATURE, ADJUST_NUTRIENTS, MODIFY_AGENT_GENOME, CREATE_AGENT, REMOVE_AGENT, ADJUST_MUTATION_RATE, CHANGE_PHASE\n";
    
    return prompt.str();
}

std::string AIController::callOllama(const std::string& prompt) {
    CURL* curl;
    CURLcode res;
    std::string response;
    
    curl = curl_easy_init();
    if (!curl) return "";
    
    // Prepare JSON payload
    nlohmann::json json;
    json["model"] = model_name;
    json["prompt"] = prompt;
    json["stream"] = false;
    
    std::string json_str = json.dump();
    
    // Set up curl
    curl_easy_setopt(curl, CURLOPT_URL, ollama_url.c_str());
    curl_easy_setopt(curl, CURLOPT_POSTFIELDS, json_str.c_str());
    curl_easy_setopt(curl, CURLOPT_POSTFIELDSIZE, json_str.length());
    curl_easy_setopt(curl, CURLOPT_WRITEFUNCTION, [](void* contents, size_t size, size_t nmemb, std::string* s) {
        size_t newLength = size * nmemb;
        s->append((char*)contents, newLength);
        return newLength;
    });
    curl_easy_setopt(curl, CURLOPT_WRITEDATA, &response);
    
    // Add headers
    struct curl_slist* headers = nullptr;
    headers = curl_slist_append(headers, "Content-Type: application/json");
    curl_easy_setopt(curl, CURLOPT_HTTPHEADER, headers);
    
    // Perform request
    res = curl_easy_perform(curl);
    
    curl_slist_free_all(headers);
    curl_easy_cleanup(curl);
    
    if (res != CURLE_OK) {
        logAI("Curl error: " + std::string(curl_easy_strerror(res)));
        return "";
    }
    
    return response;
}

AIAction AIController::parseAIResponse(const std::string& response) {
    AIAction action;
    action.type = AIAction::ADJUST_TEMPERATURE;
    action.intensity = 0.0f;
    action.target_x = 0;
    action.target_y = 0;
    action.description = "No action";
    
    try {
        nlohmann::json json = nlohmann::json::parse(response);
        
        if (json.contains("response")) {
            std::string ai_response = json["response"];
            
            // Try to parse JSON from AI response
            nlohmann::json action_json = nlohmann::json::parse(ai_response);
            
            std::string action_type = action_json.value("action", "ADJUST_TEMPERATURE");
            
            if (action_type == "ADJUST_TEMPERATURE") action.type = AIAction::ADJUST_TEMPERATURE;
            else if (action_type == "ADJUST_NUTRIENTS") action.type = AIAction::ADJUST_NUTRIENTS;
            else if (action_type == "MODIFY_AGENT_GENOME") action.type = AIAction::MODIFY_AGENT_GENOME;
            else if (action_type == "CREATE_AGENT") action.type = AIAction::CREATE_AGENT;
            else if (action_type == "REMOVE_AGENT") action.type = AIAction::REMOVE_AGENT;
            else if (action_type == "ADJUST_MUTATION_RATE") action.type = AIAction::ADJUST_MUTATION_RATE;
            else if (action_type == "CHANGE_PHASE") action.type = AIAction::CHANGE_PHASE;
            
            action.intensity = action_json.value("intensity", 0.5f);
            action.target_x = action_json.value("x", 0);
            action.target_y = action_json.value("y", 0);
            action.description = action_json.value("description", "AI action");
        }
    } catch (const std::exception& e) {
        logAI("Error parsing AI response: " + std::string(e.what()));
    }
    
    return action;
}

// Phase-specific processing
AIAction AIController::processPhase1(const AIObservation& obs) {
    // Elementlerin Dansı - Sıcaklık ve basınç kontrolü
    if (obs.world_temperature < 20.0f) {
        return AIAction{AIAction::ADJUST_TEMPERATURE, 0.3f, 0, 0, {}, "Increasing temperature for liquid water"};
    } else if (obs.world_temperature > 80.0f) {
        return AIAction{AIAction::ADJUST_TEMPERATURE, -0.2f, 0, 0, {}, "Cooling down to prevent evaporation"};
    }
    
    if (obs.world_nutrient_density < 0.1f) {
        return AIAction{AIAction::ADJUST_NUTRIENTS, 0.5f, obs.agent_count % 128, obs.agent_count % 128, {}, "Adding nutrients for chemical reactions"};
    }
    
    return AIAction{AIAction::ADJUST_TEMPERATURE, 0.1f, 0, 0, {}, "Maintaining temperature balance"};
}

AIAction AIController::processPhase2(const AIObservation& obs) {
    // Kimyasal Çorba - pH ve enerji kontrolü
    if (obs.agent_count < 5) {
        return AIAction{AIAction::CREATE_AGENT, 1.0f, 64, 64, {}, "Creating initial organic molecules"};
    }
    
    if (obs.avg_energy < 0.3f) {
        return AIAction{AIAction::ADJUST_NUTRIENTS, 0.4f, 64, 64, {}, "Adding energy sources for reactions"};
    }
    
    return AIAction{AIAction::ADJUST_NUTRIENTS, 0.2f, 0, 0, {}, "Maintaining chemical balance"};
}

AIAction AIController::processPhase3(const AIObservation& obs) {
    // Molekül Birleşimleri - Reaksiyon verimi
    if (obs.agent_count > 20 && obs.avg_energy > 0.5f) {
        return AIAction{AIAction::CHANGE_PHASE, 1.0f, 0, 0, {}, "Moving to replication phase"};
    }
    
    if (obs.avg_energy < 0.4f) {
        return AIAction{AIAction::ADJUST_NUTRIENTS, 0.3f, 64, 64, {}, "Increasing energy for polymerization"};
    }
    
    return AIAction{AIAction::ADJUST_TEMPERATURE, 0.1f, 0, 0, {}, "Optimizing reaction conditions"};
}

AIAction AIController::processPhase4(const AIObservation& obs) {
    // İlk Kendini Kopyalayan Molekül
    if (obs.agent_count > 50) {
        return AIAction{AIAction::CHANGE_PHASE, 1.0f, 0, 0, {}, "Moving to protocell phase"};
    }
    
    if (obs.avg_energy < 0.6f) {
        return AIAction{AIAction::ADJUST_NUTRIENTS, 0.5f, 64, 64, {}, "Providing energy for replication"};
    }
    
    return AIAction{AIAction::MODIFY_AGENT_GENOME, 0.1f, 0, 0, {}, "Optimizing replication efficiency"};
}

AIAction AIController::processPhase5(const AIObservation& obs) {
    // Proto-Hücre Doğumu
    if (obs.agent_count > 100) {
        return AIAction{AIAction::CHANGE_PHASE, 1.0f, 0, 0, {}, "Moving to evolution phase"};
    }
    
    if (obs.avg_energy < 0.4f) {
        return AIAction{AIAction::ADJUST_NUTRIENTS, 0.4f, 64, 64, {}, "Supporting protocell development"};
    }
    
    return AIAction{AIAction::MODIFY_AGENT_GENOME, 0.05f, 0, 0, {}, "Stabilizing protocell membranes"};
}

AIAction AIController::processPhase6(const AIObservation& obs) {
    // Evrim Döngüsü
    if (obs.agent_count > 200 && obs.avg_energy > 0.7f) {
        return AIAction{AIAction::CHANGE_PHASE, 1.0f, 0, 0, {}, "Moving to metabolism phase"};
    }
    
    if (obs.avg_energy < 0.5f) {
        return AIAction{AIAction::ADJUST_NUTRIENTS, 0.3f, 64, 64, {}, "Supporting evolutionary pressure"};
    }
    
    return AIAction{AIAction::ADJUST_MUTATION_RATE, 0.1f, 0, 0, {}, "Optimizing mutation rate"};
}

AIAction AIController::processPhase7(const AIObservation& obs) {
    // Metabolik Devrim
    if (obs.agent_count > 300) {
        return AIAction{AIAction::CHANGE_PHASE, 1.0f, 0, 0, {}, "Moving to photosynthesis phase"};
    }
    
    if (obs.avg_energy < 0.6f) {
        return AIAction{AIAction::ADJUST_NUTRIENTS, 0.4f, 64, 64, {}, "Supporting metabolic evolution"};
    }
    
    return AIAction{AIAction::MODIFY_AGENT_GENOME, 0.08f, 0, 0, {}, "Developing metabolic pathways"};
}

AIAction AIController::processPhase8(const AIObservation& obs) {
    // Fotosentezin Doğuşu
    if (obs.agent_count > 400) {
        return AIAction{AIAction::CHANGE_PHASE, 1.0f, 0, 0, {}, "Moving to oxygen crisis phase"};
    }
    
    if (obs.avg_energy < 0.7f) {
        return AIAction{AIAction::ADJUST_NUTRIENTS, 0.3f, 64, 64, {}, "Supporting photosynthesis development"};
    }
    
    return AIAction{AIAction::MODIFY_AGENT_GENOME, 0.06f, 0, 0, {}, "Developing photosynthetic pigments"};
}

AIAction AIController::processPhase9(const AIObservation& obs) {
    // Oksijen Krizi
    if (obs.agent_count > 500) {
        return AIAction{AIAction::CHANGE_PHASE, 1.0f, 0, 0, {}, "Moving to multicellular phase"};
    }
    
    if (obs.avg_energy < 0.8f) {
        return AIAction{AIAction::ADJUST_NUTRIENTS, 0.2f, 64, 64, {}, "Supporting oxygen adaptation"};
    }
    
    return AIAction{AIAction::MODIFY_AGENT_GENOME, 0.04f, 0, 0, {}, "Developing oxygen tolerance"};
}

AIAction AIController::processPhase10(const AIObservation& obs) {
    // Çok Hücreli Hayat
    if (obs.agent_count > 600) {
        return AIAction{AIAction::ADJUST_MUTATION_RATE, -0.1f, 0, 0, {}, "Stabilizing multicellular life"};
    }
    
    if (obs.avg_energy < 0.9f) {
        return AIAction{AIAction::ADJUST_NUTRIENTS, 0.1f, 64, 64, {}, "Supporting multicellular cooperation"};
    }
    
    return AIAction{AIAction::MODIFY_AGENT_GENOME, 0.02f, 0, 0, {}, "Developing cellular cooperation"};
}

std::string AIController::formatObservation(const AIObservation& obs) {
    std::stringstream ss;
    ss << "Tick: " << obs.tick_count << ", Agents: " << obs.agent_count;
    ss << ", Avg Energy: " << obs.avg_energy << ", Avg Age: " << obs.avg_age;
    ss << ", Temperature: " << obs.world_temperature;
    ss << ", Nutrients: " << obs.world_nutrient_density;
    return ss.str();
}

bool AIController::isValidAction(const AIAction& action) {
    return action.intensity >= -1.0f && action.intensity <= 1.0f;
}

void AIController::logAI(const std::string& message) {
    auto now = std::chrono::system_clock::now();
    auto time_t = std::chrono::system_clock::to_time_t(now);
    auto ms = std::chrono::duration_cast<std::chrono::milliseconds>(now.time_since_epoch()) % 1000;
    
    std::cout << "[AI " << std::put_time(std::localtime(&time_t), "%H:%M:%S");
    std::cout << "." << std::setfill('0') << std::setw(3) << ms.count() << "] " << message << std::endl;
}
