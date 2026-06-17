#ifdef _WIN32

#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>
#include <windowsx.h>
#ifdef max
#undef max
#endif
#ifdef min
#undef min
#endif
#include <string>
#include <vector>
#include <algorithm>
#include <cmath>
#include <cstdint>
#include <sstream>
#include "simulation_core.h"

namespace {

constexpr int ID_BTN_START = 101;
constexpr int ID_BTN_RESET = 102;
constexpr int ID_BTN_SPEED = 103;
constexpr UINT_PTR ID_TIMER = 1;

asn::SimulationEngine g_engine(42);
bool g_running = true;
double g_speedFactor = 1.0;
HFONT g_fontTitle = nullptr;
HFONT g_fontBody = nullptr;
HFONT g_fontSmall = nullptr;
HFONT g_fontMono = nullptr;
HWND g_btnStart = nullptr;
HWND g_btnReset = nullptr;
HWND g_btnSpeed = nullptr;
HWND g_scrollTracks = nullptr;
int g_tableScroll = 0;
int g_visibleTrackRows = 0;
int g_totalTrackRows = 0;
RECT g_tableInteractiveRc{0,0,0,0};

COLORREF rgb(int r, int g, int b) { return RGB(r, g, b); }

int maxInt(int a, int b) { return (a > b) ? a : b; }
int minInt(int a, int b) { return (a < b) ? a : b; }
int clampInt(int v, int lo, int hi) { return v < lo ? lo : (v > hi ? hi : v); }
HMENU MenuId(int id) { return reinterpret_cast<HMENU>(static_cast<INT_PTR>(id)); }

void FillRectColor(HDC hdc, const RECT& rc, COLORREF color) {
    HBRUSH brush = CreateSolidBrush(color);
    FillRect(hdc, &rc, brush);
    DeleteObject(brush);
}

void DrawCard(HDC hdc, const RECT& rc, COLORREF fill, COLORREF border) {
    HBRUSH brush = CreateSolidBrush(fill);
    HPEN pen = CreatePen(PS_SOLID, 1, border);
    HGDIOBJ oldBrush = SelectObject(hdc, brush);
    HGDIOBJ oldPen = SelectObject(hdc, pen);
    RoundRect(hdc, rc.left, rc.top, rc.right, rc.bottom, 18, 18);
    SelectObject(hdc, oldBrush);
    SelectObject(hdc, oldPen);
    DeleteObject(brush);
    DeleteObject(pen);
}

void DrawTextInRect(HDC hdc, const RECT& rc, const std::string& text, UINT format = DT_LEFT | DT_VCENTER | DT_SINGLELINE) {
    RECT tmp = rc;
    DrawTextA(hdc, text.c_str(), -1, &tmp, format);
}

COLORREF ThreatColor(const std::string& threat) {
    if (threat == "Critical") return rgb(255, 107, 107);
    if (threat == "High") return rgb(255, 165, 99);
    if (threat == "Medium") return rgb(255, 214, 102);
    return rgb(139, 233, 253);
}

COLORREF TypeColor(asn::PredictedType type) {
    switch (type) {
        case asn::PredictedType::Drone: return rgb(97, 218, 251);
        case asn::PredictedType::Jet: return rgb(255, 214, 102);
        case asn::PredictedType::Missile: return rgb(255, 122, 122);
        default: return rgb(182, 191, 210);
    }
}

std::string SpeedLabel() {
    std::ostringstream oss;
    oss << "Speed " << g_speedFactor << "x";
    return oss.str();
}

void UpdateButtonText() {
    SetWindowTextA(g_btnStart, g_running ? "Pause" : "Start");
    SetWindowTextA(g_btnSpeed, SpeedLabel().c_str());
}

void UpdateTrackScrollbar(HWND hwnd, int totalRows, int visibleRows) {
    g_totalTrackRows = totalRows;
    g_visibleTrackRows = maxInt(0, visibleRows);
    int maxScroll = maxInt(0, totalRows - visibleRows);
    if (g_tableScroll > maxScroll) g_tableScroll = maxScroll;

    if (g_scrollTracks) {
        SCROLLINFO si{};
        si.cbSize = sizeof(si);
        si.fMask = SIF_RANGE | SIF_PAGE | SIF_POS;
        si.nMin = 0;
        si.nMax = maxInt(0, totalRows - 1);
        si.nPage = maxInt(1, visibleRows);
        si.nPos = g_tableScroll;
        SetScrollInfo(g_scrollTracks, SB_CTL, &si, TRUE);
        EnableWindow(g_scrollTracks, totalRows > visibleRows);
        ShowWindow(g_scrollTracks, totalRows > visibleRows ? SW_SHOW : SW_HIDE);
    }
}

void ScrollTracks(HWND hwnd, int delta) {
    int maxScroll = maxInt(0, g_totalTrackRows - g_visibleTrackRows);
    int newPos = clampInt(g_tableScroll + delta, 0, maxScroll);
    if (newPos != g_tableScroll) {
        g_tableScroll = newPos;
        if (g_scrollTracks) {
            SCROLLINFO si{};
            si.cbSize = sizeof(si);
            si.fMask = SIF_POS;
            si.nPos = g_tableScroll;
            SetScrollInfo(g_scrollTracks, SB_CTL, &si, TRUE);
        }
        InvalidateRect(hwnd, nullptr, FALSE);
    }
}

void PositionTrackScrollbar(HWND hwnd) {
    if (!g_scrollTracks) return;
    RECT clientRc;
    GetClientRect(hwnd, &clientRc);
    int width = clientRc.right - clientRc.left;
    int height = clientRc.bottom - clientRc.top;
    RECT tableRc{width / 2 + 8, 188, width - 24, height - 170};
    int scrollW = 18;
    MoveWindow(g_scrollTracks, tableRc.right - scrollW - 8, tableRc.top + 46, scrollW, maxInt(60, tableRc.bottom - tableRc.top - 58), TRUE);
}

void DrawHeader(HDC hdc, int width) {
    RECT titleRc{24, 18, width - 24, 48};
    SelectObject(hdc, g_fontTitle);
    SetTextColor(hdc, rgb(244, 247, 255));
    SetBkMode(hdc, TRANSPARENT);
    DrawTextInRect(hdc, titleRc, "Air Surveillance Network - Live Simulation Dashboard");

    SelectObject(hdc, g_fontBody);
    RECT subRc{24, 52, width - 24, 78};
    SetTextColor(hdc, rgb(148, 161, 186));
    DrawTextInRect(hdc, subRc, "Object-oriented C++ implementation with classification, dual Dijkstra routing, and response management.");
}

void DrawStatCard(HDC hdc, const RECT& rc, const std::string& label, const std::string& value, COLORREF accent) {
    DrawCard(hdc, rc, rgb(22, 29, 43), rgb(38, 47, 66));
    RECT line{rc.left + 10, rc.top + 10, rc.left + 18, rc.bottom - 10};
    FillRectColor(hdc, line, accent);

    SelectObject(hdc, g_fontSmall);
    SetTextColor(hdc, rgb(139, 152, 178));
    RECT labelRc{rc.left + 28, rc.top + 12, rc.right - 12, rc.top + 30};
    DrawTextInRect(hdc, labelRc, label);

    SelectObject(hdc, g_fontTitle);
    SetTextColor(hdc, rgb(245, 248, 255));
    RECT valueRc{rc.left + 28, rc.top + 28, rc.right - 12, rc.bottom - 12};
    DrawTextInRect(hdc, valueRc, value);
}

void DrawRadar(HDC hdc, const RECT& rc, const asn::Snapshot& s) {
    DrawCard(hdc, rc, rgb(18, 24, 36), rgb(36, 44, 62));
    SelectObject(hdc, g_fontBody);
    SetTextColor(hdc, rgb(240, 245, 255));
    RECT title{rc.left + 18, rc.top + 12, rc.right - 18, rc.top + 34};
    DrawTextInRect(hdc, title, "Radar View");

    RECT inner{rc.left + 18, rc.top + 48, rc.right - 18, rc.bottom - 18};
    FillRectColor(hdc, inner, rgb(12, 18, 28));

    int cx = (inner.left + inner.right) / 2;
    int cy = (inner.top + inner.bottom) / 2;
    int radius = minInt(inner.right - inner.left, inner.bottom - inner.top) / 2 - 18;

    HPEN gridPen = CreatePen(PS_SOLID, 1, rgb(44, 62, 87));
    HGDIOBJ oldPen = SelectObject(hdc, gridPen);
    HGDIOBJ oldBrush = SelectObject(hdc, GetStockObject(NULL_BRUSH));
    for (int i = 1; i <= 4; ++i) {
        int r = radius * i / 4;
        Ellipse(hdc, cx - r, cy - r, cx + r, cy + r);
    }
    MoveToEx(hdc, cx - radius, cy, nullptr); LineTo(hdc, cx + radius, cy);
    MoveToEx(hdc, cx, cy - radius, nullptr); LineTo(hdc, cx, cy + radius);
    SelectObject(hdc, oldPen);
    DeleteObject(gridPen);

    HPEN sweepPen = CreatePen(PS_SOLID, 2, rgb(67, 243, 154));
    oldPen = SelectObject(hdc, sweepPen);
    double angle = std::fmod(s.timeSec * 12.0, 360.0) * asn::kPi / 180.0;
    int sx = cx + static_cast<int>(std::cos(angle) * radius);
    int sy = cy - static_cast<int>(std::sin(angle) * radius);
    MoveToEx(hdc, cx, cy, nullptr); LineTo(hdc, sx, sy);
    SelectObject(hdc, oldPen);
    DeleteObject(sweepPen);

    for (const auto& blip : s.blips) {
        int x = cx + static_cast<int>(blip.x * radius);
        int y = cy + static_cast<int>(blip.y * radius);
        COLORREF color = TypeColor(blip.predicted);
        HBRUSH brush = CreateSolidBrush(color);
        oldBrush = SelectObject(hdc, brush);
        oldPen = SelectObject(hdc, GetStockObject(NULL_PEN));
        Ellipse(hdc, x - 6, y - 6, x + 6, y + 6);
        SelectObject(hdc, oldBrush);
        SelectObject(hdc, oldPen);
        DeleteObject(brush);

        SelectObject(hdc, g_fontSmall);
        SetTextColor(hdc, rgb(226, 232, 245));
        RECT textRc{x + 8, y - 10, x + 44, y + 10};
        DrawTextInRect(hdc, textRc, std::to_string(blip.id));
    }

    SelectObject(hdc, g_fontSmall);
    SetTextColor(hdc, rgb(120, 135, 160));
    RECT foot{inner.left + 12, inner.bottom - 24, inner.right - 12, inner.bottom - 6};
    DrawTextInRect(hdc, foot, "Green sweep = active scan   Blue = drone   Gold = jet   Red = missile");
}

void DrawTracksTable(HDC hdc, const RECT& rc, const asn::Snapshot& s) {
    DrawCard(hdc, rc, rgb(18, 24, 36), rgb(36, 44, 62));
    SelectObject(hdc, g_fontBody);
    SetTextColor(hdc, rgb(240, 245, 255));
    RECT title{rc.left + 18, rc.top + 12, rc.right - 18, rc.top + 34};
    DrawTextInRect(hdc, title, "Track Table");

    RECT table{rc.left + 12, rc.top + 46, rc.right - 12, rc.bottom - 12};
    FillRectColor(hdc, table, rgb(13, 19, 29));

    int scrollW = 18;
    RECT scrollLane{table.right - scrollW - 4, table.top + 6, table.right - 4, table.bottom - 6};
    FillRectColor(hdc, scrollLane, rgb(9, 14, 22));

    RECT bodyClip{table.left + 2, table.top + 2, scrollLane.left - 6, table.bottom - 2};
    g_tableInteractiveRc = bodyClip;

    std::vector<int> colW{56, 90, 74, 86, 82, 64, 72, 86, 148};
    std::vector<std::string> headers{"ID", "Type", "Conf", "Distance", "Altitude", "ETA", "Threat", "Status", "Response"};

    int x = table.left + 8;
    int y = table.top + 8;
    SelectObject(hdc, g_fontSmall);
    SetTextColor(hdc, rgb(128, 142, 169));
    for (size_t i = 0; i < headers.size(); ++i) {
        RECT cell{x, y, x + colW[i], y + 24};
        DrawTextInRect(hdc, cell, headers[i]);
        x += colW[i];
    }

    y += 26;
    int rowHeight = 26;
    int maxRows = maxInt(0, (table.bottom - y - 8) / rowHeight);
    UpdateTrackScrollbar(WindowFromDC(hdc), static_cast<int>(s.rows.size()), maxRows);

    int startRow = minInt(g_tableScroll, maxInt(0, static_cast<int>(s.rows.size()) - maxRows));
    int count = minInt(maxRows, static_cast<int>(s.rows.size()) - startRow);

    HRGN clipRgn = CreateRectRgn(bodyClip.left, y, bodyClip.right, bodyClip.bottom);
    SelectClipRgn(hdc, clipRgn);

    for (int i = 0; i < count; ++i) {
        RECT rowRc{table.left + 6, y + i * rowHeight, scrollLane.left - 8, y + i * rowHeight + 24};
        FillRectColor(hdc, rowRc, (startRow + i) % 2 == 0 ? rgb(16, 22, 33) : rgb(11, 17, 27));

        const auto& row = s.rows[startRow + i];
        std::vector<std::string> vals{row.id, row.predictedType, row.confidence, row.distance, row.altitude, row.eta, row.threat, row.status, row.route};
        x = table.left + 8;
        for (size_t c = 0; c < vals.size(); ++c) {
            SetTextColor(hdc, c == 6 ? ThreatColor(row.threat) : rgb(231, 236, 245));
            RECT cell{x, rowRc.top + 4, x + colW[c], rowRc.bottom};
            DrawTextInRect(hdc, cell, vals[c]);
            x += colW[c];
        }
    }

    SelectClipRgn(hdc, nullptr);
    DeleteObject(clipRgn);

    if (g_totalTrackRows > g_visibleTrackRows && g_visibleTrackRows > 0) {
        SelectObject(hdc, g_fontSmall);
        SetTextColor(hdc, rgb(120, 135, 160));
        RECT hint{table.left + 8, table.bottom - 22, scrollLane.left - 12, table.bottom - 6};
        std::ostringstream oss;
        oss << "Showing " << (startRow + 1) << "-" << (startRow + count) << " of " << g_totalTrackRows << " tracks";
        DrawTextInRect(hdc, hint, oss.str());
    }
}

void DrawLogs(HDC hdc, const RECT& rc, const asn::Snapshot& s) {
    DrawCard(hdc, rc, rgb(18, 24, 36), rgb(36, 44, 62));
    SelectObject(hdc, g_fontBody);
    SetTextColor(hdc, rgb(240, 245, 255));
    RECT title{rc.left + 18, rc.top + 12, rc.right - 18, rc.top + 34};
    DrawTextInRect(hdc, title, "Event Log");

    RECT body{rc.left + 16, rc.top + 44, rc.right - 16, rc.bottom - 12};
    FillRectColor(hdc, body, rgb(12, 18, 28));
    SelectObject(hdc, g_fontMono);
    SetTextColor(hdc, rgb(144, 255, 194));

    int y = body.top + 10;
    for (const auto& line : s.logs) {
        RECT textRc{body.left + 12, y, body.right - 12, y + 18};
        DrawTextInRect(hdc, textRc, line, DT_LEFT | DT_TOP | DT_SINGLELINE);
        y += 18;
        if (y > body.bottom - 18) break;
    }
}

void RenderScene(HDC hdc, const RECT& clientRc) {
    FillRectColor(hdc, clientRc, rgb(9, 13, 21));
    SetBkMode(hdc, TRANSPARENT);

    int width = clientRc.right - clientRc.left;
    int height = clientRc.bottom - clientRc.top;

    DrawHeader(hdc, width);

    auto s = g_engine.snapshot();

    int statsTop = 92;
    int cardW = 180;
    int gap = 14;
    std::vector<RECT> statCards;
    for (int i = 0; i < 5; ++i) {
        RECT rc{24 + i * (cardW + gap), statsTop, 24 + i * (cardW + gap) + cardW, statsTop + 78};
        statCards.push_back(rc);
    }
    DrawStatCard(hdc, statCards[0], "Simulation Time", asn::fmt0(s.timeSec) + " s", rgb(117, 148, 255));
    DrawStatCard(hdc, statCards[1], "Total Spawned", std::to_string(s.totalSpawned), rgb(89, 211, 162));
    DrawStatCard(hdc, statCards[2], "Active Tracks", std::to_string(s.activeTracks), rgb(97, 218, 251));
    DrawStatCard(hdc, statCards[3], "Engaged", std::to_string(s.engagedTracks), rgb(255, 199, 95));
    DrawStatCard(hdc, statCards[4], "Destroyed / Escaped", std::to_string(s.destroyed) + " / " + std::to_string(s.escaped), rgb(255, 122, 122));

    RECT radarRc{24, 188, width / 2 - 8, height - 170};
    RECT tableRc{width / 2 + 8, 188, width - 24, height - 170};
    RECT logRc{24, height - 152, width - 24, height - 24};

    DrawRadar(hdc, radarRc, s);
    DrawTracksTable(hdc, tableRc, s);
    DrawLogs(hdc, logRc, s);
}

void CreateUiFonts() {
    g_fontTitle = CreateFontA(24, 0, 0, 0, FW_SEMIBOLD, FALSE, FALSE, FALSE,
                              DEFAULT_CHARSET, OUT_OUTLINE_PRECIS, CLIP_DEFAULT_PRECIS,
                              CLEARTYPE_QUALITY, VARIABLE_PITCH, "Segoe UI");
    g_fontBody = CreateFontA(18, 0, 0, 0, FW_SEMIBOLD, FALSE, FALSE, FALSE,
                             DEFAULT_CHARSET, OUT_OUTLINE_PRECIS, CLIP_DEFAULT_PRECIS,
                             CLEARTYPE_QUALITY, VARIABLE_PITCH, "Segoe UI");
    g_fontSmall = CreateFontA(14, 0, 0, 0, FW_NORMAL, FALSE, FALSE, FALSE,
                              DEFAULT_CHARSET, OUT_OUTLINE_PRECIS, CLIP_DEFAULT_PRECIS,
                              CLEARTYPE_QUALITY, VARIABLE_PITCH, "Segoe UI");
    g_fontMono = CreateFontA(14, 0, 0, 0, FW_NORMAL, FALSE, FALSE, FALSE,
                             DEFAULT_CHARSET, OUT_OUTLINE_PRECIS, CLIP_DEFAULT_PRECIS,
                             CLEARTYPE_QUALITY, FIXED_PITCH, "Consolas");
}

LRESULT CALLBACK WndProc(HWND hwnd, UINT msg, WPARAM wParam, LPARAM lParam) {
    switch (msg) {
        case WM_CREATE: {
            CreateUiFonts();
            g_btnStart = CreateWindowA("BUTTON", "Pause", WS_VISIBLE | WS_CHILD | BS_PUSHBUTTON,
                980, 24, 100, 34, hwnd, MenuId(ID_BTN_START), nullptr, nullptr);
            g_btnReset = CreateWindowA("BUTTON", "Reset", WS_VISIBLE | WS_CHILD | BS_PUSHBUTTON,
                1092, 24, 100, 34, hwnd, MenuId(ID_BTN_RESET), nullptr, nullptr);
            g_btnSpeed = CreateWindowA("BUTTON", "Speed 1x", WS_VISIBLE | WS_CHILD | BS_PUSHBUTTON,
                1204, 24, 120, 34, hwnd, MenuId(ID_BTN_SPEED), nullptr, nullptr);
            g_scrollTracks = CreateWindowA("SCROLLBAR", nullptr,
                WS_CHILD | WS_VISIBLE | SBS_VERT,
                0, 0, 18, 200, hwnd, nullptr, nullptr, nullptr);
            PositionTrackScrollbar(hwnd);
            SendMessageA(g_btnStart, WM_SETFONT, reinterpret_cast<WPARAM>(g_fontSmall), TRUE);
            SendMessageA(g_btnReset, WM_SETFONT, reinterpret_cast<WPARAM>(g_fontSmall), TRUE);
            SendMessageA(g_btnSpeed, WM_SETFONT, reinterpret_cast<WPARAM>(g_fontSmall), TRUE);
            SetTimer(hwnd, ID_TIMER, 180, nullptr);
            return 0;
        }
        case WM_COMMAND: {
            switch (LOWORD(wParam)) {
                case ID_BTN_START:
                    g_running = !g_running;
                    UpdateButtonText();
                    InvalidateRect(hwnd, nullptr, FALSE);
                    break;
                case ID_BTN_RESET:
                    g_engine.reset();
                    g_tableScroll = 0;
                    InvalidateRect(hwnd, nullptr, FALSE);
                    break;
                case ID_BTN_SPEED:
                    if (g_speedFactor < 1.5) g_speedFactor = 2.0;
                    else if (g_speedFactor < 3.0) g_speedFactor = 4.0;
                    else g_speedFactor = 1.0;
                    UpdateButtonText();
                    InvalidateRect(hwnd, nullptr, FALSE);
                    break;
            }
            return 0;
        }
        case WM_SIZE:
            PositionTrackScrollbar(hwnd);
            InvalidateRect(hwnd, nullptr, FALSE);
            return 0;
        case WM_VSCROLL:
            if (reinterpret_cast<HWND>(lParam) == g_scrollTracks) {
                SCROLLINFO si{};
                si.cbSize = sizeof(si);
                si.fMask = SIF_ALL;
                GetScrollInfo(g_scrollTracks, SB_CTL, &si);
                int newPos = g_tableScroll;
                switch (LOWORD(wParam)) {
                    case SB_LINEUP: newPos -= 1; break;
                    case SB_LINEDOWN: newPos += 1; break;
                    case SB_PAGEUP: newPos -= maxInt(1, g_visibleTrackRows - 1); break;
                    case SB_PAGEDOWN: newPos += maxInt(1, g_visibleTrackRows - 1); break;
                    case SB_THUMBPOSITION:
                    case SB_THUMBTRACK: newPos = si.nTrackPos; break;
                    case SB_TOP: newPos = 0; break;
                    case SB_BOTTOM: newPos = maxInt(0, g_totalTrackRows - g_visibleTrackRows); break;
                }
                newPos = clampInt(newPos, 0, maxInt(0, g_totalTrackRows - g_visibleTrackRows));
                if (newPos != g_tableScroll) {
                    g_tableScroll = newPos;
                    si.fMask = SIF_POS;
                    si.nPos = g_tableScroll;
                    SetScrollInfo(g_scrollTracks, SB_CTL, &si, TRUE);
                    InvalidateRect(hwnd, nullptr, FALSE);
                }
                return 0;
            }
            break;
        case WM_MOUSEWHEEL: {
            POINT pt{GET_X_LPARAM(lParam), GET_Y_LPARAM(lParam)};
            ScreenToClient(hwnd, &pt);
            if (PtInRect(&g_tableInteractiveRc, pt)) {
                int delta = GET_WHEEL_DELTA_WPARAM(wParam);
                int rows = (delta > 0) ? -3 : 3;
                ScrollTracks(hwnd, rows);
                return 0;
            }
            break;
        }
        case WM_TIMER:
            if (wParam == ID_TIMER && g_running) {
                g_engine.step(0.8 * g_speedFactor);
                InvalidateRect(hwnd, nullptr, FALSE);
            }
            return 0;
        case WM_ERASEBKGND:
            return 1;
        case WM_PAINT: {
            PAINTSTRUCT ps;
            HDC hdc = BeginPaint(hwnd, &ps);
            RECT clientRc;
            GetClientRect(hwnd, &clientRc);

            HDC memDC = CreateCompatibleDC(hdc);
            HBITMAP memBmp = CreateCompatibleBitmap(hdc, clientRc.right, clientRc.bottom);
            HGDIOBJ oldBmp = SelectObject(memDC, memBmp);
            RenderScene(memDC, clientRc);
            BitBlt(hdc, 0, 0, clientRc.right, clientRc.bottom, memDC, 0, 0, SRCCOPY);
            SelectObject(memDC, oldBmp);
            DeleteObject(memBmp);
            DeleteDC(memDC);
            EndPaint(hwnd, &ps);
            return 0;
        }
        case WM_DESTROY:
            KillTimer(hwnd, ID_TIMER);
            DeleteObject(g_fontTitle);
            DeleteObject(g_fontBody);
            DeleteObject(g_fontSmall);
            DeleteObject(g_fontMono);
            PostQuitMessage(0);
            return 0;
    }
    return DefWindowProc(hwnd, msg, wParam, lParam);
}

} // namespace

