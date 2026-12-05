#include "ComponentCamera.h"
#include "GameObject.h"
#include "ComponentTransform.h"
#include <glm/gtc/matrix_transform.hpp>

glm::mat4 ComponentCamera::GetViewMatrix() const {
    const ComponentTransform* transform = owner->GetComponent<ComponentTransform>(ComponentType::TRANSFORM);
    if (transform == nullptr) return glm::mat4(1.0f);

    // Quitamos la escala: solo cuentan la posición y los ejes (normalizados) del objeto
    const glm::mat4 world = transform->GetGlobalMatrix();
    const glm::vec3 position(world[3]);
    const glm::vec3 forward = -glm::normalize(glm::vec3(world[2]));
    const glm::vec3 up = glm::normalize(glm::vec3(world[1]));
    return glm::lookAt(position, position + forward, up);
}

glm::mat4 ComponentCamera::GetProjectionMatrix(float aspectRatio) const {
    return glm::perspective(glm::radians(fov), aspectRatio, nearPlane, farPlane);
}