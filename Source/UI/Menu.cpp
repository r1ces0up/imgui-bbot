// Source/UI/Menu.cpp

#include "Menu.h"

#include "Config.h"
#include "Theme.h"

#include <algorithm>
#include <cctype>
#include <cmath>
#include <cstdio>
#include <ctime>
#include <vector>

namespace {
    struct SamplePlayer {
        std::string Username;
        std::string DisplayName;
        std::string Team;
        int UserId = 0;
        int AccountAge = 0;
        bool IsFriend = false;
        bool IsStaff = false;
        bool Whitelisted = false;
        bool Prioritised = false;
        bool DisableEsp = false;
    };

    std::string ReplaceAll(std::string Str, const std::string& From, const std::string& To) {
        std::size_t Pos = 0;
        while ((Pos = Str.find(From, Pos)) != std::string::npos) {
            Str.replace(Pos, From.length(), To);
            Pos += To.length();
        }
        return Str;
    }

    std::string FormatCurrentDate() {
        const std::time_t Now = std::time(nullptr);
        std::tm TmBuf{};
#ifdef _WIN32
        if (localtime_s(&TmBuf, &Now) != 0) return "Dec. 09, 2026";
#else
        if (localtime_r(&Now, &TmBuf) == nullptr) return "Dec. 09, 2026";
#endif
        char Buf[64];
        std::strftime(Buf, sizeof(Buf), "%B. %d, %Y", &TmBuf);
        return Buf;
    }

    std::string ToLowerStr(const std::string& S) {
        std::string Out = S;
        for (char& C : Out) {
            C = static_cast<char>(std::tolower(static_cast<unsigned char>(C)));
        }
        return Out;
    }
}

std::string UI::BitchbotMenu::FormatTemplate(const std::string& Pattern) const {
    const int Fps = static_cast<int>(std::round(ImGui::GetIO().Framerate));
    std::string Out = Pattern;
    Out = ReplaceAll(Out, "{date}", FormatCurrentDate());
    Out = ReplaceAll(Out, "{uid}", "uid - 1");
    Out = ReplaceAll(Out, "{fps}", std::to_string(std::max(1, Fps)));
    Out = ReplaceAll(Out, "{ping}", "12");
    return Out;
}

