// main.cpp

#include "imgui.h"
#include "imgui_impl_sdl3.h"
#include "imgui_impl_opengl3.h"

#include "Source/Core/Font/Font.h"
#include "Source/Core/Texture/Texture.h"
#include "Source/UI/Menu.h"

#include <SDL3/SDL.h>
#include <SDL3/SDL_opengl.h>
#include <cstdio>
#include <cstring>
#include <filesystem>
#include <string>
#include <vector>

namespace {
    bool SaveFramebufferPng(const std::filesystem::path& OutPath, int Width, int Height) {
        if (Width <= 0 || Height <= 0) return false;
        std::vector<unsigned char> Pixels(static_cast<std::size_t>(Width) * static_cast<std::size_t>(Height) * 4u);
        std::vector<unsigned char> Flipped(Pixels.size());

        glPixelStorei(GL_PACK_ALIGNMENT, 1);
        glReadPixels(0, 0, Width, Height, GL_RGBA, GL_UNSIGNED_BYTE, Pixels.data());

        const std::size_t RowBytes = static_cast<std::size_t>(Width) * 4u;
        for (int y = 0; y < Height; ++y) {
            const unsigned char* Src = Pixels.data() + static_cast<std::size_t>(Height - 1 - y) * RowBytes;
            unsigned char* Dst = Flipped.data() + static_cast<std::size_t>(y) * RowBytes;
            std::memcpy(Dst, Src, RowBytes);
        }

        SDL_Surface* Surf = SDL_CreateSurfaceFrom(Width, Height, SDL_PIXELFORMAT_RGBA32, Flipped.data(), Width * 4);
        if (Surf == nullptr) return false;
        const bool Ok = SDL_SavePNG(Surf, OutPath.string().c_str());
        SDL_DestroySurface(Surf);
        return Ok;
    }
}

