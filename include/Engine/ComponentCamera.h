#pragma once
#include "Component.h"
#include <glm/glm.hpp>

class ComponentCamera : public Component {
public:
    ComponentCamera(GameObject* owner) : Component(owner, ComponentType::CAMERA) {}

    // La vista es la inversa de la posición y rotación del GameObject (sin escala). Mira hacia su -Z local
    glm::mat4 GetViewMatrix() const;
    glm::mat4 GetProjectionMatrix(float aspectRatio) const;

public:
    float fov = 60.0f;         // grados, vertical
    float nearPlane = 0.3f;
    float farPlane = 300.0f;
    bool drawFrustum = true;
};