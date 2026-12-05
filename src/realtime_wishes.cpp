#include "realtime.h"
#include "settings.h"
#include <algorithm>
#include <filesystem>
#include <random>

namespace fs = std::filesystem;

void Realtime::assignRandomWishes() {
    if (settings.sceneFilePath.empty()) return;

    // all wish textures in scenefiles/textures
    fs::path textures = fs::path(settings.sceneFilePath).parent_path().parent_path() / "textures";
    std::vector<std::string> wishes;
    if (fs::exists(textures)) {
        for (const fs::directory_entry &e : fs::directory_iterator(textures)) {
            std::string name = e.path().filename().string();
            if (name.rfind("lantern_wish", 0) == 0 && e.path().extension() == ".png")
                wishes.push_back(e.path().string());
        }
    }
    if (wishes.size() < 2) return;
    std::sort(wishes.begin(), wishes.end());

    // each lantern keeps the same wish every run
    std::mt19937 rng(2230);
    for (RenderShapeData &s : m_renderData.shapes) {
        SceneFileMap &tm = s.primitive.material.textureMap;
        if (tm.isUsed && fs::path(tm.filename).filename() == "lantern_wish.png")
            tm.filename = wishes[rng() % wishes.size()];
    }
}