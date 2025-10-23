#pragma once

#include <string>
#include <unordered_map>
#include <vector>
#include <functional>

// Forward declarations
class World;
class ECS;

// DSL Virtual Machine for interpreting rules
class DSLVM {
public:
    enum OpCode {
        OP_LOAD_CONST,
        OP_LOAD_VAR,
        OP_ADD,
        OP_SUB,
        OP_MUL,
        OP_DIV,
        OP_CLAMP,
        OP_GT,
        OP_LT,
        OP_EQ,
        OP_AND,
        OP_OR,
        OP_NOT,
        OP_RETURN
    };
    
    struct Instruction {
        OpCode op;
        float value;
        std::string name;
    };
    
    struct Rule {
        std::string name;
        std::vector<Instruction> instructions;
        std::vector<std::string> parameters;
    };
    
private:
    std::unordered_map<std::string, Rule> rules;
    std::unordered_map<std::string, float> variables;
    
public:
    DSLVM() = default;
    
    // Parse and compile a rule from DSL text
    bool compileRule(const std::string& rule_text);
    
    // Execute a rule with given parameters
    float executeRule(const std::string& rule_name, const std::unordered_map<std::string, float>& params);
    
    // Register a variable
    void setVariable(const std::string& name, float value);
    
    // Get all registered rules
    const std::unordered_map<std::string, Rule>& getRules() const { return rules; }
    
    // Check if a rule exists
    bool hasRule(const std::string& name) const;
    
private:
    // Helper functions for parsing
    std::vector<std::string> tokenize(const std::string& text);
    bool parseRule(const std::vector<std::string>& tokens, size_t& pos, Rule& rule);
    Instruction parseInstruction(const std::vector<std::string>& tokens, size_t& pos);
    
    // Execution helpers
    float evaluateExpression(const std::vector<Instruction>& instructions, const std::unordered_map<std::string, float>& params);
};
