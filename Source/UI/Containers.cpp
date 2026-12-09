// Source/UI/Containers.cpp

#include "Library.h"

#include "../Core/Drawing/Drawing.h"
#include "../Core/Font/Font.h"

#include <algorithm>
#include <cmath>
#include <cstdio>

namespace UI {
namespace {
    constexpr float kHoverDuration = 0.15f;
    constexpr float kItemPadding = 4.0f;
    std::uint64_t NextFallbackId = 100000;

    void RenderElementList(
        const RenderContext& Ctx,
        std::vector<std::shared_ptr<ElementBase>>& Elements,
        const ImVec2& ViewMin,
        const ImVec2& ViewMax,
        float& ScrollY,
        float& OutContentHeight,
        bool StickBottom,
        bool DrawScrollbar,
        std::uint64_t ContainerId
    ) {
        const float ViewH = std::max(0.0f, ViewMax.y - ViewMin.y);
        const float FullW = std::max(0.0f, ViewMax.x - ViewMin.x);

        // First measure total height (using estimated width, re-adjusting if scrollbar appears)
        auto ComputeHeight = [&](float W) {
            float Total = 0.0f;
            for (const auto& Elem : Elements) {
                if (!Elem || !Elem->Visible) continue;
                Total += Elem->MeasureHeight(W) + kItemPadding;
            }
            if (Total > 0.0f) Total -= kItemPadding;
            return Total;
        };

        float ContentH = ComputeHeight(FullW);
        bool NeedsScroll = (ContentH > ViewH + 0.5f);
        const float ContentW = NeedsScroll ? std::max(0.0f, FullW - 4.0f) : FullW;
        if (NeedsScroll) {
            ContentH = ComputeHeight(ContentW);
            NeedsScroll = (ContentH > ViewH + 0.5f);
        }
        OutContentHeight = ContentH;

        const float MaxScroll = std::max(0.0f, ContentH - ViewH);
        if (StickBottom && NeedsScroll) {
            ScrollY = MaxScroll;
        }
        ScrollY = std::clamp(ScrollY, 0.0f, MaxScroll);

        // Draw clipped children (both DrawList and ImGui hit-test clipped!)
        {
            const ImVec2 ChildClipMax(ViewMin.x + ContentW, ViewMax.y);
            Drawing::ScopedClip Clip(Ctx.Draw, ViewMin, ChildClipMax);

            RenderContext ChildCtx = Ctx;
            ChildCtx.ParentScrolls = NeedsScroll;
            ChildCtx.ClipMin = ImVec2(std::max(Ctx.ClipMin.x, ViewMin.x), std::max(Ctx.ClipMin.y, ViewMin.y));
            ChildCtx.ClipMax = ImVec2(std::min(Ctx.ClipMax.x, ChildClipMax.x), std::min(Ctx.ClipMax.y, ChildClipMax.y));

            float Y = ViewMin.y - ScrollY;
            for (const auto& Elem : Elements) {
                if (!Elem || !Elem->Visible) continue;
                const float H = Elem->MeasureHeight(ContentW);
                if (Y + H >= ViewMin.y - 2.0f && Y <= ViewMax.y + 2.0f) {
                    Elem->Render(ChildCtx, ImVec2(ViewMin.x, Y), ContentW);
                }
                Y += H + kItemPadding;
            }
        }

        // Scrollbar gutter + thumb (rendered in the reserved 4px right strip)
        if (NeedsScroll && DrawScrollbar && ViewH > 4.0f) {
            const ThemeData& Theme = Theme::Current;
            const ImVec2 GutterMin(ViewMax.x - 4.0f, ViewMin.y - 1.0f);
            const ImVec2 GutterMax(ViewMax.x, ViewMax.y + 1.0f);
            Ctx.Draw->AddRectFilled(GutterMin, GutterMax, Drawing::ApplyAlpha(Theme.Outline, Ctx.Alpha));

            const float Ratio = std::clamp(ViewH / ContentH, 0.08f, 1.0f);
            const float ThumbH = std::max(10.0f, std::floor(ViewH * Ratio));
            const float ScrollFrac = (MaxScroll > 0.0f) ? (ScrollY / MaxScroll) : 0.0f;
            const float ThumbY = std::floor(ViewMin.y + (ViewH - ThumbH) * ScrollFrac);

            Ctx.Draw->AddRectFilled(
                ImVec2(ViewMax.x - 3.0f, ThumbY),
                ImVec2(ViewMax.x - 1.0f, ThumbY + ThumbH),
                Drawing::ApplyAlpha(Theme.AccentA, Ctx.Alpha)
            );
        }

        // Innermost-wins scroll wheel arbitration (rendered in reverse order? Children render inside above,
        // so if any child expandable consumed the wheel this frame, WheelConsumed is already true!)
        if (NeedsScroll && !Ctx.Lib->WheelConsumed) {
            const float Wheel = ImGui::GetIO().MouseWheel;
            if (Wheel != 0.0f && Ctx.IsRectHovered(ViewMin, ViewMax)) {
                ScrollY = std::clamp(ScrollY - Wheel * 22.0f, 0.0f, MaxScroll);
                Ctx.Lib->WheelConsumed = true;
                if (Ctx.Lib->Popup.Kind != PopupKind::None) {
                    Ctx.Lib->ClosePopups();
                }
            }
        }
        (void)ContainerId;
    }
}

std::shared_ptr<BarElement> TabObject::AddBar(Side InSide, BarButtonsSide ButtonsSide, bool HasTextBox, const std::string& Placeholder, float Offset) {
    auto Bar = std::make_shared<BarElement>();
    Bar->Id = OwnerLib ? OwnerLib->AllocId() : NextFallbackId++;
    Bar->ColumnSide = InSide;
    Bar->ButtonsSide = ButtonsSide;
    Bar->HasTextBox = HasTextBox;
    Bar->Placeholder = Placeholder;
    Bar->Offset = Offset;
    Entries.push_back({ true, Bar, nullptr });
    return Bar;
}

std::shared_ptr<ContainerBase> TabObject::AddSection(const std::string& Name, Side InSide, bool Fill, float Size, float Offset) {
    auto Sec = std::make_shared<ContainerBase>();
    Sec->Id = OwnerLib ? OwnerLib->AllocId() : NextFallbackId++;
    Sec->ContainerKind = ContainerBase::Kind::Section;
    Sec->Name = Name;
    Sec->ColumnSide = InSide;
    Sec->Fill = Fill;
    Sec->Height = Size;
    Sec->Offset = Offset;
    Sec->SubTabs.push_back({ Name, 0.0f, 0.0f, 0.0f, {} });
    Entries.push_back({ false, nullptr, Sec });
    return Sec;
}

std::shared_ptr<ContainerBase> TabObject::AddMultiSection(const std::string& Name, Side InSide, bool Fill, float Size, std::vector<std::string> SubTabNames, int OpenIndex, float Offset) {
    auto Sec = std::make_shared<ContainerBase>();
    Sec->Id = OwnerLib ? OwnerLib->AllocId() : NextFallbackId++;
    Sec->ContainerKind = ContainerBase::Kind::MultiSection;
    Sec->Name = Name;
    Sec->ColumnSide = InSide;
    Sec->Fill = Fill;
    Sec->Height = Size;
    Sec->Offset = Offset;
    if (SubTabNames.empty()) SubTabNames.push_back("Main");
    for (const auto& SubName : SubTabNames) {
        Sec->SubTabs.push_back({ SubName, 0.0f, 0.0f, 0.0f, {} });
    }
    Sec->ActiveSubTab = std::clamp(OpenIndex, 0, static_cast<int>(Sec->SubTabs.size()) - 1);
    Entries.push_back({ false, nullptr, Sec });
    return Sec;
}

std::shared_ptr<ContainerBase> TabObject::AddContentBox(Side InSide, bool Fill, float Size, float Offset, bool ScrollDown) {
    auto Sec = std::make_shared<ContainerBase>();
    Sec->Id = OwnerLib ? OwnerLib->AllocId() : NextFallbackId++;
    Sec->ContainerKind = ContainerBase::Kind::ContentBox;
    Sec->ColumnSide = InSide;
    Sec->Fill = Fill;
    Sec->Height = Size;
    Sec->Offset = Offset;
    Sec->ScrollDown = ScrollDown;
    Sec->ScrollStickBottom = ScrollDown;
    Sec->SubTabs.push_back({ "Content", 0.0f, 0.0f, 0.0f, {} });
    Entries.push_back({ false, nullptr, Sec });
    return Sec;
}

void ContainerBase::Render(const RenderContext& Ctx, const ImVec2& InMin, float Width, float ResolvedHeight) {
    if (SubTabs.empty() || Width <= 6.0f || ResolvedHeight <= 6.0f) return;

    const ImVec2 Min = Drawing::SnapVec(InMin);
    const ImVec2 Max(Min.x + std::floor(Width), Min.y + std::floor(ResolvedHeight));
    const ThemeData& Theme = Theme::Current;
    ImFont* MenuFont = Font::GetMenuFont();

    if (ContainerKind == Kind::Section) {
        Drawing::AddBezelPanel(Ctx.Draw, Min, Max, Theme.ContrastB, Theme.ContrastA, Theme.Outline, Ctx.Alpha);
        Drawing::AddHorizontalAccentBar(Ctx.Draw, Min, Max.x - Min.x, Theme.AccentA, Theme.AccentB, Theme.Outline, Ctx.Alpha);

        // 30px header gradient (ContrastA -> ContrastB) inside bezel below accent bar
        Drawing::AddVerticalGradient(
            Ctx.Draw,
            ImVec2(Min.x + 2.0f, Min.y + 4.0f),
            ImVec2(Max.x - 2.0f, std::min(Max.y - 2.0f, Min.y + 34.0f)),
            Theme.ContrastA, Theme.ContrastB, Ctx.Alpha
        );

        Drawing::AddTextCenteredY(
            Ctx.Draw, MenuFont, Font::Tahoma.Size,
            Min.x + 4.0f, Min.y + 11.0f,
            Name.c_str(), Theme.TextA,
            Theme.TextStrokeEnabled, Theme.TextStrokeColor, Ctx.Alpha
        );

        RenderContext SecCtx = Ctx;
        SecCtx.IsSection = true;
        auto& Tab = SubTabs[0];
        const ImVec2 ViewMin(Min.x + 2.0f, Min.y + 18.0f);
        const ImVec2 ViewMax(Max.x - 2.0f, Max.y - 2.0f);
        RenderElementList(SecCtx, Tab.Elements, ViewMin, ViewMax, Tab.ScrollY, Tab.ContentHeight, false, true, Id);
    }
    else if (ContainerKind == Kind::MultiSection) {
        Drawing::AddBezelPanel(Ctx.Draw, Min, Max, Theme.ContrastB, Theme.ContrastA, Theme.Outline, Ctx.Alpha);

        // 22px sub-tab header bar
        const ImVec2 HeaderMin(Min.x, Min.y);
        const ImVec2 HeaderMax(Max.x, Min.y + 22.0f);
        Drawing::AddHorizontalAccentBar(Ctx.Draw, HeaderMin, HeaderMax.x - HeaderMin.x, Theme.AccentA, Theme.AccentB, Theme.Outline, Ctx.Alpha);

        // Sub-tab background gradient (ContrastC -> ContrastD) + bottom 1px Outline
        Drawing::AddVerticalGradient(
            Ctx.Draw,
            ImVec2(Min.x + 1.0f, Min.y + 4.0f),
            ImVec2(Max.x - 1.0f, HeaderMax.y - 1.0f),
            Theme.ContrastC, Theme.ContrastD, Ctx.Alpha
        );
        Ctx.Draw->AddRectFilled(
            ImVec2(Min.x + 1.0f, HeaderMax.y - 1.0f),
            ImVec2(Max.x - 1.0f, HeaderMax.y),
            Drawing::ApplyAlpha(Theme.Outline, Ctx.Alpha)
        );

        // 28px transition gradient (ContrastA -> ContrastB) inside the MultiSection below sub-tab bar
        Drawing::AddVerticalGradient(
            Ctx.Draw,
            ImVec2(Min.x + 2.0f, HeaderMax.y),
            ImVec2(Max.x - 2.0f, std::min(Max.y - 2.0f, HeaderMax.y + 28.0f)),
            Theme.ContrastA, Theme.ContrastB, Ctx.Alpha
        );

        float TabX = Min.x + 1.0f;
        for (int i = 0; i < static_cast<int>(SubTabs.size()); ++i) {
            auto& Sub = SubTabs[static_cast<std::size_t>(i)];
            const ImVec2 TextSz = MenuFont->CalcTextSizeA(Font::Tahoma.Size, FLT_MAX, 0.0f, Sub.Name.c_str());
            const float TabW = std::floor(TextSz.x + 16.0f);
            const ImVec2 TMin(TabX, Min.y + 4.0f);
            const ImVec2 TMax(std::min(Max.x - 1.0f, TabX + TabW), HeaderMax.y - 1.0f);
            if (TMax.x - TMin.x <= 2.0f) break;

            const bool IsActive = (i == ActiveSubTab);
            char SubBtnId[64];
            std::snprintf(SubBtnId, sizeof(SubBtnId), "##MultiSub_%llu_%d", static_cast<unsigned long long>(Id), i);
            bool Hovered = false;
            if (Ctx.HitButton(SubBtnId, TMin, TMax, &Hovered) && ActiveSubTab != i) {
                ActiveSubTab = i;
                Ctx.Lib->ClosePopups();
            }

            Sub.HoverAnim = Drawing::Approach(Sub.HoverAnim, (IsActive || Hovered) ? 1.0f : 0.0f, kHoverDuration, Ctx.Dt);
            const ImU32 BgCol = Drawing::LerpColor(Theme.ContrastB, Theme.ContrastA, Sub.HoverAnim);
            const ImU32 TxtCol = Drawing::LerpColor(Theme.TextB, Theme.TextA, Sub.HoverAnim);

            Ctx.Draw->AddRectFilled(
                ImVec2(TMax.x - 1.0f, TMin.y),
                ImVec2(TMax.x, TMax.y + (IsActive ? 1.0f : 0.0f)),
                Drawing::ApplyAlpha(Theme.Outline, Ctx.Alpha)
            );
            Ctx.Draw->AddRectFilled(
                TMin,
                ImVec2(TMax.x - 1.0f, TMax.y + (IsActive ? 1.0f : 0.0f)),
                Drawing::ApplyAlpha(BgCol, Ctx.Alpha)
            );

            Drawing::AddTextCentered(
                Ctx.Draw, MenuFont, Font::Tahoma.Size,
                TMin, ImVec2(TMax.x - 1.0f, TMax.y),
                Sub.Name.c_str(), TxtCol,
                Theme.TextStrokeEnabled, Theme.TextStrokeColor, Ctx.Alpha
            );

            TabX += TabW;
        }

        RenderContext SubCtx = Ctx;
        SubCtx.IsSection = false;
        auto& ActiveSub = SubTabs[static_cast<std::size_t>(std::clamp(ActiveSubTab, 0, static_cast<int>(SubTabs.size()) - 1))];
        const ImVec2 ViewMin(Min.x + 2.0f, HeaderMax.y + 4.0f);
        const ImVec2 ViewMax(Max.x - 2.0f, Max.y - 2.0f);
        RenderElementList(SubCtx, ActiveSub.Elements, ViewMin, ViewMax, ActiveSub.ScrollY, ActiveSub.ContentHeight, false, true, Id);
    }
    else {
        // ContentBox (no header, no top accent bar)
        Drawing::AddBezelPanel(Ctx.Draw, Min, Max, Theme.ContrastB, Theme.ContrastA, Theme.Outline, Ctx.Alpha);

        RenderContext BoxCtx = Ctx;
        BoxCtx.IsSection = true;
        auto& Tab = SubTabs[0];

        const float OldMaxScroll = std::max(0.0f, Tab.ContentHeight - ((Max.y - 2.0f) - (Min.y + 4.0f)));
        const bool WasAtBottom = (Tab.ScrollY >= OldMaxScroll - 20.0f);

        const ImVec2 ViewMin(Min.x + 2.0f, Min.y + 4.0f);
        const ImVec2 ViewMax(Max.x - 2.0f, Max.y - 2.0f);
        RenderElementList(BoxCtx, Tab.Elements, ViewMin, ViewMax, Tab.ScrollY, Tab.ContentHeight, ScrollDown && WasAtBottom, true, Id);
    }
}

void BarElement::Render(const RenderContext& Ctx, const ImVec2& AreaMin, float AreaWidth) {
    const ThemeData& Theme = Theme::Current;
    ImFont* MenuFont = Font::GetMenuFont();
    const ImVec2 Min(std::floor(AreaMin.x), std::floor(AreaMin.y + Offset));
    const ImVec2 Max(Min.x + std::floor(AreaWidth), Min.y + 20.0f);

    if (ButtonsSide == BarButtonsSide::Center) {
        // Full-width button bar (Theme window)
        Drawing::AddBezelPanel(Ctx.Draw, Min, Max, Theme.ContrastB, Theme.ContrastA, Theme.Outline, Ctx.Alpha);
        Drawing::AddVerticalGradient(
            Ctx.Draw,
            ImVec2(Min.x + 2.0f, Min.y + 2.0f),
            ImVec2(Max.x - 2.0f, Max.y - 2.0f),
            Theme.ContrastA, Theme.ContrastB, Ctx.Alpha
        );

        float BtnX = Min.x + 2.0f;
        for (int i = 0; i < static_cast<int>(Buttons.size()); ++i) {
            auto& Btn = Buttons[static_cast<std::size_t>(i)];
            const ImVec2 TxtSz = MenuFont->CalcTextSizeA(Font::Tahoma.Size, FLT_MAX, 0.0f, Btn.Text.c_str());
            const float BtnW = std::floor(TxtSz.x + 8.0f);
            const ImVec2 BMin(BtnX, Min.y + 2.0f);
            const ImVec2 BMax(std::min(Max.x - 2.0f, BtnX + BtnW), Max.y - 2.0f);
            if (BMax.x - BMin.x <= 2.0f) break;

            Btn.LastMin = BMin;
            Btn.LastMax = BMax;
            if (Btn.FlashTimer > 0.0f) Btn.FlashTimer = std::max(0.0f, Btn.FlashTimer - Ctx.Dt);

            char BtnId[64];
            std::snprintf(BtnId, sizeof(BtnId), "##BarBtn_%llu_%d", static_cast<unsigned long long>(Id), i);
            const bool Clicked = Ctx.HitButton(BtnId, BMin, BMax);
            if (Clicked) {
                if (Btn.IsDropdown) {
                    if (Ctx.Lib->ClosedPopupOwnerThisFrame != Btn.Id) {
                        Ctx.Lib->OpenBarDropdown(&Btn, ImVec2(BMin.x, BMax.y + 2.0f));
                    }
                }
                else {
                    Btn.FlashTimer = 0.20f;
                    if (Btn.OnClick) Btn.OnClick();
                }
            }

            const ImU32 Fill = (Btn.FlashTimer > 0.0f) ? Theme.ContrastB : Theme.ContrastA;
            Drawing::AddOutlinedRect(Ctx.Draw, BMin, BMax, Fill, Theme.Outline, Ctx.Alpha);
            Drawing::AddTextCentered(
                Ctx.Draw, MenuFont, Font::Tahoma.Size,
                BMin, BMax, Btn.Text.c_str(), Theme.TextA,
                Theme.TextStrokeEnabled, Theme.TextStrokeColor, Ctx.Alpha
            );

            BtnX += BtnW + 2.0f;
        }
        return;
    }

    // TextBox + optional Left/Right Buttons bar (Environment -> Players search bar)
    Drawing::AddBezelPanel(Ctx.Draw, Min, Max, Theme.ContrastB, Theme.ContrastA, Theme.Outline, Ctx.Alpha);

    if (HasTextBox) {
        const ImVec2 BoxMin(Min.x + 2.0f, Min.y + 2.0f);
        const ImVec2 BoxMax(Max.x - 2.0f, Max.y - 2.0f);
        Drawing::ScopedClip Clip(Ctx.Draw, BoxMin, BoxMax);

        ImGui::SetCursorScreenPos(ImVec2(BoxMin.x + 2.0f, BoxMin.y + 2.0f));
        ImGui::SetNextItemWidth(std::max(10.0f, BoxMax.x - BoxMin.x - 4.0f));
        ImGui::PushFont(MenuFont);
        ImGui::PushStyleColor(ImGuiCol_FrameBg, IM_COL32(0, 0, 0, 0));
        ImGui::PushStyleColor(ImGuiCol_Text, Drawing::ApplyAlpha(WasFocused ? Theme.AccentA : Theme.TextA, Ctx.Alpha));
        ImGui::PushStyleColor(ImGuiCol_TextDisabled, Drawing::ApplyAlpha(Theme.TextB, Ctx.Alpha));
        ImGui::PushStyleVar(ImGuiStyleVar_FramePadding, ImVec2(0.0f, 0.0f));

        char InputId[64];
        std::snprintf(InputId, sizeof(InputId), "##BarInput_%llu", static_cast<unsigned long long>(Id));
        const bool Changed = ImGui::InputTextWithHint(InputId, Placeholder.c_str(), Buffer, sizeof(Buffer));
        WasFocused = ImGui::IsItemActive();

        ImGui::PopStyleVar();
        ImGui::PopStyleColor(3);
        ImGui::PopFont();

        if (Changed) {
            TextValue = Buffer;
            if (OnTextChanged) OnTextChanged(TextValue);
        }
    }
}
} // namespace UI
