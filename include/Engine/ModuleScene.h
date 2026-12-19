#pragma once
#include "Module.h"
#include <string>
#include "Octree.h"
#include <vector>

class GameObject;
class ComponentCamera;

enum class PlayState {
    STOPPED,
    PLAYING,
    PAUSED
};

class ModuleScene : public Module {
public:
    ModuleScene(Application* app);
    ~ModuleScene() override;

    bool Init() override;
    update_status Update(float dt) override;
    bool CleanUp() override;

    GameObject* GetRoot() const { return root; }
    void DestroyGameObject(GameObject* go);
    // Cámara de juego: la primera con ComponentCamera activo (nullptr si no hay ninguna)
    ComponentCamera* GetMainCamera() const;
    // Crea un GameObject con cámara, colocado y orientado como la cámara del editor
    GameObject* CreateCamera(GameObject* parent);
    // Octree de las mallas de la escena. Se reconstruye solo si algo ha cambiado
    Octree& GetOctree();
    GameObject* selected = nullptr;
    void PushUndoSnapshot();
    void Undo();
    void Redo();
    bool CanUndo() const { return !undoStack.empty(); }
    bool CanRedo() const { return !redoStack.empty(); }

    //Guardar / cargar escena (JSON) 
    bool SaveScene(const std::string& path);
    bool LoadScene(const std::string& path);
    std::string GetDefaultScenePath() const;

    //Play / Pause / Stop
    void Play();
    void Pause();
    void Stop();
    PlayState GetPlayState() const { return playState; }
    bool IsPlaying() const { return playState != PlayState::STOPPED; }

    float GetGameTime() const { return gameTime; }
    float GetGameDt() const { return gameDt; }
    float timeScale = 1.0f;

private:
    bool ReplaceScene(GameObject* newRoot);

    void RefreshOctree();

    std::vector<std::string> undoStack;
    std::vector<std::string> redoStack;
    static constexpr size_t kMaxUndoSteps = 50;

    Octree octree;
    uint64_t octreeSignature = 0;

    GameObject* root = nullptr;

    PlayState playState = PlayState::STOPPED;
    std::string playSnapshot;
    float gameTime = 0.0f;
    float gameDt = 0.0f;
};