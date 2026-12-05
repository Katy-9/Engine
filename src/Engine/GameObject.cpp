#include "GameObject.h"
#include "ComponentMesh.h"
#include "ComponentMaterial.h"
#include "ComponentTransform.h"
#include "ResourceMesh.h"
#include <cfloat>
#include <random>

static uint64_t NewGameObjectUID() {
    static std::mt19937_64 rng{ std::random_device{}() };
    uint64_t id = 0;
    while (id == 0) id = rng();
    return id;
}

GameObject::GameObject(std::string name, GameObject* parent) : uid(NewGameObjectUID()), name(name), parent(parent) {
    if (parent != nullptr) {
        parent->children.push_back(this);
    }
}

GameObject* GameObject::FindByUID(uint64_t id) {
    if (uid == id) return this;
    for (GameObject* child : children) {
        if (GameObject* found = child->FindByUID(id)) return found;
    }
    return nullptr;
}

GameObject::~GameObject() {
    for (auto* comp : components) {
        delete comp;
    }
    for (auto* child : children) {
        delete child;
    }
}

void GameObject::Update(float dt) {
    if (!active) return;

    for (auto* comp : components) {
        if (comp->IsActive()) {
            comp->Update(dt);
        }
    }

    for (auto* child : children) {
        child->Update(dt);
    }
}

bool GameObject::GetMeshWorldAABB(glm::vec3& outMin, glm::vec3& outMax) {
    ComponentMesh* mesh = GetComponent<ComponentMesh>(ComponentType::MESH);
    ComponentTransform* transform = GetComponent<ComponentTransform>(ComponentType::TRANSFORM);
    const ResourceMesh* res = mesh ? mesh->GetResource() : nullptr;
    if (res == nullptr || transform == nullptr) return false;

    const glm::mat4 m = transform->GetGlobalMatrix();
    outMin = glm::vec3(FLT_MAX);
    outMax = glm::vec3(-FLT_MAX);
    for (int i = 0; i < 8; ++i) {
        const glm::vec3 corner((i & 1) ? res->aabbMax.x : res->aabbMin.x,
            (i & 2) ? res->aabbMax.y : res->aabbMin.y,
            (i & 4) ? res->aabbMax.z : res->aabbMin.z);
        const glm::vec3 world = glm::vec3(m * glm::vec4(corner, 1.0f));
        outMin = glm::min(outMin, world);
        outMax = glm::max(outMax, world);
    }
    return true;
}

static void AccumulateAABB(GameObject* go, glm::vec3& mn, glm::vec3& mx, bool& found) {
    if (!go->active) return;

    glm::vec3 boxMin, boxMax;
    if (go->GetMeshWorldAABB(boxMin, boxMax)) {
        mn = glm::min(mn, boxMin);
        mx = glm::max(mx, boxMax);
        found = true;
    }
    for (GameObject* child : go->children) AccumulateAABB(child, mn, mx, found);
}

bool GameObject::GetWorldAABB(glm::vec3& outMin, glm::vec3& outMax) {
    glm::vec3 mn(FLT_MAX), mx(-FLT_MAX);
    bool found = false;
    AccumulateAABB(this, mn, mx, found);
    if (found) { outMin = mn; outMax = mx; }
    return found;
}
GameObject* GameObject::Clone(GameObject* newParent) {
    GameObject* parentToUse = (newParent != nullptr) ? newParent : this->parent;
    GameObject* clone = new GameObject(this->name + " (Copy)", parentToUse);
    clone->active = this->active;

    ComponentTransform* srcTrans = GetComponent<ComponentTransform>(ComponentType::TRANSFORM);
    if (srcTrans != nullptr) {
        ComponentTransform* dstTrans = clone->CreateComponent<ComponentTransform>(ComponentType::TRANSFORM);
        dstTrans->position = srcTrans->position + glm::vec3(1.0f, 0.0f, 1.0f);
        dstTrans->rotation = srcTrans->rotation;
        dstTrans->eulerRotation = srcTrans->eulerRotation;
        dstTrans->scale = srcTrans->scale;
    }
    ComponentMaterial* srcMat = GetComponent<ComponentMaterial>(ComponentType::MATERIAL);
    if (srcMat != nullptr) {
        ComponentMaterial* dstMat = clone->CreateComponent<ComponentMaterial>(ComponentType::MATERIAL);
        dstMat->SetTexture(srcMat->GetTexture());
        dstMat->useCheckerTexture = srcMat->useCheckerTexture;
        for (int i = 0; i < 4; ++i) {
            dstMat->colorTint[i] = srcMat->colorTint[i];
        }
    }
    ComponentMesh* srcMesh = GetComponent<ComponentMesh>(ComponentType::MESH);
    if (srcMesh != nullptr) {
        ComponentMesh* dstMesh = clone->CreateComponent<ComponentMesh>(ComponentType::MESH);
        dstMesh->SetResource(srcMesh->GetResource());   // misma malla en memoria, solo sube el contador
        dstMesh->showWireframe = srcMesh->showWireframe;
        dstMesh->showVertexNormals = srcMesh->showVertexNormals;
        dstMesh->showFaceNormals = srcMesh->showFaceNormals;
    }

    for (GameObject* child : this->children) {
        child->Clone(clone);
    }

    return clone;
}
void GameObject::SetParent(GameObject* newParent) {
    if (newParent == parent || newParent == this) return;
    for (GameObject* p = newParent; p != nullptr; p = p->parent) {
        if (p == this) return;
    }

    ComponentTransform* transform = GetComponent<ComponentTransform>(ComponentType::TRANSFORM);
    glm::mat4 oldGlobalMatrix(1.0f);
    if (transform != nullptr) {
        oldGlobalMatrix = transform->GetGlobalMatrix();
    }

    if (parent != nullptr) {
        auto& pChildren = parent->children;
        for (auto it = pChildren.begin(); it != pChildren.end(); ++it) {
            if (*it == this) {
                pChildren.erase(it);
                break;
            }
        }
    }

    parent = newParent;
    if (parent != nullptr) {
        parent->children.push_back(this);
    }

    if (transform != nullptr) {
        transform->SetGlobalMatrix(oldGlobalMatrix);
    }
}

bool GameObject::RayAABBIntersection(const glm::vec3& rayOrigin, const glm::vec3& rayDir, float& outDist) {
    glm::vec3 minAABB, maxAABB;
    if (!GetWorldAABB(minAABB, maxAABB)) return false;

    glm::vec3 invDir = 1.0f / rayDir;
    glm::vec3 t0 = (minAABB - rayOrigin) * invDir;
    glm::vec3 t1 = (maxAABB - rayOrigin) * invDir;

    glm::vec3 tmin = glm::min(t0, t1);
    glm::vec3 tmax = glm::max(t0, t1);

    float tmin_final = glm::max(glm::max(tmin.x, tmin.y), tmin.z);
    float tmax_final = glm::min(glm::min(tmax.x, tmax.y), tmax.z);

    if (tmax_final >= tmin_final && tmax_final >= 0.0f) {
        outDist = tmin_final;
        return true;
    }
    return false;
}