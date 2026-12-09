// Source/UI/Widgets.cpp

#include "Library.h"

#include "../Core/Drawing/Drawing.h"
#include "../Core/Font/Font.h"
#include "../Core/Texture/Texture.h"

#include <algorithm>
#include <cmath>
#include <cstdio>
#include <cstring>

namespace UI {
namespace {
    constexpr float kHoverDuration = 0.15f;

    float ComputeSliderPrecisionStep(float Step) {
        return Step > 0.0f ? Step : 1.0f;
    }

    int CountDecimalPlaces(float Step) {
        if (Step >= 1.0f || Step <= 0.0f) return 0;
        int Decimals = 0;
        float S = Step;
        while (Decimals < 4 && std::fabs(S - std::round(S)) > 1e-4f) {
            S *= 10.0f;
            ++Decimals;
        }
        return Decimals;
    }

    float ComputeBoxRight(const RenderContext& Ctx, float RowRight) {
        return RowRight - (Ctx.IsSection ? 5.0f : (Ctx.ParentScrolls ? 5.0f : 1.0f));
    }

    void RenderNestedChildren(
        const RenderContext& Ctx,
        std::vector<std::shared_ptr<ElementBase>>& Children,
        const ImVec2& ViewMin,
        const ImVec2& ViewMax,
        float& ScrollY,
        float& OutContentHeight
    ) {
        const float ViewH = std::max(0.0f, ViewMax.y - ViewMin.y);
        const float FullW = std::max(0.0f, ViewMax.x - ViewMin.x);
        const float Pad = 2.0f;

        auto ComputeH = [&](float W) {
            float Total = 0.0f;
            for (const auto& Child : Children) {
                if (!Child || !Child->Visible) continue;
                Total += Child->MeasureHeight(W) + Pad;
            }
            if (Total > 0.0f) Total -= Pad;
            return Total;
        };

        float ContentH = ComputeH(FullW);
        bool NeedsScroll = (ContentH > ViewH + 0.5f);
        const float ContentW = NeedsScroll ? std::max(0.0f, FullW - 4.0f) : FullW;
        if (NeedsScroll) {
            ContentH = ComputeH(ContentW);
            NeedsScroll = (ContentH > ViewH + 0.5f);
        }
        OutContentHeight = ContentH;

        const float MaxScroll = std::max(0.0f, ContentH - ViewH);
        ScrollY = std::clamp(ScrollY, 0.0f, MaxScroll);

        {
            const ImVec2 ClipMax(ViewMin.x + ContentW, ViewMax.y);
            Drawing::ScopedClip Clip(Ctx.Draw, ViewMin, ClipMax);

            RenderContext ChildCtx = Ctx;
            ChildCtx.IsSection = false;
            ChildCtx.ParentScrolls = NeedsScroll;
            ChildCtx.ClipMin = ImVec2(std::max(Ctx.ClipMin.x, ViewMin.x), std::max(Ctx.ClipMin.y, ViewMin.y));
            ChildCtx.ClipMax = ImVec2(std::min(Ctx.ClipMax.x, ClipMax.x), std::min(Ctx.ClipMax.y, ClipMax.y));

            float Y = ViewMin.y - ScrollY;
            for (const auto& Child : Children) {
                if (!Child || !Child->Visible) continue;
                const float H = Child->MeasureHeight(ContentW);
                if (Y + H >= ViewMin.y - 2.0f && Y <= ViewMax.y + 2.0f) {
                    Child->Render(ChildCtx, ImVec2(ViewMin.x, Y), ContentW);
                }
                Y += H + Pad;
            }
        }

        if (NeedsScroll && ViewH > 4.0f) {
            const ThemeData& Theme = Theme::Current;
            Ctx.Draw->AddRectFilled(
                ImVec2(ViewMax.x - 4.0f, ViewMin.y),
                ImVec2(ViewMax.x, ViewMax.y),
                Drawing::ApplyAlpha(Theme.Outline, Ctx.Alpha)
            );
            const float Ratio = std::clamp(ViewH / ContentH, 0.08f, 1.0f);
            const float ThumbH = std::max(8.0f, std::floor(ViewH * Ratio));
            const float ScrollFrac = (MaxScroll > 0.0f) ? (ScrollY / MaxScroll) : 0.0f;
            const float ThumbY = std::floor(ViewMin.y + (ViewH - ThumbH) * ScrollFrac);
            Ctx.Draw->AddRectFilled(
                ImVec2(ViewMax.x - 3.0f, ThumbY),
                ImVec2(ViewMax.x - 1.0f, ThumbY + ThumbH),
                Drawing::ApplyAlpha(Theme.AccentA, Ctx.Alpha)
            );

            if (!Ctx.Lib->WheelConsumed) {
                const float Wheel = ImGui::GetIO().MouseWheel;
                if (Wheel != 0.0f && Ctx.IsRectHovered(ViewMin, ViewMax)) {
                    ScrollY = std::clamp(ScrollY - Wheel * 20.0f, 0.0f, MaxScroll);
                    Ctx.Lib->WheelConsumed = true;
                    if (Ctx.Lib->Popup.Kind != PopupKind::None) {
                        Ctx.Lib->ClosePopups();
                    }
                }
            }
        }
    }
}

std::shared_ptr<ColorPickerElement> ElementBase::AddColorPicker(
    ImU32 DefaultColor,
    const std::string& FlagName,
    const std::string& CategoryName,
    ColorSide Side,
    bool HasTransparency,
    float DefaultTransparency,
    std::function<void(ImU32, float)> Callback,
    bool ExcludeFlag
) {
    auto Cp = std::make_shared<ColorPickerElement>();
    Cp->Flag = FlagName;
    Cp->Category = CategoryName;
    Cp->Side = Side;
    Cp->Exclude = ExcludeFlag;
    Cp->Value = HSVColor::FromU32(DefaultColor, HasTransparency, DefaultTransparency);
    Cp->DefaultValue = Cp->Value;
    Cp->Callback = std::move(Callback);
    if (OwnerLib != nullptr) {
        OwnerLib->RegisterColorPicker(Cp);
    }
    ColorPickers.push_back(Cp);
    return Cp;
}

std::shared_ptr<KeybindElement> ElementBase::AddKeybind(
    const std::string& DisplayName,
    const std::string& FlagName,
    const std::string& CategoryName,
    ImGuiKey DefaultKey,
    const std::string& DefaultMode,
    std::vector<std::string> Modes,
    bool ExcludeList,
    std::function<void()> OnActivate,
    std::function<void(ImGuiKey, bool)> OnChange
) {
    auto Kb = std::make_shared<KeybindElement>();
    Kb->Name = DisplayName;
    Kb->Flag = FlagName;
    Kb->Category = CategoryName;
    Kb->Key = DefaultKey;
    Kb->DefaultKey = DefaultKey;
    Kb->Mode = DefaultMode;
    Kb->DefaultMode = DefaultMode;
    Kb->Modes = std::move(Modes);
    Kb->ExcludeList = ExcludeList;
    Kb->Active = (DefaultMode == "Always On" || DefaultMode == "Off Hold");
    Kb->ParentControl = weak_from_this();
    Kb->OnActivate = std::move(OnActivate);
    Kb->OnChange = std::move(OnChange);
    if (OwnerLib != nullptr) {
        OwnerLib->RegisterKeybind(Kb);
    }
    Keybinds.push_back(Kb);
    return Kb;
}

void ElementBase::RenderInlineAttachments(const RenderContext& Ctx, float RowLeft, float RowRight, float RowTop, float LabelTextEndX, bool HasExpandArrow) {
    // Keybinds first (right-aligned)
    const float RightOffset = Ctx.IsSection ? 4.0f : 0.0f;
    for (int i = 0; i < static_cast<int>(Keybinds.size()); ++i) {
        const auto& Kb = Keybinds[static_cast<std::size_t>(i)];
        if (!Kb) continue;
        const float X = RowRight - (HasExpandArrow ? 39.0f : 25.0f) - (27.0f * static_cast<float>(i)) - RightOffset;
        const ImVec2 KMin(std::floor(X), std::floor(RowTop + 1.0f));
        const ImVec2 KMax(KMin.x + 24.0f, KMin.y + 11.0f);
        Kb->RenderBox(Ctx, KMin, KMax);
    }

    // ColorPickers (Left or Right)
    int RightIdx = 0;
    int LeftIdx = 0;
    for (const auto& Cp : ColorPickers) {
        if (!Cp) continue;
        float X = 0.0f;
        if (Cp->Side == ColorSide::Right) {
            X = RowRight - (HasExpandArrow ? 38.0f : 24.0f)
                - (27.0f * static_cast<float>(RightIdx))
                - (27.0f * static_cast<float>(Keybinds.size()))
                - RightOffset;
            ++RightIdx;
        }
        else {
            X = LabelTextEndX + 7.0f + (27.0f * static_cast<float>(LeftIdx));
            ++LeftIdx;
        }
        (void)RowLeft;
        const ImVec2 SMin(std::floor(X), std::floor(RowTop + 2.0f));
        const ImVec2 SMax(SMin.x + 22.0f, SMin.y + 9.0f);
        Cp->RenderSwatch(Ctx, SMin, SMax);
    }
}

// --- ToggleElement ---

void ToggleElement::Set(bool NewValue, bool FireCallback) {
    for (const auto& Kb : Keybinds) {
        if (Kb && Kb->Mode == "Always On" && !NewValue) return;
    }
    Value = NewValue;
    for (const auto& Kb : Keybinds) {
        if (Kb) Kb->SyncFromParent(NewValue);
    }
    if (FireCallback && Callback) Callback(Value);
}

float ToggleElement::MeasureHeight(float) const {
    return 11.0f;
}

void ToggleElement::Render(const RenderContext& Ctx, const ImVec2& InMin, float Width) {
    const ImVec2 Min = Drawing::SnapVec(InMin);
    const ThemeData& Theme = Theme::Current;
    ImFont* MenuFont = Font::GetMenuFont();

    const ImVec2 TextSz = MenuFont->CalcTextSizeA(Font::Tahoma.Size, FLT_MAX, 0.0f, Name.c_str());
    const float LabelStartX = Min.x + 18.0f;

    // Render inline keybinds & colorpickers FIRST so they take click priority over the row toggle
    RenderInlineAttachments(Ctx, Min.x, Min.x + Width, Min.y, LabelStartX + TextSz.x, false);

    // Toggle hitbox (stops before right-side attachments if any)
    float HitRight = Min.x + Width;
    for (const auto& Kb : Keybinds) {
        if (Kb) HitRight = std::min(HitRight, Kb->LastBoxMin.x - 2.0f);
    }
    for (const auto& Cp : ColorPickers) {
        if (Cp && Cp->Side == ColorSide::Right) HitRight = std::min(HitRight, Cp->LastSwatchMin.x - 2.0f);
    }

    char BtnId[64];
    std::snprintf(BtnId, sizeof(BtnId), "##Toggle_%llu", static_cast<unsigned long long>(Id));
    if (Ctx.HitButton(BtnId, Min, ImVec2(std::max(Min.x + 16.0f, HitRight), Min.y + 13.0f))) {
        Set(!Value, true);
    }

    // 11x11 checkbox at (x+3, y+1)
    const ImVec2 BoxMin(Min.x + 3.0f, Min.y + 1.0f);
    const ImVec2 BoxMax(BoxMin.x + 11.0f, BoxMin.y + 11.0f);
    const ImU32 FillCol = Value ? Theme.ToggleActive : Theme.ToggleInactive;
    Drawing::AddOutlinedRect(Ctx.Draw, BoxMin, BoxMax, FillCol, Theme.ToggleOutline, Ctx.Alpha);

    const auto& Grad9 = Texture::Get(Texture::Asset::Gradient9);
    if (Grad9.Id != ImTextureID_Invalid) {
        Drawing::AddTexture(
            Ctx.Draw, Grad9.Id,
            ImVec2(BoxMin.x + 1.0f, BoxMin.y + 1.0f),
            ImVec2(BoxMax.x - 1.0f, BoxMax.y - 1.0f),
            IM_COL32(255, 255, 255, 230), false, Ctx.Alpha
        );
    }

    Drawing::AddTextCenteredY(
        Ctx.Draw, MenuFont, Font::Tahoma.Size,
        LabelStartX, Min.y + 6.5f,
        Name.c_str(), ResolveLabelColor(Theme),
        Theme.TextStrokeEnabled, Theme.TextStrokeColor, Ctx.Alpha
    );
}

// --- ExpandableToggleElement ---

void ExpandableToggleElement::Set(bool NewValue, bool FireCallback) {
    for (const auto& Kb : Keybinds) {
        if (Kb && Kb->Mode == "Always On" && !NewValue) return;
    }
    Value = NewValue;
    for (const auto& Kb : Keybinds) {
        if (Kb) Kb->SyncFromParent(NewValue);
    }
    if (FireCallback && Callback) Callback(Value);
}

float ExpandableToggleElement::MeasureHeight(float) const {
    return Opened ? (11.0f + ExpandedHeight) : 11.0f;
}

void ExpandableToggleElement::Render(const RenderContext& Ctx, const ImVec2& InMin, float Width) {
    const ImVec2 Min = Drawing::SnapVec(InMin);
    const ThemeData& Theme = Theme::Current;
    ImFont* MenuFont = Font::GetMenuFont();

    const ImVec2 TextSz = MenuFont->CalcTextSizeA(Font::Tahoma.Size, FLT_MAX, 0.0f, Name.c_str());
    const float LabelStartX = Min.x + 18.0f;

    // Arrow position matching Luau line 4586
    const float ArrowX = Min.x + Width - (Ctx.IsSection ? 14.0f : (Ctx.ParentScrolls ? 12.0f : 10.0f));
    const ImVec2 ArrowMin(std::floor(ArrowX), Min.y + 4.0f);
    const ImVec2 ArrowMax(ArrowMin.x + 8.0f, ArrowMin.y + 6.0f);

    // Inline attachments first
    RenderInlineAttachments(Ctx, Min.x, Min.x + Width, Min.y, LabelStartX + TextSz.x, true);

    // Arrow hitbox
    char ArrowId[64];
    std::snprintf(ArrowId, sizeof(ArrowId), "##ExpTogArrow_%llu", static_cast<unsigned long long>(Id));
    if (Ctx.HitButton(ArrowId, ImVec2(ArrowMin.x - 3.0f, Min.y), ImVec2(ArrowMax.x + 3.0f, Min.y + 13.0f))) {
        Opened = !Opened;
        Ctx.Lib->ClosePopups();
    }

    // Toggle hitbox (stops before inline attachments & arrow)
    float HitRight = ArrowMin.x - 4.0f;
    for (const auto& Kb : Keybinds) {
        if (Kb) HitRight = std::min(HitRight, Kb->LastBoxMin.x - 2.0f);
    }
    for (const auto& Cp : ColorPickers) {
        if (Cp && Cp->Side == ColorSide::Right) HitRight = std::min(HitRight, Cp->LastSwatchMin.x - 2.0f);
    }

    char BtnId[64];
    std::snprintf(BtnId, sizeof(BtnId), "##ExpTog_%llu", static_cast<unsigned long long>(Id));
    if (Ctx.HitButton(BtnId, Min, ImVec2(std::max(Min.x + 16.0f, HitRight), Min.y + 13.0f))) {
        Set(!Value, true);
    }

    // Checkbox
    const ImVec2 BoxMin(Min.x + 3.0f, Min.y + 1.0f);
    const ImVec2 BoxMax(BoxMin.x + 11.0f, BoxMin.y + 11.0f);
    Drawing::AddOutlinedRect(Ctx.Draw, BoxMin, BoxMax, Value ? Theme.ToggleActive : Theme.ToggleInactive, Theme.ToggleOutline, Ctx.Alpha);
    const auto& Grad9 = Texture::Get(Texture::Asset::Gradient9);
    if (Grad9.Id != ImTextureID_Invalid) {
        Drawing::AddTexture(Ctx.Draw, Grad9.Id, ImVec2(BoxMin.x + 1.0f, BoxMin.y + 1.0f), ImVec2(BoxMax.x - 1.0f, BoxMax.y - 1.0f), IM_COL32(255, 255, 255, 230), false, Ctx.Alpha);
    }

    Drawing::AddTextCenteredY(
        Ctx.Draw, MenuFont, Font::Tahoma.Size,
        LabelStartX, Min.y + 6.5f,
        Name.c_str(), ResolveLabelColor(Theme),
        Theme.TextStrokeEnabled, Theme.TextStrokeColor, Ctx.Alpha
    );

    const auto& ArrowTex = Texture::Get(Texture::Asset::ExpandArrow3);
    if (ArrowTex.Id != ImTextureID_Invalid) {
        Drawing::AddTexture(Ctx.Draw, ArrowTex.Id, ArrowMin, ArrowMax, Theme.White, !Opened, Ctx.Alpha);
    }

    if (Opened) {
        // 1px vertical TreeLine centered under checkbox + 1px TreeOutline
        const float LineX = Min.x + 8.0f;
        const ImVec2 LineMin(LineX - 1.0f, BoxMax.y);
        const ImVec2 LineMax(LineX + 2.0f, Min.y + 11.0f + ExpandedHeight);
        Drawing::AddOutlinedRect(Ctx.Draw, LineMin, LineMax, Value ? Theme.TreeActive : Theme.TreeInactive, Theme.TreeOutline, Ctx.Alpha);

        const ImVec2 ChildMin(Min.x + 10.0f, Min.y + 15.0f);
        const ImVec2 ChildMax(Min.x + Width - 1.0f, Min.y + 11.0f + ExpandedHeight);
        RenderNestedChildren(Ctx, Children, ChildMin, ChildMax, ScrollY, ContentHeight);
    }
}

// --- ExpandableLabelElement ---

float ExpandableLabelElement::MeasureHeight(float) const {
    return Opened ? (12.0f + ExpandedHeight) : 12.0f;
}

void ExpandableLabelElement::Render(const RenderContext& Ctx, const ImVec2& InMin, float Width) {
    const ImVec2 Min = Drawing::SnapVec(InMin);
    const ThemeData& Theme = Theme::Current;
    ImFont* MenuFont = Font::GetMenuFont();

    const float ArrowX = Min.x + Width - (Ctx.IsSection ? 14.0f : (Ctx.ParentScrolls ? 12.0f : 10.0f));
    const ImVec2 ArrowMin(std::floor(ArrowX), Min.y + 3.0f);
    const ImVec2 ArrowMax(ArrowMin.x + 8.0f, ArrowMin.y + 6.0f);

    float TextStartX = Min.x + 4.0f;
    if (Icon == IconKind::Folder) {
        const auto& FolderTex = Texture::Get(Texture::Asset::FolderIcon);
        if (FolderTex.Id != ImTextureID_Invalid) {
            Drawing::AddTexture(Ctx.Draw, FolderTex.Id, ImVec2(Min.x + 3.0f, Min.y + 2.0f), ImVec2(Min.x + 11.0f, Min.y + 9.0f), Theme.White, false, Ctx.Alpha);
        }
        TextStartX = Min.x + 14.0f;
    }
    else if (Icon == IconKind::Palette) {
        const auto& PalTex = Texture::Get(Texture::Asset::PaletteIcon);
        if (PalTex.Id != ImTextureID_Invalid) {
            Drawing::AddTexture(Ctx.Draw, PalTex.Id, ImVec2(Min.x + 3.0f, Min.y + 1.0f), ImVec2(Min.x + 12.0f, Min.y + 10.0f), Theme.White, false, Ctx.Alpha);
        }
        TextStartX = Min.x + 15.0f;
    }

    const ImVec2 TextSz = MenuFont->CalcTextSizeA(Font::Tahoma.Size, FLT_MAX, 0.0f, Text.c_str());
    RenderInlineAttachments(Ctx, Min.x, Min.x + Width, Min.y, TextStartX + TextSz.x, true);

    char BtnId[64];
    std::snprintf(BtnId, sizeof(BtnId), "##ExpLbl_%llu", static_cast<unsigned long long>(Id));
    if (Ctx.HitButton(BtnId, Min, ImVec2(ArrowMax.x + 3.0f, Min.y + 13.0f))) {
        Opened = !Opened;
        Ctx.Lib->ClosePopups();
    }

    Drawing::AddTextCenteredY(
        Ctx.Draw, MenuFont, Font::Tahoma.Size,
        TextStartX, Min.y + 6.0f,
        Text.c_str(), ResolveLabelColor(Theme),
        Theme.TextStrokeEnabled, Theme.TextStrokeColor, Ctx.Alpha
    );

    const auto& ArrowTex = Texture::Get(Texture::Asset::ExpandArrow3);
    if (ArrowTex.Id != ImTextureID_Invalid) {
        Drawing::AddTexture(Ctx.Draw, ArrowTex.Id, ArrowMin, ArrowMax, Theme.White, !Opened, Ctx.Alpha);
    }

    if (Opened) {
        const float LineX = Min.x + 7.0f;
        const ImVec2 LineMin(LineX - 1.0f, Min.y + 12.0f);
        const ImVec2 LineMax(LineX + 2.0f, Min.y + 12.0f + ExpandedHeight);
        Drawing::AddOutlinedRect(Ctx.Draw, LineMin, LineMax, Theme.TreeActive, Theme.TreeOutline, Ctx.Alpha);

        const ImVec2 ChildMin(Min.x + 10.0f, Min.y + 15.0f);
        const ImVec2 ChildMax(Min.x + Width - 1.0f, Min.y + 12.0f + ExpandedHeight);
        RenderNestedChildren(Ctx, Children, ChildMin, ChildMax, ScrollY, ContentHeight);
    }
}

// --- SliderElement ---

void SliderElement::Set(float NewValue, bool FireCallback) {
    const float Prec = ComputeSliderPrecisionStep(Step);
    const float Snapped = std::round(NewValue / Prec) * Prec;
    Value = std::clamp(Snapped, Min, Max);
    if (std::fabs(Value) < 1e-6f) Value = 0.0f;
    if (FireCallback && Callback) Callback(Value);
}

std::string SliderElement::FormatValue() const {
    for (const auto& Spec : Specials) {
        if (std::fabs(Value - Spec.second) < 1e-4f) {
            return Spec.first;
        }
    }
    const int Decimals = CountDecimalPlaces(Step);
    char Buf[64];
    if (Decimals == 0) {
        std::snprintf(Buf, sizeof(Buf), "%d%s", static_cast<int>(std::round(Value)), Prefix.c_str());
    }
    else {
        std::snprintf(Buf, sizeof(Buf), "%.*f%s", Decimals, Value, Prefix.c_str());
    }
    return Buf;
}

float SliderElement::MeasureHeight(float) const {
    return 22.0f;
}

void SliderElement::Render(const RenderContext& Ctx, const ImVec2& InMin, float Width) {
    const ImVec2 RowMin = Drawing::SnapVec(InMin);
    const ThemeData& Theme = Theme::Current;
    ImFont* MenuFont = Font::GetMenuFont();

    const float TrackRight = ComputeBoxRight(Ctx, RowMin.x + Width);
    const ImVec2 TrackMin(RowMin.x + 3.0f, RowMin.y + 12.0f);
    const ImVec2 TrackMax(TrackRight, RowMin.y + 23.0f);

    // + and - buttons above right edge of track (Luau: Plus at -24, Minus at -9)
    const ImVec2 PlusMin(TrackRight - 24.0f, RowMin.y + 2.0f);
    const ImVec2 PlusMax(PlusMin.x + 9.0f, PlusMin.y + 9.0f);
    const ImVec2 MinusMin(TrackRight - 9.0f, RowMin.y + 5.0f);
    const ImVec2 MinusMax(MinusMin.x + 5.0f, MinusMin.y + 3.0f);

    const bool ShiftDown = ImGui::IsKeyDown(ImGuiKey_LeftShift) || ImGui::IsKeyDown(ImGuiKey_RightShift);
    const float ButtonDelta = ShiftDown ? ComputeSliderPrecisionStep(Step) : 1.0f;
    const float Now = static_cast<float>(ImGui::GetTime());

    char PlusId[64], MinusId[64], TrackId[64];
    std::snprintf(PlusId, sizeof(PlusId), "##SliderPlus_%llu", static_cast<unsigned long long>(Id));
    std::snprintf(MinusId, sizeof(MinusId), "##SliderMinus_%llu", static_cast<unsigned long long>(Id));
    std::snprintf(TrackId, sizeof(TrackId), "##SliderTrack_%llu", static_cast<unsigned long long>(Id));

    bool PlusHeld = false, MinusHeld = false;
    Ctx.HitButton(PlusId, ImVec2(PlusMin.x - 2.0f, RowMin.y), ImVec2(PlusMax.x + 2.0f, RowMin.y + 11.0f), nullptr, &PlusHeld);
    if (ImGui::IsItemActivated()) {
        Set(Value + ButtonDelta, true);
        HoldButton = 1;
        HoldNextTime = Now + 0.30f;
    }

    Ctx.HitButton(MinusId, ImVec2(MinusMin.x - 3.0f, RowMin.y), ImVec2(MinusMax.x + 3.0f, RowMin.y + 11.0f), nullptr, &MinusHeld);
    if (ImGui::IsItemActivated()) {
        Set(Value - ButtonDelta, true);
        HoldButton = -1;
        HoldNextTime = Now + 0.30f;
    }

    if (HoldButton != 0) {
        const bool StillDown = ImGui::IsMouseDown(ImGuiMouseButton_Left) && ((HoldButton == 1 && PlusHeld) || (HoldButton == -1 && MinusHeld));
        if (!StillDown) {
            HoldButton = 0;
        }
        else if (Now >= HoldNextTime) {
            Set(Value + (HoldButton == 1 ? ButtonDelta : -ButtonDelta), true);
            HoldNextTime = Now + 0.15f;
        }
    }

    bool TrackHeld = false;
    Ctx.HitButton(TrackId, TrackMin, TrackMax, nullptr, &TrackHeld);
    if (ImGui::IsItemActivated()) Dragging = true;
    if (Dragging) {
        if (!ImGui::IsMouseDown(ImGuiMouseButton_Left)) {
            Dragging = false;
        }
        else {
            const float InnerW = std::max(1.0f, (TrackMax.x - TrackMin.x) - 2.0f);
            const float T = std::clamp((ImGui::GetIO().MousePos.x - (TrackMin.x + 1.0f)) / InnerW, 0.0f, 1.0f);
            Set(Min + (Max - Min) * T, true);
        }
    }

    // Label (clipped slightly if very long so it doesn't collide with + / -)
    {
        Drawing::ScopedClip LabelClip(Ctx.Draw, RowMin, ImVec2(PlusMin.x - 3.0f, RowMin.y + 12.0f));
        Drawing::AddOutlineText(
            Ctx.Draw, MenuFont, Font::Tahoma.Size,
            ImVec2(RowMin.x + 5.0f, RowMin.y - 1.0f),
            Name.c_str(), ResolveLabelColor(Theme),
            Theme.TextStrokeEnabled, Theme.TextStrokeColor, Ctx.Alpha
        );
    }

    const auto& PlusTex = Texture::Get(Texture::Asset::PlusIcon);
    if (PlusTex.Id != ImTextureID_Invalid) {
        Drawing::AddTexture(Ctx.Draw, PlusTex.Id, PlusMin, PlusMax, Theme.White, false, Ctx.Alpha);
    }
    const auto& MinusTex = Texture::Get(Texture::Asset::MinusIcon);
    if (MinusTex.Id != ImTextureID_Invalid) {
        Drawing::AddTexture(Ctx.Draw, MinusTex.Id, MinusMin, MinusMax, Theme.White, false, Ctx.Alpha);
    }

    // Track background (1px Outline + SliderBackground)
    Drawing::AddOutlinedRect(Ctx.Draw, TrackMin, TrackMax, Theme.SliderBackground, Theme.Outline, Ctx.Alpha);

    // Fill bar (1px inset) + Gradient.png overlay
    const float Frac = (Max > Min) ? std::clamp((Value - Min) / (Max - Min), 0.0f, 1.0f) : 0.0f;
    const float InnerW = (TrackMax.x - TrackMin.x) - 2.0f;
    const float FillW = std::floor(InnerW * Frac);
    if (FillW > 0.0f) {
        const ImVec2 FMin(TrackMin.x + 1.0f, TrackMin.y + 1.0f);
        const ImVec2 FMax(FMin.x + FillW, TrackMax.y - 1.0f);
        Ctx.Draw->AddRectFilled(FMin, FMax, Drawing::ApplyAlpha(Theme.SliderFill, Ctx.Alpha));
        const auto& Grad = Texture::Get(Texture::Asset::Gradient);
        if (Grad.Id != ImTextureID_Invalid) {
            Drawing::AddTexture(Ctx.Draw, Grad.Id, FMin, FMax, IM_COL32(255, 255, 255, 240), false, Ctx.Alpha);
        }
    }

    const std::string ValStr = FormatValue();
    Drawing::AddTextCentered(
        Ctx.Draw, MenuFont, Font::Tahoma.Size,
        TrackMin, TrackMax, ValStr.c_str(), Theme.TextA,
        Theme.TextStrokeEnabled, Theme.TextStrokeColor, Ctx.Alpha
    );
}

// --- DropdownElement ---

void DropdownElement::SetOptions(std::vector<std::string> NewOptions) {
    Options = std::move(NewOptions);
    if (!MultiChoice) {
        if (!SelectedSingle.empty() && std::find(Options.begin(), Options.end(), SelectedSingle) == Options.end()) {
            SelectedSingle = Options.empty() ? "" : Options[0];
        }
    }
    else {
        SelectedMulti.erase(
            std::remove_if(SelectedMulti.begin(), SelectedMulti.end(), [&](const std::string& S) {
                return std::find(Options.begin(), Options.end(), S) == Options.end();
            }),
            SelectedMulti.end()
        );
    }
}

void DropdownElement::SetSingle(const std::string& Val, bool FireCallback) {
    if (!Val.empty() && std::find(Options.begin(), Options.end(), Val) == Options.end()) return;
    SelectedSingle = Val;
    if (FireCallback && Callback) Callback(SelectedSingle, SelectedMulti);
}

void DropdownElement::SetMulti(const std::vector<std::string>& Vals, bool FireCallback) {
    SelectedMulti.clear();
    for (const auto& V : Vals) {
        if (std::find(Options.begin(), Options.end(), V) != Options.end()) {
            SelectedMulti.push_back(V);
        }
    }
    if (FireCallback && Callback) Callback(SelectedSingle, SelectedMulti);
}

void DropdownElement::ToggleOption(const std::string& Option) {
    if (MultiChoice) {
        auto It = std::find(SelectedMulti.begin(), SelectedMulti.end(), Option);
        if (It != SelectedMulti.end()) {
            if (static_cast<int>(SelectedMulti.size()) > MinSelection) {
                SelectedMulti.erase(It);
            }
        }
        else {
            SelectedMulti.push_back(Option);
        }
    }
    else {
        if (SelectedSingle == Option) {
            if (MinSelection < 1) SelectedSingle.clear();
        }
        else {
            SelectedSingle = Option;
        }
    }
    if (Callback) Callback(SelectedSingle, SelectedMulti);
}

bool DropdownElement::IsOptionSelected(const std::string& Option) const {
    if (MultiChoice) {
        return std::find(SelectedMulti.begin(), SelectedMulti.end(), Option) != SelectedMulti.end();
    }
    return SelectedSingle == Option;
}

std::string DropdownElement::DisplayText() const {
    if (MultiChoice) {
        if (SelectedMulti.empty()) return "None";
        std::string Out;
        for (std::size_t i = 0; i < SelectedMulti.size(); ++i) {
            if (i > 0) Out += ", ";
            Out += SelectedMulti[i];
        }
        return Out;
    }
    return SelectedSingle.empty() ? "None" : SelectedSingle;
}

float DropdownElement::MeasureHeight(float) const {
    return Name.empty() ? 18.0f : 29.0f;
}

void DropdownElement::Render(const RenderContext& Ctx, const ImVec2& InMin, float Width) {
    const ImVec2 Min = Drawing::SnapVec(InMin);
    const ThemeData& Theme = Theme::Current;
    ImFont* MenuFont = Font::GetMenuFont();

    const bool IsNamed = !Name.empty();
    const float BoxY = Min.y + (IsNamed ? 12.0f : 1.0f);
    const float BoxRight = ComputeBoxRight(Ctx, Min.x + Width);
    const ImVec2 BoxMin(Min.x + 3.0f, BoxY);
    const ImVec2 BoxMax(BoxRight, BoxY + 18.0f);

    if (IsNamed) {
        Drawing::AddOutlineText(
            Ctx.Draw, MenuFont, Font::Tahoma.Size,
            ImVec2(Min.x + 5.0f, Min.y - 1.0f),
            Name.c_str(), ResolveLabelColor(Theme),
            Theme.TextStrokeEnabled, Theme.TextStrokeColor, Ctx.Alpha
        );
    }

    char BtnId[64];
    std::snprintf(BtnId, sizeof(BtnId), "##Drop_%llu", static_cast<unsigned long long>(Id));
    if (Ctx.HitButton(BtnId, BoxMin, BoxMax)) {
        if (Ctx.Lib->ClosedPopupOwnerThisFrame != Id && !Options.empty()) {
            Ctx.Lib->OpenDropdown(std::static_pointer_cast<DropdownElement>(shared_from_this()), ImVec2(BoxMin.x, BoxMax.y + 3.0f), BoxMax.x - BoxMin.x);
        }
    }

    const ImU32 RingCol = MultiChoice ? Theme.DropdownGradientB : Theme.DropdownGradientA;
    const ImU32 GradTop = MultiChoice ? Theme.DropdownGradientA : Theme.DropdownGradientB;
    const ImU32 GradBot = MultiChoice ? Theme.DropdownGradientB : Theme.DropdownGradientA;
    Drawing::AddBezelPanel(Ctx.Draw, BoxMin, BoxMax, GradTop, RingCol, Theme.DropdownOutline, Ctx.Alpha);
    Drawing::AddVerticalGradient(Ctx.Draw, ImVec2(BoxMin.x + 2.0f, BoxMin.y + 2.0f), ImVec2(BoxMax.x - 2.0f, BoxMax.y - 2.0f), GradTop, GradBot, Ctx.Alpha);

    // Value text (clipped before right icon)
    const std::string Disp = DisplayText();
    {
        Drawing::ScopedClip TextClip(Ctx.Draw, ImVec2(BoxMin.x + 3.0f, BoxMin.y + 1.0f), ImVec2(BoxMax.x - 20.0f, BoxMax.y - 1.0f));
        Drawing::AddTextCenteredY(
            Ctx.Draw, MenuFont, Font::Tahoma.Size,
            BoxMin.x + 4.0f, (BoxMin.y + BoxMax.y) * 0.5f,
            Disp.c_str(), Theme.TextA,
            Theme.TextStrokeEnabled, Theme.TextStrokeColor, Ctx.Alpha
        );
    }

    if (MultiChoice) {
        const auto& Ellip = Texture::Get(Texture::Asset::Ellipsis);
        if (Ellip.Id != ImTextureID_Invalid) {
            const ImVec2 IMin(BoxMax.x - 16.0f, std::floor((BoxMin.y + BoxMax.y) * 0.5f - 2.0f));
            Drawing::AddTexture(Ctx.Draw, Ellip.Id, IMin, ImVec2(IMin.x + 11.0f, IMin.y + 4.0f), Theme.White, false, Ctx.Alpha);
        }
    }
    else {
        const auto& Minus = Texture::Get(Texture::Asset::MinusIcon);
        if (Minus.Id != ImTextureID_Invalid) {
            const ImVec2 IMin(BoxMax.x - 10.0f, std::floor((BoxMin.y + BoxMax.y) * 0.5f - 1.0f));
            Drawing::AddTexture(Ctx.Draw, Minus.Id, IMin, ImVec2(IMin.x + 5.0f, IMin.y + 3.0f), Theme.White, false, Ctx.Alpha);
        }
    }
}

// --- TextBoxElement ---

void TextBoxElement::Set(const std::string& Val, bool FireCallback) {
    Value = Val;
    std::snprintf(Buffer, sizeof(Buffer), "%s", Val.c_str());
    if (FireCallback && Callback) Callback(Value, false);
}

float TextBoxElement::MeasureHeight(float) const {
    return Name.empty() ? 20.0f : 31.0f;
}

void TextBoxElement::Render(const RenderContext& Ctx, const ImVec2& InMin, float Width) {
    const ImVec2 Min = Drawing::SnapVec(InMin);
    const ThemeData& Theme = Theme::Current;
    ImFont* MenuFont = Font::GetMenuFont();

    if (FlashTimer > 0.0f) FlashTimer = std::max(0.0f, FlashTimer - Ctx.Dt);

    const bool IsNamed = !Name.empty();
    const float BoxY = Min.y + (IsNamed ? 12.0f : 1.0f);
    const float BoxRight = ComputeBoxRight(Ctx, Min.x + Width);
    const ImVec2 BoxMin(Min.x + 3.0f, BoxY);
    const ImVec2 BoxMax(BoxRight, BoxY + 20.0f);

    if (IsNamed) {
        Drawing::AddOutlineText(
            Ctx.Draw, MenuFont, Font::Tahoma.Size,
            ImVec2(Min.x + 5.0f, Min.y - 1.0f),
            Name.c_str(), ResolveLabelColor(Theme),
            Theme.TextStrokeEnabled, Theme.TextStrokeColor, Ctx.Alpha
        );
    }

    Drawing::AddBezelPanel(Ctx.Draw, BoxMin, BoxMax, Theme.TextBoxBackground, Theme.TextBoxInline, Theme.TextBoxOutline, Ctx.Alpha);

    {
        Drawing::ScopedClip InputClip(Ctx.Draw, ImVec2(BoxMin.x + 2.0f, BoxMin.y + 2.0f), ImVec2(BoxMax.x - 2.0f, BoxMax.y - 2.0f));

        const ImU32 TextCol = (WasFocused || FlashTimer > 0.0f) ? Theme.AccentA : Theme.TextA;
        ImGui::SetCursorScreenPos(ImVec2(BoxMin.x + 4.0f, BoxMin.y + 4.0f));
        ImGui::SetNextItemWidth(std::max(10.0f, (BoxMax.x - BoxMin.x) - 8.0f));
        ImGui::PushFont(MenuFont);
        ImGui::PushStyleColor(ImGuiCol_FrameBg, IM_COL32(0, 0, 0, 0));
        ImGui::PushStyleColor(ImGuiCol_Text, Drawing::ApplyAlpha(TextCol, Ctx.Alpha));
        ImGui::PushStyleColor(ImGuiCol_TextDisabled, Drawing::ApplyAlpha(Theme.TextB, Ctx.Alpha));
        ImGui::PushStyleVar(ImGuiStyleVar_FramePadding, ImVec2(0.0f, 0.0f));

        char InputId[64];
        std::snprintf(InputId, sizeof(InputId), "##TextBox_%llu", static_cast<unsigned long long>(Id));
        const ImGuiInputTextFlags Flags = RequireSubmit ? ImGuiInputTextFlags_EnterReturnsTrue : 0;
        const bool Edited = ImGui::InputTextWithHint(InputId, Placeholder.c_str(), Buffer, sizeof(Buffer), Flags);
        const bool Active = ImGui::IsItemActive();
        const bool Deactivated = ImGui::IsItemDeactivated();
        const bool DeactivatedAfterEdit = ImGui::IsItemDeactivatedAfterEdit();

        ImGui::PopStyleVar();
        ImGui::PopStyleColor(3);
        ImGui::PopFont();

        if (Active && !WasFocused) {
            OldValue = Buffer;
        }
        WasFocused = Active;

        if (!RequireSubmit && Edited) {
            Value = Buffer;
            if (Callback) Callback(Value, false);
        }

        if (Deactivated) {
            const bool Submitted = Edited || (DeactivatedAfterEdit && ImGui::IsKeyPressed(ImGuiKey_Enter));
            if (RequireSubmit && !Submitted) {
                Set(ClearOnSubmit ? DefaultValue : OldValue, false);
            }
            else {
                const std::string SubmittedText = Buffer;
                if (ClearOnSubmit) {
                    Value = ResetText.empty() ? DefaultValue : ResetText;
                    std::snprintf(Buffer, sizeof(Buffer), "%s", Value.c_str());
                    FlashTimer = 0.35f;
                }
                else {
                    Value = SubmittedText;
                }
                if (Callback) Callback(SubmittedText, true);
            }
        }
    }
}

// --- CodeBoxElement ---

void CodeBoxElement::SetText(const std::string& Text) {
    Buffer = Text;
}

float CodeBoxElement::MeasureHeight(float) const {
    return BoxHeight;
}

void CodeBoxElement::Render(const RenderContext& Ctx, const ImVec2& InMin, float Width) {
    const ImVec2 Min = Drawing::SnapVec(InMin);
    const ImVec2 Max(Min.x + Width - 2.0f, Min.y + BoxHeight);
    const ThemeData& Theme = Theme::Current;
    ImFont* CodeFont = Font::ConsolasBold.Handle != nullptr ? Font::ConsolasBold.Handle : Font::GetMenuFont();

    Ctx.Draw->AddRectFilled(Min, Max, Drawing::ApplyAlpha(IM_COL32(30, 30, 30, 255), Ctx.Alpha));
    Ctx.Draw->AddRectFilled(ImVec2(Max.x - 14.0f, Min.y), ImVec2(Max.x - 13.0f, Max.y), Drawing::ApplyAlpha(IM_COL32(56, 56, 56, 255), Ctx.Alpha));

    int LineCount = 1;
    for (char C : Buffer) {
        if (C == '\n') ++LineCount;
    }

    {
        Drawing::ScopedClip Clip(Ctx.Draw, Min, Max);
        for (int i = 0; i < LineCount; ++i) {
            const float Y = Min.y + 4.0f + static_cast<float>(i) * 16.5f;
            if (Y > Max.y) break;
            char NumBuf[16];
            std::snprintf(NumBuf, sizeof(NumBuf), "%d", i + 1);
            Drawing::AddOutlineText(Ctx.Draw, CodeFont, Font::ConsolasBold.Size, ImVec2(Min.x + 20.0f, Y), NumBuf, IM_COL32(212, 212, 212, 255), false, Theme.Black, Ctx.Alpha);
        }

        static char EditBuf[16384];
        std::snprintf(EditBuf, sizeof(EditBuf), "%s", Buffer.c_str());
        ImGui::SetCursorScreenPos(ImVec2(Min.x + 56.0f, Min.y + 4.0f));
        ImGui::PushFont(CodeFont);
        ImGui::PushStyleColor(ImGuiCol_FrameBg, IM_COL32(0, 0, 0, 0));
        ImGui::PushStyleColor(ImGuiCol_Text, Drawing::ApplyAlpha(IM_COL32(212, 212, 212, 255), Ctx.Alpha));
        char CodeId[64];
        std::snprintf(CodeId, sizeof(CodeId), "##CodeBox_%llu", static_cast<unsigned long long>(Id));
        if (ImGui::InputTextMultiline(CodeId, EditBuf, sizeof(EditBuf), ImVec2(std::max(20.0f, Max.x - Min.x - 70.0f), BoxHeight - 8.0f))) {
            Buffer = EditBuf;
        }
        ImGui::PopStyleColor(2);
        ImGui::PopFont();
    }
}

// --- ButtonElement ---

void ButtonElement::Activate() {
    if (Confirm) {
        if (ConfirmPending) {
            ConfirmPending = false;
            ConfirmTimer = 0.0f;
            FlashTimer = 0.20f;
            if (Callback) Callback();
        }
        else {
            ConfirmPending = true;
            ConfirmTimer = 3.0f;
        }
    }
    else {
        FlashTimer = 0.20f;
        if (Callback) Callback();
    }
}

float ButtonElement::MeasureHeight(float) const {
    return 16.0f;
}

void ButtonElement::Render(const RenderContext& Ctx, const ImVec2& InMin, float Width) {
    const ImVec2 Min = Drawing::SnapVec(InMin);
    const ThemeData& Theme = Theme::Current;
    ImFont* MenuFont = Font::GetMenuFont();

    if (FlashTimer > 0.0f) FlashTimer = std::max(0.0f, FlashTimer - Ctx.Dt);
    if (ConfirmPending) {
        ConfirmTimer -= Ctx.Dt;
        if (ConfirmTimer <= 0.0f) {
            ConfirmPending = false;
            ConfirmTimer = 0.0f;
        }
    }

    const float BoxRight = ComputeBoxRight(Ctx, Min.x + Width);
    const ImVec2 BoxMin(Min.x + 3.0f, Min.y + 1.0f);
    const ImVec2 BoxMax(BoxRight, Min.y + 17.0f);

    char BtnId[64];
    std::snprintf(BtnId, sizeof(BtnId), "##Btn_%llu", static_cast<unsigned long long>(Id));
    if (Ctx.HitButton(BtnId, BoxMin, BoxMax)) {
        Activate();
    }

    const bool Flashing = (FlashTimer > 0.0f);
    const ImU32 GradTop = Flashing ? Theme.ContrastB : Theme.ButtonGradientA;
    const ImU32 GradBot = Flashing ? Theme.ContrastB : Theme.ButtonGradientB;
    Drawing::AddBezelPanel(Ctx.Draw, BoxMin, BoxMax, GradBot, Theme.ButtonGradientA, Theme.ButtonOutline, Ctx.Alpha);
    Drawing::AddVerticalGradient(Ctx.Draw, ImVec2(BoxMin.x + 2.0f, BoxMin.y + 2.0f), ImVec2(BoxMax.x - 2.0f, BoxMax.y - 2.0f), GradTop, GradBot, Ctx.Alpha);

    std::string Display = Name;
    if (ConfirmPending) {
        char ConfirmBuf[64];
        std::snprintf(ConfirmBuf, sizeof(ConfirmBuf), "Confirm? [%.1f]", std::max(0.0f, ConfirmTimer));
        Display = ConfirmBuf;
    }
    else if (Flashing && !CallbackText.empty()) {
        Display = CallbackText;
    }

    Drawing::AddTextCentered(
        Ctx.Draw, MenuFont, Font::Tahoma.Size,
        BoxMin, BoxMax, Display.c_str(), Theme.TextA,
        Theme.TextStrokeEnabled, Theme.TextStrokeColor, Ctx.Alpha
    );
}

// --- LabelElement ---

float LabelElement::MeasureHeight(float) const {
    ImFont* MenuFont = Font::GetMenuFont();
    const ImVec2 Sz = Drawing::CalcRichTextSize(MenuFont, Font::Tahoma.Size, Text.c_str());
    return std::max(10.0f, std::ceil(Sz.y) - 1.0f);
}

void LabelElement::Render(const RenderContext& Ctx, const ImVec2& InMin, float Width) {
    const ImVec2 Min = Drawing::SnapVec(InMin);
    const ThemeData& Theme = Theme::Current;
    ImFont* MenuFont = Font::GetMenuFont();

    float TextX = Min.x + 4.0f;
    if (Icon == IconKind::Palette) {
        const auto& PalTex = Texture::Get(Texture::Asset::PaletteIcon);
        if (PalTex.Id != ImTextureID_Invalid) {
            Drawing::AddTexture(Ctx.Draw, PalTex.Id, ImVec2(Min.x + 3.0f, Min.y + 1.0f), ImVec2(Min.x + 12.0f, Min.y + 10.0f), Theme.White, false, Ctx.Alpha);
        }
        TextX = Min.x + 15.0f;
    }
    else if (Icon == IconKind::Folder) {
        const auto& FolTex = Texture::Get(Texture::Asset::FolderIcon);
        if (FolTex.Id != ImTextureID_Invalid) {
            Drawing::AddTexture(Ctx.Draw, FolTex.Id, ImVec2(Min.x + 3.0f, Min.y + 2.0f), ImVec2(Min.x + 11.0f, Min.y + 9.0f), Theme.White, false, Ctx.Alpha);
        }
        TextX = Min.x + 14.0f;
    }

    const ImVec2 Sz = Drawing::CalcRichTextSize(MenuFont, Font::Tahoma.Size, Text.c_str());
    RenderInlineAttachments(Ctx, Min.x, Min.x + Width, Min.y, TextX + Sz.x, false);

    Drawing::AddRichText(
        Ctx.Draw, MenuFont, Font::Tahoma.Size,
        ImVec2(TextX, Min.y - 1.0f), ImVec2(Min.x + Width, Min.y + Sz.y + 2.0f),
        Text.c_str(), ResolveLabelColor(Theme),
        Theme.TextStrokeEnabled, Theme.TextStrokeColor, Ctx.Alpha, false
    );
}

// --- ListElement ---

void ListElement::SetRows(std::vector<Row> NewRows) {
    Rows = std::move(NewRows);
}

void ListElement::SelectKey(const std::string& Key, bool FireCallback) {
    SelectedKey = Key;
    if (FireCallback && Callback) Callback(SelectedKey);
}

float ListElement::MeasureHeight(float) const {
    return BoxHeight;
}

void ListElement::Render(const RenderContext& Ctx, const ImVec2& InMin, float Width) {
    const ImVec2 Min = Drawing::SnapVec(InMin);
    const ImVec2 Max(Min.x + std::floor(Width), Min.y + BoxHeight);
    const ThemeData& Theme = Theme::Current;
    ImFont* MenuFont = Font::GetMenuFont();

    // 20px column header
    const ImVec2 HeaderMin(Min.x, Min.y);
    const ImVec2 HeaderMax(Max.x, Min.y + 20.0f);
    Drawing::AddBezelPanel(Ctx.Draw, HeaderMin, HeaderMax, Theme.ContrastB, Theme.ContrastA, Theme.Outline, Ctx.Alpha);
    Drawing::AddVerticalGradient(Ctx.Draw, ImVec2(HeaderMin.x + 2.0f, HeaderMin.y + 2.0f), ImVec2(HeaderMax.x - 2.0f, HeaderMax.y - 2.0f), Theme.ContrastA, Theme.ContrastB, Ctx.Alpha);

    const int ColCount = std::max(1, static_cast<int>(Columns.size()));
    const float ColW = (Max.x - Min.x - 4.0f) / static_cast<float>(ColCount);
    for (int c = 0; c < static_cast<int>(Columns.size()); ++c) {
        const ImVec2 CMin(HeaderMin.x + 2.0f + ColW * static_cast<float>(c), HeaderMin.y + 2.0f);
        const ImVec2 CMax(CMin.x + ColW, HeaderMax.y - 2.0f);
        Drawing::AddTextCentered(
            Ctx.Draw, MenuFont, Font::Tahoma.Size,
            CMin, CMax, Columns[static_cast<std::size_t>(c)].c_str(), Theme.TextA,
            Theme.TextStrokeEnabled, Theme.TextStrokeColor, Ctx.Alpha
        );
    }

    // Body area
    const ImVec2 BodyMin(Min.x, HeaderMax.y);
    const ImVec2 BodyMax(Max.x, Max.y);
    Drawing::AddOutlinedRect(Ctx.Draw, BodyMin, BodyMax, Theme.ContrastB, Theme.Outline, Ctx.Alpha);

    const ImVec2 ViewMin(BodyMin.x + 1.0f, BodyMin.y + 2.0f);
    const ImVec2 ViewMax(BodyMax.x - 1.0f, BodyMax.y - 2.0f);
    const float ViewH = std::max(0.0f, ViewMax.y - ViewMin.y);

    int VisibleCount = 0;
    for (const auto& R : Rows) {
        if (R.Visible) ++VisibleCount;
    }
    const float RowStride = 18.0f;
    const float ContentH = static_cast<float>(VisibleCount) * RowStride;
    const bool NeedsScroll = (ContentH > ViewH + 0.5f);
    const float MaxScroll = std::max(0.0f, ContentH - ViewH);
    ScrollY = std::clamp(ScrollY, 0.0f, MaxScroll);

    const float RowsRight = NeedsScroll ? (ViewMax.x - 4.0f) : ViewMax.x;
    const float InnerColW = (RowsRight - ViewMin.x) / static_cast<float>(ColCount);

    {
        Drawing::ScopedClip Clip(Ctx.Draw, ViewMin, ImVec2(RowsRight, ViewMax.y));
        RenderContext RowCtx = Ctx;
        RowCtx.ClipMin = ImVec2(std::max(Ctx.ClipMin.x, ViewMin.x), std::max(Ctx.ClipMin.y, ViewMin.y));
        RowCtx.ClipMax = ImVec2(std::min(Ctx.ClipMax.x, RowsRight), std::min(Ctx.ClipMax.y, ViewMax.y));

        float Y = ViewMin.y - ScrollY;
        int VisIdx = 0;
        for (int r = 0; r < static_cast<int>(Rows.size()); ++r) {
            auto& Row = Rows[static_cast<std::size_t>(r)];
            if (!Row.Visible) continue;

            const ImVec2 RMin(ViewMin.x, Y);
            const ImVec2 RMax(RowsRight, Y + 14.0f);
            if (RMax.y >= ViewMin.y && RMin.y <= ViewMax.y) {
                bool Hovered = false;
                if (Clickable) {
                    char RowId[64];
                    std::snprintf(RowId, sizeof(RowId), "##ListRow_%llu_%d", static_cast<unsigned long long>(Id), r);
                    if (RowCtx.HitButton(RowId, RMin, RMax, &Hovered)) {
                        SelectKey(Row.Key, true);
                    }
                }
                const bool Selected = (Row.Key == SelectedKey);
                Row.HoverAnim = Drawing::Approach(Row.HoverAnim, (Selected || Hovered) ? 1.0f : 0.0f, kHoverDuration, Ctx.Dt);
                const ImU32 RowCol = Drawing::LerpColor(Theme.TextA, Theme.AccentA, Row.HoverAnim);

                for (int c = 0; c < ColCount; ++c) {
                    const ImVec2 CMin(ViewMin.x + InnerColW * static_cast<float>(c), RMin.y);
                    const ImVec2 CMax(CMin.x + InnerColW, RMax.y);
                    if (c < static_cast<int>(Row.Cells.size())) {
                        Drawing::ScopedClip CellClip(Ctx.Draw, CMin, ImVec2(CMax.x - 2.0f, CMax.y));
                        Drawing::AddRichText(
                            Ctx.Draw, MenuFont, Font::Tahoma.Size,
                            CMin, CMax, Row.Cells[static_cast<std::size_t>(c)].c_str(),
                            RowCol, Theme.TextStrokeEnabled, Theme.TextStrokeColor, Ctx.Alpha, true
                        );
                    }
                    if (c + 1 < ColCount) {
                        const float DivX = std::floor(CMax.x);
                        Ctx.Draw->AddRectFilled(ImVec2(DivX - 1.0f, RMin.y + 1.0f), ImVec2(DivX + 2.0f, RMax.y - 1.0f), Drawing::ApplyAlpha(Theme.Black, Ctx.Alpha));
                        Ctx.Draw->AddRectFilled(ImVec2(DivX, RMin.y + 2.0f), ImVec2(DivX + 1.0f, RMax.y - 2.0f), Drawing::ApplyAlpha(Theme.White, Ctx.Alpha));
                    }
                }
            }
            Y += RowStride;
            ++VisIdx;
        }
    }

    if (NeedsScroll && ViewH > 4.0f) {
        Ctx.Draw->AddRectFilled(ImVec2(ViewMax.x - 4.0f, ViewMin.y), ImVec2(ViewMax.x, ViewMax.y), Drawing::ApplyAlpha(Theme.Outline, Ctx.Alpha));
        const float Ratio = std::clamp(ViewH / ContentH, 0.08f, 1.0f);
        const float ThumbH = std::max(10.0f, std::floor(ViewH * Ratio));
        const float Frac = (MaxScroll > 0.0f) ? (ScrollY / MaxScroll) : 0.0f;
        const float ThumbY = std::floor(ViewMin.y + (ViewH - ThumbH) * Frac);
        Ctx.Draw->AddRectFilled(ImVec2(ViewMax.x - 3.0f, ThumbY), ImVec2(ViewMax.x - 1.0f, ThumbY + ThumbH), Drawing::ApplyAlpha(Theme.AccentA, Ctx.Alpha));

        if (!Ctx.Lib->WheelConsumed) {
            const float Wheel = ImGui::GetIO().MouseWheel;
            if (Wheel != 0.0f && Ctx.IsRectHovered(BodyMin, BodyMax)) {
                ScrollY = std::clamp(ScrollY - Wheel * 24.0f, 0.0f, MaxScroll);
                Ctx.Lib->WheelConsumed = true;
            }
        }
    }
}

// --- ColorPickerElement swatch ---

void ColorPickerElement::SetHSV(const HSVColor& NewVal, bool FireCallback) {
    Value = NewVal;
    if (FireCallback && Callback) {
        Callback(Value.ToU32(true), Value.Transparency);
    }
}

void ColorPickerElement::FromRGB(ImU32 Color, bool FireCallback, float Trans) {
    const float UseTrans = (Trans >= 0.0f) ? Trans : Value.Transparency;
    SetHSV(HSVColor::FromU32(Color, Value.HasTransparency, UseTrans), FireCallback);
}

void ColorPickerElement::RenderSwatch(const RenderContext& Ctx, const ImVec2& Min, const ImVec2& Max) {
    LastSwatchMin = Min;
    LastSwatchMax = Max;

    char BtnId[64];
    std::snprintf(BtnId, sizeof(BtnId), "##CpSwatch_%llu", static_cast<unsigned long long>(Id));
    Ctx.HitButton(BtnId, Min, Max, nullptr, nullptr, ImGuiButtonFlags_MouseButtonLeft | ImGuiButtonFlags_MouseButtonRight);

    if (ImGui::IsItemClicked(ImGuiMouseButton_Left)) {
        if (Ctx.Lib->ClosedPopupOwnerThisFrame != Id) {
            Ctx.Lib->OpenColorPicker(shared_from_this(), ImVec2(Min.x - 1.0f, Max.y + 4.0f));
        }
    }
    else if (ImGui::IsItemClicked(ImGuiMouseButton_Right)) {
        if (Ctx.Lib->ClosedPopupOwnerThisFrame != Id) {
            Ctx.Lib->OpenColorContext(shared_from_this(), ImVec2(Min.x - 1.0f, Max.y + 4.0f));
        }
    }

    const ImU32 Solid = Value.ToU32(false);
    if (Value.HasTransparency) {
        const auto& TransTex = Texture::Get(Texture::Asset::ColorpickerTransparency);
        if (TransTex.Id != ImTextureID_Invalid) {
            Drawing::AddTexture(Ctx.Draw, TransTex.Id, Min, Max, Theme::Current.White, false, Ctx.Alpha);
        }
        const float OpaqueAlpha = 1.0f - std::clamp(Value.Transparency, 0.0f, 1.0f);
        Ctx.Draw->AddRectFilled(
            ImVec2(Min.x + 2.0f, Min.y + 2.0f),
            ImVec2(Max.x - 2.0f, Max.y - 2.0f),
            Drawing::ApplyAlpha(Solid, Ctx.Alpha * OpaqueAlpha)
        );
        const auto& Shad2 = Texture::Get(Texture::Asset::ColorpickerShadow2);
        if (Shad2.Id != ImTextureID_Invalid) {
            const float ImgAlpha = 1.0f - std::max(Value.Transparency + 0.1f, 0.65f);
            Drawing::AddTexture(Ctx.Draw, Shad2.Id, Min, Max, Solid, false, Ctx.Alpha * std::max(0.15f, ImgAlpha));
        }
        // 1px dark border (12, 12, 12)
        Ctx.Draw->AddRect(Min, Max, Drawing::ApplyAlpha(IM_COL32(12, 12, 12, 255), Ctx.Alpha));
    }
    else {
        Drawing::AddOutlinedRect(Ctx.Draw, Min, Max, Solid, IM_COL32(12, 12, 12, 255), Ctx.Alpha);
        const auto& Shad = Texture::Get(Texture::Asset::ColorpickerShadow);
        if (Shad.Id != ImTextureID_Invalid) {
            Drawing::AddTexture(Ctx.Draw, Shad.Id, ImVec2(Min.x + 1.0f, Min.y + 1.0f), ImVec2(Max.x - 1.0f, Max.y - 1.0f), Theme::Current.White, false, Ctx.Alpha);
        }
    }
}

// --- KeybindElement box ---

void KeybindElement::SetKey(ImGuiKey NewKey, bool FireCallback) {
    Key = NewKey;
    if (FireCallback && OnChange) OnChange(Key, Active);
}

void KeybindElement::SetMode(const std::string& NewMode, bool FireCallback) {
    Mode = NewMode;
    const bool NewActive = (Mode == "Always On" || Mode == "Off Hold");
    SetActive(NewActive);
    if (auto Parent = ParentControl.lock()) {
        if (auto* Tog = dynamic_cast<ToggleElement*>(Parent.get())) Tog->Set(NewActive, FireCallback);
        else if (auto* Exp = dynamic_cast<ExpandableToggleElement*>(Parent.get())) Exp->Set(NewActive, FireCallback);
    }
    if (FireCallback && OnChange) OnChange(Key, Active);
}

void KeybindElement::SetActive(bool NewActive) {
    Active = NewActive;
}

void KeybindElement::SyncFromParent(bool ParentEnabled) {
    Active = ParentEnabled;
}

std::string KeybindElement::DisplayKey() const {
    if (Listening) return "...";
    return Keys::ShortName(Key);
}

void KeybindElement::RenderBox(const RenderContext& Ctx, const ImVec2& Min, const ImVec2& Max) {
    LastBoxMin = Min;
    LastBoxMax = Max;

    char BtnId[64];
    std::snprintf(BtnId, sizeof(BtnId), "##KbBox_%llu", static_cast<unsigned long long>(Id));
    Ctx.HitButton(BtnId, Min, Max, nullptr, nullptr, ImGuiButtonFlags_MouseButtonLeft | ImGuiButtonFlags_MouseButtonRight);

    if (ImGui::IsItemClicked(ImGuiMouseButton_Left)) {
        const bool WasListening = Listening;
        for (const auto& Other : Ctx.Lib->AllKeybinds) {
            if (Other) Other->Listening = false;
        }
        if (!WasListening) {
            Ctx.Lib->ClosePopups();
            Listening = true;
            WaitReleaseBeforeListen = true;
        }
    }
    else if (ImGui::IsItemClicked(ImGuiMouseButton_Right)) {
        Listening = false;
        if (!Modes.empty() && Ctx.Lib->ClosedPopupOwnerThisFrame != Id) {
            Ctx.Lib->OpenKeybindMode(shared_from_this(), ImVec2(Min.x - 12.0f, Max.y + 4.0f));
        }
    }

    const ThemeData& Theme = Theme::Current;
    ImFont* MenuFont = Font::GetMenuFont();
    Ctx.Draw->AddRectFilled(Min, Max, Drawing::ApplyAlpha(Theme.KeybindBackground, Ctx.Alpha));
    const std::string Disp = DisplayKey();
    Drawing::AddTextCentered(
        Ctx.Draw, MenuFont, Font::Tahoma.Size,
        Min, Max, Disp.c_str(), Listening ? Theme.AccentA : Theme.TextA,
        Theme.TextStrokeEnabled, Theme.TextStrokeColor, Ctx.Alpha
    );
}

// --- Factory Helpers ---

std::shared_ptr<ToggleElement> Library::CreateToggle(Library& Lib, std::vector<std::shared_ptr<ElementBase>>& List, const std::string& Name, const std::string& Flag, const std::string& Category, bool Default, LabelStyle Style, std::function<void(bool)> Callback, bool Exclude) {
    auto E = std::make_shared<ToggleElement>();
    E->Name = Name;
    E->Flag = Flag;
    E->Category = Category;
    E->Value = Default;
    E->DefaultValue = Default;
    E->Style = Style;
    E->Callback = std::move(Callback);
    E->Exclude = Exclude;
    Lib.RegisterElement(E);
    List.push_back(E);
    return E;
}

std::shared_ptr<ExpandableToggleElement> Library::CreateExpandableToggle(Library& Lib, std::vector<std::shared_ptr<ElementBase>>& List, const std::string& Name, const std::string& Flag, const std::string& Category, float ExpandedHeight, bool Default, bool Opened, LabelStyle Style, std::function<void(bool)> Callback, bool Exclude) {
    auto E = std::make_shared<ExpandableToggleElement>();
    E->Name = Name;
    E->Flag = Flag;
    E->Category = Category;
    E->ExpandedHeight = ExpandedHeight;
    E->Value = Default;
    E->DefaultValue = Default;
    E->Opened = Opened;
    E->Style = Style;
    E->Callback = std::move(Callback);
    E->Exclude = Exclude;
    Lib.RegisterElement(E);
    List.push_back(E);
    return E;
}

std::shared_ptr<ExpandableLabelElement> Library::CreateExpandableLabel(Library& Lib, std::vector<std::shared_ptr<ElementBase>>& List, const std::string& Text, float ExpandedHeight, bool Opened, ExpandableLabelElement::IconKind Icon, LabelStyle Style) {
    auto E = std::make_shared<ExpandableLabelElement>();
    E->Text = Text;
    E->ExpandedHeight = ExpandedHeight;
    E->Opened = Opened;
    E->Icon = Icon;
    E->Style = Style;
    E->Exclude = true;
    Lib.RegisterElement(E);
    List.push_back(E);
    return E;
}

std::shared_ptr<SliderElement> Library::CreateSlider(Library& Lib, std::vector<std::shared_ptr<ElementBase>>& List, const std::string& Name, float Min, float Max, float Default, float Step, const std::string& Prefix, const std::string& Flag, const std::string& Category, std::vector<std::pair<std::string, float>> Specials, std::function<void(float)> Callback, bool Exclude) {
    auto E = std::make_shared<SliderElement>();
    E->Name = Name;
    E->Min = Min;
    E->Max = Max;
    E->Step = Step;
    E->Prefix = Prefix;
    E->Flag = Flag;
    E->Category = Category;
    E->Specials = std::move(Specials);
    E->Callback = std::move(Callback);
    E->Exclude = Exclude;
    E->Set(Default, false);
    E->DefaultValue = E->Value;
    Lib.RegisterElement(E);
    List.push_back(E);
    return E;
}

std::shared_ptr<DropdownElement> Library::CreateDropdown(Library& Lib, std::vector<std::shared_ptr<ElementBase>>& List, const std::string& Name, std::vector<std::string> Options, bool MultiChoice, const std::string& DefaultSingle, std::vector<std::string> DefaultMulti, const std::string& Flag, const std::string& Category, int MinSelection, float MaxPopupHeight, std::function<void(const std::string&, const std::vector<std::string>&)> Callback, bool Exclude) {
    auto E = std::make_shared<DropdownElement>();
    E->Name = Name;
    E->Options = std::move(Options);
    E->MultiChoice = MultiChoice;
    E->MinSelection = MinSelection;
    E->MaxPopupHeight = MaxPopupHeight;
    E->Flag = Flag;
    E->Category = Category;
    E->Callback = std::move(Callback);
    E->Exclude = Exclude;
    if (MultiChoice) {
        E->SetMulti(DefaultMulti, false);
        E->DefaultMulti = E->SelectedMulti;
    }
    else {
        E->SetSingle(DefaultSingle, false);
        E->DefaultSingle = E->SelectedSingle;
    }
    Lib.RegisterElement(E);
    List.push_back(E);
    return E;
}

std::shared_ptr<TextBoxElement> Library::CreateTextBox(Library& Lib, std::vector<std::shared_ptr<ElementBase>>& List, const std::string& Name, const std::string& Default, const std::string& Placeholder, const std::string& Flag, const std::string& Category, bool ClearOnSubmit, bool RequireSubmit, const std::string& ResetText, std::function<void(const std::string&, bool)> Callback, bool Exclude) {
    auto E = std::make_shared<TextBoxElement>();
    E->Name = Name;
    E->Placeholder = Placeholder;
    E->Flag = Flag;
    E->Category = Category;
    E->ClearOnSubmit = ClearOnSubmit;
    E->RequireSubmit = RequireSubmit;
    E->ResetText = ResetText;
    E->Callback = std::move(Callback);
    E->Exclude = Exclude;
    E->DefaultValue = Default;
    E->Set(Default, false);
    Lib.RegisterElement(E);
    List.push_back(E);
    return E;
}

std::shared_ptr<CodeBoxElement> Library::CreateCodeBox(Library& Lib, std::vector<std::shared_ptr<ElementBase>>& List, float Height, const std::string& DefaultText, const std::string& Flag) {
    auto E = std::make_shared<CodeBoxElement>();
    E->BoxHeight = Height;
    E->DefaultText = DefaultText;
    E->Buffer = DefaultText;
    E->Flag = Flag;
    E->Exclude = true;
    Lib.RegisterElement(E);
    List.push_back(E);
    return E;
}

std::shared_ptr<ButtonElement> Library::CreateButton(Library& Lib, std::vector<std::shared_ptr<ElementBase>>& List, const std::string& Name, std::function<void()> Callback, bool Confirm, const std::string& CallbackText) {
    auto E = std::make_shared<ButtonElement>();
    E->Name = Name;
    E->Confirm = Confirm;
    E->CallbackText = CallbackText;
    E->Callback = std::move(Callback);
    E->Exclude = true;
    Lib.RegisterElement(E);
    List.push_back(E);
    return E;
}

std::shared_ptr<LabelElement> Library::CreateLabel(Library& Lib, std::vector<std::shared_ptr<ElementBase>>& List, const std::string& Text, LabelElement::IconKind Icon, LabelStyle Style, const std::string& Flag, bool Exclude) {
    auto E = std::make_shared<LabelElement>();
    E->Text = Text;
    E->Icon = Icon;
    E->Style = Style;
    E->Flag = Flag;
    E->Exclude = Exclude;
    Lib.RegisterElement(E);
    List.push_back(E);
    return E;
}

std::shared_ptr<ListElement> Library::CreateList(Library& Lib, std::vector<std::shared_ptr<ElementBase>>& List, std::vector<std::string> Columns, float Height, bool Clickable, std::function<void(const std::string&)> Callback) {
    auto E = std::make_shared<ListElement>();
    E->Columns = std::move(Columns);
    E->BoxHeight = Height;
    E->Clickable = Clickable;
    E->Callback = std::move(Callback);
    E->Exclude = true;
    Lib.RegisterElement(E);
    List.push_back(E);
    return E;
}
} // namespace UI
