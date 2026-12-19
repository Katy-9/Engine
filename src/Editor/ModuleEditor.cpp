#include "ModuleEditor.h"
#include "Application.h"
#include "ModuleWindow.h"
#include "ModuleRenderer3D.h"
#include "ModuleScene.h"
#include "GameObject.h"
#include "ComponentTransform.h"
#include "ComponentMesh.h"
#include "ComponentMaterial.h"
#include "PrimitiveGenerator.h"
#include "Log.h"
#include "ModuleInput.h"
#include <SDL3/SDL.h>
#include <assimp/version.h>
#include <glm/glm.hpp>
#include <cfloat>
#include <cmath>
#include <cstring>
#include "ModuleCamera3D.h"
#include "ModuleResources.h"
#include "ResourceMesh.h"
#include "ResourceTexture.h"
#include "ComponentCamera.h"


#ifdef _WIN32
#define NOMINMAX
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <psapi.h>
#pragma comment(lib, "psapi.lib")
#endif
#include <string>
#include <vector>
#include <cstdio>
#include <imgui.h>
#include <imgui_impl_sdl3.h>
#include <imgui_impl_opengl3.h>
#include <IL/il.h>
#include <glad/glad.h>
#include <algorithm>
#include <cstdint>

#include "ImGuizmo.h"
#include <glm/gtc/type_ptr.hpp>

// --- DATOS DEL PROYECTO ---
static const std::string REPO_URL = "https://github.com/Katy-9/Engine";
static const char* ENGINE_VERSION = "0.1";

static ImGuizmo::OPERATION mCurrentGizmoOperation = ImGuizmo::TRANSLATE;
static ImGuizmo::MODE mCurrentGizmoMode = ImGuizmo::LOCAL;


static bool g_WasUsingGizmo = false;
static bool g_MaximizeViewport = false;
static bool g_PrevMaximizeViewport = false;

// --- MULTISELECCIÓN (Ctrl+Click) ---
static std::vector<GameObject*> g_MultiSelection;

static bool IsMultiSelected(GameObject* go) {
    return std::find(g_MultiSelection.begin(), g_MultiSelection.end(), go) != g_MultiSelection.end();
}
static void ToggleMultiSelection(GameObject* go) {
    if (go == nullptr) return;
    auto it = std::find(g_MultiSelection.begin(), g_MultiSelection.end(), go);
    if (it != g_MultiSelection.end()) g_MultiSelection.erase(it);
    else g_MultiSelection.push_back(go);
}
static void ClearMultiSelection() { g_MultiSelection.clear(); }

struct TeamMember { const char* name; const char* github; };
static const TeamMember TEAM[] = {
    { "Queralt Escutia", "Keral06" },
    { "Sofía Giner", "Katy-9" },
    { "Joel Martínez", "Jowey7" }
};

static void PlaceWindow(float x, float y, float w, float h, ImGuiCond cond = ImGuiCond_FirstUseEver) {
    const ImGuiViewport* vp = ImGui::GetMainViewport();
    const float top = ImGui::GetFrameHeight();
    const float areaW = vp->Size.x;
    const float areaH = vp->Size.y - top;

    ImGui::SetNextWindowPos(ImVec2(vp->Pos.x + x * areaW, vp->Pos.y + top + y * areaH), cond);
    ImGui::SetNextWindowSize(ImVec2(w * areaW, h * areaH), cond);
}

// Para mostrar claves largas: solo el nombre del fichero (y lo que venga detrás, p. ej. "#12")
static std::string ShortName(const std::string& key) {
    const size_t slash = key.find_last_of("/\\");
    return slash == std::string::npos ? key : key.substr(slash + 1);
}

ModuleEditor::ModuleEditor(Application* app) : Module(app) {}
ModuleEditor::~ModuleEditor() {}

bool ModuleEditor::Init() {
    LOG("Initializing ImGui Editor");
    IMGUI_CHECKVERSION();
    ImGui::CreateContext();
    ImGuiIO& io = ImGui::GetIO();
    io.ConfigFlags |= ImGuiConfigFlags_DockingEnable;
    io.ConfigFlags |= ImGuiConfigFlags_NavEnableKeyboard;

    io.ConfigWindowsMoveFromTitleBarOnly = true;

    ImGui::StyleColorsDark();
    ImGui_ImplSDL3_InitForOpenGL(App->window->window, App->renderer3D->context);
    ImGui_ImplOpenGL3_Init("#version 460");

    App->input->AddEventListener([](const SDL_Event& e) { ImGui_ImplSDL3_ProcessEvent(&e); });

    return true;
}

update_status ModuleEditor::PreUpdate(float dt) {
    ImGui_ImplOpenGL3_NewFrame();
    ImGui_ImplSDL3_NewFrame();
    ImGui::NewFrame();
    ImGui::DockSpaceOverViewport(0, ImGui::GetMainViewport());
    ImGuizmo::BeginFrame();

    App->input->uiCapturesMouse = ImGui::GetIO().WantCaptureMouse;
    App->input->uiCapturesKeyboard = ImGui::GetIO().WantTextInput;
    return UPDATE_CONTINUE;
}

