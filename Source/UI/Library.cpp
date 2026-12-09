// Source/UI/Library.cpp

#include "Library.h"

#include "../Core/Drawing/Drawing.h"
#include "../Core/Font/Font.h"
#include "../Core/Texture/Texture.h"

#include <algorithm>
#include <cmath>
#include <cstdio>

namespace UI {
namespace {
    constexpr float kFadeDuration = 0.20f;
    constexpr float kHoverDuration = 0.15f;
    constexpr float kNotifyFadeDuration = 0.15f;
}

bool RenderContext::HitButton(const char* StrId, const ImVec2& Min, const ImVec2& Max, bool* OutHovered, bool* OutHeld, ImGuiButtonFlags Flags) const {
    const ImVec2 CMin(std::max(Min.x, ClipMin.x), std::max(Min.y, ClipMin.y));
    const ImVec2 CMax(std::min(Max.x, ClipMax.x), std::min(Max.y, ClipMax.y));
    if (CMax.x <= CMin.x || CMax.y <= CMin.y) {
        if (OutHovered) *OutHovered = false;
        if (OutHeld) *OutHeld = false;
        return false;
    }

    ImGui::SetCursorScreenPos(CMin);
    const bool Clicked = ImGui::InvisibleButton(StrId, ImVec2(CMax.x - CMin.x, CMax.y - CMin.y), Flags);
    if (OutHovered) *OutHovered = ImGui::IsItemHovered();
    if (OutHeld) *OutHeld = ImGui::IsItemActive();
    return Clicked;
}

bool RenderContext::IsRectHovered(const ImVec2& Min, const ImVec2& Max) const {
    const ImVec2 CMin(std::max(Min.x, ClipMin.x), std::max(Min.y, ClipMin.y));
    const ImVec2 CMax(std::min(Max.x, ClipMax.x), std::min(Max.y, ClipMax.y));
    if (CMax.x <= CMin.x || CMax.y <= CMin.y) return false;
    return ImGui::IsMouseHoveringRect(CMin, CMax) && ImGui::IsWindowHovered(ImGuiHoveredFlags_AllowWhenBlockedByActiveItem);
}

ImU32 ElementBase::ResolveLabelColor(const ThemeData& Theme) const {
    switch (Style) {
        case LabelStyle::Unsafe:  return Theme.Unsafe;
        case LabelStyle::Indev:   return Theme.Indev;
        case LabelStyle::Blocked: return Theme.Blocked;
        default:                  return Theme.TextA;
    }
}

void WindowObject::SetVisible(bool NewVisible, bool Immediate) {
    TargetVisible = NewVisible;
    if (Immediate) {
        Visible = NewVisible;
        Alpha = NewVisible ? 1.0f : 0.0f;
    }
    else if (NewVisible) {
        Visible = true;
    }
    if (OnVisibilityChanged) {
        OnVisibilityChanged(NewVisible);
    }
}

std::shared_ptr<TabObject> WindowObject::AddTab(const std::string& TabName, bool Opened) {
    auto Tab = std::make_shared<TabObject>();
    Tab->OwnerLib = OwnerLib;
    Tab->Id = OwnerLib ? OwnerLib->AllocId() : 0;
    Tab->Name = TabName;
    if (Opened) {
        ActiveTab = static_cast<int>(Tabs.size());
    }
    Tabs.push_back(Tab);
    return Tab;
}

TabObject* WindowObject::RootTab() {
    if (HasTabs) {
        if (Tabs.empty()) return nullptr;
        const int Clamped = std::clamp(ActiveTab, 0, static_cast<int>(Tabs.size()) - 1);
        return Tabs[static_cast<std::size_t>(Clamped)].get();
    }
    if (!DirectTab) {
        DirectTab = std::make_shared<TabObject>();
        DirectTab->OwnerLib = OwnerLib;
        DirectTab->Id = OwnerLib ? OwnerLib->AllocId() : 0;
        DirectTab->Name = Name;
    }
    return DirectTab.get();
}

void WindowObject::Render(Library& Lib, float Dt) {
    const float TargetAlpha = TargetVisible ? 1.0f : 0.0f;
    Alpha = Drawing::Approach(Alpha, TargetAlpha, kFadeDuration, Dt);
    if (!TargetVisible && Alpha <= 0.001f) {
        Visible = false;
        return;
    }
    if (!Visible && TargetVisible) {
        Visible = true;
    }
    if (Alpha <= 0.001f) return;

    const ImGuiIO& IO = ImGui::GetIO();
    const ImVec2 DisplaySize = IO.DisplaySize;
    if (!PosInitialized) {
        Pos.x = std::floor((DisplaySize.x - Size.x) * 0.5f);
        Pos.y = std::floor((DisplaySize.y - Size.y) * 0.5f);
        PosInitialized = true;
    }

    ImGui::SetNextWindowPos(Pos, ImGuiCond_FirstUseEver);
    ImGui::SetNextWindowSize(Size, ImGuiCond_Always);

    const ImGuiWindowFlags WinFlags =
        ImGuiWindowFlags_NoDecoration |
        ImGuiWindowFlags_NoSavedSettings |
        ImGuiWindowFlags_NoBackground |
        ImGuiWindowFlags_NoScrollWithMouse |
        ImGuiWindowFlags_NoScrollbar |
        ImGuiWindowFlags_NoMove;

    char WinId[64];
    std::snprintf(WinId, sizeof(WinId), "##BitchbotWindow_%llu", static_cast<unsigned long long>(Id));

    ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding, ImVec2(0.0f, 0.0f));
    ImGui::PushStyleVar(ImGuiStyleVar_WindowBorderSize, 0.0f);
    ImGui::Begin(WinId, nullptr, WinFlags);

