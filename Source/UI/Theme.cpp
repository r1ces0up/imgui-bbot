// Source/UI/Theme.cpp

#include "Theme.h"

#include "../Dependencies/JSON/json.h"

#include <algorithm>
#include <cctype>
#include <cmath>
#include <filesystem>
#include <fstream>

namespace {
    std::filesystem::path GetThemesDir() {
        return std::filesystem::current_path() / "bitchbot_data" / "Themes";
    }

    nlohmann::json ColorToJson(ImU32 Col) {
        const float R = static_cast<float>((Col >> IM_COL32_R_SHIFT) & 0xFFu) / 255.0f;
        const float G = static_cast<float>((Col >> IM_COL32_G_SHIFT) & 0xFFu) / 255.0f;
        const float B = static_cast<float>((Col >> IM_COL32_B_SHIFT) & 0xFFu) / 255.0f;
        return nlohmann::json::array({ R, G, B, "IsRGB" });
    }

    void ReadColor(const nlohmann::json& Obj, const char* Key, ImU32& Out) {
        auto It = Obj.find(Key);
        if (It == Obj.end() || !It->is_array() || It->size() < 3) return;
        if (!(*It)[0].is_number() || !(*It)[1].is_number() || !(*It)[2].is_number()) return;
        const int R = std::clamp(static_cast<int>(std::round((*It)[0].get<float>() * 255.0f)), 0, 255);
        const int G = std::clamp(static_cast<int>(std::round((*It)[1].get<float>() * 255.0f)), 0, 255);
        const int B = std::clamp(static_cast<int>(std::round((*It)[2].get<float>() * 255.0f)), 0, 255);
        Out = IM_COL32(R, G, B, 255);
    }

    nlohmann::json SerializeTheme(const UI::ThemeData& Data) {
        nlohmann::json Root;
        Root["Outline"] = ColorToJson(Data.Outline);
        Root["Accent"] = { { "A", ColorToJson(Data.AccentA) }, { "B", ColorToJson(Data.AccentB) } };
        Root["Unsafe"] = ColorToJson(Data.Unsafe);
        Root["Indev"] = ColorToJson(Data.Indev);
        Root["Blocked"] = ColorToJson(Data.Blocked);
        Root["Contrast"] = {
            { "A", ColorToJson(Data.ContrastA) },
            { "B", ColorToJson(Data.ContrastB) },
            { "C", ColorToJson(Data.ContrastC) },
            { "D", ColorToJson(Data.ContrastD) }
        };
        Root["Text Color"] = {
            { "A", ColorToJson(Data.TextA) },
            { "B", ColorToJson(Data.TextB) }
        };
        Root["Text Stroke"] = {
            { "Enabled", Data.TextStrokeEnabled },
            { "Color", ColorToJson(Data.TextStrokeColor) }
        };
        Root["Tree"] = {
            { "Outline", ColorToJson(Data.TreeOutline) },
            { "Active", ColorToJson(Data.TreeActive) },
            { "Inactive", ColorToJson(Data.TreeInactive) }
        };
        Root["Toggle"] = {
            { "Outline", ColorToJson(Data.ToggleOutline) },
            { "Active", ColorToJson(Data.ToggleActive) },
            { "Inactive", ColorToJson(Data.ToggleInactive) }
        };
        Root["Slider"] = {
            { "Background", ColorToJson(Data.SliderBackground) },
            { "Fill", ColorToJson(Data.SliderFill) }
        };
        Root["Dropdown"] = {
            { "Outline", ColorToJson(Data.DropdownOutline) },
            { "Gradient A", ColorToJson(Data.DropdownGradientA) },
            { "Gradient B", ColorToJson(Data.DropdownGradientB) }
        };
        Root["TextBox"] = {
            { "Outline", ColorToJson(Data.TextBoxOutline) },
            { "Inline", ColorToJson(Data.TextBoxInline) },
            { "Background", ColorToJson(Data.TextBoxBackground) }
        };
        Root["Button"] = {
            { "Outline", ColorToJson(Data.ButtonOutline) },
            { "Gradient A", ColorToJson(Data.ButtonGradientA) },
            { "Gradient B", ColorToJson(Data.ButtonGradientB) }
        };
        Root["Keybind"] = {
            { "Background", ColorToJson(Data.KeybindBackground) }
        };
        return Root;
    }

