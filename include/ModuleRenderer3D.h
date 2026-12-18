#pragma once
#include "Module.h"
#include <SDL3/SDL.h>
#include <glm/glm.hpp>
#include "Frustum.h"
#include <unordered_set>
#include <vector>

class GameObject;

class ModuleRenderer3D : public Module {
public:
    ModuleRenderer3D(Application* app);
    ~ModuleRenderer3D() override;

    bool Init() override;
    update_status PreUpdate(float dt) override;
    update_status PostUpdate(float dt) override;
    bool CleanUp() override;

    void CreateFramebuffer(int width, int height);
    unsigned int sceneFBO = 0;
    unsigned int sceneTexture = 0;
    unsigned int sceneRBO = 0;
    int renderWidth = 1280;
    int renderHeight = 720;

public:
    SDL_GLContext context = nullptr;
    unsigned int defaultShaderProgram = 0;
    bool showAABBs = false;
    bool showDebugRay = true;
    bool showGrid = true;
    bool showAxis = true;
    bool vsync = true;
    bool wireframe = false;
    bool cullFace = false;
    // Frustum culling
    bool frustumCulling = true;
    bool cullWithEditorCamera = false;   // false = con la cámara de juego (si no hay ninguna, con la del editor)
    bool showFrustums = true;
    int drawnObjects = 0;
    int culledObjects = 0;
    bool showOctree = false;
    int octreeTests = 0;      // tests de caja del último culling con octree
    int octreeObjects = 0;    // objetos en el octree (lo que costaría comprobarlos uno a uno)
    int octreeNodes = 0;

    void SetVSync(bool enable);
    bool hasDebugRay = false;
    glm::vec3 debugRayOrigin{ 0.0f };
    glm::vec3 debugRayEnd{ 0.0f };

    void SetDebugRay(const glm::vec3& origin, const glm::vec3& end) {
        debugRayOrigin = origin;
        debugRayEnd = end;
        hasDebugRay = true;
    }

private:
    void CreateDebugResources();
    void DrawAABB(const glm::vec3& mn, const glm::vec3& mx, const glm::vec3& color) const;
    void DrawBox(const glm::vec3 corners[8], const glm::vec3& color) const;
    void DrawFrustum(const glm::mat4& viewProj, const glm::vec3& color) const;
    void DrawCameraFrustums(GameObject* go) const;

    Frustum cullFrustum;
    std::unordered_set<const GameObject*> visibleObjects;
    std::vector<GameObject*> visibleList;
    bool hasCullFrustum = false;

    unsigned int debugProgram = 0;
    unsigned int gridVAO = 0, gridVBO = 0;
    unsigned int aabbVAO = 0, aabbVBO = 0;
    int gridVertexCount = 0;
};