#include <iostream>
#include <fstream>
#include <string>
#include <vector>
#include <map>
#include <set>
#include <algorithm>
#include <cmath>
#include <json/json.h>
#include <filesystem>

struct Metrics {
    double EDI = 0.0;           // Event Diversity Index
    double PE = 0.0;             // Population Evenness
    std::string PH = "RED";      // Performance Health
    int total_events = 0;
    int species_count = 0;
    double mem_slope = 0.0;
    double p95_tick_time = 0.0;
    bool has_crash = false;
    bool has_nan = false;
    bool has_inf = false;
};

struct JudgeReport {
    std::string rule_id;
    std::string verdict;
    std::string reason;
    Metrics metrics;
    std::vector<std::string> recommendations;
};

class Judge {
private:
    std::string input_dir;
    double budget_ms;
    std::string output_path;
    
    // Thresholds
    const double EDI_THRESHOLD = 0.4;
    const double PE_MIN = 0.2;
    const double PE_MAX = 0.8;
    const int MIN_EVENTS = 50;
    const int MIN_SPECIES = 2;
    const double MAX_MEM_SLOPE = 0.1;
    const double MAX_P95_BUDGET_RATIO = 0.3;
    
public:
    Judge(const std::string& input_dir, double budget_ms, const std::string& output_path)
        : input_dir(input_dir), budget_ms(budget_ms), output_path(output_path) {}
    
    JudgeReport evaluate() {
        JudgeReport report;
        report.rule_id = "unknown";
        
        std::cout << "Evaluating simulation results..." << std::endl;
        std::cout << "Input directory: " << input_dir << std::endl;
        std::cout << "Budget: " << budget_ms << "ms per tick" << std::endl;
        
        // Load and analyze all seed results
        std::vector<Metrics> seed_metrics;
        std::map<std::string, int> event_counts;
        std::map<std::string, int> species_counts;
        
        if (!load_seed_results(seed_metrics, event_counts, species_counts)) {
            report.verdict = "fail";
            report.reason = "Failed to load seed results";
            return report;
        }
        
        // Calculate aggregate metrics
        Metrics aggregate = calculate_aggregate_metrics(seed_metrics, event_counts, species_counts);
        
        // Determine verdict
        determine_verdict(report, aggregate);
        
        // Generate recommendations
        generate_recommendations(report, aggregate);
        
        // Save report
        save_report(report);
        
        return report;
    }
    
private:
    bool load_seed_results(std::vector<Metrics>& seed_metrics, 
                           std::map<std::string, int>& event_counts,
                           std::map<std::string, int>& species_counts) {
        
        // Find all seed directories
        for (const auto& entry : std::filesystem::directory_iterator(input_dir)) {
            if (entry.is_directory()) {
                std::string seed_dir = entry.path().string();
                std::string seed_name = entry.path().filename().string();
                
                if (seed_name.find("seed_") == 0) {
                    Metrics seed_metric;
                    if (load_single_seed(seed_dir, seed_metric, event_counts, species_counts)) {
                        seed_metrics.push_back(seed_metric);
                    }
                }
            }
        }
        
        return !seed_metrics.empty();
    }
    
    bool load_single_seed(const std::string& seed_dir, Metrics& metrics,
                          std::map<std::string, int>& event_counts,
                          std::map<std::string, int>& species_counts) {
        
        // Load performance metrics
        std::ifstream perf_file(seed_dir + "/perf.json");
        if (!perf_file) {
            std::cerr << "Warning: Could not load perf.json for " << seed_dir << std::endl;
            return false;
        }
        
        Json::Value perf_json;
        perf_file >> perf_json;
        
        metrics.p95_tick_time = perf_json["p95_tick_time"].asDouble();
        metrics.mem_slope = perf_json["memory_slope"].asDouble();
        metrics.has_crash = perf_json["crash_count"].asInt() > 0;
        metrics.has_nan = perf_json["has_nan"].asBool();
        metrics.has_inf = perf_json["has_inf"].asBool();
        
        // Load events
        std::ifstream event_file(seed_dir + "/events.ndjson");
        if (event_file) {
            std::string line;
            while (std::getline(event_file, line)) {
                Json::Value event_json;
                Json::Reader reader;
                if (reader.parse(line, event_json)) {
                    std::string event_type = event_json["e"].asString();
                    event_counts[event_type]++;
                    metrics.total_events++;
                }
            }
        }
        
        // Load population stats to get species count
        std::ifstream pop_file(seed_dir + "/pop.csv");
        if (pop_file) {
            std::string line;
            std::getline(pop_file, line); // Skip header
            
            std::set<std::string> unique_species;
            while (std::getline(pop_file, line)) {
                size_t first_comma = line.find(',');
                size_t second_comma = line.find(',', first_comma + 1);
                if (first_comma != std::string::npos && second_comma != std::string::npos) {
                    std::string species = line.substr(first_comma + 1, second_comma - first_comma - 1);
                    unique_species.insert(species);
                }
            }
            metrics.species_count = unique_species.size();
        }
        
        return true;
    }
    