    UI::ThemeData DeserializeTheme(const nlohmann::json& Root) {
        UI::ThemeData Data = UI::Theme::DefaultData();
        ReadColor(Root, "Outline", Data.Outline);
        ReadColor(Root, "Unsafe", Data.Unsafe);
        ReadColor(Root, "Indev", Data.Indev);
        ReadColor(Root, "Blocked", Data.Blocked);

        if (Root.contains("Accent") && Root["Accent"].is_object()) {
            ReadColor(Root["Accent"], "A", Data.AccentA);
            ReadColor(Root["Accent"], "B", Data.AccentB);
        }
        if (Root.contains("Contrast") && Root["Contrast"].is_object()) {
            const auto& C = Root["Contrast"];
            ReadColor(C, "A", Data.ContrastA);
            ReadColor(C, "B", Data.ContrastB);
            ReadColor(C, "C", Data.ContrastC);
            ReadColor(C, "D", Data.ContrastD);
        }
        if (Root.contains("Text Color") && Root["Text Color"].is_object()) {
            const auto& T = Root["Text Color"];
            ReadColor(T, "A", Data.TextA);
            ReadColor(T, "B", Data.TextB);
        }
        if (Root.contains("Text Stroke") && Root["Text Stroke"].is_object()) {
            const auto& TS = Root["Text Stroke"];
            if (TS.contains("Enabled") && TS["Enabled"].is_boolean())
                Data.TextStrokeEnabled = TS["Enabled"].get<bool>();
            ReadColor(TS, "Color", Data.TextStrokeColor);
        }
        if (Root.contains("Tree") && Root["Tree"].is_object()) {
            const auto& T = Root["Tree"];
            ReadColor(T, "Outline", Data.TreeOutline);
            ReadColor(T, "Active", Data.TreeActive);
            ReadColor(T, "Inactive", Data.TreeInactive);
        }
        if (Root.contains("Toggle") && Root["Toggle"].is_object()) {
            const auto& T = Root["Toggle"];
            ReadColor(T, "Outline", Data.ToggleOutline);
            ReadColor(T, "Active", Data.ToggleActive);
            ReadColor(T, "Inactive", Data.ToggleInactive);
        }
        if (Root.contains("Slider") && Root["Slider"].is_object()) {
            const auto& S = Root["Slider"];
            ReadColor(S, "Background", Data.SliderBackground);
            ReadColor(S, "Fill", Data.SliderFill);
        }
        if (Root.contains("Dropdown") && Root["Dropdown"].is_object()) {
            const auto& D = Root["Dropdown"];
            ReadColor(D, "Outline", Data.DropdownOutline);
            ReadColor(D, "Gradient A", Data.DropdownGradientA);
            ReadColor(D, "Gradient B", Data.DropdownGradientB);
        }
        if (Root.contains("TextBox") && Root["TextBox"].is_object()) {
            const auto& TB = Root["TextBox"];
            ReadColor(TB, "Outline", Data.TextBoxOutline);
            ReadColor(TB, "Inline", Data.TextBoxInline);
            ReadColor(TB, "Background", Data.TextBoxBackground);
        }
        if (Root.contains("Button") && Root["Button"].is_object()) {
            const auto& B = Root["Button"];
            ReadColor(B, "Outline", Data.ButtonOutline);
            ReadColor(B, "Gradient A", Data.ButtonGradientA);
            ReadColor(B, "Gradient B", Data.ButtonGradientB);
        }
        if (Root.contains("Keybind") && Root["Keybind"].is_object()) {
            ReadColor(Root["Keybind"], "Background", Data.KeybindBackground);
        }
        return Data;
    }
}

