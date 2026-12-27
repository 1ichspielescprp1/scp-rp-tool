// Das kleine Bild beim Start: Zeichen in der Mitte, eine Zeile, drei Punkte. Bleibt mindestens 3 Sekunden stehen.
#pragma once
#include "sprache.h"
#include "stil.h"
#include <algorithm>
#include <cmath>
#include <d2d1.h>
#include <dwmapi.h>
#include <dwrite.h>
#include <string>
#include <windows.h>
#include <wrl/client.h>

struct Ladebild {
    static constexpr float B = 340, H = 236; static constexpr ULONGLONG dauer = 3000;
    HWND h = nullptr; HICON bild = nullptr; bool bewegt = true, stopp = false; ULONGLONG t0 = GetTickCount64(); std::wstring zeile = L"Überprüfung aller Updates"; float anteil = -1; // anteil 0 bis 1 = Balken statt Punkte
    Microsoft::WRL::ComPtr<ID2D1Factory> d2; Microsoft::WRL::ComPtr<IDWriteFactory> dw; Microsoft::WRL::ComPtr<ID2D1DCRenderTarget> rt; Microsoft::WRL::ComPtr<IDWriteTextFormat> schrift;
    Ladebild() = default; Ladebild(const Ladebild&) = delete; Ladebild& operator=(const Ladebild&) = delete;
    ~Ladebild() { if (h) { SetWindowLongPtrW(h, GWLP_USERDATA, 0); DestroyWindow(h); } }
    ULONGLONG zeit() const { return GetTickCount64() - t0; }
    void oeffne(HINSTANCE hi, HICON symbol, bool ruhig) {
        bild = symbol; BOOL an = TRUE; SystemParametersInfoW(SPI_GETCLIENTAREAANIMATION, 0, &an, 0); bewegt = an && !ruhig; WNDCLASSW wc{}; wc.lpfnWndProc = proc; wc.hInstance = hi; wc.lpszClassName = L"SCP-RP-Tool-Start"; wc.hCursor = LoadCursor(nullptr, IDC_ARROW); wc.hIcon = symbol; RegisterClassW(&wc);
        RECT a{}; SystemParametersInfoW(SPI_GETWORKAREA, 0, &a, 0); const UINT d = GetDpiForSystem(); const int b = MulDiv((int)B, d, 96), q = MulDiv((int)H, d, 96);
        h = CreateWindowExW(0, wc.lpszClassName, L"SCP-RP-Tool", WS_POPUP, a.left + (a.right - a.left - b) / 2, a.top + (a.bottom - a.top - q) / 2, b, q, nullptr, nullptr, hi, nullptr);
        if (h) { SetWindowLongPtrW(h, GWLP_USERDATA, (LONG_PTR)this); const DWORD rund = 2; DwmSetWindowAttribute(h, 33, &rund, sizeof rund); ShowWindow(h, SW_SHOW); } t0 = GetTickCount64();
    }
    // Ein Bild weiter. false = abgebrochen (Esc)
    bool runde() { MSG m; while (PeekMessageW(&m, nullptr, 0, 0, PM_REMOVE)) { TranslateMessage(&m); DispatchMessageW(&m); } if (h) { InvalidateRect(h, nullptr, FALSE); UpdateWindow(h); } MsgWaitForMultipleObjects(0, nullptr, FALSE, 15, QS_ALLINPUT); return !stopp; }
    void warte() { while (h && zeit() < dauer && runde()) {} }
    void male(HDC ziel) {
        RECT r; GetClientRect(h, &r); const float dpi = (float)GetDpiForWindow(h);
        if (!d2) D2D1CreateFactory(D2D1_FACTORY_TYPE_SINGLE_THREADED, d2.GetAddressOf());
        if (!dw) {
            DWriteCreateFactory(DWRITE_FACTORY_TYPE_SHARED, __uuidof(IDWriteFactory), (IUnknown**)dw.GetAddressOf()); if (!dw) return; BOOL da = FALSE; UINT32 i; Microsoft::WRL::ComPtr<IDWriteFontCollection> c; dw->GetSystemFontCollection(&c); if (c) c->FindFamilyName(L"Segoe UI Variable Text", &i, &da);
            dw->CreateTextFormat(da ? L"Segoe UI Variable Text" : L"Segoe UI", nullptr, DWRITE_FONT_WEIGHT_NORMAL, DWRITE_FONT_STYLE_NORMAL, DWRITE_FONT_STRETCH_NORMAL, 15, L"de", &schrift); if (schrift) schrift->SetTextAlignment(DWRITE_TEXT_ALIGNMENT_CENTER);
        }
        if (!rt && d2) { const auto e = D2D1::RenderTargetProperties(D2D1_RENDER_TARGET_TYPE_SOFTWARE, D2D1::PixelFormat(DXGI_FORMAT_B8G8R8A8_UNORM, D2D1_ALPHA_MODE_IGNORE), dpi, dpi, D2D1_RENDER_TARGET_USAGE_GDI_COMPATIBLE); d2->CreateDCRenderTarget(&e, &rt); } // so klein malt es der Prozessor
        if (!rt || !schrift || FAILED(rt->BindDC(ziel, &r))) return; Microsoft::WRL::ComPtr<ID2D1SolidColorBrush> p; rt->CreateSolidColorBrush(D2D1::ColorF(F::text), &p); if (!p) return;
        rt->BeginDraw(); rt->Clear(D2D1::ColorF(F::grund)); const std::wstring& t = T(zeile); rt->DrawText(t.c_str(), (UINT32)t.size(), schrift.Get(), D2D1::RectF(16, 142, B - 16, 168), p.Get());
        if (anteil >= 0) { const float x = 70, b = B - 140, y = 191; p->SetColor(D2D1::ColorF(F::hoch)); rt->FillRoundedRectangle(D2D1::RoundedRect(D2D1::RectF(x, y, x + b, y + 4), 2, 2), p.Get()); p->SetColor(D2D1::ColorF(F::gelb)); if (anteil > 0) rt->FillRoundedRectangle(D2D1::RoundedRect(D2D1::RectF(x, y, x + b * std::min(1.f, anteil), y + 4), 2, 2), p.Get()); }
        else for (int i = 0; i < 3; i++) { // die Punkte leuchten nacheinander auf, einer immer, und huepfen ein kleines Stueck
            const double k = bewegt ? std::max(0., std::cos(zeit() / 1000. * 6. - i * 2.0944)) : 1.; p->SetColor(D2D1::ColorF(F::hoch)); const float x = B / 2 + (i - 1) * 20.f, y = 193.f - (bewegt ? float(k * 5) : 0.f);
            rt->FillEllipse(D2D1::Ellipse({ x, y }, 4.5f, 4.5f), p.Get()); p->SetColor(D2D1::ColorF(F::gelb, float(k))); rt->FillEllipse(D2D1::Ellipse({ x, y }, 4.5f, 4.5f), p.Get());
        }
        Microsoft::WRL::ComPtr<ID2D1GdiInteropRenderTarget> g; HDC dc; if (bild && SUCCEEDED(rt.As(&g)) && SUCCEEDED(g->GetDC(D2D1_DC_INITIALIZE_MODE_COPY, &dc))) { const int q = int(84 * dpi / 96); DrawIconEx(dc, (r.right - q) / 2, int(36 * dpi / 96), bild, q, q, 0, nullptr, DI_NORMAL); g->ReleaseDC(nullptr); }
        if (rt->EndDraw() == D2DERR_RECREATE_TARGET) rt.Reset();
    }
    static LRESULT CALLBACK proc(HWND h, UINT m, WPARAM w, LPARAM l) {
        auto* f = (Ladebild*)GetWindowLongPtrW(h, GWLP_USERDATA);
        if (f && m == WM_PAINT) { PAINTSTRUCT p; f->male(BeginPaint(h, &p)); EndPaint(h, &p); return 0; } if (f && m == WM_PRINTCLIENT) { f->male((HDC)w); return 0; }
        if (m == WM_ERASEBKGND) return 1; if (m == WM_NCHITTEST) return HTCAPTION; // ueberall anfassen und schieben
        if (f && (m == WM_CLOSE || (m == WM_KEYDOWN && w == VK_ESCAPE))) { f->stopp = true; return 0; }
        return DefWindowProcW(h, m, w, l);
    }
};
