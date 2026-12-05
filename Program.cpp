
#define UNICODE
#define _UNICODE
#define WIN32_LEAN_AND_MEAN

#include <windows.h>
#include <objidl.h>
#include <gdiplus.h>
#include <string>
#include <algorithm>

#pragma comment(lib, "gdiplus.lib")

using namespace Gdiplus;

namespace
{
    // Размер индикатора
    constexpr int BADGE_WIDTH = 25;
    constexpr int BADGE_HEIGHT = 16;

    // Положение относительно курсора
    constexpr int OFFSET_X = 30;
    constexpr int OFFSET_Y = 30;

    // Таймер
    constexpr UINT_PTR TIMER_ID = 1;
    constexpr UINT TIMER_INTERVAL = 40;

    // Горячая клавиша Ctrl + Alt + L
    constexpr int HOTKEY_ID = 1001;

    // Цвет прозрачного фона
    constexpr COLORREF TRANSPARENT_COLOR = RGB(255, 0, 255);

    HWND g_window = nullptr;
    ULONG_PTR g_gdiplusToken = 0;

    std::wstring g_language = L"EN";

    bool g_visible = true;

    // Определение раскладки активного окна
    std::wstring GetKeyboardLanguage()
    {
        HWND foreground = GetForegroundWindow();

        if (!foreground)
            return L"EN";

        DWORD threadId =
            GetWindowThreadProcessId(foreground, nullptr);

        HKL layout = GetKeyboardLayout(threadId);

        LANGID languageId =
            LOWORD(reinterpret_cast<ULONG_PTR>(layout));

        return PRIMARYLANGID(languageId) == LANG_RUSSIAN
            ? L"RU"
            : L"EN";
    }

    // Обновление индикатора
    void UpdateIndicator()
    {
        if (!g_window || !g_visible)
            return;

        std::wstring language = GetKeyboardLanguage();

        if (language != g_language)
        {
            g_language = language;
            InvalidateRect(g_window, nullptr, FALSE);
        }

        POINT cursor{};

        if (!GetCursorPos(&cursor))
            return;

        HMONITOR monitor =
            MonitorFromPoint(cursor, MONITOR_DEFAULTTONEAREST);

        MONITORINFO info{};
        info.cbSize = sizeof(info);

        if (!GetMonitorInfoW(monitor, &info))
            return;

        RECT area = info.rcWork;

        LONG x = cursor.x + OFFSET_X;
        LONG y = cursor.y + OFFSET_Y - BADGE_HEIGHT / 2;

        x = std::clamp(
            x,
            static_cast<LONG>(area.left),
            static_cast<LONG>(area.right - BADGE_WIDTH)
        );

        y = std::clamp(
            y,
            static_cast<LONG>(area.top),
            static_cast<LONG>(area.bottom - BADGE_HEIGHT)
        );

        RECT current{};

        if (!GetWindowRect(g_window, &current) ||
            current.left != x ||
            current.top != y)
        {
            SetWindowPos(
                g_window,
                HWND_TOPMOST,
                x,
                y,
                BADGE_WIDTH,
                BADGE_HEIGHT,
                SWP_NOACTIVATE | SWP_SHOWWINDOW
            );
        }
    }

    // Отрисовка индикатора
    void DrawBadge(HDC hdc)
    {
        RECT rect{
            0, 0,
            BADGE_WIDTH,
            BADGE_HEIGHT
        };

        HBRUSH transparentBrush =
            CreateSolidBrush(TRANSPARENT_COLOR);

        FillRect(hdc, &rect, transparentBrush);

        DeleteObject(transparentBrush);

        Graphics graphics(hdc);

        graphics.SetSmoothingMode(SmoothingModeAntiAlias);

        graphics.SetTextRenderingHint(
            TextRenderingHintAntiAliasGridFit
        );

        // Цвет фона
        SolidBrush background(
            Color(255, 36, 42, 51)
        );

        // Цвет рамки
        Pen border(
            Color(255, 70, 81, 94),
            1.0f
        );

        // Скруглённая форма
        GraphicsPath shape;

        const REAL width = BADGE_WIDTH - 1.0f;
        const REAL height = BADGE_HEIGHT - 1.0f;
        const REAL diameter = 10.0f;

        shape.AddArc(
            0.5f, 0.5f,
            diameter, diameter,
            180.0f, 90.0f
        );

        shape.AddArc(
            width - diameter - 0.5f,
            0.5f,
            diameter, diameter,
            270.0f, 90.0f
        );

        shape.AddArc(
            width - diameter - 0.5f,
            height - diameter - 0.5f,
            diameter, diameter,
            0.0f, 90.0f
        );

        shape.AddArc(
            0.5f,
            height - diameter - 0.5f,
            diameter, diameter,
            90.0f, 90.0f
        );

        shape.CloseFigure();

        graphics.FillPath(&background, &shape);
        graphics.DrawPath(&border, &shape);

        // Текст RU / EN
        FontFamily family(L"Segoe UI");

        Font font(
            &family,
            10,0f,
            FontStyleRegular,
            UnitPixel
        );

        SolidBrush textBrush(
            Color(255, 255, 255, 255)
        );

        RectF textArea(
            0.0f,
            0.0f,
            static_cast<REAL>(BADGE_WIDTH),
            static_cast<REAL>(BADGE_HEIGHT)
        );

        StringFormat format;

        format.SetAlignment(StringAlignmentCenter);
        format.SetLineAlignment(StringAlignmentCenter);

        graphics.DrawString(
            g_language.c_str(),
            -1,
            &font,
            textArea,
            &format,
            &textBrush
        );
    }