update_status ModuleEditor::Update(float dt) {
    update_status ret = DrawMainMenuBar();

    if (showSceneWindow) {
        DrawSceneWindow();
    }
    else {
        g_MaximizeViewport = false;
        g_PrevMaximizeViewport = false;
        g_WasUsingGizmo = false;
        App->camera->isViewportHovered = false;
        App->camera->isUsingGizmo = false;
    }

    // Solo dibujamos los demás paneles si el Viewport NO está maximizado
    if (!g_MaximizeViewport) {
        if (showConsole) DrawConsole();
        if (showHierarchy) DrawHierarchy();
        if (showInspector) DrawInspector();
        if (showConfigurationWindow) DrawConfiguration();
        if (showAssetsWindow) {
            PlaceWindow(0.375f, 0.70f, 0.375f, 0.30f);
            assetsPanel.Draw(&showAssetsWindow);
        }
    }
    if (showStatsWindow) DrawStatsWindow();
    if (showAboutWindow) DrawAboutWindow();

    if (showResourcesWindow) DrawResourcesWindow();

    if (!ImGui::GetIO().WantTextInput) {
        // ESPACIO: Maximizar / Restaurar el Scene Viewport
        if (showSceneWindow && ImGui::IsKeyPressed(ImGuiKey_Space)) {
            g_MaximizeViewport = !g_MaximizeViewport;
        }
        // CTRL + S: guardar la escena (solo fuera de Play)
        if (ImGui::GetIO().KeyCtrl && ImGui::IsKeyPressed(ImGuiKey_S) && !App->scene->IsPlaying()) {
            App->scene->SaveScene(App->scene->GetDefaultScenePath());
        }

        // CTRL + Z deshacer 
        // CTRL + Y (o CTRL + SHIFT + Z) rehacer
        if (ImGui::GetIO().KeyCtrl && !ImGui::GetIO().KeyShift && ImGui::IsKeyPressed(ImGuiKey_Z)) {
            App->scene->Undo();
            ClearMultiSelection();
        }
        if (ImGui::GetIO().KeyCtrl && (ImGui::IsKeyPressed(ImGuiKey_Y) ||
            (ImGui::GetIO().KeyShift && ImGui::IsKeyPressed(ImGuiKey_Z)))) {
            App->scene->Redo();
            ClearMultiSelection();
        }

        if (App->scene->selected != nullptr) {
            if (ImGui::IsKeyPressed(ImGuiKey_F2)) {
                renamingObject = App->scene->selected;
                snprintf(renameBuffer, sizeof(renameBuffer), "%s", renamingObject->name.c_str());
            }
            if (ImGui::IsKeyPressed(ImGuiKey_Delete)) {
                App->scene->PushUndoSnapshot();
                renamingObject = nullptr;
                for (GameObject* extra : g_MultiSelection) App->scene->DestroyGameObject(extra);
                App->scene->DestroyGameObject(App->scene->selected);
                ClearMultiSelection();
            }
            if (ImGui::GetIO().KeyCtrl && ImGui::IsKeyPressed(ImGuiKey_D)) {
                App->scene->PushUndoSnapshot();
                std::vector<GameObject*> newMulti;
                for (GameObject* extra : g_MultiSelection) newMulti.push_back(extra->Clone());
                GameObject* clonedObj = App->scene->selected->Clone();
                App->scene->selected = clonedObj;
                g_MultiSelection = newMulti;
                LOG("GameObject duplicated: %s", clonedObj->name.c_str());
            }
        }
    }
    return ret;
}

update_status ModuleEditor::PostUpdate(float dt) {
    ImGui::Render();
    ImGui_ImplOpenGL3_RenderDrawData(ImGui::GetDrawData());
    return UPDATE_CONTINUE;
}

bool ModuleEditor::CleanUp() {
    LOG("Destroying ImGui Editor");
    ImGui_ImplOpenGL3_Shutdown();
    ImGui_ImplSDL3_Shutdown();
    ImGui::DestroyContext();
    return true;
}

update_status ModuleEditor::DrawMainMenuBar() {
    update_status ret = UPDATE_CONTINUE;
    if (ImGui::BeginMainMenuBar()) {
        if (ImGui::BeginMenu("File")) {
            const bool editing = !App->scene->IsPlaying();
            if (ImGui::MenuItem("Save Scene", "Ctrl+S", false, editing)) {
                App->scene->SaveScene(App->scene->GetDefaultScenePath());
            }
            if (ImGui::MenuItem("Load Scene", nullptr, false, editing)) {
                App->scene->LoadScene(App->scene->GetDefaultScenePath());
            }
            ImGui::Separator();
            if (ImGui::MenuItem("Exit")) { ret = UPDATE_STOP; }
            ImGui::EndMenu();
        }

        if (ImGui::BeginMenu("GameObject")) {
            if (ImGui::MenuItem("Create Empty")) {
                App->scene->PushUndoSnapshot();
                GameObject* empty = new GameObject("Empty GameObject", App->scene->GetRoot());
                empty->CreateComponent<ComponentTransform>(ComponentType::TRANSFORM);
                App->scene->selected = empty;
            }

            if (ImGui::MenuItem("Camera")) {
                App->scene->PushUndoSnapshot();
                App->scene->selected = App->scene->CreateCamera(App->scene->GetRoot());
            }

            ImGui::Separator();

            if (ImGui::BeginMenu("3D Object")) {
                GameObject* root = App->scene->GetRoot();
                if (ImGui::MenuItem("Cube")) { App->scene->PushUndoSnapshot(); App->scene->selected = PrimitiveGenerator::CreateCube(root); }
                if (ImGui::MenuItem("Sphere")) { App->scene->PushUndoSnapshot(); App->scene->selected = PrimitiveGenerator::CreateSphere(20, 20, root); }
                if (ImGui::MenuItem("Plane")) { App->scene->PushUndoSnapshot(); App->scene->selected = PrimitiveGenerator::CreatePlane(root); }
                if (ImGui::MenuItem("Cone")) { App->scene->PushUndoSnapshot(); App->scene->selected = PrimitiveGenerator::CreateCone(20, root); }
                ImGui::Separator();
                if (ImGui::MenuItem("Pyramid")) { App->scene->PushUndoSnapshot(); App->scene->selected = PrimitiveGenerator::CreatePyramid(root); }
                if (ImGui::MenuItem("Cylinder")) { App->scene->PushUndoSnapshot(); App->scene->selected = PrimitiveGenerator::CreateCylinder(20, root); }
                ImGui::EndMenu();
            }
            ImGui::EndMenu();
        }

        if (ImGui::BeginMenu("View")) {
            ImGui::MenuItem("Scene Viewport", nullptr, &showSceneWindow);
            ImGui::MenuItem("Hierarchy", nullptr, &showHierarchy);
            ImGui::MenuItem("Inspector", nullptr, &showInspector);
            ImGui::MenuItem("Console", nullptr, &showConsole);
            ImGui::MenuItem("Configuration", nullptr, &showConfigurationWindow);
            ImGui::MenuItem("About", nullptr, &showAboutWindow);
            ImGui::MenuItem("Resources", nullptr, &showResourcesWindow);
            ImGui::MenuItem("Assets", nullptr, &showAssetsWindow);
            ImGui::MenuItem("Stats", nullptr, &showStatsWindow);
            ImGui::EndMenu();
        }

        if (ImGui::BeginMenu("Help")) {
            if (ImGui::MenuItem("GitHub Documentation")) SDL_OpenURL((REPO_URL).c_str());
            if (ImGui::MenuItem("Report a bug")) SDL_OpenURL((REPO_URL + "/issues").c_str());
            if (ImGui::MenuItem("Download latest")) SDL_OpenURL((REPO_URL + "/releases").c_str());
            ImGui::Separator();
            if (ImGui::MenuItem("About Kuroko Engine")) showAboutWindow = true;
            ImGui::EndMenu();
        }
        DrawPlayControls();
        ImGui::EndMainMenuBar();
    }
    return ret;
}

