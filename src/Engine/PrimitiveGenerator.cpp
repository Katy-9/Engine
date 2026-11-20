#include "PrimitiveGenerator.h"
#include "GameObject.h"
#include "ComponentTransform.h"
#include "ComponentMesh.h"
#include "ComponentMaterial.h"
#include "ResourceMesh.h"
#include "ModuleResources.h"
#include "Application.h"
extern Application* App;
#include <cmath>
#include <cstdlib>
#include <vector>

#ifndef M_PI
#define M_PI 3.14159265358979323846
#endif

namespace PrimitiveGenerator {

    // Función auxiliar interna para preparar un GameObject nuevo con todos sus componentes
    GameObject* CreateBasePrimitive(const char* name, GameObject* parent) {
        GameObject* go = new GameObject(name, parent);
        go->CreateComponent<ComponentTransform>(ComponentType::TRANSFORM);
        go->CreateComponent<ComponentMaterial>(ComponentType::MATERIAL);
        go->CreateComponent<ComponentMesh>(ComponentType::MESH);
        return go;
    }

    // Las primitivas del mismo tipo comparten la misma malla en memoria
    static ResourceMesh* GetOrCreateMesh(const std::string& key, bool& needsBuild) {
        ResourceMesh* mesh = App->resources->FindMesh(key);
        needsBuild = (mesh == nullptr);
        if (needsBuild) mesh = App->resources->CreateMesh(key);
        return mesh;
    }

    static GameObject* AssignMesh(GameObject* go, ResourceMesh* mesh) {
        go->GetComponent<ComponentMesh>(ComponentType::MESH)->SetResource(mesh);
        return go;
    }

    GameObject* CreateCube(GameObject* parent) {
        GameObject* go = CreateBasePrimitive("Cube", parent);
        bool build = false;
        ResourceMesh* mesh = GetOrCreateMesh("Primitive:Cube", build);
        if (build) {

        // Los 8 vértices de un cubo. Usamos 24 vértices para mapear bien las texturas (UVs) por cada cara.
        float v[] = {
            // Front face
            -0.5f, -0.5f,  0.5f,  0.0f, 0.0f,
             0.5f, -0.5f,  0.5f,  1.0f, 0.0f,
             0.5f,  0.5f,  0.5f,  1.0f, 1.0f,
            -0.5f,  0.5f,  0.5f,  0.0f, 1.0f,
            // Back face
             0.5f, -0.5f, -0.5f,  0.0f, 0.0f,
            -0.5f, -0.5f, -0.5f,  1.0f, 0.0f,
            -0.5f,  0.5f, -0.5f,  1.0f, 1.0f,
             0.5f,  0.5f, -0.5f,  0.0f, 1.0f,
             // Left face
             -0.5f, -0.5f, -0.5f,  0.0f, 0.0f,
             -0.5f, -0.5f,  0.5f,  1.0f, 0.0f,
             -0.5f,  0.5f,  0.5f,  1.0f, 1.0f,
             -0.5f,  0.5f, -0.5f,  0.0f, 1.0f,
             // Right face
              0.5f, -0.5f,  0.5f,  0.0f, 0.0f,
              0.5f, -0.5f, -0.5f,  1.0f, 0.0f,
              0.5f,  0.5f, -0.5f,  1.0f, 1.0f,
              0.5f,  0.5f,  0.5f,  0.0f, 1.0f,
              // Top face
              -0.5f,  0.5f,  0.5f,  0.0f, 0.0f,
               0.5f,  0.5f,  0.5f,  1.0f, 0.0f,
               0.5f,  0.5f, -0.5f,  1.0f, 1.0f,
              -0.5f,  0.5f, -0.5f,  0.0f, 1.0f,
              // Bottom face
              -0.5f, -0.5f, -0.5f,  0.0f, 0.0f,
               0.5f, -0.5f, -0.5f,  1.0f, 0.0f,
               0.5f, -0.5f,  0.5f,  1.0f, 1.0f,
              -0.5f, -0.5f,  0.5f,  0.0f, 1.0f
        };

        unsigned int ind[] = {
            0,  1,  2,      0,  2,  3,    // Front
            4,  5,  6,      4,  6,  7,    // Back
            8,  9,  10,     8,  10, 11,   // Left
            12, 13, 14,     12, 14, 15,   // Right
            16, 17, 18,     16, 18, 19,   // Top
            20, 21, 22,     20, 22, 23    // Bottom
        };

        for (int i = 0; i < 24; i++) {
            mesh->vertices.push_back({ v[i * 5], v[i * 5 + 1], v[i * 5 + 2], v[i * 5 + 3], v[i * 5 + 4] });
        }
        for (int i = 0; i < 36; i++) {
            mesh->indices.push_back(ind[i]);
        }

        mesh->numVertices = 24;
        mesh->numIndices = 36;
        mesh->GenerateBuffers();
        }
        return AssignMesh(go, mesh);
    }

