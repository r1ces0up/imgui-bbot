// Source/UI/Config.cpp

#include "Config.h"

#include "../Dependencies/JSON/json.h"
#include "Library.h"
#include "Theme.h"

#include <algorithm>
#include <filesystem>
#include <fstream>
#include <sstream>

namespace {
    std::filesystem::path GetDataDir() {
        return std::filesystem::current_path() / "bitchbot_data";
    }

    std::filesystem::path GetConfigsDir() {
        return GetDataDir() / "Configs";
    }

    std::filesystem::path GetAutoloadPath() {
        return GetDataDir() / "autoload.txt";
    }

    std::string MakeKey(const std::string& Flag, const std::string& Category) {
        if (Category.empty()) return Flag;
        return Category + "::" + Flag;
    }

    nlohmann::json SerializeColor(const UI::HSVColor& C) {
        return {
            { "H", C.H },
            { "S", C.S },
            { "V", C.V },
            { "HasT", C.HasTransparency },
            { "T", C.Transparency }
        };
    }

    void DeserializeColor(const nlohmann::json& J, UI::ColorPickerElement& Cp) {
        if (!J.is_object()) return;
        UI::HSVColor C = Cp.Value;
        if (J.contains("H") && J["H"].is_number()) C.H = std::clamp(J["H"].get<float>(), 0.0f, 1.0f);
        if (J.contains("S") && J["S"].is_number()) C.S = std::clamp(J["S"].get<float>(), 0.0f, 1.0f);
        if (J.contains("V") && J["V"].is_number()) C.V = std::clamp(J["V"].get<float>(), 0.0f, 1.0f);
        if (Cp.Value.HasTransparency && J.contains("T") && J["T"].is_number()) {
            C.Transparency = std::clamp(J["T"].get<float>(), 0.0f, 1.0f);
        }
        Cp.SetHSV(C, true);
    }

    nlohmann::json BuildConfigJson(const UI::Library& Lib) {
        nlohmann::json Root = nlohmann::json::object();

        for (const auto& Elem : Lib.AllElements) {
            if (!Elem || Elem->Exclude || Elem->Flag.empty()) continue;
            const std::string Key = MakeKey(Elem->Flag, Elem->Category);

            if (auto* Tog = dynamic_cast<const UI::ToggleElement*>(Elem.get())) {
                Root[Key] = { { "Type", "Toggle" }, { "Value", Tog->Value } };
            }
            else if (auto* Exp = dynamic_cast<const UI::ExpandableToggleElement*>(Elem.get())) {
                Root[Key] = { { "Type", "Toggle" }, { "Value", Exp->Value } };
            }
            else if (auto* Sld = dynamic_cast<const UI::SliderElement*>(Elem.get())) {
                Root[Key] = { { "Type", "Slider" }, { "Value", Sld->Value } };
            }
            else if (auto* Drp = dynamic_cast<const UI::DropdownElement*>(Elem.get())) {
                if (Drp->MultiChoice) {
                    Root[Key] = { { "Type", "MultiDropdown" }, { "Value", Drp->SelectedMulti } };
                }
                else {
                    Root[Key] = { { "Type", "Dropdown" }, { "Value", Drp->SelectedSingle } };
                }
            }
            else if (auto* Tb = dynamic_cast<const UI::TextBoxElement*>(Elem.get())) {
                Root[Key] = { { "Type", "TextBox" }, { "Value", Tb->Value } };
            }
        }

        for (const auto& Cp : Lib.AllColorPickers) {
            if (!Cp || Cp->Exclude || Cp->Flag.empty()) continue;
            Root[MakeKey(Cp->Flag, Cp->Category)] = {
                { "Type", "Color" },
                { "Value", SerializeColor(Cp->Value) }
            };
        }

        for (const auto& Kb : Lib.AllKeybinds) {
            if (!Kb || Kb->Exclude || Kb->Flag.empty()) continue;
            Root[MakeKey(Kb->Flag, Kb->Category)] = {
                { "Type", "Keybind" },
                { "Key", UI::Keys::SerializeName(Kb->Key) },
                { "Mode", Kb->Mode },
                { "Active", Kb->Active }
            };
        }

        return Root;
    }
}

