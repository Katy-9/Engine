#pragma once
#include "LibraryFormats.h"
#include <cstdint>
#include <filesystem>
#include <string>
#include <vector>

// Ventana "Assets": explorador de la carpeta Assets con borrado y opciones de importado
class AssetsPanel {
public:
    void Draw(bool* open);

private:
    struct Entry {
        std::filesystem::path path;
        bool isDirectory = false;
        std::uintmax_t size = 0;
    };

    void Refresh();
    void DrawBreadcrumb();
    void DrawFileList();
    void DrawDetails();
    void DrawDeletePopup();
    void LoadOptionsFor(const std::filesystem::path& asset);

    std::filesystem::path currentDir;
    std::filesystem::path selected;
    std::filesystem::path pendingDelete;
    bool openDeletePopup = false;
    std::vector<Entry> entries;
    double lastRefresh = -10.0;
    std::string status;

    // Del asset seleccionado: se leen del .meta al seleccionarlo y se editan antes de pulsar "Apply"
    std::filesystem::path optionsFor;
    uint64_t selectedGuid = 0;
    int selectedMeshCount = 0;
    TextureImportOptions textureOptions;
    ModelImportOptions modelOptions;
};