    // Обработчик сообщений Windows
    LRESULT CALLBACK WindowProc(
        HWND hwnd,
        UINT message,
        WPARAM wParam,
        LPARAM lParam)
    {
        switch (message)
        {
        // Горячая клавиша Ctrl + Alt + L
        case WM_HOTKEY:
        {
            if (wParam == HOTKEY_ID)
            {
                g_visible = !g_visible;

                if (g_visible)
                {
                    ShowWindow(
                        hwnd,
                        SW_SHOWNOACTIVATE
                    );

                    UpdateIndicator();
                }
                else
                {
                    ShowWindow(hwnd, SW_HIDE);
                }
            }

            return 0;
        }

        // Таймер
        case WM_TIMER:
        {
            if (wParam == TIMER_ID)
                UpdateIndicator();

            return 0;
        }

        // Отрисовка
        case WM_PAINT:
        {
            PAINTSTRUCT ps{};

            HDC hdc = BeginPaint(hwnd, &ps);

            DrawBadge(hdc);

            EndPaint(hwnd, &ps);

            return 0;
        }

        case WM_ERASEBKGND:
            return 1;

        // Пропуск кликов мыши
        case WM_NCHITTEST:
            return HTTRANSPARENT;

        // Завершение программы
        case WM_DESTROY:
        {
            UnregisterHotKey(hwnd, HOTKEY_ID);

            KillTimer(hwnd, TIMER_ID);

            PostQuitMessage(0);

            return 0;
        }
        }

        return DefWindowProcW(
            hwnd,
            message,
            wParam,
            lParam
        );
    }
}

// Главная функция
int WINAPI wWinMain(
    HINSTANCE instance,
    HINSTANCE,
    PWSTR,
    int)
{
    // Запуск GDI+
    GdiplusStartupInput startupInput;

    if (GdiplusStartup(
        &g_gdiplusToken,
        &startupInput,
        nullptr) != Ok)
    {
        return 1;
    }

    // Поддержка DPI
    using DpiFunction =
        BOOL(WINAPI*)(DPI_AWARENESS_CONTEXT);

    auto setDpi = reinterpret_cast<DpiFunction>(
        GetProcAddress(
            GetModuleHandleW(L"user32.dll"),
            "SetProcessDpiAwarenessContext"
        )
    );

    if (setDpi)
    {
        setDpi(
            DPI_AWARENESS_CONTEXT_PER_MONITOR_AWARE_V2
        );
    }

    // Регистрация класса окна
    const wchar_t* className =
        L"CursorLanguageIndicatorWindow";

    WNDCLASSEXW wc{};

    wc.cbSize = sizeof(wc);
    wc.lpfnWndProc = WindowProc;
    wc.hInstance = instance;
    wc.lpszClassName = className;
    wc.hCursor = LoadCursorW(nullptr, IDC_ARROW);

    wc.hbrBackground =
        CreateSolidBrush(TRANSPARENT_COLOR);

    if (!wc.hbrBackground)
    {
        GdiplusShutdown(g_gdiplusToken);
        return 2;
    }

    if (!RegisterClassExW(&wc))
    {
        DeleteObject(wc.hbrBackground);
        GdiplusShutdown(g_gdiplusToken);
        return 3;
    }

    // Стили окна
    constexpr DWORD extendedStyles =
        WS_EX_TOPMOST |
        WS_EX_TOOLWINDOW |
        WS_EX_NOACTIVATE |
        WS_EX_TRANSPARENT |
        WS_EX_LAYERED;

    // Создание окна
    g_window = CreateWindowExW(
        extendedStyles,
        className,
        L"Cursor Language Indicator",
        WS_POPUP,
        0,
        0,
        BADGE_WIDTH,
        BADGE_HEIGHT,
        nullptr,
        nullptr,
        instance,
        nullptr
    );

    if (!g_window)
    {
        UnregisterClassW(className, instance);
        DeleteObject(wc.hbrBackground);
        GdiplusShutdown(g_gdiplusToken);
        return 4;
    }

    // Настройка прозрачности
    SetLayeredWindowAttributes(
        g_window,
        TRANSPARENT_COLOR,
        0,
        LWA_COLORKEY
    );

    // Регистрация горячей клавиши
    RegisterHotKey(
        g_window,
        HOTKEY_ID,
        MOD_CONTROL | MOD_ALT | MOD_NOREPEAT,
        'L'
    );

    // Запуск таймера
    SetTimer(
        g_window,
        TIMER_ID,
        TIMER_INTERVAL,
        nullptr
    );

    ShowWindow(
        g_window,
        SW_SHOWNOACTIVATE
    );

    UpdateIndicator();

    // Основной цикл Windows
    MSG message{};

    while (GetMessageW(
        &message,
        nullptr,
        0,
        0) > 0)
    {
        TranslateMessage(&message);
        DispatchMessageW(&message);
    }

    // Освобождение ресурсов
    UnregisterClassW(className, instance);

    DeleteObject(wc.hbrBackground);

    GdiplusShutdown(g_gdiplusToken);

    return 0;
}
