// =====================================================================
//  Простой графический калькулятор: C++17 + Dear ImGui + GLFW + OpenGL3
//  Два поля ввода (Число А, Число Б), четыре кнопки операций в ряд,
//  вывод результата крупным текстом, проверка деления на ноль.
// =====================================================================

#include "imgui.h"
#include "backends/imgui_impl_glfw.h"
#include "backends/imgui_impl_opengl3.h"

#define GL_SILENCE_DEPRECATION
#if defined(IMGUI_IMPL_OPENGL_ES2)
#include <GLES2/gl2.h>
#else
#include <GLFW/glfw3.h>
#endif

#include <cstdio>
#include <cstring>
#include <cmath>

#ifdef _WIN32
#include <windows.h>   // WINAPI, HINSTANCE — для точки входа WinMain
#endif

// ---------------------------------------------------------------------
// Размер окна фиксированный — пользователь не может его изменить
// ---------------------------------------------------------------------
static const int WINDOW_WIDTH  = 560;
static const int WINDOW_HEIGHT = 320;

int main(int argc, char* argv[]);

// Точка входа под Windows без консольного окна (-mwindows)
#if defined(_WIN32)
int WINAPI WinMain(HINSTANCE, HINSTANCE, LPSTR, int)
{
    return main(__argc, __argv);
}
#endif

