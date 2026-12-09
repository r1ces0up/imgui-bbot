// Source/Core/Texture/Texture.h

#pragma once

#include "imgui.h"

#include <cstddef>

namespace Texture {
    enum class Asset : std::size_t {
        ColorpickerHue2 = 0,
        ColorpickerShadow,
        ColorpickerShadow2,
        ColorpickerTransparency,
        ColorpickerValsat,
        Ellipsis,
        ExpandArrow3,
        FolderIcon,
        Gradient,
        Gradient9,
        MinusIcon,
        PaletteIcon,
        PlusIcon,
        Scrollbar,
        Count
    };

    struct AssetTexture {
        ImTextureID Id = ImTextureID_Invalid;
        int Width = 0;
        int Height = 0;
        unsigned int GlId = 0;
    };

    /// Loads all PNG textures from Assets/ into OpenGL. Call once after creating the GL context.
    bool Init();

    /// Frees all loaded OpenGL textures.
    void Shutdown();

    /// Returns the loaded texture record for the given asset enum.
    const AssetTexture& Get(Asset Id);
}