int WINAPI WinMain(HINSTANCE hInstance, HINSTANCE, LPSTR, int nCmdShow) {
    const char CLASS_NAME[] = "AirSurveillanceNetworkWindow";

    WNDCLASSA wc{};
    wc.lpfnWndProc = WndProc;
    wc.hInstance = hInstance;
    wc.lpszClassName = CLASS_NAME;
    wc.hCursor = LoadCursor(nullptr, IDC_ARROW);
    wc.hbrBackground = reinterpret_cast<HBRUSH>(COLOR_WINDOW + 1);
    RegisterClassA(&wc);

    HWND hwnd = CreateWindowExA(
        0, CLASS_NAME,
        "Air Surveillance Network - C++ Presentation Build",
        WS_OVERLAPPEDWINDOW,
        CW_USEDEFAULT, CW_USEDEFAULT, 1380, 900,
        nullptr, nullptr, hInstance, nullptr
    );

    if (!hwnd) return 0;

    ShowWindow(hwnd, nCmdShow);
    UpdateWindow(hwnd);
    UpdateButtonText();

    MSG msg;
    while (GetMessage(&msg, nullptr, 0, 0)) {
        TranslateMessage(&msg);
        DispatchMessage(&msg);
    }
    return 0;
}

#else
int main() { return 0; }
#endif