    const ImVec2 WMin = Drawing::SnapVec(ImGui::GetWindowPos());
    const ImVec2 WMax(WMin.x + Size.x, WMin.y + Size.y);
    ImDrawList* Draw = ImGui::GetWindowDrawList();
    const ThemeData& Theme = Theme::Current;
    ImFont* MenuFont = Font::GetMenuFont();

    // Drag ONLY on the 20px top header strip (never overlapping the Tab Bar at y+22)
    ImGui::SetCursorScreenPos(WMin);
    char DragId[64];
    std::snprintf(DragId, sizeof(DragId), "##WinDrag_%llu", static_cast<unsigned long long>(Id));
    ImGui::InvisibleButton(DragId, ImVec2(Size.x, 20.0f));
    if (ImGui::IsItemActive() && ImGui::IsMouseDragging(ImGuiMouseButton_Left)) {
        Pos.x += IO.MouseDelta.x;
        Pos.y += IO.MouseDelta.y;
        Pos.x = std::floor(std::clamp(Pos.x, -Size.x + 40.0f, std::max(0.0f, DisplaySize.x - 40.0f)));
        Pos.y = std::floor(std::clamp(Pos.y, 0.0f, std::max(0.0f, DisplaySize.y - 24.0f)));
        ImGui::SetWindowPos(Pos);
        Lib.ClosePopups();
    }
    Pos = ImGui::GetWindowPos();

    // Outer double-bezel (Outline + ContrastA ring + ContrastB body)
    Drawing::AddBezelPanel(Draw, WMin, WMax, Theme.ContrastB, Theme.ContrastA, Theme.Outline, Alpha);

    // 4px top accent bar strictly inside [WMin.y, WMin.y + 4]
    Drawing::AddHorizontalAccentBar(Draw, WMin, Size.x, Theme.AccentA, Theme.AccentB, Theme.Outline, Alpha);

    // 32px header gradient (ContrastA -> ContrastB) inside the 2px bezel below accent bar
    Drawing::AddVerticalGradient(
        Draw,
        ImVec2(WMin.x + 2.0f, WMin.y + 4.0f),
        ImVec2(WMax.x - 2.0f, WMin.y + 36.0f),
        Theme.ContrastA, Theme.ContrastB, Alpha
    );

    // Window title centered vertically inside the 16px header above Background (y+4..y+20)
    Drawing::AddTextCenteredY(
        Draw, MenuFont, Font::Tahoma.Size,
        WMin.x + 4.0f, WMin.y + 11.5f,
        Name.c_str(), Theme.TextA,
        Theme.TextStrokeEnabled, Theme.TextStrokeColor, Alpha
    );

    // Content square inset (8, 20) -> (W-8, H-8): double-bezel ContrastA ring + Outline border + ContrastB fill
    const ImVec2 BgMin(WMin.x + 8.0f, WMin.y + 20.0f);
    const ImVec2 BgMax(WMax.x - 8.0f, WMax.y - 8.0f);
    Drawing::AddBezelPanel(Draw, BgMin, BgMax, Theme.ContrastB, Theme.ContrastA, Theme.Outline, Alpha);

    ImVec2 ContentMin(BgMin.x + 2.0f, BgMin.y + 2.0f);
    ImVec2 ContentMax(BgMax.x - 2.0f, BgMax.y - 2.0f);

