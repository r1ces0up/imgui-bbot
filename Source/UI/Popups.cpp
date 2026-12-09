// Source/UI/Popups.cpp

#include "Library.h"

#include "../Core/Drawing/Drawing.h"
#include "../Core/Font/Font.h"
#include "../Core/Texture/Texture.h"

#include <algorithm>
#include <cmath>
#include <cstdio>

namespace UI {
namespace {
    ImVec2 ClampPopupPos(const ImVec2& Desired, const ImVec2& Size, const ImVec2& DisplaySize) {
        const float X = std::floor(std::clamp(Desired.x, 4.0f, std::max(4.0f, DisplaySize.x - Size.x - 4.0f)));
        const float Y = std::floor(std::clamp(Desired.y, 4.0f, std::max(4.0f, DisplaySize.y - Size.y - 4.0f)));
        return ImVec2(X, Y);
    }

    void SyncColorBuffers(UI::PopupState& Popup, const UI::HSVColor& Val) {
        const ImU32 Col = Val.ToU32(false);
        const int R = static_cast<int>((Col >> IM_COL32_R_SHIFT) & 0xFFu);
        const int G = static_cast<int>((Col >> IM_COL32_G_SHIFT) & 0xFFu);
        const int B = static_cast<int>((Col >> IM_COL32_B_SHIFT) & 0xFFu);
        if (Val.HasTransparency) {
            std::snprintf(Popup.RgbBuf, sizeof(Popup.RgbBuf), "%d,%d,%d,%.2f", R, G, B, Val.Transparency);
        }
        else {
            std::snprintf(Popup.RgbBuf, sizeof(Popup.RgbBuf), "%d,%d,%d", R, G, B);
        }
        std::snprintf(Popup.HexBuf, sizeof(Popup.HexBuf), "#%02X%02X%02X", R, G, B);
    }
}

void Library::RenderPopups(float Dt) {
    (void)Dt;
    if (Popup.Kind == PopupKind::None) return;

    const ImGuiIO& IO = ImGui::GetIO();
    const ImVec2 DisplaySize = IO.DisplaySize;
    const ThemeData& Theme = Theme::Current;
    ImFont* MenuFont = Font::GetMenuFont();

    ImVec2 PopSize(120.0f, 40.0f);
    std::shared_ptr<DropdownElement> Drop;
    std::shared_ptr<KeybindElement> Kb;
    std::shared_ptr<ColorPickerElement> Cp;

    if (Popup.Kind == PopupKind::Dropdown) {
        Drop = Popup.Dropdown.lock();
        if (!Drop || Drop->Options.empty()) { ClosePopups(); return; }
        const float FullH = static_cast<float>(Drop->Options.size()) * 19.0f + 4.0f;
        const float H = (Drop->MaxPopupHeight > 0.0f) ? std::min(Drop->MaxPopupHeight, FullH) : FullH;
        PopSize = ImVec2(std::max(60.0f, Popup.Width), H);
    }
    else if (Popup.Kind == PopupKind::BarDropdown) {
        if (Popup.BarButton == nullptr || Popup.BarButton->Options.empty()) { ClosePopups(); return; }
        float MaxW = 50.0f;
        for (const auto& Opt : Popup.BarButton->Options) {
            MaxW = std::max(MaxW, MenuFont->CalcTextSizeA(Font::Tahoma.Size, FLT_MAX, 0.0f, Opt.c_str()).x + 12.0f);
        }
        const float FullH = static_cast<float>(Popup.BarButton->Options.size()) * 18.0f + 4.0f;
        const float H = (Popup.BarButton->DropdownMaxHeight > 0.0f) ? std::min(Popup.BarButton->DropdownMaxHeight, FullH) : FullH;
        if (FullH > H) MaxW += 5.0f;
        PopSize = ImVec2(std::floor(MaxW), H);
    }
    else if (Popup.Kind == PopupKind::KeybindMode) {
        Kb = Popup.Keybind.lock();
        if (!Kb || Kb->Modes.empty()) { ClosePopups(); return; }
        const float BaseH = 38.0f;
        const float ExtraH = Popup.KeybindModeListOpen ? (static_cast<float>(Kb->Modes.size()) * 18.0f + 2.0f) : 0.0f;
        PopSize = ImVec2(99.0f, BaseH + ExtraH);
    }
    else if (Popup.Kind == PopupKind::ColorPicker) {
        Cp = Popup.ColorPicker.lock();
        if (!Cp) { ClosePopups(); return; }
        PopSize = ImVec2(Cp->Value.HasTransparency ? 177.0f : 161.0f, 164.0f);
    }
    else if (Popup.Kind == PopupKind::ColorContext) {
        Cp = Popup.ColorPicker.lock();
        if (!Cp) { ClosePopups(); return; }
        PopSize = ImVec2(45.0f, 57.0f);
    }

    const ImVec2 PopPos = ClampPopupPos(Popup.AnchorPos, PopSize, DisplaySize);
    Popup.LastRectMin = PopPos;
    Popup.LastRectMax = ImVec2(PopPos.x + PopSize.x, PopPos.y + PopSize.y);

    ImGui::SetNextWindowPos(PopPos, ImGuiCond_Always);
    ImGui::SetNextWindowSize(PopSize, ImGuiCond_Always);
    if (Popup.JustOpened) {
        ImGui::SetNextWindowFocus();
        Popup.JustOpened = false;
    }

    const ImGuiWindowFlags Flags =
        ImGuiWindowFlags_NoDecoration |
        ImGuiWindowFlags_NoSavedSettings |
        ImGuiWindowFlags_NoBackground |
        ImGuiWindowFlags_NoMove |
        ImGuiWindowFlags_NoScrollWithMouse |
        ImGuiWindowFlags_NoScrollbar;

    ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding, ImVec2(0.0f, 0.0f));
    ImGui::PushStyleVar(ImGuiStyleVar_WindowBorderSize, 0.0f);
    ImGui::Begin("##BitchbotPopupOverlay", nullptr, Flags);