void ModuleEditor::DrawPlayControls() {
    const PlayState state = App->scene->GetPlayState();
    const ImVec4 active(0.20f, 0.45f, 0.80f, 1.0f);
    const float buttonsWidth = 180.0f;
    const float centerX = (ImGui::GetWindowWidth() - buttonsWidth) * 0.5f;
    ImGui::SetCursorPosX(std::max(ImGui::GetCursorPosX() + 20.0f, centerX));

    // Play
    if (state == PlayState::PLAYING) ImGui::PushStyleColor(ImGuiCol_Button, active);
    else ImGui::PushStyleColor(ImGuiCol_Button, ImGui::GetStyleColorVec4(ImGuiCol_Button));
    if (ImGui::Button("Play", ImVec2(55, 0))) App->scene->Play();
    ImGui::PopStyleColor();

    // Pause
    ImGui::SameLine();
    ImGui::BeginDisabled(state == PlayState::STOPPED);
    if (state == PlayState::PAUSED) ImGui::PushStyleColor(ImGuiCol_Button, active);
    else ImGui::PushStyleColor(ImGuiCol_Button, ImGui::GetStyleColorVec4(ImGuiCol_Button));
    if (ImGui::Button("Pause", ImVec2(55, 0))) App->scene->Pause();
    ImGui::PopStyleColor();

    // Stop
    ImGui::SameLine();
    if (ImGui::Button("Stop", ImVec2(55, 0))) App->scene->Stop();
    ImGui::EndDisabled();

    ImGui::SameLine();
    if (state == PlayState::PLAYING) ImGui::TextColored(ImVec4(0.4f, 0.9f, 0.4f, 1.0f), "PLAYING %.1fs", App->scene->GetGameTime());
    else if (state == PlayState::PAUSED) ImGui::TextColored(ImVec4(1.0f, 0.8f, 0.3f, 1.0f), "PAUSED %.1fs", App->scene->GetGameTime());
}

void ModuleEditor::OnSceneReplaced() {
    ClearMultiSelection();
    renamingObject = nullptr;
}

