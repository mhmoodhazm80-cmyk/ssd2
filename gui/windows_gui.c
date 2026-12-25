/*
 * Genius SSD Lab v2.0 — Native Windows Win32 GUI (Admin Manifest Required)
 * 5-second countdown splash greeting + hot-plug SSD monitor + 16 MiB fast rewrite.
 */
#define _WIN32_WINNT 0x0601
#define UNICODE
#define _UNICODE

#include <windows.h>
#include <commctrl.h>
#include <stdio.h>
#include <wchar.h>
#include "../core/genius_core.h"

#define ID_COMBO_DRIVES  101
#define ID_BTN_REFRESH   102
#define ID_BTN_ANALYZE   103
#define ID_BTN_REPAIR    104
#define ID_BTN_REWRITE   105
#define ID_BTN_PARTITION 106
#define ID_EDIT_LOG      107
#define ID_PROGRESS      108
#define TIMER_SPLASH     201
#define TIMER_HOTPLUG    202

static HWND g_combo, g_log, g_prog, g_status;
static GeniusDriveInfo g_drives[GENIUS_MAX_DRIVES];
static int g_drive_count = 0;
static int g_splash_active = 1;
static int g_splash_ticks = 0;
static const wchar_t *GREETING_TEXT = L"\u0645\u0631\u062D\u0628\u0627\u064B \u0628\u0643 \u062C\u064A\u0646\u0633 (\u0645/\u0627\u062D\u0645\u062F \u0634\u0631\u064A\u0641) \u0641 \u0639\u0627\u0644\u0645 \u0628\u062A\u0627\u0639\u0643";
static const wchar_t *COUNTDOWN_PREFIX = L"\u0633\u064A\u062A\u0645 \u0641\u062A\u062D \u0639\u0627\u0644\u0645\u0643 \u062E\u0644\u0627\u0644";

static void append_log_w(const char *utf8) {
    if (!g_log || !utf8) return;
    wchar_t wbuf[1024];
    MultiByteToWideChar(CP_UTF8, 0, utf8, -1, wbuf, 1018);
    wbuf[1018] = L'\0';
    wcsncat(wbuf, L"\r\n", 1023 - wcslen(wbuf));
    int len = GetWindowTextLengthW(g_log);
    SendMessageW(g_log, EM_SETSEL, len, len);
    SendMessageW(g_log, EM_REPLACESEL, FALSE, (LPARAM)wbuf);
}

static void gui_log_cb(const char *line, void *ud) { (void)ud; append_log_w(line); }
static void gui_prog_cb(int pct, const char *status, void *ud) {
    (void)ud;
    if (g_prog) SendMessageW(g_prog, PBM_SETPOS, pct, 0);
    if (g_status && status) {
        wchar_t w[256];
        MultiByteToWideChar(CP_UTF8, 0, status, -1, w, 255);
        SetWindowTextW(g_status, w);
    }
}

static void refresh_drives(int announce_new) {
    int prev = g_drive_count;
    g_drive_count = genius_enumerate_drives(g_drives, GENIUS_MAX_DRIVES);
    if (announce_new && g_drive_count == prev) return;
    SendMessageW(g_combo, CB_RESETCONTENT, 0, 0);
    for (int i = 0; i < g_drive_count; i++) {
        char line[320];
        snprintf(line, sizeof(line), "Disk %d | %s | %.1f GB | %s%s",
                 g_drives[i].index, g_drives[i].model,
                 (double)g_drives[i].size_bytes / (1024.0 * 1024.0 * 1024.0),
                 g_drives[i].bus, g_drives[i].is_os_disk ? " [OS PROTECTED]" : "");
        wchar_t wline[320];
        MultiByteToWideChar(CP_UTF8, 0, line, -1, wline, 319);
        SendMessageW(g_combo, CB_ADDSTRING, 0, (LPARAM)wline);
    }
    if (g_drive_count > 1) SendMessageW(g_combo, CB_SETCURSEL, 1, 0);
    else if (g_drive_count > 0) SendMessageW(g_combo, CB_SETCURSEL, 0, 0);
    if (announce_new && g_drive_count > prev) {
        append_log_w("[HOT-PLUG] New SSD detected automatically!");
    }
}

static GeniusDriveInfo *selected_drive(void) {
    int sel = (int)SendMessageW(g_combo, CB_GETCURSEL, 0, 0);
    if (sel < 0 || sel >= g_drive_count) return NULL;
    return &g_drives[sel];
}

