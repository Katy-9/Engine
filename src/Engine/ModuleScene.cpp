#include "ModuleScene.h"
#include "Application.h"
#include "ModuleImporter.h"
#include "GameObject.h"
#include "ComponentTransform.h"
#include "ComponentMesh.h"
#include "ComponentMaterial.h"
#include "Log.h"
#include "ModuleCamera3D.h"
#include "ModuleEditor.h"
#include "SceneSerializer.h"
#include <string>
#include <SDL3/SDL.h>

ModuleScene::ModuleScene(Application* app) : Module(app) {}

ModuleScene::~ModuleScene() {}

bool ModuleScene::Init() {
    LOG("Initializing Scene");
    root = new GameObject("Scene Root");

    const char* base = SDL_GetBasePath();
    const std::string basePath = base ? base : "";

    GameObject* street = App->importer->LoadFBX(basePath + "Assets/Resources/Street environment_V01.fbx");

    // Encuadramos toda la escena al arrancar; sin selección para que no salga un contorno gigante
    if (street != nullptr) {
        selected = street;
        App->camera->Focus();
        selected = nullptr;
    }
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