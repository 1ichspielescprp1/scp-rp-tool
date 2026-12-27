// Der Wegweiser als Faden ueber GMod: oben in der Bildmitte, dreht sich mit dem Blick.
// Eigener Faden im doppelten Sinn: ein Thread liest nur das kleine Feld von cl_showpos und malt ein Fenster, das keine Klicks annimmt.
#pragma once
#include "sprache.h"
using FadenBoden = std::shared_ptr<const std::vector<std::vector<std::pair<float, float>>>>; // Boeden rund um den Spieler, auf seiner Hoehe
struct FadenDaten { // was das Hauptprogramm vorgibt. art: 1 = Faden, 2 = Minimap
    HMONITOR schirm = nullptr; int art = 1; FadenBoden boden; std::vector<std::pair<float, float>> schraenke; bool leer() const { return p.empty() && (art != 2 || !boden); }
    std::vector<Ort3> p; std::wstring ort; UINT farbe = 0xFF7A1A; int gross = 100, x = 500, y = 55;
    bool operator==(const FadenDaten& o) const { return schirm == o.schirm && art == o.art && boden == o.boden && schraenke == o.schraenke && ort == o.ort && farbe == o.farbe && gross == o.gross && x == o.x && y == o.y && p.size() == o.p.size() && std::equal(p.begin(), p.end(), o.p.begin(), [](auto& a, auto& b) { return a.x == b.x && a.y == b.y && a.z == b.z; }); }
};
namespace fadenkern {
struct Sicht { float b, h, mx, my, mass, neig, hoch, rx, ry, unten; }; // Flaeche, Standort des Spielers, Pixel je Einheit, Neigung, wie sehr Hoehe zaehlt, sichtbare Ellipse
constexpr Sicht FADEN{ 340, 176, 170, 96, .155f, .60f, .7f, 158, 82, 34 }, MINI{ 240, 258, 120, 112, .115f, 1, 0, 95, 95, 95 };
inline const Sicht& sicht(int art) { return art == 2 ? MINI : FADEN; }
struct Lauf { std::vector<Ort3> p; double rest = 0; }; // ab dem Spieler, rest = Laenge bis zum Ziel
inline double flach(const Ort3& a, const Ort3& b) { return std::hypot(a.x - b.x, a.y - b.y); }
// Der Weg wird nur alle paar Sekunden neu gerechnet. Dazwischen faellt weg, was schon gelaufen ist.
inline Lauf abHier(const std::vector<Ort3>& w, const Ort3& ich) {
    Lauf r; if (w.size() < 2) return r; double best = 1e18, lauf = 0; size_t bi = 0; Ort3 bp = w[0];
    for (size_t i = 0; i + 1 < w.size() && lauf < 1500; i++) { const auto &a = w[i], &b = w[i + 1]; const double dx = b.x - a.x, dy = b.y - a.y, dz = b.z - a.z, l2 = dx * dx + dy * dy + dz * dz, t = l2 > 0 ? std::clamp(((ich.x - a.x) * dx + (ich.y - a.y) * dy + (ich.z - a.z) * dz) / l2, 0., 1.) : 0;
        const Ort3 q{ a.x + dx * t, a.y + dy * t, a.z + dz * t }; const double d = weg(q, ich) + lauf * .02; if (d < best) { best = d; bi = i; bp = q; } lauf += std::sqrt(l2); }
    r.p.push_back(ich); if (weg(bp, ich) > 24) r.p.push_back(bp); for (size_t i = bi + 1; i < w.size(); i++) if (weg(w[i], r.p.back()) > 1) r.p.push_back(w[i]);
    for (size_t i = 0; i + 1 < r.p.size(); i++) r.rest += weg(r.p[i], r.p[i + 1]); return r;
}
// Ecken abrunden, der Anfang und das Ende bleiben
inline std::vector<Ort3> rund(std::vector<Ort3> p) {
    for (int k = 0; k < 2 && p.size() > 2; k++) { std::vector<Ort3> q{ p[0] }; for (size_t i = 0; i + 1 < p.size(); i++) { auto m = [&](double t) { return Ort3{ p[i].x + (p[i + 1].x - p[i].x) * t, p[i].y + (p[i + 1].y - p[i].y) * t, p[i].z + (p[i + 1].z - p[i].z) * t }; }; if (i) q.push_back(m(.25)); if (i + 2 < p.size()) q.push_back(m(.75)); } q.push_back(p.back()); p = std::move(q); } return p;
}
// Punkt der Welt auf der geneigten Scheibe. gier = Blickrichtung wie in cl_showpos
inline D2D1_POINT_2F punkt(const Sicht& S, const Ort3& q, const Ort3& ich, double gier) {
    const double g = gier * 3.14159265358979 / 180, dx = q.x - ich.x, dy = q.y - ich.y, vor = dx * std::cos(g) + dy * std::sin(g), rechts = dx * std::sin(g) - dy * std::cos(g);
    return { S.mx + float(rechts) * S.mass, S.my - float(vor) * S.mass * S.neig - float(std::clamp(q.z - ich.z, -160., 160.)) * S.mass * S.hoch };
}
// Was als Naechstes zu tun ist, wenn es nicht einfach geradeaus geht
inline std::wstring hinweis(const Lauf& l, const Ort3& ich, double gier) {
    double s = 0, ab = -1; const Ort3* a = nullptr; double hoch = 0; for (size_t i = 1; i < l.p.size() && s < 900; i++) { const double vor = s; s += weg(l.p[i], l.p[i - 1]); if (!a && s > 90) a = &l.p[i]; hoch = l.p[i].z - ich.z; if (ab < 0 && std::abs(hoch) > 24) ab = vor; }
    if (std::abs(hoch) > 70) return (ab > 150 ? L"in " + std::to_wstring((int)std::lround(ab * .01905)) + L" m " : std::wstring()) + (hoch > 0 ? L"nach oben" : L"nach unten"); // ab = so weit ist es noch bis zur Treppe
    if (a) { const double w = std::abs(std::remainder(std::atan2(a->y - ich.y, a->x - ich.x) * 180 / 3.14159265358979 - gier, 360.)); if (w > 125) return L"hinter dir"; } return {};
}
class Maler {
public:
    bool male(ID2D1RenderTarget* rt, IDWriteFactory* dw, const FadenDaten& d, const Ort3& ich, double gier) {
        ComPtr<ID2D1Factory> f; rt->GetFactory(&f); rt->SetTextAntialiasMode(D2D1_TEXT_ANTIALIAS_MODE_GRAYSCALE); const Sicht& S = sicht(d.art); const float MX = S.mx, MY = S.my, flach = S.neig < 1 ? .72f : 1; auto l = abHier(d.p, ich); const bool weg1 = l.p.size() >= 2; if (d.art == 2) minimap(rt, f.Get(), S, d, ich, gier); if (!weg1 && (d.art == 2 || d.p.empty())) { if (d.art == 2) spieler(rt, f.Get(), MX, MY); return d.art == 2; }
        const auto bahn = rund(l.p); std::vector<D2D1_POINT_2F> v; bool ziel = true; // sichtbarer Teil: eine Ellipse um den Spieler
        auto rand = [&](D2D1_POINT_2F q) { return std::hypot((q.x - MX) / S.rx, (q.y - MY) / (q.y > MY ? S.unten : S.ry)); };
        for (auto& q : bahn) { if (std::abs(q.z - ich.z) > 110 && v.size() > 10) { ziel = false; break; } const auto e = punkt(S, q, ich, gier); // auf Treppen nur bis zum naechsten Absatz, sonst liegt der Weg uebereinander
            if (!v.empty()) { const auto a = v.back(); const int n = std::max(1, (int)(std::hypot(e.x - a.x, e.y - a.y) / 4)); bool raus = false; for (int i = 1; i <= n; i++) { const D2D1_POINT_2F m{ a.x + (e.x - a.x) * i / n, a.y + (e.y - a.y) * i / n }; if (rand(m) > 1) { raus = true; break; } v.push_back(m); } if (raus) { ziel = false; break; } } else v.push_back(e); }
        auto pinsel = [&](UINT c, float a) { return Maler::pinsel(rt, c, a); };
        // Der Faden laeuft zum Rand hin duenn und durchsichtig aus. Ein dunkler Saum haelt ihn vor hellen Waenden lesbar.
        const size_t n = v.size(); auto kraft = [&](size_t i) { const float t = n > 1 ? float(i) / (n - 1) : 0; return ziel ? 1.f : 1 - t * .55f; };
        if (n > 1) for (int lage = 0; lage < 2; lage++) { ComPtr<ID2D1PathGeometry> g; ComPtr<ID2D1GeometrySink> s; f->CreatePathGeometry(&g); g->Open(&s); huelle(s.Get(), v, kraft, lage ? 0.f : 1.8f); s->Close(); rt->FillGeometry(g.Get(), pinsel(lage ? d.farbe : 0x0B0B0D, lage ? 1.f : .62f).Get()); }
        if (n > 5) { const auto e = v[n - 1], a = v[n - 1 - std::min<size_t>(4, n - 2)]; const float w = std::atan2(e.y - a.y, e.x - a.x);
            if (ziel) { const auto k = D2D1::Ellipse(e, 7.5f, 7.5f * flach); rt->FillEllipse(k, pinsel(0x0B0B0D, .62f).Get()); rt->FillEllipse(D2D1::Ellipse(e, 5.6f, 5.6f * flach), pinsel(d.farbe, 1).Get()); rt->FillEllipse(D2D1::Ellipse(e, 2.4f, 2.4f * flach), pinsel(0xFFFFFF, 1).Get()); }
            else for (int lage = 0; lage < 2; lage++) { const float r = lage ? 8.f : 10.6f; auto an = [&](float x, float y) { return D2D1::Point2F(e.x + (x * std::cos(w) - y * std::sin(w)) * r, e.y + (x * std::sin(w) + y * std::cos(w)) * r); }; ComPtr<ID2D1PathGeometry> g; ComPtr<ID2D1GeometrySink> s; f->CreatePathGeometry(&g); g->Open(&s); s->BeginFigure(an(1.05f, 0), D2D1_FIGURE_BEGIN_FILLED); s->AddLine(an(-.75f, .85f)); s->AddLine(an(-.35f, 0)); s->AddLine(an(-.75f, -.85f)); s->EndFigure(D2D1_FIGURE_END_CLOSED); s->Close(); rt->FillGeometry(g.Get(), pinsel(lage ? d.farbe : 0x0B0B0D, lage ? 1.f : .62f).Get()); } }
        if (d.art == 2) spieler(rt, f.Get(), MX, MY); else { rt->FillEllipse(D2D1::Ellipse({ MX, MY }, 6.4f, 6.4f * flach), pinsel(0x0B0B0D, .62f).Get()); rt->FillEllipse(D2D1::Ellipse({ MX, MY }, 4.4f, 4.4f * flach), pinsel(0xFFFFFF, 1).Get()); }
        // Schild: Schrank, Meter und was zu beachten ist
        if (!fett_) { BOOL da = FALSE; UINT32 i; ComPtr<IDWriteFontCollection> c; dw->GetSystemFontCollection(&c); if (c) c->FindFamilyName(L"Segoe UI Variable Text", &i, &da); const wchar_t* art = da ? L"Segoe UI Variable Text" : L"Segoe UI"; dw->CreateTextFormat(art, nullptr, DWRITE_FONT_WEIGHT_SEMI_BOLD, DWRITE_FONT_STYLE_NORMAL, DWRITE_FONT_STRETCH_NORMAL, 13.5f, L"de-de", &fett_); dw->CreateTextFormat(art, nullptr, DWRITE_FONT_WEIGHT_NORMAL, DWRITE_FONT_STYLE_NORMAL, DWRITE_FONT_STRETCH_NORMAL, 13.5f, L"de-de", &normal_); }
        const std::wstring zahl = std::to_wstring((int)std::lround(l.rest * .01905)) + L" m", h = hinweis(l, ich, gier); float x = 0; struct Stueck { ComPtr<IDWriteTextLayout> t; float x; UINT c; }; std::vector<Stueck> st;
        auto dazu = [&](const std::wstring& t, IDWriteTextFormat* fo, UINT c) { ComPtr<IDWriteTextLayout> tl; const std::wstring& u = T(t); dw->CreateTextLayout(u.c_str(), (UINT32)u.size(), fo, 220, 20, &tl); if (!tl) return; tl->SetWordWrapping(DWRITE_WORD_WRAPPING_NO_WRAP); DWRITE_TEXT_METRICS m; tl->GetMetrics(&m); st.push_back({ tl, x, c }); x += m.width + 9; };
        dazu(d.ort, normal_.Get(), 0xF2F2F2); dazu(zahl, fett_.Get(), 0xFFFFFF); if (!h.empty()) dazu(h, fett_.Get(), d.farbe); x -= 9; const float l0 = MX - x / 2, o = S.h - 30;
        rt->FillRoundedRectangle(D2D1::RoundedRect({ l0 - 11, o, l0 + x + 11, o + 25 }, 8, 8), pinsel(0x111114, .82f).Get()); for (auto& q : st) rt->DrawTextLayout({ l0 + q.x, o + 3.2f }, q.t.Get(), pinsel(q.c, 1).Get()); return true;
    }
private:
    ComPtr<IDWriteTextFormat> fett_, normal_;
    static ComPtr<ID2D1SolidColorBrush> pinsel(ID2D1RenderTarget* rt, UINT c, float a) { ComPtr<ID2D1SolidColorBrush> b; rt->CreateSolidColorBrush(D2D1::ColorF(c, a), &b); return b; }
    static void spieler(ID2D1RenderTarget* rt, ID2D1Factory* f, float x, float y) { // Pfeil nach oben: dahin schaut man
        for (int lage = 0; lage < 2; lage++) { const float r = lage ? 8.f : 10.4f, m = lage ? 0.f : .6f; ComPtr<ID2D1PathGeometry> g; ComPtr<ID2D1GeometrySink> s; f->CreatePathGeometry(&g); g->Open(&s); s->BeginFigure({ x, y - r * 1.05f - m }, D2D1_FIGURE_BEGIN_FILLED); s->AddLine({ x + r * .78f, y + r * .8f }); s->AddLine({ x, y + r * .4f }); s->AddLine({ x - r * .78f, y + r * .8f }); s->EndFigure(D2D1_FIGURE_END_CLOSED); s->Close(); rt->FillGeometry(g.Get(), pinsel(rt, lage ? 0xFFFFFF : 0x0B0B0D, lage ? 1.f : .7f).Get()); }
    }
    static void minimap(ID2D1RenderTarget* rt, ID2D1Factory* f, const Sicht& S, const FadenDaten& d, const Ort3& ich, double gier) {
        const auto kreis = D2D1::Ellipse({ S.mx, S.my }, S.rx + 9, S.ry + 9); rt->FillEllipse(kreis, pinsel(rt, 0x101013, .86f).Get()); ComPtr<ID2D1EllipseGeometry> e; f->CreateEllipseGeometry(kreis, &e);
        rt->PushLayer(D2D1::LayerParameters(D2D1::InfiniteRect(), e.Get()), nullptr);
        if (d.boden && !d.boden->empty()) { ComPtr<ID2D1PathGeometry> g; ComPtr<ID2D1GeometrySink> s; f->CreatePathGeometry(&g); g->Open(&s); s->SetFillMode(D2D1_FILL_MODE_WINDING); for (auto& b : *d.boden) { if (b.size() < 3) continue; for (size_t i = 0; i < b.size(); i++) { const auto q = punkt(S, { b[i].first, b[i].second, ich.z }, ich, gier); if (i) s->AddLine(q); else s->BeginFigure(q, D2D1_FIGURE_BEGIN_FILLED); } s->EndFigure(D2D1_FIGURE_END_CLOSED); } s->Close();
            rt->DrawGeometry(g.Get(), pinsel(rt, 0xA9ADB6, 1).Get(), 2.6f); rt->FillGeometry(g.Get(), pinsel(rt, 0x3B3E46, 1).Get()); } // erst der Rand, dann die Flaeche darueber: so bleiben nur die Waende stehen
        for (auto& c : d.schraenke) { const auto q = punkt(S, { c.first, c.second, ich.z }, ich, gier); rt->FillRoundedRectangle(D2D1::RoundedRect({ q.x - 3.4f, q.y - 3.4f, q.x + 3.4f, q.y + 3.4f }, 1.4f, 1.4f), pinsel(rt, 0xDADCE2, .9f).Get()); }
        rt->PopLayer(); rt->DrawEllipse(kreis, pinsel(rt, 0xFFFFFF, .20f).Get(), 1.4f);
    }
    template <class K> static void huelle(ID2D1GeometrySink* s, const std::vector<D2D1_POINT_2F>& v, K&& kraft, float saum) { // ein Band, das duenner wird
        std::vector<D2D1_POINT_2F> l, r; const size_t n = v.size(); for (size_t i = 0; i < n; i++) { const auto a = v[i ? i - 1 : 0], b = v[std::min(i + 1, n - 1)]; float dx = b.x - a.x, dy = b.y - a.y; const float q = std::max(.001f, std::hypot(dx, dy)); dx /= q; dy /= q; const float w = 2.7f * kraft(i) + saum; l.push_back({ v[i].x - dy * w, v[i].y + dx * w }); r.push_back({ v[i].x + dy * w, v[i].y - dx * w }); }
        s->SetFillMode(D2D1_FILL_MODE_WINDING); s->BeginFigure(l[0], D2D1_FIGURE_BEGIN_FILLED); for (size_t i = 1; i < n; i++) s->AddLine(l[i]); for (size_t i = n; i--;) s->AddLine(r[i]); s->EndFigure(D2D1_FIGURE_END_CLOSED);
    }
};
}
class FadenFenster {
public:
    ~FadenFenster() { ende(); }
    void ende() { { std::lock_guard g(m_); aus_ = true; } cv_.notify_all(); if (t_.joinable()) t_.join(); }
    // leer = nichts zeigen. sichtbar = fuer Tests ohne Schutz vor Bildschirmfotos
    void setze(FadenDaten d, bool sichtbar = false) { { std::lock_guard g(m_); if (aus_) return; if (!t_.joinable()) { if (d.leer()) return; sichtbar_ = sichtbar; t_ = std::thread([this] { lauf(); }); } if (d == d_) return; d_ = std::move(d); } cv_.notify_all(); }
    void probeStand(Ort3 p, float gier) { std::lock_guard g(m_); probe_ = PosLeser::Stand{ p, std::pair{ 0.f, gier }, {} }; } // im Testfenster gibt es kein Spiel
    float msLesen = 0, msMalen = 0; std::atomic<int> bilder = 0;
private:
    std::mutex m_; std::condition_variable cv_; std::thread t_; FadenDaten d_; bool aus_ = false, sichtbar_ = false; std::optional<PosLeser::Stand> probe_;
    void lauf() {
        SetThreadPriority(GetCurrentThread(), THREAD_PRIORITY_BELOW_NORMAL); PosLeser leser; std::optional<RECT> feld; DWORD schutz1 = 1; HWND h = nullptr; bool da = false; ComPtr<ID2D1Factory> d2; ComPtr<IDWriteFactory> dw; ComPtr<ID2D1DCRenderTarget> rt; fadenkern::Maler maler;
        D2D1CreateFactory(D2D1_FACTORY_TYPE_SINGLE_THREADED, d2.GetAddressOf()); DWriteCreateFactory(DWRITE_FACTORY_TYPE_SHARED, __uuidof(IDWriteFactory), (IUnknown**)dw.GetAddressOf()); if (!d2 || !dw) return;
        std::optional<PosLeser::Stand> glatt; ULONGLONG gut = 0, voll = 0; HDC sd = nullptr, dc = nullptr; HBITMAP bm = nullptr; HGDIOBJ vor = nullptr; SIZE gr{}; FadenDaten alt; Ort3 altP{}; float altG = 999;
        auto weg0 = [&] { if (da) ShowWindow(h, SW_HIDE); da = false; altG = 999; }; auto frei = [&] { if (bm) { SelectObject(dc, vor); DeleteObject(bm); } bm = nullptr; };
        for (;;) {
            FadenDaten d; std::optional<PosLeser::Stand> probe; { std::unique_lock g(m_); if (d_.leer() && !aus_) { weg0(); glatt.reset(); while (d_.leer() && !aus_) { cv_.wait_for(g, std::chrono::milliseconds(250)); MSG m; g.unlock(); while (PeekMessageW(&m, nullptr, 0, 0, PM_REMOVE)) DispatchMessageW(&m); g.lock(); } } if (aus_) break; d = d_; probe = probe_; }
            MSG m; while (PeekMessageW(&m, nullptr, 0, 0, PM_REMOVE)) DispatchMessageW(&m); const ULONGLONG t0 = GetTickCount64(); HWND g = gmodFenster(); std::optional<PosLeser::Stand> s; LARGE_INTEGER q0, q1, q2, fr; QueryPerformanceFrequency(&fr); QueryPerformanceCounter(&q0);
            if (probe) s = probe; else if (!sichtbar_ && g && GetForegroundWindow() == g) { RECT r; GetClientRect(g, &r); POINT o{}; ClientToScreen(g, &o); const int w = r.right, hh = r.bottom; OffsetRect(&r, o.x, o.y);
                if (feld) s = leser.liesStand(vomSchirm(versetzt(*feld, r))); if (!s && t0 - voll > 400) { voll = t0; s = leser.liesStand(vomSchirm(versetzt(bereichPos(w, hh), r))); feld.reset(); if (s) feld = RECT{ std::max(0L, s->feld.left), std::max(0L, s->feld.top), std::min<LONG>(w, s->feld.right), s->feld.bottom }; } if (s && !s->winkel) s.reset(); }
            QueryPerformanceCounter(&q1); if (s) { gut = t0; // etwas glaetten, Spruenge sofort uebernehmen
                if (glatt && weg(glatt->p, s->p) < 200) { const double k = .7; glatt->p = { glatt->p.x + (s->p.x - glatt->p.x) * k, glatt->p.y + (s->p.y - glatt->p.y) * k, glatt->p.z + (s->p.z - glatt->p.z) * k }; glatt->winkel->second += std::remainder(s->winkel->second - glatt->winkel->second, 360.f) * .75f; } else glatt = s; }
            if (!glatt || t0 - gut > 700) { weg0(); glatt.reset(); std::unique_lock l(m_); cv_.wait_for(l, std::chrono::milliseconds(150), [&] { return aus_; }); continue; }
            if (!h) { WNDCLASSW wc{}; wc.lpfnWndProc = DefWindowProcW; wc.hInstance = GetModuleHandleW(nullptr); wc.lpszClassName = L"FundbuchFaden"; RegisterClassW(&wc); h = CreateWindowExW(WS_EX_LAYERED | WS_EX_TRANSPARENT | WS_EX_TOPMOST | WS_EX_NOACTIVATE | WS_EX_TOOLWINDOW, wc.lpszClassName, L"Wegweiser", WS_POPUP, 0, 0, 10, 10, nullptr, nullptr, wc.hInstance, nullptr); if (!h) break; schutz1 = 1; eigeneFenster[4] = h; sd = GetDC(nullptr); dc = CreateCompatibleDC(sd); }
            if (const DWORD s1 = sichtbar_ && GetEnvironmentVariableW(L"FUNDBUCH_SICHTBAR", nullptr, 0) ? 0 : schutz(); s1 != schutz1) { SetWindowDisplayAffinity(h, s1); schutz1 = s1; }
            const float gier = glatt->winkel->second; if (!da || !(d == alt) || weg(altP, glatt->p) > .8 || std::abs(std::remainder(gier - altG, 360.f)) > .15f) {
                alt = d; altP = glatt->p; altG = gier; MONITORINFO mi{ sizeof mi }; GetMonitorInfoW(d.schirm ? d.schirm : MonitorFromWindow(g, MONITOR_DEFAULTTOPRIMARY), &mi); const RECT sr = mi.rcMonitor; const float k = std::max(.6f, (sr.bottom - sr.top) / 1080.f) * d.gross / 100; const SIZE z{ (LONG)std::ceil(fadenkern::sicht(d.art).b * k), (LONG)std::ceil(fadenkern::sicht(d.art).h * k) };
                if (!bm || z.cx != gr.cx || z.cy != gr.cy) { frei(); BITMAPINFO bi{}; bi.bmiHeader = { sizeof(BITMAPINFOHEADER), z.cx, -z.cy, 1, 32, BI_RGB }; void* bits; bm = CreateDIBSection(dc, &bi, DIB_RGB_COLORS, &bits, nullptr, 0); vor = SelectObject(dc, bm); gr = z; }
                if (!rt) { const auto pr = D2D1::RenderTargetProperties(D2D1_RENDER_TARGET_TYPE_DEFAULT, D2D1::PixelFormat(DXGI_FORMAT_B8G8R8A8_UNORM, D2D1_ALPHA_MODE_PREMULTIPLIED)); d2->CreateDCRenderTarget(&pr, &rt); } RECT q{ 0, 0, z.cx, z.cy };
                if (rt && SUCCEEDED(rt->BindDC(dc, &q))) { rt->SetDpi(96 * k, 96 * k); rt->BeginDraw(); rt->Clear(D2D1::ColorF(0, 0)); const bool was = maler.male(rt.Get(), dw.Get(), d, glatt->p, gier); if (rt->EndDraw() == D2DERR_RECREATE_TARGET) { rt.Reset(); altG = 999; }
                    else if (!was) weg0(); else { GdiFlush(); POINT wo{ sr.left + LONG((sr.right - sr.left - z.cx) * (long long)d.x / 1000), sr.top + LONG((sr.bottom - sr.top - z.cy) * (long long)d.y / 1000) }, null{}; BLENDFUNCTION bf{ AC_SRC_OVER, 0, 255, AC_SRC_ALPHA }; SIZE zz = z; UpdateLayeredWindow(h, sd, &wo, &zz, dc, &null, 0, &bf, ULW_ALPHA); bilder++; if (!da) { da = true; SetWindowPos(h, HWND_TOPMOST, 0, 0, 0, 0, SWP_NOMOVE | SWP_NOSIZE | SWP_NOACTIVATE | SWP_SHOWWINDOW); } } }
            }
            QueryPerformanceCounter(&q2); msLesen = (q1.QuadPart - q0.QuadPart) * 1000.f / fr.QuadPart; msMalen = (q2.QuadPart - q1.QuadPart) * 1000.f / fr.QuadPart; const ULONGLONG weg1 = GetTickCount64() - t0; std::unique_lock l(m_); cv_.wait_for(l, std::chrono::milliseconds(weg1 < 33 ? 33 - weg1 : 5), [&] { return aus_; });
        }
        rt.Reset(); eigeneFenster[4] = nullptr; if (h) DestroyWindow(h); frei(); if (dc) DeleteDC(dc); if (sd) ReleaseDC(nullptr, sd);
    }
};
