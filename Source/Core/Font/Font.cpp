// Source/Core/Font/Font.cpp

#include "Font.h"

#include "imgui_freetype.h"

#include <SDL3/SDL_filesystem.h>
#include <cstdio>

namespace {
    ImFont* LoadTtfFont(ImFontAtlas* Atlas, const std::filesystem::path& Path, float Size, unsigned int LoaderFlags, float Density) {
        if (!std::filesystem::exists(Path))
            return nullptr;

        ImFontConfig Cfg;
        Cfg.FontLoaderFlags = LoaderFlags;
        Cfg.OversampleH = 1;
        Cfg.OversampleV = 1;
        Cfg.PixelSnapH = true;
        Cfg.RasterizerDensity = Density > 0.0f ? Density : 1.0f;

        return Atlas->AddFontFromFileTTF(Path.string().c_str(), Size, &Cfg);
    }
}

std::filesystem::path Font::GetAssetDir() {
    if (const char* BasePath = SDL_GetBasePath()) {
        std::error_code Err;
        const std::filesystem::path ExeAssets = std::filesystem::path(BasePath) / "Assets";
        if (std::filesystem::exists(ExeAssets, Err))
            return ExeAssets;
    }

#ifdef BBOT_ASSET_DIR
    {
        std::error_code Err;
        std::filesystem::path SourceDir(BBOT_ASSET_DIR);
        if (std::filesystem::exists(SourceDir, Err))
            return SourceDir;
    }
#endif

    return std::filesystem::path("Assets");
}

void Font::LoadIntoAtlas(ImFontAtlas* Atlas, float Density) {
    const std::filesystem::path FontDir = GetAssetDir() / "Fonts";

    Atlas->FontLoader = ImGuiFreeType::GetFontLoader();
    Atlas->FontLoaderFlags = ImGuiFreeTypeLoaderFlags_Monochrome | ImGuiFreeTypeLoaderFlags_MonoHinting;

    const unsigned int PixelFlags = ImGuiFreeTypeLoaderFlags_Monochrome | ImGuiFreeTypeLoaderFlags_MonoHinting;

    Tahoma.Size = 12.0f;
    ConsolasBold.Size = 11.0f;
    Tiny5.Size = 8.0f;
    TahomaBold.Size = 9.0f;

    Tahoma.Handle = LoadTtfFont(Atlas, FontDir / "Tahoma.ttf", Tahoma.Size, PixelFlags, Density);
    ConsolasBold.Handle = LoadTtfFont(Atlas, FontDir / "Consolas Bold.ttf", ConsolasBold.Size, PixelFlags, Density);
    Tiny5.Handle = LoadTtfFont(Atlas, FontDir / "Tiny5.ttf", Tiny5.Size, PixelFlags, Density);
    TahomaBold.Handle = LoadTtfFont(Atlas, FontDir / "Tahoma Bold.ttf", TahomaBold.Size, PixelFlags, Density);

    if (Tahoma.Handle == nullptr) {
        std::fprintf(stderr, "[Font] Tahoma.ttf missing, falling back to embedded font.\n");
        Tahoma.Handle = Atlas->AddFontDefaultBitmap();
    }
    if (ConsolasBold.Handle == nullptr) ConsolasBold.Handle = Tahoma.Handle;
    if (Tiny5.Handle == nullptr) Tiny5.Handle = Tahoma.Handle;
    if (TahomaBold.Handle == nullptr) TahomaBold.Handle = Tahoma.Handle;
}

ImFont* Font::GetMenuFont() {
    return Tahoma.Handle != nullptr ? Tahoma.Handle : ImGui::GetFont();
}
