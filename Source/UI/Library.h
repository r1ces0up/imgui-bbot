// Source/UI/Library.h

#pragma once

#include "imgui.h"
#include "Theme.h"
#include "Types.h"

#include <cstdint>
#include <functional>
#include <memory>
#include <string>
#include <vector>

namespace UI {
    class Library;
    class WindowObject;
    class TabObject;
    class ContainerBase;
    class ElementBase;
    class ToggleElement;
    class ExpandableToggleElement;
    class ExpandableLabelElement;
    class SliderElement;
    class DropdownElement;
    class TextBoxElement;
    class CodeBoxElement;
    class ButtonElement;
    class LabelElement;
    class ListElement;
    class BarElement;
    class ColorPickerElement;
    class KeybindElement;

    struct RenderContext {
        Library* Lib = nullptr;
        WindowObject* Window = nullptr;
        ImDrawList* Draw = nullptr;
        float Alpha = 1.0f;
        float Dt = 0.016f;
        bool IsSection = true;
        bool ParentScrolls = false;
        ImVec2 ClipMin{ -1e6f, -1e6f };
        ImVec2 ClipMax{  1e6f,  1e6f };

        bool HitButton(const char* StrId, const ImVec2& Min, const ImVec2& Max, bool* OutHovered = nullptr, bool* OutHeld = nullptr, ImGuiButtonFlags Flags = ImGuiButtonFlags_MouseButtonLeft) const;
        bool IsRectHovered(const ImVec2& Min, const ImVec2& Max) const;
    };

    class ElementBase : public std::enable_shared_from_this<ElementBase> {
    public:
        virtual ~ElementBase() = default;

        Library* OwnerLib = nullptr;
        std::uint64_t Id = 0;
        std::string Flag;
        std::string Category;
        bool Exclude = false;
        bool Visible = true;
        LabelStyle Style = LabelStyle::Normal;

        std::vector<std::shared_ptr<ColorPickerElement>> ColorPickers;
        std::vector<std::shared_ptr<KeybindElement>> Keybinds;

        virtual float MeasureHeight(float Width) const = 0;
        virtual void Render(const RenderContext& Ctx, const ImVec2& Min, float Width) = 0;
        virtual std::string TypeTag() const { return ""; }

        ImU32 ResolveLabelColor(const ThemeData& Theme) const;

        std::shared_ptr<ColorPickerElement> AddColorPicker(
            ImU32 DefaultColor,
            const std::string& FlagName = "",
            const std::string& CategoryName = "",
            ColorSide Side = ColorSide::Right,
            bool HasTransparency = false,
            float DefaultTransparency = 0.0f,
            std::function<void(ImU32, float)> Callback = nullptr,
            bool ExcludeFlag = false
        );

        std::shared_ptr<KeybindElement> AddKeybind(
            const std::string& DisplayName,
            const std::string& FlagName = "",
            const std::string& CategoryName = "",
            ImGuiKey DefaultKey = ImGuiKey_None,
            const std::string& DefaultMode = "Toggle",
            std::vector<std::string> Modes = { "Always On", "Toggle", "Held", "Off Hold" },
            bool ExcludeList = false,
            std::function<void()> OnActivate = nullptr,
            std::function<void(ImGuiKey, bool)> OnChange = nullptr
        );

    protected:
        void RenderInlineAttachments(const RenderContext& Ctx, float RowLeft, float RowRight, float RowTop, float LabelTextEndX, bool HasExpandArrow);
    };

    class ToggleElement : public ElementBase {
    public:
        std::string Name;
        bool Value = false;
        bool DefaultValue = false;
        std::function<void(bool)> Callback;

        void Set(bool NewValue, bool FireCallback = true);
        bool Get() const { return Value; }

        float MeasureHeight(float Width) const override;
        void Render(const RenderContext& Ctx, const ImVec2& Min, float Width) override;
    };

