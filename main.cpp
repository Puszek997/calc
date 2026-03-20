#include <windows.h>
#include <string>
#include <sstream>
#include <cmath>
#include <iomanip>
#include "resource.h"

#define IDC_DISPLAY   1000
#define IDC_BTN_BASE  2000

struct Button { const wchar_t* label; int col, row, span; COLORREF bg; };

static Button g_buttons[] = {
    { L"C",      0, 0, 1, RGB(180, 80, 80) },
    { L"+/-",   1, 0, 1, RGB(90,100,110) },
    { L"%",      2, 0, 1, RGB(90,100,110) },
    { L"/",   3, 0, 1, RGB(255,149, 10) },

    { L"7",      0, 1, 1, RGB(55, 65, 75) },
    { L"8",      1, 1, 1, RGB(55, 65, 75) },
    { L"9",      2, 1, 1, RGB(55, 65, 75) },
    { L"*",   3, 1, 1, RGB(255,149, 10) },

    { L"4",      0, 2, 1, RGB(55, 65, 75) },
    { L"5",      1, 2, 1, RGB(55, 65, 75) },
    { L"6",      2, 2, 1, RGB(55, 65, 75) },
    { L"-", 3, 2, 1, RGB(255,149, 10) },

    { L"1",      0, 3, 1, RGB(55, 65, 75) },
    { L"2",      1, 3, 1, RGB(55, 65, 75) },
    { L"3",      2, 3, 1, RGB(55, 65, 75) },
    { L"+",      3, 3, 1, RGB(255,149, 10) },

    { L"0",      0, 4, 2, RGB(55, 65, 75) },
    { L".",      2, 4, 1, RGB(55, 65, 75) },
    { L"=",      3, 4, 1, RGB(255,149, 10) },
};
static const int BTN_COUNT = (int)(sizeof(g_buttons) / sizeof(g_buttons[0]));

struct Layout {
    int margin, gap;
    int dispX, dispY, dispW, dispH;
    int dispFontH;
    int cellW, cellH;

    RECT BtnRect(int i) const {
        Button& b = g_buttons[i];
        int gridTop = dispY + dispH + margin;
        int x = dispX + b.col * (cellW + gap);
        int y = gridTop + b.row * (cellH + gap);
        int w = cellW * b.span + gap * (b.span - 1);
        return { x, y, x + w, y + cellH };
    }

    int BtnFontH() const {
        return max(10, cellH * 38 / 100);
    }
};

static Layout ComputeLayout(int cw, int ch) {
    Layout L;
    L.margin = max(8, cw / 30);
    L.gap = max(3, cw / 70);
    L.dispX = L.margin;
    L.dispY = L.margin;
    L.dispW = cw - 2 * L.margin;
    L.dispH = max(40, ch / 5);
    L.dispFontH = max(16, L.dispH * 55 / 100);

    int gridH = ch - (L.dispY + L.dispH + L.margin) - L.margin;
    L.cellW = (L.dispW - (4 - 1) * L.gap) / 4;
    L.cellH = (gridH - (5 - 1) * L.gap) / 5;
    return L;
}

static std::wstring g_display = L"0";
static double       g_operand = 0.0;
static wchar_t      g_op = 0;
static bool         g_newInput = true;
static bool         g_hasOp = false;
static bool         g_topmost = false;

static HFONT g_fontBtn = nullptr;
static HFONT g_fontDisp = nullptr;

static void RecreateFont(HFONT& hf, int height, int weight, const wchar_t* face) {
    if (hf) { DeleteObject(hf); hf = nullptr; }
    hf = CreateFontW(height, 0, 0, 0, weight, FALSE, FALSE, FALSE,
        DEFAULT_CHARSET, OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS,
        CLEARTYPE_QUALITY, DEFAULT_PITCH, face);
}