static void show_main_controls(int show) {
    int cmd = show ? SW_SHOW : SW_HIDE;
    ShowWindow(g_combo, cmd); ShowWindow(g_log, cmd);
    ShowWindow(g_prog, cmd);  ShowWindow(g_status, cmd);
    for (int id = ID_BTN_REFRESH; id <= ID_BTN_PARTITION; id++) {
        HWND h = GetDlgItem(GetParent(g_combo), id);
        if (h) ShowWindow(h, cmd);
    }
}

static LRESULT CALLBACK WndProc(HWND hwnd, UINT msg, WPARAM wp, LPARAM lp) {
    switch (msg) {
    case WM_CREATE: {
        INITCOMMONCONTROLSEX ic = { sizeof(ic), ICC_PROGRESS_CLASS };
        InitCommonControlsEx(&ic);
        g_combo = CreateWindowW(L"COMBOBOX", NULL, WS_CHILD | CBS_DROPDOWNLIST | WS_VSCROLL,
                                20, 20, 620, 220, hwnd, (HMENU)ID_COMBO_DRIVES, NULL, NULL);
        CreateWindowW(L"BUTTON", L"Refresh Drives", WS_CHILD | BS_PUSHBUTTON,
                      655, 18, 125, 28, hwnd, (HMENU)ID_BTN_REFRESH, NULL, NULL);
        CreateWindowW(L"BUTTON", L"Deep Analyze", WS_CHILD | BS_PUSHBUTTON,
                      20, 60, 175, 36, hwnd, (HMENU)ID_BTN_ANALYZE, NULL, NULL);
        CreateWindowW(L"BUTTON", L"Auto Repair (1134)", WS_CHILD | BS_PUSHBUTTON,
                      205, 60, 185, 36, hwnd, (HMENU)ID_BTN_REPAIR, NULL, NULL);
        CreateWindowW(L"BUTTON", L"Fast 16MB Rewrite", WS_CHILD | BS_PUSHBUTTON,
                      400, 60, 185, 36, hwnd, (HMENU)ID_BTN_REWRITE, NULL, NULL);
        CreateWindowW(L"BUTTON", L"Force GPT", WS_CHILD | BS_PUSHBUTTON,
                      595, 60, 185, 36, hwnd, (HMENU)ID_BTN_PARTITION, NULL, NULL);
        g_prog = CreateWindowW(PROGRESS_CLASSW, NULL, WS_CHILD | PBS_SMOOTH,
                               20, 108, 760, 22, hwnd, (HMENU)ID_PROGRESS, NULL, NULL);
        g_status = CreateWindowW(L"STATIC", L"Admin mode active. Connect an SSD...", WS_CHILD,
                                 20, 138, 760, 22, hwnd, NULL, NULL, NULL);
        g_log = CreateWindowW(L"EDIT", L"", WS_CHILD | WS_BORDER | WS_VSCROLL | ES_MULTILINE | ES_READONLY | ES_AUTOVSCROLL,
                              20, 168, 760, 310, hwnd, (HMENU)ID_EDIT_LOG, NULL, NULL);
        show_main_controls(0);
        SetTimer(hwnd, TIMER_SPLASH, 200, NULL);
        return 0;
    }
    case WM_TIMER:
        if (wp == TIMER_SPLASH && g_splash_active) {
            g_splash_ticks++;
            InvalidateRect(hwnd, NULL, TRUE);
            if (g_splash_ticks >= 25) { /* 25 * 200ms = 5 seconds */
                KillTimer(hwnd, TIMER_SPLASH);
                g_splash_active = 0;
                show_main_controls(1);
                InvalidateRect(hwnd, NULL, TRUE);
                refresh_drives(0);
                append_log_w("Genius SSD & Battery Lab v2.0 ready (Administrator Mode).");
                SetTimer(hwnd, TIMER_HOTPLUG, 2000, NULL);
            }
        } else if (wp == TIMER_HOTPLUG) {
            refresh_drives(1);
        }
        return 0;
    case WM_PAINT: {
        PAINTSTRUCT ps;
        HDC hdc = BeginPaint(hwnd, &ps);
        RECT rc; GetClientRect(hwnd, &rc);
        if (g_splash_active) {
            HBRUSH bg = CreateSolidBrush(RGB(10, 14, 20));
            FillRect(hdc, &rc, bg); DeleteObject(bg);
            SetBkMode(hdc, TRANSPARENT);
            int sec_left = 5 - (g_splash_ticks / 5);
            if (sec_left < 0) sec_left = 0;
            HFONT f1 = CreateFontW(26, 0, 0, 0, FW_BOLD, FALSE, FALSE, FALSE,
                                   ARABIC_CHARSET, OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS,
                                   CLEARTYPE_QUALITY, DEFAULT_PITCH, L"Segoe UI");
            SelectObject(hdc, f1);
            SetTextColor(hdc, RGB(241, 245, 249));
            RECT r1 = rc; r1.bottom = rc.bottom / 2 + 10;
            DrawTextW(hdc, GREETING_TEXT, -1, &r1, DT_CENTER | DT_BOTTOM | DT_SINGLELINE | DT_RTLREADING);
            DeleteObject(f1);

            HFONT f2 = CreateFontW(22, 0, 0, 0, FW_SEMIBOLD, FALSE, FALSE, FALSE,
                                   ARABIC_CHARSET, OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS,
                                   CLEARTYPE_QUALITY, DEFAULT_PITCH, L"Segoe UI");
            SelectObject(hdc, f2);
            SetTextColor(hdc, RGB(96, 165, 250));
            wchar_t cd[256];
            swprintf(cd, 255, L"%ls  %d", COUNTDOWN_PREFIX, sec_left);
            RECT r2 = rc; r2.top = rc.bottom / 2 + 25;
            DrawTextW(hdc, cd, -1, &r2, DT_CENTER | DT_TOP | DT_SINGLELINE | DT_RTLREADING);
            DeleteObject(f2);
        }
        EndPaint(hwnd, &ps);
        return 0;
    }
    case WM_COMMAND: {
        GeniusDriveInfo *d = selected_drive();
        switch (LOWORD(wp)) {
        case ID_BTN_REFRESH: refresh_drives(0); break;
        case ID_BTN_ANALYZE: if (d) genius_analyze_drive(d, gui_log_cb, NULL); break;
        case ID_BTN_REPAIR:
            if (d && !d->is_os_disk &&
                MessageBoxW(hwnd, L"Start Auto-Repair pipeline? Target drive data will be erased.",
                            L"Genius Lab v2.0", MB_YESNO | MB_ICONWARNING) == IDYES) {
                genius_auto_repair_drive(d, "scripts", 0, gui_log_cb, gui_prog_cb, NULL);
            }
            break;
        case ID_BTN_REWRITE:
            if (d && !d->is_os_disk &&
                MessageBoxW(hwnd, L"Run FAST 16 MiB full 0x00 rewrite on target drive?",
                            L"Genius Lab v2.0", MB_YESNO | MB_ICONWARNING) == IDYES) {
                genius_full_rewrite(d, 0x00, 0, 128, gui_log_cb, gui_prog_cb, NULL);
            }
            break;
        case ID_BTN_PARTITION:
            if (d && !d->is_os_disk) genius_force_partition(d, 1, gui_log_cb, NULL);
            break;
        }
        return 0;
    }
    case WM_DESTROY: PostQuitMessage(0); return 0;
    }
    return DefWindowProcW(hwnd, msg, wp, lp);
}

int WINAPI wWinMain(HINSTANCE hInst, HINSTANCE hPrev, LPWSTR cmdLine, int show) {
    (void)hPrev; (void)cmdLine;
    WNDCLASSW wc = {0};
    wc.lpfnWndProc = WndProc;
    wc.hInstance = hInst;
    wc.lpszClassName = L"GeniusSSDLabV2";
    wc.hbrBackground = (HBRUSH)(COLOR_WINDOW + 1);
    wc.hCursor = LoadCursor(NULL, IDC_ARROW);
    RegisterClassW(&wc);
    HWND hwnd = CreateWindowW(wc.lpszClassName, L"Genius SSD & Battery Lab v2.0",
                              WS_OVERLAPPEDWINDOW & ~WS_MAXIMIZEBOX,
                              CW_USEDEFAULT, CW_USEDEFAULT, 815, 540,
                              NULL, NULL, hInst, NULL);
    ShowWindow(hwnd, show); UpdateWindow(hwnd);
    MSG msg;
    while (GetMessageW(&msg, NULL, 0, 0)) { TranslateMessage(&msg); DispatchMessageW(&msg); }
    return 0;
}
