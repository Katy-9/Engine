#include "ModuleScene.h"
#include "Application.h"
#include "ModuleImporter.h"
#include "GameObject.h"
#include "ComponentTransform.h"
#include "ComponentMesh.h"
#include "Log.h"
#include "ModuleCamera3D.h"
#include "ModuleEditor.h"
#include "SceneSerializer.h"
#include <SDL3/SDL.h>
#include "ComponentCamera.h"
#include <glm/gtc/quaternion.hpp>
#include <cstring>
#include <cstdint>

ModuleScene::ModuleScene(Application* app) : Module(app) {}

ModuleScene::~ModuleScene() {}

bool ModuleScene::Init() {
    LOG("Initializing Scene");
    root = new GameObject("Scene Root");

    const char* base = SDL_GetBasePath();
    const std::string basePath = base ? base : "";

    GameObject* street = App->importer->LoadFBX(basePath + "Assets/Resources/Street environment_V01.fbx");

    // Encuadramos toda la escena al arrancar
    if (street != nullptr) {
        selected = street;
        App->camera->Focus();
        selected = nullptr;
    }
    // Cámara de juego por defecto, con la vista inicial del editor
    CreateCamera(root);

    return true;
}

update_status ModuleScene::Update(float dt) {
    gameDt = (playState == PlayState::PLAYING) ? dt * timeScale : 0.0f;
    gameTime += gameDt;
    if (root) {
        root->Update(gameDt);
    }
    return UPDATE_CONTINUE;
}



bool ModuleScene::CleanUp() {
    LOG("Destroying Scene");
    if (root) {
        delete root;
    }
    return true;
}

std::string ModuleScene::GetDefaultScenePath() const {
    const char* base = SDL_GetBasePath();
    return std::string(base ? base : "") + "Assets/Scenes/Scene.json";
}

bool ModuleScene::SaveScene(const std::string& path) {
    if (IsPlaying()) {
        LOG("Stop the game before saving the scene");
        return false;
    }
    const size_t slash = path.find_last_of("/\\");
    if (slash != std::string::npos) SDL_CreateDirectory(path.substr(0, slash).c_str());

    return SceneSerializer::SaveToFile(root, path);
}

bool ModuleScene::LoadScene(const std::string& path) {
    if (IsPlaying()) {
        LOG("Stop the game before loading a scene");
        return false;
    }
    if (!ReplaceScene(SceneSerializer::LoadFromFile(path))) {
        LOG("Scene not loaded, the current one is kept: %s", path.c_str());
        return false;
    }
    LOG("Scene loaded: %s", path.c_str());
    return true;
}

bool ModuleScene::ReplaceScene(GameObject* newRoot) {
    if (newRoot == nullptr) return false;
    selected = nullptr;
    App->editor->OnSceneReplaced();

    delete root;
    root = newRoot;
    return true;
}


void ModuleScene::Play() {
    if (playState == PlayState::PAUSED) {
        playState = PlayState::PLAYING;
        LOG("Game resumed");
        return;
    }
    if (playState == PlayState::PLAYING) return;

    playSnapshot = SceneSerializer::Serialize(root);
    gameTime = 0.0f;
    playState = PlayState::PLAYING;
    LOG("Game started (snapshot: %d bytes)", (int)playSnapshot.size());
}

void ModuleScene::Pause() {
    if (playState == PlayState::PLAYING) {
        playState = PlayState::PAUSED;
        LOG("Game paused at %.2f s", gameTime);
    }
    else if (playState == PlayState::PAUSED) {
        playState = PlayState::PLAYING;
        LOG("Game resumed");
    }
}

void ModuleScene::Stop() {
    if (playState == PlayState::STOPPED) return;

    const uint64_t selectedUID = selected ? selected->uid : 0;

    playState = PlayState::STOPPED;
    gameTime = 0.0f;
    gameDt = 0.0f;

    if (ReplaceScene(SceneSerializer::Deserialize(playSnapshot))) {
        if (selectedUID != 0) selected = root->FindByUID(selectedUID);
        LOG("Game stopped: scene restored");
    }
    else {
        LOG("ERROR: could not restore the scene snapshot, keeping the current scene");
    }
    playSnapshot.clear();
}


void ModuleScene::DestroyGameObject(GameObject* go) {
    if (go == nullptr || go == root) return;
    if (selected == go) {
        selected = nullptr;
    }

    if (go->parent != nullptr) {
        auto& children = go->parent->children;
        for (auto it = children.begin(); it != children.end(); ++it) {
            if (*it == go) {
                children.erase(it);
                break;
            }
        }
    }

    delete go;
}

static ComponentCamera* FindActiveCamera(GameObject* go) {
    if (!go->active) return nullptr;

    ComponentCamera* camera = go->GetComponent<ComponentCamera>(ComponentType::CAMERA);
    if (camera != nullptr && camera->IsActive()) return camera;

    for (GameObject* child : go->children) {
        if (ComponentCamera* found = FindActiveCamera(child)) return found;
    }
    return nullptr;
}

