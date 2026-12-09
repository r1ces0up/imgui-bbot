// Source/Core/Drawing/Drawing.cpp

#include "Drawing.h"

#include <algorithm>
#include <cctype>
#include <cstdio>
#include <cstring>
#include <string>
#include <vector>

namespace {
    struct RichSpan {
        std::string Text;
        ImU32 Color;
        bool CustomColor;
    };

    std::vector<RichSpan> ParseRichSpans(const char* Input, ImU32 DefaultColor) {
        std::vector<RichSpan> Spans;
        if (Input == nullptr || Input[0] == '\0')
            return Spans;

        const char* Cursor = Input;
        while (*Cursor != '\0') {
            const char* OpenTag = std::strstr(Cursor, "<font");
            if (OpenTag == nullptr) {
                Spans.push_back({ Cursor, DefaultColor, false });
                break;
            }

            if (OpenTag > Cursor) {
                Spans.push_back({ std::string(Cursor, OpenTag - Cursor), DefaultColor, false });
            }

            const char* TagEnd = std::strchr(OpenTag, '>');
            if (TagEnd == nullptr) {
                Spans.push_back({ OpenTag, DefaultColor, false });
                break;
            }

            ImU32 TagColor = DefaultColor;
            bool HasCustom = false;
            const char* RgbStart = std::strstr(OpenTag, "rgb(");
            if (RgbStart != nullptr && RgbStart < TagEnd) {
                int R = 255, G = 255, B = 255;
                if (std::sscanf(RgbStart, "rgb(%d, %d, %d)", &R, &G, &B) == 3 ||
                    std::sscanf(RgbStart, "rgb(%d,%d,%d)", &R, &G, &B) == 3) {
                    TagColor = IM_COL32(
                        std::clamp(R, 0, 255),
                        std::clamp(G, 0, 255),
                        std::clamp(B, 0, 255),
                        255
                    );
                    HasCustom = true;
                }
            }

            const char* CloseTag = std::strstr(TagEnd + 1, "</font>");
            if (CloseTag == nullptr) {
                Spans.push_back({ TagEnd + 1, TagColor, HasCustom });
                break;
            }

            Spans.push_back({ std::string(TagEnd + 1, CloseTag - (TagEnd + 1)), TagColor, HasCustom });
            Cursor = CloseTag + 7;
        }
        return Spans;
    }

    void AddOutlineRectBorder(ImDrawList* Draw, const ImVec2& Min, const ImVec2& Max, ImU32 Color) {
        const float W = Max.x - Min.x;
        const float H = Max.y - Min.y;
        if (W <= 0.0f || H <= 0.0f) return;

        Draw->AddRectFilled(Min, ImVec2(Max.x, Min.y + 1.0f), Color);
        if (H > 1.0f)
            Draw->AddRectFilled(ImVec2(Min.x, Max.y - 1.0f), Max, Color);
        if (H > 2.0f) {
            Draw->AddRectFilled(ImVec2(Min.x, Min.y + 1.0f), ImVec2(Min.x + 1.0f, Max.y - 1.0f), Color);
            if (W > 1.0f)
                Draw->AddRectFilled(ImVec2(Max.x - 1.0f, Min.y + 1.0f), ImVec2(Max.x, Max.y - 1.0f), Color);
        }
    }
}

ImU32 Drawing::ApplyAlpha(ImU32 Color, float Alpha) {
    const float Clamped = std::clamp(Alpha, 0.0f, 1.0f);
    const ImU32 BaseA = (Color >> IM_COL32_A_SHIFT) & 0xFFu;
    const ImU32 NewA = static_cast<ImU32>(std::round(static_cast<float>(BaseA) * Clamped));
    return (Color & ~IM_COL32_A_MASK) | (NewA << IM_COL32_A_SHIFT);
}

ImU32 Drawing::LerpColor(ImU32 A, ImU32 B, float T) {
    const float K = std::clamp(T, 0.0f, 1.0f);
    const int Ra = static_cast<int>((A >> IM_COL32_R_SHIFT) & 0xFFu);
    const int Ga = static_cast<int>((A >> IM_COL32_G_SHIFT) & 0xFFu);
    const int Ba = static_cast<int>((A >> IM_COL32_B_SHIFT) & 0xFFu);
    const int Aa = static_cast<int>((A >> IM_COL32_A_SHIFT) & 0xFFu);

    const int Rb = static_cast<int>((B >> IM_COL32_R_SHIFT) & 0xFFu);
    const int Gb = static_cast<int>((B >> IM_COL32_G_SHIFT) & 0xFFu);
    const int Bb = static_cast<int>((B >> IM_COL32_B_SHIFT) & 0xFFu);
    const int Ab = static_cast<int>((B >> IM_COL32_A_SHIFT) & 0xFFu);

    return IM_COL32(
        static_cast<int>(std::round(Ra + (Rb - Ra) * K)),
        static_cast<int>(std::round(Ga + (Gb - Ga) * K)),
        static_cast<int>(std::round(Ba + (Bb - Ba) * K)),
        static_cast<int>(std::round(Aa + (Ab - Aa) * K))
    );
}