    GameObject* CreatePyramid(GameObject* parent) {
        GameObject* go = CreateBasePrimitive("Pyramid", parent);
        bool build = false;
        ResourceMesh* mesh = GetOrCreateMesh("Primitive:Pyramid", build);
        if (build) {

        float v[] = {
            // Base
            -0.5f, 0.0f, -0.5f,  0.0f, 0.0f,
             0.5f, 0.0f, -0.5f,  1.0f, 0.0f,
             0.5f, 0.0f,  0.5f,  1.0f, 1.0f,
            -0.5f, 0.0f,  0.5f,  0.0f, 1.0f,
            // Top point (para todas las caras)
             0.0f, 1.0f,  0.0f,  0.5f, 1.0f
        };
        unsigned int ind[] = {
            0, 1, 2,   0, 2, 3, // Base
            0, 4, 1,            // Front
            1, 4, 2,            // Right
            2, 4, 3,            // Back
            3, 4, 0             // Left
        };

        for (int i = 0; i < 5; i++) mesh->vertices.push_back({ v[i * 5], v[i * 5 + 1], v[i * 5 + 2], v[i * 5 + 3], v[i * 5 + 4] });
        for (int i = 0; i < 18; i++) mesh->indices.push_back(ind[i]);

        mesh->numVertices = 5;
        mesh->numIndices = 18;
        mesh->GenerateBuffers();
        }
        return AssignMesh(go, mesh);
    }

    GameObject* CreateSphere(int segments, int rings, GameObject* parent) {
        GameObject* go = CreateBasePrimitive("Sphere", parent);
        bool build = false;
        ResourceMesh* mesh = GetOrCreateMesh("Primitive:Sphere:" + std::to_string(segments) + ":" + std::to_string(rings), build);
        if (build) {

        float radius = 0.5f;
        for (int y = 0; y <= rings; ++y) {
            for (int x = 0; x <= segments; ++x) {
                float xSegment = (float)x / (float)segments;
                float ySegment = (float)y / (float)rings;
                float xPos = radius * std::cos(xSegment * 2.0f * M_PI) * std::sin(ySegment * M_PI);
                float yPos = radius * std::cos(ySegment * M_PI);
                float zPos = radius * std::sin(xSegment * 2.0f * M_PI) * std::sin(ySegment * M_PI);

                mesh->vertices.push_back({ xPos, yPos, zPos, xSegment, ySegment });
            }
        }

        for (int y = 0; y < rings; ++y) {
            for (int x = 0; x < segments; ++x) {
                mesh->indices.push_back((y + 1) * (segments + 1) + x);
                mesh->indices.push_back(y * (segments + 1) + x);
                mesh->indices.push_back(y * (segments + 1) + x + 1);

                mesh->indices.push_back((y + 1) * (segments + 1) + x);
                mesh->indices.push_back(y * (segments + 1) + x + 1);
                mesh->indices.push_back((y + 1) * (segments + 1) + x + 1);
            }
        }
        mesh->numVertices = mesh->vertices.size();
        mesh->numIndices = mesh->indices.size();
        mesh->GenerateBuffers();
        }
        return AssignMesh(go, mesh);
    }