void ModuleEditor::DrawSceneWindow() {
    if (g_MaximizeViewport) {
        PlaceWindow(0.00f, 0.00f, 1.00f, 1.00f, ImGuiCond_Always);
    }
    else if (g_PrevMaximizeViewport) {
        PlaceWindow(0.20f, 0.00f, 0.55f, 0.70f, ImGuiCond_Always);
    }
    else {
        PlaceWindow(0.20f, 0.00f, 0.55f, 0.70f, ImGuiCond_FirstUseEver);
    }
    g_PrevMaximizeViewport = g_MaximizeViewport;

    ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding, ImVec2(0.0f, 0.0f));
    ImGui::Begin("Scene Viewport", &showSceneWindow);

    App->camera->isViewportHovered = ImGui::IsWindowHovered();
    ImVec2 viewportSize = ImGui::GetContentRegionAvail();
    const int vpW = (int)viewportSize.x;
    const int vpH = (int)viewportSize.y;

    if (vpW <= 0 || vpH <= 0) {
        g_WasUsingGizmo = false;
        App->camera->isUsingGizmo = false;
        ImGui::End();
        ImGui::PopStyleVar();
        return;
    }

    if (vpW != App->renderer3D->renderWidth || vpH != App->renderer3D->renderHeight) {
        App->renderer3D->CreateFramebuffer(vpW, vpH);
        App->camera->SetAspectRatio((float)vpW / (float)vpH);
    }

    ImVec2 windowPos = ImGui::GetCursorScreenPos();
    if (App->renderer3D->sceneTexture != 0) {
        ImGui::Image((ImTextureID)(intptr_t)App->renderer3D->sceneTexture, viewportSize, ImVec2(0, 1), ImVec2(1, 0));
    }

    // 1. DIBUJAR Y ACTUALIZAR EL GIZMO + CUBO DE VISTAS
    ImGuizmo::SetDrawlist();
    ImGuizmo::SetRect(windowPos.x, windowPos.y, viewportSize.x, viewportSize.y);

    glm::mat4 viewMat = App->camera->GetViewMatrix();
    glm::mat4 projMat = App->camera->GetProjectionMatrix();
    bool isOverGizmo = false;

    if (App->scene->selected != nullptr) {
        ComponentTransform* transform = App->scene->selected->GetComponent<ComponentTransform>(ComponentType::TRANSFORM);
        if (transform != nullptr) {

            if (!ImGui::GetIO().WantTextInput && !ImGui::IsMouseDown(ImGuiMouseButton_Right)) {
                if (ImGui::IsKeyPressed(ImGuiKey_W)) mCurrentGizmoOperation = ImGuizmo::TRANSLATE;
                if (ImGui::IsKeyPressed(ImGuiKey_E)) mCurrentGizmoOperation = ImGuizmo::ROTATE;
                if (ImGui::IsKeyPressed(ImGuiKey_R)) mCurrentGizmoOperation = ImGuizmo::SCALE;
            }

            glm::mat4 globalMat = transform->GetGlobalMatrix();
            glm::mat4 globalMat_before = globalMat;
            // Si mantienes pulsado CTRL, hace "Snap" (va a saltos exactos de 1 unidad o 15 grados)
            bool useSnap = ImGui::GetIO().KeyCtrl;
            float snapValues[3] = { 1.0f, 1.0f, 1.0f };
            if (mCurrentGizmoOperation == ImGuizmo::ROTATE) snapValues[0] = snapValues[1] = snapValues[2] = 15.0f;
            else if (mCurrentGizmoOperation == ImGuizmo::SCALE) snapValues[0] = snapValues[1] = snapValues[2] = 0.5f;

            ImGuizmo::Manipulate(glm::value_ptr(viewMat), glm::value_ptr(projMat),
                mCurrentGizmoOperation, mCurrentGizmoMode, glm::value_ptr(globalMat),
                nullptr, useSnap ? snapValues : nullptr);

            if (ImGuizmo::IsUsing()) {
                // Justo en el primer frame en que agarramos la flecha del Gizmo, guardamos foto para Ctrl+Z
                if (!g_WasUsingGizmo) {
                    App->scene->PushUndoSnapshot();
                }
                glm::vec3 beforePos = glm::vec3(globalMat_before[3]);
                transform->SetGlobalMatrix(globalMat);

                if (mCurrentGizmoOperation == ImGuizmo::TRANSLATE && !g_MultiSelection.empty()) {
                    glm::vec3 delta = glm::vec3(globalMat[3]) - beforePos;
                    for (GameObject* extra : g_MultiSelection) {
                        if (extra == App->scene->selected) continue;
                        ComponentTransform* et = extra->GetComponent<ComponentTransform>(ComponentType::TRANSFORM);
                        if (et) et->position += delta;
                    }
                }
            }
            g_WasUsingGizmo = ImGuizmo::IsUsing();
            isOverGizmo = ImGuizmo::IsOver();
        }
        else {
            g_WasUsingGizmo = false;
        }
    }
    else {
        g_WasUsingGizmo = false;
    }

    // --- CUBO INTERACTIVO 3D ARRIBA A LA DERECHA (ViewManipulate) ---
    ImVec2 viewManipulatePos = ImVec2(windowPos.x + viewportSize.x - 110.0f, windowPos.y + 10.0f);
    glm::mat4 oldView = viewMat;
    glm::mat4 cubeMatrix(1.0f);
    ImGuizmo::ViewManipulate(glm::value_ptr(viewMat), glm::value_ptr(projMat),
        mCurrentGizmoOperation, mCurrentGizmoMode, glm::value_ptr(cubeMatrix),
        10.0f, viewManipulatePos, ImVec2(100.0f, 100.0f), 0x10101010);
    if (viewMat != oldView) {
        // Si el usuario ha girado el cubo de la esquina, actualizamos la cámara
        glm::mat4 invView = glm::inverse(viewMat);
        App->camera->Position = glm::vec3(invView[3]);
        glm::vec3 front = -glm::normalize(glm::vec3(invView[2]));
        App->camera->pitch = glm::clamp(glm::degrees(std::asin(glm::clamp(front.y, -1.0f, 1.0f))), -89.0f, 89.0f);
        App->camera->yaw = glm::degrees(std::atan2(front.z, front.x));
    }

    // --- BARRA DE HERRAMIENTAS FLOTANTE ARRIBA A LA IZQUIERDA ---
    ImGui::SetCursorScreenPos(ImVec2(windowPos.x + 10.0f, windowPos.y + 10.0f));
    ImGui::PushStyleColor(ImGuiCol_Button, ImVec4(0.15f, 0.15f, 0.15f, 0.85f));
    bool isToolbarHovered = false;
    if (ImGui::Button("Move (W)"))   mCurrentGizmoOperation = ImGuizmo::TRANSLATE;
    isToolbarHovered |= ImGui::IsItemHovered();
    ImGui::SameLine();
    if (ImGui::Button("Rotate (E)")) mCurrentGizmoOperation = ImGuizmo::ROTATE;
    isToolbarHovered |= ImGui::IsItemHovered();
    ImGui::SameLine();
    if (ImGui::Button("Scale (R)"))  mCurrentGizmoOperation = ImGuizmo::SCALE;
    isToolbarHovered |= ImGui::IsItemHovered();
    ImGui::SameLine();
    if (ImGui::Button(mCurrentGizmoMode == ImGuizmo::LOCAL ? "Mode: Local" : "Mode: World")) {
        mCurrentGizmoMode = (mCurrentGizmoMode == ImGuizmo::LOCAL) ? ImGuizmo::WORLD : ImGuizmo::LOCAL;
    }
    isToolbarHovered |= ImGui::IsItemHovered();
    ImGui::SameLine();
    if (ImGui::Button(g_MaximizeViewport ? "Restore (Space)" : "Maximize (Space)")) {
        g_MaximizeViewport = !g_MaximizeViewport;
    }
    isToolbarHovered |= ImGui::IsItemHovered() || ImGui::IsAnyItemActive();
    ImGui::PopStyleColor();

    App->camera->isUsingGizmo = ImGuizmo::IsUsing() || ImGuizmo::IsUsingViewManipulate();

    // 2. MOUSE PICKING (Solo si no tocamos el Gizmo ni la barra de botones)
    if (ImGui::IsWindowHovered() && !isToolbarHovered && ImGui::IsMouseClicked(ImGuiMouseButton_Left)
        && !isOverGizmo && !ImGuizmo::IsUsing()
        && !ImGuizmo::IsViewManipulateHovered() && !ImGuizmo::IsUsingViewManipulate()) {

        ImVec2 mousePos = ImGui::GetMousePos();
        float mouseX = mousePos.x - windowPos.x;
        float mouseY = mousePos.y - windowPos.y;

        if (mouseX >= 0 && mouseY >= 0 && mouseX <= viewportSize.x && mouseY <= viewportSize.y) {

            glm::vec3 rayDir = App->camera->ScreenToWorldRay(mouseX, mouseY, viewportSize.x, viewportSize.y);
            glm::vec3 rayOrigin = App->camera->Position;

            // El octree descarta ramas enteras del espacio y devuelve la caja más cercana que corta el rayo
            float closestDist = 0.0f;
            GameObject* closestObj = App->scene->GetOctree().RayCast(rayOrigin, rayDir, closestDist);
            const float drawDist = (closestObj != nullptr) ? closestDist : 150.0f;
            App->renderer3D->SetDebugRay(rayOrigin, rayOrigin + rayDir * drawDist);

            if (ImGui::GetIO().KeyCtrl) {
                if (closestObj != nullptr) {
                    if (App->scene->selected == nullptr) {
                        App->scene->selected = closestObj;
                    }
                    else if (App->scene->selected == closestObj) {
                        App->scene->selected = g_MultiSelection.empty() ? nullptr : g_MultiSelection.front();
                        if (!g_MultiSelection.empty()) g_MultiSelection.erase(g_MultiSelection.begin());
                    }
                    else {
                        ToggleMultiSelection(closestObj);
                    }
                }
            }
            else {
                ClearMultiSelection();
                App->scene->selected = closestObj;
            }

            if (closestObj) {
                LOG("Picked GameObject: %s", closestObj->name.c_str());
            }
        }
    }

    ImGui::End();
    ImGui::PopStyleVar();
}

void ModuleEditor::DrawAboutWindow() {
    ImGui::SetNextWindowPos(ImGui::GetMainViewport()->GetCenter(), ImGuiCond_Appearing, ImVec2(0.5f, 0.5f));
    ImGui::Begin("About Kuroko Engine", &showAboutWindow, ImGuiWindowFlags_AlwaysAutoResize);

    ImGui::Text("Kuroko Engine v%s", ENGINE_VERSION);
    ImGui::Text("Motor 3D desarrollado como proyecto universitario.");
    ImGui::Separator();

    ImGui::Text("Equipo:");
    for (const TeamMember& member : TEAM) {
        ImGui::BulletText("%s (github.com/%s)", member.name, member.github);
    }
    ImGui::Separator();

    ImGui::Text("Librerias usadas:");
    ImGui::BulletText("SDL3");
    ImGui::BulletText("OpenGL (GLAD)");
    ImGui::BulletText("Dear ImGui");
    ImGui::BulletText("Assimp");
    ImGui::BulletText("DevIL");
    ImGui::BulletText("GLM");
    ImGui::Separator();

    ImGui::Text("Licencia MIT");
    ImGui::End();
}