int main(int Argc, char** Argv) {
    std::string CaptureDir;
    for (int i = 1; i + 1 < Argc; ++i) {
        if (std::strcmp(Argv[i], "--capture") == 0) {
            CaptureDir = Argv[i + 1];
        }
    }
    const bool CaptureMode = !CaptureDir.empty();

    if (!SDL_Init(SDL_INIT_VIDEO | SDL_INIT_GAMEPAD)) {
        std::fprintf(stderr, "Error: SDL_Init(): %s\n", SDL_GetError());
        return 1;
    }

    const char* GlslVersion = "#version 130";
    SDL_GL_SetAttribute(SDL_GL_CONTEXT_FLAGS, 0);
    SDL_GL_SetAttribute(SDL_GL_CONTEXT_PROFILE_MASK, SDL_GL_CONTEXT_PROFILE_CORE);
    SDL_GL_SetAttribute(SDL_GL_CONTEXT_MAJOR_VERSION, 3);
    SDL_GL_SetAttribute(SDL_GL_CONTEXT_MINOR_VERSION, 0);
    SDL_GL_SetAttribute(SDL_GL_DOUBLEBUFFER, 1);
    SDL_GL_SetAttribute(SDL_GL_DEPTH_SIZE, 24);
    SDL_GL_SetAttribute(SDL_GL_STENCIL_SIZE, 8);

    SDL_WindowFlags WindowFlags = SDL_WINDOW_OPENGL | SDL_WINDOW_HIDDEN | SDL_WINDOW_HIGH_PIXEL_DENSITY;
    if (!CaptureMode) {
        WindowFlags |= SDL_WINDOW_RESIZABLE;
    }
    SDL_Window* Window = SDL_CreateWindow("bitchbot.cc", 1280, 760, WindowFlags);
    if (Window == nullptr) {
        std::fprintf(stderr, "Error: SDL_CreateWindow(): %s\n", SDL_GetError());
        return 1;
    }

    SDL_GLContext GlContext = SDL_GL_CreateContext(Window);
    if (GlContext == nullptr) {
        std::fprintf(stderr, "Error: SDL_GL_CreateContext(): %s\n", SDL_GetError());
        return 1;
    }

    SDL_GL_MakeCurrent(Window, GlContext);
    SDL_GL_SetSwapInterval(CaptureMode ? 0 : 1);
    SDL_SetWindowPosition(Window, SDL_WINDOWPOS_CENTERED, SDL_WINDOWPOS_CENTERED);
    if (!CaptureMode) {
        SDL_SetWindowAlwaysOnTop(Window, true);
    }
    SDL_ShowWindow(Window);

    IMGUI_CHECKVERSION();
    ImGui::CreateContext();
    ImGuiIO& IO = ImGui::GetIO();
    IO.ConfigFlags |= ImGuiConfigFlags_NavEnableKeyboard;
    IO.IniFilename = nullptr;
    ImGui::StyleColorsDark();

    int LogicalW = 0, LogicalH = 0;
    int PixelW = 0, PixelH = 0;
    SDL_GetWindowSize(Window, &LogicalW, &LogicalH);
    SDL_GetWindowSizeInPixels(Window, &PixelW, &PixelH);
    const float InitialScaleX = (LogicalW > 0) ? static_cast<float>(PixelW) / static_cast<float>(LogicalW) : 1.0f;

    Font::LoadIntoAtlas(IO.Fonts, InitialScaleX > 0.0f ? InitialScaleX : 1.0f);
    Texture::Init();

    UI::BitchbotMenu Menu;
    Menu.Init();

    ImGui_ImplSDL3_InitForOpenGL(Window, GlContext);
    ImGui_ImplOpenGL3_Init(GlslVersion);

    auto RenderOneFrame = [&](float DtOverride = 0.0f) {
        int WindowW = 0, WindowH = 0;
        int FrameW = 0, FrameH = 0;
        SDL_GetWindowSize(Window, &WindowW, &WindowH);
        SDL_GetWindowSizeInPixels(Window, &FrameW, &FrameH);
        const float ScaleX = (WindowW > 0) ? static_cast<float>(FrameW) / static_cast<float>(WindowW) : 1.0f;
        const float ScaleY = (WindowH > 0) ? static_cast<float>(FrameH) / static_cast<float>(WindowH) : 1.0f;

        ImGui_ImplOpenGL3_NewFrame();
        ImGui_ImplSDL3_NewFrame();
        IO.DisplaySize = ImVec2(static_cast<float>(WindowW), static_cast<float>(WindowH));
        IO.DisplayFramebufferScale = ImVec2(ScaleX, ScaleY);
        if (DtOverride > 0.0f) IO.DeltaTime = DtOverride;
        ImGui::NewFrame();

        Menu.TickAndRender();

        ImGui::Render();
        glViewport(0, 0, FrameW, FrameH);
        glClearColor(0.04f, 0.05f, 0.08f, 1.00f);
        glClear(GL_COLOR_BUFFER_BIT);
        ImGui_ImplOpenGL3_RenderDrawData(ImGui::GetDrawData());
        return std::pair<int, int>{ FrameW, FrameH };
    };

    if (CaptureMode) {
        std::filesystem::create_directories(CaptureDir);
        auto PumpEvents = [&]() {
            SDL_Event Event;
            while (SDL_PollEvent(&Event)) {
                ImGui_ImplSDL3_ProcessEvent(&Event);
            }
        };
        auto StepAndSave = [&](const char* Filename) {
            std::pair<int, int> Sz{ 0, 0 };
            for (int f = 0; f < 8; ++f) {
                PumpEvents();
                Sz = RenderOneFrame(0.05f);
                SDL_GL_SwapWindow(Window);
            }
            SaveFramebufferPng(std::filesystem::path(CaptureDir) / Filename, Sz.first, Sz.second);
        };

        // Sample notification + active keybind for showcase
        if (!Menu.Lib.AllKeybinds.empty()) {
            Menu.Lib.AllKeybinds[0]->SetKey(ImGuiKey_X, false);
            Menu.Lib.AllKeybinds[0]->SetActive(true);
        }
        Menu.Lib.Notify("Loaded \"default.json\" config.", 5.0f);

        Menu.MainWindow->ActiveTab = 0;
        StepAndSave("01_rage.png");

        Menu.MainWindow->ActiveTab = 1;
        StepAndSave("02_visuals_esp.png");

        if (auto* VisTab = Menu.MainWindow->RootTab()) {
            if (VisTab->Entries.size() >= 2 && VisTab->Entries[1].Container) {
                VisTab->Entries[1].Container->ActiveSubTab = 1; // Sounds
            }
        }
        StepAndSave("03_visuals_sounds.png");

        Menu.MainWindow->ActiveTab = 2;
        StepAndSave("04_misc.png");

        Menu.MainWindow->ActiveTab = 3;
        StepAndSave("05_settings.png");

        // Theme window + expanded group + open ColorPicker
        Menu.MainWindow->SetVisible(false, true);
        Menu.ThemeWindow->Disabled = false;
        Menu.ThemeWindow->SetVisible(true, true);
        if (auto* Root = Menu.ThemeWindow->RootTab()) {
            if (Root->Entries.size() >= 2 && Root->Entries[1].Container) {
                auto& Elems = Root->Entries[1].Container->ActiveElements(0);
                if (Elems.size() > 6) {
                    if (auto* Exp = dynamic_cast<UI::ExpandableLabelElement*>(Elems[6].get())) {
                        Exp->Opened = true;
                    }
                }
            }
        }
        StepAndSave("06_theme.png");

        // Open ColorPicker on Toggle -> Active (Accent) inside Theme window
        if (auto* Root = Menu.ThemeWindow->RootTab()) {
            if (Root->Entries.size() >= 2 && Root->Entries[1].Container) {
                auto& Elems = Root->Entries[1].Container->ActiveElements(0);
                if (Elems.size() > 1 && !Elems[1]->ColorPickers.empty()) {
                    Menu.Lib.OpenColorPicker(Elems[1]->ColorPickers[0], ImVec2(530.0f, 340.0f));
                }
            }
        }
        StepAndSave("06b_theme_colorpicker.png");
        Menu.Lib.ClosePopups();
        Menu.ThemeWindow->SetVisible(false, true);

        // Environment window
        Menu.EnvironmentWindow->Disabled = false;
        Menu.EnvironmentWindow->SetVisible(true, true);
        StepAndSave("07_environment.png");
        Menu.EnvironmentWindow->SetVisible(false, true);

        // Rage tab + expanded Keybind Mode Selection popup
        Menu.MainWindow->SetVisible(true, true);
        Menu.MainWindow->ActiveTab = 0;
        if (!Menu.Lib.AllKeybinds.empty()) {
            Menu.Lib.OpenKeybindMode(Menu.Lib.AllKeybinds[0], ImVec2(600.0f, 200.0f));
            Menu.Lib.Popup.KeybindModeListOpen = true;
        }
        StepAndSave("08_keybind_mode.png");
        Menu.Lib.ClosePopups();

        // Rage tab + Hitbox dropdown popup
        for (const auto& E : Menu.Lib.AllElements) {
            if (auto* D = dynamic_cast<UI::DropdownElement*>(E.get())) {
                if (D->Flag == "Rage/Ragebot/Hitbox") {
                    Menu.Lib.OpenDropdown(std::static_pointer_cast<UI::DropdownElement>(E), ImVec2(436.0f, 210.0f), 199.0f);
                    break;
                }
            }
        }
        StepAndSave("09_dropdown.png");
    }
    else {
        bool Done = false;
        while (!Done) {
            SDL_Event Event;
            while (SDL_PollEvent(&Event)) {
                ImGui_ImplSDL3_ProcessEvent(&Event);
                if (Event.type == SDL_EVENT_QUIT) Done = true;
                if (Event.type == SDL_EVENT_WINDOW_CLOSE_REQUESTED && Event.window.windowID == SDL_GetWindowID(Window)) Done = true;
            }

            if (SDL_GetWindowFlags(Window) & SDL_WINDOW_MINIMIZED) {
                SDL_Delay(10);
                continue;
            }

            RenderOneFrame();
            SDL_GL_SwapWindow(Window);
        }
    }

    ImGui_ImplOpenGL3_Shutdown();
    ImGui_ImplSDL3_Shutdown();
    Texture::Shutdown();
    ImGui::DestroyContext();

    SDL_GL_DestroyContext(GlContext);
    SDL_DestroyWindow(Window);
    SDL_Quit();
    return 0;
}