    class ExpandableToggleElement : public ElementBase {
    public:
        std::string Name;
        bool Value = false;
        bool DefaultValue = false;
        bool Opened = false;
        float ExpandedHeight = 140.0f;
        float ScrollY = 0.0f;
        float ContentHeight = 0.0f;
        std::function<void(bool)> Callback;
        std::vector<std::shared_ptr<ElementBase>> Children;

        void Set(bool NewValue, bool FireCallback = true);
        bool Get() const { return Value; }

        float MeasureHeight(float Width) const override;
        void Render(const RenderContext& Ctx, const ImVec2& Min, float Width) override;
    };

    class ExpandableLabelElement : public ElementBase {
    public:
        enum class IconKind { None, Palette, Folder };

        std::string Text;
        IconKind Icon = IconKind::None;
        bool Opened = false;
        float ExpandedHeight = 40.0f;
        float ScrollY = 0.0f;
        float ContentHeight = 0.0f;
        std::vector<std::shared_ptr<ElementBase>> Children;

        float MeasureHeight(float Width) const override;
        void Render(const RenderContext& Ctx, const ImVec2& Min, float Width) override;
    };

    class SliderElement : public ElementBase {
    public:
        std::string Name;
        float Min = 0.0f;
        float Max = 100.0f;
        float Step = 1.0f;
        float Value = 50.0f;
        float DefaultValue = 50.0f;
        std::string Prefix;
        std::vector<std::pair<std::string, float>> Specials;
        std::function<void(float)> Callback;

        bool Dragging = false;
        int HoldButton = 0; // -1 minus, +1 plus, 0 none
        float HoldNextTime = 0.0f;

        void Set(float NewValue, bool FireCallback = true);
        float Get() const { return Value; }
        std::string FormatValue() const;

        float MeasureHeight(float Width) const override;
        void Render(const RenderContext& Ctx, const ImVec2& Min, float Width) override;
    };

    class DropdownElement : public ElementBase {
    public:
        std::string Name;
        std::vector<std::string> Options;
        bool MultiChoice = false;
        int MinSelection = 1;
        float MaxPopupHeight = 0.0f; // 0 = unclamped
        std::string SelectedSingle;
        std::string DefaultSingle;
        std::vector<std::string> SelectedMulti;
        std::vector<std::string> DefaultMulti;
        std::function<void(const std::string&, const std::vector<std::string>&)> Callback;

        void SetOptions(std::vector<std::string> NewOptions);
        void SetSingle(const std::string& Val, bool FireCallback = true);
        void SetMulti(const std::vector<std::string>& Vals, bool FireCallback = true);
        void ToggleOption(const std::string& Option);
        bool IsOptionSelected(const std::string& Option) const;
        std::string DisplayText() const;

        float MeasureHeight(float Width) const override;
        void Render(const RenderContext& Ctx, const ImVec2& Min, float Width) override;
    };

    class TextBoxElement : public ElementBase {
    public:
        std::string Name;
        std::string Placeholder = "_";
        std::string Value;
        std::string DefaultValue;
        std::string ResetText;
        bool ClearOnSubmit = false;
        bool RequireSubmit = false;
        bool WasFocused = false;
        std::string OldValue;
        float FlashTimer = 0.0f;
        std::function<void(const std::string&, bool)> Callback;

        char Buffer[512]{};

        void Set(const std::string& Val, bool FireCallback = true);
        const std::string& Get() const { return Value; }

        float MeasureHeight(float Width) const override;
        void Render(const RenderContext& Ctx, const ImVec2& Min, float Width) override;
    };

    class CodeBoxElement : public ElementBase {
    public:
        float BoxHeight = 334.0f;
        std::string DefaultText = "-- // Welcome to bitchbot.cc";
        std::string Buffer;

        void SetText(const std::string& Text);
        const std::string& GetText() const { return Buffer; }

        float MeasureHeight(float Width) const override;
        void Render(const RenderContext& Ctx, const ImVec2& Min, float Width) override;
    };

