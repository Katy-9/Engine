#pragma once
#include "Module.h"
#include "AssetsPanel.h"

class GameObject;

class ModuleEditor : public Module {
public:
    ModuleEditor(Application* app);
    ~ModuleEditor() override;

    bool Init() override;
    update_status PreUpdate(float dt) override;
    update_status Update(float dt) override;
    update_status PostUpdate(float dt) override;
    bool CleanUp() override;
    void OnSceneReplaced();

private:
    update_status DrawMainMenuBar();
    void DrawPlayControls();
    void DrawConsole();
    void DrawHierarchy();
    void DrawHierarchyNode(GameObject* go);
    GameObject* renamingObject = nullptr;
    char renameBuffer[128] = "";
    void DrawAboutWindow();
    void DrawConfiguration();
    void DrawInspector();
    void DrawSceneWindow();
    void DrawStatsWindow();
    void DrawResourcesWindow();

private:
    bool showAboutWindow = false;
    bool showConfigurationWindow = true;
    bool showHierarchy = true;
    bool showInspector = true;
    bool showConsole = true;
    bool showSceneWindow = true;
    bool showResourcesWindow = false;
    AssetsPanel assetsPanel;
    bool showAssetsWindow = true;
    bool showStatsWindow = true;
};