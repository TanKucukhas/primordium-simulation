#include <iostream>
#include <fstream>
#include <string>
#include <vector>
#include <map>
#include <regex>
#include <yaml-cpp/yaml.h>
#include <json/json.h>
#include <filesystem>

struct Violation {
    std::string code;
    std::string path;
    std::string detail;
};

struct LintResult {
    std::string rule_id;
    std::string status;
    std::vector<Violation> violations;
    int complexity = 0;
};

class RulesLinter {
private:
    std::map<std::string, std::regex> forbidden_patterns;
    std::vector<std::string> forbidden_apis;
    int max_complexity = 10;
    
public:
    RulesLinter() {
        setup_forbidden_patterns();
    }
    
    LintResult lint_rule(const std::string& rule_path, const std::string& schema_path) {
        LintResult result;
        
        try {
            // Load and parse YAML
            YAML::Node rule = YAML::LoadFile(rule_path);
            result.rule_id = rule["rule_id"].as<std::string>();
            
            // Validate against schema (simplified)
            if (!validate_schema(rule, result)) {
                result.status = "fail";
                return result;
            }
            
            // Check forbidden patterns
            check_forbidden_patterns(rule, result);
            
            // Check interaction ambiguity
            check_interaction_ambiguity(rule, result);
            
            // Check range validation
            check_range_validation(rule, result);
            
            // Check caps vs modifiers
            check_caps_modifiers(rule, result);
            
            // Calculate complexity
            result.complexity = calculate_complexity(rule);
            if (result.complexity > max_complexity) {
                result.violations.push_back({
                    "COMPLEXITY_EXCEEDED",
                    "",
                    "Complexity score " + std::to_string(result.complexity) + " exceeds maximum " + std::to_string(max_complexity)
                });
            }
            
            // Check for missing cooldowns on frequent triggers
            check_cooldown_requirements(rule, result);
            
            result.status = result.violations.empty() ? "pass" : "fail";
            
        } catch (const std::exception& e) {
            result.status = "fail";
            result.violations.push_back({
                "PARSE_ERROR",
                "",
                "Failed to parse rule: " + std::string(e.what())
            });
        }
        
        return result;
    }
    
    void lint_all_rules(const std::string& rules_dir) {
        std::cout << "Linting all rules in " << rules_dir << std::endl;
        
        for (const auto& entry : std::filesystem::directory_iterator(rules_dir)) {
            if (entry.path().extension() == ".yaml" || entry.path().extension() == ".yml") {
                std::cout << "\n=== Linting " << entry.path().filename() << " ===" << std::endl;
                
                LintResult result = lint_rule(entry.path().string(), "rules/dsl.schema.json");
                print_result(result);
            }
        }
    }
    
private:
    void setup_forbidden_patterns() {
        // Forbidden API calls
        forbidden_apis = {
            "fopen", "fwrite", "fread", "fclose",
            "system", "exec", "popen",
            "rand", "srand", "random_device",
            "malloc", "calloc", "realloc", "free",
            "new", "delete", "new[]", "delete[]",
            "SDL_Delay", "sleep", "usleep", "nanosleep",
            "time", "clock", "gettimeofday"
        };
        
        // Forbidden patterns (regex)
        forbidden_patterns["I/O"] = std::regex(R"(\b(fopen|fwrite|fread|fclose|system|exec)\b)");
        forbidden_patterns["RNG"] = std::regex(R"(\b(rand|srand|random_device)\b)");
        forbidden_patterns["Memory"] = std::regex(R"(\b(malloc|calloc|realloc|free|new|delete)\b)");
        forbidden_patterns["Timing"] = std::regex(R"(\b(SDL_Delay|sleep|usleep|nanosleep)\b)");
        forbidden_patterns["Direct Access"] = std::regex(R"(\b(dt|tick_rate|world_seed)\b)");
    }
    