    if (HasTabs) {
        // TabOutline inset (2, 2) from Background
        const ImVec2 TabOutMin(BgMin.x + 2.0f, BgMin.y + 2.0f);
        const ImVec2 TabOutMax(BgMax.x - 2.0f, BgMax.y - 2.0f);
        Drawing::AddOutlinedRect(Draw, TabOutMin, TabOutMax, Theme.ContrastB, Theme.Outline, Alpha);

        // TabHeader: 22px tall inside TabOutline
        const ImVec2 HeaderMin(TabOutMin.x + 1.0f, TabOutMin.y);
        const ImVec2 HeaderMax(TabOutMax.x - 1.0f, TabOutMin.y + 22.0f);
        Drawing::AddHorizontalAccentBar(Draw, HeaderMin, HeaderMax.x - HeaderMin.x, Theme.AccentA, Theme.AccentB, Theme.Outline, Alpha);
        Drawing::AddVerticalGradient(
            Draw,
            ImVec2(HeaderMin.x, HeaderMin.y + 4.0f),
            ImVec2(HeaderMax.x, HeaderMax.y - 1.0f),
            Theme.ContrastC, Theme.ContrastD, Alpha
        );
        // Bottom 1px Outline divider at y = HeaderMax.y - 1
        Draw->AddRectFilled(
            ImVec2(HeaderMin.x, HeaderMax.y - 1.0f),
            HeaderMax,
            Drawing::ApplyAlpha(Theme.Outline, Alpha)
        );

        // TabInline below TabHeader: 1px ContrastA ring + ContrastB body
        const ImVec2 TabInMin(TabOutMin.x + 1.0f, TabOutMin.y + 22.0f);
        const ImVec2 TabInMax(TabOutMax.x - 1.0f, TabOutMax.y - 1.0f);
        Drawing::AddOutlinedRect(Draw, TabInMin, TabInMax, Theme.ContrastB, Theme.ContrastA, Alpha);

        // TabAccent: 30px top gradient (ContrastA -> ContrastB) inside TabHolder
        Drawing::AddVerticalGradient(
            Draw,
            ImVec2(TabInMin.x + 1.0f, TabInMin.y),
            ImVec2(TabInMax.x - 1.0f, std::min(TabInMax.y - 1.0f, TabInMin.y + 30.0f)),
            Theme.ContrastA, Theme.ContrastB, Alpha
        );

        // Render tab buttons along HeaderMin..HeaderMax
        float TabX = HeaderMin.x;
        for (int i = 0; i < static_cast<int>(Tabs.size()); ++i) {
            auto& Tab = Tabs[static_cast<std::size_t>(i)];
            const ImVec2 TextSz = MenuFont->CalcTextSizeA(Font::Tahoma.Size, FLT_MAX, 0.0f, Tab->Name.c_str());
            const float TabW = std::floor(TextSz.x + 16.0f);
            const ImVec2 TMin(TabX, HeaderMin.y + 4.0f);
            const ImVec2 TMax(std::min(HeaderMax.x, TabX + TabW), HeaderMax.y - 1.0f);
            if (TMax.x - TMin.x <= 2.0f) break;

            const bool IsActive = (i == ActiveTab);
            ImGui::SetCursorScreenPos(TMin);
            char TabBtnId[64];
            std::snprintf(TabBtnId, sizeof(TabBtnId), "##Tab_%llu_%d", static_cast<unsigned long long>(Id), i);
            const bool Clicked = ImGui::InvisibleButton(TabBtnId, ImVec2(TMax.x - TMin.x, TMax.y - TMin.y));
            const bool Hovered = ImGui::IsItemHovered();

            if (Clicked && ActiveTab != i) {
                ActiveTab = i;
                Lib.ClosePopups();
            }

            Tab->HoverAnim = Drawing::Approach(Tab->HoverAnim, (IsActive || Hovered) ? 1.0f : 0.0f, kHoverDuration, Dt);
            const ImU32 BgCol = Drawing::LerpColor(Theme.ContrastB, Theme.ContrastA, Tab->HoverAnim);
            const ImU32 TxtCol = Drawing::LerpColor(Theme.TextB, Theme.TextA, Tab->HoverAnim);

            // Right 1px Outline divider
            Draw->AddRectFilled(
                ImVec2(TMax.x - 1.0f, TMin.y),
                ImVec2(TMax.x, TMax.y + (IsActive ? 1.0f : 0.0f)),
                Drawing::ApplyAlpha(Theme.Outline, Alpha)
            );
            // Tab interior (active tab extends 1px down over the bottom outline into TabInline)
            Draw->AddRectFilled(
                TMin,
                ImVec2(TMax.x - 1.0f, TMax.y + (IsActive ? 1.0f : 0.0f)),
                Drawing::ApplyAlpha(BgCol, Alpha)
            );

            Drawing::AddTextCentered(
                Draw, MenuFont, Font::Tahoma.Size,
                TMin, ImVec2(TMax.x - 1.0f, TMax.y),
                Tab->Name.c_str(), TxtCol,
                Theme.TextStrokeEnabled, Theme.TextStrokeColor, Alpha
            );

            TabX += TabW;
        }

        // Luau SectionsHolder: Position (3, 4), Size (W - 6, H - 8) inside TabHolder
        ContentMin = ImVec2(TabInMin.x + 4.0f, TabInMin.y + 4.0f);
        ContentMax = ImVec2(TabInMax.x - 4.0f, TabInMax.y - 5.0f);
    }
    else {
        // Non-tabbed window SectionsHolder: Position (2, 2), Size (W - 4, H - 6)
        ContentMin = ImVec2(BgMin.x + 4.0f, BgMin.y + 4.0f);
        ContentMax = ImVec2(BgMax.x - 4.0f, BgMax.y - 4.0f);
    }

    if (TabObject* Active = RootTab()) {
        const float TotalW = ContentMax.x - ContentMin.x;
        const float TotalH = ContentMax.y - ContentMin.y;
        const float ColW = std::floor((TotalW - 4.0f) * 0.5f);

        RenderContext Ctx{};
        Ctx.Lib = &Lib;
        Ctx.Window = this;
        Ctx.Draw = Draw;
        Ctx.Alpha = Alpha;
        Ctx.Dt = Dt;
        Ctx.ClipMin = ContentMin;
        Ctx.ClipMax = ContentMax;

        float LeftY = ContentMin.y;
        float RightY = ContentMin.y;
        float FillY = ContentMin.y;

        for (const auto& Entry : Active->Entries) {
            if (Entry.IsBar && Entry.Bar) {
                const Side S = Entry.Bar->ColumnSide;
                const float X = (S == Side::Right) ? (ContentMin.x + ColW + 4.0f) : ContentMin.x;
                const float W = (S == Side::Fill) ? TotalW : ColW;
                float& YRef = (S == Side::Left) ? LeftY : ((S == Side::Right) ? RightY : FillY);

                Entry.Bar->Render(Ctx, ImVec2(X, YRef), W);
                YRef += 20.0f + Entry.Bar->Offset + 4.0f;
            }
            else if (Entry.Container) {
                const Side S = Entry.Container->ColumnSide;
                const float X = (S == Side::Right) ? (ContentMin.x + ColW + 4.0f) : ContentMin.x;
                const float W = (S == Side::Fill) ? TotalW : ColW;
                float& YRef = (S == Side::Left) ? LeftY : ((S == Side::Right) ? RightY : FillY);

                const float RemainingH = std::max(0.0f, ContentMax.y - (YRef + Entry.Container->Offset));
                const float H = Entry.Container->Fill ? RemainingH : Entry.Container->Height;
                Entry.Container->Render(Ctx, ImVec2(X, YRef + Entry.Container->Offset), W, H);
                YRef += H + Entry.Container->Offset + 4.0f;
            }
        }
    }

    ImGui::End();
    ImGui::PopStyleVar(2);
}

std::shared_ptr<WindowObject> Library::AddWindow(const std::string& Name, const ImVec2& Size, bool HasTabs, bool Visible, ImGuiKey Bind, bool Disabled) {
    auto Win = std::make_shared<WindowObject>();
    Win->OwnerLib = this;
    Win->Id = AllocId();
    Win->Name = Name;
    Win->Size = Size;
    Win->HasTabs = HasTabs;
    Win->Visible = Visible;
    Win->TargetVisible = Visible;
    Win->Alpha = Visible ? 1.0f : 0.0f;
    Win->Key = Bind;
    Win->Disabled = Disabled;
    Windows.push_back(Win);
    return Win;
}