bool UI::Config::New(const Library& Lib, const std::string& Name) {
    const std::string Safe = Theme::SanitizeName(Name);
    if (Safe.empty()) return false;

    const std::filesystem::path Dir = GetConfigsDir();
    std::error_code Err;
    std::filesystem::create_directories(Dir, Err);

    const std::filesystem::path Path = Dir / (Safe + ".json");
    if (std::filesystem::exists(Path, Err)) return false;

    std::ofstream File(Path);
    if (!File.is_open()) return false;
    File << BuildConfigJson(Lib).dump(4);
    return true;
}

bool UI::Config::Save(const Library& Lib, const std::string& Name) {
    const std::string Safe = Theme::SanitizeName(Name);
    if (Safe.empty()) return false;

    const std::filesystem::path Dir = GetConfigsDir();
    std::error_code Err;
    std::filesystem::create_directories(Dir, Err);

    std::ofstream File(Dir / (Safe + ".json"));
    if (!File.is_open()) return false;
    File << BuildConfigJson(Lib).dump(4);
    return true;
}

bool UI::Config::Load(Library& Lib, const std::string& Name) {
    const std::string Safe = Theme::SanitizeName(Name);
    if (Safe.empty()) return false;

    const std::filesystem::path Path = GetConfigsDir() / (Safe + ".json");
    if (!std::filesystem::exists(Path)) return false;

    std::ifstream File(Path);
    if (!File.is_open()) return false;

    nlohmann::json Root;
    try {
        File >> Root;
    }
    catch (...) {
        return false;
    }
    if (!Root.is_object()) return false;

    for (const auto& Elem : Lib.AllElements) {
        if (!Elem || Elem->Exclude || Elem->Flag.empty()) continue;
        const std::string Key = MakeKey(Elem->Flag, Elem->Category);
        auto It = Root.find(Key);
        if (It == Root.end() || !It->is_object()) continue;

        if (auto* Tog = dynamic_cast<ToggleElement*>(Elem.get())) {
            if (It->contains("Value") && (*It)["Value"].is_boolean())
                Tog->Set((*It)["Value"].get<bool>(), true);
        }
        else if (auto* Exp = dynamic_cast<ExpandableToggleElement*>(Elem.get())) {
            if (It->contains("Value") && (*It)["Value"].is_boolean())
                Exp->Set((*It)["Value"].get<bool>(), true);
        }
        else if (auto* Sld = dynamic_cast<SliderElement*>(Elem.get())) {
            if (It->contains("Value") && (*It)["Value"].is_number())
                Sld->Set((*It)["Value"].get<float>(), true);
        }
        else if (auto* Drp = dynamic_cast<DropdownElement*>(Elem.get())) {
            if (Drp->MultiChoice && It->contains("Value") && (*It)["Value"].is_array()) {
                std::vector<std::string> Vals;
                for (const auto& Item : (*It)["Value"]) {
                    if (Item.is_string()) Vals.push_back(Item.get<std::string>());
                }
                Drp->SetMulti(Vals, true);
            }
            else if (!Drp->MultiChoice && It->contains("Value") && (*It)["Value"].is_string()) {
                Drp->SetSingle((*It)["Value"].get<std::string>(), true);
            }
        }
        else if (auto* Tb = dynamic_cast<TextBoxElement*>(Elem.get())) {
            if (It->contains("Value") && (*It)["Value"].is_string())
                Tb->Set((*It)["Value"].get<std::string>(), true);
        }
    }

    for (const auto& Cp : Lib.AllColorPickers) {
        if (!Cp || Cp->Exclude || Cp->Flag.empty()) continue;
        auto It = Root.find(MakeKey(Cp->Flag, Cp->Category));
        if (It != Root.end() && It->is_object() && It->contains("Value")) {
            DeserializeColor((*It)["Value"], *Cp);
        }
    }

    for (const auto& Kb : Lib.AllKeybinds) {
        if (!Kb || Kb->Exclude || Kb->Flag.empty()) continue;
        auto It = Root.find(MakeKey(Kb->Flag, Kb->Category));
        if (It == Root.end() || !It->is_object()) continue;

        if (It->contains("Key") && (*It)["Key"].is_string()) {
            Kb->SetKey(Keys::FromSerializeName((*It)["Key"].get<std::string>()), true);
        }
        if (It->contains("Mode") && (*It)["Mode"].is_string()) {
            Kb->SetMode((*It)["Mode"].get<std::string>(), false);
        }
        if (It->contains("Active") && (*It)["Active"].is_boolean()) {
            Kb->SetActive((*It)["Active"].get<bool>());
        }
    }

    return true;
}

