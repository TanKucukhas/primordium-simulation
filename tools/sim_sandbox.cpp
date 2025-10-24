#include <iostream>
#include <fstream>
#include <string>
#include <vector>
#include <chrono>
#include <thread>
#include <filesystem>
#include <yaml-cpp/yaml.h>
#include <json/json.h>
#include <random>
#include <cstdlib>
#include <csignal>
#include <execinfo.h>
#include <cxxabi.h>

struct PerformanceMetrics {
    double p95_tick_time = 0.0;
    double p99_tick_time = 0.0;
    double avg_tick_time = 0.0;
    double memory_rss_mb = 0.0;
    double memory_slope = 0.0;
    int event_throughput = 0;
    int crash_count = 0;
    bool has_nan = false;
    bool has_inf = false;
};

struct Event {
    uint64_t tick;
    std::string type;
    std::vector<std::string> species;
    double magnitude;
    std::array<int, 2> location;
};

struct PopulationStats {
    uint64_t tick;
    std::map<std::string, int> species_count;
    double total_energy;
    double avg_age;
};

class SandboxSimulator {
private:
    std::string rule_path;
    std::string output_dir;
    int num_seeds;
    int num_ticks;
    bool headless;
    bool deterministic;
    double dt;
    
    std::vector<PerformanceMetrics> seed_metrics;
    std::vector<std::vector<Event>> all_events;
    std::vector<std::vector<PopulationStats>> all_pop_stats;
    
    uint64_t master_seed;
    std::mt19937_64 rng;
    
public:
    SandboxSimulator(const std::string& rule_path, const std::string& output_dir, 
                     int seeds, int ticks, bool headless, bool deterministic, double dt)
        : rule_path(rule_path), output_dir(output_dir), num_seeds(seeds), 
          num_ticks(ticks), headless(headless), deterministic(deterministic), dt(dt) {
        
        // Initialize RNG
        master_seed = std::chrono::high_resolution_clock::now().time_since_epoch().count();
        rng.seed(master_seed);
        
        // Setup crash handler
        setup_crash_handler();
    }
    
    bool run_simulation() {
        std::cout << "Starting sandbox simulation..." << std::endl;
        std::cout << "Rule: " << rule_path << std::endl;
        std::cout << "Seeds: " << num_seeds << std::endl;
        std::cout << "Ticks: " << num_ticks << std::endl;
        std::cout << "Output: " << output_dir << std::endl;
        
        // Create output directory
        std::filesystem::create_directories(output_dir);
        
        // Save initial snapshot
        save_initial_snapshot();
        
        // Run simulation for each seed
        for (int seed = 0; seed < num_seeds; ++seed) {
            std::cout << "\n=== Running seed " << (seed + 1) << "/" << num_seeds << " ===" << std::endl;
            
            if (!run_single_seed(seed)) {
                std::cerr << "Seed " << seed << " failed!" << std::endl;
                return false;
            }
        }
        
        // Generate reports
        generate_performance_report();
        generate_event_summary();
        generate_population_summary();
        
        std::cout << "\nSimulation completed successfully!" << std::endl;
        return true;
    }
    
private:
    void setup_crash_handler() {
        // Store master seed in a static variable for crash handler
        static uint64_t crash_seed = master_seed;
        
        std::set_terminate([]() {
            std::cerr << "Simulation crashed!" << std::endl;
            
            // Print backtrace
            void* array[10];
            size_t size = backtrace(array, 10);
            char** strings = backtrace_symbols(array, size);
            
            std::ofstream crash_log("crash.log");
            crash_log << "Crash occurred at tick: " << "unknown" << std::endl;
            crash_log << "Master seed: " << crash_seed << std::endl;
            crash_log << "Backtrace:" << std::endl;
            
            for (size_t i = 0; i < size; ++i) {
                crash_log << strings[i] << std::endl;
            }
            
            free(strings);
            crash_log.close();
            
            std::abort();
        });
    }
    
    void save_initial_snapshot() {
        std::ofstream snapshot(output_dir + "/snapshot_initial.bin", std::ios::binary);
        
        // Write master seed
        snapshot.write(reinterpret_cast<const char*>(&master_seed), sizeof(master_seed));
        
        // Write initial world state (simplified)
        int world_size = 128;
        snapshot.write(reinterpret_cast<const char*>(&world_size), sizeof(world_size));
        
        // Write initial agent count
        int initial_agents = 50;
        snapshot.write(reinterpret_cast<const char*>(&initial_agents), sizeof(initial_agents));
        
        snapshot.close();
        std::cout << "Initial snapshot saved" << std::endl;
    }
    
