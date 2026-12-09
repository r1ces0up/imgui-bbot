// Source/UI/Types.h

#pragma once

#include "imgui.h"

#include <algorithm>
#include <cmath>
#include <cstdint>
#include <string>

namespace UI {
    enum class Side {
        Left,
        Right,
        Fill
    };

    enum class BarButtonsSide {
        Left,
        Right,
        Center
    };

    enum class ColorSide {
        Right,
        Left
    };

    enum class LabelStyle {
        Normal,
        Unsafe,
        Indev,
        Blocked
    };

    enum class PopupKind {
        None,
        Dropdown,
        BarDropdown,
        KeybindMode,
        ColorPicker,
        ColorContext
    };

    struct HSVColor {
        float H = 0.0f;
        float S = 0.0f;
        float V = 1.0f;
        float Transparency = 0.0f; // 0 = opaque, 1 = fully transparent
        bool HasTransparency = false;

        ImU32 ToU32(bool ApplyTransparency = true) const {
            float R = 1.0f, G = 1.0f, B = 1.0f;
            ImGui::ColorConvertHSVtoRGB(H, S, V, R, G, B);
            const float Alpha = (HasTransparency && ApplyTransparency) ? (1.0f - std::clamp(Transparency, 0.0f, 1.0f)) : 1.0f;
            return IM_COL32(
                static_cast<int>(std::round(std::clamp(R, 0.0f, 1.0f) * 255.0f)),
                static_cast<int>(std::round(std::clamp(G, 0.0f, 1.0f) * 255.0f)),
                static_cast<int>(std::round(std::clamp(B, 0.0f, 1.0f) * 255.0f)),
                static_cast<int>(std::round(Alpha * 255.0f))
            );
        }

        static HSVColor FromU32(ImU32 Color, bool HasTrans = false, float Trans = 0.0f) {
            const float R = static_cast<float>((Color >> IM_COL32_R_SHIFT) & 0xFFu) / 255.0f;
            const float G = static_cast<float>((Color >> IM_COL32_G_SHIFT) & 0xFFu) / 255.0f;
            const float B = static_cast<float>((Color >> IM_COL32_B_SHIFT) & 0xFFu) / 255.0f;
            float H = 0.0f, S = 0.0f, V = 0.0f;
            ImGui::ColorConvertRGBtoHSV(R, G, B, H, S, V);
            return HSVColor{ H, S, V, std::clamp(Trans, 0.0f, 1.0f), HasTrans };
        }
    };

    namespace Keys {
        inline bool IsBindableKey(ImGuiKey Key) {
            if (Key >= ImGuiKey_A && Key <= ImGuiKey_Z) return true;
            if (Key >= ImGuiKey_0 && Key <= ImGuiKey_9) return true;
            if (Key >= ImGuiKey_F1 && Key <= ImGuiKey_F12) return true;
            switch (Key) {
                case ImGuiKey_Space:
                case ImGuiKey_Minus:
                case ImGuiKey_Equal:
                case ImGuiKey_KeypadAdd:
                case ImGuiKey_KeypadSubtract:
                case ImGuiKey_Insert:
                case ImGuiKey_Tab:
                case ImGuiKey_Home:
                case ImGuiKey_End:
                case ImGuiKey_Delete:
                case ImGuiKey_LeftAlt:
                case ImGuiKey_RightAlt:
                case ImGuiKey_LeftCtrl:
                case ImGuiKey_RightCtrl:
                case ImGuiKey_LeftShift:
                case ImGuiKey_RightShift:
                case ImGuiKey_CapsLock:
                case ImGuiKey_MouseLeft:
                case ImGuiKey_MouseRight:
                case ImGuiKey_MouseMiddle:
                    return true;
                default:
                    return false;
            }
        }

        inline const char* ShortName(ImGuiKey Key) {
            if (Key == ImGuiKey_None) return "-";
            switch (Key) {
                case ImGuiKey_MouseLeft:      return "M1";
                case ImGuiKey_MouseRight:     return "M2";
                case ImGuiKey_MouseMiddle:    return "M3";
                case ImGuiKey_Insert:         return "INS";
                case ImGuiKey_KeypadAdd:      return "+";
                case ImGuiKey_Minus:
                case ImGuiKey_KeypadSubtract: return "-";
                case ImGuiKey_Equal:          return "=";
                case ImGuiKey_LeftAlt:
                case ImGuiKey_RightAlt:       return "ALT";
                case ImGuiKey_LeftCtrl:
                case ImGuiKey_RightCtrl:      return "CTR";
                case ImGuiKey_LeftShift:
                case ImGuiKey_RightShift:     return "SHF";
                case ImGuiKey_CapsLock:       return "CAP";
                case ImGuiKey_Delete:         return "DEL";
                case ImGuiKey_Space:          return "SPC";
                case ImGuiKey_Tab:            return "TAB";
                case ImGuiKey_Home:           return "HOM";
                case ImGuiKey_End:            return "END";
                case ImGuiKey_0: return "0";
                case ImGuiKey_1: return "1";
                case ImGuiKey_2: return "2";
                case ImGuiKey_3: return "3";
                case ImGuiKey_4: return "4";
                case ImGuiKey_5: return "5";
                case ImGuiKey_6: return "6";
                case ImGuiKey_7: return "7";
                case ImGuiKey_8: return "8";
                case ImGuiKey_9: return "9";
                default:
                    return ImGui::GetKeyName(Key);
            }
        }

        inline std::string SerializeName(ImGuiKey Key) {
            if (Key == ImGuiKey_None) return "";
            const char* Name = ImGui::GetKeyName(Key);
            return Name != nullptr ? std::string(Name) : std::string();
        }

        inline ImGuiKey FromSerializeName(const std::string& Name) {
            if (Name.empty()) return ImGuiKey_None;
            for (int K = ImGuiKey_NamedKey_BEGIN; K < ImGuiKey_NamedKey_END; ++K) {
                const ImGuiKey Key = static_cast<ImGuiKey>(K);
                if (!IsBindableKey(Key)) continue;
                const char* KeyName = ImGui::GetKeyName(Key);
                if (KeyName != nullptr && Name == KeyName)
                    return Key;
            }
            return ImGuiKey_None;
        }
    }
}