ComponentCamera* ModuleScene::GetMainCamera() const {
    return root ? FindActiveCamera(root) : nullptr;
}

GameObject* ModuleScene::CreateCamera(GameObject* parent) {
    GameObject* go = new GameObject("Camera", parent);

    ComponentTransform* transform = go->CreateComponent<ComponentTransform>(ComponentType::TRANSFORM);
    transform->position = App->camera->Position;
    transform->rotation = glm::quatLookAt(App->camera->Front, App->camera->Up);
    transform->eulerRotation = glm::degrees(glm::eulerAngles(transform->rotation));

    go->CreateComponent<ComponentCamera>(ComponentType::CAMERA);
    return go;
}

// ---------------- Octree ----------------

static void Mix(uint64_t& hash, uint64_t value) {
    hash = (hash ^ value) * 1099511628211ULL;   // FNV-1a
}

static void MixFloat(uint64_t& hash, float value) {
    uint32_t bits;
    std::memcpy(&bits, &value, sizeof(bits));
    Mix(hash, bits);
}

// Resume en 'hash' todo lo que afecta a las cajas del octree. Solo cuentan los GameObjects con una malla
// en su subárbol: así mover una cámara (o un vacío) no obliga a reconstruir el árbol.
static bool HashGameObject(GameObject* go, uint64_t& hash) {
    uint64_t local = 14695981039346656037ULL;
    Mix(local, go->uid);
    Mix(local, go->active ? 1 : 0);
    Mix(local, go->children.size());

    ComponentTransform* transform = go->GetComponent<ComponentTransform>(ComponentType::TRANSFORM);
    if (transform != nullptr) {
        MixFloat(local, transform->position.x); MixFloat(local, transform->position.y); MixFloat(local, transform->position.z);
        MixFloat(local, transform->rotation.x); MixFloat(local, transform->rotation.y);
        MixFloat(local, transform->rotation.z); MixFloat(local, transform->rotation.w);
        MixFloat(local, transform->scale.x); MixFloat(local, transform->scale.y); MixFloat(local, transform->scale.z);
    }

    ComponentMesh* mesh = go->GetComponent<ComponentMesh>(ComponentType::MESH);
    bool hasMesh = (mesh != nullptr && mesh->GetResource() != nullptr);
    if (hasMesh) Mix(local, reinterpret_cast<uintptr_t>(mesh->GetResource()));

    for (GameObject* child : go->children) {
        if (HashGameObject(child, local)) hasMesh = true;
    }

    if (hasMesh) Mix(hash, local);
    return hasMesh;
}

static void CollectOctreeEntries(GameObject* go, std::vector<Octree::Entry>& out) {
    if (!go->active) return;

    Octree::Entry entry;
    entry.go = go;
    if (go->GetMeshWorldAABB(entry.boxMin, entry.boxMax)) out.push_back(entry);

    for (GameObject* child : go->children) CollectOctreeEntries(child, out);
}

void ModuleScene::RefreshOctree() {
    if (root == nullptr) {
        octree.Clear();
        octreeSignature = 0;
        return;
    }

    uint64_t hash = 14695981039346656037ULL;
    HashGameObject(root, hash);
    if (hash == octreeSignature) return;   // nada ha cambiado

    std::vector<Octree::Entry> entries;
    CollectOctreeEntries(root, entries);
    octree.Build(std::move(entries));
    octreeSignature = hash;
}

Octree& ModuleScene::GetOctree() {
    RefreshOctree();   // siempre al día, aunque la escena haya cambiado este mismo frame
    return octree;
}
void ModuleScene::PushUndoSnapshot() {
    if (IsPlaying() || root == nullptr) return;
    undoStack.push_back(SceneSerializer::Serialize(root));
    if (undoStack.size() > kMaxUndoSteps) undoStack.erase(undoStack.begin());
    redoStack.clear();
}

void ModuleScene::Undo() {
    if (undoStack.empty() || IsPlaying()) return;

    const uint64_t selectedUID = selected ? selected->uid : 0;
    redoStack.push_back(SceneSerializer::Serialize(root));
    if (redoStack.size() > kMaxUndoSteps) redoStack.erase(redoStack.begin());

    std::string snapshot = undoStack.back();
    undoStack.pop_back();

    if (ReplaceScene(SceneSerializer::Deserialize(snapshot))) {
        if (selectedUID != 0) selected = root->FindByUID(selectedUID);
        LOG("Undo applied");
    }
}

void ModuleScene::Redo() {
    if (redoStack.empty() || IsPlaying()) return;

    const uint64_t selectedUID = selected ? selected->uid : 0;
    undoStack.push_back(SceneSerializer::Serialize(root));
    if (undoStack.size() > kMaxUndoSteps) undoStack.erase(undoStack.begin());

    std::string snapshot = redoStack.back();
    redoStack.pop_back();

    if (ReplaceScene(SceneSerializer::Deserialize(snapshot))) {
        if (selectedUID != 0) selected = root->FindByUID(selectedUID);
        LOG("Redo applied");
    }
}