int main(int, char**)
{
    // ----------------------------- GLFW ------------------------------
    if (!glfwInit())
        return 1;

    // Профиль OpenGL (для старых драйверов/MinGW подойдёт и legacy)
    const char* glsl_version = "#version 130";
    glfwWindowHint(GLFW_CONTEXT_VERSION_MAJOR, 3);
    glfwWindowHint(GLFW_CONTEXT_VERSION_MINOR, 0);
    glfwWindowHint(GLFW_RESIZABLE, GLFW_FALSE);   // фиксированный размер

    GLFWwindow* window = glfwCreateWindow(WINDOW_WIDTH, WINDOW_HEIGHT,
                                          "Калькулятор", nullptr, nullptr);
    if (!window)
    {
        glfwTerminate();
        return 1;
    }
    glfwMakeContextCurrent(window);
    glfwSwapInterval(1); // вертикальная синхронизация

    // ----------------------------- ImGui -----------------------------
    IMGUI_CHECKVERSION();
    ImGui::CreateContext();
    ImGuiIO& io = ImGui::GetIO();
    io.ConfigFlags |= ImGuiConfigFlags_NavEnableKeyboard; // управление с клавиатуры

    ImGui::StyleColorsDark();

    // Кириллица: по умолчанию у ImGui нет символов русской азбуки.
    // Подгружаем диапазоны кириллицы в шрифты (на Windows — из системного
    // arial.ttf, на других ОС — из встроенного ProggyClean, где кириллицы
    // нет, но код остаётся кроссплатформенным).
    static const ImWchar kRanges[] =
    {
        0x0020, 0x00FF, // базовый латинский + символы
        0x0400, 0x045F, // кириллица
        0,
    };

    ImFont* fontDefault = nullptr;
    ImFont* fontLarge   = nullptr;

#ifdef _WIN32
    fontDefault = io.Fonts->AddFontFromFileTTF("C:\\Windows\\Fonts\\arial.ttf",
                                               18.0f, nullptr, kRanges);
    fontLarge   = io.Fonts->AddFontFromFileTTF("C:\\Windows\\Fonts\\arial.ttf",
                                               46.0f, nullptr, kRanges);
#endif
    // Запасные варианты (если TTF не найден или ОС не Windows)
    if (fontDefault == nullptr)
        fontDefault = io.Fonts->AddFontDefault();
    if (fontLarge == nullptr)
        fontLarge = io.Fonts->AddFontDefault(); // крупный текст эмулируем масштабированием

    ImGui_ImplGlfw_InitForOpenGL(window, true);
    ImGui_ImplOpenGL3_Init(glsl_version);

    // --------------------------- Логика ------------------------------
    float numberA   = 0.0f;      // "Число А"
    float numberB   = 0.0f;      // "Число Б"
    float result    = 0.0f;      // результат операции
    bool  hasResult = false;     // была ли выполнена хотя бы одна операция
    bool  divError  = false;     // флаг ошибки "деление на ноль"

    char resultBuf[128] = "";    // строковое представление результата

    while (!glfwWindowShouldClose(window))
    {
        glfwPollEvents();

        ImGui_ImplOpenGL3_NewFrame();
        ImGui_ImplGlfw_NewFrame();
        ImGui::NewFrame();

        // Единственное окно приложения — на весь клиентский area,
        // без рамки, заголовка и возможности перемещения/изменения размера
        ImGui::SetNextWindowPos(ImVec2(0, 0));
        ImGui::SetNextWindowSize(ImVec2((float)WINDOW_WIDTH, (float)WINDOW_HEIGHT));
        ImGuiWindowFlags winFlags =
            ImGuiWindowFlags_NoTitleBar   |
            ImGuiWindowFlags_NoResize     |
            ImGuiWindowFlags_NoMove       |
            ImGuiWindowFlags_NoCollapse   |
            ImGuiWindowFlags_NoBringToFrontOnFocus;
        ImGui::Begin("##Calculator", nullptr, winFlags);

        ImGui::Text("Простой калькулятор");
        ImGui::Separator();
        ImGui::Spacing();

        // -------- Два числовых поля ввода в одну линию --------
        ImGui::PushItemWidth(220.0f);
        ImGui::InputFloat("Число А", &numberA, 0.0f, 0.0f, "%.6g");
        ImGui::SameLine();
        ImGui::InputFloat("Число Б", &numberB, 0.0f, 0.0f, "%.6g");
        ImGui::PopItemWidth();
        ImGui::Spacing();
        ImGui::Spacing();

        // -------- Форматирование числа в строку --------
        auto formatNumber = [](float value, char* buf, size_t bufSize)
        {
            // Целые выводим без дробной части, остальные — с точностью
            if (std::fabs(value - std::trunc(value)) < 1e-9f &&
                std::fabs(value) < 1e15f)
            {
                std::snprintf(buf, bufSize, "%.0f", (double)value);
            }
            else
            {
                std::snprintf(buf, bufSize, "%g", (double)value);
            }
        };

        // -------- Четыре кнопки операций в ряд --------
        const float btnW = 60.0f;
        if (ImGui::Button("+", ImVec2(btnW, 40.0f)))
        {
            result    = numberA + numberB;
            hasResult = true;
            divError  = false;
        }
        ImGui::SameLine();
        if (ImGui::Button("-", ImVec2(btnW, 40.0f)))
        {
            result    = numberA - numberB;
            hasResult = true;
            divError  = false;
        }
        ImGui::SameLine();
        if (ImGui::Button("*", ImVec2(btnW, 40.0f)))
        {
            result    = numberA * numberB;
            hasResult = true;
            divError  = false;
        }
        ImGui::SameLine();
        if (ImGui::Button("/", ImVec2(btnW, 40.0f)))
        {
            // Проверка деления на ноль
            if (numberB == 0.0f)
            {
                divError  = true;
                hasResult = true;
            }
            else
            {
                result    = numberA / numberB;
                divError  = false;
                hasResult = true;
            }
        }

        ImGui::Spacing();
        ImGui::Spacing();

        // -------- Вывод результата крупным текстом --------
#ifdef _WIN32
        ImGui::PushFont(fontLarge);           // на Windows — настоящий крупный шрифт
#else
        float oldScale = ImGui::GetFontSize();
        ImFont* f = ImGui::GetFont();
        f->Scale = 3.0f;                      // fallback: масштабирование дефолтного шрифта
        (void)oldScale;
#endif

        if (divError)
        {
            ImGui::TextColored(ImVec4(1.0f, 0.2f, 0.2f, 1.0f),
                               "Ошибка: деление на ноль!");
        }
        else if (hasResult)
        {
            formatNumber(result, resultBuf, sizeof(resultBuf));
            ImGui::Text("Результат: %s", resultBuf);
        }
        else
        {
            ImGui::TextColored(ImVec4(0.6f, 0.6f, 0.6f, 1.0f), "Введите числа");
        }

#ifdef _WIN32
        ImGui::PopFont();
#else
        f->Scale = 1.0f;
#endif

        ImGui::End();

        // ----------------------------- Рендер ------------------------
        int displayW, displayH;
        glfwGetFramebufferSize(window, &displayW, &displayH);
        glViewport(0, 0, displayW, displayH);
        glClearColor(0.10f, 0.10f, 0.12f, 1.00f);
        glClear(GL_COLOR_BUFFER_BIT);

        ImGui::Render();
        ImGui_ImplOpenGL3_RenderDrawData(ImGui::GetDrawData());

        glfwSwapBuffers(window);
    }

    // ----------------------------- Очистка ---------------------------
    ImGui_ImplOpenGL3_Shutdown();
    ImGui_ImplGlfw_Shutdown();
    ImGui::DestroyContext();

    glfwDestroyWindow(window);
    glfwTerminate();

    return 0;
}
