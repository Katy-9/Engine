#pragma once
#include <vector>
#include <cstdint> // Necesario para uint64_t
#include "Globals.h"
#include <array>

class Module;
class ModuleWindow;
class ModuleRenderer3D;
class ModuleInput;
class ModuleEditor;
class ModuleScene;
class ModuleCamera3D;
class ModuleImporter;
class ModuleResources;

class Application {
public:
    Application();
    ~Application();

    bool Init();
    update_status Update();
    bool CleanUp();

public:
    ModuleWindow* window = nullptr;
    ModuleRenderer3D* renderer3D = nullptr;
    ModuleInput* input = nullptr;
    ModuleEditor* editor = nullptr;
    ModuleScene* scene = nullptr;
	ModuleCamera3D* camera = nullptr;
	ModuleImporter* importer = nullptr;
    ModuleResources* resources = nullptr;

    // Historial de FPS como buffer circular: la muestra más antigua se sobrescribe, sin copiar nada
    static constexpr int FPS_HISTORY_SIZE = 100;
    std::array<float, FPS_HISTORY_SIZE> fps_history{};
    int fps_history_offset = 0;   // donde se escribirá la siguiente muestra

private:
    std::vector<Module*> modules;
    uint64_t lastTime = 0;
    float dt = 0.0f;
};