float Drawing::Approach(float Current, float Target, float Duration, float Dt) {
    if (Duration <= 0.0f) return Target;
    const float Step = Dt / Duration;
    if (Current < Target) return std::min(Current + Step, Target);
    if (Current > Target) return std::max(Current - Step, Target);
    return Target;
}

void Drawing::AddBezelPanel(ImDrawList* Draw, const ImVec2& InMin, const ImVec2& InMax, ImU32 FillColor, ImU32 RingColor, ImU32 BorderColor, float Alpha) {
    if (Alpha <= 0.001f) return;
    const ImVec2 Min = SnapVec(InMin);
    const ImVec2 Max = SnapVec(InMax);
    if (Max.x - Min.x < 4.0f || Max.y - Min.y < 4.0f) return;

    AddOutlineRectBorder(Draw, Min, Max, ApplyAlpha(BorderColor, Alpha));
    AddOutlineRectBorder(Draw, ImVec2(Min.x + 1.0f, Min.y + 1.0f), ImVec2(Max.x - 1.0f, Max.y - 1.0f), ApplyAlpha(RingColor, Alpha));
    Draw->AddRectFilled(ImVec2(Min.x + 2.0f, Min.y + 2.0f), ImVec2(Max.x - 2.0f, Max.y - 2.0f), ApplyAlpha(FillColor, Alpha));
}

void Drawing::AddOutlinedRect(ImDrawList* Draw, const ImVec2& InMin, const ImVec2& InMax, ImU32 FillColor, ImU32 BorderColor, float Alpha) {
    if (Alpha <= 0.001f) return;
    const ImVec2 Min = SnapVec(InMin);
    const ImVec2 Max = SnapVec(InMax);
    if (Max.x - Min.x < 2.0f || Max.y - Min.y < 2.0f) return;

    AddOutlineRectBorder(Draw, Min, Max, ApplyAlpha(BorderColor, Alpha));
    Draw->AddRectFilled(ImVec2(Min.x + 1.0f, Min.y + 1.0f), ImVec2(Max.x - 1.0f, Max.y - 1.0f), ApplyAlpha(FillColor, Alpha));
}

void Drawing::AddVerticalGradient(ImDrawList* Draw, const ImVec2& InMin, const ImVec2& InMax, ImU32 TopColor, ImU32 BottomColor, float Alpha) {
    if (Alpha <= 0.001f) return;
    const ImVec2 Min = SnapVec(InMin);
    const ImVec2 Max = SnapVec(InMax);
    if (Max.x <= Min.x || Max.y <= Min.y) return;

    const ImU32 Top = ApplyAlpha(TopColor, Alpha);
    const ImU32 Bot = ApplyAlpha(BottomColor, Alpha);
    Draw->AddRectFilledMultiColor(Min, Max, Top, Top, Bot, Bot);
}

void Drawing::AddHorizontalAccentBar(ImDrawList* Draw, const ImVec2& InMin, float Width, ImU32 AccentA, ImU32 AccentB, ImU32 OutlineColor, float Alpha) {
    if (Alpha <= 0.001f || Width <= 0.0f) return;
    const ImVec2 Min = SnapVec(InMin);
    const float MaxX = Min.x + std::floor(Width);

    const ImU32 Out = ApplyAlpha(OutlineColor, Alpha);
    const ImU32 AccA = ApplyAlpha(AccentA, Alpha);
    const ImU32 AccB = ApplyAlpha(AccentB, Alpha);

    Draw->AddRectFilled(ImVec2(Min.x, Min.y + 0.0f), ImVec2(MaxX, Min.y + 1.0f), Out);
    Draw->AddRectFilled(ImVec2(Min.x, Min.y + 1.0f), ImVec2(MaxX, Min.y + 2.0f), AccA);
    Draw->AddRectFilled(ImVec2(Min.x, Min.y + 2.0f), ImVec2(MaxX, Min.y + 3.0f), AccB);
    Draw->AddRectFilled(ImVec2(Min.x, Min.y + 3.0f), ImVec2(MaxX, Min.y + 4.0f), Out);
}