bool UI::Config::Delete(const std::string& Name) {
    const std::string Safe = Theme::SanitizeName(Name);
    if (Safe.empty()) return false;
    std::error_code Err;
    return std::filesystem::remove(GetConfigsDir() / (Safe + ".json"), Err);
}

void UI::Config::Reset(Library& Lib) {
    for (const auto& Elem : Lib.AllElements) {
        if (!Elem || Elem->Exclude) continue;

        if (auto* Tog = dynamic_cast<ToggleElement*>(Elem.get())) {
            Tog->Set(Tog->DefaultValue, true);
        }
        else if (auto* Exp = dynamic_cast<ExpandableToggleElement*>(Elem.get())) {
            Exp->Set(Exp->DefaultValue, true);
        }
        else if (auto* Sld = dynamic_cast<SliderElement*>(Elem.get())) {
            Sld->Set(Sld->DefaultValue, true);
        }
        else if (auto* Drp = dynamic_cast<DropdownElement*>(Elem.get())) {
            if (Drp->MultiChoice) Drp->SetMulti(Drp->DefaultMulti, true);
            else Drp->SetSingle(Drp->DefaultSingle, true);
        }
        else if (auto* Tb = dynamic_cast<TextBoxElement*>(Elem.get())) {
            Tb->Set(Tb->DefaultValue, true);
        }
    }

    for (const auto& Cp : Lib.AllColorPickers) {
        if (!Cp || Cp->Exclude) continue;
        Cp->SetHSV(Cp->DefaultValue, true);
    }

    for (const auto& Kb : Lib.AllKeybinds) {
        if (!Kb || Kb->Exclude) continue;
        Kb->SetKey(Kb->DefaultKey, true);
        Kb->SetMode(Kb->DefaultMode, false);
        Kb->SetActive(Kb->Mode == "Always On" || Kb->Mode == "Off Hold");
    }
}

std::vector<std::string> UI::Config::List() {
    std::vector<std::string> Result;
    const std::filesystem::path Dir = GetConfigsDir();
    std::error_code Err;
    if (!std::filesystem::exists(Dir, Err)) return Result;

    for (const auto& Entry : std::filesystem::directory_iterator(Dir, Err)) {
        if (Entry.is_regular_file() && Entry.path().extension() == ".json") {
            Result.push_back(Entry.path().stem().string());
        }
    }
    std::sort(Result.begin(), Result.end());
    return Result;
}

bool UI::Config::SetAutoload(const std::string& Name) {
    const std::string Safe = Theme::SanitizeName(Name);
    if (Safe.empty()) return false;

    const std::filesystem::path Dir = GetDataDir();
    std::error_code Err;
    std::filesystem::create_directories(Dir, Err);

    std::ofstream File(GetAutoloadPath());
    if (!File.is_open()) return false;
    File << Safe;
    return true;
}

std::string UI::Config::GetAutoload() {
    std::ifstream File(GetAutoloadPath());
    if (!File.is_open()) return "";
    std::ostringstream Ss;
    Ss << File.rdbuf();
    return Theme::SanitizeName(Ss.str());
}

bool UI::Config::LoadAutoload(Library& Lib) {
    const std::string Name = GetAutoload();
    if (Name.empty()) return false;
    return Load(Lib, Name);
}
