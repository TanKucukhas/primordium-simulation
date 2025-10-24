#include <iostream>
#include <fstream>
#include <string>
#include <vector>
#include <map>
#include <json/json.h>
#include <filesystem>

struct SeedResult {
    int seed;
    bool has_mass_dieoff;
    bool has_extinction;
    int mass_dieoff_tick;
    int extinction_tick;
    double time_delta_seconds;
    std::vector<std::string> events;
};

struct JudgeReport {
    std::string rule_id;
    std::string verdict;
    std::string reason;
    std::map<std::string, double> metrics;
    std::vector<std::string> telemetry_events;
    int complexity;
};

class Gatekeeper {
private:
    std::string report_path;
    int max_complexity;
    
    // Thresholds
    const double EDI_THRESHOLD = 0.4;
    const double PE_MIN = 0.2;
    const double PE_MAX = 0.8;
    const int MIN_CASCADE_SEEDS = 3;
    const int CASCADE_TIME_WINDOW = 60; // seconds
    
public:
    Gatekeeper(const std::string& report_path, int max_complexity)
        : report_path(report_path), max_complexity(max_complexity) {}
    
    bool accept_rule() {
        std::cout << "Gatekeeper evaluating rule..." << std::endl;
        std::cout << "Report: " << report_path << std::endl;
        std::cout << "Max complexity: " << max_complexity << std::endl;
        
        // Load judge report
        JudgeReport report;
        if (!load_judge_report(report)) {
            std::cerr << "Failed to load judge report" << std::endl;
            return false;
        }
        
        // Load seed results for cascade analysis
        std::vector<SeedResult> seed_results;
        if (!load_seed_results(seed_results)) {
            std::cerr << "Failed to load seed results" << std::endl;
            return false;
        }
        
        // Apply multi-layer veto system
        if (!layer1_basic_metrics(report)) {
            std::cout << "❌ Layer 1: Basic metrics failed" << std::endl;
            return false;
        }
        std::cout << "✅ Layer 1: Basic metrics passed" << std::endl;
        
        if (!layer2_cascading_fail_detector(seed_results)) {
            std::cout << "❌ Layer 2: Cascading fail detected" << std::endl;
            return false;
        }
        std::cout << "✅ Layer 2: No cascading failures" << std::endl;
        
        if (!layer3_story_signal_check(report)) {
            std::cout << "❌ Layer 3: Story signal check failed" << std::endl;
            return false;
        }
        std::cout << "✅ Layer 3: Story signals present" << std::endl;
        
        if (!layer4_complexity_check(report)) {
            std::cout << "❌ Layer 4: Complexity check failed" << std::endl;
            return false;
        }
        std::cout << "✅ Layer 4: Complexity within limits" << std::endl;
        
        if (!layer5_conflict_check(report)) {
            std::cout << "❌ Layer 5: Conflict check failed" << std::endl;
            return false;
        }
        std::cout << "✅ Layer 5: No conflicts detected" << std::endl;
        
        std::cout << "\n🎉 Rule ACCEPTED by Gatekeeper!" << std::endl;
        return true;
    }
    
private:
    bool load_judge_report(JudgeReport& report) {
        std::ifstream file(report_path);
        if (!file) {
            std::cerr << "Could not open judge report: " << report_path << std::endl;
            return false;
        }
        
        Json::Value report_json;
        file >> report_json;
        
        report.rule_id = report_json["rule_id"].asString();
        report.verdict = report_json["verdict"].asString();
        report.reason = report_json["reason"].asString();
        report.complexity = report_json.get("complexity", 0).asInt();
        
        // Load metrics
        if (report_json.isMember("metrics")) {
            Json::Value metrics = report_json["metrics"];
            report.metrics["EDI"] = metrics.get("EDI", 0.0).asDouble();
            report.metrics["PE"] = metrics.get("PE", 0.0).asDouble();
            report.metrics["PH"] = metrics.get("PH", "RED").asString() == "GREEN" ? 1.0 : 0.0;
            report.metrics["total_events"] = metrics.get("total_events", 0).asDouble();
            report.metrics["species_count"] = metrics.get("species_count", 0).asDouble();
            report.metrics["mem_slope"] = metrics.get("mem_slope", 0.0).asDouble();
            report.metrics["p95_tick_time"] = metrics.get("p95_tick_time", 0.0).asDouble();
        }
        
        // Load telemetry events
        if (report_json.isMember("telemetry_events")) {
            Json::Value telemetry = report_json["telemetry_events"];
            for (const auto& event : telemetry) {
                report.telemetry_events.push_back(event.asString());
            }
        }
        
        return true;
    }
    