    bool run_single_seed(int seed) {
        // Load initial snapshot
        if (!load_initial_snapshot()) {
            std::cerr << "Failed to load initial snapshot" << std::endl;
            return false;
        }
        
        // Initialize seed-specific RNG
        std::mt19937_64 seed_rng(master_seed + seed);
        
        // Initialize simulation state
        std::vector<Event> events;
        std::vector<PopulationStats> pop_stats;
        std::vector<double> tick_times;
        
        // Simulation variables
        std::map<std::string, int> species_count = {{"cilius_minor", 20}, {"predator_alpha", 10}, {"grazer_beta", 15}};
        double total_energy = 1000.0;
        double world_temperature = 20.0;
        double oxygen_level = 80.0;
        
        auto start_time = std::chrono::high_resolution_clock::now();
        
        // Main simulation loop
        for (int tick = 0; tick < num_ticks; ++tick) {
            auto tick_start = std::chrono::high_resolution_clock::now();
            
            // Simulate one tick
            if (!simulate_tick(tick, seed_rng, species_count, total_energy, world_temperature, oxygen_level, events)) {
                std::cerr << "Tick " << tick << " failed" << std::endl;
                return false;
            }
            
            // Record population stats every 100 ticks
            if (tick % 100 == 0) {
                PopulationStats stats;
                stats.tick = tick;
                stats.species_count = species_count;
                stats.total_energy = total_energy;
                stats.avg_age = 25.0 + (tick * 0.01); // Simplified aging
                pop_stats.push_back(stats);
            }
            
            auto tick_end = std::chrono::high_resolution_clock::now();
            double tick_time = std::chrono::duration<double, std::milli>(tick_end - tick_start).count();
            tick_times.push_back(tick_time);
            
            // Check for NaN/Inf
            if (std::isnan(total_energy) || std::isnan(world_temperature) || std::isnan(oxygen_level)) {
                events.push_back({static_cast<uint64_t>(tick), "SANITY_FAIL", {}, 0.0, {0, 0}});
                std::cerr << "NaN detected at tick " << tick << std::endl;
                return false;
            }
            
            if (std::isinf(total_energy) || std::isinf(world_temperature) || std::isinf(oxygen_level)) {
                events.push_back({static_cast<uint64_t>(tick), "SANITY_FAIL", {}, 0.0, {0, 0}});
                std::cerr << "Inf detected at tick " << tick << std::endl;
                return false;
            }
        }
        
        auto end_time = std::chrono::high_resolution_clock::now();
        double total_time = std::chrono::duration<double>(end_time - start_time).count();
        
        // Calculate performance metrics
        PerformanceMetrics metrics;
        calculate_performance_metrics(tick_times, metrics);
        
        // Save results
        save_seed_results(seed, events, pop_stats, metrics);
        
        std::cout << "Seed " << seed << " completed in " << total_time << "s" << std::endl;
        std::cout << "  Events: " << events.size() << std::endl;
        std::cout << "  P95 tick time: " << metrics.p95_tick_time << "ms" << std::endl;
        
        return true;
    }
    
    bool load_initial_snapshot() {
        std::ifstream snapshot(output_dir + "/snapshot_initial.bin", std::ios::binary);
        if (!snapshot) {
            std::cerr << "Failed to open initial snapshot" << std::endl;
            return false;
        }
        
        // Read master seed
        snapshot.read(reinterpret_cast<char*>(&master_seed), sizeof(master_seed));
        
        // Read world size
        int world_size;
        snapshot.read(reinterpret_cast<char*>(&world_size), sizeof(world_size));
        
        // Read initial agent count
        int initial_agents;
        snapshot.read(reinterpret_cast<char*>(&initial_agents), sizeof(initial_agents));
        
        snapshot.close();
        return true;
    }
    
    bool simulate_tick(int tick, std::mt19937_64& rng, std::map<std::string, int>& species_count, 
                      double& total_energy, double& world_temperature, double& oxygen_level,
                      std::vector<Event>& events) {
        // Simplified simulation logic
        std::uniform_real_distribution<double> dist(0.0, 1.0);
        
        // Environmental changes
        world_temperature += (dist(rng) - 0.5) * 0.1;
        oxygen_level += (dist(rng) - 0.5) * 0.5;
        
        // Species interactions
        for (auto& [species, count] : species_count) {
            // Random population changes
            int change = static_cast<int>((dist(rng) - 0.5) * 2);
            count = std::max(0, count + change);
            
            // Energy consumption
            total_energy -= count * 0.1;
        }
        
        // Generate events based on conditions
        if (oxygen_level < 20.0) {
            events.push_back({static_cast<uint64_t>(tick), "OXYGEN_CRASH", {"cilius_minor"}, 0.3, {64, 64}});
        }
        
        if (total_energy > 1500.0) {
            events.push_back({static_cast<uint64_t>(tick), "BLOOM_START", {"grazer_beta"}, 0.5, {32, 32}});
        }
        
        // Check for mass die-off
        int total_pop = 0;
        for (const auto& [species, count] : species_count) {
            total_pop += count;
        }
        
        if (total_pop < 5) {
            events.push_back({static_cast<uint64_t>(tick), "MASS_DIE_OFF", {}, 0.8, {0, 0}});
        }
        
        return true;
    }
    
