// Source/Core/Drawing/Drawing.h

#pragma once

#include "imgui.h"

#include <cmath>

namespace Drawing {
    inline float Snap(float Value) {
        return std::floor(Value);
    }

    inline ImVec2 SnapVec(const ImVec2& Vec) {
        return ImVec2(std::floor(Vec.x), std::floor(Vec.y));
    }

    ImU32 ApplyAlpha(ImU32 Color, float Alpha);
    ImU32 LerpColor(ImU32 A, ImU32 B, float T);
    float Approach(float Current, float Target, float Duration, float Dt);

    /// Draws an outer 1px Border, inner 1px Ring, and interior Fill [Min+2, Max-2] without overdraw.
    void AddBezelPanel(ImDrawList* Draw, const ImVec2& Min, const ImVec2& Max, ImU32 FillColor, ImU32 RingColor, ImU32 BorderColor, float Alpha = 1.0f);

    /// Draws a 1px Border perimeter and interior Fill [Min+1, Max-1] without overdraw.
    void AddOutlinedRect(ImDrawList* Draw, const ImVec2& Min, const ImVec2& Max, ImU32 FillColor, ImU32 BorderColor, float Alpha = 1.0f);

    /// Draws a vertical linear gradient from TopColor to BottomColor.
    void AddVerticalGradient(ImDrawList* Draw, const ImVec2& Min, const ImVec2& Max, ImU32 TopColor, ImU32 BottomColor, float Alpha = 1.0f);

    /// Draws the 4px horizontal accent bar strictly inside [Min.y, Min.y + 4] (Outline, AccentA, AccentB, Outline).
    void AddHorizontalAccentBar(ImDrawList* Draw, const ImVec2& Min, float Width, ImU32 AccentA, ImU32 AccentB, ImU32 OutlineColor, float Alpha = 1.0f);

    /// Draws a Luau Library:Card with 1px Outline, 3px left vertical accent (AccentA, AccentB, Outline), and ContrastA->ContrastB body.
    void AddVerticalAccentCard(ImDrawList* Draw, const ImVec2& Min, const ImVec2& Max, ImU32 AccentA, ImU32 AccentB, ImU32 OutlineColor, ImU32 ContrastA, ImU32 ContrastB, float Alpha = 1.0f);

    /// Draws crisp text with optional 8-neighbor 1px outline stroke.
    void AddOutlineText(ImDrawList* Draw, ImFont* Font, float FontSize, const ImVec2& Position, const char* Text, ImU32 TextColor, bool StrokeEnabled, ImU32 StrokeColor, float Alpha = 1.0f);

    /// Draws text vertically centered at CenterY starting at X.
    void AddTextCenteredY(ImDrawList* Draw, ImFont* Font, float FontSize, float X, float CenterY, const char* Text, ImU32 TextColor, bool StrokeEnabled, ImU32 StrokeColor, float Alpha = 1.0f);

    /// Draws text centered both horizontally and vertically inside [RectMin, RectMax].
    void AddTextCentered(ImDrawList* Draw, ImFont* Font, float FontSize, const ImVec2& RectMin, const ImVec2& RectMax, const char* Text, ImU32 TextColor, bool StrokeEnabled, ImU32 StrokeColor, float Alpha = 1.0f);

    /// Draws text supporting <font color="rgb(r, g, b)">...</font> spans, optionally centered in Rect.
    void AddRichText(ImDrawList* Draw, ImFont* Font, float FontSize, const ImVec2& RectMin, const ImVec2& RectMax, const char* Text, ImU32 DefaultColor, bool StrokeEnabled, ImU32 StrokeColor, float Alpha = 1.0f, bool CenterInRect = false);

    /// Measures visible text size stripping <font ...> tags.
    ImVec2 CalcRichTextSize(ImFont* Font, float FontSize, const char* Text);

    /// Draws a texture quad, optionally rotated 180 degrees.
    void AddTexture(ImDrawList* Draw, ImTextureID TexId, const ImVec2& Min, const ImVec2& Max, ImU32 TintColor = IM_COL32(255, 255, 255, 255), bool Rotated180 = false, float Alpha = 1.0f);

    /// RAII clip guard that pushes both ImGui hit-test clip rect and draw list clip rect.
    struct ScopedClip {
        ImDrawList* Draw = nullptr;
        bool PushedWindowClip = false;
        bool PushedDrawClip = false;

        ScopedClip(ImDrawList* InDraw, const ImVec2& Min, const ImVec2& Max);
        ~ScopedClip();

        ScopedClip(const ScopedClip&) = delete;
        ScopedClip& operator=(const ScopedClip&) = delete;
    };
}