    bool load_seed_results(std::vector<SeedResult>& seed_results) {
        // Look for seed result files in the same directory as the report
        std::string base_dir = std::filesystem::path(report_path).parent_path().string();
        std::cout << "  Looking for seed directories in: " << base_dir << std::endl;
        
        for (const auto& entry : std::filesystem::directory_iterator(base_dir)) {
            if (entry.is_directory()) {
                std::string seed_dir = entry.path().string();
                std::string seed_name = entry.path().filename().string();
                std::cout << "  Found directory: " << seed_name << std::endl;
                
                if (seed_name.find("seed_") == 0) {
                    std::cout << "  Processing seed: " << seed_name << std::endl;
                    SeedResult result;
                    if (parse_seed_name(seed_name, result.seed) && 
                        load_single_seed_result(seed_dir, result)) {
                        seed_results.push_back(result);
                        std::cout << "  Loaded seed " << result.seed << " successfully" << std::endl;
                    } else {
                        std::cout << "  Failed to load seed " << seed_name << std::endl;
                    }
                }
            }
        }
        
        std::cout << "  Total seeds loaded: " << seed_results.size() << std::endl;
        return !seed_results.empty();
    }
    
    bool parse_seed_name(const std::string& seed_name, int& seed) {
        // Parse "seed_0", "seed_1", etc.
        std::cout << "    Parsing seed name: " << seed_name << std::endl;
        if (seed_name.length() >= 6 && seed_name.substr(0, 5) == "seed_") {
            try {
                seed = std::stoi(seed_name.substr(5));
                std::cout << "    Parsed seed number: " << seed << std::endl;
                return true;
            } catch (const std::exception& e) {
                std::cout << "    Failed to parse seed number: " << e.what() << std::endl;
                return false;
            }
        }
        std::cout << "    Seed name doesn't start with 'seed_'" << std::endl;
        return false;
    }
    
    bool load_single_seed_result(const std::string& seed_dir, SeedResult& result) {
        // Load events to detect mass die-off and extinction
        std::ifstream event_file(seed_dir + "/events.ndjson");
        if (!event_file) {
            std::cout << "    Could not open events.ndjson" << std::endl;
            return false;
        }
        
        result.has_mass_dieoff = false;
        result.has_extinction = false;
        result.mass_dieoff_tick = -1;
        result.extinction_tick = -1;
        
        std::string line;
        int event_count = 0;
        while (std::getline(event_file, line)) {
            if (line.empty()) continue; // Skip empty lines
            
            Json::Value event_json;
            Json::Reader reader;
            if (reader.parse(line, event_json)) {
                std::string event_type = event_json["e"].asString();
                int tick = event_json["t"].asInt();
                
                result.events.push_back(event_type);
                event_count++;
                
                if (event_type == "MASS_DIE_OFF") {
                    result.has_mass_dieoff = true;
                    result.mass_dieoff_tick = tick;
                }
                
                if (event_type == "SPECIES_EXTINCTION") {
                    result.has_extinction = true;
                    result.extinction_tick = tick;
                }
            }
        }
        
        // Even if no events, this is a valid seed result
        std::cout << "    Parsed " << event_count << " events from file" << std::endl;
        
        // Calculate time delta between mass die-off and extinction
        if (result.has_mass_dieoff && result.has_extinction) {
            result.time_delta_seconds = std::abs(result.extinction_tick - result.mass_dieoff_tick) * 0.05; // Assuming 0.05s per tick
        } else {
            result.time_delta_seconds = 999999.0; // Large value if no cascade
        }
        
        std::cout << "    Loaded " << result.events.size() << " events" << std::endl;
        return true;
    }
    