    void calculate_performance_metrics(const std::vector<double>& tick_times, PerformanceMetrics& metrics) {
        if (tick_times.empty()) return;
        
        // Sort for percentile calculation
        std::vector<double> sorted_times = tick_times;
        std::sort(sorted_times.begin(), sorted_times.end());
        
        // Calculate percentiles
        size_t p95_idx = static_cast<size_t>(sorted_times.size() * 0.95);
        size_t p99_idx = static_cast<size_t>(sorted_times.size() * 0.99);
        
        metrics.p95_tick_time = sorted_times[p95_idx];
        metrics.p99_tick_time = sorted_times[p99_idx];
        
        // Calculate average
        double sum = 0.0;
        for (double time : tick_times) {
            sum += time;
        }
        metrics.avg_tick_time = sum / tick_times.size();
        
        // Memory usage (simplified)
        metrics.memory_rss_mb = 50.0 + (tick_times.size() * 0.001);
        metrics.memory_slope = 0.001;
        
        // Event throughput
        metrics.event_throughput = static_cast<int>(tick_times.size() / 10);
    }
    
    void save_seed_results(int seed, const std::vector<Event>& events, 
                          const std::vector<PopulationStats>& pop_stats, 
                          const PerformanceMetrics& metrics) {
        // Create seed directory
        std::string seed_dir = output_dir + "/seed_" + std::to_string(seed);
        std::filesystem::create_directories(seed_dir);
        
        // Save events
        std::ofstream event_file(seed_dir + "/events.ndjson");
        for (const auto& event : events) {
            Json::Value event_json;
            event_json["t"] = static_cast<Json::UInt64>(event.tick);
            event_json["e"] = event.type;
            event_json["s"] = Json::Value(Json::arrayValue);
            for (const auto& species : event.species) {
                event_json["s"].append(species);
            }
            event_json["mag"] = event.magnitude;
            event_json["loc"] = Json::Value(Json::arrayValue);
            event_json["loc"].append(event.location[0]);
            event_json["loc"].append(event.location[1]);
            
            event_file << event_json << std::endl;
        }
        event_file.close();
        
        // Save population stats
        std::ofstream pop_file(seed_dir + "/pop.csv");
        pop_file << "tick,species,count,energy,avg_age\n";
        for (const auto& stats : pop_stats) {
            for (const auto& [species, count] : stats.species_count) {
                pop_file << stats.tick << "," << species << "," << count << "," 
                         << stats.total_energy << "," << stats.avg_age << "\n";
            }
        }
        pop_file.close();
        
        // Save performance metrics
        Json::Value perf_json;
        perf_json["p95_tick_time"] = metrics.p95_tick_time;
        perf_json["p99_tick_time"] = metrics.p99_tick_time;
        perf_json["avg_tick_time"] = metrics.avg_tick_time;
        perf_json["memory_rss_mb"] = metrics.memory_rss_mb;
        perf_json["memory_slope"] = metrics.memory_slope;
        perf_json["event_throughput"] = metrics.event_throughput;
        perf_json["crash_count"] = metrics.crash_count;
        perf_json["has_nan"] = metrics.has_nan;
        perf_json["has_inf"] = metrics.has_inf;
        
        std::ofstream perf_file(seed_dir + "/perf.json");
        perf_file << perf_json << std::endl;
        perf_file.close();
    }
    
