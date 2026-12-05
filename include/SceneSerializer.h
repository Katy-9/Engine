#pragma once
#include <string>

class GameObject;

namespace SceneSerializer {

    constexpr int SCENE_VERSION = 1;

    std::string Serialize(const GameObject* root);

    GameObject* Deserialize(const std::string& json);

    bool SaveToFile(const GameObject* root, const std::string& path);
    GameObject* LoadFromFile(const std::string& path);
}
