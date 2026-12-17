cmake_minimum_required(VERSION 3.16)

project(CalculatorImGui VERSION 1.0 LANGUAGES C CXX)

# ------------------------------------------------------------------
# Стандарт C++17 для всего проекта
# ------------------------------------------------------------------
set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

include(FetchContent)

# ------------------------------------------------------------------
# Автоматическое скачивание GLFW (только последний коммит, без истории)
# ------------------------------------------------------------------
FetchContent_Declare(
    glfw
    GIT_REPOSITORY https://github.com/glfw/glfw.git
    GIT_TAG        3.4          # стабильный релиз
    GIT_SHALLOW    TRUE
)

# GLFW: не собираем тесты/примеры и не устанавливаем его в систему.
# Wayland отключаем принудительно (на Windows/MinGW флаги просто игнорируются).
set(GLFW_BUILD_DOCS      OFF CACHE BOOL "" FORCE)
set(GLFW_BUILD_EXAMPLES  OFF CACHE BOOL "" FORCE)
set(GLFW_BUILD_TESTS     OFF CACHE BOOL "" FORCE)
set(GLFW_INSTALL         OFF CACHE BOOL "" FORCE)
set(GLFW_BUILD_WAYLAND   OFF CACHE BOOL "" FORCE)
set(GLFW_BUILD_X11       ON  CACHE BOOL "" FORCE)

FetchContent_MakeAvailable(glfw)

# ------------------------------------------------------------------
# Автоматическое скачивание Dear ImGui (backend'ы GLFW + OpenGL3)
# ------------------------------------------------------------------
FetchContent_Declare(
    imgui
    GIT_REPOSITORY https://github.com/ocornut/imgui.git
    GIT_TAG        v1.91.5      # ветка master с backend'ами
    GIT_SHALLOW    TRUE
)
FetchContent_MakeAvailable(imgui)

add_library(imgui STATIC
    ${imgui_SOURCE_DIR}/imgui.cpp
    ${imgui_SOURCE_DIR}/imgui_demo.cpp
    ${imgui_SOURCE_DIR}/imgui_draw.cpp
    ${imgui_SOURCE_DIR}/imgui_tables.cpp
    ${imgui_SOURCE_DIR}/imgui_widgets.cpp
    ${imgui_SOURCE_DIR}/backends/imgui_impl_glfw.cpp
    ${imgui_SOURCE_DIR}/backends/imgui_impl_opengl3.cpp
)

target_include_directories(imgui PUBLIC
    ${imgui_SOURCE_DIR}
    ${imgui_SOURCE_DIR}/backends
)

target_link_libraries(imgui PUBLIC glfw)

# ------------------------------------------------------------------
# Исполняемый файл калькулятора
# ------------------------------------------------------------------
add_executable(calculator main.cpp)

target_link_libraries(calculator PRIVATE imgui)

if(WIN32)
    # Windows (MinGW из состава Code::Blocks):
    # opengl32.lib — системная библиотека OpenGL (Windows always ships opengl32.dll),
    # winmm — требуется GLFW.
    target_link_libraries(calculator PRIVATE opengl32 gdi32 winmm)

    # Полностью статическая линковка (-static-libgcc -static-libstdc++ -static),
    # чтобы готовый .exe запускался автономно, без поиска внешних DLL
    # (libgcc_s, libstdc++, libwinpthread).
    # -mwindows — GUI-приложение без консольного окна.
    target_link_options(calculator PRIVATE
        -static-libgcc
        -static-libstdc++
        -static
        -mwindows
    )
elseif(UNIX AND NOT APPLE)
    # Linux: линкуем системные библиотеки OpenGL/X11/потоков
    target_link_libraries(calculator PRIVATE GL dl pthread X11)
elseif(APPLE)
    target_link_libraries(calculator PRIVATE
        "-framework Cocoa"
        "-framework IOKit"
        "-framework Carbon"
    )
endif()