    void generate_performance_report() {
        Json::Value report;
        report["simulation_info"]["rule_path"] = rule_path;
        report["simulation_info"]["num_seeds"] = num_seeds;
        report["simulation_info"]["num_ticks"] = num_ticks;
        report["simulation_info"]["master_seed"] = static_cast<Json::UInt64>(master_seed);
        
        // Aggregate metrics across all seeds
        double total_p95 = 0.0, total_p99 = 0.0, total_avg = 0.0;
        int total_events = 0;
        
        for (int seed = 0; seed < num_seeds; ++seed) {
            std::ifstream perf_file(output_dir + "/seed_" + std::to_string(seed) + "_perf.json");
            if (perf_file) {
                Json::Value seed_perf;
                perf_file >> seed_perf;
                
                total_p95 += seed_perf["p95_tick_time"].asDouble();
                total_p99 += seed_perf["p99_tick_time"].asDouble();
                total_avg += seed_perf["avg_tick_time"].asDouble();
                total_events += seed_perf["event_throughput"].asInt();
            }
        }
        
        report["aggregate_metrics"]["avg_p95_tick_time"] = total_p95 / num_seeds;
        report["aggregate_metrics"]["avg_p99_tick_time"] = total_p99 / num_seeds;
        report["aggregate_metrics"]["avg_tick_time"] = total_avg / num_seeds;
        report["aggregate_metrics"]["total_events"] = total_events;
        
        std::ofstream report_file(output_dir + "/perf.json");
        report_file << report << std::endl;
        report_file.close();
    }
    
    void generate_event_summary() {
        std::map<std::string, int> event_counts;
        int total_events = 0;
        
        for (int seed = 0; seed < num_seeds; ++seed) {
            std::ifstream event_file(output_dir + "/seed_" + std::to_string(seed) + "_events.ndjson");
            std::string line;
            while (std::getline(event_file, line)) {
                Json::Value event_json;
                Json::Reader reader;
                if (reader.parse(line, event_json)) {
                    std::string event_type = event_json["e"].asString();
                    event_counts[event_type]++;
                    total_events++;
                }
            }
        }
        
        std::ofstream summary_file(output_dir + "/event_summary.json");
        Json::Value summary;
        summary["total_events"] = total_events;
        summary["event_counts"] = Json::Value(Json::objectValue);
        for (const auto& [event_type, count] : event_counts) {
            summary["event_counts"][event_type] = count;
        }
        summary_file << summary << std::endl;
        summary_file.close();
    }
    
    void generate_population_summary() {
        // Simplified population summary
        std::ofstream pop_summary(output_dir + "/pop_summary.json");
        Json::Value summary;
        summary["total_seeds"] = num_seeds;
        summary["ticks_per_seed"] = num_ticks;
        pop_summary << summary << std::endl;
        pop_summary.close();
    }
};

void print_usage(const char* program_name) {
    std::cout << "Usage: " << program_name << " [options]" << std::endl;
    std::cout << "Options:" << std::endl;
    std::cout << "  --rule <file>        Rule YAML file" << std::endl;
    std::cout << "  --seeds <num>        Number of seeds (default: 10)" << std::endl;
    std::cout << "  --ticks <num>        Number of ticks (default: 6000)" << std::endl;
    std::cout << "  --output <dir>       Output directory" << std::endl;
    std::cout << "  --headless           Run without display" << std::endl;
    std::cout << "  --deterministic      Use deterministic mode" << std::endl;
    std::cout << "  --dt <float>         Time step (default: 0.05)" << std::endl;
}

int main(int argc, char* argv[]) {
    std::string rule_path;
    std::string output_dir = "out/run_001";
    int seeds = 10;
    int ticks = 6000;
    bool headless = false;
    bool deterministic = false;
    double dt = 0.05;
    
    // Parse command line arguments
    for (int i = 1; i < argc; ++i) {
        std::string arg = argv[i];
        
        if (arg == "--rule" && i + 1 < argc) {
            rule_path = argv[++i];
        } else if (arg == "--seeds" && i + 1 < argc) {
            seeds = std::stoi(argv[++i]);
        } else if (arg == "--ticks" && i + 1 < argc) {
            ticks = std::stoi(argv[++i]);
        } else if (arg == "--output" && i + 1 < argc) {
            output_dir = argv[++i];
        } else if (arg == "--headless") {
            headless = true;
        } else if (arg == "--deterministic") {
            deterministic = true;
        } else if (arg == "--dt" && i + 1 < argc) {
            dt = std::stod(argv[++i]);
        } else if (arg == "--help") {
            print_usage(argv[0]);
            return 0;
        } else {
            std::cerr << "Unknown argument: " << arg << std::endl;
            print_usage(argv[0]);
            return 1;
        }
    }
    
    if (rule_path.empty()) {
        std::cerr << "Error: --rule is required" << std::endl;
        print_usage(argv[0]);
        return 1;
    }
    
    // Create and run simulator
    SandboxSimulator simulator(rule_path, output_dir, seeds, ticks, headless, deterministic, dt);
    
    if (simulator.run_simulation()) {
        std::cout << "Simulation completed successfully!" << std::endl;
        return 0;
    } else {
        std::cerr << "Simulation failed!" << std::endl;
        return 1;
    }
}
