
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
*/

#define NOMINMAX

#include <windows.h>
#include <objidl.h>
#include <gdiplus.h>

#include <string>
#include <algorithm>

#pragma comment(lib, "gdiplus.lib")

using namespace Gdiplus;

// --------------------------------------------------
// SETTINGS
// --------------------------------------------------

constexpr int BADGE_WIDTH = 30;
constexpr int BADGE_HEIGHT = 18;

constexpr int OFFSET_X = 32;
constexpr int OFFSET_Y = 30;

constexpr UINT TIMER_ID = 1;
constexpr UINT TIMER_INTERVAL = 40;

constexpr int HOTKEY_ID = 1;

// --------------------------------------------------
// GLOBALS
// --------------------------------------------------

HWND g_window = nullptr;
ULONG_PTR g_gdiplusToken = 0;

std::wstring g_currentText = L"EN";
bool g_visible = true;

// --------------------------------------------------
// GET KEYBOARD LANGUAGE
// --------------------------------------------------

std::wstring GetKeyboardLanguage()
{
    HWND foreground = GetForegroundWindow();

    if (!foreground)
        return L"EN";

    DWORD threadId = GetWindowThreadProcessId(foreground, nullptr);

    HKL layout = GetKeyboardLayout(threadId);

    LANGID langId = LOWORD(reinterpret_cast<UINT_PTR>(layout));

    switch (PRIMARYLANGID(langId))
    {
    case LANG_RUSSIAN:
        return L"RU";

    case LANG_ENGLISH:
        return L"EN";

    default:
        return L"EN";
    }
}

// --------------------------------------------------
// DRAW BADGE
// --------------------------------------------------

void DrawBadge(HDC hdc)
{
    Graphics graphics(hdc);

    graphics.SetSmoothingMode(SmoothingModeAntiAlias);
    graphics.SetTextRenderingHint(TextRenderingHintAntiAliasGridFit);

    // Transparent background color key: magenta.
    graphics.Clear(Color(255, 255, 0, 255));

    // Keep the entire shape safely inside the window.
    RectF rect(
        1.0f,
        1.0f,
        static_cast<REAL>(BADGE_WIDTH - 3),
        static_cast<REAL>(BADGE_HEIGHT - 3)
    );

    SolidBrush background(Color(255, 36, 42, 51));
    SolidBrush textBrush(Color(255, 255, 255, 255));

    Pen border(Color(255, 70, 81, 94), 1.0f);

    // Rounded rectangle.
    GraphicsPath path;

    const REAL radius = 4.0f;
    const REAL diameter = radius * 2.0f;

    path.AddArc(
        rect.X,
        rect.Y,
        diameter,
        diameter,
        180.0f,
        90.0f
    );

    path.AddArc(
        rect.GetRight() - diameter,
        rect.Y,
        diameter,
        diameter,
        270.0f,
        90.0f
    );

    path.AddArc(
        rect.GetRight() - diameter,
        rect.GetBottom() - diameter,
        diameter,
        diameter,
        0.0f,
        90.0f
    );

    path.AddArc(
        rect.X,
        rect.GetBottom() - diameter,
        diameter,
        diameter,
        90.0f,
        90.0f
    );

    path.CloseFigure();

    graphics.FillPath(&background, &path);
    graphics.DrawPath(&border, &path);

    // Font.
    FontFamily family(L"Segoe UI");

    Font font(
        &family,
        11.0f,
        FontStyleBold,
        UnitPixel
    );

    StringFormat format;

    format.SetAlignment(StringAlignmentCenter);
    format.SetLineAlignment(StringAlignmentCenter);

    RectF textRect(
        0.0f,
        0.0f,
        static_cast<REAL>(BADGE_WIDTH),
        static_cast<REAL>(BADGE_HEIGHT)
    );

    graphics.DrawString(
        g_currentText.c_str(),
        -1,
        &font,
        textRect,
        &format,
        &textBrush
    );
}

// --------------------------------------------------
// UPDATE POSITION AND CONTENT
// --------------------------------------------------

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

    // Keep badge inside the current monitor work area.
    HMONITOR monitor = MonitorFromPoint(
        cursor,
        MONITOR_DEFAULTTONEAREST
    );

    MONITORINFO monitorInfo{};
    monitorInfo.cbSize = sizeof(MONITORINFO);

    if (GetMonitorInfo(monitor, &monitorInfo))
    {
        const RECT& area = monitorInfo.rcWork;

        int minX = static_cast<int>(area.left);
        int minY = static_cast<int>(area.top);

        int maxX = static_cast<int>(area.right) - BADGE_WIDTH;
        int maxY = static_cast<int>(area.bottom) - BADGE_HEIGHT;

        if (maxX < minX)
            maxX = minX;

        if (maxY < minY)
            maxY = minY;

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
        SWP_NOACTIVATE | SWP_SHOWWINDOW
    );

    HDC hdc = GetDC(g_window);

    if (hdc)
    {
        DrawBadge(hdc);
        ReleaseDC(g_window, hdc);
    }
}

// --------------------------------------------------
// WINDOW PROCEDURE
// --------------------------------------------------

LRESULT CALLBACK WindowProc(
    HWND hwnd,
    UINT message,
    WPARAM wParam,
    LPARAM lParam
)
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

            ShowWindow(
                hwnd,
                g_visible ? SW_SHOW : SW_HIDE
            );

            if (g_visible)
                UpdateIndicator();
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

    return DefWindowProc(
        hwnd,
        message,
        wParam,
        lParam
    );
}

// --------------------------------------------------
// APPLICATION ENTRY POINT
// --------------------------------------------------

int WINAPI wWinMain(
    HINSTANCE hInstance,
    HINSTANCE,
    PWSTR,
    int
)
{
    GdiplusStartupInput gdiplusStartupInput;

    if (GdiplusStartup(
        &g_gdiplusToken,
        &gdiplusStartupInput,
        nullptr
    ) != Ok)
    {
        return 1;
    }

    const wchar_t CLASS_NAME[] = L"CursorLangWindow";

    WNDCLASS wc{};

    wc.lpfnWndProc = WindowProc;
    wc.hInstance = hInstance;
    wc.lpszClassName = CLASS_NAME;

    if (!RegisterClass(&wc))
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

        0,
        0,
        BADGE_WIDTH,
        BADGE_HEIGHT,

        nullptr,
        nullptr,
        hInstance,
        nullptr
    );

    if (!g_window)
    {
        GdiplusShutdown(g_gdiplusToken);
        return 1;
    }

    // Magenta color key makes the background transparent.
    SetLayeredWindowAttributes(
        g_window,
        RGB(255, 0, 255),
        0,
        LWA_COLORKEY
    );

    // Ctrl + Alt + Q toggles visibility.
    if (!RegisterHotKey(
        g_window,
        HOTKEY_ID,
        MOD_CONTROL | MOD_ALT,
        'Q'
    ))
    {
        DestroyWindow(g_window);
        GdiplusShutdown(g_gdiplusToken);
        return 1;
    }

    SetTimer(
        g_window,
        TIMER_ID,
        TIMER_INTERVAL,
        nullptr
    );

    ShowWindow(g_window, SW_SHOWNOACTIVATE);

    UpdateIndicator();

    MSG msg{};

    while (GetMessage(&msg, nullptr, 0, 0) > 0)
    {
        TranslateMessage(&msg);
        DispatchMessage(&msg);
    }

    GdiplusShutdown(g_gdiplusToken);

    return 0;
}
