#pragma once
#include "Frustum.h"
#include <array>
#include <memory>
#include <vector>
#include <glm/glm.hpp>

class GameObject;

class Octree {
public:
    struct Entry {
        GameObject* go = nullptr;
        glm::vec3 boxMin{ 0.0f };
        glm::vec3 boxMax{ 0.0f };
    };
    struct Box { glm::vec3 min; glm::vec3 max; };

    void Build(std::vector<Entry> newEntries);
    void Clear();

    // Objetos cuya AABB intersecta el frustum
    void CollectVisible(const Frustum& frustum, std::vector<GameObject*>& out) const;
    // Objeto más cercano cuya AABB corta el rayo (nullptr si ninguno). 'distance' = distancia hasta su caja
    GameObject* RayCast(const glm::vec3& origin, const glm::vec3& direction, float& distance) const;
    // Cajas de los nodos no vacíos, para dibujarlas en el editor
    void CollectNodeBoxes(std::vector<Box>& out) const;

    int GetObjectCount() const { return (int)entries.size(); }
    int GetNodeCount() const { return nodeCount; }
    int GetLastTestCount() const { return testCount; }   // tests de caja de la última consulta de culling

private:
    struct Node {
        glm::vec3 min{ 0.0f };
        glm::vec3 max{ 0.0f };
        bool leaf = true;
        std::vector<int> items;   // índices en 'entries'
        std::array<std::unique_ptr<Node>, 8> children;
    };

    static constexpr size_t MAX_ITEMS = 4;   // a partir de aquí un nodo se divide
    static constexpr int MAX_DEPTH = 6;

    void Insert(Node& node, int entryIndex, int depth);
    void Subdivide(Node& node, int depth);
    int ChildIndexFor(const Node& node, const Entry& entry) const;

    void CollectVisibleNode(const Node& node, const Frustum& frustum, std::vector<GameObject*>& out) const;
    void RayCastNode(const Node& node, const glm::vec3& origin, const glm::vec3& invDir,
        GameObject*& closest, float& closestDistance) const;
    void CollectNodeBoxesRec(const Node& node, std::vector<Box>& out) const;

    std::vector<Entry> entries;
    std::unique_ptr<Node> root;
    int nodeCount = 0;
    mutable int testCount = 0;
};