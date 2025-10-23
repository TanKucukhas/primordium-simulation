#include "dsl_vm.h"
#include <sstream>
#include <algorithm>
#include <cmath>

bool DSLVM::compileRule(const std::string& rule_text) {
    auto tokens = tokenize(rule_text);
    if (tokens.empty()) return false;
    
    size_t pos = 0;
    Rule rule;
    
    if (!parseRule(tokens, pos, rule)) {
        return false;
    }
    
    rules[rule.name] = std::move(rule);
    return true;
}

float DSLVM::executeRule(const std::string& rule_name, const std::unordered_map<std::string, float>& params) {
    auto it = rules.find(rule_name);
    if (it == rules.end()) return 0.0f;
    
    return evaluateExpression(it->second.instructions, params);
}

void DSLVM::setVariable(const std::string& name, float value) {
    variables[name] = value;
}

bool DSLVM::hasRule(const std::string& name) const {
    return rules.find(name) != rules.end();
}

std::vector<std::string> DSLVM::tokenize(const std::string& text) {
    std::vector<std::string> tokens;
    std::stringstream ss(text);
    std::string token;
    
    while (ss >> token) {
        // Remove punctuation and split on operators
        std::string clean_token;
        for (char c : token) {
            if (std::isalnum(c) || c == '_' || c == '.') {
                clean_token += c;
            } else if (c == '(' || c == ')' || c == '=' || c == '+' || c == '-' || 
                      c == '*' || c == '/' || c == '>' || c == '<' || c == '&' || c == '|') {
                if (!clean_token.empty()) {
                    tokens.push_back(clean_token);
                    clean_token.clear();
                }
                tokens.push_back(std::string(1, c));
            }
        }
        if (!clean_token.empty()) {
            tokens.push_back(clean_token);
        }
    }
    
    return tokens;
}

bool DSLVM::parseRule(const std::vector<std::string>& tokens, size_t& pos, Rule& rule) {
    if (pos >= tokens.size() || tokens[pos] != "rule") return false;
    pos++;
    
    if (pos >= tokens.size()) return false;
    rule.name = tokens[pos++];
    
    if (pos >= tokens.size() || tokens[pos] != "(") return false;
    pos++;
    
    // Parse parameters
    while (pos < tokens.size() && tokens[pos] != ")") {
        if (tokens[pos] == ",") {
            pos++;
            continue;
        }
        rule.parameters.push_back(tokens[pos++]);
    }
    
    if (pos >= tokens.size() || tokens[pos] != ")") return false;
    pos++;
    
    if (pos >= tokens.size() || tokens[pos] != "=") return false;
    pos++;
    
    // Parse expression
    while (pos < tokens.size()) {
        auto instruction = parseInstruction(tokens, pos);
        rule.instructions.push_back(instruction);
    }
    
    return true;
}

DSLVM::Instruction DSLVM::parseInstruction(const std::vector<std::string>& tokens, size_t& pos) {
    Instruction inst;
    
    if (pos >= tokens.size()) {
        inst.op = OP_RETURN;
        return inst;
    }
    
    std::string token = tokens[pos++];
    
    if (token == "+") {
        inst.op = OP_ADD;
    } else if (token == "-") {
        inst.op = OP_SUB;
    } else if (token == "*") {
        inst.op = OP_MUL;
    } else if (token == "/") {
        inst.op = OP_DIV;
    } else if (token == ">") {
        inst.op = OP_GT;
    } else if (token == "<") {
        inst.op = OP_LT;
    } else if (token == "==") {
        inst.op = OP_EQ;
    } else if (token == "&&") {
        inst.op = OP_AND;
    } else if (token == "||") {
        inst.op = OP_OR;
    } else if (token == "clamp") {
        inst.op = OP_CLAMP;
    } else if (std::isdigit(token[0]) || token[0] == '.') {
        inst.op = OP_LOAD_CONST;
        inst.value = std::stof(token);
    } else {
        inst.op = OP_LOAD_VAR;
        inst.name = token;
    }
    
    return inst;
}

