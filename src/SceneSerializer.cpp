#include "SceneSerializer.h"
#include "Json.h"
#include "Application.h"
#include "ModuleResources.h"
#include "GameObject.h"
#include "ComponentTransform.h"
#include "ComponentMesh.h"
#include "ComponentMaterial.h"
#include "ResourceMesh.h"
#include "ResourceTexture.h"
#include "PrimitiveGenerator.h"
#include "Log.h"
#include <SDL3/SDL.h>
#include <unordered_map>
#include "ComponentCamera.h"

extern Application* App;

namespace {

    JsonValue ResourceRef(const Resource* resource) {
        if (resource == nullptr) return JsonValue();
        JsonValue ref = JsonValue::Object();
        ref.Set("uuid", JsonValue::UUID(resource->GetUUID()));
        ref.Set("key", resource->GetKey());
        return ref;
    }

    JsonValue SerializeTransform(const ComponentTransform* t) {
        JsonValue c = JsonValue::Object();
        c.Set("type", "Transform");
        c.Set("active", t->IsActive());
        c.Set("position", JsonValue::Vec3(t->position.x, t->position.y, t->position.z));
        c.Set("rotation", JsonValue::Vec4(t->rotation.w, t->rotation.x, t->rotation.y, t->rotation.z));
        c.Set("euler", JsonValue::Vec3(t->eulerRotation.x, t->eulerRotation.y, t->eulerRotation.z));
        c.Set("scale", JsonValue::Vec3(t->scale.x, t->scale.y, t->scale.z));
        return c;
    }

    JsonValue SerializeMesh(const ComponentMesh* m) {
        JsonValue c = JsonValue::Object();
        c.Set("type", "Mesh");
        c.Set("active", m->IsActive());
        c.Set("resource", ResourceRef(m->GetResource()));
        c.Set("wireframe", m->showWireframe);
        c.Set("vertexNormals", m->showVertexNormals);
        c.Set("faceNormals", m->showFaceNormals);
        return c;
    }

    JsonValue SerializeMaterial(const ComponentMaterial* m) {
        JsonValue c = JsonValue::Object();
        c.Set("type", "Material");
        c.Set("active", m->IsActive());
        c.Set("texture", ResourceRef(m->GetTexture()));
        c.Set("tint", JsonValue::Vec4(m->colorTint[0], m->colorTint[1], m->colorTint[2], m->colorTint[3]));
        c.Set("checker", m->useCheckerTexture);
        return c;
    }

    JsonValue SerializeCamera(const ComponentCamera* cam) {
        JsonValue c = JsonValue::Object();
        c.Set("type", "Camera");
        c.Set("active", cam->IsActive());
        c.Set("fov", cam->fov);
        c.Set("near", cam->nearPlane);
        c.Set("far", cam->farPlane);
        c.Set("drawFrustum", cam->drawFrustum);
        return c;
    }

    void SerializeGameObject(const GameObject* go, uint64_t parentUID, JsonValue& list) {
        JsonValue obj = JsonValue::Object();
        obj.Set("uid", JsonValue::UUID(go->uid));
        obj.Set("parent", JsonValue::UUID(parentUID));
        obj.Set("name", go->name);
        obj.Set("active", go->active);

        JsonValue components = JsonValue::Array();
        for (Component* comp : go->components) {
            switch (comp->GetType()) {
            case ComponentType::TRANSFORM: components.Push(SerializeTransform(static_cast<ComponentTransform*>(comp))); break;
            case ComponentType::MESH:      components.Push(SerializeMesh(static_cast<ComponentMesh*>(comp))); break;
            case ComponentType::MATERIAL:  components.Push(SerializeMaterial(static_cast<ComponentMaterial*>(comp))); break;
            case ComponentType::CAMERA:    components.Push(SerializeCamera(static_cast<ComponentCamera*>(comp))); break;
            default: break;   
            }
        }
        obj.Set("components", components);
        list.Push(obj);

        for (GameObject* child : go->children) SerializeGameObject(child, go->uid, list);
    }

    ResourceMesh* ResolveMesh(const JsonValue& ref) {
        if (!ref.IsObject()) return nullptr;
        const uint64_t uuid = ref.Get("uuid").AsUUID();
        const std::string key = ref.Get("key").AsString();

        if (Resource* r = App->resources->Find(uuid)) {
            if (r->GetType() == ResourceType::MESH) return static_cast<ResourceMesh*>(r);
        }
        if (key.rfind("Primitive:", 0) == 0) return PrimitiveGenerator::GetMeshByKey(key);
        if (uuid != 0) return App->resources->LoadMesh(uuid);
        return nullptr;
    }

    ResourceTexture* ResolveTexture(const JsonValue& ref) {
        if (!ref.IsObject()) return nullptr;
        const uint64_t uuid = ref.Get("uuid").AsUUID();
        return uuid != 0 ? App->resources->LoadTexture(uuid) : nullptr;   
    }

    void SetActive(Component* comp, const JsonValue& data) {
        if (data.Get("active").AsBool(true)) comp->Enable();
        else comp->Disable();
    }

