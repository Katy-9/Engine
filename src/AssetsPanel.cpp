#include "AssetsPanel.h"
#include "Application.h"
#include "ModuleResources.h"
#include "ModuleImporter.h"
#include "ModuleScene.h"
#include "ResourceTexture.h"
#include "GameObject.h"
#include "Log.h"
#include <imgui.h>
#include <algorithm>
#include <cctype>
#include <cstdio>

extern Application* App;
namespace fs = std::filesystem;

namespace {
    enum class AssetKind { Folder, Model, Texture, Scene, Other };

    std::string ToLower(std::string s) {
        std::transform(s.begin(), s.end(), s.begin(), [](unsigned char c) { return (char)std::tolower(c); });
        return s;
    }

    AssetKind KindOf(const fs::path& path, bool isDirectory) {
        if (isDirectory) return AssetKind::Folder;
        const std::string ext = ToLower(path.extension().string());
        if (ext == ".fbx") return AssetKind::Model;
        if (ext == ".png" || ext == ".tga" || ext == ".dds" || ext == ".jpg" || ext == ".jpeg" || ext == ".bmp") return AssetKind::Texture;
        if (ext == ".json") return AssetKind::Scene;
        return AssetKind::Other;
    }

    const char* Tag(AssetKind kind) {
        switch (kind) {
        case AssetKind::Folder:  return "[DIR]";
        case AssetKind::Model:   return "[FBX]";
        case AssetKind::Texture: return "[IMG]";
        case AssetKind::Scene:   return "[SCN]";
        default:                 return "[---]";
        }
    }

    ImVec4 TagColor(AssetKind kind) {
        switch (kind) {
        case AssetKind::Folder:  return ImVec4(1.0f, 0.85f, 0.4f, 1.0f);
        case AssetKind::Model:   return ImVec4(0.5f, 0.8f, 1.0f, 1.0f);
        case AssetKind::Texture: return ImVec4(0.6f, 1.0f, 0.6f, 1.0f);
        case AssetKind::Scene:   return ImVec4(1.0f, 0.6f, 0.9f, 1.0f);
        default:                 return ImVec4(0.6f, 0.6f, 0.6f, 1.0f);
        }
    }

    std::string SizeText(std::uintmax_t bytes) {
        char buffer[32];
        if (bytes >= (1u << 20)) std::snprintf(buffer, sizeof(buffer), "%.1f MB", bytes / (1024.0 * 1024.0));
        else if (bytes >= (1u << 10)) std::snprintf(buffer, sizeof(buffer), "%.0f KB", bytes / 1024.0);
        else std::snprintf(buffer, sizeof(buffer), "%llu B", (unsigned long long)bytes);
        return buffer;
    }
}

void AssetsPanel::Draw(bool* open) {
    if (currentDir.empty()) currentDir = fs::path(App->resources->GetAssetsPath()).parent_path();

    ImGui::Begin("Assets", open);

    // La carpeta cambia por fuera (ficheros arrastrados, borrados...): la releemos cada segundo
    if (ImGui::GetTime() - lastRefresh > 1.0) Refresh();

    DrawBreadcrumb();
    ImGui::Separator();

    const float listWidth = ImGui::GetContentRegionAvail().x * 0.55f;
    ImGui::BeginChild("AssetList", ImVec2(listWidth, 0));
    DrawFileList();
    ImGui::EndChild();

    ImGui::SameLine();
    ImGui::BeginChild("AssetDetails", ImVec2(0, 0));
    DrawDetails();
    ImGui::EndChild();

    DrawDeletePopup();
    ImGui::End();
}

void AssetsPanel::Refresh() {
    lastRefresh = ImGui::GetTime();
    entries.clear();

    std::error_code ec;
    if (!fs::is_directory(currentDir, ec)) currentDir = fs::path(App->resources->GetAssetsPath()).parent_path();
    if (!selected.empty() && !fs::exists(selected, ec)) selected.clear();

    for (const fs::directory_entry& e : fs::directory_iterator(currentDir, ec)) {
        if (e.path().extension() == ".meta") continue;   // los .meta son internos del motor

        Entry entry;
        entry.path = e.path();
        entry.isDirectory = e.is_directory(ec);
        if (!entry.isDirectory) {
            const std::uintmax_t size = fs::file_size(e.path(), ec);
            entry.size = ec ? 0 : size;
        }
        entries.push_back(std::move(entry));
    }

    std::sort(entries.begin(), entries.end(), [](const Entry& a, const Entry& b) {
        if (a.isDirectory != b.isDirectory) return a.isDirectory;   // carpetas primero
        return ToLower(a.path.filename().string()) < ToLower(b.path.filename().string());
        });
}