    class ButtonElement : public ElementBase {
    public:
        std::string Name = "Button";
        bool Confirm = false;
        std::string CallbackText;
        std::function<void()> Callback;

        bool ConfirmPending = false;
        float ConfirmTimer = 0.0f;
        float FlashTimer = 0.0f;

        void Activate();

        float MeasureHeight(float Width) const override;
        void Render(const RenderContext& Ctx, const ImVec2& Min, float Width) override;
    };

    class LabelElement : public ElementBase {
    public:
        enum class IconKind { None, Palette, Folder };

        std::string Text = "Label";
        IconKind Icon = IconKind::None;

        void SetText(const std::string& NewText) { Text = NewText; }

        float MeasureHeight(float Width) const override;
        void Render(const RenderContext& Ctx, const ImVec2& Min, float Width) override;
    };

    class ListElement : public ElementBase {
    public:
        struct Row {
            std::string Key;
            std::vector<std::string> Cells;
            bool Visible = true;
            float HoverAnim = 0.0f;
        };

        std::vector<std::string> Columns;
        float BoxHeight = 311.0f;
        bool Clickable = true;
        std::vector<Row> Rows;
        std::string SelectedKey;
        float ScrollY = 0.0f;
        std::function<void(const std::string&)> Callback;

        void SetRows(std::vector<Row> NewRows);
        void SelectKey(const std::string& Key, bool FireCallback = true);

        float MeasureHeight(float Width) const override;
        void Render(const RenderContext& Ctx, const ImVec2& Min, float Width) override;
    };

    class ColorPickerElement : public std::enable_shared_from_this<ColorPickerElement> {
    public:
        std::uint64_t Id = 0;
        std::string Flag;
        std::string Category;
        bool Exclude = false;
        ColorSide Side = ColorSide::Right;
        HSVColor Value{};
        HSVColor DefaultValue{};
        std::function<void(ImU32, float)> Callback;

        ImVec2 LastSwatchMin{};
        ImVec2 LastSwatchMax{};

        void SetHSV(const HSVColor& NewVal, bool FireCallback = true);
        void FromRGB(ImU32 Color, bool FireCallback = true, float Trans = -1.0f);
        ImU32 GetU32(bool ApplyTrans = true) const { return Value.ToU32(ApplyTrans); }

        void RenderSwatch(const RenderContext& Ctx, const ImVec2& Min, const ImVec2& Max);
    };

    class KeybindElement : public std::enable_shared_from_this<KeybindElement> {
    public:
        std::uint64_t Id = 0;
        std::string Name = "Keybind";
        std::string Flag;
        std::string Category;
        bool Exclude = false;
        bool ExcludeList = false;

        ImGuiKey Key = ImGuiKey_None;
        ImGuiKey DefaultKey = ImGuiKey_None;
        std::string Mode = "Toggle";
        std::string DefaultMode = "Toggle";
        std::vector<std::string> Modes{ "Always On", "Toggle", "Held", "Off Hold" };
        bool Active = false;
        bool Listening = false;
        bool WaitReleaseBeforeListen = false;

        std::weak_ptr<ElementBase> ParentControl;
        std::function<void()> OnActivate;
        std::function<void(ImGuiKey, bool)> OnChange;

        ImVec2 LastBoxMin{};
        ImVec2 LastBoxMax{};

        void SetKey(ImGuiKey NewKey, bool FireCallback = true);
        void SetMode(const std::string& NewMode, bool FireCallback = true);
        void SetActive(bool NewActive);
        void SyncFromParent(bool ParentEnabled);
        std::string DisplayKey() const;

        void RenderBox(const RenderContext& Ctx, const ImVec2& Min, const ImVec2& Max);
    };

    class BarElement {
    public:
        struct ButtonItem {
            std::uint64_t Id = 0;
            std::string Text;
            bool IsDropdown = false;
            std::vector<std::string> Options;
            float DropdownMaxHeight = 0.0f;
            std::function<void()> OnClick;
            std::function<void(const std::string&)> OnSelect;
            float FlashTimer = 0.0f;
            ImVec2 LastMin{};
            ImVec2 LastMax{};
        };