    GameObject* CreateCylinder(int segments, GameObject* parent) {
        GameObject* go = CreateBasePrimitive("Cylinder", parent);
        bool build = false;
        ResourceMesh* mesh = GetOrCreateMesh("Primitive:Cylinder:" + std::to_string(segments), build);
        if (build) {

        float radius = 0.5f;
        float height = 1.0f;

        // 1. Crear los vértices de las paredes
        for (int i = 0; i <= segments; ++i) {
            float theta = (float)i / (float)segments * 2.0f * (float)M_PI;
            float x = radius * std::cos(theta);
            float z = radius * std::sin(theta);
            float u = (float)i / (float)segments;

            // Vértice de arriba y vértice de abajo para la pared lateral
            mesh->vertices.push_back({ x,  height / 2.0f, z, u, 1.0f });
            mesh->vertices.push_back({ x, -height / 2.0f, z, u, 0.0f });
        }

        // Conectar los vértices para hacer las caras laterales
        for (int i = 0; i < segments; ++i) {
            int top1 = i * 2;
            int bot1 = i * 2 + 1;
            int top2 = (i + 1) * 2;
            int bot2 = (i + 1) * 2 + 1;

            mesh->indices.push_back(top1); mesh->indices.push_back(top2); mesh->indices.push_back(bot1);
            mesh->indices.push_back(top2); mesh->indices.push_back(bot2); mesh->indices.push_back(bot1);
        }

        // 2. Crear las tapas (Top y Bottom)
        // Guardamos dónde empiezan los vértices de las tapas en nuestro array
        int topCenterIdx = mesh->vertices.size();
        mesh->vertices.push_back({ 0.0f, height / 2.0f, 0.0f, 0.5f, 0.5f }); // Centro Arriba

        int botCenterIdx = mesh->vertices.size();
        mesh->vertices.push_back({ 0.0f, -height / 2.0f, 0.0f, 0.5f, 0.5f }); // Centro Abajo

        // Guardamos el índice donde empezarán los vértices del borde para las tapas
        int capStartIndex = mesh->vertices.size();

        // Añadimos otra vez los vértices del círculo (esta vez apuntando sus normales hacia arriba/abajo para que la luz reaccione bien, aunque no lo notemos sin shader de luz)
        for (int i = 0; i <= segments; ++i) {
            float theta = (float)i / (float)segments * 2.0f * (float)M_PI;
            float x = radius * std::cos(theta);
            float z = radius * std::sin(theta);

            // Coordenadas UV circulares para las tapas
            float u = 0.5f + 0.5f * std::cos(theta);
            float v = 0.5f + 0.5f * std::sin(theta);

            mesh->vertices.push_back({ x,  height / 2.0f, z, u, v }); // Borde Arriba
            mesh->vertices.push_back({ x, -height / 2.0f, z, u, v }); // Borde Abajo
        }

        // Conectar los triángulos de las tapas ("porciones de pizza")
        for (int i = 0; i < segments; ++i) {
            int currentTop = capStartIndex + (i * 2);
            int currentBot = capStartIndex + (i * 2) + 1;
            int nextTop = capStartIndex + ((i + 1) * 2);
            int nextBot = capStartIndex + ((i + 1) * 2) + 1;

            // Triángulo de la tapa superior
            mesh->indices.push_back(topCenterIdx);
            mesh->indices.push_back(nextTop);
            mesh->indices.push_back(currentTop);

            // Triángulo de la tapa inferior (al revés para que apunte hacia abajo)
            mesh->indices.push_back(botCenterIdx);
            mesh->indices.push_back(currentBot);
            mesh->indices.push_back(nextBot);
        }

        mesh->numVertices = mesh->vertices.size();
        mesh->numIndices = mesh->indices.size();
        mesh->GenerateBuffers();
        }
        return AssignMesh(go, mesh);
    }