static std::wstring FormatNumber(double v) {
    std::wostringstream ss;
    ss << std::setprecision(12) << v;
    std::wstring s = ss.str();
    if (s.find(L'.') != std::wstring::npos) {
        while (s.back() == L'0') s.pop_back();
        if (s.back() == L'.') s.pop_back();
    }
    return s.empty() ? L"0" : s;
}

static double DisplayValue() {
    try { return std::stod(g_display); }
    catch (...) { return 0.0; }
}

static void UpdateDisplay(HWND hwnd) {
    SetDlgItemTextW(hwnd, IDC_DISPLAY, g_display.c_str());
}

static void Evaluate(HWND hwnd) {
    if (!g_hasOp) return;
    double rhs = DisplayValue(), result = 0.0;
    switch (g_op) {
    case L'+':      result = g_operand + rhs; break;
    case L'\x2212': result = g_operand - rhs; break;
    case L'\xD7':   result = g_operand * rhs; break;
    case L'\xF7':
        if (rhs == 0.0) {
            g_display = L"Error";
            g_hasOp = false; g_newInput = true;
            UpdateDisplay(hwnd); return;
        }
        result = g_operand / rhs; break;
    }
    g_display = FormatNumber(result);
    g_hasOp = false;
    g_newInput = true;
    UpdateDisplay(hwnd);
}

static void HandleButton(HWND hwnd, const wchar_t* label) {
    wchar_t c = label[0];

    if (c >= L'0' && c <= L'9') {
        if (g_newInput || g_display == L"0") { g_display = std::wstring(1, c); g_newInput = false; }
        else if (g_display.size() < 14) { g_display += c; }
        UpdateDisplay(hwnd); return;
    }
    if (c == L'.') {
        if (g_newInput) { g_display = L"0."; g_newInput = false; }
        else if (g_display.find(L'.') == std::wstring::npos) g_display += L'.';
        UpdateDisplay(hwnd); return;
    }
    if (c == L'C') { g_display = L"0"; g_operand = 0; g_op = 0; g_newInput = true; g_hasOp = false; UpdateDisplay(hwnd); return; }
    if (c == L'\xB1') { g_display = FormatNumber(-DisplayValue()); UpdateDisplay(hwnd); return; }
    if (c == L'%') { g_display = FormatNumber(DisplayValue() / 100.0); g_newInput = true; UpdateDisplay(hwnd); return; }
    if (c == L'=') { Evaluate(hwnd); return; }

    if (!g_newInput && g_hasOp) Evaluate(hwnd);
    g_operand = DisplayValue();
    g_op = c;
    g_hasOp = true;
    g_newInput = true;
}

static void RelayoutChildren(HWND hwnd) {
    RECT cr; GetClientRect(hwnd, &cr);
    int cw = cr.right, ch = cr.bottom;
    if (cw <= 0 || ch <= 0) return;

    Layout L = ComputeLayout(cw, ch);

    RecreateFont(g_fontDisp, L.dispFontH, FW_LIGHT, L"Segoe UI");
    RecreateFont(g_fontBtn, L.BtnFontH(), FW_NORMAL, L"Segoe UI");

    HWND hDisp = GetDlgItem(hwnd, IDC_DISPLAY);
    SetWindowPos(hDisp, nullptr,
        L.dispX, L.dispY, L.dispW, L.dispH,
        SWP_NOZORDER | SWP_NOACTIVATE);
    SendMessageW(hDisp, WM_SETFONT, (WPARAM)g_fontDisp, TRUE);
    InvalidateRect(hDisp, nullptr, TRUE);

    HDWP hdwp = BeginDeferWindowPos(BTN_COUNT);
    for (int i = 0; i < BTN_COUNT; i++) {
        HWND hBtn = GetDlgItem(hwnd, IDC_BTN_BASE + i);
        RECT r = L.BtnRect(i);
        hdwp = DeferWindowPos(hdwp, hBtn, nullptr,
            r.left, r.top, r.right - r.left, r.bottom - r.top,
            SWP_NOZORDER | SWP_NOACTIVATE);
    }
    EndDeferWindowPos(hdwp);

    for (int i = 0; i < BTN_COUNT; i++) {
        HWND hBtn = GetDlgItem(hwnd, IDC_BTN_BASE + i);
        SendMessageW(hBtn, WM_SETFONT, (WPARAM)g_fontBtn, FALSE);
        InvalidateRect(hBtn, nullptr, TRUE);
    }

    InvalidateRect(hwnd, nullptr, TRUE);
    UpdateWindow(hwnd);
}