        std::uint64_t Id = 0;
        Side ColumnSide = Side::Fill;
        BarButtonsSide ButtonsSide = BarButtonsSide::Right;
        float Offset = 0.0f;

        bool HasTextBox = false;
        std::string Placeholder;
        std::string TextValue;
        char Buffer[512]{};
        bool WasFocused = false;
        std::function<void(const std::string&)> OnTextChanged;

        std::vector<ButtonItem> Buttons;

        void Render(const RenderContext& Ctx, const ImVec2& AreaMin, float AreaWidth);
    };

    class ContainerBase {
    public:
        enum class Kind { Section, MultiSection, ContentBox };

        struct SubTab {
            std::string Name;
            float ScrollY = 0.0f;
            float ContentHeight = 0.0f;
            float HoverAnim = 0.0f;
            std::vector<std::shared_ptr<ElementBase>> Elements;
        };

        std::uint64_t Id = 0;
        Kind ContainerKind = Kind::Section;
        std::string Name;
        Side ColumnSide = Side::Left;
        bool Fill = false;
        float Height = 300.0f;
        float Offset = 0.0f;
        bool ScrollDown = false;
        bool ScrollStickBottom = false;

        int ActiveSubTab = 0;
        std::vector<SubTab> SubTabs;

        void Render(const RenderContext& Ctx, const ImVec2& Min, float Width, float ResolvedHeight);

        std::vector<std::shared_ptr<ElementBase>>& ActiveElements(int SubIndex = 0) {
            return SubTabs[static_cast<std::size_t>(SubIndex)].Elements;
        }
    };

    class TabObject {
    public:
        Library* OwnerLib = nullptr;
        std::uint64_t Id = 0;
        std::string Name;
        float HoverAnim = 0.0f;

        struct Entry {
            bool IsBar = false;
            std::shared_ptr<BarElement> Bar;
            std::shared_ptr<ContainerBase> Container;
        };

        std::vector<Entry> Entries;

        std::shared_ptr<BarElement> AddBar(Side InSide = Side::Fill, BarButtonsSide ButtonsSide = BarButtonsSide::Right, bool HasTextBox = false, const std::string& Placeholder = "", float Offset = 0.0f);
        std::shared_ptr<ContainerBase> AddSection(const std::string& Name, Side InSide = Side::Left, bool Fill = false, float Size = 412.0f, float Offset = 0.0f);
        std::shared_ptr<ContainerBase> AddMultiSection(const std::string& Name, Side InSide = Side::Left, bool Fill = false, float Size = 425.0f, std::vector<std::string> SubTabNames = {}, int OpenIndex = 0, float Offset = 0.0f);
        std::shared_ptr<ContainerBase> AddContentBox(Side InSide = Side::Left, bool Fill = false, float Size = 310.0f, float Offset = 0.0f, bool ScrollDown = false);
    };

    class WindowObject {
    public:
        Library* OwnerLib = nullptr;
        std::uint64_t Id = 0;
        std::string Name = "Configurations";
        ImVec2 Size{ 450.0f, 600.0f };
        ImVec2 Pos{ -1.0f, -1.0f };
        bool PosInitialized = false;
        bool HasTabs = false;
        bool Visible = false;
        bool TargetVisible = false;
        bool Disabled = false;
        float Alpha = 0.0f;

        ImGuiKey Key = ImGuiKey_None;
        int ActiveTab = 0;
        std::vector<std::shared_ptr<TabObject>> Tabs;
        std::shared_ptr<TabObject> DirectTab; // When HasTabs == false

        std::function<void(bool)> OnVisibilityChanged;

        void SetVisible(bool NewVisible, bool Immediate = false);
        std::shared_ptr<TabObject> AddTab(const std::string& TabName, bool Opened = false);
        TabObject* RootTab();

        void Render(Library& Lib, float Dt);
    };