void AssetsPanel::DrawBreadcrumb() {
    const fs::path root = fs::path(App->resources->GetAssetsPath()).parent_path();
    std::error_code ec;
    const bool atRoot = fs::equivalent(currentDir, root, ec);

    ImGui::BeginDisabled(atRoot);
    if (ImGui::Button("Up")) {
        currentDir = currentDir.parent_path();
        selected.clear();
        Refresh();
    }
    ImGui::EndDisabled();

    // Ruta relativa a Assets, p. ej. "Assets/Resources"
    const fs::path rel = fs::relative(currentDir, root, ec);
    std::string label = "Assets";
    if (!ec && rel != ".") label += "/" + rel.generic_string();

    ImGui::SameLine();
    ImGui::TextUnformatted(label.c_str());
    ImGui::SameLine();
    ImGui::TextDisabled("(drop files here to import)");
}

void AssetsPanel::DrawFileList() {
    if (entries.empty()) ImGui::TextDisabled("(empty folder)");

    fs::path goTo;   // no cambiamos de carpeta dentro del bucle: Refresh() modifica 'entries'

    for (const Entry& entry : entries) {
        const AssetKind kind = KindOf(entry.path, entry.isDirectory);
        const std::string name = entry.path.filename().string();

        ImGui::PushID(name.c_str());
        ImGui::TextColored(TagColor(kind), "%s", Tag(kind));
        ImGui::SameLine();

        if (ImGui::Selectable(name.c_str(), selected == entry.path, ImGuiSelectableFlags_AllowDoubleClick)) {
            selected = entry.path;

            if (ImGui::IsMouseDoubleClicked(ImGuiMouseButton_Left)) {
                if (kind == AssetKind::Folder) {
                    goTo = entry.path;
                }
                else if (kind == AssetKind::Model) {
                    GameObject* go = App->importer->LoadFBX(entry.path.string());
                    if (go != nullptr) App->scene->selected = go;
                }
                else if (kind == AssetKind::Scene) {
                    App->scene->LoadScene(entry.path.string());
                }
            }
        }

        // Una textura se puede arrastrar al Inspector (comparte el formato de la ventana Resources)
        if (kind == AssetKind::Texture && ImGui::BeginDragDropSource()) {
            MetaFile meta(entry.path.string() + ".meta");
            const uint64_t guid = meta.GetUUID("guid");
            ResourceTexture* texture = guid != 0 ? App->resources->LoadTexture(guid) : nullptr;
            if (texture != nullptr) {
                const uint64_t uuid = texture->GetUUID();
                ImGui::SetDragDropPayload("RESOURCE_TEXTURE", &uuid, sizeof(uuid));
                ImGui::Text("%s", name.c_str());
            }
            ImGui::EndDragDropSource();
        }

        if (ImGui::BeginPopupContextItem()) {
            selected = entry.path;
            if (!entry.isDirectory && ImGui::MenuItem("Delete")) {
                pendingDelete = entry.path;
                openDeletePopup = true;
            }
            ImGui::EndPopup();
        }
        ImGui::PopID();
    }

    if (!goTo.empty()) {
        currentDir = goTo;
        selected.clear();
        Refresh();
    }
}

void AssetsPanel::LoadOptionsFor(const fs::path& asset) {
    optionsFor = asset;
    status.clear();

    MetaFile meta(asset.string() + ".meta");
    selectedGuid = meta.GetUUID("guid");

    const AssetKind kind = KindOf(asset, false);
    if (kind == AssetKind::Texture) {
        textureOptions = ReadTextureOptions(meta);
        if (selectedGuid != 0) App->resources->LoadTexture(selectedGuid);   // para la vista previa
    }
    else if (kind == AssetKind::Model) {
        modelOptions = ReadModelOptions(meta);
        selectedMeshCount = meta.GetInt("meshes", 0);
    }
}