void Library::RegisterElement(const std::shared_ptr<ElementBase>& Elem) {
    if (!Elem) return;
    Elem->OwnerLib = this;
    if (Elem->Id == 0) Elem->Id = AllocId();
    AllElements.push_back(Elem);
}

void Library::RegisterColorPicker(const std::shared_ptr<ColorPickerElement>& Cp) {
    if (!Cp) return;
    if (Cp->Id == 0) Cp->Id = AllocId();
    AllColorPickers.push_back(Cp);
}

void Library::RegisterKeybind(const std::shared_ptr<KeybindElement>& Kb) {
    if (!Kb) return;
    if (Kb->Id == 0) Kb->Id = AllocId();
    AllKeybinds.push_back(Kb);
}

void Library::Notify(const std::string& Text, float Duration) {
    NotificationItem Item{};
    Item.Id = AllocId();
    Item.Text = Text;
    Item.Duration = std::max(0.25f, Duration);
    Notifications.push_back(std::move(Item));
}

void Library::ClosePopups() {
    Popup = PopupState{};
}

void Library::OpenDropdown(const std::shared_ptr<DropdownElement>& Elem, const ImVec2& Pos, float Width) {
    ClosePopups();
    if (!Elem || Elem->Options.empty()) return;
    Popup.Kind = PopupKind::Dropdown;
    Popup.OwnerId = Elem->Id;
    Popup.AnchorPos = Drawing::SnapVec(Pos);
    Popup.Width = Width;
    Popup.JustOpened = true;
    Popup.Dropdown = Elem;
}

void Library::OpenBarDropdown(BarElement::ButtonItem* Btn, const ImVec2& Pos) {
    ClosePopups();
    if (Btn == nullptr || Btn->Options.empty()) return;
    Popup.Kind = PopupKind::BarDropdown;
    Popup.OwnerId = Btn->Id;
    Popup.AnchorPos = Drawing::SnapVec(Pos);
    Popup.JustOpened = true;
    Popup.BarButton = Btn;
}

void Library::OpenKeybindMode(const std::shared_ptr<KeybindElement>& Kb, const ImVec2& Pos) {
    ClosePopups();
    if (!Kb || Kb->Modes.empty()) return;
    Popup.Kind = PopupKind::KeybindMode;
    Popup.OwnerId = Kb->Id;
    Popup.AnchorPos = Drawing::SnapVec(Pos);
    Popup.JustOpened = true;
    Popup.Keybind = Kb;
    Popup.KeybindModeListOpen = false;
}

void Library::OpenColorPicker(const std::shared_ptr<ColorPickerElement>& Cp, const ImVec2& Pos) {
    ClosePopups();
    if (!Cp) return;
    Popup.Kind = PopupKind::ColorPicker;
    Popup.OwnerId = Cp->Id;
    Popup.AnchorPos = Drawing::SnapVec(Pos);
    Popup.JustOpened = true;
    Popup.ColorPicker = Cp;

    const ImU32 Col = Cp->Value.ToU32(false);
    const int R = static_cast<int>((Col >> IM_COL32_R_SHIFT) & 0xFFu);
    const int G = static_cast<int>((Col >> IM_COL32_G_SHIFT) & 0xFFu);
    const int B = static_cast<int>((Col >> IM_COL32_B_SHIFT) & 0xFFu);
    if (Cp->Value.HasTransparency) {
        std::snprintf(Popup.RgbBuf, sizeof(Popup.RgbBuf), "%d,%d,%d,%.2f", R, G, B, Cp->Value.Transparency);
    }
    else {
        std::snprintf(Popup.RgbBuf, sizeof(Popup.RgbBuf), "%d,%d,%d", R, G, B);
    }
    std::snprintf(Popup.HexBuf, sizeof(Popup.HexBuf), "#%02X%02X%02X", R, G, B);
}

void Library::OpenColorContext(const std::shared_ptr<ColorPickerElement>& Cp, const ImVec2& Pos) {
    ClosePopups();
    if (!Cp) return;
    Popup.Kind = PopupKind::ColorContext;
    Popup.OwnerId = Cp->Id;
    Popup.AnchorPos = Drawing::SnapVec(Pos);
    Popup.JustOpened = true;
    Popup.ColorPicker = Cp;
}

