#include "Octree.h"
#include <cfloat>
#include <cmath>

namespace {
    // Test de "slabs": true si el rayo corta la caja. 'tEnter' = distancia de entrada (0 si el origen está dentro)
    bool RayBoxIntersection(const glm::vec3& origin, const glm::vec3& invDir,
        const glm::vec3& boxMin, const glm::vec3& boxMax, float& tEnter) {
        const glm::vec3 t0 = (boxMin - origin) * invDir;
        const glm::vec3 t1 = (boxMax - origin) * invDir;
        const glm::vec3 tNear = glm::min(t0, t1);
        const glm::vec3 tFar = glm::max(t0, t1);

        const float enter = glm::max(glm::max(tNear.x, tNear.y), tNear.z);
        const float leave = glm::min(glm::min(tFar.x, tFar.y), tFar.z);
        if (leave < 0.0f || enter > leave) return false;

        tEnter = glm::max(enter, 0.0f);
        return true;
    }
}

void Octree::Clear() {
    root.reset();
    entries.clear();
    nodeCount = 0;
}

void Octree::Build(std::vector<Entry> newEntries) {
    Clear();
    entries = std::move(newEntries);
    if (entries.empty()) return;

    // El nodo raíz abarca todas las cajas (con un pequeño margen)
    glm::vec3 mn(FLT_MAX), mx(-FLT_MAX);
    for (const Entry& e : entries) {
        mn = glm::min(mn, e.boxMin);
        mx = glm::max(mx, e.boxMax);
    }

    root = std::make_unique<Node>();
    root->min = mn - glm::vec3(0.01f);
    root->max = mx + glm::vec3(0.01f);
    nodeCount = 1;

    for (int i = 0; i < (int)entries.size(); ++i) Insert(*root, i, 0);
}

// Índice del hijo (bits: 1 = x alta, 2 = y alta, 4 = z alta) que contiene la caja entera, o -1 si cruza algún plano medio
int Octree::ChildIndexFor(const Node& node, const Entry& entry) const {
    const glm::vec3 center = (node.min + node.max) * 0.5f;
    int index = 0;
    for (int axis = 0; axis < 3; ++axis) {
        if (entry.boxMax[axis] <= center[axis]) continue;                       // mitad baja
        if (entry.boxMin[axis] >= center[axis]) index |= (1 << axis);           // mitad alta
        else return -1;                                                         // cruza: se queda en este nodo
    }
    return index;
}

void Octree::Insert(Node& node, int entryIndex, int depth) {
    if (!node.leaf) {
        const int child = ChildIndexFor(node, entries[entryIndex]);
        if (child >= 0) Insert(*node.children[child], entryIndex, depth + 1);
        else node.items.push_back(entryIndex);
        return;
    }

    node.items.push_back(entryIndex);
    if (node.items.size() > MAX_ITEMS && depth < MAX_DEPTH) Subdivide(node, depth);
}

void Octree::Subdivide(Node& node, int depth) {
    const glm::vec3 center = (node.min + node.max) * 0.5f;
    for (int i = 0; i < 8; ++i) {
        auto child = std::make_unique<Node>();
        child->min = glm::vec3((i & 1) ? center.x : node.min.x, (i & 2) ? center.y : node.min.y, (i & 4) ? center.z : node.min.z);
        child->max = glm::vec3((i & 1) ? node.max.x : center.x, (i & 2) ? node.max.y : center.y, (i & 4) ? node.max.z : center.z);
        node.children[i] = std::move(child);
        ++nodeCount;
    }
    node.leaf = false;

    // Los objetos que caben enteros en un hijo bajan; los que cruzan algún plano se quedan aquí
    std::vector<int> old = std::move(node.items);
    node.items.clear();
    for (int index : old) {
        const int child = ChildIndexFor(node, entries[index]);
        if (child >= 0) Insert(*node.children[child], index, depth + 1);
        else node.items.push_back(index);
    }
}

void Octree::CollectVisible(const Frustum& frustum, std::vector<GameObject*>& out) const {
    testCount = 0;
    if (root) CollectVisibleNode(*root, frustum, out);
}

void Octree::CollectVisibleNode(const Node& node, const Frustum& frustum, std::vector<GameObject*>& out) const {
    ++testCount;
    if (!frustum.Intersects(node.min, node.max)) return;   // poda: nada de este subárbol es visible

    for (int index : node.items) {
        ++testCount;
        const Entry& e = entries[index];
        if (frustum.Intersects(e.boxMin, e.boxMax)) out.push_back(e.go);
    }
    for (const auto& child : node.children) {
        if (child) CollectVisibleNode(*child, frustum, out);
    }
}

GameObject* Octree::RayCast(const glm::vec3& origin, const glm::vec3& direction, float& distance) const {
    distance = FLT_MAX;
    if (!root) return nullptr;

    // Evitamos dividir por cero: una componente nula se trata como casi paralela al eje
    glm::vec3 dir = direction;
    for (int axis = 0; axis < 3; ++axis) {
        if (std::abs(dir[axis]) < 1e-8f) dir[axis] = 1e-8f;
    }
    const glm::vec3 invDir = 1.0f / dir;

    GameObject* closest = nullptr;
    RayCastNode(*root, origin, invDir, closest, distance);
    return closest;
}

void Octree::RayCastNode(const Node& node, const glm::vec3& origin, const glm::vec3& invDir,
    GameObject*& closest, float& closestDistance) const {
    float t = 0.0f;
    if (!RayBoxIntersection(origin, invDir, node.min, node.max, t) || t > closestDistance) return;   // poda

    for (int index : node.items) {
        const Entry& e = entries[index];
        if (RayBoxIntersection(origin, invDir, e.boxMin, e.boxMax, t) && t < closestDistance) {
            closestDistance = t;
            closest = e.go;
        }
    }
    for (const auto& child : node.children) {
        if (child) RayCastNode(*child, origin, invDir, closest, closestDistance);
    }
}

void Octree::CollectNodeBoxes(std::vector<Box>& out) const {
    if (root) CollectNodeBoxesRec(*root, out);
}

void Octree::CollectNodeBoxesRec(const Node& node, std::vector<Box>& out) const {
    if (node.leaf && node.items.empty()) return;   // las hojas vacías no se dibujan
    out.push_back({ node.min, node.max });
    for (const auto& child : node.children) {
        if (child) CollectNodeBoxesRec(*child, out);
    }
}