static GameObject* objectToDuplicate = nullptr;
static GameObject* objectToDelete = nullptr;
static GameObject* objectToAddChild = nullptr;

void ModuleEditor::DrawHierarchy() {
    PlaceWindow(0.00f, 0.00f, 0.20f, 0.70f);
    ImGui::Begin("Hierarchy", &showHierarchy);

    if (App->scene != nullptr && App->scene->GetRoot() != nullptr) {
        DrawHierarchyNode(App->scene->GetRoot());
    }

    // Un espacio invisible debajo de los nodos para poder soltar cosas "fuera" de todo
    ImGui::Dummy(ImGui::GetContentRegionAvail());
    if (ImGui::BeginDragDropTarget()) {
        if (const ImGuiPayload* payload = ImGui::AcceptDragDropPayload("GAMEOBJECT_NODE")) {
            GameObject* draggedObj = *(GameObject**)payload->Data;
            if (draggedObj != nullptr && App->scene != nullptr) {
                draggedObj->SetParent(App->scene->GetRoot());
            }
        }
        ImGui::EndDragDropTarget();
    }

    ImGui::End();

    if (objectToAddChild != nullptr) {
        App->scene->PushUndoSnapshot();
        GameObject* child = new GameObject("Empty Child", objectToAddChild);
        child->CreateComponent<ComponentTransform>(ComponentType::TRANSFORM);
        App->scene->selected = child;
        LOG("Created Empty Child inside: %s", objectToAddChild->name.c_str());
        objectToAddChild = nullptr;
    }

    if (objectToDuplicate != nullptr) {
        App->scene->PushUndoSnapshot();
        GameObject* clonedObj = objectToDuplicate->Clone();
        App->scene->selected = clonedObj;
        LOG("GameObject duplicated: %s", clonedObj->name.c_str());
        objectToDuplicate = nullptr;
    }

    if (objectToDelete != nullptr) {
        App->scene->PushUndoSnapshot();
        renamingObject = nullptr;
        App->scene->DestroyGameObject(objectToDelete);
        objectToDelete = nullptr;
    }
}

void ModuleEditor::DrawHierarchyNode(GameObject* go) {
    ImGuiTreeNodeFlags flags = ImGuiTreeNodeFlags_OpenOnArrow;

    if (App->scene->selected == go) flags |= ImGuiTreeNodeFlags_Selected;

    const bool isLeaf = go->children.empty();
    if (isLeaf) flags |= ImGuiTreeNodeFlags_Leaf | ImGuiTreeNodeFlags_NoTreePushOnOpen;

    if (!isLeaf && App->scene->selected != nullptr && App->scene->selected != go) {
        GameObject* parentWalker = App->scene->selected->parent;
        while (parentWalker != nullptr) {
            if (parentWalker == go) {
                ImGui::SetNextItemOpen(true, ImGuiCond_Always);
                break;
            }
            parentWalker = parentWalker->parent;
        }
    }

    bool nodeOpen = ImGui::TreeNodeEx(go, flags, "%s", go->name.c_str());

    // Doble clic para renombrar
    if (ImGui::IsItemHovered() && ImGui::IsMouseDoubleClicked(ImGuiMouseButton_Left)) {
        renamingObject = go;
        snprintf(renameBuffer, sizeof(renameBuffer), "%s", go->name.c_str());
    }
    if (ImGui::IsItemClicked(ImGuiMouseButton_Left) || ImGui::IsItemClicked(ImGuiMouseButton_Right)) {
        if (ImGui::GetIO().KeyCtrl) {
            if (App->scene->selected == nullptr) {
                App->scene->selected = go;
            }
            else if (App->scene->selected == go) {
                App->scene->selected = g_MultiSelection.empty() ? nullptr : g_MultiSelection.front();
                if (!g_MultiSelection.empty()) g_MultiSelection.erase(g_MultiSelection.begin());
            }
            else {
                ToggleMultiSelection(go);
            }
        }
        else {
            ClearMultiSelection();
            App->scene->selected = go;
        }
    }

    if (ImGui::BeginDragDropSource()) {
        ImGui::SetDragDropPayload("GAMEOBJECT_NODE", &go, sizeof(GameObject*));
        ImGui::Text("Mover %s", go->name.c_str());
        ImGui::EndDragDropSource();
    }

    if (ImGui::BeginDragDropTarget()) {
        if (const ImGuiPayload* payload = ImGui::AcceptDragDropPayload("GAMEOBJECT_NODE")) {
            GameObject* draggedObj = *(GameObject**)payload->Data;
            if (draggedObj != nullptr && App->scene != nullptr) {
                App->scene->PushUndoSnapshot();
                draggedObj->SetParent(App->scene->GetRoot());
            }
        }
        ImGui::EndDragDropTarget();
    }

    // Click Derecho -> PopUp Menú Completo
    if (ImGui::BeginPopupContextItem()) {
        App->scene->selected = go;
        if (ImGui::MenuItem("Create Empty Child")) {
            objectToAddChild = go;
        }
        if (ImGui::MenuItem("Rename", "F2")) {
            renamingObject = go;
            snprintf(renameBuffer, sizeof(renameBuffer), "%s", go->name.c_str());
        }
        if (ImGui::MenuItem("Duplicate", "Ctrl+D")) {
            objectToDuplicate = go;
        }
        if (ImGui::MenuItem("Delete", "Del")) {
            objectToDelete = go;
        }

        // Mover Arriba / Abajo en la lista de hijos (Pág. 132 de teoría)
        if (go->parent != nullptr) {
            ImGui::Separator();
            auto& siblings = go->parent->children;
            auto it = std::find(siblings.begin(), siblings.end(), go);
            if (it != siblings.end()) {
                size_t idx = std::distance(siblings.begin(), it);
                if (ImGui::MenuItem("Move Up", nullptr, false, idx > 0)) {
                    std::swap(siblings[idx], siblings[idx - 1]);
                }
                if (ImGui::MenuItem("Move Down", nullptr, false, idx + 1 < siblings.size())) {
                    std::swap(siblings[idx], siblings[idx + 1]);
                }
            }
        }
        ImGui::EndPopup();
    }

    // Cajetín de Input de Texto JUSTO DEBAJO del nodo (antes de los hijos)
    if (renamingObject == go) {
        ImGui::SetKeyboardFocusHere();
        ImGui::SetNextItemWidth(ImGui::GetContentRegionAvail().x - 10.0f);
        if (ImGui::InputText("##RenameInput", renameBuffer, sizeof(renameBuffer), ImGuiInputTextFlags_EnterReturnsTrue | ImGuiInputTextFlags_AutoSelectAll)) {
            if (strlen(renameBuffer) > 0) {
                go->name = renameBuffer;
            }
            renamingObject = nullptr;
        }
        if (ImGui::IsKeyPressed(ImGuiKey_Escape) || (ImGui::IsMouseClicked(ImGuiMouseButton_Left) && !ImGui::IsItemHovered())) {
            renamingObject = nullptr;
        }
    }

    if (nodeOpen && !isLeaf) {
        for (GameObject* child : go->children) {
            DrawHierarchyNode(child);
        }
        ImGui::TreePop();
    }
}

