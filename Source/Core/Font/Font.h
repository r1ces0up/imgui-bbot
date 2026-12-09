// Source/Core/Font/Font.h

#pragma once

#include "imgui.h"

#include <filesystem>

namespace Font {
    struct FontEntry {
        float Size = 12.0f;
        ImFont* Handle = nullptr;
    };

    inline FontEntry Tahoma{ 12.0f, nullptr };
    inline FontEntry ConsolasBold{ 11.0f, nullptr };
    inline FontEntry Tiny5{ 8.0f, nullptr };
    inline FontEntry TahomaBold{ 9.0f, nullptr };

    /// Resolves the Assets directory path (build-time BBOT_ASSET_DIR, executable dir, or CWD).
    std::filesystem::path GetAssetDir();

    /// Loads all menu and overlay fonts into the given ImGui atlas at the given HiDPI density.
    void LoadIntoAtlas(ImFontAtlas* Atlas, float Density = 1.0f);

    /// Returns the primary menu font (Tahoma 12px) with a safe fallback to ImGui's default font.
    ImFont* GetMenuFont();
}
