# bitchbot.cc (`imgui-bbot`)

Standalone Dear ImGui UI implementation using SDL3, OpenGL 3, and FreeType.

## Windows Build

### Prerequisites

- [Visual Studio 2022](https://visualstudio.microsoft.com/) with **Desktop development with C++**
- [CMake](https://cmake.org/) 3.16 or newer
- [Git](https://git-scm.com/)
- [vcpkg](https://github.com/microsoft/vcpkg) (for `sdl3` and `freetype` dependencies via `vcpkg.json`)

### Clone & Build

```powershell
git clone --recursive https://github.com/r1ces0up/imgui-bbot.git
cd imgui-bbot

cmake -B build -DCMAKE_TOOLCHAIN_FILE=C:/path/to/vcpkg/scripts/buildsystems/vcpkg.cmake
cmake --build build --config Release
```

> **Note:** `third_party/imgui` links directly to [ocornut/imgui](https://github.com/ocornut/imgui). If you cloned without `--recursive`, CMake will automatically fetch Dear ImGui via `FetchContent` during configure.

### Run

```powershell
.\build\Release\bitchbot.exe
```

Press `Insert` to toggle menu visibility. Runtime configs and themes are stored in `bitchbot_data/`.