void ModuleEditor::DrawConsole() {
    PlaceWindow(0.00f, 0.70f, showAssetsWindow ? 0.375f : 0.75f, 0.30f);
    ImGui::Begin("Console (Engine Logs)", &showConsole);
    for (const std::string& log : g_EngineLog) {
        ImGui::TextUnformatted(log.c_str());
    }
    if (ImGui::GetScrollY() >= ImGui::GetScrollMaxY())
        ImGui::SetScrollHereY(1.0f);
    ImGui::End();
}

void ModuleEditor::DrawResourcesWindow() {
    ImGui::SetNextWindowPos(ImVec2(300.0f, 200.0f), ImGuiCond_FirstUseEver);
    ImGui::SetNextWindowSize(ImVec2(520.0f, 320.0f), ImGuiCond_FirstUseEver);
    ImGui::Begin("Resources", &showResourcesWindow);

    // Tabla de recursos de un tipo: nombre, UUID y cuántos GameObjects lo usan. Cada fila se puede arrastrar al Inspector
    auto drawTable = [&](ResourceType type, const char* payloadName) {
        if (ImGui::BeginTable("##ResourceTable", 3, ImGuiTableFlags_RowBg | ImGuiTableFlags_Borders | ImGuiTableFlags_ScrollY)) {
            ImGui::TableSetupScrollFreeze(0, 1);
            ImGui::TableSetupColumn("Name", ImGuiTableColumnFlags_WidthStretch);
            ImGui::TableSetupColumn("UUID", ImGuiTableColumnFlags_WidthFixed, 160.0f);
            ImGui::TableSetupColumn("Refs", ImGuiTableColumnFlags_WidthFixed, 40.0f);
            ImGui::TableHeadersRow();

            for (Resource* r : App->resources->GetResources(type)) {
                const std::string name = ShortName(r->GetKey());
                ImGui::TableNextRow();
                ImGui::TableSetColumnIndex(0);

                ImGui::PushID(r);
                ImGui::Selectable(name.c_str(), false, ImGuiSelectableFlags_SpanAllColumns);
                if (ImGui::BeginDragDropSource()) {
                    const uint64_t uuid = r->GetUUID();
                    ImGui::SetDragDropPayload(payloadName, &uuid, sizeof(uuid));
                    ImGui::Text("%s", name.c_str());
                    ImGui::EndDragDropSource();
                }
                ImGui::PopID();

                ImGui::TableSetColumnIndex(1);
                ImGui::Text("%llu", (unsigned long long)r->GetUUID());
                ImGui::TableSetColumnIndex(2);
                ImGui::Text("%u", r->GetReferenceCount());
            }
            ImGui::EndTable();
        }
        };

    if (ImGui::BeginTabBar("ResourceTabs")) {
        if (ImGui::BeginTabItem("Meshes")) {
            drawTable(ResourceType::MESH, "RESOURCE_MESH");
            ImGui::EndTabItem();
        }
        if (ImGui::BeginTabItem("Textures")) {
            drawTable(ResourceType::TEXTURE, "RESOURCE_TEXTURE");
            ImGui::EndTabItem();
        }
        ImGui::EndTabBar();
    }

    ImGui::End();
}