    bool validate_schema(const YAML::Node& rule, LintResult& result) {
        // Check required fields
        if (!rule["version"] || !rule["rule_id"] || !rule["intent"]) {
            result.violations.push_back({
                "MISSING_REQUIRED_FIELD",
                "",
                "Missing required fields: version, rule_id, or intent"
            });
            return false;
        }
        
        // Check version format
        std::string version = rule["version"].as<std::string>();
        if (!std::regex_match(version, std::regex(R"(\d+\.\d+)"))) {
            result.violations.push_back({
                "INVALID_VERSION",
                "version",
                "Version must be in major.minor format"
            });
        }
        
        // Check rule_id format
        std::string rule_id = rule["rule_id"].as<std::string>();
        if (!std::regex_match(rule_id, std::regex(R"([a-z_][a-z0-9_]*)"))) {
            result.violations.push_back({
                "INVALID_RULE_ID",
                "rule_id",
                "Rule ID must start with letter/underscore and contain only lowercase letters, numbers, and underscores"
            });
        }
        
        return true;
    }
    
    void check_forbidden_patterns(const YAML::Node& rule, LintResult& result) {
        std::string yaml_str = YAML::Dump(rule);
        
        for (const auto& [pattern_name, regex] : forbidden_patterns) {
            std::smatch matches;
            if (std::regex_search(yaml_str, matches, regex)) {
                result.violations.push_back({
                    "FORBIDDEN_API",
                    "",
                    "Forbidden " + pattern_name + " reference: " + matches[0].str()
                });
            }
        }
    }
    
    void check_interaction_ambiguity(const YAML::Node& rule, LintResult& result) {
        if (rule["interactions"]) {
            for (size_t i = 0; i < rule["interactions"].size(); ++i) {
                auto interaction = rule["interactions"][i];
                if (interaction["on_contact"] && interaction["on_contact"]["effects"]) {
                    if (!interaction["on_contact"]["with"]) {
                        result.violations.push_back({
                            "INTERACTION_AMBIGUITY",
                            "interactions[" + std::to_string(i) + "]",
                            "Effects defined without valid species_selector"
                        });
                    }
                }
            }
        }
    }
    
    void check_range_validation(const YAML::Node& rule, LintResult& result) {
        // Check interactions for range format
        if (rule["interactions"]) {
            for (size_t i = 0; i < rule["interactions"].size(); ++i) {
                auto interaction = rule["interactions"][i];
                if (interaction["on_contact"] && interaction["on_contact"]["effects"]) {
                    auto effects = interaction["on_contact"]["effects"];
                    if (effects["energy_steal"]) {
                        std::string range = effects["energy_steal"].as<std::string>();
                        if (!std::regex_match(range, std::regex(R"(\d+(\.\d+)?\.\.\d+(\.\d+)?)"))) {
                            result.violations.push_back({
                                "RANGE_INVALID",
                                "interactions[" + std::to_string(i) + "].on_contact.effects.energy_steal",
                                "Invalid range format. Expected 'min..max'"
                            });
                        } else {
                            // Parse and validate range
                            size_t dot_pos = range.find("..");
                            if (dot_pos != std::string::npos) {
                                double min_val = std::stod(range.substr(0, dot_pos));
                                double max_val = std::stod(range.substr(dot_pos + 2));
                                if (min_val > max_val) {
                                    result.violations.push_back({
                                        "RANGE_INVALID",
                                        "interactions[" + std::to_string(i) + "].on_contact.effects.energy_steal",
                                        "Range minimum (" + std::to_string(min_val) + ") exceeds maximum (" + std::to_string(max_val) + ")"
                                    });
                                }
                            }
                        }
                    }
                }
            }
        }
    }
    