static void CopyToClipboard(HWND hwnd) {
    if (!OpenClipboard(hwnd)) return;
    EmptyClipboard();
    size_t bytes = (g_display.size() + 1) * sizeof(wchar_t);
    HGLOBAL hg = GlobalAlloc(GMEM_MOVEABLE, bytes);
    if (hg) {
        memcpy(GlobalLock(hg), g_display.c_str(), bytes);
        GlobalUnlock(hg);
        SetClipboardData(CF_UNICODETEXT, hg);
    }
    CloseClipboard();
}

static void PasteFromClipboard(HWND hwnd) {
    if (!OpenClipboard(hwnd)) return;
    HGLOBAL hg = GetClipboardData(CF_UNICODETEXT);
    if (hg) {
        const wchar_t* p = (const wchar_t*)GlobalLock(hg);
        if (p) {
            std::wstring s(p);
            bool valid = !s.empty();
            for (wchar_t ch : s)
                if (!iswdigit(ch) && ch != L'.' && ch != L'-') { valid = false; break; }
            if (valid) { g_display = s; g_newInput = true; UpdateDisplay(hwnd); }
            GlobalUnlock(hg);
        }
    }
    CloseClipboard();
}

static LRESULT CALLBACK WndProc(HWND hwnd, UINT msg, WPARAM wParam, LPARAM lParam) {
    switch (msg) {
    case WM_CREATE: {
        CreateWindowExW(0, L"STATIC", L"0",
            WS_CHILD | WS_VISIBLE | SS_RIGHT | SS_CENTERIMAGE,
            0, 0, 10, 10,
            hwnd, (HMENU)(INT_PTR)IDC_DISPLAY, nullptr, nullptr);

        for (int i = 0; i < BTN_COUNT; i++)
            CreateWindowExW(0, L"BUTTON", g_buttons[i].label,
                WS_CHILD | WS_VISIBLE | BS_PUSHBUTTON | BS_OWNERDRAW,
                0, 0, 10, 10,
                hwnd, (HMENU)(INT_PTR)(IDC_BTN_BASE + i), nullptr, nullptr);
        return 0;
    }

    case WM_SIZE:
        if (wParam != SIZE_MINIMIZED)
            RelayoutChildren(hwnd);
        return 0;

    case WM_GETMINMAXINFO: {
        MINMAXINFO* mm = (MINMAXINFO*)lParam;
        RECT wr = { 0, 0, 220, 320 };
        AdjustWindowRectEx(&wr,
            (DWORD)GetWindowLongW(hwnd, GWL_STYLE), TRUE,
            (DWORD)GetWindowLongW(hwnd, GWL_EXSTYLE));
        mm->ptMinTrackSize = { wr.right - wr.left, wr.bottom - wr.top };
        return 0;
    }
    case WM_ERASEBKGND: {
        HDC hdc = (HDC)wParam;
        RECT rc; GetClientRect(hwnd, &rc);
        HBRUSH br = CreateSolidBrush(RGB(28, 28, 30));
        FillRect(hdc, &rc, br);
        DeleteObject(br);
        return 1;
    }

    case WM_CTLCOLORSTATIC: {
        HDC hdc = (HDC)wParam;
        SetBkColor(hdc, RGB(28, 28, 30));
        SetTextColor(hdc, RGB(255, 255, 255));
        static HBRUSH hbr = CreateSolidBrush(RGB(28, 28, 30));
        return (LRESULT)hbr;
    }

    case WM_DRAWITEM: {
        DRAWITEMSTRUCT* dis = (DRAWITEMSTRUCT*)lParam;
        int idx = dis->CtlID - IDC_BTN_BASE;
        if (idx < 0 || idx >= BTN_COUNT) break;

        HDC      hdc = dis->hDC;
        RECT     rc = dis->rcItem;
        COLORREF bg = g_buttons[idx].bg;
        if (dis->itemState & ODS_SELECTED)
            bg = RGB(GetRValue(bg) * 7 / 10, GetGValue(bg) * 7 / 10, GetBValue(bg) * 7 / 10);

        int rr = min(rc.right - rc.left, rc.bottom - rc.top) / 5;
        HRGN rgn = CreateRoundRectRgn(0, 0,
            rc.right - rc.left + 1, rc.bottom - rc.top + 1, rr, rr);
        SelectClipRgn(hdc, rgn);
        DeleteObject(rgn);

        HBRUSH br = CreateSolidBrush(bg);
        FillRect(hdc, &rc, br);
        DeleteObject(br);

        if (g_fontBtn) SelectObject(hdc, g_fontBtn);
        SetBkMode(hdc, TRANSPARENT);
        SetTextColor(hdc, RGB(255, 255, 255));
        DrawTextW(hdc, g_buttons[idx].label, -1, &rc,
            DT_CENTER | DT_VCENTER | DT_SINGLELINE);

        SelectClipRgn(hdc, nullptr);
        return TRUE;
    }
    case WM_COMMAND: {
        int id = LOWORD(wParam);

        if (id >= IDC_BTN_BASE && id < IDC_BTN_BASE + BTN_COUNT) {
            HandleButton(hwnd, g_buttons[id - IDC_BTN_BASE].label);
            return 0;
        }

        switch (id) {
        case ID_FILE_COPY:
            CopyToClipboard(hwnd);
            break;
        case ID_FILE_PASTE:
            PasteFromClipboard(hwnd);
            break;
        case ID_FILE_EXIT:
            DestroyWindow(hwnd);
            break;
        case ID_EDIT_CLEAR:
            HandleButton(hwnd, L"C");
            break;
        case ID_EDIT_CLEARHISTORY:
            g_display = L"0"; g_operand = 0; g_op = 0;
            g_newInput = true; g_hasOp = false;
            UpdateDisplay(hwnd);
            break;
        case ID_EDIT_BACKSPACE:
            if (!g_newInput && g_display.size() > 1) { g_display.pop_back(); UpdateDisplay(hwnd); }
            else { g_display = L"0"; g_newInput = true; UpdateDisplay(hwnd); }
            break;
        case ID_VIEW_TOPMOST: {
            g_topmost = !g_topmost;
            SetWindowPos(hwnd, g_topmost ? HWND_TOPMOST : HWND_NOTOPMOST,
                0, 0, 0, 0, SWP_NOMOVE | SWP_NOSIZE);
            HMENU hm = GetMenu(hwnd);
            HMENU hView = GetSubMenu(hm, 2);
            CheckMenuItem(hView, ID_VIEW_TOPMOST,
                MF_BYCOMMAND | (g_topmost ? MF_CHECKED : MF_UNCHECKED));
            break;
        }
        case ID_HELP_KEYS:
            MessageBoxW(hwnd,
                L"Keyboard shortcuts:\n\n"
                L"  0–9       Digits\n"
                L"  + - * /   Operators\n"
                L"  Enter     Calculate (=)\n"
                L"  Backspace Delete digit\n"
                L"  Esc       Clear\n"
                L"  .         Decimal point\n"
                L"  %         Percent\n"
                L"  Ctrl+C    Copy result\n"
                L"  Ctrl+V    Paste number",
                L"Keyboard Shortcuts", MB_OK | MB_ICONINFORMATION);
            break;
        case ID_HELP_ABOUT:
            MessageBoxW(hwnd,
                L"WinAPI Calculator\nVersion 1.0\n\n"
                L"A resizable Win32 calculator.",
                L"About", MB_OK | MB_ICONINFORMATION);
            break;
        }
        return 0;
    }
    case WM_KEYDOWN:
        if (wParam >= '0' && wParam <= '9') {
            wchar_t s[2] = { (wchar_t)wParam, 0 };
            HandleButton(hwnd, s);
        }
        else if (wParam == VK_RETURN) HandleButton(hwnd, L"=");
        else if (wParam == VK_ESCAPE)  HandleButton(hwnd, L"C");
        else if (wParam == VK_BACK) {
            if (!g_newInput && g_display.size() > 1) { g_display.pop_back(); UpdateDisplay(hwnd); }
            else { g_display = L"0"; g_newInput = true; UpdateDisplay(hwnd); }
        }
        else if (wParam == 'C' && (GetKeyState(VK_CONTROL) & 0x8000))
            CopyToClipboard(hwnd);
        else if (wParam == 'V' && (GetKeyState(VK_CONTROL) & 0x8000))
            PasteFromClipboard(hwnd);
        return 0;

    case WM_CHAR: {
        wchar_t c = (wchar_t)wParam;
        if (c == L'+') HandleButton(hwnd, L"+");
        else if (c == L'-') HandleButton(hwnd, L"\x2212");
        else if (c == L'*') HandleButton(hwnd, L"\xD7");
        else if (c == L'/') HandleButton(hwnd, L"\xF7");
        else if (c == L'=') HandleButton(hwnd, L"=");
        else if (c == L'.') HandleButton(hwnd, L".");
        else if (c == L'%') HandleButton(hwnd, L"%");
        return 0;
    }
    case WM_DESTROY:
        if (g_fontBtn) { DeleteObject(g_fontBtn);  g_fontBtn = nullptr; }
        if (g_fontDisp) { DeleteObject(g_fontDisp); g_fontDisp = nullptr; }
        PostQuitMessage(0);
        return 0;
    }
    return DefWindowProcW(hwnd, msg, wParam, lParam);
}