    struct NotificationItem {
        std::uint64_t Id = 0;
        std::string Text;
        float Duration = 3.0f;
        float Elapsed = 0.0f;
        float Alpha = 0.0f;
        bool Expiring = false;
    };

    struct DockTarget {
        std::string Label;
        bool SetDisabledOnHide = false;
        std::function<bool()> IsVisible;
        std::function<void(bool)> SetVisible;
        float HoverAnim = 0.0f;
    };

    struct PopupState {
        PopupKind Kind = PopupKind::None;
        std::uint64_t OwnerId = 0;
        ImVec2 AnchorPos{};
        float Width = 0.0f;
        bool JustOpened = false;

        std::weak_ptr<DropdownElement> Dropdown;
        BarElement::ButtonItem* BarButton = nullptr;
        std::weak_ptr<KeybindElement> Keybind;
        std::weak_ptr<ColorPickerElement> ColorPicker;

        bool KeybindModeListOpen = false;
        char RgbBuf[64]{};
        char HexBuf[32]{};
        bool DragValsat = false;
        bool DragHue = false;
        bool DragAlpha = false;

        ImVec2 LastRectMin{};
        ImVec2 LastRectMax{};
    };

    class Library {
    public:
        std::vector<std::shared_ptr<WindowObject>> Windows;
        std::vector<std::shared_ptr<ElementBase>> AllElements;
        std::vector<std::shared_ptr<ColorPickerElement>> AllColorPickers;
        std::vector<std::shared_ptr<KeybindElement>> AllKeybinds;

        // Dock
        bool DockEnabled = true;
        float DockAlpha = 1.0f;
        std::string DockTitle = "bitchbot.cc";
        std::vector<DockTarget> DockTargets;

        // Watermark
        bool WatermarkEnabled = true;
        float WatermarkAlpha = 1.0f;
        std::string WatermarkText = "bitchbot.cc";
        ImVec2 WatermarkPos{ -1.0f, 23.0f };
        bool WatermarkPosInitialized = false;

        // Keybinds list
        bool KeybindsListEnabled = true;
        float KeybindsAlpha = 1.0f;
        ImVec2 KeybindsPos{ 23.0f, -1.0f };
        bool KeybindsPosInitialized = false;

        // Notifications
        ImVec2 NotifyPos{ 23.0f, 82.0f };
        std::vector<NotificationItem> Notifications;

        // Clipboard & popup state
        HSVColor CopiedColor{};
        bool HasCopiedColor = false;
        PopupState Popup{};

        // Per-frame input arbitration
        bool WheelConsumed = false;
        bool AnyKeybindListening = false;
        std::uint64_t ClosedPopupOwnerThisFrame = 0;
        std::uint64_t NextId = 1;

        std::uint64_t AllocId() { return NextId++; }

        std::shared_ptr<WindowObject> AddWindow(const std::string& Name, const ImVec2& Size, bool HasTabs, bool Visible, ImGuiKey Bind = ImGuiKey_None, bool Disabled = false);
        void RegisterElement(const std::shared_ptr<ElementBase>& Elem);
        void RegisterColorPicker(const std::shared_ptr<ColorPickerElement>& Cp);
        void RegisterKeybind(const std::shared_ptr<KeybindElement>& Kb);

        void Notify(const std::string& Text, float Duration = 3.0f);
        void ClosePopups();

        void OpenDropdown(const std::shared_ptr<DropdownElement>& Elem, const ImVec2& Pos, float Width);
        void OpenBarDropdown(BarElement::ButtonItem* Btn, const ImVec2& Pos);
        void OpenKeybindMode(const std::shared_ptr<KeybindElement>& Kb, const ImVec2& Pos);
        void OpenColorPicker(const std::shared_ptr<ColorPickerElement>& Cp, const ImVec2& Pos);
        void OpenColorContext(const std::shared_ptr<ColorPickerElement>& Cp, const ImVec2& Pos);

        void UpdateAndRender();

