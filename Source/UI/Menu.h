// Source/UI/Menu.h

#pragma once

#include "Library.h"

#include <memory>
#include <string>

namespace UI {
    struct BitchbotMenu {
        Library Lib;

        std::shared_ptr<WindowObject> MainWindow;
        std::shared_ptr<WindowObject> EnvironmentWindow;
        std::shared_ptr<WindowObject> ThemeWindow;
        std::shared_ptr<WindowObject> ActivityWindow;

        std::shared_ptr<TextBoxElement> CustomTitleBox;
        std::shared_ptr<TextBoxElement> CustomWatermarkBox;

        void Init();
        void TickAndRender();

        std::string FormatTemplate(const std::string& Pattern) const;
    };
}