void Library::ProcessKeybinds() {
    const ImGuiIO& IO = ImGui::GetIO();

    AnyKeybindListening = false;
    for (const auto& Kb : AllKeybinds) {
        if (!Kb || !Kb->Listening) continue;
        AnyKeybindListening = true;

        if (Kb->WaitReleaseBeforeListen) {
            if (!ImGui::IsMouseDown(ImGuiMouseButton_Left)) {
                Kb->WaitReleaseBeforeListen = false;
            }
            continue;
        }

        if (ImGui::IsKeyPressed(ImGuiKey_Escape, false) || ImGui::IsKeyPressed(ImGuiKey_Backspace, false)) {
            Kb->SetKey(ImGuiKey_None, true);
            Kb->SetActive(false);
            if (auto Parent = Kb->ParentControl.lock()) {
                if (auto* Tog = dynamic_cast<ToggleElement*>(Parent.get())) Tog->Set(false, true);
                else if (auto* Exp = dynamic_cast<ExpandableToggleElement*>(Parent.get())) Exp->Set(false, true);
            }
            Kb->Listening = false;
            return;
        }

        for (int K = ImGuiKey_NamedKey_BEGIN; K < ImGuiKey_NamedKey_END; ++K) {
            const ImGuiKey Candidate = static_cast<ImGuiKey>(K);
            if (!Keys::IsBindableKey(Candidate)) continue;
            if (ImGui::IsKeyPressed(Candidate, false)) {
                Kb->SetKey(Candidate, true);
                Kb->Listening = false;
                return;
            }
        }
        return;
    }

    if (IO.WantTextInput) return;

    // Window toggle binds
    for (const auto& Win : Windows) {
        if (!Win || Win->Disabled || Win->Key == ImGuiKey_None) continue;
        if (ImGui::IsKeyPressed(Win->Key, false)) {
            Win->SetVisible(!Win->TargetVisible);
        }
    }

    // Element keybinds
    for (const auto& Kb : AllKeybinds) {
        if (!Kb || Kb->Key == ImGuiKey_None || Kb->Mode == "Always On") continue;

        auto ToggleParent = [&](bool NewActive) {
            Kb->SetActive(NewActive);
            if (auto Parent = Kb->ParentControl.lock()) {
                if (auto* Tog = dynamic_cast<ToggleElement*>(Parent.get())) Tog->Set(NewActive, true);
                else if (auto* Exp = dynamic_cast<ExpandableToggleElement*>(Parent.get())) Exp->Set(NewActive, true);
            }
        };

        if (ImGui::IsKeyPressed(Kb->Key, false)) {
            bool NewActive = true;
            if (Kb->Mode == "Toggle") {
                bool CurrentVal = Kb->Active;
                if (auto Parent = Kb->ParentControl.lock()) {
                    if (auto* Tog = dynamic_cast<ToggleElement*>(Parent.get())) CurrentVal = Tog->Value;
                    else if (auto* Exp = dynamic_cast<ExpandableToggleElement*>(Parent.get())) CurrentVal = Exp->Value;
                }
                NewActive = !CurrentVal;
            }
            else if (Kb->Mode == "Off Hold") {
                NewActive = false;
            }
            ToggleParent(NewActive);
            if (NewActive && Kb->OnActivate) Kb->OnActivate();
        }
        else if (ImGui::IsKeyReleased(Kb->Key)) {
            if (Kb->Mode == "Toggle" || Kb->Mode == "Always On") continue;
            const bool NewActive = (Kb->Mode == "Off Hold");
            ToggleParent(NewActive);
        }
    }
}

void Library::RenderDock(float Dt) {
    DockAlpha = Drawing::Approach(DockAlpha, DockEnabled ? 1.0f : 0.0f, kFadeDuration, Dt);
    if (DockAlpha <= 0.001f) return;

    const ImGuiIO& IO = ImGui::GetIO();
    const float W = IO.DisplaySize.x;
    const float H = 21.0f;

    ImGui::SetNextWindowPos(ImVec2(0.0f, 0.0f), ImGuiCond_Always);
    ImGui::SetNextWindowSize(ImVec2(W, H), ImGuiCond_Always);

    const ImGuiWindowFlags Flags =
        ImGuiWindowFlags_NoDecoration |
        ImGuiWindowFlags_NoSavedSettings |
        ImGuiWindowFlags_NoBackground |
        ImGuiWindowFlags_NoMove |
        ImGuiWindowFlags_NoScrollWithMouse |
        ImGuiWindowFlags_NoScrollbar;

    ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding, ImVec2(0.0f, 0.0f));
    ImGui::PushStyleVar(ImGuiStyleVar_WindowBorderSize, 0.0f);
    ImGui::Begin("##BitchbotDock", nullptr, Flags);

    ImDrawList* Draw = ImGui::GetWindowDrawList();
    const ThemeData& Theme = Theme::Current;
    ImFont* MenuFont = Font::GetMenuFont();

    const ImVec2 DMin(0.0f, 0.0f);
    const ImVec2 DMax(W, H);

    // Outline background + ContrastA->ContrastB gradient + bottom 4px accent bar
    Draw->AddRectFilled(DMin, DMax, Drawing::ApplyAlpha(Theme.ContrastB, DockAlpha));
    Drawing::AddVerticalGradient(Draw, ImVec2(1.0f, 0.0f), ImVec2(W - 1.0f, H - 4.0f), Theme.ContrastA, Theme.ContrastB, DockAlpha);
    Drawing::AddHorizontalAccentBar(Draw, ImVec2(0.0f, H - 4.0f), W, Theme.AccentA, Theme.AccentB, Theme.Outline, DockAlpha);

    // Left title
    const ImVec2 TitleSz = MenuFont->CalcTextSizeA(Font::Tahoma.Size, FLT_MAX, 0.0f, DockTitle.c_str());
    float CursorX = 4.0f;
    Drawing::AddTextCenteredY(Draw, MenuFont, Font::Tahoma.Size, CursorX, 8.5f, DockTitle.c_str(), Theme.TextA, Theme.TextStrokeEnabled, Theme.TextStrokeColor, DockAlpha);
    CursorX += std::floor(TitleSz.x + 6.0f);

    for (int i = 0; i < static_cast<int>(DockTargets.size()); ++i) {
        auto& Target = DockTargets[static_cast<std::size_t>(i)];
        const ImVec2 LabelSz = MenuFont->CalcTextSizeA(Font::Tahoma.Size, FLT_MAX, 0.0f, Target.Label.c_str());
        const float BtnW = std::floor(LabelSz.x + 8.0f);
        const ImVec2 BMin(CursorX, 0.0f);
        const ImVec2 BMax(CursorX + BtnW, 18.0f);

        ImGui::SetCursorScreenPos(BMin);
        char BtnId[64];
        std::snprintf(BtnId, sizeof(BtnId), "##DockBtn_%d", i);
        const bool Clicked = ImGui::InvisibleButton(BtnId, ImVec2(BtnW, 18.0f));
        const bool Hovered = ImGui::IsItemHovered();
        const bool Active = Target.IsVisible ? Target.IsVisible() : false;

        if (Clicked && Target.SetVisible) {
            Target.SetVisible(!Active);
        }

        Target.HoverAnim = Drawing::Approach(Target.HoverAnim, (Active || Hovered) ? 1.0f : 0.0f, kHoverDuration, Dt);
        const ImU32 Fill = Drawing::LerpColor(Theme.ContrastB, Theme.ContrastA, Target.HoverAnim);
        const ImU32 TxtCol = Drawing::LerpColor(Theme.TextB, Theme.TextA, Target.HoverAnim);

        // 1px Outline left/right/bottom + 1px inner ContrastA/ContrastB
        Draw->AddRectFilled(BMin, BMax, Drawing::ApplyAlpha(Theme.Outline, DockAlpha));
        Draw->AddRectFilled(ImVec2(BMin.x + 1.0f, BMin.y), ImVec2(BMax.x - 1.0f, BMax.y - 1.0f), Drawing::ApplyAlpha(Fill, DockAlpha));

        Drawing::AddTextCentered(
            Draw, MenuFont, Font::Tahoma.Size,
            BMin, ImVec2(BMax.x, BMax.y - 1.0f),
            Target.Label.c_str(), TxtCol,
            Theme.TextStrokeEnabled, Theme.TextStrokeColor, DockAlpha
        );

        CursorX += BtnW + 2.0f;
    }

    ImGui::End();
    ImGui::PopStyleVar(2);
}

