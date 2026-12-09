cmake_minimum_required(VERSION 3.16)
project(bitchbot LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

find_package(SDL3 REQUIRED)
find_package(OpenGL REQUIRED)
find_package(Freetype REQUIRED)

if (EXISTS "${CMAKE_CURRENT_SOURCE_DIR}/third_party/imgui/imgui.h")
    set(IMGUI_DIR "${CMAKE_CURRENT_SOURCE_DIR}/third_party/imgui")
else()
    message(STATUS "third_party/imgui submodule not found; fetching upstream ocornut/imgui...")
    include(FetchContent)
    FetchContent_Declare(
        imgui
        GIT_REPOSITORY https://github.com/ocornut/imgui.git
        GIT_TAG 9b0df6c9b64b125db21dc9276cb502eae8fd7302
        GIT_SHALLOW TRUE
    )
    FetchContent_MakeAvailable(imgui)
    set(IMGUI_DIR "${imgui_SOURCE_DIR}")
endif()

add_library(imgui_lib STATIC
    ${IMGUI_DIR}/imgui.cpp
    ${IMGUI_DIR}/imgui_draw.cpp
    ${IMGUI_DIR}/imgui_tables.cpp
    ${IMGUI_DIR}/imgui_widgets.cpp
    ${IMGUI_DIR}/backends/imgui_impl_sdl3.cpp
    ${IMGUI_DIR}/backends/imgui_impl_opengl3.cpp
    ${IMGUI_DIR}/misc/freetype/imgui_freetype.cpp
)

target_compile_definitions(imgui_lib PUBLIC
    IMGUI_ENABLE_FREETYPE
)

target_include_directories(imgui_lib PUBLIC
    ${IMGUI_DIR}
    ${IMGUI_DIR}/backends
    ${IMGUI_DIR}/misc/freetype
)

target_link_libraries(imgui_lib PUBLIC
    SDL3::SDL3
    OpenGL::GL
    Freetype::Freetype
)

add_executable(bitchbot
    main.cpp
    Source/Core/Font/Font.cpp
    Source/Core/Texture/Texture.cpp
    Source/Core/Drawing/Drawing.cpp
    Source/UI/Theme.cpp
    Source/UI/Config.cpp
    Source/UI/Library.cpp
    Source/UI/Containers.cpp
    Source/UI/Widgets.cpp
    Source/UI/Popups.cpp
    Source/UI/Menu.cpp
)

target_include_directories(bitchbot PRIVATE
    Source
)

target_compile_definitions(bitchbot PRIVATE
    BBOT_ASSET_DIR="${CMAKE_CURRENT_SOURCE_DIR}/Assets"
)

if (WIN32)
    target_compile_definitions(bitchbot PRIVATE
        NOMINMAX
        WIN32_LEAN_AND_MEAN
        _CRT_SECURE_NO_WARNINGS
    )
endif()

if (MSVC)
    target_compile_options(bitchbot PRIVATE /utf-8)
endif()

target_link_libraries(bitchbot PRIVATE
    imgui_lib
)

add_custom_command(TARGET bitchbot POST_BUILD
    COMMAND ${CMAKE_COMMAND} -E copy_directory
        ${CMAKE_CURRENT_SOURCE_DIR}/Assets
        $<TARGET_FILE_DIR:bitchbot>/Assets
)