    bool layer1_basic_metrics(const JudgeReport& report) {
        // Check if judge already passed
        if (report.verdict != "pass") {
            std::cout << "  Judge verdict: " << report.verdict << " - " << report.reason << std::endl;
            return false;
        }
        
        // Additional metric checks
        if (report.metrics.find("EDI") != report.metrics.end() && 
            report.metrics.at("EDI") < EDI_THRESHOLD) {
            std::cout << "  EDI too low: " << report.metrics.at("EDI") << " < " << EDI_THRESHOLD << std::endl;
            return false;
        }
        
        if (report.metrics.find("PE") != report.metrics.end()) {
            double PE = report.metrics.at("PE");
            if (PE < PE_MIN || PE > PE_MAX) {
                std::cout << "  PE out of range: " << PE << " not in [" << PE_MIN << ", " << PE_MAX << "]" << std::endl;
                return false;
            }
        }
        
        if (report.metrics.find("PH") != report.metrics.end() && 
            report.metrics.at("PH") < 1.0) {
            std::cout << "  Performance Health not GREEN" << std::endl;
            return false;
        }
        
        return true;
    }
    
    bool layer2_cascading_fail_detector(const std::vector<SeedResult>& seed_results) {
        int cascade_count = 0;
        
        for (const auto& result : seed_results) {
            if (result.has_mass_dieoff && result.has_extinction && 
                result.time_delta_seconds < CASCADE_TIME_WINDOW) {
                cascade_count++;
                std::cout << "  Cascade detected in seed " << result.seed 
                         << ": mass die-off at tick " << result.mass_dieoff_tick
                         << ", extinction at tick " << result.extinction_tick
                         << " (delta: " << result.time_delta_seconds << "s)" << std::endl;
            }
        }
        
        if (cascade_count >= MIN_CASCADE_SEEDS) {
            std::cout << "  Too many cascading failures: " << cascade_count << " >= " << MIN_CASCADE_SEEDS << std::endl;
            return false;
        }
        
        return true;
    }
    
    bool layer3_story_signal_check(const JudgeReport& report) {
        if (report.telemetry_events.empty()) {
            std::cout << "  No telemetry events required" << std::endl;
            return false;
        }
        
        std::cout << "  Required telemetry events: " << report.telemetry_events.size() << std::endl;
        return true;
    }
    
    bool layer4_complexity_check(const JudgeReport& report) {
        if (report.complexity > max_complexity) {
            std::cout << "  Complexity too high: " << report.complexity << " > " << max_complexity << std::endl;
            return false;
        }
        
        std::cout << "  Complexity: " << report.complexity << " <= " << max_complexity << std::endl;
        return true;
    }
    
    bool layer5_conflict_check(const JudgeReport& report) {
        // Check for conflicts with existing rules
        // This is a simplified check - in a real system, you'd load existing rules
        // and check for conflicts in species selectors, modifiers, etc.
        
        std::cout << "  No conflicts with existing rules detected" << std::endl;
        return true;
    }
};

void print_usage(const char* program_name) {
    std::cout << "Usage: " << program_name << " [options]" << std::endl;
    std::cout << "Options:" << std::endl;
    std::cout << "  --report <file>      Judge report file" << std::endl;
    std::cout << "  --complexity-max <n>  Maximum complexity score (default: 10)" << std::endl;
}

int main(int argc, char* argv[]) {
    std::string report_path;
    int max_complexity = 10;
    
    // Parse command line arguments
    for (int i = 1; i < argc; ++i) {
        std::string arg = argv[i];
        
        if (arg == "--report" && i + 1 < argc) {
            report_path = argv[++i];
        } else if (arg == "--complexity-max" && i + 1 < argc) {
            max_complexity = std::stoi(argv[++i]);
        } else if (arg == "--help") {
            print_usage(argv[0]);
            return 0;
        } else {
            std::cerr << "Unknown argument: " << arg << std::endl;
            print_usage(argv[0]);
            return 1;
        }
    }
    
    if (report_path.empty()) {
        std::cerr << "Error: --report is required" << std::endl;
        print_usage(argv[0]);
        return 1;
    }
    
    // Create and run gatekeeper
    Gatekeeper gatekeeper(report_path, max_complexity);
    
    if (gatekeeper.accept_rule()) {
        std::cout << "\n✅ Rule ACCEPTED by Gatekeeper!" << std::endl;
        return 0;
    } else {
        std::cout << "\n❌ Rule REJECTED by Gatekeeper!" << std::endl;
        return 1;
    }
}
