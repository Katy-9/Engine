#include "ModuleInput.h"
#include "Application.h"
#include "ModuleImporter.h"
#include "ModuleScene.h"
#include "Log.h"
#include <SDL3/SDL.h>
#include <cctype>
#include <string>

ModuleInput::ModuleInput(Application* app) : Module(app) {}
ModuleInput::~ModuleInput() {}

bool ModuleInput::Init() {
    LOG("Initializing SDL Input");
    return true;
}

update_status ModuleInput::PreUpdate(float dt) {
    mouse_wheel = 0.0f;

    SDL_Event event;
    while (SDL_PollEvent(&event)) {

        for (const SDLEventListener& l : listeners) l(event);

        if (event.type == SDL_EVENT_QUIT) {
            return UPDATE_STOP;
        }

        if (event.type == SDL_EVENT_MOUSE_WHEEL) {
            mouse_wheel += event.wheel.y;
        }

        // --- DRAG AND DROP ---
        if (event.type == SDL_EVENT_DROP_FILE) {
            std::string filePath = event.drop.data;
            const size_t dot = filePath.find_last_of('.');
            std::string extension = (dot != std::string::npos) ? filePath.substr(dot + 1) : "";
            for (char& c : extension) c = static_cast<char>(std::tolower(static_cast<unsigned char>(c)));

            if (extension == "fbx") {
                LOG("FBX file dropped! Loading...");
                App->importer->LoadFBX(filePath);
            }
            else if (extension == "png" || extension == "dds" || extension == "tga" || extension == "jpg" || extension == "jpeg" || extension == "bmp") {
                LOG("Texture dropped! File: %s", filePath.c_str());
                App->importer->LoadTexture(filePath, App->scene->selected);
            }
            else if (extension == "json") {
                LOG("Scene dropped! Loading: %s", filePath.c_str());
                App->scene->LoadScene(filePath);
            }
            else {
                LOG("Dropped file not supported: %s", filePath.c_str());
            }
        }
    }
    return UPDATE_CONTINUE;
}

bool ModuleInput::CleanUp() {
    LOG("Destroying SDL Input");
    return true;
}