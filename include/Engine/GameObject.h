#pragma once
#include <vector>
#include <string>
#include <cstdint>
#include "Component.h"
#include <glm/glm.hpp>

class GameObject {
public:
    GameObject(const std::string& name, GameObject* parent = nullptr);
    ~GameObject();
    GameObject* Clone(GameObject* newParent = nullptr) const;
    void Update(float dt);
    void SetParent(GameObject* newParent);

    // AABB en el mundo de este GameObject y todo su subárbol
    bool GetWorldAABB(glm::vec3& outMin, glm::vec3& outMax) const;
    // AABB en el mundo de la malla de este GameObject (sin contar sus hijos). false si no tiene malla
    bool GetMeshWorldAABB(glm::vec3& outMin, glm::vec3& outMax) const;

    GameObject* FindByUID(uint64_t id);

    template<typename T>
    T* CreateComponent(ComponentType type) {
        T* comp = new T(this);
        components.push_back(comp);
        return comp;
    }

    template<typename T>
    T* GetComponent(ComponentType type) {
        for (auto* comp : components) {
            if (comp->GetType() == type) {
                return static_cast<T*>(comp);
            }
        }
        return nullptr;
    }

    template<typename T>
    const T* GetComponent(ComponentType type) const {
        for (const Component* comp : components) {
            if (comp->GetType() == type) return static_cast<const T*>(comp);
        }
        return nullptr;
    }

public:
    uint64_t uid = 0;
    std::string name;
    bool active = true;

    // Jerarquía
    GameObject* parent;
    std::vector<GameObject*> children;

    // Componentes
    std::vector<Component*> components;
};