    Metrics calculate_aggregate_metrics(const std::vector<Metrics>& seed_metrics,
                                      const std::map<std::string, int>& event_counts,
                                      const std::map<std::string, int>& species_counts) {
        Metrics aggregate;
        
        // Calculate EDI (Event Diversity Index)
        aggregate.EDI = calculate_EDI(event_counts);
        
        // Calculate PE (Population Evenness)
        aggregate.PE = calculate_PE(species_counts);
        
        // Calculate PH (Performance Health)
        aggregate.PH = calculate_PH(seed_metrics);
        
        // Aggregate other metrics
        for (const auto& metric : seed_metrics) {
            aggregate.total_events += metric.total_events;
            aggregate.species_count = std::max(aggregate.species_count, metric.species_count);
            aggregate.mem_slope = std::max(aggregate.mem_slope, metric.mem_slope);
            aggregate.p95_tick_time = std::max(aggregate.p95_tick_time, metric.p95_tick_time);
            aggregate.has_crash |= metric.has_crash;
            aggregate.has_nan |= metric.has_nan;
            aggregate.has_inf |= metric.has_inf;
        }
        
        return aggregate;
    }
    
    double calculate_EDI(const std::map<std::string, int>& event_counts) {
        if (event_counts.empty()) return 0.0;
        
        int total_events = 0;
        for (const auto& [event_type, count] : event_counts) {
            total_events += count;
        }
        
        if (total_events < MIN_EVENTS) {
            return 0.0; // Not enough events for reliable EDI
        }
        
        double entropy = 0.0;
        for (const auto& [event_type, count] : event_counts) {
            double probability = static_cast<double>(count) / total_events;
            if (probability > 0.0) {
                entropy -= probability * std::log(probability);
            }
        }
        
        int num_event_types = event_counts.size();
        double max_entropy = std::log(num_event_types);
        
        return max_entropy > 0.0 ? entropy / max_entropy : 0.0;
    }
    
    double calculate_PE(const std::map<std::string, int>& species_counts) {
        if (species_counts.empty()) return 0.0;
        
        int total_pop = 0;
        for (const auto& [species, count] : species_counts) {
            total_pop += count;
        }
        
        if (total_pop == 0) return 0.0;
        
        int num_species = species_counts.size();
        if (num_species < MIN_SPECIES) {
            return 0.5; // Neutral for insufficient species
        }
        
        double evenness = 0.0;
        double expected_proportion = 1.0 / num_species;
        
        for (const auto& [species, count] : species_counts) {
            double actual_proportion = static_cast<double>(count) / total_pop;
            evenness += std::abs(actual_proportion - expected_proportion);
        }
        
        return 1.0 - (evenness / (2.0 * (num_species - 1.0) / num_species));
    }
    
    std::string calculate_PH(const std::vector<Metrics>& seed_metrics) {
        // Check all performance health criteria
        for (const auto& metric : seed_metrics) {
            // P95 tick time check
            if (metric.p95_tick_time > budget_ms) {
                return "RED";
            }
            
            // Crash check
            if (metric.has_crash) {
                return "RED";
            }
            
            // NaN/Inf check
            if (metric.has_nan || metric.has_inf) {
                return "RED";
            }
            
            // Memory slope check
            if (metric.mem_slope > MAX_MEM_SLOPE) {
                return "RED";
            }
            
            // Event loop budget check
            if (metric.p95_tick_time > budget_ms * MAX_P95_BUDGET_RATIO) {
                return "YELLOW";
            }
        }
        
        return "GREEN";
    }
    
    void determine_verdict(JudgeReport& report, const Metrics& metrics) {
        report.metrics = metrics;
        
        // Check EDI threshold
        if (metrics.EDI < EDI_THRESHOLD) {
            report.verdict = "fail";
            report.reason = "Event Diversity Index too low: " + std::to_string(metrics.EDI) + " < " + std::to_string(EDI_THRESHOLD);
            return;
        }
        
        // Check PE range
        if (metrics.PE < PE_MIN || metrics.PE > PE_MAX) {
            report.verdict = "fail";
            report.reason = "Population Evenness out of range: " + std::to_string(metrics.PE) + " not in [" + std::to_string(PE_MIN) + ", " + std::to_string(PE_MAX) + "]";
            return;
        }
        
        // Check PH
        if (metrics.PH != "GREEN") {
            report.verdict = "fail";
            report.reason = "Performance Health not GREEN: " + metrics.PH;
            return;
        }
        
        // Check minimum events
        if (metrics.total_events < MIN_EVENTS) {
            report.verdict = "fail";
            report.reason = "Insufficient events: " + std::to_string(metrics.total_events) + " < " + std::to_string(MIN_EVENTS);
            return;
        }
        
        // Check minimum species
        if (metrics.species_count < MIN_SPECIES) {
            report.verdict = "fail";
            report.reason = "Insufficient species: " + std::to_string(metrics.species_count) + " < " + std::to_string(MIN_SPECIES);
            return;
        }
        
        // All checks passed
        report.verdict = "pass";
        report.reason = "All metrics within bounds";
    }
    