void Library::RenderWatermark(float Dt) {
    WatermarkAlpha = Drawing::Approach(WatermarkAlpha, WatermarkEnabled ? 1.0f : 0.0f, kFadeDuration, Dt);
    if (WatermarkAlpha <= 0.001f) return;

    const ImGuiIO& IO = ImGui::GetIO();
    ImFont* MenuFont = Font::GetMenuFont();
    const ImVec2 TextSz = MenuFont->CalcTextSizeA(Font::Tahoma.Size, FLT_MAX, 0.0f, WatermarkText.c_str());
    const float W = std::max(40.0f, std::floor(TextSz.x + 12.0f));
    const float H = 20.0f;

    if (!WatermarkPosInitialized) {
        WatermarkPos.x = std::floor(IO.DisplaySize.x - 23.0f - W);
        WatermarkPos.y = 23.0f;
        WatermarkPosInitialized = true;
    }

    // Clamp right-side expansion if text grew near screen edge
    WatermarkPos.x = std::floor(std::clamp(WatermarkPos.x, 0.0f, std::max(0.0f, IO.DisplaySize.x - W)));
    WatermarkPos.y = std::floor(std::clamp(WatermarkPos.y, 0.0f, std::max(0.0f, IO.DisplaySize.y - H)));

    ImGui::SetNextWindowPos(WatermarkPos, ImGuiCond_Always);
    ImGui::SetNextWindowSize(ImVec2(W, H), ImGuiCond_Always);

    const ImGuiWindowFlags Flags =
        ImGuiWindowFlags_NoDecoration |
        ImGuiWindowFlags_NoSavedSettings |
        ImGuiWindowFlags_NoBackground |
        ImGuiWindowFlags_NoMove |
        ImGuiWindowFlags_NoScrollWithMouse |
        ImGuiWindowFlags_NoScrollbar;

    ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding, ImVec2(0.0f, 0.0f));
    ImGui::PushStyleVar(ImGuiStyleVar_WindowBorderSize, 0.0f);
    ImGui::Begin("##BitchbotWatermark", nullptr, Flags);

    const ImVec2 Min = Drawing::SnapVec(ImGui::GetWindowPos());
    const ImVec2 Max(Min.x + W, Min.y + H);
    ImDrawList* Draw = ImGui::GetWindowDrawList();
    const ThemeData& Theme = Theme::Current;

    ImGui::SetCursorScreenPos(Min);
    ImGui::InvisibleButton("##WatermarkDrag", ImVec2(W, H));
    if (ImGui::IsItemActive() && ImGui::IsMouseDragging(ImGuiMouseButton_Left)) {
        WatermarkPos.x += IO.MouseDelta.x;
        WatermarkPos.y += IO.MouseDelta.y;
    }

    Drawing::AddBezelPanel(Draw, Min, Max, Theme.ContrastB, Theme.ContrastA, Theme.Outline, WatermarkAlpha);
    Drawing::AddHorizontalAccentBar(Draw, Min, W, Theme.AccentA, Theme.AccentB, Theme.Outline, WatermarkAlpha);
    Drawing::AddVerticalGradient(Draw, ImVec2(Min.x + 2.0f, Min.y + 4.0f), ImVec2(Max.x - 2.0f, Max.y - 2.0f), Theme.ContrastA, Theme.ContrastB, WatermarkAlpha);
    Drawing::AddTextCentered(
        Draw, MenuFont, Font::Tahoma.Size,
        ImVec2(Min.x + 2.0f, Min.y + 4.0f), ImVec2(Max.x - 2.0f, Max.y - 2.0f),
        WatermarkText.c_str(), Theme.TextA,
        Theme.TextStrokeEnabled, Theme.TextStrokeColor, WatermarkAlpha
    );

    ImGui::End();
    ImGui::PopStyleVar(2);
}