    const ImVec2 PMin = Drawing::SnapVec(ImGui::GetWindowPos());
    const ImVec2 PMax(PMin.x + PopSize.x, PMin.y + PopSize.y);
    ImDrawList* Draw = ImGui::GetWindowDrawList();

    if (Popup.Kind == PopupKind::Dropdown && Drop) {
        const ImU32 RingCol = Drop->MultiChoice ? Theme.DropdownGradientB : Theme.DropdownGradientA;
        const ImU32 GradTop = Drop->MultiChoice ? Theme.DropdownGradientB : Theme.DropdownGradientA;
        const ImU32 GradBot = Drop->MultiChoice ? Theme.DropdownGradientA : Theme.DropdownGradientB;
        Drawing::AddBezelPanel(Draw, PMin, PMax, GradBot, RingCol, Theme.DropdownOutline, 1.0f);
        Drawing::AddVerticalGradient(Draw, ImVec2(PMin.x + 2.0f, PMin.y + 2.0f), ImVec2(PMax.x - 2.0f, PMax.y - 2.0f), GradTop, GradBot, 1.0f);

        static float DropScroll = 0.0f;
        static std::uint64_t LastDropOwner = 0;
        if (LastDropOwner != Drop->Id) {
            DropScroll = 0.0f;
            LastDropOwner = Drop->Id;
        }

        const ImVec2 ViewMin(PMin.x + 2.0f, PMin.y + 2.0f);
        const ImVec2 ViewMax(PMax.x - 2.0f, PMax.y - 2.0f);
        const float ViewH = ViewMax.y - ViewMin.y;
        const float ContentH = static_cast<float>(Drop->Options.size()) * 19.0f;
        const bool NeedsScroll = (ContentH > ViewH + 0.5f);
        const float MaxScroll = std::max(0.0f, ContentH - ViewH);
        DropScroll = std::clamp(DropScroll, 0.0f, MaxScroll);
        const float ListRight = NeedsScroll ? (ViewMax.x - 4.0f) : ViewMax.x;

        {
            Drawing::ScopedClip Clip(Draw, ViewMin, ImVec2(ListRight, ViewMax.y));
            float Y = ViewMin.y - DropScroll;
            for (int i = 0; i < static_cast<int>(Drop->Options.size()); ++i) {
                const std::string& Opt = Drop->Options[static_cast<std::size_t>(i)];
                const ImVec2 OMin(ViewMin.x, Y);
                const ImVec2 OMax(ListRight, Y + 19.0f);
                if (OMax.y >= ViewMin.y && OMin.y <= ViewMax.y) {
                    ImGui::SetCursorScreenPos(OMin);
                    char OptId[64];
                    std::snprintf(OptId, sizeof(OptId), "##DropOpt_%d", i);
                    const bool Clicked = ImGui::InvisibleButton(OptId, ImVec2(OMax.x - OMin.x, 19.0f));
                    const bool Hovered = ImGui::IsItemHovered();
                    const bool Selected = Drop->IsOptionSelected(Opt);

                    if (Hovered) {
                        Draw->AddRectFilled(OMin, OMax, Theme.ContrastA);
                    }
                    Drawing::AddTextCenteredY(
                        Draw, MenuFont, Font::Tahoma.Size,
                        OMin.x + 3.0f, (OMin.y + OMax.y) * 0.5f,
                        Opt.c_str(), (Selected || Hovered) ? Theme.TextA : Theme.TextB,
                        Theme.TextStrokeEnabled, Theme.TextStrokeColor, 1.0f
                    );

                    if (Clicked) {
                        Drop->ToggleOption(Opt);
                        if (!Drop->MultiChoice) {
                            ClosePopups();
                            break;
                        }
                    }
                }
                Y += 19.0f;
            }
        }

        if (NeedsScroll && ViewH > 4.0f) {
            Draw->AddRectFilled(ImVec2(ViewMax.x - 4.0f, ViewMin.y), ViewMax, Theme.Outline);
            const float ThumbH = std::max(10.0f, std::floor(ViewH * (ViewH / ContentH)));
            const float ThumbY = std::floor(ViewMin.y + (ViewH - ThumbH) * (MaxScroll > 0.0f ? DropScroll / MaxScroll : 0.0f));
            Draw->AddRectFilled(ImVec2(ViewMax.x - 3.0f, ThumbY), ImVec2(ViewMax.x - 1.0f, ThumbY + ThumbH), Theme.AccentA);

            if (IO.MouseWheel != 0.0f && ImGui::IsMouseHoveringRect(ViewMin, ViewMax)) {
                DropScroll = std::clamp(DropScroll - IO.MouseWheel * 22.0f, 0.0f, MaxScroll);
            }
        }
    }
    else if (Popup.Kind == PopupKind::BarDropdown && Popup.BarButton != nullptr) {
        auto* Btn = Popup.BarButton;
        Drawing::AddBezelPanel(Draw, PMin, PMax, Theme.ContrastA, Theme.ContrastA, Theme.Outline, 1.0f);

        static float BarScroll = 0.0f;
        const ImVec2 ViewMin(PMin.x + 2.0f, PMin.y + 2.0f);
        const ImVec2 ViewMax(PMax.x - 2.0f, PMax.y - 2.0f);
        const float ViewH = ViewMax.y - ViewMin.y;
        const float ContentH = static_cast<float>(Btn->Options.size()) * 18.0f;
        const bool NeedsScroll = (ContentH > ViewH + 0.5f);
        const float MaxScroll = std::max(0.0f, ContentH - ViewH);
        BarScroll = std::clamp(BarScroll, 0.0f, MaxScroll);
        const float ListRight = NeedsScroll ? (ViewMax.x - 4.0f) : ViewMax.x;

        {
            Drawing::ScopedClip Clip(Draw, ViewMin, ImVec2(ListRight, ViewMax.y));
            float Y = ViewMin.y - BarScroll;
            for (int i = 0; i < static_cast<int>(Btn->Options.size()); ++i) {
                const std::string& Opt = Btn->Options[static_cast<std::size_t>(i)];
                const ImVec2 OMin(ViewMin.x, Y);
                const ImVec2 OMax(ListRight, Y + 18.0f);
                ImGui::SetCursorScreenPos(OMin);
                char OptId[64];
                std::snprintf(OptId, sizeof(OptId), "##BarOpt_%d", i);
                const bool Clicked = ImGui::InvisibleButton(OptId, ImVec2(OMax.x - OMin.x, 18.0f));
                const bool Hovered = ImGui::IsItemHovered();
                const bool Selected = (Opt == Btn->Text);

                if (Hovered) Draw->AddRectFilled(OMin, OMax, Theme.ContrastB);
                Drawing::AddTextCenteredY(
                    Draw, MenuFont, Font::Tahoma.Size,
                    OMin.x + 3.0f, (OMin.y + OMax.y) * 0.5f,
                    Opt.c_str(), (Selected || Hovered) ? Theme.TextA : Theme.TextB,
                    Theme.TextStrokeEnabled, Theme.TextStrokeColor, 1.0f
                );

                if (Clicked) {
                    Btn->Text = Opt;
                    if (Btn->OnSelect) Btn->OnSelect(Opt);
                    ClosePopups();
                    break;
                }
                Y += 18.0f;
            }
        }

        if (NeedsScroll && ViewH > 4.0f) {
            Draw->AddRectFilled(ImVec2(ViewMax.x - 4.0f, ViewMin.y), ViewMax, Theme.Outline);
            const float ThumbH = std::max(10.0f, std::floor(ViewH * (ViewH / ContentH)));
            const float ThumbY = std::floor(ViewMin.y + (ViewH - ThumbH) * (MaxScroll > 0.0f ? BarScroll / MaxScroll : 0.0f));
            Draw->AddRectFilled(ImVec2(ViewMax.x - 3.0f, ThumbY), ImVec2(ViewMax.x - 1.0f, ThumbY + ThumbH), Theme.AccentA);
            if (IO.MouseWheel != 0.0f && ImGui::IsMouseHoveringRect(ViewMin, ViewMax)) {
                BarScroll = std::clamp(BarScroll - IO.MouseWheel * 20.0f, 0.0f, MaxScroll);
            }
        }
    }
    else if (Popup.Kind == PopupKind::KeybindMode && Kb) {
        // Top header frame (99x38)
        const ImVec2 HeaderMax(PMin.x + 99.0f, PMin.y + 38.0f);
        Drawing::AddBezelPanel(Draw, PMin, HeaderMax, Theme.ContrastB, Theme.ContrastA, Theme.Outline, 1.0f);
        Drawing::AddHorizontalAccentBar(Draw, PMin, 99.0f, Theme.AccentA, Theme.AccentB, Theme.Outline, 1.0f);
        Drawing::AddVerticalGradient(Draw, ImVec2(PMin.x + 2.0f, PMin.y + 4.0f), ImVec2(HeaderMax.x - 2.0f, PMin.y + 20.0f), Theme.ContrastA, Theme.ContrastB, 1.0f);

        // "Mode Selection" title placed cleanly below the 4px accent bar
        Drawing::AddTextCenteredY(
            Draw, MenuFont, Font::Tahoma.Size,
            PMin.x + 4.0f, PMin.y + 11.0f,
            "Mode Selection", Theme.TextA,
            Theme.TextStrokeEnabled, Theme.TextStrokeColor, 1.0f
        );

        // Selector box (93x17)
        const ImVec2 SelMin(PMin.x + 3.0f, PMin.y + 18.0f);
        const ImVec2 SelMax(HeaderMax.x - 3.0f, HeaderMax.y - 3.0f);
        ImGui::SetCursorScreenPos(SelMin);
        if (ImGui::InvisibleButton("##KbModeSel", ImVec2(SelMax.x - SelMin.x, SelMax.y - SelMin.y))) {
            Popup.KeybindModeListOpen = !Popup.KeybindModeListOpen;
        }
        Drawing::AddBezelPanel(Draw, SelMin, SelMax, Theme.ContrastA, Theme.ContrastA, Theme.Outline, 1.0f);
        Drawing::AddVerticalGradient(Draw, ImVec2(SelMin.x + 2.0f, SelMin.y + 2.0f), ImVec2(SelMax.x - 2.0f, SelMax.y - 2.0f), Theme.ContrastB, Theme.ContrastA, 1.0f);
        Drawing::AddTextCenteredY(
            Draw, MenuFont, Font::Tahoma.Size,
            SelMin.x + 4.0f, (SelMin.y + SelMax.y) * 0.5f,
            Kb->Mode.c_str(), Theme.TextA,
            Theme.TextStrokeEnabled, Theme.TextStrokeColor, 1.0f
        );
        const auto& Minus = Texture::Get(Texture::Asset::MinusIcon);
        if (Minus.Id != ImTextureID_Invalid) {
            const ImVec2 IMin(SelMax.x - 9.0f, std::floor((SelMin.y + SelMax.y) * 0.5f - 1.0f));
            Drawing::AddTexture(Draw, Minus.Id, IMin, ImVec2(IMin.x + 5.0f, IMin.y + 3.0f), Theme.White, false, 1.0f);
        }

        if (Popup.KeybindModeListOpen) {
            const ImVec2 ListMin(SelMin.x, SelMax.y - 1.0f);
            const ImVec2 ListMax(SelMax.x, PMax.y);
            Drawing::AddBezelPanel(Draw, ListMin, ListMax, Theme.ContrastB, Theme.ContrastA, Theme.Outline, 1.0f);

            float Y = ListMin.y + 1.0f;
            for (int i = 0; i < static_cast<int>(Kb->Modes.size()); ++i) {
                const std::string& ModeName = Kb->Modes[static_cast<std::size_t>(i)];
                const ImVec2 MMin(ListMin.x + 2.0f, Y);
                const ImVec2 MMax(ListMax.x - 2.0f, Y + 18.0f);
                ImGui::SetCursorScreenPos(MMin);
                char ModeId[64];
                std::snprintf(ModeId, sizeof(ModeId), "##KbModeOpt_%d", i);
                const bool Clicked = ImGui::InvisibleButton(ModeId, ImVec2(MMax.x - MMin.x, 18.0f));
                const bool Hovered = ImGui::IsItemHovered();
                const bool Selected = (ModeName == Kb->Mode);

                if (Hovered) Draw->AddRectFilled(MMin, MMax, Theme.ContrastA);
                Drawing::AddTextCenteredY(
                    Draw, MenuFont, Font::Tahoma.Size,
                    MMin.x + 3.0f, (MMin.y + MMax.y) * 0.5f,
                    ModeName.c_str(), (Selected || Hovered) ? Theme.TextA : Theme.TextB,
                    Theme.TextStrokeEnabled, Theme.TextStrokeColor, 1.0f
                );

                if (Clicked) {
                    Kb->SetMode(ModeName, true);
                    Popup.KeybindModeListOpen = false;
                }
                Y += 18.0f;
            }
        }
    }
    else if (Popup.Kind == PopupKind::ColorPicker && Cp) {
        Drawing::AddBezelPanel(Draw, PMin, PMax, Theme.ContrastB, Theme.ContrastA, Theme.Outline, 1.0f);
        Drawing::AddHorizontalAccentBar(Draw, PMin, PopSize.x, Theme.AccentA, Theme.AccentB, Theme.Outline, 1.0f);

        const ImVec2 InMin(PMin.x + 2.0f, PMin.y + 4.0f);
        const ImVec2 InMax(PMax.x - 2.0f, PMax.y - 2.0f);

        // Valsat (136x112) at (InMin.x + 2, InMin.y + 2)
        const ImVec2 VsMin(InMin.x + 2.0f, InMin.y + 2.0f);
        const ImVec2 VsMax(VsMin.x + 136.0f, VsMin.y + 112.0f);
        ImGui::SetCursorScreenPos(VsMin);
        ImGui::InvisibleButton("##CpValsat", ImVec2(136.0f, 112.0f));
        if (ImGui::IsItemActivated()) Popup.DragValsat = true;
        if (Popup.DragValsat) {
            if (!ImGui::IsMouseDown(ImGuiMouseButton_Left)) {
                Popup.DragValsat = false;
            }
            else {
                const float NX = std::clamp((IO.MousePos.x - VsMin.x) / 136.0f, 0.0f, 1.0f);
                const float NY = std::clamp((IO.MousePos.y - VsMin.y) / 112.0f, 0.0f, 1.0f);
                HSVColor Next = Cp->Value;
                Next.S = NX; // Left = white (S=0), Right = pure hue (S=1)
                Next.V = 1.0f - NY;
                Cp->SetHSV(Next, true);
                SyncColorBuffers(Popup, Next);
            }
        }

        // Pure hue background + Colorpicker Valsat.png overlay
        const ImU32 PureHue = HSVColor{ Cp->Value.H, 1.0f, 1.0f, 0.0f, false }.ToU32(false);
        Draw->AddRectFilled(VsMin, VsMax, PureHue);
        const auto& ValsatTex = Texture::Get(Texture::Asset::ColorpickerValsat);
        if (ValsatTex.Id != ImTextureID_Invalid) {
            Drawing::AddTexture(Draw, ValsatTex.Id, VsMin, VsMax, Theme.White, false, 1.0f);
        }
        Draw->AddRect(VsMin, VsMax, Theme.Outline);

        // Valsat cursor (2x2 with 1px Outline)
        const float CurX = std::floor(VsMin.x + Cp->Value.S * 134.0f);
        const float CurY = std::floor(VsMin.y + (1.0f - Cp->Value.V) * 110.0f);
        Drawing::AddOutlinedRect(Draw, ImVec2(CurX - 1.0f, CurY - 1.0f), ImVec2(CurX + 3.0f, CurY + 3.0f), IM_COL32(255, 255, 255, 200), Theme.Outline, 1.0f);

        // Hue bar (12x154) at (InMin.x + 142, InMin.y + 2)
        const ImVec2 HueMin(InMin.x + 142.0f, InMin.y + 2.0f);
        const ImVec2 HueMax(HueMin.x + 12.0f, InMax.y - 2.0f);
        const float HueH = HueMax.y - HueMin.y;
        ImGui::SetCursorScreenPos(HueMin);
        ImGui::InvisibleButton("##CpHue", ImVec2(12.0f, HueH));
        if (ImGui::IsItemActivated()) Popup.DragHue = true;
        if (Popup.DragHue) {
            if (!ImGui::IsMouseDown(ImGuiMouseButton_Left)) {
                Popup.DragHue = false;
            }
            else {
                const float NY = std::clamp((IO.MousePos.y - HueMin.y) / HueH, 0.0f, 1.0f);
                HSVColor Next = Cp->Value;
                Next.H = 1.0f - NY; // Rotated 180° Colorpicker Hue2.png
                Cp->SetHSV(Next, true);
                SyncColorBuffers(Popup, Next);
            }
        }

        const auto& HueTex = Texture::Get(Texture::Asset::ColorpickerHue2);
        if (HueTex.Id != ImTextureID_Invalid) {
            Drawing::AddTexture(Draw, HueTex.Id, HueMin, HueMax, Theme.White, true, 1.0f);
        }
        Draw->AddRect(HueMin, HueMax, Theme.Outline);

        const float HueCurY = std::floor(HueMin.y + (1.0f - Cp->Value.H) * (HueH - 2.0f));
        Drawing::AddOutlinedRect(Draw, ImVec2(HueMin.x, HueCurY - 1.0f), ImVec2(HueMax.x, HueCurY + 3.0f), IM_COL32(255, 255, 255, 180), Theme.Outline, 1.0f);

        // Transparency bar (12x154) when HasTransparency
        if (Cp->Value.HasTransparency) {
            const ImVec2 TrMin(InMin.x + 158.0f, InMin.y + 2.0f);
            const ImVec2 TrMax(TrMin.x + 12.0f, InMax.y - 2.0f);
            const float TrH = TrMax.y - TrMin.y;
            ImGui::SetCursorScreenPos(TrMin);
            ImGui::InvisibleButton("##CpAlpha", ImVec2(12.0f, TrH));
            if (ImGui::IsItemActivated()) Popup.DragAlpha = true;
            if (Popup.DragAlpha) {
                if (!ImGui::IsMouseDown(ImGuiMouseButton_Left)) {
                    Popup.DragAlpha = false;
                }
                else {
                    HSVColor Next = Cp->Value;
                    Next.Transparency = std::clamp((IO.MousePos.y - TrMin.y) / TrH, 0.0f, 1.0f);
                    Cp->SetHSV(Next, true);
                    SyncColorBuffers(Popup, Next);
                }
            }

            // Checkerboard backdrop + opaque-to-transparent gradient
            Drawing::AddOutlinedRect(Draw, TrMin, TrMax, IM_COL32(22, 22, 22, 255), Theme.Outline, 1.0f);
            for (int cy = 0; cy < static_cast<int>(TrH - 2.0f); cy += 4) {
                for (int cx = 0; cx < 10; cx += 4) {
                    if (((cx / 4) + (cy / 4)) % 2 == 0) {
                        Draw->AddRectFilled(
                            ImVec2(TrMin.x + 1.0f + cx, TrMin.y + 1.0f + cy),
                            ImVec2(std::min(TrMax.x - 1.0f, TrMin.x + 5.0f + cx), std::min(TrMax.y - 1.0f, TrMin.y + 5.0f + cy)),
                            IM_COL32(55, 55, 55, 255)
                        );
                    }
                }
            }
            const ImU32 OpaqueCol = Cp->Value.ToU32(false);
            Drawing::AddVerticalGradient(Draw, ImVec2(TrMin.x + 1.0f, TrMin.y + 1.0f), ImVec2(TrMax.x - 1.0f, TrMax.y - 1.0f), OpaqueCol, Drawing::ApplyAlpha(OpaqueCol, 0.0f), 1.0f);

            const float TrCurY = std::floor(TrMin.y + Cp->Value.Transparency * (TrH - 2.0f));
            Drawing::AddOutlinedRect(Draw, ImVec2(TrMin.x, TrCurY - 1.0f), ImVec2(TrMax.x, TrCurY + 3.0f), IM_COL32(255, 255, 255, 180), Theme.Outline, 1.0f);
        }

        // Editable RGB(A) box (136x16)
        const ImVec2 RgbMin(InMin.x + 2.0f, InMax.y - 38.0f);
        const ImVec2 RgbMax(RgbMin.x + 136.0f, RgbMin.y + 16.0f);
        Drawing::AddBezelPanel(Draw, RgbMin, RgbMax, Theme.ContrastB, Theme.ContrastA, Theme.ContrastD, 1.0f);
        {
            Drawing::ScopedClip Clip(Draw, ImVec2(RgbMin.x + 2.0f, RgbMin.y + 2.0f), ImVec2(RgbMax.x - 2.0f, RgbMax.y - 2.0f));
            ImGui::SetCursorScreenPos(ImVec2(RgbMin.x + 4.0f, RgbMin.y + 2.0f));
            ImGui::SetNextItemWidth(128.0f);
            ImGui::PushFont(MenuFont);
            ImGui::PushStyleColor(ImGuiCol_FrameBg, IM_COL32(0, 0, 0, 0));
            ImGui::PushStyleColor(ImGuiCol_Text, Theme.TextA);
            ImGui::PushStyleVar(ImGuiStyleVar_FramePadding, ImVec2(0.0f, 0.0f));
            if (ImGui::InputText("##CpRgb", Popup.RgbBuf, sizeof(Popup.RgbBuf), ImGuiInputTextFlags_EnterReturnsTrue)) {
                int R = 255, G = 255, B = 255;
                float T = Cp->Value.Transparency;
                const int Parsed = std::sscanf(Popup.RgbBuf, "%d , %d , %d , %f", &R, &G, &B, &T);
                if (Parsed >= 3) {
                    const ImU32 NewCol = IM_COL32(std::clamp(R, 0, 255), std::clamp(G, 0, 255), std::clamp(B, 0, 255), 255);
                    Cp->FromRGB(NewCol, true, (Cp->Value.HasTransparency && Parsed == 4) ? std::clamp(T, 0.0f, 1.0f) : -1.0f);
                    SyncColorBuffers(Popup, Cp->Value);
                }
            }
            ImGui::PopStyleVar();
            ImGui::PopStyleColor(2);
            ImGui::PopFont();
        }

        // Editable Hex box (136x16)
        const ImVec2 HexMin(InMin.x + 2.0f, InMax.y - 18.0f);
        const ImVec2 HexMax(HexMin.x + 136.0f, HexMin.y + 16.0f);
        Drawing::AddBezelPanel(Draw, HexMin, HexMax, Theme.ContrastB, Theme.ContrastA, Theme.ContrastD, 1.0f);
        {
            Drawing::ScopedClip Clip(Draw, ImVec2(HexMin.x + 2.0f, HexMin.y + 2.0f), ImVec2(HexMax.x - 2.0f, HexMax.y - 2.0f));
            ImGui::SetCursorScreenPos(ImVec2(HexMin.x + 4.0f, HexMin.y + 2.0f));
            ImGui::SetNextItemWidth(128.0f);
            ImGui::PushFont(MenuFont);
            ImGui::PushStyleColor(ImGuiCol_FrameBg, IM_COL32(0, 0, 0, 0));
            ImGui::PushStyleColor(ImGuiCol_Text, Theme.TextA);
            ImGui::PushStyleVar(ImGuiStyleVar_FramePadding, ImVec2(0.0f, 0.0f));
            if (ImGui::InputText("##CpHex", Popup.HexBuf, sizeof(Popup.HexBuf), ImGuiInputTextFlags_EnterReturnsTrue)) {
                unsigned int R = 255, G = 255, B = 255;
                const char* Src = (Popup.HexBuf[0] == '#') ? (Popup.HexBuf + 1) : Popup.HexBuf;
                if (std::sscanf(Src, "%02x%02x%02x", &R, &G, &B) == 3) {
                    Cp->FromRGB(IM_COL32(R, G, B, 255), true);
                    SyncColorBuffers(Popup, Cp->Value);
                }
                else {
                    SyncColorBuffers(Popup, Cp->Value);
                }
            }
            ImGui::PopStyleVar();
            ImGui::PopStyleColor(2);
            ImGui::PopFont();
        }
    }
    else if (Popup.Kind == PopupKind::ColorContext && Cp) {
        Drawing::AddBezelPanel(Draw, PMin, PMax, Theme.ContrastA, Theme.ContrastA, Theme.Outline, 1.0f);
        Drawing::AddHorizontalAccentBar(Draw, PMin, PopSize.x, Theme.AccentA, Theme.AccentB, Theme.Outline, 1.0f);

        const char* Labels[3] = { "Copy", "Paste", "Reset" };
        for (int i = 0; i < 3; ++i) {
            const ImVec2 BMin(PMin.x + 2.0f, PMin.y + 5.0f + static_cast<float>(i) * 17.0f);
            const ImVec2 BMax(PMax.x - 2.0f, BMin.y + 16.0f);
            ImGui::SetCursorScreenPos(BMin);
            char IdBuf[32];
            std::snprintf(IdBuf, sizeof(IdBuf), "##CpCtx_%d", i);
            const bool Clicked = ImGui::InvisibleButton(IdBuf, ImVec2(BMax.x - BMin.x, 16.0f));
            const bool Hovered = ImGui::IsItemHovered();

            if (Hovered) Draw->AddRectFilled(BMin, BMax, Theme.ContrastB);
            Drawing::AddTextCentered(
                Draw, MenuFont, Font::Tahoma.Size,
                BMin, BMax, Labels[i], Theme.TextA,
                Theme.TextStrokeEnabled, Theme.TextStrokeColor, 1.0f
            );

            if (Clicked) {
                if (i == 0) {
                    CopiedColor = Cp->Value;
                    HasCopiedColor = true;
                    const ImU32 C = Cp->Value.ToU32(false);
                    char ClipStr[64];
                    std::snprintf(ClipStr, sizeof(ClipStr), "%u, %u, %u, %.2f",
                        (C >> IM_COL32_R_SHIFT) & 0xFFu,
                        (C >> IM_COL32_G_SHIFT) & 0xFFu,
                        (C >> IM_COL32_B_SHIFT) & 0xFFu,
                        Cp->Value.HasTransparency ? Cp->Value.Transparency : 0.0f);
                    ImGui::SetClipboardText(ClipStr);
                }
                else if (i == 1 && HasCopiedColor) {
                    HSVColor Pasted = CopiedColor;
                    Pasted.HasTransparency = Cp->Value.HasTransparency;
                    if (!Pasted.HasTransparency) Pasted.Transparency = 0.0f;
                    Cp->SetHSV(Pasted, true);
                }
                else if (i == 2) {
                    Cp->SetHSV(Cp->DefaultValue, true);
                }
                ClosePopups();
                break;
            }
        }
    }

    ImGui::End();
    ImGui::PopStyleVar(2);
}
} // namespace UI