void ModuleEditor::DrawInspector() {
    PlaceWindow(0.75f, 0.00f, 0.25f, 0.55f);
    ImGui::Begin("Inspector", &showInspector);
    GameObject* selectedGameObject = App->scene->selected;

    if (selectedGameObject != nullptr) {
        ImGui::Checkbox("##Active", &selectedGameObject->active);
        ImGui::SameLine();

        char nameBuffer[256];
        snprintf(nameBuffer, sizeof(nameBuffer), "%s", selectedGameObject->name.c_str());
        if (ImGui::InputText("##Name", nameBuffer, 256)) {
            selectedGameObject->name = nameBuffer;
        }

        ImGui::Separator();

        ComponentTransform* transform = selectedGameObject->GetComponent<ComponentTransform>(ComponentType::TRANSFORM);
        if (transform != nullptr) {
            if (ImGui::CollapsingHeader("Transform", ImGuiTreeNodeFlags_DefaultOpen)) {
                bool startedEditing = false;

                ImGui::DragFloat3("Position", &transform->position[0], 0.1f);
                startedEditing |= ImGui::IsItemActivated();

                if (ImGui::DragFloat3("Rotation", &transform->eulerRotation[0], 0.5f)) {
                    transform->UpdateRotationFromEuler();
                }
                startedEditing |= ImGui::IsItemActivated();

                ImGui::DragFloat3("Scale", &transform->scale[0], 0.1f);
                startedEditing |= ImGui::IsItemActivated();

                // Si hemos empezado a arrastrar o escribir en CUALQUIERA de los 3, guardamos para Ctrl+Z
                if (startedEditing) {
                    App->scene->PushUndoSnapshot();
                }
            }
        }

        ComponentMesh* mesh = selectedGameObject->GetComponent<ComponentMesh>(ComponentType::MESH);
        if (mesh != nullptr) {
            if (ImGui::CollapsingHeader("Mesh", ImGuiTreeNodeFlags_DefaultOpen)) {
                ResourceMesh* res = mesh->GetResource();

                // Botón con la malla actual: un clic abre la lista, y también acepta una malla arrastrada desde Resources
                const std::string meshLabel = (res ? ShortName(res->GetKey()) : std::string("None")) + "##MeshPicker";
                if (ImGui::Button(meshLabel.c_str(), ImVec2(ImGui::GetContentRegionAvail().x, 0))) {
                    ImGui::OpenPopup("MeshPickerPopup");
                }
                if (ImGui::BeginDragDropTarget()) {
                    if (const ImGuiPayload* payload = ImGui::AcceptDragDropPayload("RESOURCE_MESH")) {
                        Resource* dropped = App->resources->Find(*(const uint64_t*)payload->Data);
                        if (dropped && dropped->GetType() == ResourceType::MESH) {
                            mesh->SetResource(static_cast<ResourceMesh*>(dropped));
                        }
                    }
                    ImGui::EndDragDropTarget();
                }
                if (ImGui::BeginPopup("MeshPickerPopup")) {
                    for (Resource* r : App->resources->GetResources(ResourceType::MESH)) {
                        ImGui::PushID(r);
                        if (ImGui::Selectable(ShortName(r->GetKey()).c_str(), r == res)) {
                            mesh->SetResource(static_cast<ResourceMesh*>(r));
                        }
                        ImGui::PopID();
                    }
                    ImGui::EndPopup();
                }

                res = mesh->GetResource();   // puede haber cambiado arriba
                if (res != nullptr) {
                    ImGui::Text("UUID: %llu", (unsigned long long)res->GetUUID());
                    ImGui::Text("GameObjects using it: %u", res->GetReferenceCount());
                    ImGui::Text("Vertices: %d", res->numVertices);
                    ImGui::Text("Indices: %d", res->numIndices);
                    ImGui::Text("Triangles: %d", res->numIndices / 3);
                }
                ImGui::Checkbox("Wireframe", &mesh->showWireframe);
                ImGui::Checkbox("Vertex Normals", &mesh->showVertexNormals);
                ImGui::Checkbox("Face Normals", &mesh->showFaceNormals);
            }
        }

        ComponentMaterial* material = selectedGameObject->GetComponent<ComponentMaterial>(ComponentType::MATERIAL);
        if (material != nullptr) {
            if (ImGui::CollapsingHeader("Texture", ImGuiTreeNodeFlags_DefaultOpen)) {
                ResourceTexture* tex = material->GetTexture();

                const std::string texLabel = (tex ? ShortName(tex->GetKey()) : std::string("None")) + "##TexturePicker";
                if (ImGui::Button(texLabel.c_str(), ImVec2(ImGui::GetContentRegionAvail().x, 0))) {
                    ImGui::OpenPopup("TexturePickerPopup");
                }
                if (ImGui::BeginDragDropTarget()) {
                    if (const ImGuiPayload* payload = ImGui::AcceptDragDropPayload("RESOURCE_TEXTURE")) {
                        Resource* dropped = App->resources->Find(*(const uint64_t*)payload->Data);
                        if (dropped && dropped->GetType() == ResourceType::TEXTURE) {
                            material->SetTexture(static_cast<ResourceTexture*>(dropped));
                        }
                    }
                    ImGui::EndDragDropTarget();
                }
                if (ImGui::BeginPopup("TexturePickerPopup")) {
                    if (ImGui::Selectable("None", tex == nullptr)) material->SetTexture(nullptr);
                    for (Resource* r : App->resources->GetResources(ResourceType::TEXTURE)) {
                        ImGui::PushID(r);
                        if (ImGui::Selectable(ShortName(r->GetKey()).c_str(), r == tex)) {
                            material->SetTexture(static_cast<ResourceTexture*>(r));
                        }
                        ImGui::PopID();
                    }
                    ImGui::EndPopup();
                }

                tex = material->GetTexture();   // puede haber cambiado arriba
                if (tex != nullptr) {
                    ImGui::Text("UUID: %llu", (unsigned long long)tex->GetUUID());
                    ImGui::Text("GameObjects using it: %u", tex->GetReferenceCount());
                    ImGui::Text("Size: %dx%d", tex->width, tex->height);
                    ImGui::Image((ImTextureID)(intptr_t)tex->id, ImVec2(128, 128), ImVec2(0, 1), ImVec2(1, 0));
                }
                ImGui::ColorEdit4("Color Tint", material->colorTint);
                ImGui::Checkbox("Use Checker Texture", &material->useCheckerTexture);
            }
        }
        ComponentCamera* camera = selectedGameObject->GetComponent<ComponentCamera>(ComponentType::CAMERA);
        if (camera != nullptr) {
            if (ImGui::CollapsingHeader("Camera", ImGuiTreeNodeFlags_DefaultOpen)) {
                ImGui::SliderFloat("Field of View", &camera->fov, 10.0f, 150.0f, "%.1f deg");
                ImGui::DragFloat("Near Plane", &camera->nearPlane, 0.05f, 0.01f, 1000.0f);
                ImGui::DragFloat("Far Plane", &camera->farPlane, 1.0f, 0.1f, 100000.0f);
                if (camera->farPlane <= camera->nearPlane) camera->farPlane = camera->nearPlane + 0.1f;
                ImGui::Checkbox("Draw Frustum", &camera->drawFrustum);
                ImGui::TextDisabled("%s", camera == App->scene->GetMainCamera()
                    ? "Main camera (used for frustum culling)" : "Secondary camera");
            }
        }

    }
    else {
        ImGui::TextColored(ImVec4(0.5f, 0.5f, 0.5f, 1.0f), "Select a GameObject to inspect.");
    }

    ImGui::End();
}