void Library::RenderKeybindsList(float Dt) {
    KeybindsAlpha = Drawing::Approach(KeybindsAlpha, KeybindsListEnabled ? 1.0f : 0.0f, kFadeDuration, Dt);
    if (KeybindsAlpha <= 0.001f) return;

    const ImGuiIO& IO = ImGui::GetIO();
    ImFont* MenuFont = Font::GetMenuFont();

    struct ActiveEntry { std::string Line; float Width; };
    std::vector<ActiveEntry> ActiveRows;
    float MaxRowW = 0.0f;
    for (const auto& Kb : AllKeybinds) {
        if (!Kb || Kb->ExcludeList || Kb->Key == ImGuiKey_None || !Kb->Active) continue;
        const std::string Line = "[" + Kb->DisplayKey() + "] " + Kb->Name;
        const float W = std::floor(MenuFont->CalcTextSizeA(Font::Tahoma.Size, FLT_MAX, 0.0f, Line.c_str()).x + 14.0f);
        MaxRowW = std::max(MaxRowW, W);
        ActiveRows.push_back({ Line, W });
    }

    const float HeaderW = std::floor(MenuFont->CalcTextSizeA(Font::Tahoma.Size, FLT_MAX, 0.0f, "Keybind(s)").x + 14.0f);
    const float WinW = std::max(HeaderW, MaxRowW);
    const float WinH = ActiveRows.empty() ? 20.0f : (22.0f + static_cast<float>(ActiveRows.size()) * 19.0f);

    if (!KeybindsPosInitialized) {
        KeybindsPos.x = 23.0f;
        KeybindsPos.y = std::floor(IO.DisplaySize.y * 0.5f - 10.0f);
        KeybindsPosInitialized = true;
    }

    KeybindsPos.x = std::floor(std::clamp(KeybindsPos.x, 0.0f, std::max(0.0f, IO.DisplaySize.x - HeaderW)));
    KeybindsPos.y = std::floor(std::clamp(KeybindsPos.y, 0.0f, std::max(0.0f, IO.DisplaySize.y - 20.0f)));

    ImGui::SetNextWindowPos(KeybindsPos, ImGuiCond_Always);
    ImGui::SetNextWindowSize(ImVec2(WinW, WinH), ImGuiCond_Always);

    const ImGuiWindowFlags Flags =
        ImGuiWindowFlags_NoDecoration |
        ImGuiWindowFlags_NoSavedSettings |
        ImGuiWindowFlags_NoBackground |
        ImGuiWindowFlags_NoMove |
        ImGuiWindowFlags_NoScrollWithMouse |
        ImGuiWindowFlags_NoScrollbar;

    ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding, ImVec2(0.0f, 0.0f));
    ImGui::PushStyleVar(ImGuiStyleVar_WindowBorderSize, 0.0f);
    ImGui::Begin("##BitchbotKeybindsList", nullptr, Flags);

    const ImVec2 Min = Drawing::SnapVec(ImGui::GetWindowPos());
    ImDrawList* Draw = ImGui::GetWindowDrawList();
    const ThemeData& Theme = Theme::Current;

    ImGui::SetCursorScreenPos(Min);
    ImGui::InvisibleButton("##KeybindsDrag", ImVec2(HeaderW, 20.0f));
    if (ImGui::IsItemActive() && ImGui::IsMouseDragging(ImGuiMouseButton_Left)) {
        KeybindsPos.x += IO.MouseDelta.x;
        KeybindsPos.y += IO.MouseDelta.y;
    }

    // Header box
    const ImVec2 HMax(Min.x + HeaderW, Min.y + 20.0f);
    Drawing::AddBezelPanel(Draw, Min, HMax, Theme.ContrastB, Theme.ContrastA, Theme.Outline, KeybindsAlpha);
    Drawing::AddHorizontalAccentBar(Draw, Min, HeaderW, Theme.AccentA, Theme.AccentB, Theme.Outline, KeybindsAlpha);
    Drawing::AddVerticalGradient(Draw, ImVec2(Min.x + 2.0f, Min.y + 4.0f), ImVec2(HMax.x - 2.0f, HMax.y - 2.0f), Theme.ContrastA, Theme.ContrastB, KeybindsAlpha);
    Drawing::AddTextCentered(
        Draw, MenuFont, Font::Tahoma.Size,
        ImVec2(Min.x + 2.0f, Min.y + 4.0f), ImVec2(HMax.x - 2.0f, HMax.y - 2.0f),
        "Keybind(s)", Theme.TextA,
        Theme.TextStrokeEnabled, Theme.TextStrokeColor, KeybindsAlpha
    );

    // Stacked vertical-accent cards for active binds
    float RowY = Min.y + 22.0f;
    for (const auto& Entry : ActiveRows) {
        const ImVec2 CMin(Min.x, RowY);
        const ImVec2 CMax(Min.x + Entry.Width, RowY + 17.0f);
        Drawing::AddVerticalAccentCard(Draw, CMin, CMax, Theme.AccentA, Theme.AccentB, Theme.Outline, Theme.ContrastA, Theme.ContrastB, KeybindsAlpha);
        Drawing::AddTextCenteredY(
            Draw, MenuFont, Font::Tahoma.Size,
            CMin.x + 7.0f, CMin.y + 8.5f,
            Entry.Line.c_str(), Theme.TextA,
            Theme.TextStrokeEnabled, Theme.TextStrokeColor, KeybindsAlpha
        );
        RowY += 19.0f;
    }

    ImGui::End();
    ImGui::PopStyleVar(2);
}

