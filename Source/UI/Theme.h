// Source/UI/Theme.h

#pragma once

#include "imgui.h"

#include <string>
#include <vector>

namespace UI {
    struct ThemeData {
        ImU32 Black = IM_COL32(0, 0, 0, 255);
        ImU32 White = IM_COL32(255, 255, 255, 255);
        ImU32 Outline = IM_COL32(3, 3, 3, 255);

        ImU32 AccentA = IM_COL32(60, 67, 120, 255);
        ImU32 AccentB = IM_COL32(28, 32, 61, 255);

        ImU32 Unsafe = IM_COL32(245, 240, 121, 255);
        ImU32 Indev = IM_COL32(0, 209, 255, 255);
        ImU32 Blocked = IM_COL32(255, 0, 0, 255);

        ImU32 ContrastA = IM_COL32(23, 28, 41, 255);
        ImU32 ContrastB = IM_COL32(12, 16, 25, 255);
        ImU32 ContrastC = IM_COL32(14, 17, 27, 255);
        ImU32 ContrastD = IM_COL32(6, 9, 15, 255);

        ImU32 TextA = IM_COL32(255, 255, 255, 255);
        ImU32 TextB = IM_COL32(188, 188, 188, 255);

        bool TextStrokeEnabled = true;
        ImU32 TextStrokeColor = IM_COL32(0, 0, 0, 255);

        ImU32 TreeOutline = IM_COL32(3, 3, 3, 255);
        ImU32 TreeActive = IM_COL32(60, 67, 120, 255);
        ImU32 TreeInactive = IM_COL32(3, 3, 3, 255);

        ImU32 ToggleOutline = IM_COL32(3, 3, 3, 255);
        ImU32 ToggleActive = IM_COL32(60, 67, 120, 255);
        ImU32 ToggleInactive = IM_COL32(23, 28, 40, 255);

        ImU32 SliderBackground = IM_COL32(25, 31, 44, 255);
        ImU32 SliderFill = IM_COL32(60, 67, 120, 255);

        ImU32 DropdownOutline = IM_COL32(3, 3, 3, 255);
        ImU32 DropdownGradientA = IM_COL32(23, 28, 41, 255);
        ImU32 DropdownGradientB = IM_COL32(12, 16, 25, 255);

        ImU32 TextBoxOutline = IM_COL32(3, 3, 3, 255);
        ImU32 TextBoxInline = IM_COL32(23, 28, 41, 255);
        ImU32 TextBoxBackground = IM_COL32(12, 16, 25, 255);

        ImU32 ButtonOutline = IM_COL32(3, 3, 3, 255);
        ImU32 ButtonGradientA = IM_COL32(23, 28, 41, 255);
        ImU32 ButtonGradientB = IM_COL32(12, 16, 25, 255);

        ImU32 KeybindBackground = IM_COL32(24, 24, 24, 255);
    };

    namespace Theme {
        inline ThemeData Current{};

        ImU32 ComputeAccentB(ImU32 ColorA);
        ThemeData DefaultData();
        void ResetDefault();
        void EnsureDefaultFile();
        bool Save(const std::string& Name);
        bool Load(const std::string& Name);
        std::vector<std::string> List();
        std::string SanitizeName(const std::string& Name);
    }
}