void Drawing::AddVerticalAccentCard(ImDrawList* Draw, const ImVec2& InMin, const ImVec2& InMax, ImU32 AccentA, ImU32 AccentB, ImU32 OutlineColor, ImU32 ContrastA, ImU32 ContrastB, float Alpha) {
    if (Alpha <= 0.001f) return;
    const ImVec2 Min = SnapVec(InMin);
    const ImVec2 Max = SnapVec(InMax);
    if (Max.x - Min.x < 8.0f || Max.y - Min.y < 4.0f) return;

    const ImU32 Out = ApplyAlpha(OutlineColor, Alpha);
    const ImU32 AccA = ApplyAlpha(AccentA, Alpha);
    const ImU32 AccB = ApplyAlpha(AccentB, Alpha);

    // Outer 1px border
    AddOutlineRectBorder(Draw, Min, Max, Out);

    // Left 3px vertical accent strip (AccentA | AccentB | Outline) inside [Min+1, Max-1]
    Draw->AddRectFilled(ImVec2(Min.x + 1.0f, Min.y + 1.0f), ImVec2(Min.x + 2.0f, Max.y - 1.0f), AccA);
    Draw->AddRectFilled(ImVec2(Min.x + 2.0f, Min.y + 1.0f), ImVec2(Min.x + 3.0f, Max.y - 1.0f), AccB);
    Draw->AddRectFilled(ImVec2(Min.x + 3.0f, Min.y + 1.0f), ImVec2(Min.x + 4.0f, Max.y - 1.0f), Out);

    // Right body: 1px ContrastA inner ring + ContrastA->ContrastB gradient interior
    const ImVec2 BodyMin(Min.x + 4.0f, Min.y + 1.0f);
    const ImVec2 BodyMax(Max.x - 1.0f, Max.y - 1.0f);
    AddOutlineRectBorder(Draw, BodyMin, BodyMax, ApplyAlpha(ContrastA, Alpha));
    AddVerticalGradient(Draw, ImVec2(BodyMin.x + 1.0f, BodyMin.y + 1.0f), ImVec2(BodyMax.x - 1.0f, BodyMax.y - 1.0f), ContrastA, ContrastB, Alpha);
}

void Drawing::AddOutlineText(ImDrawList* Draw, ImFont* Font, float FontSize, const ImVec2& Position, const char* Text, ImU32 TextColor, bool StrokeEnabled, ImU32 StrokeColor, float Alpha) {
    if (Alpha <= 0.001f || Text == nullptr || Text[0] == '\0' || Font == nullptr) return;
    const ImVec2 Snapped = SnapVec(Position);

    if (StrokeEnabled) {
        static const ImVec2 Offsets[8] = {
            { -1.0f, -1.0f }, { 0.0f, -1.0f }, { 1.0f, -1.0f },
            { -1.0f,  0.0f },                  { 1.0f,  0.0f },
            { -1.0f,  1.0f }, { 0.0f,  1.0f }, { 1.0f,  1.0f }
        };
        const ImU32 StrokeCol = ApplyAlpha(StrokeColor, Alpha);
        for (const auto& Offset : Offsets) {
            Draw->AddText(Font, FontSize, ImVec2(Snapped.x + Offset.x, Snapped.y + Offset.y), StrokeCol, Text);
        }
    }

    Draw->AddText(Font, FontSize, Snapped, ApplyAlpha(TextColor, Alpha), Text);
}

void Drawing::AddTextCenteredY(ImDrawList* Draw, ImFont* Font, float FontSize, float X, float CenterY, const char* Text, ImU32 TextColor, bool StrokeEnabled, ImU32 StrokeColor, float Alpha) {
    if (Font == nullptr || Text == nullptr || Text[0] == '\0') return;
    const ImVec2 Size = Font->CalcTextSizeA(FontSize, FLT_MAX, 0.0f, Text);
    const float Y = std::floor(CenterY - Size.y * 0.5f);
    AddOutlineText(Draw, Font, FontSize, ImVec2(std::floor(X), Y), Text, TextColor, StrokeEnabled, StrokeColor, Alpha);
}