void Library::RenderNotifications(float Dt) {
    // Update timers independently for every notification
    for (auto It = Notifications.begin(); It != Notifications.end();) {
        It->Elapsed += Dt;
        if (!It->Expiring && It->Elapsed >= It->Duration) {
            It->Expiring = true;
        }
        const float TargetAlpha = It->Expiring ? 0.0f : 1.0f;
        It->Alpha = Drawing::Approach(It->Alpha, TargetAlpha, kNotifyFadeDuration, Dt);
        if (It->Expiring && It->Alpha <= 0.001f) {
            It = Notifications.erase(It);
        }
        else {
            ++It;
        }
    }

    const ImGuiIO& IO = ImGui::GetIO();
    ImFont* MenuFont = Font::GetMenuFont();
    const float HeaderW = std::floor(MenuFont->CalcTextSizeA(Font::Tahoma.Size, FLT_MAX, 0.0f, "Notification(s)").x + 14.0f);

    float MaxW = HeaderW;
    std::vector<float> CardWidths;
    CardWidths.reserve(Notifications.size());
    for (const auto& N : Notifications) {
        const float W = std::floor(Drawing::CalcRichTextSize(MenuFont, Font::Tahoma.Size, N.Text.c_str()).x + 14.0f);
        CardWidths.push_back(W);
        MaxW = std::max(MaxW, W);
    }

    const float WinH = Notifications.empty() ? 20.0f : (22.0f + static_cast<float>(Notifications.size()) * 19.0f);
    NotifyPos.x = std::floor(std::clamp(NotifyPos.x, 0.0f, std::max(0.0f, IO.DisplaySize.x - HeaderW)));
    NotifyPos.y = std::floor(std::clamp(NotifyPos.y, 0.0f, std::max(0.0f, IO.DisplaySize.y - 20.0f)));

    ImGui::SetNextWindowPos(NotifyPos, ImGuiCond_Always);
    ImGui::SetNextWindowSize(ImVec2(MaxW, WinH), ImGuiCond_Always);

    const ImGuiWindowFlags Flags =
        ImGuiWindowFlags_NoDecoration |
        ImGuiWindowFlags_NoSavedSettings |
        ImGuiWindowFlags_NoBackground |
        ImGuiWindowFlags_NoMove |
        ImGuiWindowFlags_NoScrollWithMouse |
        ImGuiWindowFlags_NoScrollbar;

    ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding, ImVec2(0.0f, 0.0f));
    ImGui::PushStyleVar(ImGuiStyleVar_WindowBorderSize, 0.0f);
    ImGui::Begin("##BitchbotNotifications", nullptr, Flags);

    const ImVec2 Min = Drawing::SnapVec(ImGui::GetWindowPos());
    ImDrawList* Draw = ImGui::GetWindowDrawList();
    const ThemeData& Theme = Theme::Current;

    ImGui::SetCursorScreenPos(Min);
    ImGui::InvisibleButton("##NotifyDrag", ImVec2(HeaderW, 20.0f));
    if (ImGui::IsItemActive() && ImGui::IsMouseDragging(ImGuiMouseButton_Left)) {
        NotifyPos.x += IO.MouseDelta.x;
        NotifyPos.y += IO.MouseDelta.y;
    }

    // Header badge
    const ImVec2 HMax(Min.x + HeaderW, Min.y + 20.0f);
    Drawing::AddBezelPanel(Draw, Min, HMax, Theme.ContrastB, Theme.ContrastA, Theme.Outline, 1.0f);
    Drawing::AddHorizontalAccentBar(Draw, Min, HeaderW, Theme.AccentA, Theme.AccentB, Theme.Outline, 1.0f);
    Drawing::AddVerticalGradient(Draw, ImVec2(Min.x + 2.0f, Min.y + 4.0f), ImVec2(HMax.x - 2.0f, HMax.y - 2.0f), Theme.ContrastA, Theme.ContrastB, 1.0f);
    Drawing::AddTextCentered(
        Draw, MenuFont, Font::Tahoma.Size,
        ImVec2(Min.x + 2.0f, Min.y + 4.0f), ImVec2(HMax.x - 2.0f, HMax.y - 2.0f),
        "Notification(s)", Theme.TextA,
        Theme.TextStrokeEnabled, Theme.TextStrokeColor, 1.0f
    );

    float RowY = Min.y + 22.0f;
    for (std::size_t i = 0; i < Notifications.size(); ++i) {
        const auto& N = Notifications[i];
        const float W = CardWidths[i];
        const ImVec2 CMin(Min.x, RowY);
        const ImVec2 CMax(Min.x + W, RowY + 17.0f);

        Drawing::AddVerticalAccentCard(Draw, CMin, CMax, Theme.AccentA, Theme.AccentB, Theme.Outline, Theme.ContrastA, Theme.ContrastB, N.Alpha);
        Drawing::AddRichText(
            Draw, MenuFont, Font::Tahoma.Size,
            ImVec2(CMin.x + 7.0f, CMin.y + 2.0f), ImVec2(CMax.x - 3.0f, CMax.y - 2.0f),
            N.Text.c_str(), Theme.TextA,
            Theme.TextStrokeEnabled, Theme.TextStrokeColor, N.Alpha, false
        );

        // Sweeping bottom 1px AccentA progress tab inside card body
        const float BodyLeft = CMin.x + 4.0f;
        const float BodyRight = CMax.x - 1.0f;
        const float BodyW = BodyRight - BodyLeft;
        const float TabW = std::max(8.0f, std::floor(BodyW / 10.36f));
        const float Progress = std::clamp(N.Elapsed / N.Duration, 0.0f, 1.0f);
        const float TabX = std::floor(BodyLeft + (BodyW - TabW) * Progress);
        Draw->AddRectFilled(
            ImVec2(TabX, CMax.y - 2.0f),
            ImVec2(TabX + TabW, CMax.y - 1.0f),
            Drawing::ApplyAlpha(Theme.AccentA, N.Alpha)
        );

        RowY += 19.0f;
    }

    ImGui::End();
    ImGui::PopStyleVar(2);
}

void Library::UpdateAndRender() {
    const ImGuiIO& IO = ImGui::GetIO();
    const float Dt = std::clamp(IO.DeltaTime, 0.0001f, 0.05f);
    WheelConsumed = false;
    ClosedPopupOwnerThisFrame = 0;

    if (Popup.Kind != PopupKind::None && !Popup.JustOpened) {
        const bool AnyClick = ImGui::IsMouseClicked(ImGuiMouseButton_Left) || ImGui::IsMouseClicked(ImGuiMouseButton_Right);
        if (AnyClick && !ImGui::IsMouseHoveringRect(Popup.LastRectMin, Popup.LastRectMax, false)) {
            ClosedPopupOwnerThisFrame = Popup.OwnerId;
            ClosePopups();
        }
    }

    ProcessKeybinds();

    for (const auto& Win : Windows) {
        if (Win) Win->Render(*this, Dt);
    }

    RenderKeybindsList(Dt);
    RenderWatermark(Dt);
    RenderNotifications(Dt);
    RenderDock(Dt);
    RenderPopups(Dt);
}
} // namespace UI