void UI::BitchbotMenu::Init() {
    Theme::EnsureDefaultFile();
    Theme::ResetDefault();

    const std::vector<std::string> BodyPartNames = {
        "Head", "Torso", "Right Arm", "Left Arm", "Right Leg", "Left Leg"
    };
    const std::vector<std::string> ShadeOptions = {
        "Default", "Shaded", "XRay", "XRayShaded", "AlwaysOnTop"
    };
    const std::vector<std::string> HitsoundNames = {
        "Disabled", "Minecraft", "Neverlose", "Bonk", "Bat", "Laser Beam", "Gamesense", "Fatality", "Rust", "Bow"
    };
    const std::vector<std::string> KillsoundNames = {
        "Disabled", "Ultra Kill", "Laugh", "Fatality", "Sorry"
    };

    // --- 1. Main Window ("Configurations", 450x600) ---
    MainWindow = Lib.AddWindow("Configurations", ImVec2(450.0f, 600.0f), true, true, ImGuiKey_RightAlt, false);

    // Tab 1: Rage
    {
        auto RageTab = MainWindow->AddTab("Rage", true);

        auto RageMulti = RageTab->AddMultiSection("Ragebot", Side::Left, true, 425.0f, { "Main", "Misc", "Anti-Aim" }, 0);
        // Sub-tab 1: Main
        {
            auto& Elems = RageMulti->ActiveElements(0);
            auto Enabled = Library::CreateToggle(Lib, Elems, "Enabled", "Rage/Ragebot/Enabled", "", false, LabelStyle::Unsafe);
            Enabled->AddKeybind("Ragebot", "Rage/Ragebot/Keybind", "", ImGuiKey_None, "Toggle", { "Toggle", "On Hold" });
            Library::CreateToggle(Lib, Elems, "Priority Only", "Rage/Ragebot/PriorityOnly");
            Library::CreateDropdown(Lib, Elems, "Hitbox", BodyPartNames, false, "Head", {}, "Rage/Ragebot/Hitbox", "", 1);
            Library::CreateSlider(Lib, Elems, "Origin Radius", 2.0f, 7.99f, 7.0f, 0.01f, "m", "Rage/Ragebot/Origin/Radius");
            Library::CreateSlider(Lib, Elems, "Origin Scans", 2.0f, 40.0f, 10.0f, 1.0f, "x", "Rage/Ragebot/Origin/Scans");
            Library::CreateSlider(Lib, Elems, "Hit Radius", 2.0f, 7.99f, 7.0f, 0.01f, "m", "Rage/Ragebot/Hit/Radius");
            Library::CreateSlider(Lib, Elems, "Hit Scans", 2.0f, 40.0f, 10.0f, 1.0f, "x", "Rage/Ragebot/Hit/Scans");
        }
        // Sub-tab 2: Misc
        {
            auto& Elems = RageMulti->ActiveElements(1);
            Library::CreateDropdown(Lib, Elems, "Scanning Modes", { "Sphere", "Cardinals", "Random" }, true, "", { "Sphere" }, "Rage/Ragebot/ScanMethods", "", 1);
        }
        // Sub-tab 3: Anti-Aim
        {
            auto& Elems = RageMulti->ActiveElements(2);
            auto VoidHide = Library::CreateToggle(Lib, Elems, "Void Hide", "Rage/AntiAim/VoidHide/Enabled");
            VoidHide->AddKeybind("Void Hide", "Rage/AntiAim/VoidHide/Keybind", "", ImGuiKey_None, "Toggle", { "Toggle", "On Hold" });
        }

        auto MeleeSec = RageTab->AddSection("Meleebot", Side::Right, true);
        {
            auto& Elems = MeleeSec->ActiveElements(0);
            auto Enabled = Library::CreateToggle(Lib, Elems, "Enabled", "Rage/Meleebot/Enabled", "", false, LabelStyle::Unsafe);
            Enabled->AddKeybind("Knifebot", "Rage/Meleebot/Keybind", "", ImGuiKey_None, "Toggle", { "Toggle", "On Hold" });
            Library::CreateToggle(Lib, Elems, "Priority Only", "Rage/Meleebot/PriorityOnly");
            Library::CreateSlider(Lib, Elems, "Max Range", 1.0f, 10.0f, 8.0f, 1.0f, "m", "Rage/Meleebot/MaxRange");
        }
    }

    // Tab 2: Visuals (asymmetrical Left-only layout matching v1.luau)
    {
        auto VisualsTab = MainWindow->AddTab("Visuals", false);

        const std::vector<std::string> EspCats = { "Neutral", "Priority", "Whitelist" };
        auto EspMulti = VisualsTab->AddMultiSection("Player ESP", Side::Left, false, 281.0f, EspCats, 0);

        for (int idx = 0; idx < static_cast<int>(EspCats.size()); ++idx) {
            const std::string& Cat = EspCats[static_cast<std::size_t>(idx)];
            auto& Elems = EspMulti->ActiveElements(idx);

            auto MainTree = Library::CreateExpandableToggle(Lib, Elems, "Enabled", "Visuals/ESP/Enabled", Cat, 173.0f, false, true);
            MainTree->AddKeybind("ESP Enabled", "Visuals/ESP/Keybind", Cat, ImGuiKey_None, "Toggle", { "Toggle", "On Hold" }, idx != 0);
            {
                auto& C = MainTree->Children;
                auto NameTog = Library::CreateToggle(Lib, C, "Name", "Visuals/ESP/Name/Enabled", Cat);
                NameTog->AddColorPicker(IM_COL32(255, 255, 255, 255), "Visuals/ESP/Name/Color", Cat, ColorSide::Right, true, 0.0f);

                auto SkelTog = Library::CreateToggle(Lib, C, "Skeleton", "Visuals/ESP/Skeleton/Enabled", Cat);
                SkelTog->AddColorPicker(IM_COL32(255, 255, 255, 255), "Visuals/ESP/Skeleton/Color", Cat, ColorSide::Right, true, 0.0f);

                auto WepTog = Library::CreateToggle(Lib, C, "Weapon", "Visuals/ESP/Weapon/Enabled", Cat);
                WepTog->AddColorPicker(IM_COL32(255, 255, 255, 255), "Visuals/ESP/Weapon/Color", Cat, ColorSide::Right, true, 0.0f);

                auto DistTog = Library::CreateToggle(Lib, C, "Distance", "Visuals/ESP/Distance/Enabled", Cat);
                DistTog->AddColorPicker(IM_COL32(255, 255, 255, 255), "Visuals/ESP/Distance/Color", Cat, ColorSide::Right, true, 0.0f);

                auto BoxTog = Library::CreateToggle(Lib, C, "Bounding Box", "Visuals/ESP/Box/Enabled", Cat);
                BoxTog->AddColorPicker(IM_COL32(255, 255, 255, 255), "Visuals/ESP/Box/Color", Cat, ColorSide::Right, false, 0.0f);

                auto FillTog = Library::CreateToggle(Lib, C, "Filled Box", "Visuals/ESP/Box/Fill/Enabled", Cat);
                FillTog->AddColorPicker(IM_COL32(255, 255, 255, 255), "Visuals/ESP/Box/Fill/Color/Top", Cat, ColorSide::Right, true, 0.5f);
                FillTog->AddColorPicker(IM_COL32(255, 255, 255, 255), "Visuals/ESP/Box/Fill/Color/Bottom", Cat, ColorSide::Right, true, 1.0f);

                Library::CreateToggle(Lib, C, "Glow Box", "Visuals/ESP/Box/Glow/Enabled", Cat);

                auto HpTog = Library::CreateToggle(Lib, C, "Health Bar", "Visuals/ESP/Health/Bar/Enabled", Cat);
                HpTog->AddColorPicker(IM_COL32(0, 255, 42, 255), "Visuals/ESP/Health/Bar/Colors/Top", Cat, ColorSide::Right, true, 0.0f);
                HpTog->AddColorPicker(IM_COL32(255, 255, 255, 255), "Visuals/ESP/Health/Bar/Colors/Bottom", Cat, ColorSide::Right, true, 0.0f);

                Library::CreateToggle(Lib, C, "Priority Only", "Visuals/ESP/Priority/Enabled", Cat);
                Library::CreateSlider(Lib, C, "Max Render Distance", 150.0f, 2000.0f, 400.0f, 1.0f, "m", "Visuals/ESP/MaxRenderDistance", Cat);
                Library::CreateSlider(Lib, C, "Refresh Rate", 60.0f, 300.0f, 240.0f, 1.0f, "hz", "Visuals/ESP/RefreshRate", Cat);
            }

            auto OofTree = Library::CreateExpandableToggle(Lib, Elems, "Out of Fov", "Visuals/ESP/OofArrows/Enabled", Cat, 178.0f, false, false);
            OofTree->AddColorPicker(IM_COL32(255, 255, 255, 255), "Visuals/ESP/OofArrows/Color", Cat, ColorSide::Right, true, 0.0f);
            {
                auto& C = OofTree->Children;
                Library::CreateDropdown(Lib, C, "Elements", { "Name", "Health Bar", "Distance", "Weapon" }, true, "", {}, "Visuals/ESP/OofArrows/Elements", Cat, 0);
                Library::CreateDropdown(Lib, C, "Style", { "Normal", "Concave" }, false, "Concave", {}, "Visuals/ESP/OofArrows/Style", Cat, 1);
                Library::CreateSlider(Lib, C, "Arrow Distance", 10.0f, 100.0f, 40.0f, 1.0f, "%", "Visuals/ESP/OofArrows/Distance", Cat);
                Library::CreateSlider(Lib, C, "Arrow Size", 10.0f, 50.0f, 13.0f, 1.0f, "px", "Visuals/ESP/OofArrows/Size", Cat);
            }

            auto ChamsTree = Library::CreateExpandableToggle(Lib, Elems, "Chams", "Visuals/ESP/Chams/Enabled", Cat, 42.0f, false, false);
            ChamsTree->AddKeybind("Chams Enabled", "Visuals/ESP/Chams/Keybind", Cat, ImGuiKey_None, "Toggle", { "Toggle", "On Hold" });
            ChamsTree->AddColorPicker(IM_COL32(0, 0, 0, 255), "Visuals/ESP/Chams/Color", Cat, ColorSide::Right, true, 0.61f);
            ChamsTree->AddColorPicker(IM_COL32(255, 0, 105, 255), "Visuals/ESP/Chams/Outline/Color", Cat, ColorSide::Right, true, 0.21f);
            {
                auto& C = ChamsTree->Children;
                Library::CreateToggle(Lib, C, "Glow Enabled", "Visuals/ESP/Chams/Glow/Enabled", Cat);
                Library::CreateSlider(Lib, C, "Glow Size", 1.0f, 2.5f, 1.75f, 0.01f, "", "Visuals/ESP/Chams/Glow/Size", Cat);
            }

            auto ShadingTree = Library::CreateExpandableToggle(Lib, Elems, "Chams Shading", "Visuals/ESP/Chams/Shading/Enabled", Cat, 67.0f, false, false, LabelStyle::Unsafe);
            {
                auto& C = ShadingTree->Children;
                Library::CreateDropdown(Lib, C, "Inline Shade", ShadeOptions, false, "Default", {}, "Visuals/ESP/Chams/Shading/Inline", Cat, 1);
                Library::CreateDropdown(Lib, C, "Outline Shade", ShadeOptions, false, "Default", {}, "Visuals/ESP/Chams/Shading/Outline", Cat, 1);
            }
        }

        auto TracersMulti = VisualsTab->AddMultiSection("Tracers", Side::Left, false, 248.0f, { "Tracers", "Sounds" }, 0);
        // Sub-tab 1: Tracers
        {
            auto& Elems = TracersMulti->ActiveElements(0);
            auto BulletTracers = Library::CreateToggle(Lib, Elems, "Bullet Tracers", "Visuals/Tracers/BulletTracers/Enabled");
            BulletTracers->AddColorPicker(IM_COL32(255, 255, 255, 255), "Visuals/Tracers/BulletTracers/Color", "", ColorSide::Right, false, 0.0f);

            auto BulletImpacts = Library::CreateToggle(Lib, Elems, "Bullet Impacts", "Visuals/Tracers/BulletImpacts/Enabled");
            BulletImpacts->AddColorPicker(IM_COL32(68, 131, 211, 255), "Visuals/Tracers/BulletImpacts/Color", "", ColorSide::Right, false, 0.0f);

            Library::CreateDropdown(Lib, Elems, "Texture", { "Obelus", "Lightning", "DNA" }, false, "Lightning", {}, "Visuals/Tracers/Texture", "", 1);
            Library::CreateSlider(Lib, Elems, "Lifetime", 0.5f, 10.0f, 4.0f, 0.5f, "s", "Visuals/Tracers/Lifetime");
        }
        // Sub-tab 2: Sounds
        {
            auto& Elems = TracersMulti->ActiveElements(1);

            auto HitTree = Library::CreateExpandableToggle(Lib, Elems, "Hitsound", "Visuals/Sounds/Hitsound/Enabled", "", 78.0f, false, true);
            {
                auto& C = HitTree->Children;
                auto Drop = Library::CreateDropdown(Lib, C, "Sound", HitsoundNames, false, "Disabled", {}, "Visuals/Sounds/Hitsound/Sound", "", 1, 125.0f);
                Library::CreateSlider(Lib, C, "Volume", 1.0f, 300.0f, 100.0f, 0.01f, "%", "Visuals/Sounds/Hitsound/Volume");
                Library::CreateButton(Lib, C, "Refresh Hitsounds", [this, Drop, HitsoundNames]() {
                    Drop->SetOptions(HitsoundNames);
                    Lib.Notify("Hitsounds refreshed.");
                });
            }

            auto KillTree = Library::CreateExpandableToggle(Lib, Elems, "Killsound", "Visuals/Sounds/Killsound/Enabled", "", 78.0f, false, true);
            {
                auto& C = KillTree->Children;
                auto Drop = Library::CreateDropdown(Lib, C, "Sound", KillsoundNames, false, "Disabled", {}, "Visuals/Sounds/Killsound/Sound", "", 1, 125.0f);
                Library::CreateSlider(Lib, C, "Volume", 1.0f, 300.0f, 100.0f, 0.01f, "%", "Visuals/Sounds/Killsound/Volume");
                Library::CreateButton(Lib, C, "Refresh Killsounds", [this, Drop, KillsoundNames]() {
                    Drop->SetOptions(KillsoundNames);
                    Lib.Notify("Killsounds refreshed.");
                });
            }

            auto ShootTree = Library::CreateExpandableToggle(Lib, Elems, "Shoot Sound", "Visuals/Sounds/ShootSound/Enabled", "", 123.0f, false, false);
            {
                auto& C = ShootTree->Children;
                Library::CreateToggle(Lib, C, "Play Original", "Visuals/Sounds/ShootSound/PlayOriginal", "", true);
                Library::CreateSlider(Lib, C, "Original Volume", 1.0f, 100.0f, 100.0f, 0.01f, "%", "Visuals/Sounds/ShootSound/OriginalVolume");
                Library::CreateSlider(Lib, C, "Shoot Sound Volume", 1.0f, 100.0f, 100.0f, 0.01f, "%", "Visuals/Sounds/ShootSound/Volume");
                Library::CreateSlider(Lib, C, "Shoot Sound Speed", 1.0f, 5.0f, 1.0f, 0.1f, "", "Visuals/Sounds/ShootSound/Speed");
                Library::CreateTextBox(Lib, C, "Shoot Sound ID", "", "rbxassetid://", "Visuals/Sounds/ShootSound/Id");
            }
        }
    }

    // Tab 3: Misc
    {
        auto MiscTab = MainWindow->AddTab("Misc", false);

        auto MoveSec = MiscTab->AddSection("Movement", Side::Left, true);
        {
            auto& Elems = MoveSec->ActiveElements(0);
            auto Speed = Library::CreateToggle(Lib, Elems, "Speedhack", "Movement/Speedhack/Enabled");
            Speed->AddKeybind("Speedhack", "Movement/Speedhack/Keybind", "", ImGuiKey_None, "Toggle", { "Toggle", "On Hold" });
            Library::CreateSlider(Lib, Elems, "Speed", 1.0f, 750.0f, 50.0f, 1.0f, "", "Movement/Speedhack/Speed");

            auto Fly = Library::CreateToggle(Lib, Elems, "Flyhack", "Movement/Flyhack/Enabled");
            Fly->AddKeybind("Flyhack", "Movement/Flyhack/Keybind", "", ImGuiKey_None, "Toggle", { "Toggle", "On Hold" });
            Library::CreateSlider(Lib, Elems, "Speed", 16.0f, 250.0f, 16.0f, 1.0f, "m/s", "Movement/Flyhack/Speed");

            auto Jump = Library::CreateToggle(Lib, Elems, "Jump Power", "Movement/JumpPower/Enabled");
            Jump->AddKeybind("Jump Power", "Movement/JumpPower/Keybind", "", ImGuiKey_None, "Toggle", { "Toggle", "On Hold" });
            Library::CreateSlider(Lib, Elems, "Power", 1.0f, 250.0f, 59.0f, 1.0f, "", "Movement/JumpPower/Power");

            auto Noclip = Library::CreateToggle(Lib, Elems, "Noclip", "Movement/Noclip/Enabled");
            Noclip->AddKeybind("Noclip", "Movement/Noclip/Keybind", "", ImGuiKey_None, "Toggle", { "Toggle", "On Hold" });

            Library::CreateToggle(Lib, Elems, "No Jump Cooldown", "Movement/NoJumpCooldown/Enabled");
        }

        auto SecSec = MiscTab->AddSection("Secondary", Side::Right, true);
        {
            auto& Elems = SecSec->ActiveElements(0);
            Library::CreateDropdown(Lib, Elems, "Event Logs", { "Bullet Hit", "Melee Hit", "Priority left" }, true, "", {}, "Event Logs", "", 0);
            Library::CreateSlider(Lib, Elems, "Lifetime", 0.5f, 5.0f, 2.0f, 0.1f, "s", "Event Logs Lifetime");
            Library::CreateButton(Lib, Elems, "Re-join Server", [this]() {
                Lib.Notify("Re-joining server...");
            }, true);
            Library::CreateButton(Lib, Elems, "Hop Server", [this]() {
                Lib.Notify("Hopping to a new server...");
            }, true);
        }
    }

    // --- 2. Secondary Windows (Created before Settings tab callbacks reference them) ---
    EnvironmentWindow = Lib.AddWindow("Environment", ImVec2(589.0f, 402.0f), true, false, ImGuiKey_Delete, true);
    ThemeWindow = Lib.AddWindow("Theme", ImVec2(450.0f, 274.0f), false, false, ImGuiKey_Delete, true);
    ActivityWindow = Lib.AddWindow("Activity", ImVec2(500.0f, 500.0f), true, false, ImGuiKey_Delete, true);

    // Tab 4: Settings
    {
        auto SettingsTab = MainWindow->AddTab("Settings", false);

        auto SetSec = SettingsTab->AddSection("Settings", Side::Left, true);
        {
            auto& Elems = SetSec->ActiveElements(0);

            auto DockTog = Library::CreateToggle(Lib, Elems, "Dock Enabled", "Dock Enabled", "", true, LabelStyle::Normal, [this](bool Val) {
                Lib.DockEnabled = Val;
            }, true);
            DockTog->AddKeybind("Dock", "Dock Keybind", "", ImGuiKey_Insert, "Toggle", {}, true);

            auto MenuKeyLbl = Library::CreateLabel(Lib, Elems, "Menu Key", LabelElement::IconKind::None, LabelStyle::Normal, "MenuKeyLbl", true);
            MenuKeyLbl->AddKeybind("Menu Keybind", "Menu Keybind", "", ImGuiKey_RightAlt, "Toggle", {}, true, nullptr, [this](ImGuiKey NewKey, bool) {
                if (MainWindow) MainWindow->Key = NewKey;
            });

            auto ExtraKeyLbl = Library::CreateLabel(Lib, Elems, "Additional Menu Key", LabelElement::IconKind::None, LabelStyle::Normal, "ExtraKeyLbl", true);
            ExtraKeyLbl->AddKeybind("Additional Menu Keybind", "Additional Menu Keybind", "", ImGuiKey_Delete, "Toggle", {}, true, nullptr, [this](ImGuiKey NewKey, bool) {
                if (EnvironmentWindow) EnvironmentWindow->Key = NewKey;
                if (ThemeWindow) ThemeWindow->Key = NewKey;
                if (ActivityWindow) ActivityWindow->Key = NewKey;
            });

            Library::CreateSlider(Lib, Elems, "FPS Limit", 30.0f, 999.0f, 240.0f, 1.0f, "", "", "", {}, nullptr, true);

            CustomTitleBox = Library::CreateTextBox(Lib, Elems, "Custom Title", "bitchbot.cc | {date}", "{date}", "Custom Title", "", false, false, "", [this](const std::string& Val, bool) {
                Lib.DockTitle = FormatTemplate(Val);
            }, true);

            CustomWatermarkBox = Library::CreateTextBox(Lib, Elems, "Custom Watermark", "bitchbot.cc | {date} | {uid} | {fps} fps | {ping} ms", "{date} - {uid} - {fps} - {ping}", "Custom Watermark", "", false, false, "", [this](const std::string& Val, bool) {
                Lib.WatermarkText = FormatTemplate(Val);
            }, true);

            Library::CreateButton(Lib, Elems, "Reset Position", [this]() {
                Lib.WatermarkPosInitialized = false;
                Lib.Notify("Watermark position reset.");
            });
        }

        auto CfgSec = SettingsTab->AddSection("Configurations", Side::Right, true);
        {
            auto& Elems = CfgSec->ActiveElements(0);
            std::vector<std::string> Cfgs = Config::List();
            const std::string DefaultCfg = Cfgs.empty() ? "" : Cfgs[0];

            auto CfgDrop = Library::CreateDropdown(Lib, Elems, "Config", Cfgs, false, DefaultCfg, {}, "Config List", "", 1, 125.0f, nullptr, true);
            auto CfgBox = Library::CreateTextBox(Lib, Elems, "", "", "Config Name", "Config Name", "", false, false, "", nullptr, true);

            Library::CreateButton(Lib, Elems, "New", [this, CfgDrop, CfgBox]() {
                const std::string Name = CfgBox->Get();
                if (Config::New(Lib, Name)) {
                    CfgDrop->SetOptions(Config::List());
                    CfgDrop->SetSingle(Theme::SanitizeName(Name), false);
                    Lib.Notify("Created config \"" + Theme::SanitizeName(Name) + "\".");
                }
                else {
                    Lib.Notify("Enter a new valid config name.");
                }
            }, false, "Created!");

            Library::CreateButton(Lib, Elems, "Save", [this, CfgDrop]() {
                const std::string& Sel = CfgDrop->SelectedSingle;
                if (!Sel.empty() && Config::Save(Lib, Sel)) {
                    Lib.Notify("Saved config \"" + Sel + "\".");
                }
                else {
                    Lib.Notify("No config selected.");
                }
            }, false, "Saved!");

            Library::CreateButton(Lib, Elems, "Load", [this, CfgDrop]() {
                const std::string& Sel = CfgDrop->SelectedSingle;
                if (!Sel.empty() && Config::Load(Lib, Sel)) {
                    Lib.Notify("Loaded \"" + Sel + ".json\" config.");
                }
                else {
                    Lib.Notify("Failed to load config.");
                }
            }, false, "Loaded!");

            Library::CreateButton(Lib, Elems, "Set Autoload", [this, CfgDrop]() {
                const std::string& Sel = CfgDrop->SelectedSingle;
                if (!Sel.empty() && Config::SetAutoload(Sel)) {
                    Lib.Notify("Autoload set to \"" + Sel + "\".");
                }
            }, false, "Set!");

            Library::CreateButton(Lib, Elems, "Reset", [this]() {
                Config::Reset(Lib);
                Lib.Notify("Configuration reset to defaults.");
            }, true, "Reset!");

            Library::CreateButton(Lib, Elems, "Refresh", [this, CfgDrop]() {
                CfgDrop->SetOptions(Config::List());
                Lib.Notify("Config list refreshed.");
            }, false, "Refreshed!");

            Library::CreateButton(Lib, Elems, "Delete", [this, CfgDrop]() {
                const std::string& Sel = CfgDrop->SelectedSingle;
                if (!Sel.empty() && Config::Delete(Sel)) {
                    CfgDrop->SetOptions(Config::List());
                    Lib.Notify("Deleted config \"" + Sel + "\".");
                }
            }, true, "Deleted!");
        }
    }

    // --- Populate Environment Window ---
    {
        auto PlayersState = std::make_shared<std::vector<SamplePlayer>>(std::vector<SamplePlayer>{
            { "WardenVex",    "Warden Vex",    "Guards",    1048291, 1420, false, true,  false, false, false },
            { "OfficerKira",  "Kira",          "Guards",    2849102, 912,  true,  false, false, false, false },
            { "BbotGuest",    "Guest",         "Criminals", 3849123, 640,  false, false, false, true,  false },
            { "CellBlock99",  "CellBlock",     "Inmates",   4920194, 305,  false, false, false, false, false },
            { "PixelDrifter", "Pixel",         "Criminals", 5102938, 1210, true,  false, true,  false, false },
            { "ShadowRook",   "Rook",          "Inmates",   6728192, 488,  false, false, false, false, false },
            { "GuardUnit04",  "Unit 04",       "Guards",    7392011, 790,  false, false, false, false, false },
            { "YardRunner",   "Runner",        "Criminals", 8192044, 215,  false, false, false, false, false },
        });
        auto SearchText = std::make_shared<std::string>();

        auto PlayersTab = EnvironmentWindow->AddTab("Players", true);
        auto SearchBar = PlayersTab->AddBar(Side::Fill, BarButtonsSide::Right, true, "", 0.0f);
        auto PlayersBox = PlayersTab->AddContentBox(Side::Fill, false, 312.0f, -2.0f);
        auto PlayerList = Library::CreateList(Lib, PlayersBox->ActiveElements(0), { "Player", "Team", "Priority" }, 304.0f, true);

        auto OptsTab = EnvironmentWindow->AddTab("Options", false);
        auto OptsBox = OptsTab->AddContentBox(Side::Fill, false, 334.0f, 0.0f);
        auto& OptElems = OptsBox->ActiveElements(0);
        auto InfoLabel = Library::CreateLabel(Lib, OptElems, "Display Name: -\nUsername: -\nUser Id: -\nAccount Age: -\nFriends: -\nStaff: false", LabelElement::IconKind::None, LabelStyle::Normal, "", true);

        struct EnvToggleRefs {
            std::shared_ptr<ToggleElement> Whitelist;
            std::shared_ptr<ToggleElement> Prioritize;
            std::shared_ptr<ToggleElement> DisableEsp;
        };
        auto EnvRefs = std::make_shared<EnvToggleRefs>();

        auto RebuildPlayerList = [PlayersState, SearchText, PlayerList]() {
            std::vector<SamplePlayer> Sorted = *PlayersState;
            std::sort(Sorted.begin(), Sorted.end(), [](const SamplePlayer& A, const SamplePlayer& B) {
                auto Rank = [](const SamplePlayer& P) {
                    if (P.Prioritised) return 0;
                    if (P.Whitelisted) return 1;
                    return 2;
                };
                if (Rank(A) != Rank(B)) return Rank(A) < Rank(B);
                return A.Username < B.Username;
            });

            const std::string Query = ToLowerStr(*SearchText);
            std::vector<ListElement::Row> Rows;
            for (const auto& P : Sorted) {
                const bool Match = Query.empty()
                    || ToLowerStr(P.Username).find(Query) != std::string::npos
                    || ToLowerStr(P.DisplayName).find(Query) != std::string::npos;

                std::string PrioText = "Neutral";
                if (P.Prioritised) PrioText = "<font color=\"rgb(255, 0, 0)\">Priority</font>";
                else if (P.Whitelisted) PrioText = "<font color=\"rgb(158, 225, 255)\">Whitelist</font>";

                ListElement::Row R;
                R.Key = P.Username;
                R.Cells = { P.Username, P.Team, PrioText };
                R.Visible = Match;
                Rows.push_back(std::move(R));
            }
            PlayerList->SetRows(std::move(Rows));
        };

        auto FindPlayer = [PlayersState](const std::string& Key) -> SamplePlayer* {
            for (auto& P : *PlayersState) {
                if (P.Username == Key) return &P;
            }
            return nullptr;
        };

        auto SyncOptionsPanel = [PlayerList, FindPlayer, InfoLabel, EnvRefs]() {
            SamplePlayer* P = FindPlayer(PlayerList->SelectedKey);
            if (P == nullptr) {
                InfoLabel->SetText("Display Name: -\nUsername: -\nUser Id: -\nAccount Age: -\nFriends: -\nStaff: false");
                if (EnvRefs->Whitelist) EnvRefs->Whitelist->Set(false, false);
                if (EnvRefs->Prioritize) EnvRefs->Prioritize->Set(false, false);
                if (EnvRefs->DisableEsp) EnvRefs->DisableEsp->Set(false, false);
                return;
            }
            char InfoBuf[512];
            std::snprintf(InfoBuf, sizeof(InfoBuf),
                "Display Name: %s\nUsername: %s\nUser Id: %d\nAccount Age: %d days\nFriends: %s\nStaff: %s",
                P->DisplayName.c_str(), P->Username.c_str(), P->UserId, P->AccountAge,
                P->IsFriend ? "true" : "false", P->IsStaff ? "true" : "false");
            InfoLabel->SetText(InfoBuf);
            if (EnvRefs->Whitelist) EnvRefs->Whitelist->Set(P->Whitelisted, false);
            if (EnvRefs->Prioritize) EnvRefs->Prioritize->Set(P->Prioritised, false);
            if (EnvRefs->DisableEsp) EnvRefs->DisableEsp->Set(P->DisableEsp, false);
        };

        EnvRefs->Whitelist = Library::CreateToggle(Lib, OptElems, "Whitelist", "", "", false, LabelStyle::Normal, [PlayerList, FindPlayer, EnvRefs, RebuildPlayerList](bool Val) {
            SamplePlayer* P = FindPlayer(PlayerList->SelectedKey);
            if (P == nullptr) return;
            P->Whitelisted = Val;
            if (Val) {
                P->Prioritised = false;
                if (EnvRefs->Prioritize) EnvRefs->Prioritize->Set(false, false);
            }
            RebuildPlayerList();
        }, true);

        EnvRefs->Prioritize = Library::CreateToggle(Lib, OptElems, "Prioritise", "", "", false, LabelStyle::Normal, [PlayerList, FindPlayer, EnvRefs, RebuildPlayerList](bool Val) {
            SamplePlayer* P = FindPlayer(PlayerList->SelectedKey);
            if (P == nullptr) return;
            P->Prioritised = Val;
            if (Val) {
                P->Whitelisted = false;
                if (EnvRefs->Whitelist) EnvRefs->Whitelist->Set(false, false);
            }
            RebuildPlayerList();
        }, true);

        EnvRefs->DisableEsp = Library::CreateToggle(Lib, OptElems, "Disable Esp", "", "", false, LabelStyle::Normal, [PlayerList, FindPlayer](bool Val) {
            SamplePlayer* P = FindPlayer(PlayerList->SelectedKey);
            if (P != nullptr) P->DisableEsp = Val;
        }, true);

        Library::CreateButton(Lib, OptElems, "Reset All", [PlayersState, RebuildPlayerList, SyncOptionsPanel]() {
            for (auto& P : *PlayersState) {
                P.Whitelisted = false;
                P.Prioritised = false;
                P.DisableEsp = false;
            }
            RebuildPlayerList();
            SyncOptionsPanel();
        });

        Library::CreateButton(Lib, OptElems, "Whitelist Friends", [PlayersState, RebuildPlayerList, SyncOptionsPanel]() {
            for (auto& P : *PlayersState) {
                if (P.IsFriend) {
                    P.Whitelisted = true;
                    P.Prioritised = false;
                }
            }
            RebuildPlayerList();
            SyncOptionsPanel();
        });

        SearchBar->OnTextChanged = [SearchText, RebuildPlayerList](const std::string& Text) {
            *SearchText = Text;
            RebuildPlayerList();
        };

        PlayerList->Callback = [SyncOptionsPanel](const std::string&) {
            SyncOptionsPanel();
        };

        RebuildPlayerList();
        PlayerList->SelectKey("WardenVex", true);
    }

    // --- Populate Theme Window (all 30 colors + Text Stroke toggle, 1:1 with v1.luau) ---
    {
        auto* Root = ThemeWindow->RootTab();
        auto ThemeBar = Root->AddBar(Side::Fill, BarButtonsSide::Center);
        auto ThemeBox = Root->AddContentBox(Side::Fill, false, 216.0f, -2.0f);
        auto& Elems = ThemeBox->ActiveElements(0);

        struct ColorBinding {
            std::shared_ptr<ColorPickerElement> Picker;
            ImU32 ThemeData::* Member;
        };
        auto Bindings = std::make_shared<std::vector<ColorBinding>>();
        auto TextStrokeTogglePtr = std::make_shared<std::shared_ptr<ToggleElement>>();

        auto SyncAllPickersFromTheme = [Bindings, TextStrokeTogglePtr]() {
            for (const auto& B : *Bindings) {
                if (B.Picker) {
                    B.Picker->FromRGB(Theme::Current.*(B.Member), false);
                }
            }
            if (*TextStrokeTogglePtr) {
                (*TextStrokeTogglePtr)->Set(Theme::Current.TextStrokeEnabled, false);
            }
        };

        auto BindColor = [&](const std::shared_ptr<LabelElement>& Lbl, ImU32 ThemeData::* Member, std::function<void(ImU32)> Extra = nullptr) {
            auto Cp = Lbl->AddColorPicker(Theme::Current.*Member, "", "", ColorSide::Left, false, 0.0f,
                [Member, Extra](ImU32 Col, float) {
                    Theme::Current.*Member = Col;
                    if (Extra) Extra(Col);
                }, true);
            Bindings->push_back({ Cp, Member });
            return Cp;
        };

        // Preset dropdown + Load/Save/Refresh bar
        BarElement::ButtonItem DropItem{};
        DropItem.Id = Lib.AllocId();
        DropItem.Text = "Default";
        DropItem.IsDropdown = true;
        DropItem.Options = Theme::List();
        DropItem.DropdownMaxHeight = 80.0f;
        DropItem.OnSelect = [SyncAllPickersFromTheme](const std::string& Choice) {
            if (Theme::Load(Choice)) {
                SyncAllPickersFromTheme();
            }
        };

        BarElement::ButtonItem LoadBtn{};
        LoadBtn.Id = Lib.AllocId();
        LoadBtn.Text = "Load";
        LoadBtn.OnClick = [this, ThemeBar, SyncAllPickersFromTheme]() {
            const std::string& Choice = ThemeBar->Buttons[0].Text;
            if (Theme::Load(Choice)) {
                SyncAllPickersFromTheme();
                Lib.Notify("Loaded theme \"" + Choice + "\".");
            }
        };

        BarElement::ButtonItem SaveBtn{};
        SaveBtn.Id = Lib.AllocId();
        SaveBtn.Text = "Save";
        SaveBtn.OnClick = [this, ThemeBar]() {
            const std::string& Choice = ThemeBar->Buttons[0].Text;
            if (Theme::Save(Choice)) {
                Lib.Notify("Saved theme \"" + Choice + "\".");
            }
        };

        BarElement::ButtonItem RefreshBtn{};
        RefreshBtn.Id = Lib.AllocId();
        RefreshBtn.Text = "Refresh";
        RefreshBtn.OnClick = [ThemeBar]() {
            auto& D = ThemeBar->Buttons[0];
            D.Options = Theme::List();
            if (std::find(D.Options.begin(), D.Options.end(), D.Text) == D.Options.end()) {
                D.Text = D.Options.empty() ? "Default" : D.Options[0];
            }
        };

        ThemeBar->Buttons = { DropItem, LoadBtn, SaveBtn, RefreshBtn };

        // Top-level 5 labels with Palette icon
        BindColor(Library::CreateLabel(Lib, Elems, "Outline", LabelElement::IconKind::Palette), &ThemeData::Outline);
        BindColor(Library::CreateLabel(Lib, Elems, "Accent", LabelElement::IconKind::Palette), &ThemeData::AccentA, [SyncAllPickersFromTheme](ImU32 Col) {
            Theme::Current.AccentB = Theme::ComputeAccentB(Col);
            Theme::Current.ToggleActive = Col;
            Theme::Current.SliderFill = Col;
            Theme::Current.TreeActive = Col;
            SyncAllPickersFromTheme();
        });
        BindColor(Library::CreateLabel(Lib, Elems, "Indev", LabelElement::IconKind::Palette), &ThemeData::Indev);
        BindColor(Library::CreateLabel(Lib, Elems, "Unsafe", LabelElement::IconKind::Palette), &ThemeData::Unsafe);
        BindColor(Library::CreateLabel(Lib, Elems, "Blocked", LabelElement::IconKind::Palette), &ThemeData::Blocked);

        // 10 ExpandableLabel groups with Folder icon
        {
            auto G = Library::CreateExpandableLabel(Lib, Elems, "Tree", 40.0f, false, ExpandableLabelElement::IconKind::Folder);
            BindColor(Library::CreateLabel(Lib, G->Children, "Outline"), &ThemeData::TreeOutline);
            BindColor(Library::CreateLabel(Lib, G->Children, "Active"), &ThemeData::TreeActive);
            BindColor(Library::CreateLabel(Lib, G->Children, "Inactive"), &ThemeData::TreeInactive);
        }
        {
            auto G = Library::CreateExpandableLabel(Lib, Elems, "Toggle", 40.0f, false, ExpandableLabelElement::IconKind::Folder);
            BindColor(Library::CreateLabel(Lib, G->Children, "Outline"), &ThemeData::ToggleOutline);
            BindColor(Library::CreateLabel(Lib, G->Children, "Active"), &ThemeData::ToggleActive);
            BindColor(Library::CreateLabel(Lib, G->Children, "Inactive"), &ThemeData::ToggleInactive);
        }
        {
            auto G = Library::CreateExpandableLabel(Lib, Elems, "Slider", 28.0f, false, ExpandableLabelElement::IconKind::Folder);
            BindColor(Library::CreateLabel(Lib, G->Children, "Background"), &ThemeData::SliderBackground);
            BindColor(Library::CreateLabel(Lib, G->Children, "Fill"), &ThemeData::SliderFill);
        }
        {
            auto G = Library::CreateExpandableLabel(Lib, Elems, "Dropdown", 40.0f, false, ExpandableLabelElement::IconKind::Folder);
            BindColor(Library::CreateLabel(Lib, G->Children, "Outline"), &ThemeData::DropdownOutline);
            BindColor(Library::CreateLabel(Lib, G->Children, "Gradient A"), &ThemeData::DropdownGradientA);
            BindColor(Library::CreateLabel(Lib, G->Children, "Gradient B"), &ThemeData::DropdownGradientB);
        }
        {
            auto G = Library::CreateExpandableLabel(Lib, Elems, "Text Box", 40.0f, false, ExpandableLabelElement::IconKind::Folder);
            BindColor(Library::CreateLabel(Lib, G->Children, "Outline"), &ThemeData::TextBoxOutline);
            BindColor(Library::CreateLabel(Lib, G->Children, "Inline"), &ThemeData::TextBoxInline);
            BindColor(Library::CreateLabel(Lib, G->Children, "Background"), &ThemeData::TextBoxBackground);
        }
        {
            auto G = Library::CreateExpandableLabel(Lib, Elems, "Button", 40.0f, false, ExpandableLabelElement::IconKind::Folder);
            BindColor(Library::CreateLabel(Lib, G->Children, "Outline"), &ThemeData::ButtonOutline);
            BindColor(Library::CreateLabel(Lib, G->Children, "Gradient A"), &ThemeData::ButtonGradientA);
            BindColor(Library::CreateLabel(Lib, G->Children, "Gradient B"), &ThemeData::ButtonGradientB);
        }
        {
            auto G = Library::CreateExpandableLabel(Lib, Elems, "Keybind", 16.0f, false, ExpandableLabelElement::IconKind::Folder);
            BindColor(Library::CreateLabel(Lib, G->Children, "Background"), &ThemeData::KeybindBackground);
        }
        {
            auto G = Library::CreateExpandableLabel(Lib, Elems, "Contrast", 52.0f, false, ExpandableLabelElement::IconKind::Folder);
            BindColor(Library::CreateLabel(Lib, G->Children, "Color A"), &ThemeData::ContrastA);
            BindColor(Library::CreateLabel(Lib, G->Children, "Color B"), &ThemeData::ContrastB);
            BindColor(Library::CreateLabel(Lib, G->Children, "Color C"), &ThemeData::ContrastC);
            BindColor(Library::CreateLabel(Lib, G->Children, "Color D"), &ThemeData::ContrastD);
        }
        {
            auto G = Library::CreateExpandableLabel(Lib, Elems, "Text Color", 28.0f, false, ExpandableLabelElement::IconKind::Folder);
            BindColor(Library::CreateLabel(Lib, G->Children, "Color A"), &ThemeData::TextA);
            BindColor(Library::CreateLabel(Lib, G->Children, "Color B"), &ThemeData::TextB);
        }
        {
            auto G = Library::CreateExpandableLabel(Lib, Elems, "Text Outlines", 29.0f, false, ExpandableLabelElement::IconKind::Folder);
            *TextStrokeTogglePtr = Library::CreateToggle(Lib, G->Children, "Enabled", "", "", Theme::Current.TextStrokeEnabled, LabelStyle::Normal, [](bool Val) {
                Theme::Current.TextStrokeEnabled = Val;
            }, true);
            BindColor(Library::CreateLabel(Lib, G->Children, "Color"), &ThemeData::TextStrokeColor);
        }
    }

    // --- Populate Activity Window ---
    {
        auto PlayersTab = ActivityWindow->AddTab("Players", true);
        auto PlayerBox = PlayersTab->AddContentBox(Side::Fill, false, 436.0f, -2.0f, true);
        auto& Elems = PlayerBox->ActiveElements(0);
        Library::CreateLabel(Lib, Elems, "Player: Warden Vex (WardenVex) was already in the server.");
        Library::CreateLabel(Lib, Elems, "Player: Kira (OfficerKira) was already in the server.");
        Library::CreateLabel(Lib, Elems, "Player: Guest (BbotGuest) was already in the server.");
        Library::CreateLabel(Lib, Elems, "Player: CellBlock (CellBlock99) was already in the server.");
        Library::CreateLabel(Lib, Elems, "Player: Pixel (PixelDrifter) has Joined.");
        Library::CreateLabel(Lib, Elems, "Player: Rook (ShadowRook) has Joined.");
    }

    // --- Dock & Overlays ---
    Lib.DockTargets = {
        {
            "Configurations",
            false,
            [this]() { return MainWindow && MainWindow->TargetVisible; },
            [this](bool V) { if (MainWindow) MainWindow->SetVisible(V); }
        },
        {
            "Environment",
            true,
            [this]() { return EnvironmentWindow && EnvironmentWindow->TargetVisible; },
            [this](bool V) {
                if (EnvironmentWindow) {
                    EnvironmentWindow->Disabled = !V;
                    EnvironmentWindow->SetVisible(V);
                }
            }
        },
        {
            "Theme",
            true,
            [this]() { return ThemeWindow && ThemeWindow->TargetVisible; },
            [this](bool V) {
                if (ThemeWindow) {
                    ThemeWindow->Disabled = !V;
                    ThemeWindow->SetVisible(V);
                }
            }
        },
        {
            "Activity",
            true,
            [this]() { return ActivityWindow && ActivityWindow->TargetVisible; },
            [this](bool V) {
                if (ActivityWindow) {
                    ActivityWindow->Disabled = !V;
                    ActivityWindow->SetVisible(V);
                }
            }
        },
        {
            "Keybinds",
            false,
            [this]() { return Lib.KeybindsListEnabled; },
            [this](bool V) { Lib.KeybindsListEnabled = V; }
        },
        {
            "Watermark",
            false,
            [this]() { return Lib.WatermarkEnabled; },
            [this](bool V) { Lib.WatermarkEnabled = V; }
        }
    };

    Config::LoadAutoload(Lib);
}

void UI::BitchbotMenu::TickAndRender() {
    if (CustomTitleBox) {
        Lib.DockTitle = FormatTemplate(CustomTitleBox->Get());
    }
    if (CustomWatermarkBox) {
        Lib.WatermarkText = FormatTemplate(CustomWatermarkBox->Get());
    }
    Lib.UpdateAndRender();
}
