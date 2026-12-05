#pragma once
#include <glm/glm.hpp>

// Los 6 planos de una cámara (ax + by + cz + d = 0, con la normal apuntando hacia dentro)
struct Frustum {
    glm::vec4 planes[6] = {};

    // Método de Gribb-Hartmann: los planos salen de las filas de la matriz proyección * vista
    static Frustum FromMatrix(const glm::mat4& viewProj) {
        const glm::vec4 row0(viewProj[0][0], viewProj[1][0], viewProj[2][0], viewProj[3][0]);
        const glm::vec4 row1(viewProj[0][1], viewProj[1][1], viewProj[2][1], viewProj[3][1]);
        const glm::vec4 row2(viewProj[0][2], viewProj[1][2], viewProj[2][2], viewProj[3][2]);
        const glm::vec4 row3(viewProj[0][3], viewProj[1][3], viewProj[2][3], viewProj[3][3]);

        Frustum f;
        f.planes[0] = row3 + row0;   // izquierda
        f.planes[1] = row3 - row0;   // derecha
        f.planes[2] = row3 + row1;   // abajo
        f.planes[3] = row3 - row1;   // arriba
        f.planes[4] = row3 + row2;   // cerca
        f.planes[5] = row3 - row2;   // lejos

        for (glm::vec4& p : f.planes) p /= glm::length(glm::vec3(p));   // normalizamos para medir distancias reales
        return f;
    }

    // false solo si la caja queda completamente fuera de algún plano (test conservador)
    bool Intersects(const glm::vec3& boxMin, const glm::vec3& boxMax) const {
        for (const glm::vec4& p : planes) {
            // Esquina de la caja más adelantada en la dirección de la normal del plano
            const glm::vec3 farthest(p.x >= 0.0f ? boxMax.x : boxMin.x,
                p.y >= 0.0f ? boxMax.y : boxMin.y,
                p.z >= 0.0f ? boxMax.z : boxMin.z);
            if (glm::dot(glm::vec3(p), farthest) + p.w < 0.0f) return false;
        }
        return true;
    }
};