std::string UI::Theme::SanitizeName(const std::string& Name) {
    std::string Clean;
    Clean.reserve(Name.size());
    for (unsigned char Ch : Name) {
        if (std::isalnum(Ch) || Ch == '_' || Ch == '-' || Ch == ' ') {
            Clean.push_back(static_cast<char>(Ch));
        }
    }
    while (!Clean.empty() && Clean.front() == ' ') Clean.erase(Clean.begin());
    while (!Clean.empty() && Clean.back() == ' ') Clean.pop_back();
    return Clean;
}

ImU32 UI::Theme::ComputeAccentB(ImU32 ColorA) {
    const float R = static_cast<float>((ColorA >> IM_COL32_R_SHIFT) & 0xFFu);
    const float G = static_cast<float>((ColorA >> IM_COL32_G_SHIFT) & 0xFFu);
    const float B = static_cast<float>((ColorA >> IM_COL32_B_SHIFT) & 0xFFu);
    return IM_COL32(
        std::clamp(static_cast<int>(std::round(R * 0.4717f)), 0, 255),
        std::clamp(static_cast<int>(std::round(G * 0.4833f)), 0, 255),
        std::clamp(static_cast<int>(std::round(B * 0.5093f)), 0, 255),
        255
    );
}

UI::ThemeData UI::Theme::DefaultData() {
    ThemeData Data{};
    Data.AccentB = ComputeAccentB(Data.AccentA);
    return Data;
}

void UI::Theme::ResetDefault() {
    Current = DefaultData();
}

void UI::Theme::EnsureDefaultFile() {
    const std::filesystem::path Dir = GetThemesDir();
    std::error_code Err;
    std::filesystem::create_directories(Dir, Err);
    const std::filesystem::path DefaultPath = Dir / "Default.json";
    if (!std::filesystem::exists(DefaultPath, Err)) {
        std::ofstream File(DefaultPath);
        if (File.is_open()) {
            File << SerializeTheme(DefaultData()).dump(4);
        }
    }
}

bool UI::Theme::Save(const std::string& Name) {
    const std::string Safe = SanitizeName(Name);
    if (Safe.empty()) return false;

    const std::filesystem::path Dir = GetThemesDir();
    std::error_code Err;
    std::filesystem::create_directories(Dir, Err);

    std::ofstream File(Dir / (Safe + ".json"));
    if (!File.is_open()) return false;
    File << SerializeTheme(Current).dump(4);
    return true;
}

bool UI::Theme::Load(const std::string& Name) {
    const std::string Safe = SanitizeName(Name);
    if (Safe.empty()) return false;

    const std::filesystem::path Path = GetThemesDir() / (Safe + ".json");
    if (!std::filesystem::exists(Path)) {
        if (Safe == "Default") {
            ResetDefault();
            return true;
        }
        return false;
    }

    std::ifstream File(Path);
    if (!File.is_open()) return false;

    nlohmann::json Data;
    try {
        File >> Data;
    }
    catch (...) {
        return false;
    }

    Current = DeserializeTheme(Data);
    return true;
}

std::vector<std::string> UI::Theme::List() {
    EnsureDefaultFile();
    std::vector<std::string> Result{ "Default" };
    const std::filesystem::path Dir = GetThemesDir();
    std::error_code Err;
    if (!std::filesystem::exists(Dir, Err)) return Result;

    for (const auto& Entry : std::filesystem::directory_iterator(Dir, Err)) {
        if (Entry.is_regular_file() && Entry.path().extension() == ".json") {
            const std::string Stem = Entry.path().stem().string();
            if (Stem != "Default") {
                Result.push_back(Stem);
            }
        }
    }
    std::sort(Result.begin() + 1, Result.end());
    return Result;
}