    GameObject* CreatePlane(GameObject* parent) {
        GameObject* go = CreateBasePrimitive("Plane", parent);
        bool build = false;
        ResourceMesh* mesh = GetOrCreateMesh("Primitive:Plane", build);
        if (build) {

        // Plano de 1x1 en XZ (normal hacia +Y)
        mesh->vertices = {
            { -0.5f, 0.0f, -0.5f, 0.0f, 0.0f },
            { -0.5f, 0.0f,  0.5f, 0.0f, 1.0f },
            {  0.5f, 0.0f,  0.5f, 1.0f, 1.0f },
            {  0.5f, 0.0f, -0.5f, 1.0f, 0.0f }
        };
        mesh->indices = { 0, 1, 2,   0, 2, 3 };

        mesh->numVertices = (int)mesh->vertices.size();
        mesh->numIndices = (int)mesh->indices.size();
        mesh->GenerateBuffers();
        }
        return AssignMesh(go, mesh);
    }

    GameObject* CreateCone(int segments, GameObject* parent) {
        GameObject* go = CreateBasePrimitive("Cone", parent);
        bool build = false;
        ResourceMesh* mesh = GetOrCreateMesh("Primitive:Cone:" + std::to_string(segments), build);
        if (build) {

        const float radius = 0.5f;
        const float height = 1.0f;

        // Pared lateral: por cada segmento, un vértice de la base y otro en la punta (UVs limpias)
        for (int i = 0; i <= segments; ++i) {
            const float theta = (float)i / (float)segments * 2.0f * (float)M_PI;
            const float u = (float)i / (float)segments;
            mesh->vertices.push_back({ radius * std::cos(theta), 0.0f, radius * std::sin(theta), u, 0.0f });
            mesh->vertices.push_back({ 0.0f, height, 0.0f, u, 1.0f });
        }
        for (int i = 0; i < segments; ++i) {
            mesh->indices.push_back(i * 2);
            mesh->indices.push_back(i * 2 + 1);
            mesh->indices.push_back((i + 1) * 2);
        }

        // Tapa de la base (normal hacia -Y)
        const int center = (int)mesh->vertices.size();
        mesh->vertices.push_back({ 0.0f, 0.0f, 0.0f, 0.5f, 0.5f });
        for (int i = 0; i <= segments; ++i) {
            const float theta = (float)i / (float)segments * 2.0f * (float)M_PI;
            mesh->vertices.push_back({ radius * std::cos(theta), 0.0f, radius * std::sin(theta),
                                       0.5f + 0.5f * std::cos(theta), 0.5f + 0.5f * std::sin(theta) });
        }
        for (int i = 0; i < segments; ++i) {
            mesh->indices.push_back(center);
            mesh->indices.push_back(center + 1 + i);
            mesh->indices.push_back(center + 2 + i);
        }

        mesh->numVertices = (int)mesh->vertices.size();
        mesh->numIndices = (int)mesh->indices.size();
        mesh->GenerateBuffers();
        }
        return AssignMesh(go, mesh);
    }

    ResourceMesh* GetMeshByKey(const std::string& key) {
        if (ResourceMesh* existing = App->resources->FindMesh(key)) return existing;

        std::vector<std::string> parts;
        size_t start = 0;
        while (true) {
            const size_t sep = key.find(':', start);
            parts.push_back(key.substr(start, sep - start));
            if (sep == std::string::npos) break;
            start = sep + 1;
        }
        if (parts.size() < 2 || parts[0] != "Primitive") return nullptr;

        const std::string& shape = parts[1];
        const int a = parts.size() > 2 ? std::atoi(parts[2].c_str()) : 20;
        const int b = parts.size() > 3 ? std::atoi(parts[3].c_str()) : 20;
        if (a <= 0 || b <= 0) return nullptr;

        GameObject* temp = nullptr;
        if (shape == "Cube") temp = CreateCube(nullptr);
        else if (shape == "Pyramid") temp = CreatePyramid(nullptr);
        else if (shape == "Sphere") temp = CreateSphere(a, b, nullptr);
        else if (shape == "Cylinder") temp = CreateCylinder(a, nullptr);
        else if (shape == "Plane") temp = CreatePlane(nullptr);
        else if (shape == "Cone") temp = CreateCone(a, nullptr);
        if (temp == nullptr) return nullptr;

        ResourceMesh* mesh = temp->GetComponent<ComponentMesh>(ComponentType::MESH)->GetResource();
        delete temp;   
        return mesh;
    }
}