int WINAPI wWinMain(HINSTANCE hInst, HINSTANCE, LPWSTR, int nCmdShow) {
    WNDCLASSEXW wc = {};
    wc.cbSize = sizeof(wc);
    wc.lpfnWndProc = WndProc;
    wc.hInstance = hInst;
    wc.lpszClassName = L"WinCalc";
    wc.hCursor = LoadCursor(nullptr, IDC_ARROW);
    wc.hIcon = LoadIcon(nullptr, IDI_APPLICATION);
    RegisterClassExW(&wc);

    RECT wr = { 0, 0, 290, 430 };
    DWORD style = WS_OVERLAPPEDWINDOW;
    AdjustWindowRectEx(&wr, style, TRUE, 0);

    int sx = GetSystemMetrics(SM_CXSCREEN);
    int sy = GetSystemMetrics(SM_CYSCREEN);
    int ww = wr.right - wr.left, wh = wr.bottom - wr.top;

    HWND hwnd = CreateWindowExW(0, L"WinCalc", L"Calculator",
        style,
        (sx - ww) / 2, (sy - wh) / 2, ww, wh,
        nullptr,
        LoadMenuW(hInst, MAKEINTRESOURCEW(IDR_MAINMENU)),
        hInst, nullptr);

    ShowWindow(hwnd, nCmdShow);
    UpdateWindow(hwnd);

    MSG msg;
    while (GetMessageW(&msg, nullptr, 0, 0)) {
        TranslateMessage(&msg);
        DispatchMessageW(&msg);
    }
    return (int)msg.wParam;
}
