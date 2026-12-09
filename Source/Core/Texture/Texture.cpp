// Source/Core/Texture/Texture.cpp

#include "Texture.h"

#include "../Font/Font.h"

#include <SDL3/SDL.h>
#include <SDL3/SDL_opengl.h>
#ifndef GL_CLAMP_TO_EDGE
#define GL_CLAMP_TO_EDGE 0x812F
#endif
#include <array>
#include <cstdio>
#include <filesystem>

namespace {
    struct AssetSpec {
        Texture::Asset Id;
        const char* Filename;
        bool NearestFilter;
    };

    constexpr std::array<AssetSpec, static_cast<std::size_t>(Texture::Asset::Count)> Specs = {{
        { Texture::Asset::ColorpickerHue2,         "Colorpicker Hue2.png",         false },
        { Texture::Asset::ColorpickerShadow,       "Colorpicker Shadow.png",       true  },
        { Texture::Asset::ColorpickerShadow2,      "Colorpicker Shadow 2.png",     true  },
        { Texture::Asset::ColorpickerTransparency, "Colorpicker Transparency.png", true  },
        { Texture::Asset::ColorpickerValsat,       "Colorpicker Valsat.png",       false },
        { Texture::Asset::Ellipsis,                "Ellipsis.png",                 true  },
        { Texture::Asset::ExpandArrow3,            "Expand Arrow 3.png",           true  },
        { Texture::Asset::FolderIcon,              "Folder Icon.png",              true  },
        { Texture::Asset::Gradient,                "Gradient.png",                 false },
        { Texture::Asset::Gradient9,               "Gradient 9.png",               false },
        { Texture::Asset::MinusIcon,               "Minus Icon.png",               true  },
        { Texture::Asset::PaletteIcon,             "Palette Icon.png",             true  },
        { Texture::Asset::PlusIcon,                "Plus Icon.png",                true  },
        { Texture::Asset::Scrollbar,               "Scrollbar.png",                true  },
    }};

    std::array<Texture::AssetTexture, static_cast<std::size_t>(Texture::Asset::Count)> Loaded{};

    Texture::AssetTexture LoadPngTexture(const std::filesystem::path& FilePath, bool NearestFilter) {
        Texture::AssetTexture Out{};
        SDL_Surface* Raw = SDL_LoadPNG(FilePath.string().c_str());
        if (Raw == nullptr) {
            std::fprintf(stderr, "[Texture] Failed to load %s: %s\n", FilePath.string().c_str(), SDL_GetError());
            return Out;
        }

        SDL_Surface* Rgba = SDL_ConvertSurface(Raw, SDL_PIXELFORMAT_RGBA32);
        SDL_DestroySurface(Raw);
        if (Rgba == nullptr) {
            std::fprintf(stderr, "[Texture] Failed to convert %s to RGBA32: %s\n", FilePath.string().c_str(), SDL_GetError());
            return Out;
        }

        GLuint TexId = 0;
        glGenTextures(1, &TexId);
        glBindTexture(GL_TEXTURE_2D, TexId);

        const GLint Filter = NearestFilter ? GL_NEAREST : GL_LINEAR;
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, Filter);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, Filter);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);

        glPixelStorei(GL_UNPACK_ALIGNMENT, 1);
        glPixelStorei(GL_UNPACK_ROW_LENGTH, Rgba->pitch / 4);
        glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA, Rgba->w, Rgba->h, 0, GL_RGBA, GL_UNSIGNED_BYTE, Rgba->pixels);
        glPixelStorei(GL_UNPACK_ROW_LENGTH, 0);
        glBindTexture(GL_TEXTURE_2D, 0);

        Out.GlId = TexId;
        Out.Id = static_cast<ImTextureID>(static_cast<uintptr_t>(TexId));
        Out.Width = Rgba->w;
        Out.Height = Rgba->h;

        SDL_DestroySurface(Rgba);
        return Out;
    }
}

bool Texture::Init() {
    const std::filesystem::path AssetDir = Font::GetAssetDir();
    bool AllOk = true;
    for (const auto& Spec : Specs) {
        const std::size_t Index = static_cast<std::size_t>(Spec.Id);
        Loaded[Index] = LoadPngTexture(AssetDir / Spec.Filename, Spec.NearestFilter);
        if (Loaded[Index].GlId == 0)
            AllOk = false;
    }
    return AllOk;
}

void Texture::Shutdown() {
    for (auto& Tex : Loaded) {
        if (Tex.GlId != 0) {
            GLuint GlTex = static_cast<GLuint>(Tex.GlId);
            glDeleteTextures(1, &GlTex);
            Tex = {};
        }
    }
}

const Texture::AssetTexture& Texture::Get(Asset Id) {
    return Loaded[static_cast<std::size_t>(Id)];
}