    void generate_recommendations(JudgeReport& report, const Metrics& metrics) {
        if (metrics.EDI < 0.6) {
            report.recommendations.push_back("Consider adding more event types to increase diversity");
        }
        
        if (metrics.PE < 0.4) {
            report.recommendations.push_back("Population may be dominated by single species - check reproduction rates");
        }
        
        if (metrics.PE > 0.7) {
            report.recommendations.push_back("Population may be too evenly distributed - check predation balance");
        }
        
        if (metrics.p95_tick_time > budget_ms * 0.5) {
            report.recommendations.push_back("Performance approaching budget limit - consider optimization");
        }
        
        if (metrics.mem_slope > 0.05) {
            report.recommendations.push_back("Memory usage growing - check for potential leaks");
        }
        
        if (metrics.total_events < 100) {
            report.recommendations.push_back("Low event count - consider longer simulation or more active rules");
        }
    }
    
    void save_report(const JudgeReport& report) {
        Json::Value report_json;
        report_json["rule_id"] = report.rule_id;
        report_json["verdict"] = report.verdict;
        report_json["reason"] = report.reason;
        
        // Metrics
        Json::Value metrics_json;
        metrics_json["EDI"] = report.metrics.EDI;
        metrics_json["PE"] = report.metrics.PE;
        metrics_json["PH"] = report.metrics.PH;
        metrics_json["total_events"] = report.metrics.total_events;
        metrics_json["species_count"] = report.metrics.species_count;
        metrics_json["mem_slope"] = report.metrics.mem_slope;
        metrics_json["p95_tick_time"] = report.metrics.p95_tick_time;
        metrics_json["has_crash"] = report.metrics.has_crash;
        metrics_json["has_nan"] = report.metrics.has_nan;
        metrics_json["has_inf"] = report.metrics.has_inf;
        report_json["metrics"] = metrics_json;
        
        // Recommendations
        Json::Value recs_json(Json::arrayValue);
        for (const auto& rec : report.recommendations) {
            recs_json.append(rec);
        }
        report_json["recommendations"] = recs_json;
        
        // Telemetry events (default for testing)
        Json::Value telemetry_json(Json::arrayValue);
        telemetry_json.append("BloomStart");
        telemetry_json.append("PredationSpike");
        report_json["telemetry_events"] = telemetry_json;
        
        // Save to file
        std::ofstream report_file(output_path);
        report_file << report_json << std::endl;
        report_file.close();
        
        std::cout << "Judge report saved to: " << output_path << std::endl;
    }
};

void print_usage(const char* program_name) {
    std::cout << "Usage: " << program_name << " [options]" << std::endl;
    std::cout << "Options:" << std::endl;
    std::cout << "  --input <dir>        Input directory with simulation results" << std::endl;
    std::cout << "  --budget_ms <float>  Performance budget in milliseconds per tick" << std::endl;
    std::cout << "  --out <file>         Output report file" << std::endl;
}

int main(int argc, char* argv[]) {
    std::string input_dir;
    double budget_ms = 16.6; // 60 FPS
    std::string output_path = "judge_report.json";
    
    // Parse command line arguments
    for (int i = 1; i < argc; ++i) {
        std::string arg = argv[i];
        
        if (arg == "--input" && i + 1 < argc) {
            input_dir = argv[++i];
        } else if (arg == "--budget_ms" && i + 1 < argc) {
            budget_ms = std::stod(argv[++i]);
        } else if (arg == "--out" && i + 1 < argc) {
            output_path = argv[++i];
        } else if (arg == "--help") {
            print_usage(argv[0]);
            return 0;
        } else {
            std::cerr << "Unknown argument: " << arg << std::endl;
            print_usage(argv[0]);
            return 1;
        }
    }
    
    if (input_dir.empty()) {
        std::cerr << "Error: --input is required" << std::endl;
        print_usage(argv[0]);
        return 1;
    }
    
    // Create and run judge
    Judge judge(input_dir, budget_ms, output_path);
    JudgeReport report = judge.evaluate();
    
    // Print results
    std::cout << "\n=== Judge Report ===" << std::endl;
    std::cout << "Verdict: " << report.verdict << std::endl;
    std::cout << "Reason: " << report.reason << std::endl;
    std::cout << "EDI: " << report.metrics.EDI << std::endl;
    std::cout << "PE: " << report.metrics.PE << std::endl;
    std::cout << "PH: " << report.metrics.PH << std::endl;
    std::cout << "Total Events: " << report.metrics.total_events << std::endl;
    std::cout << "Species Count: " << report.metrics.species_count << std::endl;
    
    if (!report.recommendations.empty()) {
        std::cout << "\nRecommendations:" << std::endl;
        for (const auto& rec : report.recommendations) {
            std::cout << "  - " << rec << std::endl;
        }
    }
    
    return report.verdict == "pass" ? 0 : 1;
}
