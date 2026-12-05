/*
    CursorLang
    Copyright (c) 2026 Bukaxa

    Original repository:
    https://github.com/Bukaxa/CursorLang

    License:
    CursorLang Attribution License 1.0 (CALA-1.0)

    Redistribution of this software or modified versions
    requires preservation of the original author attribution,
    license notice, and repository link.

    Modified versions must clearly identify their changes.
*/

#include <windows.h>
#include <objidl.h>
#include <gdiplus.h>

#include <string>
#include <algorithm>

#pragma comment(lib, "gdiplus.lib")
#pragma comment(lib, "user32.lib")
#pragma comment(lib, "gdi32.lib")

using namespace Gdiplus;

// Настройки индикатора
constexpr int BADGE_WIDTH = 30;
constexpr int BADGE_HEIGHT = 18;

constexpr int OFFSET_X = 32;
constexpr int OFFSET_Y = 30;

constexpr UINT TIMER_ID = 1;
constexpr UINT TIMER_INTERVAL = 40;
constexpr int HOTKEY_ID = 1001;

// Цвета
const COLORREF TRANSPARENT_COLOR = RGB(255, 0, 255);

const Color BACKGROUND_COLOR(255, 36, 42, 51);
const Color BORDER_COLOR(255, 70, 81, 94);
const Color TEXT_COLOR(255, 255, 255, 255);

// Глобальные переменные
HWND g_window = nullptr;
ULONG_PTR g_gdiplusToken = 0;

bool g_visible = true;
std::wstring g_currentText = L"EN";

// Рисование скруглённого прямоугольника
void DrawRoundedRectangle(
    Graphics& graphics,
    const RectF& rect,
    REAL radius,
    Brush& brush)
{
    GraphicsPath path;

    REAL diameter = radius * 2.0f;

    path.AddArc(
        rect.X,
        rect.Y,
        diameter,
        diameter,
        180.0f,
        90.0f);

    path.AddArc(
        rect.X + rect.Width - diameter,
        rect.Y,
        diameter,
        diameter,
        270.0f,
        90.0f);

    path.AddArc(
        rect.X + rect.Width - diameter,
        rect.Y + rect.Height - diameter,
        diameter,
        diameter,
        0.0f,
        90.0f);

    path.AddArc(
        rect.X,
        rect.Y + rect.Height - diameter,
        diameter,
        diameter,
        90.0f,
        90.0f);

    path.CloseFigure();

    graphics.FillPath(&brush, &path);
}

// Отрисовка индикатора
void DrawBadge(HDC hdc)
{
    Graphics graphics(hdc);

    graphics.SetSmoothingMode(SmoothingModeAntiAlias);
    graphics.SetTextRenderingHint(TextRenderingHintAntiAliasGridFit);

    // Прозрачный фон
    graphics.Clear(Color(255, 255, 0, 255));

    RectF rect(
        0.5f,
        0.5f,
        static_cast<REAL>(BADGE_WIDTH - 3),
        static_cast<REAL>(BADGE_HEIGHT - 3));

    SolidBrush background(BACKGROUND_COLOR);
    SolidBrush textBrush(TEXT_COLOR);
    Pen border(BORDER_COLOR, 1.0f);

    GraphicsPath path;

    REAL radius = 4.0f;
    REAL diameter = radius * 2.0f;

    path.AddArc(rect.X, rect.Y, diameter, diameter, 180.0f, 90.0f);
    path.AddArc(rect.X + rect.Width - diameter, rect.Y,
        diameter, diameter, 270.0f, 90.0f);
    path.AddArc(rect.X + rect.Width - diameter,
        rect.Y + rect.Height - diameter,
        diameter, diameter, 0.0f, 90.0f);
    path.AddArc(rect.X, rect.Y + rect.Height - diameter,
        diameter, diameter, 90.0f, 90.0f);

    path.CloseFigure();

    graphics.FillPath(&background, &path);
    graphics.DrawPath(&border, &path);

    // Шрифт 10 пикселей
    FontFamily family(L"Segoe UI");

    Font font(
        &family,
        static_cast<REAL>(11.0),
        FontStyleBold,
        UnitPixel);

    StringFormat format;
    format.SetAlignment(StringAlignmentCenter);
    format.SetLineAlignment(StringAlignmentCenter);

    RectF textRect(
        0.0f,
        0.0f,
        static_cast<REAL>(BADGE_WIDTH),
        static_cast<REAL>(BADGE_HEIGHT));

    graphics.DrawString(
        g_currentText.c_str(),
        -1,
        &font,
        textRect,
        &format,
        &textBrush);
}

// Получение текущей раскладки клавиатуры
std::wstring GetKeyboardLanguage()
{
    HWND foreground = GetForegroundWindow();

    if (!foreground)
        return L"EN";

    DWORD processId = 0;

    DWORD threadId = GetWindowThreadProcessId(
        foreground,
        &processId);

    if (!threadId)
        return L"EN";

    HKL layout = GetKeyboardLayout(threadId);

    LANGID languageId = LOWORD(
        reinterpret_cast<ULONG_PTR>(layout));

    if (PRIMARYLANGID(languageId) == LANG_RUSSIAN)
        return L"RU";

    return L"EN";
}