    void LoadComponent(GameObject* go, const JsonValue& data) {
        const std::string type = data.Get("type").AsString();

        if (type == "Transform") {
            ComponentTransform* t = go->CreateComponent<ComponentTransform>(ComponentType::TRANSFORM);
            SetActive(t, data);
            float v[4];
            if (data.Get("position").AsFloats(v, 3)) t->position = glm::vec3(v[0], v[1], v[2]);
            if (data.Get("scale").AsFloats(v, 3)) t->scale = glm::vec3(v[0], v[1], v[2]);
            if (data.Get("rotation").AsFloats(v, 4)) t->rotation = glm::quat(v[0], v[1], v[2], v[3]);
            if (data.Get("euler").AsFloats(v, 3)) t->eulerRotation = glm::vec3(v[0], v[1], v[2]);
            else t->eulerRotation = glm::degrees(glm::eulerAngles(t->rotation));
        }
        else if (type == "Mesh") {
            ComponentMesh* m = go->CreateComponent<ComponentMesh>(ComponentType::MESH);
            SetActive(m, data);
            m->showWireframe = data.Get("wireframe").AsBool();
            m->showVertexNormals = data.Get("vertexNormals").AsBool();
            m->showFaceNormals = data.Get("faceNormals").AsBool();

            const JsonValue& ref = data.Get("resource");
            ResourceMesh* mesh = ResolveMesh(ref);
            if (mesh != nullptr) m->SetResource(mesh);
            else if (ref.IsObject()) LOG("Scene: mesh '%s' not found, '%s' will be empty", ref.Get("key").AsString().c_str(), go->name.c_str());
        }
        else if (type == "Material") {
            ComponentMaterial* m = go->CreateComponent<ComponentMaterial>(ComponentType::MATERIAL);
            SetActive(m, data);
            data.Get("tint").AsFloats(m->colorTint, 4);
            m->useCheckerTexture = data.Get("checker").AsBool();

            const JsonValue& ref = data.Get("texture");
            ResourceTexture* texture = ResolveTexture(ref);
            if (texture != nullptr) m->SetTexture(texture);
            else if (ref.IsObject()) LOG("Scene: texture '%s' not found for '%s'", ref.Get("key").AsString().c_str(), go->name.c_str());
        }
        else if (type == "Camera") {
            ComponentCamera* cam = go->CreateComponent<ComponentCamera>(ComponentType::CAMERA);
            SetActive(cam, data);
            cam->fov = data.Get("fov").AsFloat(60.0f);
            cam->nearPlane = data.Get("near").AsFloat(0.3f);
            cam->farPlane = data.Get("far").AsFloat(300.0f);
            cam->drawFrustum = data.Get("drawFrustum").AsBool(true);
        }
        else {
            LOG("Scene: unknown component type '%s' ignored", type.c_str());
        }
    }
}

namespace SceneSerializer {

    std::string Serialize(const GameObject* root) {
        JsonValue scene = JsonValue::Object();
        scene.Set("version", SCENE_VERSION);

        JsonValue list = JsonValue::Array();
        if (root != nullptr) {
            for (GameObject* child : root->children) SerializeGameObject(child, 0, list);
        }
        scene.Set("gameObjects", list);
        return scene.Dump();
    }

    GameObject* Deserialize(const std::string& json) {
        JsonValue scene;
        std::string error;
        if (!JsonValue::Parse(json, scene, &error)) {
            LOG("Scene: invalid JSON: %s", error.c_str());
            return nullptr;
        }
        if (scene.Get("version").AsInt(-1) != SCENE_VERSION) {
            LOG("Scene: unsupported scene version %d", scene.Get("version").AsInt(-1));
            return nullptr;
        }

        const JsonValue& list = scene.Get("gameObjects");
        if (!list.IsArray()) {
            LOG("Scene: 'gameObjects' missing");
            return nullptr;
        }

        GameObject* root = new GameObject("Scene Root");
        std::unordered_map<uint64_t, GameObject*> byUID;

        for (size_t i = 0; i < list.Size(); ++i) {
            const JsonValue& data = list[i];

            GameObject* parent = root;
            const auto it = byUID.find(data.Get("parent").AsUUID());
            if (it != byUID.end()) parent = it->second;

            GameObject* go = new GameObject(data.Get("name").AsString("GameObject"), parent);
            const uint64_t uid = data.Get("uid").AsUUID();
            if (uid != 0 && byUID.count(uid) == 0) go->uid = uid;   
            go->active = data.Get("active").AsBool(true);
            byUID[go->uid] = go;

            const JsonValue& components = data.Get("components");
            for (size_t c = 0; c < components.Size(); ++c) LoadComponent(go, components[c]);
        }

        return root;
    }

    bool SaveToFile(const GameObject* root, const std::string& path) {
        const std::string json = Serialize(root);
        if (!SDL_SaveFile(path.c_str(), json.data(), json.size())) {
            LOG("Scene: could not save %s (%s)", path.c_str(), SDL_GetError());
            return false;
        }
        LOG("Scene saved: %s", path.c_str());
        return true;
    }

    GameObject* LoadFromFile(const std::string& path) {
        size_t size = 0;
        char* data = static_cast<char*>(SDL_LoadFile(path.c_str(), &size));
        if (data == nullptr) {
            LOG("Scene: could not open %s (%s)", path.c_str(), SDL_GetError());
            return nullptr;
        }
        const std::string json(data, size);
        SDL_free(data);
        return Deserialize(json);
    }
}