        // Widget factory helpers attached to containers/expandables
        static std::shared_ptr<ToggleElement> CreateToggle(Library& Lib, std::vector<std::shared_ptr<ElementBase>>& List, const std::string& Name, const std::string& Flag = "", const std::string& Category = "", bool Default = false, LabelStyle Style = LabelStyle::Normal, std::function<void(bool)> Callback = nullptr, bool Exclude = false);
        static std::shared_ptr<ExpandableToggleElement> CreateExpandableToggle(Library& Lib, std::vector<std::shared_ptr<ElementBase>>& List, const std::string& Name, const std::string& Flag = "", const std::string& Category = "", float ExpandedHeight = 140.0f, bool Default = false, bool Opened = false, LabelStyle Style = LabelStyle::Normal, std::function<void(bool)> Callback = nullptr, bool Exclude = false);
        static std::shared_ptr<ExpandableLabelElement> CreateExpandableLabel(Library& Lib, std::vector<std::shared_ptr<ElementBase>>& List, const std::string& Text, float ExpandedHeight = 40.0f, bool Opened = false, ExpandableLabelElement::IconKind Icon = ExpandableLabelElement::IconKind::None, LabelStyle Style = LabelStyle::Normal);
        static std::shared_ptr<SliderElement> CreateSlider(Library& Lib, std::vector<std::shared_ptr<ElementBase>>& List, const std::string& Name, float Min, float Max, float Default, float Step = 1.0f, const std::string& Prefix = "", const std::string& Flag = "", const std::string& Category = "", std::vector<std::pair<std::string, float>> Specials = {}, std::function<void(float)> Callback = nullptr, bool Exclude = false);
        static std::shared_ptr<DropdownElement> CreateDropdown(Library& Lib, std::vector<std::shared_ptr<ElementBase>>& List, const std::string& Name, std::vector<std::string> Options, bool MultiChoice, const std::string& DefaultSingle, std::vector<std::string> DefaultMulti, const std::string& Flag = "", const std::string& Category = "", int MinSelection = 1, float MaxPopupHeight = 0.0f, std::function<void(const std::string&, const std::vector<std::string>&)> Callback = nullptr, bool Exclude = false);
        static std::shared_ptr<TextBoxElement> CreateTextBox(Library& Lib, std::vector<std::shared_ptr<ElementBase>>& List, const std::string& Name, const std::string& Default = "", const std::string& Placeholder = "_", const std::string& Flag = "", const std::string& Category = "", bool ClearOnSubmit = false, bool RequireSubmit = false, const std::string& ResetText = "", std::function<void(const std::string&, bool)> Callback = nullptr, bool Exclude = false);
        static std::shared_ptr<CodeBoxElement> CreateCodeBox(Library& Lib, std::vector<std::shared_ptr<ElementBase>>& List, float Height = 334.0f, const std::string& DefaultText = "-- // Welcome to bitchbot.cc", const std::string& Flag = "");
        static std::shared_ptr<ButtonElement> CreateButton(Library& Lib, std::vector<std::shared_ptr<ElementBase>>& List, const std::string& Name, std::function<void()> Callback = nullptr, bool Confirm = false, const std::string& CallbackText = "");
        static std::shared_ptr<LabelElement> CreateLabel(Library& Lib, std::vector<std::shared_ptr<ElementBase>>& List, const std::string& Text, LabelElement::IconKind Icon = LabelElement::IconKind::None, LabelStyle Style = LabelStyle::Normal, const std::string& Flag = "", bool Exclude = false);
        static std::shared_ptr<ListElement> CreateList(Library& Lib, std::vector<std::shared_ptr<ElementBase>>& List, std::vector<std::string> Columns, float Height = 311.0f, bool Clickable = true, std::function<void(const std::string&)> Callback = nullptr);

    private:
        void ProcessKeybinds();
        void RenderDock(float Dt);
        void RenderWatermark(float Dt);
        void RenderKeybindsList(float Dt);
        void RenderNotifications(float Dt);
        void RenderPopups(float Dt);
    };
}
