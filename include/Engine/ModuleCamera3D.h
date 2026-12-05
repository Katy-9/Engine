#pragma once
#include "Module.h"
#include <glm/glm.hpp>
#include <glm/gtc/matrix_transform.hpp>

class ModuleCamera3D : public Module {
public:
    void SetAspectRatio(float aspect) { aspectRatio = aspect; }
    float aspectRatio = 1.777f;
    ModuleCamera3D(Application* app);
    virtual ~ModuleCamera3D();

    bool Init() override;
    update_status Update(float dt) override;

    glm::mat4 GetViewMatrix() const;
    glm::mat4 GetProjectionMatrix() const;

    void Focus();

public:
    glm::vec3 Position;
    glm::vec3 Reference;

    glm::vec3 Front;
    glm::vec3 Up;
    glm::vec3 Right;

    float yaw;
    float pitch;

    bool isUsingGizmo = false;
    glm::vec3 ScreenToWorldRay(float mouseX, float mouseY, float screenWidth, float screenHeight) const;

    // Ajustables desde la ventana de configuración
    float baseSpeed = 20.0f;
    float turnSpeed = 0.2f;
    float fov = 60.0f;
    bool isViewportHovered = false;
private:
    void UpdateVectors();
    void Orbit(float dx, float dy, bool start);

    float orbitDistance = 10.0f;
    bool wasOrbiting = false;
    bool fWasDown = false;
};