// Обновление положения и содержимого

void UpdateIndicator()
{
    if (!g_window || !g_visible)
        return;

    POINT cursor{};

    if (!GetCursorPos(&cursor))
        return;

    g_currentText = GetKeyboardLanguage();

    int x = cursor.x + OFFSET_X;
    int y = cursor.y + OFFSET_Y;

    HMONITOR monitor = MonitorFromPoint(
        cursor,
        MONITOR_DEFAULTTONEAREST);

    MONITORINFO monitorInfo{};
    monitorInfo.cbSize = sizeof(MONITORINFO);

    if (GetMonitorInfo(monitor, &monitorInfo))
    {
        const RECT& area = monitorInfo.rcWork;

        int minX = static_cast<int>(area.left);
        int minY = static_cast<int>(area.top);

        int maxX = static_cast<int>(area.right) - BADGE_WIDTH;
        int maxY = static_cast<int>(area.bottom) - BADGE_HEIGHT;

        if (maxX < minX) maxX = minX;
        if (maxY < minY) maxY = minY;

        x = std::clamp(x, minX, maxX);
        y = std::clamp(y, minY, maxY);
    }

    SetWindowPos(
        g_window,
        HWND_TOPMOST,
        x,
        y,
        BADGE_WIDTH,
        BADGE_HEIGHT,
        SWP_NOACTIVATE | SWP_SHOWWINDOW);

    HDC hdc = GetDC(g_window);

    if (hdc)
    {
        DrawBadge(hdc);
        ReleaseDC(g_window, hdc);
    }
}


// Обработка сообщений Windows
LRESULT CALLBACK WindowProc(
    HWND hwnd,
    UINT message,
    WPARAM wParam,
    LPARAM lParam)
{
    switch (message)
    {
    case WM_TIMER:
        if (wParam == TIMER_ID)
            UpdateIndicator();

        return 0;

    case WM_HOTKEY:
        if (wParam == HOTKEY_ID)
        {
            g_visible = !g_visible;

            if (g_visible)
            {
                ShowWindow(hwnd, SW_SHOWNOACTIVATE);
                UpdateIndicator();
            }
            else
            {
                ShowWindow(hwnd, SW_HIDE);
            }
        }

        return 0;

    case WM_NCHITTEST:
        return HTTRANSPARENT;

    case WM_MOUSEACTIVATE:
        return MA_NOACTIVATE;

    case WM_DESTROY:
        KillTimer(hwnd, TIMER_ID);
        UnregisterHotKey(hwnd, HOTKEY_ID);

        PostQuitMessage(0);
        return 0;
    }

    return DefWindowProc(hwnd, message, wParam, lParam);
}

// Точка входа
int WINAPI wWinMain(
    HINSTANCE hInstance,
    HINSTANCE,
    PWSTR,
    int)
{
    GdiplusStartupInput gdiplusStartupInput;

    if (GdiplusStartup(
        &g_gdiplusToken,
        &gdiplusStartupInput,
        nullptr) != Ok)
    {
        return 1;
    }

    const wchar_t CLASS_NAME[] =
        L"CursorLangIndicatorWindow";

    WNDCLASSEX wc = {};

    wc.cbSize = sizeof(WNDCLASSEX);
    wc.lpfnWndProc = WindowProc;
    wc.hInstance = hInstance;
    wc.lpszClassName = CLASS_NAME;
    wc.hCursor = LoadCursor(nullptr, IDC_ARROW);

    if (!RegisterClassEx(&wc))
    {
        GdiplusShutdown(g_gdiplusToken);
        return 1;
    }

    g_window = CreateWindowEx(
        WS_EX_TOPMOST |
        WS_EX_TOOLWINDOW |
        WS_EX_NOACTIVATE |
        WS_EX_LAYERED |
        WS_EX_TRANSPARENT,

        CLASS_NAME,
        L"CursorLang",

        WS_POPUP,

        0, 0,
        BADGE_WIDTH,
        BADGE_HEIGHT,

        nullptr,
        nullptr,
        hInstance,
        nullptr);

    if (!g_window)
    {
        GdiplusShutdown(g_gdiplusToken);
        return 1;
    }

    SetLayeredWindowAttributes(
        g_window,
        TRANSPARENT_COLOR,
        0,
        LWA_COLORKEY);

    RegisterHotKey(
        g_window,
        HOTKEY_ID,
        MOD_CONTROL | MOD_ALT,
        'Q');

    SetTimer(
        g_window,
        TIMER_ID,
        TIMER_INTERVAL,
        nullptr);

    ShowWindow(g_window, SW_SHOWNOACTIVATE);

    UpdateIndicator();

    MSG msg = {};

    while (GetMessage(&msg, nullptr, 0, 0) > 0)
    {
        TranslateMessage(&msg);
        DispatchMessage(&msg);
    }

    GdiplusShutdown(g_gdiplusToken);

    return 0;
}