void Drawing::AddTextCentered(ImDrawList* Draw, ImFont* Font, float FontSize, const ImVec2& RectMin, const ImVec2& RectMax, const char* Text, ImU32 TextColor, bool StrokeEnabled, ImU32 StrokeColor, float Alpha) {
    if (Font == nullptr || Text == nullptr || Text[0] == '\0') return;
    const ImVec2 Size = Font->CalcTextSizeA(FontSize, FLT_MAX, 0.0f, Text);
    const float X = std::floor((RectMin.x + RectMax.x - Size.x) * 0.5f);
    const float Y = std::floor((RectMin.y + RectMax.y - Size.y) * 0.5f);
    AddOutlineText(Draw, Font, FontSize, ImVec2(X, Y), Text, TextColor, StrokeEnabled, StrokeColor, Alpha);
}

ImVec2 Drawing::CalcRichTextSize(ImFont* Font, float FontSize, const char* Text) {
    if (Font == nullptr || Text == nullptr || Text[0] == '\0') return ImVec2(0.0f, 0.0f);
    const auto Spans = ParseRichSpans(Text, IM_COL32_WHITE);
    std::string Plain;
    for (const auto& Span : Spans) Plain += Span.Text;
    return Font->CalcTextSizeA(FontSize, FLT_MAX, 0.0f, Plain.c_str());
}

void Drawing::AddRichText(ImDrawList* Draw, ImFont* Font, float FontSize, const ImVec2& RectMin, const ImVec2& RectMax, const char* Text, ImU32 DefaultColor, bool StrokeEnabled, ImU32 StrokeColor, float Alpha, bool CenterInRect) {
    if (Alpha <= 0.001f || Font == nullptr || Text == nullptr || Text[0] == '\0') return;
    const auto Spans = ParseRichSpans(Text, DefaultColor);
    if (Spans.empty()) return;

    float TotalWidth = 0.0f;
    float Height = FontSize;
    for (const auto& Span : Spans) {
        if (!Span.Text.empty()) {
            const ImVec2 Sz = Font->CalcTextSizeA(FontSize, FLT_MAX, 0.0f, Span.Text.c_str());
            TotalWidth += Sz.x;
            Height = std::max(Height, Sz.y);
        }
    }

    float CursorX = CenterInRect ? std::floor((RectMin.x + RectMax.x - TotalWidth) * 0.5f) : std::floor(RectMin.x);
    const float PosY = CenterInRect ? std::floor((RectMin.y + RectMax.y - Height) * 0.5f) : std::floor(RectMin.y);

    for (const auto& Span : Spans) {
        if (Span.Text.empty()) continue;
        const ImVec2 Sz = Font->CalcTextSizeA(FontSize, FLT_MAX, 0.0f, Span.Text.c_str());
        const ImU32 Col = Span.CustomColor ? Span.Color : DefaultColor;
        AddOutlineText(Draw, Font, FontSize, ImVec2(CursorX, PosY), Span.Text.c_str(), Col, StrokeEnabled, StrokeColor, Alpha);
        CursorX += Sz.x;
    }
}

void Drawing::AddTexture(ImDrawList* Draw, ImTextureID TexId, const ImVec2& Min, const ImVec2& Max, ImU32 TintColor, bool Rotated180, float Alpha) {
    if (Alpha <= 0.001f || TexId == ImTextureID_Invalid) return;
    const ImVec2 Uv0 = Rotated180 ? ImVec2(1.0f, 1.0f) : ImVec2(0.0f, 0.0f);
    const ImVec2 Uv1 = Rotated180 ? ImVec2(0.0f, 0.0f) : ImVec2(1.0f, 1.0f);
    Draw->AddImage(ImTextureRef(TexId), SnapVec(Min), SnapVec(Max), Uv0, Uv1, ApplyAlpha(TintColor, Alpha));
}

Drawing::ScopedClip::ScopedClip(ImDrawList* InDraw, const ImVec2& Min, const ImVec2& Max)
    : Draw(InDraw) {
    const ImVec2 CMin = SnapVec(Min);
    const ImVec2 CMax(std::max(CMin.x + 1.0f, std::floor(Max.x)), std::max(CMin.y + 1.0f, std::floor(Max.y)));

    if (ImGui::GetWindowDrawList() == Draw) {
        ImGui::PushClipRect(CMin, CMax, true);
        PushedWindowClip = true;
    }
    else {
        ImGui::PushClipRect(CMin, CMax, true);
        PushedWindowClip = true;
        if (Draw != nullptr) {
            Draw->PushClipRect(CMin, CMax, true);
            PushedDrawClip = true;
        }
    }
}

Drawing::ScopedClip::~ScopedClip() {
    if (PushedDrawClip && Draw != nullptr) {
        Draw->PopClipRect();
    }
    if (PushedWindowClip) {
        ImGui::PopClipRect();
    }
}