float DSLVM::evaluateExpression(const std::vector<Instruction>& instructions, const std::unordered_map<std::string, float>& params) {
    std::vector<float> stack;
    
    for (const auto& inst : instructions) {
        switch (inst.op) {
            case OP_LOAD_CONST:
                stack.push_back(inst.value);
                break;
                
            case OP_LOAD_VAR: {
                auto it = params.find(inst.name);
                if (it != params.end()) {
                    stack.push_back(it->second);
                } else {
                    auto var_it = variables.find(inst.name);
                    if (var_it != variables.end()) {
                        stack.push_back(var_it->second);
                    } else {
                        stack.push_back(0.0f);
                    }
                }
                break;
            }
            
            case OP_ADD: {
                if (stack.size() >= 2) {
                    float b = stack.back(); stack.pop_back();
                    float a = stack.back(); stack.pop_back();
                    stack.push_back(a + b);
                }
                break;
            }
            
            case OP_SUB: {
                if (stack.size() >= 2) {
                    float b = stack.back(); stack.pop_back();
                    float a = stack.back(); stack.pop_back();
                    stack.push_back(a - b);
                }
                break;
            }
            
            case OP_MUL: {
                if (stack.size() >= 2) {
                    float b = stack.back(); stack.pop_back();
                    float a = stack.back(); stack.pop_back();
                    stack.push_back(a * b);
                }
                break;
            }
            
            case OP_DIV: {
                if (stack.size() >= 2) {
                    float b = stack.back(); stack.pop_back();
                    float a = stack.back(); stack.pop_back();
                    stack.push_back(b != 0 ? a / b : 0.0f);
                }
                break;
            }
            
            case OP_CLAMP: {
                if (stack.size() >= 3) {
                    float max_val = stack.back(); stack.pop_back();
                    float min_val = stack.back(); stack.pop_back();
                    float val = stack.back(); stack.pop_back();
                    stack.push_back(std::max(min_val, std::min(max_val, val)));
                }
                break;
            }
            
            case OP_GT: {
                if (stack.size() >= 2) {
                    float b = stack.back(); stack.pop_back();
                    float a = stack.back(); stack.pop_back();
                    stack.push_back(a > b ? 1.0f : 0.0f);
                }
                break;
            }
            
            case OP_LT: {
                if (stack.size() >= 2) {
                    float b = stack.back(); stack.pop_back();
                    float a = stack.back(); stack.pop_back();
                    stack.push_back(a < b ? 1.0f : 0.0f);
                }
                break;
            }
            
            case OP_EQ: {
                if (stack.size() >= 2) {
                    float b = stack.back(); stack.pop_back();
                    float a = stack.back(); stack.pop_back();
                    stack.push_back(std::abs(a - b) < 0.001f ? 1.0f : 0.0f);
                }
                break;
            }
            
            case OP_AND: {
                if (stack.size() >= 2) {
                    float b = stack.back(); stack.pop_back();
                    float a = stack.back(); stack.pop_back();
                    stack.push_back((a > 0.5f && b > 0.5f) ? 1.0f : 0.0f);
                }
                break;
            }
            
            case OP_OR: {
                if (stack.size() >= 2) {
                    float b = stack.back(); stack.pop_back();
                    float a = stack.back(); stack.pop_back();
                    stack.push_back((a > 0.5f || b > 0.5f) ? 1.0f : 0.0f);
                }
                break;
            }
            
            case OP_NOT: {
                if (!stack.empty()) {
                    float val = stack.back(); stack.pop_back();
                    stack.push_back(val > 0.5f ? 0.0f : 1.0f);
                }
                break;
            }
            
            case OP_RETURN:
                return stack.empty() ? 0.0f : stack.back();
        }
    }
    
    return stack.empty() ? 0.0f : stack.back();
}