    void check_caps_modifiers(const YAML::Node& rule, LintResult& result) {
        if (rule["affects"]) {
            for (size_t i = 0; i < rule["affects"].size(); ++i) {
                auto affect = rule["affects"][i];
                if (affect["modifiers"] && affect["caps"]) {
                    auto modifiers = affect["modifiers"];
                    auto caps = affect["caps"];
                    
                    for (const auto& mod_pair : modifiers) {
                        std::string trait = mod_pair.first.as<std::string>();
                        std::string mod_value = mod_pair.second.as<std::string>();
                        
                        if (caps[trait]) {
                            std::string cap_value = caps[trait].as<std::string>();
                            
                            // Parse values
                            double mod_val = std::stod(mod_value);
                            double cap_val = std::stod(cap_value);
                            
                            if (std::abs(mod_val) > cap_val) {
                                result.violations.push_back({
                                    "CAP_EXCEEDED",
                                    "affects[" + std::to_string(i) + "].modifiers." + trait,
                                    "Modifier value " + mod_value + " exceeds cap " + cap_value
                                });
                            }
                        }
                    }
                }
            }
        }
    }
    
    int calculate_complexity(const YAML::Node& rule) {
        int complexity = 0;
        
        // Base complexity
        complexity += 1;
        
        // When conditions
        if (rule["when"]) {
            complexity += rule["when"].size();
        }
        
        // Affects count
        if (rule["affects"]) {
            complexity += rule["affects"].size();
        }
        
        // Interactions count
        if (rule["interactions"]) {
            complexity += rule["interactions"].size() * 2; // Interactions are more complex
        }
        
        // Nested conditions in when clauses
        if (rule["when"]) {
            for (const auto& when_clause : rule["when"]) {
                if (when_clause["within_ms"]) complexity += 1;
                if (when_clause["channel"]) complexity += 1;
            }
        }
        
        return std::min(complexity, max_complexity);
    }
    
    void check_cooldown_requirements(const YAML::Node& rule, LintResult& result) {
        if (rule["when"] && !rule["cooldowns"]) {
            // Check for frequent triggers that need cooldowns
            for (const auto& when_clause : rule["when"]) {
                if (when_clause["within_ms"]) {
                    int within_ms = when_clause["within_ms"].as<int>();
                    if (within_ms < 5000) { // Very frequent triggers
                        result.violations.push_back({
                            "MISSING_COOLDOWN",
                            "cooldowns",
                            "Frequent trigger (within " + std::to_string(within_ms) + "ms) should have cooldown to prevent spam"
                        });
                    }
                }
            }
        }
    }
    
public:
    void print_result(const LintResult& result) {
        std::cout << "Rule ID: " << result.rule_id << std::endl;
        std::cout << "Status: " << result.status << std::endl;
        std::cout << "Complexity: " << result.complexity << std::endl;
        
        if (!result.violations.empty()) {
            std::cout << "Violations:" << std::endl;
            for (const auto& violation : result.violations) {
                std::cout << "  - " << violation.code;
                if (!violation.path.empty()) {
                    std::cout << " (" << violation.path << ")";
                }
                std::cout << ": " << violation.detail << std::endl;
            }
        }
    }
};

int main(int argc, char* argv[]) {
    if (argc < 3) {
        std::cout << "Usage: " << argv[0] << " --rule <rule.yaml> --schema <schema.json>" << std::endl;
        std::cout << "   or: " << argv[0] << " --all <rules_directory>" << std::endl;
        return 1;
    }
    
    RulesLinter linter;
    
    std::string mode = argv[1];
    if (mode == "--rule") {
        std::string rule_path = argv[2];
        std::string schema_path = argv[3];
        
        LintResult result = linter.lint_rule(rule_path, schema_path);
        linter.print_result(result);
        
        return result.status == "pass" ? 0 : 1;
    } else if (mode == "--all") {
        std::string rules_dir = argv[2];
        linter.lint_all_rules(rules_dir);
        return 0;
    } else {
        std::cout << "Unknown mode: " << mode << std::endl;
        return 1;
    }
}
