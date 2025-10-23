#pragma once

#include <vector>
#include <unordered_map>
#include <typeindex>
#include <memory>
#include <algorithm>

// Forward declarations
struct Agent;

// Base component class
struct Component {
    virtual ~Component() = default;
};

// Agent component
struct Agent : public Component {
    int entity_id;
    int x, y;
    float energy;
    int age;
    std::vector<float> genome; // [metabolism, movement_bias, mutation_rate, photosynthesis, aggression]
    
    Agent() : entity_id(-1), x(0), y(0), energy(0.5f), age(0), genome(5, 0.5f) {}
};

// Entity ID type
using EntityID = int;

class ECS {
private:
    std::unordered_map<std::type_index, std::vector<std::unique_ptr<Component>>> components;
    std::vector<EntityID> entities;
    EntityID next_entity_id = 0;
    
public:
    EntityID createEntity() {
        EntityID id = next_entity_id++;
        entities.push_back(id);
        return id;
    }
    
    void removeEntity(EntityID entity) {
        // Remove all components for this entity
        for (auto& [type, component_list] : components) {
            component_list.erase(
                std::remove_if(component_list.begin(), component_list.end(),
                    [entity](const std::unique_ptr<Component>& comp) {
                        if (auto* agent = dynamic_cast<Agent*>(comp.get())) {
                            return agent->entity_id == entity;
                        }
                        return false;
                    }),
                component_list.end()
            );
        }
        
        // Remove entity from entities list
        entities.erase(std::remove(entities.begin(), entities.end(), entity), entities.end());
    }
    
    template<typename T, typename... Args>
    void addComponent(EntityID entity, Args&&... args) {
        auto component = std::make_unique<T>(std::forward<Args>(args)...);
        if (auto* agent = dynamic_cast<Agent*>(component.get())) {
            agent->entity_id = entity;
        }
        
        std::type_index type(typeid(T));
        components[type].push_back(std::move(component));
    }
    
    template<typename T>
    T* getComponent(EntityID entity) {
        std::type_index type(typeid(T));
        auto it = components.find(type);
        if (it == components.end()) return nullptr;
        
        for (auto& comp : it->second) {
            if (auto* agent = dynamic_cast<Agent*>(comp.get())) {
                if (agent->entity_id == entity) {
                    return static_cast<T*>(comp.get());
                }
            }
        }
        return nullptr;
    }
    
    template<typename T>
    std::vector<T*> getAllComponents() const {
        std::vector<T*> result;
        std::type_index type(typeid(T));
        auto it = components.find(type);
        if (it == components.end()) return result;
        
        for (auto& comp : it->second) {
            result.push_back(static_cast<T*>(comp.get()));
        }
        return result;
    }
    
    const std::vector<EntityID>& getEntities() const {
        return entities;
    }
    
    size_t getEntityCount() const {
        return entities.size();
    }
};