void ModuleEditor::DrawConfiguration() {
    PlaceWindow(0.75f, 0.55f, 0.25f, 0.45f);
    ImGui::Begin("Configuration", &showConfigurationWindow);

    if (ImGui::CollapsingHeader("Application", ImGuiTreeNodeFlags_DefaultOpen)) {
        ImGui::Text("Kuroko Engine v%s", ENGINE_VERSION);

        const auto& fps = App->fps_history;
        const int latest = (App->fps_history_offset + Application::FPS_HISTORY_SIZE - 1) % Application::FPS_HISTORY_SIZE;
        char title[32];
        snprintf(title, sizeof(title), "Framerate %.1f", fps[latest]);
        ImGui::PlotHistogram("##framerate", fps.data(), (int)fps.size(), App->fps_history_offset, title, 0.0f, FLT_MAX, ImVec2(310, 100));
    }

    if (ImGui::CollapsingHeader("Memory", ImGuiTreeNodeFlags_DefaultOpen)) {
#ifdef _WIN32
        PROCESS_MEMORY_COUNTERS pmc;
        if (GetProcessMemoryInfo(GetCurrentProcess(), &pmc, sizeof(pmc))) {
            ImGui::Text("Working set: %.1f MB", pmc.WorkingSetSize / (1024.0 * 1024.0));
            ImGui::Text("Peak working set: %.1f MB", pmc.PeakWorkingSetSize / (1024.0 * 1024.0));
            ImGui::Text("Pagefile usage: %.1f MB", pmc.PagefileUsage / (1024.0 * 1024.0));
        }
#else
        ImGui::TextUnformatted("Process memory info is only available on Windows");
#endif
        ImGui::Text("System RAM: %d MB", SDL_GetSystemRAM());
    }

    if (ImGui::CollapsingHeader("Hardware", ImGuiTreeNodeFlags_DefaultOpen)) {
        ImGui::Text("CPUs: %d", SDL_GetNumLogicalCPUCores());
        ImGui::Text("GPU: %s", (const char*)glGetString(GL_RENDERER));
        ImGui::Text("Vendor: %s", (const char*)glGetString(GL_VENDOR));
    }

    if (ImGui::CollapsingHeader("Software", ImGuiTreeNodeFlags_DefaultOpen)) {
        const int sdl = SDL_GetVersion();
        const int il = ilGetInteger(IL_VERSION_NUM);   // 180 = 1.8.0
        ImGui::Text("SDL: %d.%d.%d", SDL_VERSIONNUM_MAJOR(sdl), SDL_VERSIONNUM_MINOR(sdl), SDL_VERSIONNUM_MICRO(sdl));
        ImGui::Text("OpenGL: %s", (const char*)glGetString(GL_VERSION));
        ImGui::Text("GLSL: %s", (const char*)glGetString(GL_SHADING_LANGUAGE_VERSION));
        ImGui::Text("DevIL: %d.%d.%d", il / 100, (il / 10) % 10, il % 10);
        ImGui::Text("Assimp: %d.%d.%d", aiGetVersionMajor(), aiGetVersionMinor(), aiGetVersionPatch());
        ImGui::Text("ImGui: %s", ImGui::GetVersion());
        ImGui::Text("GLM: %d.%d.%d", GLM_VERSION_MAJOR, GLM_VERSION_MINOR, GLM_VERSION_PATCH);
    }

    if (ImGui::CollapsingHeader("Window")) {
        ImGui::Text("Size: %d x %d", App->window->width, App->window->height);
        if (ImGui::Checkbox("Fullscreen", &App->window->fullscreen)) {
            App->window->SetFullscreen(App->window->fullscreen);
        }
    }

    if (ImGui::CollapsingHeader("Renderer", ImGuiTreeNodeFlags_DefaultOpen)) {
        if (ImGui::Checkbox("VSync", &App->renderer3D->vsync)) {
            App->renderer3D->SetVSync(App->renderer3D->vsync);
        }
        ImGui::Checkbox("Cull face", &App->renderer3D->cullFace);
        ImGui::Checkbox("Wireframe (all objects)", &App->renderer3D->wireframe);
        ImGui::Separator();
        ImGui::Checkbox("Grid", &App->renderer3D->showGrid);
        ImGui::Checkbox("Axis", &App->renderer3D->showAxis);
        ImGui::Separator();
        ImGui::Checkbox("Frustum culling", &App->renderer3D->frustumCulling);
        ImGui::Checkbox("Cull with editor camera", &App->renderer3D->cullWithEditorCamera);
        ImGui::Checkbox("Show camera frustums", &App->renderer3D->showFrustums);
        ImGui::Text("Objects drawn: %d | culled: %d", App->renderer3D->drawnObjects, App->renderer3D->culledObjects);
        ImGui::Checkbox("Show octree", &App->renderer3D->showOctree);
        ImGui::Checkbox("Show mesh AABBs", &App->renderer3D->showAABBs);
        ImGui::Checkbox("Show debug raycast", &App->renderer3D->showDebugRay);
        if (App->renderer3D->frustumCulling) {
            ImGui::Text("Octree: %d nodes, %d objects", App->renderer3D->octreeNodes, App->renderer3D->octreeObjects);
            ImGui::Text("Frustum tests: %d (%d without octree)", App->renderer3D->octreeTests, App->renderer3D->octreeObjects);
        }

    }

    if (ImGui::CollapsingHeader("Camera")) {
        ImGui::SliderFloat("Move speed", &App->camera->baseSpeed, 1.0f, 200.0f);
        ImGui::SliderFloat("Mouse sensitivity", &App->camera->turnSpeed, 0.05f, 1.0f);
        ImGui::SliderFloat("Field of view", &App->camera->fov, 30.0f, 120.0f);
        ImGui::Text("Position: %.1f, %.1f, %.1f", App->camera->Position.x, App->camera->Position.y, App->camera->Position.z);
    }

    if (ImGui::CollapsingHeader("Input")) {
        float mx, my;
        SDL_GetMouseState(&mx, &my);
        ImGui::Text("Mouse: %.0f, %.0f", mx, my);
        ImGui::Text("Wheel: %.1f", App->input->mouse_wheel);
        ImGui::Text("UI captures mouse: %s", App->input->uiCapturesMouse ? "yes" : "no");
    }

    if (ImGui::CollapsingHeader("Resources")) {
        ImGui::Text("Meshes in memory: %d", (int)App->resources->Count(ResourceType::MESH));
        ImGui::Text("Textures in memory: %d", (int)App->resources->Count(ResourceType::TEXTURE));
    }

    ImGui::End();
}   
static int CountGameObjects(GameObject* go) {
    if (go == nullptr) return 0;
    int count = 1;
    for (GameObject* child : go->children) count += CountGameObjects(child);
    return count;
}

void ModuleEditor::DrawStatsWindow() {
    ImGui::Begin("Stats", &showStatsWindow);

    const int total = CountGameObjects(App->scene->GetRoot());
    ImGui::Text("GameObjects en la escena: %d", total);
    ImGui::Separator();

    ImGui::Text("Frustum Culling");
    ImGui::BulletText("Dibujados: %d", App->renderer3D->drawnObjects);
    ImGui::BulletText("Descartados: %d", App->renderer3D->culledObjects);

    const int culledTotal = App->renderer3D->drawnObjects + App->renderer3D->culledObjects;
    const float ratio = (culledTotal > 0)
        ? (float)App->renderer3D->drawnObjects / (float)culledTotal
        : 1.0f;
    char overlay[32];
    snprintf(overlay, sizeof(overlay), "%d / %d visibles", App->renderer3D->drawnObjects, culledTotal);
    ImGui::ProgressBar(ratio, ImVec2(-1, 0), overlay);

    ImGui::Separator();
    ImGui::Text("Octree");
    ImGui::BulletText("Nodos: %d", App->renderer3D->octreeNodes);
    ImGui::BulletText("Objetos indexados: %d", App->renderer3D->octreeObjects);
    ImGui::BulletText("Tests de caja (ultimo frame): %d", App->renderer3D->octreeTests);

    ImGui::Separator();
    ImGui::Text("Undo / Redo: %s / %s",
        App->scene->CanUndo() ? "disponible" : "vacio",
        App->scene->CanRedo() ? "disponible" : "vacio");

    ImGui::Separator();
    ImGui::Text("Multiseleccion: %d objetos extra", (int)g_MultiSelection.size());

    ImGui::End();
}