void AssetsPanel::DrawDetails() {
    if (selected.empty()) {
        ImGui::TextDisabled("Select a file to see its details.");
        return;
    }

    std::error_code ec;
    const bool isDirectory = fs::is_directory(selected, ec);
    const AssetKind kind = KindOf(selected, isDirectory);

    ImGui::TextWrapped("%s", selected.filename().string().c_str());
    ImGui::TextColored(TagColor(kind), "%s", Tag(kind));
    if (!isDirectory) {
        const std::uintmax_t size = fs::file_size(selected, ec);
        if (!ec) { ImGui::SameLine(); ImGui::TextDisabled("%s", SizeText(size).c_str()); }
    }
    if (kind != AssetKind::Texture && kind != AssetKind::Model) return;

    if (optionsFor != selected) LoadOptionsFor(selected);

    ImGui::Separator();
    if (selectedGuid != 0) ImGui::Text("UUID: %llu", (unsigned long long)selectedGuid);
    else ImGui::TextDisabled("Not imported yet");

    if (kind == AssetKind::Texture) {
        // Vista previa y uso
        const Resource* resource = App->resources->Find(selectedGuid);
        if (resource != nullptr && resource->GetType() == ResourceType::TEXTURE) {
            const ResourceTexture* texture = static_cast<const ResourceTexture*>(resource);
            ImGui::Text("Size: %dx%d", texture->width, texture->height);
            ImGui::Text("GameObjects using it: %u", texture->GetReferenceCount());
            const float side = std::min(140.0f, ImGui::GetContentRegionAvail().x);
            ImGui::Image((ImTextureID)(intptr_t)texture->id, ImVec2(side, side * texture->height / texture->width), ImVec2(0, 1), ImVec2(1, 0));
        }

        ImGui::Separator();
        ImGui::TextUnformatted("Import settings");
        const char* filters[] = { "Nearest", "Linear", "Trilinear (mipmaps)" };
        const char* wraps[] = { "Repeat", "Clamp to edge", "Mirrored repeat" };
        ImGui::Combo("Filtering", &textureOptions.filter, filters, 3);
        ImGui::Combo("Wrapping", &textureOptions.wrap, wraps, 3);
        ImGui::Checkbox("Flip X", &textureOptions.flipX);
        ImGui::SameLine();
        ImGui::Checkbox("Flip Y", &textureOptions.flipY);

        if (ImGui::Button("Apply & Reimport")) {
            MetaFile meta(selected.string() + ".meta");
            WriteTextureOptions(meta, textureOptions);
            meta.Save();
            status = App->importer->ReimportAsset(selected) ? "Reimported" : "Reimport failed";
        }
    }
    else {
        ImGui::Text("Meshes: %d", selectedMeshCount);

        ImGui::Separator();
        ImGui::TextUnformatted("Import settings");
        const char* axes[] = { "Y up (default)", "Z up" };
        ImGui::DragFloat("Global scale", &modelOptions.scale, 0.01f, 0.0001f, 10000.0f, "%.4f");
        ImGui::Combo("Up axis", &modelOptions.upAxis, axes, 2);
        ImGui::Checkbox("Ignore cameras", &modelOptions.ignoreCameras);
        ImGui::Checkbox("Ignore lights", &modelOptions.ignoreLights);

        if (ImGui::Button("Apply & Reimport")) {
            MetaFile meta(selected.string() + ".meta");
            WriteModelOptions(meta, modelOptions);
            meta.Save();
            status = App->importer->ReimportAsset(selected)
                ? "Reimported. Add the model to the scene again to see the changes" : "Reimport failed";
        }
        if (ImGui::Button("Add to scene")) {
            GameObject* go = App->importer->LoadFBX(selected.string());
            if (go != nullptr) App->scene->selected = go;
        }
    }

    ImGui::Separator();
    if (ImGui::Button("Delete")) {
        pendingDelete = selected;
        openDeletePopup = true;
    }
    if (!status.empty()) ImGui::TextWrapped("%s", status.c_str());
}

void AssetsPanel::DrawDeletePopup() {
    if (openDeletePopup) {
        ImGui::OpenPopup("Delete asset?");
        openDeletePopup = false;
    }

    if (ImGui::BeginPopupModal("Delete asset?", nullptr, ImGuiWindowFlags_AlwaysAutoResize)) {
        ImGui::Text("Delete '%s'?", pendingDelete.filename().string().c_str());
        ImGui::TextDisabled("Its .meta and everything generated in Library/ will be deleted too.");

        if (ImGui::Button("Delete", ImVec2(100, 0))) {
            if (App->importer->DeleteAsset(pendingDelete)) {
                if (selected == pendingDelete) selected.clear();
                optionsFor.clear();
                status.clear();
            }
            else {
                status = "Cannot delete: a GameObject in the scene uses it. Remove those GameObjects first.";
            }
            pendingDelete.clear();
            Refresh();
            ImGui::CloseCurrentPopup();
        }
        ImGui::SameLine();
        if (ImGui::Button("Cancel", ImVec2(100, 0))) {
            pendingDelete.clear();
            ImGui::CloseCurrentPopup();
        }
        ImGui::EndPopup();
    }
}