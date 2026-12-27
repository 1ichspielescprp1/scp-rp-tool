// Lesen: zwei kleine Bildausschnitte vom Bildschirm und (falls vorhanden) console.log.
// Kein Zugriff auf den GMod-Prozess, kein Speicher, keine Tasten. Ins Internet geht nur ki.h, und nur mit Schluessel.
#pragma once
#include "kern.h"
#include "nlr.h"
#include "andere.h"
#include "navi.h"
#include "schrift.h"
#include <atomic>
#include <deque>
#include <mutex>
#include <thread>
#include <wincodec.h>
#include <wrl/client.h>
#include <winrt/Windows.Foundation.h>
#include <winrt/Windows.Foundation.Collections.h>
#include <winrt/Windows.Globalization.h>
#include <winrt/Windows.Graphics.Imaging.h>
#include <winrt/Windows.Media.Ocr.h>
#include <winrt/Windows.Storage.Streams.h>

using Microsoft::WRL::ComPtr;

struct Bild {
    int w = 0, h = 0;
    std::vector<uint8_t> px; // BGRA, oben zuerst
    Bild ausschnitt(RECT r) const {
        r.left = std::clamp<LONG>(r.left, 0, w); r.right = std::clamp<LONG>(r.right, r.left, w);
        r.top = std::clamp<LONG>(r.top, 0, h); r.bottom = std::clamp<LONG>(r.bottom, r.top, h);
        Bild b; b.w = r.right - r.left; b.h = r.bottom - r.top; b.px.resize((size_t)b.w * b.h * 4);
        for (int y = 0; y < b.h; y++) memcpy(&b.px[(size_t)y * b.w * 4], &px[((size_t)(y + r.top) * w + r.left) * 4], (size_t)b.w * 4);
        return b;
    }
};

// Die Texte in der Mitte stehen in festen Pixeln unter dem Fadenkreuz (Name +70, Status +95).
inline RECT bereichMitte(int w, int h) { return { w / 2 - 330, h / 2 + 66, w / 2 + 330, h / 2 + 124 }; }
inline RECT bereichLeben(int w, int h) { return { w / 2 - 330, h / 2 - 130, w / 2 + 330, h / 2 + 22 }; } // "Du bist bewusstlos.", "Du bist gestorben!"
// "Du bist gestorben!" ist dunkelrot. Die hellste Farbe zaehlt, sonst uebersieht die Texterkennung es.
inline Bild farblos(Bild b) { for (size_t i = 0; i + 3 < b.px.size(); i += 4) { auto v = max3(b.px[i], b.px[i + 1], b.px[i + 2]); b.px[i] = b.px[i + 1] = b.px[i + 2] = v; } return b; }
// Der NLR-Kasten steht unten in der Mitte, 212 Pixel ueber dem Rand bei 1080 Zeilen. Der Server laesst die Anzeige verschieden gross stellen, darum etwas Luft.
inline RECT bereichNlr(int w, int h) { return { w / 2 - h * 17 / 100, h - h * 30 / 100, w / 2 + h * 17 / 100, h - h * 11 / 100 }; }
// Der Kasten "Beruf:" ganz unten links. Darueber steht der Spielername, der wird nur mitgelesen, wenn es sonst nicht klappt (andere Anzeigegroesse).
inline RECT bereichBeruf(int w, int h, bool mehr) { return { 0, h - h * (mehr ? 20 : 85) / (mehr ? 100 : 1000), std::min(w, h * 40 / 100), h }; }
// "Status: Code Red" steht unten in der Mitte, 40 Pixel ueber dem Rand bei 1080 Zeilen.
inline RECT bereichCode(int w, int h) { return { w / 2 - h * 22 / 100, h - h * 75 / 1000, w / 2 + h * 22 / 100, h }; }
inline RECT bereichChat(int w, int h) { return { 0, h * 48 / 100, std::min(w, h * 80 / 100), h * 82 / 100 }; } // links, ueber den Balken fuer Leben und Ruestung
// Liest die Texterkennung den Code nicht, entscheidet seine Farbe. Der Server malt ihn in reinem Rot, Gelb oder Gruen.
inline Code codeFarbe(const Bild& b) { int n[3]{}; for (size_t i = 0; i + 3 < b.px.size(); i += 4) { const int B = b.px[i], G = b.px[i + 1], R = b.px[i + 2]; if (B > 60) continue; if (R > 200 && G > 200) n[1]++; else if (R > 200 && G < 45) n[2]++; else if (G > 200 && R < 45) n[0]++; } const int m = n[2] > n[1] ? n[2] > n[0] ? 2 : 0 : n[1] > n[0] ? 1 : 0; return n[m] >= 60 && n[m] > 4 * (n[0] + n[1] + n[2] - n[m]) ? (Code)(m + 1) : Code::Unbekannt; }
inline bool schwarz(const Bild& b) { size_t n = 0, d = 0; for (size_t i = 0; i + 3 < b.px.size(); i += 4 * 7) { n++; d += b.px[i] < 45 && b.px[i + 1] < 45 && b.px[i + 2] < 45; } return n && d * 100 >= n * 75; }
inline RECT bereichMeldung(int w, int h) { return { w - std::min(w / 2, 720), h * 48 / 100, w, h * 84 / 100 }; }

// Sollen andere die Felder beim Bildschirm-Teilen sehen, nimmt auch das Mitlesen sie auf. Dann werden sie im gelesenen Bild geschwaerzt, sonst liest das SCP-RP-Tool sich selbst.
inline std::atomic<bool> streamen{ false }; inline std::atomic<HWND> eigeneFenster[9]{}, menueFenster{ nullptr }; // [7] = das Menue im Spiel, so gross wie der Bildschirm. Darum zaehlen dort nur die Kaesten darin:
inline std::mutex menueKastenM; inline std::vector<RECT> menueKasten;
inline DWORD schutz() { return streamen ? 0 : 0x11; } // 0x11 = fehlt in Aufnahmen
inline void schwaerze(Bild& b, const RECT& r, const RECT& f) {
    const long long w = r.right - r.left, h = r.bottom - r.top; if (w <= 0 || h <= 0) return;
    const int x0 = (int)std::clamp((f.left - r.left) * (long long)b.w / w, 0LL, (long long)b.w), x1 = (int)std::clamp(((f.right - r.left) * (long long)b.w + w - 1) / w, 0LL, (long long)b.w), y0 = (int)std::clamp((f.top - r.top) * (long long)b.h / h, 0LL, (long long)b.h), y1 = (int)std::clamp(((f.bottom - r.top) * (long long)b.h + h - 1) / h, 0LL, (long long)b.h);
    if (x1 > x0) for (int y = y0; y < y1; y++) memset(b.px.data() + ((size_t)y * b.w + x0) * 4, 0, (size_t)(x1 - x0) * 4);
}

inline Bild vomSchirm(RECT r, int zw = 0, int zh = 0) {
    Bild b;
    int w = r.right - r.left, h = r.bottom - r.top;
    b.w = zw ? zw : w; b.h = zh ? zh : h;
    b.px.resize((size_t)b.w * b.h * 4);
    // Die Zeichenflaeche bleibt je Faden stehen und waechst nur. Vorher wird sie schwarz, damit nichts vom letzten Bild stehen bleibt.
    struct Flaeche { HDC m = nullptr; HBITMAP hb = nullptr; HGDIOBJ alt = nullptr; uint8_t* bits = nullptr; int w = 0, h = 0; void weg() { if (m) { SelectObject(m, alt); DeleteObject(hb); DeleteDC(m); } m = nullptr; bits = nullptr; w = h = 0; } ~Flaeche() { weg(); } }; thread_local Flaeche fl;
    if (b.w < 1 || b.h < 1) return b; HDC s = GetDC(nullptr);
    if (b.w > fl.w || b.h > fl.h) { const int fw = std::max(b.w, fl.w), fh = std::max(b.h, fl.h); fl.weg(); fl.m = CreateCompatibleDC(s); BITMAPINFO bi{}; bi.bmiHeader = { sizeof(BITMAPINFOHEADER), fw, -fh, 1, 32, BI_RGB }; void* bits = nullptr; fl.hb = CreateDIBSection(fl.m, &bi, DIB_RGB_COLORS, &bits, nullptr, 0); if (!fl.hb) { DeleteDC(fl.m); fl.m = nullptr; ReleaseDC(nullptr, s); return b; } fl.alt = SelectObject(fl.m, fl.hb); fl.bits = (uint8_t*)bits; fl.w = fw; fl.h = fh; SetStretchBltMode(fl.m, HALFTONE); SetBrushOrgEx(fl.m, 0, 0, nullptr); }
    HDC m = fl.m; const size_t zeile = (size_t)b.w * 4, schritt = (size_t)fl.w * 4; for (int y = 0; y < b.h; y++) memset(fl.bits + y * schritt, 0, zeile);
    if (b.w == w && b.h == h) BitBlt(m, 0, 0, w, h, s, r.left, r.top, SRCCOPY);
    else StretchBlt(m, 0, 0, b.w, b.h, s, r.left, r.top, w, h, SRCCOPY);
    GdiFlush();
    for (int y = 0; y < b.h; y++) memcpy(&b.px[y * zeile], fl.bits + y * schritt, zeile);
    ReleaseDC(nullptr, s); if ((size_t)fl.w * fl.h > 1500000) fl.weg(); // ganz grosse Bilder sind selten
    if (streamen) for (auto& e : eigeneFenster) if (const HWND f = e; f && IsWindowVisible(f)) { if (f == menueFenster) { std::lock_guard l(menueKastenM); for (auto& q : menueKasten) schwaerze(b, r, q); } else if (RECT q; GetWindowRect(f, &q)) schwaerze(b, r, q); }
    return b;
}

// Hier haengen die Schilder gefundener Items, wenn man sie anschaut.
inline RECT bereichItem(int w, int h) { return { w / 2 - 480, h * 25 / 100, w / 2 + 480, h * 88 / 100 }; }
// Die Zahlen fuer Leben, Ruestung und Energie links unten, immer gleich weit vom Rand.
inline RECT bereichWerte(int w, int h) { return { 12, h - 170, std::min(w, 320), h - 142 }; }
// Ausschnitt fuers Foto: Schild in der Mitte und die Kaesten rechts sind drauf, der Chat links nicht.
inline RECT bereichFoto(int w, int h) { return { w / 5, h * 12 / 100, w, h * 92 / 100 }; }
// cl_showpos steht oben, wie weit rechts haengt von der Version ab. Der Leser ist schnell genug fuer den ganzen Rand.
inline RECT bereichPos(int w, int) { return { 0, 0, w, 130 }; }

// Waffen haben ein hellblaues Schild mit weisser Schrift. Sucht das Schild, das der Bildmitte am naechsten ist.
inline std::optional<RECT> waffenSchild(const Bild& b) {
    const int s = 2, w = b.w / s, h = b.h / s;
    std::vector<char> m((size_t)w * h);
    for (int y = 0; y < h; y++) for (int x = 0; x < w; x++) {
        const uint8_t* p = &b.px[((size_t)y * s * b.w + x * s) * 4]; int bl = p[0], gr = p[1], ro = p[2];
        m[(size_t)y * w + x] = bl > 170 && gr > 120 && gr < bl && ro < 110 && bl - ro > 100;
    }
    std::optional<RECT> best; double bd = 1e9; std::vector<int> st;
    for (int i = 0; i < w * h; i++) if (m[i] == 1) {
        int x0 = w, x1 = 0, y0 = h, y1 = 0, n = 0; st = { i }; m[i] = 2;
        while (!st.empty()) {
            int k = st.back(); st.pop_back(); int x = k % w, y = k / w; n++;
            x0 = std::min(x0, x); x1 = std::max(x1, x); y0 = std::min(y0, y); y1 = std::max(y1, y);
            if (x > 0 && m[k - 1] == 1) { m[k - 1] = 2; st.push_back(k - 1); } if (x < w - 1 && m[k + 1] == 1) { m[k + 1] = 2; st.push_back(k + 1); }
            if (y > 0 && m[k - w] == 1) { m[k - w] = 2; st.push_back(k - w); } if (y < h - 1 && m[k + w] == 1) { m[k + w] = 2; st.push_back(k + w); }
        }
        int bw = x1 - x0 + 1, bh = y1 - y0 + 1;
        if (bw < 20 || bh < 7 || bh > 60 || bw < bh * 3 / 2 || n < bw * bh * 3 / 10) continue;
        double d = std::hypot((x0 + x1) / 2. - w / 2., (y0 + y1) / 2. - h * .4);
        if (d < bd) { bd = d; best = RECT{ x0 * s, y0 * s, (x1 + 1) * s, (y1 + 1) * s }; }
    }
    return best;
}

// Rechts im Kasten steht beim Aufheben der genaue Name.
inline RECT bereichAufheben(int w, int h) { return { w - h * 38 / 100, h * 35 / 100, w, h * 76 / 100 }; }

// Findet Kaesten im Stil des Server-HUDs an ihren hellen Eckklammern. Der Aufheben-Kasten schliesst 12 Pixel
// vor dem Bildrand ab. Namen ueber Spielern und die Sprechliste haben keinen oder einen Kasten an anderer Stelle.
inline std::vector<RECT> kaesten(const Bild& b, int randVon, int randBis) {
    std::vector<RECT> r;
    auto g = [&](int x, int y) { if (x < 0 || y < 0 || x >= b.w || y >= b.h) return 0; auto* p = &b.px[((size_t)y * b.w + x) * 4]; return (int)min3(p[0], p[1], p[2]); };
    auto ecke = [&](int x, int y, int dx, int dy) { // Winkel aus zwei hellen Armen, innen dunkel
        for (int i = 0; i < 6; i++) if (g(x + dx * i, y) < 160 || g(x, y + dy * i) < 160) return false;
        return g(x + dx * 4, y + dy * 4) < 115;
    };
    for (int x = b.w - randVon; x >= b.w - randBis; x--) for (int y = 0; y < b.h - 20; y++) {
        if (g(x, y) < 160 || !ecke(x, y, -1, 1)) continue;
        for (int h = 20; h < 64; h++) {
            if (!ecke(x, y + h, -1, -1)) continue;
            for (int l = x - 60; l >= 0; l--) if (g(l, y) >= 160 && ecke(l, y, 1, 1) && ecke(l, y + h, 1, -1)) {
                bool neu = true; for (auto& q : r) neu &= std::abs(q.top - y) > 4;
                if (neu) r.push_back({ l, y, x + 1, y + h + 1 });
                break;
            }
            break;
        }
    }
    return r;
}

// Liest "pos: x y z" Zeichen fuer Zeichen. Die Engine malt mit GDI in Lucida Console ohne Glaettung und mit
// schwarzem Rand, also sehen die Zeichen immer gleich aus. Normale Texterkennung schafft diese Groesse nicht.
class PosLeser {
public:
    struct Stand { Ort3 p; std::optional<std::pair<float, float>> winkel; RECT feld{}; };
    std::optional<Ort3> lies(const Bild& b) { auto s = liesStand(b); return s ? std::optional(s->p) : std::nullopt; }
    // Position, Blickrichtung und wo die Anzeige steht. Mit dem Feld geht es beim naechsten Mal viel schneller.
    std::optional<Stand> liesStand(const Bild& b) {
        if (saetze_.empty()) for (int g : { 10, 15, 20, 14, 12 }) saetze_.push_back(baue(g));
        std::vector<uint8_t> hell((size_t)b.w * b.h);
        for (size_t i = 0; i < hell.size(); i++) hell[i] = min3(b.px[i * 4], b.px[i * 4 + 1], b.px[i * 4 + 2]);
        for (auto& s : saetze_) for (int y = 1; y + s.h < b.h; y++) for (int x = 1; x + s.vor * 12 < b.w; x++) {
            bool da = true;
            for (int i = 0; da && i < 4; i++) da = fehler(hell, b, s.z.at(L"pos:"[i]), x + i * s.vor, y) <= 2;
            if (!da) continue;
            auto zeile = [&](const wchar_t* wort, int x, int y) {
                std::wstring t = wort; int px = x + 4 * s.vor, leer = 0;
                while (px + s.vor < b.w - 1 && leer < 4 && t.size() < 48) {
                    wchar_t best = L' '; int bf = 3, bx = px;
                    for (int d : { 0, -1, 1 }) for (wchar_t c : std::wstring_view(L"0123456789-.")) {
                        int f = fehler(hell, b, s.z.at(c), px + d, y);
                        if (f < bf) { bf = f; best = c; bx = px + d; }
                    }
                    t += best; leer = best == L' ' ? leer + 1 : 0; px = bx + s.vor;
                }
                return t; };
            auto p = deutePosition({ zeile(L"pos:", x, y) }); if (!p) continue;
            Stand r{ *p, {}, { x - 6, y - 4, x + 46 * s.vor, y + 3 * s.h + 14 } };
            for (int dy = s.h - 4; dy < s.h * 2 && !r.winkel; dy++) for (int dx : { 0, -1, 1, -2, 2 }) {
                if (y + dy + s.h >= b.h || x + dx < 1) continue; int f = 0; for (int i = 0; f < 9 && i < 4; i++) { int e = fehler(hell, b, s.z.at(L"ang:"[i]), x + dx + i * s.vor, y + dy); f = e > 2 ? 9 : f; }
                if (f < 9) if (auto w = deuteWinkel(zeile(L"ang:", x + dx, y + dy))) { r.winkel = w; break; } }
            return r;
        }
        return {};
    }
    // Fuer Tests: malt Text so, wie die Engine es tut.
    static void male(Bild& b, const std::wstring& t, int x, int y, int groesse) {
        Satz s = baue(groesse, t);
        for (size_t i = 0; i < t.size(); i++) { auto& z = s.z.at(t[i]); int ox = x + (int)i * s.vor;
            for (auto [px, py] : z.rand) setze(b, ox + px, y + py, 0); for (auto [px, py] : z.an) setze(b, ox + px, y + py, 255); }
    }
private:
    struct Zeichen { std::vector<std::pair<int, int>> an, rand; };
    struct Satz { int vor = 0, h = 0; std::map<wchar_t, Zeichen> z; };
    std::vector<Satz> saetze_;
    static void setze(Bild& b, int x, int y, uint8_t v) { if (x >= 0 && y >= 0 && x < b.w && y < b.h) memset(&b.px[((size_t)y * b.w + x) * 4], v, 3); }
    static int fehler(const std::vector<uint8_t>& h, const Bild& b, const Zeichen& z, int x, int y) {
        int f = 0;
        for (auto [px, py] : z.an) { int u = x + px, v = y + py; if (u < 0 || v < 0 || u >= b.w || v >= b.h || h[(size_t)v * b.w + u] < 190) if (++f > 2) return 9; }
        for (auto [px, py] : z.rand) { int u = x + px, v = y + py; if (u < 0 || v < 0 || u >= b.w || v >= b.h || h[(size_t)v * b.w + u] > 120) if (++f > 2) return 9; }
        return f;
    }
    static Satz baue(int g, const std::wstring& zeichen = L"angpos:0123456789-.") {
        Satz s; HDC dc = CreateCompatibleDC(nullptr);
        HFONT f = CreateFontW(g, 0, 0, 0, 0, 0, 0, 0, ANSI_CHARSET, OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS, NONANTIALIASED_QUALITY, DEFAULT_PITCH | FF_DONTCARE, L"Lucida Console");
        BITMAPINFO bi{}; bi.bmiHeader = { sizeof(BITMAPINFOHEADER), 48, -48, 1, 32, BI_RGB }; uint32_t* px = nullptr;
        HBITMAP bm = CreateDIBSection(dc, &bi, DIB_RGB_COLORS, (void**)&px, nullptr, 0);
        auto ab = SelectObject(dc, bm); auto af = SelectObject(dc, f);
        SetTextColor(dc, 0xFFFFFF); SetBkColor(dc, 0); SIZE m; GetTextExtentPoint32W(dc, L"0", 1, &m); s.vor = m.cx; s.h = m.cy + 1;
        for (wchar_t c : zeichen) {
            if (s.z.count(c)) continue;
            memset(px, 0, 48 * 48 * 4); TextOutW(dc, 4, 4, &c, 1); GdiFlush();
            auto an = [&](int x, int y) { return x >= 0 && y >= 0 && x < 48 && y < 48 && (px[y * 48 + x] & 0xFF) > 127; };
            Zeichen z;
            for (int y = 0; y < 48; y++) for (int x = 0; x < 48; x++) {
                if (an(x, y)) { z.an.push_back({ x - 4, y - 4 }); continue; }
                bool n = false; for (int j = -1; j <= 1; j++) for (int i = -1; i <= 1; i++) n |= an(x + i, y + j);
                if (n && x - 4 >= 0 && x - 4 < s.vor) z.rand.push_back({ x - 4, y - 4 }); // nur eigene Spalte, daneben steht das naechste Zeichen
            }
            s.z[c] = z;
        }
        SelectObject(dc, ab); SelectObject(dc, af); DeleteObject(bm); DeleteObject(f); DeleteDC(dc);
        return s;
    }
};

// ---------- Bilddateien ----------
inline ComPtr<IWICImagingFactory> wic() {
    ComPtr<IWICImagingFactory> f;
    CoCreateInstance(CLSID_WICImagingFactory, nullptr, CLSCTX_INPROC_SERVER, IID_PPV_ARGS(&f));
    return f;
}
inline std::optional<Bild> ladeBild(const std::wstring& pfad) {
    auto f = wic(); ComPtr<IWICBitmapDecoder> d; ComPtr<IWICBitmapFrameDecode> fr; ComPtr<IWICFormatConverter> c;
    if (!f || FAILED(f->CreateDecoderFromFilename(pfad.c_str(), nullptr, GENERIC_READ, WICDecodeMetadataCacheOnDemand, &d))) return {};
    if (FAILED(d->GetFrame(0, &fr)) || FAILED(f->CreateFormatConverter(&c))) return {};
    if (FAILED(c->Initialize(fr.Get(), GUID_WICPixelFormat32bppBGR, WICBitmapDitherTypeNone, nullptr, 0, WICBitmapPaletteTypeCustom))) return {};
    UINT w, h; c->GetSize(&w, &h);
    Bild b; b.w = w; b.h = h; b.px.resize((size_t)w * h * 4);
    if (FAILED(c->CopyPixels(nullptr, w * 4, (UINT)b.px.size(), b.px.data()))) return {};
    return b;
}
inline bool speichereBild(const Bild& b, const std::filesystem::path& pfad, const GUID& format) {
    std::error_code e; std::filesystem::create_directories(pfad.parent_path(), e);
    auto f = wic(); ComPtr<IWICStream> s; ComPtr<IWICBitmapEncoder> en; ComPtr<IWICBitmapFrameEncode> fr; ComPtr<IWICBitmap> bm;
    if (!f || FAILED(f->CreateStream(&s)) || FAILED(s->InitializeFromFilename(pfad.c_str(), GENERIC_WRITE))) return false;
    if (FAILED(f->CreateEncoder(format, nullptr, &en)) || FAILED(en->Initialize(s.Get(), WICBitmapEncoderNoCache))) return false;
    if (FAILED(en->CreateNewFrame(&fr, nullptr)) || FAILED(fr->Initialize(nullptr))) return false;
    fr->SetSize(b.w, b.h);
    f->CreateBitmapFromMemory(b.w, b.h, GUID_WICPixelFormat32bppBGR, b.w * 4, (UINT)b.px.size(), (BYTE*)b.px.data(), &bm);
    return bm && SUCCEEDED(fr->WriteSource(bm.Get(), nullptr)) && SUCCEEDED(fr->Commit()) && SUCCEEDED(en->Commit());
}

// ---------- Texterkennung (in Windows eingebaut, laeuft nur auf diesem PC) ----------
class Leser {
public:
    Leser() {
        using namespace winrt::Windows;
        try {
            m_ = Media::Ocr::OcrEngine::TryCreateFromLanguage(Globalization::Language(L"de-DE"));
            if (!m_) m_ = Media::Ocr::OcrEngine::TryCreateFromUserProfileLanguages();
        } catch (...) {}
    }
    bool bereit() const { return (bool)m_; }

    struct Zeile { float y; std::wstring t; }; // y = Mitte im Bild
    std::vector<std::wstring> lies(const Bild& b, int f = 2, float ab = 120, float bis = 220) { std::vector<std::wstring> r; for (auto& z : zeilen(b, f, ab, bis)) r.push_back(std::move(z.t)); return r; }
    std::vector<Zeile> zeilen(const Bild& b, int f = 2, float ab = 120, float bis = 220) {
        std::vector<Zeile> r;
        if (!m_ || b.w < 8 || b.h < 8) return r;
        // Die Spieltexte sind weiss: nur helle, graue Pixel behalten, doppelt so gross, schwarz auf weiss.
        size_t hell = 0; schrift::grau(b.px.data(), (size_t)b.w * b.h, grau_, hell);
        if (hell < 60 || hell > grau_.size() * 45 / 100) return r; // nichts oder nur helle Wand
        const int rand = 24;
        const int w = b.w * f + rand * 2, h = b.h * f + rand * 2;
        schrift::gross(grau_, b.w, b.h, f, ab, bis, rand, gross_);
        // Steht genau dasselbe Bild noch da, kommt auch derselbe Text heraus.
        const uint64_t kenn = schrift::kennzahl(gross_); for (auto& q : zuletzt_) if (q.kenn == kenn && q.w == w && q.f == f && q.bild == gross_) { q.wann = ++takt_; return q.r; }
        try {
            using namespace winrt::Windows;
            Graphics::Imaging::SoftwareBitmap sb(Graphics::Imaging::BitmapPixelFormat::Bgra8, w, h, Graphics::Imaging::BitmapAlphaMode::Ignore);
            { auto lb = sb.LockBuffer(Graphics::Imaging::BitmapBufferAccessMode::Write); const auto pl = lb.GetPlaneDescription(0); auto ref = lb.CreateReference(); uint8_t* z = nullptr; uint32_t n = 0; if (FAILED(ref.as<schrift::Zugriff>()->GetBuffer(&z, &n))) return r;
              for (int y = 0; y < h; y++) schrift::bunt(&gross_[(size_t)y * w], w, z + pl.StartIndex + (size_t)y * pl.Stride); ref.Close(); lb.Close(); }
            struct Z { float y, x; std::wstring t; };
            std::vector<Z> zs;
            for (auto const& l : m_.RecognizeAsync(sb).get().Lines()) {
                float y = 0, x = 1e9f; int n = 0;
                for (auto const& wo : l.Words()) { auto q = wo.BoundingRect(); y += q.Y + q.Height / 2; x = std::min(x, q.X); n++; }
                zs.push_back({ n ? y / n : 0, x, std::wstring(l.Text()) });
            }
            std::sort(zs.begin(), zs.end(), [](auto& a, auto& c) { return a.y < c.y; });
            // Stuecke auf gleicher Hoehe gehoeren zu einer Zeile.
            for (size_t i = 0; i < zs.size();) {
                size_t j = i + 1;
                while (j < zs.size() && zs[j].y - zs[i].y < 7 * f) j++;
                std::sort(zs.begin() + i, zs.begin() + j, [](auto& a, auto& c) { return a.x < c.x; });
                std::wstring t; const float yz = (zs[i].y - rand) / f;
                for (; i < j; i++) t += (t.empty() ? L"" : L" ") + zs[i].t;
                r.push_back({ yz, t });
            }
            if (gross_.size() <= 1300000) { if (zuletzt_.size() < 8) zuletzt_.emplace_back(); else std::iter_swap(std::min_element(zuletzt_.begin(), zuletzt_.end(), [](auto& p, auto& q) { return p.wann < q.wann; }), zuletzt_.end() - 1); auto& q = zuletzt_.back(); q.kenn = kenn; q.w = w; q.f = f; q.wann = ++takt_; q.bild.swap(gross_); q.r = r; }
        } catch (...) {}
        return r;
    }
private:
    winrt::Windows::Media::Ocr::OcrEngine m_{ nullptr }; std::vector<uint8_t> grau_, gross_;
    struct Gelesen { uint64_t kenn = 0; int w = 0, f = 0; long long wann = 0; std::vector<uint8_t> bild; std::vector<Zeile> r; }; std::vector<Gelesen> zuletzt_; long long takt_ = 0;
};

inline std::optional<Werte> liesWerte(Leser& l, const Bild& b) { return deuteWerte(l.lies(b, 3)); }

// Name des Items, das man gerade anschaut. Waffen erkennt man am blauen Schild.
struct ItemSchild { std::wstring name; bool waffe = false; };
inline ItemSchild liesItem(Leser& l, const Bild& b, bool ganz = true) {
    if (auto r = waffenSchild(b)) {
        auto z = l.lies(b.ausschnitt(*r), 3);
        std::wstring n; for (auto& t : z) n += (n.empty() ? L"" : L" ") + trim(t);
        if (norm(n).size() >= 2) return { schildName(n), true };
    }
    // Erst streng (nur reines Weiss, hilft vor hellen Waenden), dann grosszuegiger.
    // Zuerst nur rund ums Fadenkreuz, das geht viel schneller. Kleine Schilder dort noch einmal groesser.
    if (b.w > 700 && b.h > 420) {
        const auto m = b.ausschnitt({ b.w / 2 - 330, b.h * 2 / 100, b.w / 2 + 330, b.h * 62 / 100 });
        for (int f : { 2, 3 }) if (auto n = deuteItem(l.lies(m, f)); !n.empty()) return { schildName(n), false };
        if (!ganz) return {};
    }
    for (auto [ab, bis] : { std::pair{ 175.f, 235.f }, { 120.f, 220.f } })
        if (auto n = deuteItem(l.lies(b, 2, ab, bis)); !n.empty()) return { schildName(n), false };
    return {};
}

// Namen in den Aufheben-Kaesten rechts.
inline std::vector<std::wstring> liesKaesten(Leser& l, const Bild& b) {
    std::vector<std::wstring> r;
    for (auto k : kaesten(b, 5, 22)) {
        InflateRect(&k, -3, -3);
        std::wstring t; for (auto& z : l.lies(b.ausschnitt(k))) t += (t.empty() ? L"" : L" ") + z;
        if (auto n = deuteAufgehoben(t); !n.empty()) r.push_back(n);
    }
    return r;
}

// ---------- console.log (nur wenn GMod mit -condebug gestartet wurde) ----------
inline std::set<std::wstring> steamOrdner() {
    wchar_t b[MAX_PATH]; DWORD n = sizeof b;
    if (RegGetValueW(HKEY_CURRENT_USER, L"Software\\Valve\\Steam", L"SteamPath", RRF_RT_REG_SZ, nullptr, b, &n)) return {};
    std::set<std::wstring> libs{ b };
    std::ifstream f(std::filesystem::path(b) / L"steamapps" / L"libraryfolders.vdf", std::ios::binary);
    std::string s((std::istreambuf_iterator<char>(f)), {});
    static const std::regex re("\"path\"\\s+\"([^\"]+)\"");
    for (std::sregex_iterator i(s.begin(), s.end(), re), e; i != e; ++i) libs.insert(std::regex_replace(weit((*i)[1]), std::wregex(L"\\\\\\\\"), L"\\"));
    return libs;
}

class Konsole {
public:
    bool aktiv() const { return aktiv_; }
    Konsole() = default;
    explicit Konsole(std::filesystem::path p) : pfade_{ p } {} // fuer Tests
    std::vector<std::wstring> neue(Zeit t) {
        std::vector<std::wstring> r;
        if (pfade_.empty()) suche();
        if (t - geprueft_ > 3000) {
            geprueft_ = t;
            std::filesystem::path best; std::filesystem::file_time_type bz{};
            for (auto& p : pfade_) {
                std::error_code e; auto z = std::filesystem::last_write_time(p, e);
                if (!e && (best.empty() || z > bz)) { best = p; bz = z; }
            }
            if (best != offen_) { offen_ = best; pos_ = -1; }
            if (!best.empty() && std::filesystem::file_time_type::clock::now() - bz < std::chrono::minutes(2)) gewachsen_ = t;
            // Windows traegt die Aenderungszeit offener Dateien verspaetet nach, darum zaehlt auch, ob die Datei waechst.
            aktiv_ = !best.empty() && t - gewachsen_ < 10 * 60000;
        }
        if (offen_.empty()) return r;
        HANDLE h = CreateFileW(offen_.c_str(), GENERIC_READ, FILE_SHARE_READ | FILE_SHARE_WRITE | FILE_SHARE_DELETE, nullptr, OPEN_EXISTING, 0, nullptr);
        if (h == INVALID_HANDLE_VALUE) return r;
        LARGE_INTEGER g; GetFileSizeEx(h, &g);
        if (pos_ < 0) pos_ = g.QuadPart;                 // nur Neues lesen, nie den alten Chat
        if (g.QuadPart < pos_) { pos_ = 0; rest_.clear(); }
        if (g.QuadPart > pos_) {
            gewachsen_ = t; aktiv_ = true;
            LARGE_INTEGER p; p.QuadPart = pos_; SetFilePointerEx(h, p, nullptr, FILE_BEGIN);
            std::string buf((size_t)std::min<long long>(g.QuadPart - pos_, 1 << 20), 0); DWORD n = 0;
            if (ReadFile(h, buf.data(), (DWORD)buf.size(), &n, nullptr)) { pos_ += n; rest_.append(buf, 0, n); }
            size_t a = 0, e;
            while ((e = rest_.find('\n', a)) != std::string::npos) { r.push_back(trim(weit(rest_.substr(a, e - a)))); a = e + 1; }
            rest_.erase(0, a);
        }
        CloseHandle(h);
        return r;
    }
private:
    std::vector<std::filesystem::path> pfade_; std::filesystem::path offen_;
    long long pos_ = -1; std::string rest_; Zeit geprueft_ = -99999, gewachsen_ = -9999999; bool aktiv_ = false;
    void suche() {
        auto libs = steamOrdner(); if (libs.empty()) { pfade_.push_back(L"?"); return; }
        for (auto& l : libs) for (auto o : { L"garrysmod\\console.log", L"console.log" })
            pfade_.push_back(std::filesystem::path(l) / L"steamapps\\common\\GarrysMod" / o);
    }
};

// ---------- Hintergrund-Leser ----------
struct Status { bool gmodDa = false, vorne = false, ocr = false, konsole = false, sucht = false, position = false; int x = 0, y = 0; bool operator==(const Status&) const = default; };

inline bool istGmod(HWND h) {
    wchar_t c[64], t[128];
    if (!IsWindowVisible(h) || !GetClassNameW(h, c, 64) || wcscmp(c, L"Valve001")) return false;
    GetWindowTextW(h, t, 128);
    return wcsstr(t, L"Garry") != nullptr;
}
inline HWND gmodFenster() { // Viele Stellen fragen mehrmals pro Sekunde. Alle Fenster durchgehen kostet, darum gilt ein gefundenes weiter, solange es noch da ist, und ein "nicht da" fuer einen Augenblick.
    static std::atomic<HWND> da{ nullptr }; static std::atomic<ULONGLONG> wann{ 0 }; const ULONGLONG j = GetTickCount64(), alt = j - wann; const HWND v = da;
    if (v ? alt < 1000 && istGmod(v) : alt < 90) return v;
    HWND r = nullptr; EnumWindows([](HWND h, LPARAM p) -> BOOL { if (!istGmod(h)) return TRUE; *(HWND*)p = h; return FALSE; }, (LPARAM)&r); da = r; wann = j; return r;
}
inline RECT innen(HWND h) {
    RECT r{}; GetClientRect(h, &r); POINT p{ 0, 0 }; ClientToScreen(h, &p); OffsetRect(&r, p.x, p.y); return r;
}
inline RECT versetzt(RECT a, const RECT& basis) { OffsetRect(&a, basis.left, basis.top); return a; }

// Bilder von einer Suche, die sich die KI ansehen soll.
struct KiBilder { Zeit id = 0, zeit = 0; std::wstring ort; bool verpasst = false; std::vector<Bild> bilder; std::optional<Ort3> pos; std::optional<Strahl> blick; };

// Auf hellem Grund (Schnee, helle Wand) geht der Kasten sonst unter: lange helle Streifen sind keine Schrift und kommen weg, auch der Strich unter dem Titel.
inline Bild ohneFlaechen(Bild b, int lang) {
    for (int y = 0; y < b.h; y++) { auto* z = &b.px[(size_t)y * b.w * 4]; for (int x = 0, a = 0; x <= b.w; x++) if (x == b.w || min3(z[x * 4], z[x * 4 + 1], z[x * 4 + 2]) <= 120) { if (x - a > lang) memset(z + a * 4, 0, (size_t)(x - a) * 4); a = x + 1; } } return b;
}
inline std::vector<std::wstring> liesNlr(Leser& l, const Bild& b0) { // b0 = bereichNlr
    if (b0.w < 8 || b0.h < 8) return {}; const auto b = ohneFlaechen(b0, std::max(24, b0.h / 10)); const int f = b.h < 170 ? 3 : 2; auto z = l.lies(b, f); if (!nlrKasten(z)) return z;
    for (auto& s : z) for (size_t i = 1; i + 1 < s.size(); i++) if (s[i] == L':' && iswdigit(s[i - 1]) && iswdigit(s[i + 1])) return z;
    if (deuteNlr(z) == 0) return z; auto z2 = l.lies(b, 5 - f); return deuteNlr(z2) ? z2 : z; // Titel da, aber keine saubere Zeit: noch einmal in anderer Groesse
}
inline Code liesCode(Leser& l, const Bild& b) { const auto z = l.lies(farblos(b)); if (auto c = deuteCode(z); c != Code::Unbekannt) return c; std::wstring t; for (auto& s : z) t += norm(s); return enthaelt(t, L"status", 2) ? codeFarbe(b) : Code::Unbekannt; }
// ---------- Aufsaetzelager und VIP-Fenster ----------
// Beide stehen in der Mitte vom Bildschirm und sind 600 breit. Unter dem dunklen Titel laeuft eine rote Linie, an ihr erkennt man sie sofort.
inline RECT bereichLinie(int w, int h) { return { w / 2 - 280, h / 2 - 190, w / 2 - 240, h / 2 - 40 }; }
inline int roteLinie(const Bild& b) { // Zeile im Bild oder -1
    for (int y = 1; y + 1 < b.h; y++) { auto rot = [&](int z) { int n = 0; for (int x = 0; x < b.w; x++) { const uint8_t* q = &b.px[((size_t)z * b.w + x) * 4]; n += q[2] > 150 && q[2] - q[1] > 80 && q[2] - q[0] > 80; } return n; }; if (rot(y) >= b.w * 9 / 10 && rot(y - 1) < b.w / 4 && rot(y + 1) < b.w / 4) return y; } return -1;
}
struct Fenster600 { std::vector<std::wstring> lager; std::optional<bool> vip; };
inline std::optional<bool> deuteVip(const std::vector<std::wstring>& z) { std::wstring t; for (auto& s : z) t += norm(s); if (enthaelt(t, L"dubistbereitsvip", 1)) return true; if (enthaelt(t, L"dubistnochkeinvip", 1) || enthaelt(t, L"deinvipistabgelaufen", 2)) return false; return {}; }
template <class K> Fenster600 liesFenster600(Leser& l, int w, int h, K kamera) {
    Fenster600 r; if (w < 640 || h < 480) return r; const auto s = bereichLinie(w, h); const int y = roteLinie(kamera(s)); if (y < 0) return r; const int an = s.top + y - 23, hoch = (h / 2 - an) * 2; // so hoch ist das Fenster
    if (hoch < 380) { r.vip = deuteVip(l.lies(farblos(kamera(RECT{ w / 2 - 295, an + 26, w / 2 + 295, an + 78 })))); return r; }
    bool titel = false; for (auto& t : l.lies(kamera(RECT{ w / 2 - 298, an + 2, w / 2 - 60, an + 22 }), 3)) titel |= enthaelt(norm(t), norm(L"Aufsätzelager").c_str(), 3); if (!titel) return r;
    // Die Schrift ist klein und kantig. Zweimal verschieden gross gelesen, findet Windows fast immer beide Namen.
    std::vector<Leser::Zeile> v; const Bild b = kamera(RECT{ w / 2 - 262, an + 28, w / 2 - 58, an + 396 }); for (auto [ab, f] : { std::pair{ 4, 4 }, { 0, 3 } }) for (auto& t : l.zeilen(b.ausschnitt({ ab, 0, b.w, b.h }), f)) { if (enthaelt(norm(t.t), L"schnellkauf", 2)) break; v.push_back(t); }
    std::stable_sort(v.begin(), v.end(), [](auto& p, auto& q) { return p.y < q.y - 8; }); for (auto& t : v) r.lager.push_back(trim(t.t)); return r;
}
// ---------- Scoreboard ----------
// Es ist 90 % so breit und hoch wie der Bildschirm und liegt in der Mitte. Oben stehen zwei helle Linien im Abstand von 30, daran erkennt man es sofort.
struct BrettOrt { int x, y, w, h; };
inline BrettOrt brettOrt(int w, int h) { const int b = w * 9 / 10, q = h * 9 / 10; return { (w - b) / 2, (h - q) / 2, b, q }; }
inline RECT bereichBrettKopf(int w, int h) { const auto o = brettOrt(w, h); return { w / 2 - 200, o.y + 34, w / 2 + 200, o.y + 80 }; }
inline RECT bereichBrettFuss(int w, int h) { const auto o = brettOrt(w, h); return { w / 2 - 260, o.y + o.h - 27, w / 2 + 260, o.y + o.h }; } // "Spieler: 66/128 · Teammitglieder: 4"
inline bool brettOffen(const Bild& b) { // eine helle Wand ist keine Linie, darum darf sie hoechstens vier Punkte dick sein
    int erste = -1, dick = 0; for (int y = 0; y < b.h; y++) { int hell = 0; for (int x = 0; x < b.w; x++) { const uint8_t* q = &b.px[((size_t)y * b.w + x) * 4]; hell += min3(q[0], q[1], q[2]) >= 196 && max3(q[0], q[1], q[2]) - min3(q[0], q[1], q[2]) <= 50; } if (hell >= b.w * 97 / 100) { dick++; continue; } if (!dick) continue; const int an = y - dick; const bool linie = dick <= 4; dick = 0; if (!linie) { erste = -1; continue; } if (erste >= 0 && an - erste >= 28 && an - erste <= 33) return true; erste = an; } return false;
}
template <class K> Bild fussVomBrett(int w, int h, K kamera) { if (w < 1000 || h < 700 || !brettOffen(kamera(bereichBrettKopf(w, h)))) return {}; return kamera(bereichBrettFuss(w, h)); }
// Jede Zeile hat die Farbe des Berufs, die Schrift ist mal hell, mal dunkel. Darum zaehlt, wie stark ein Punkt von der Zeile abweicht.
inline Bild brettSchrift(Bild b) {
    std::vector<uint8_t> v(b.w); for (int y = 0; y < b.h; y++) { uint8_t* z = &b.px[(size_t)y * b.w * 4]; auto lum = [&](int x) { return (z[x * 4] * 29 + z[x * 4 + 1] * 150 + z[x * 4 + 2] * 77) >> 8; }; for (int x = 0; x < b.w; x++) v[x] = (uint8_t)lum(x); auto s = v; std::nth_element(s.begin(), s.begin() + s.size() / 2, s.end()); const int m = s[s.size() / 2], spiel = std::max(40, std::max(255 - m, m > 140 ? 0 : m)); for (int x = 0; x < b.w; x++) { const int d = std::min(255, std::abs(v[x] - m) * 255 / spiel); z[x * 4] = z[x * 4 + 1] = z[x * 4 + 2] = (uint8_t)d; } } return b;
}
// Schwache Schrift (dunkle Zeile, das graue Feld zum Sortieren) bis ganz hell ziehen, sonst haelt die Texterkennung das Bild fuer leer.
inline Bild kraeftig(Bild b) { int m = 60; for (size_t i = 0; i < b.px.size(); i += 4) m = std::max<int>(m, b.px[i]); for (size_t i = 0; i < b.px.size(); i += 4) b.px[i] = b.px[i + 1] = b.px[i + 2] = (uint8_t)std::min(255, b.px[i] * 255 / m); return b; }
// kamera liefert einen Ausschnitt in Fensterkoordinaten. Leer = Scoreboard ist zu. Namen werden nur bei SCPs gelesen, die breachen koennen.
template <class K> std::optional<Brett> liesBrett(Leser& l, int w, int h, K kamera) {
    if (w < 1000 || h < 700 || !brettOffen(kamera(bereichBrettKopf(w, h)))) return {}; const auto o = brettOrt(w, h); Brett r; const int y0 = o.y + 80, y1 = o.y + o.h - 75;
    const Bild roh = kamera(RECT{ w / 2 - 190, y0, w / 2 + 190, y1 }), sp = brettSchrift(roh); auto zl = l.zeilen(sp, 2, 90, 200); if (zl.empty()) return {};
    // Die Zeilen liegen 31 auseinander. Fehlt eine dazwischen oder am Ende, wird sie noch einmal einzeln gelesen. Geht das nicht, ist der Blick nicht komplett.
    bool loch = false; int mal = 0; auto einzeln = [&](float y) { std::wstring t; const int a = std::max(0, (int)y - 15), e = std::min(sp.h, (int)y + 15); if (e - a >= 24 && mal++ < 8) for (auto& q : l.lies(kraeftig(sp.ausschnitt({ 0, a, sp.w, e })), 3, 90, 200)) t += q; return t; };
    for (size_t i = 0; i < zl.size(); i++) while (zl[i].y - (i ? zl[i - 1].y : 0) > 46) { const float y = zl[i].y - 31; auto t = einzeln(y); if (t.empty()) { loch = true; break; } zl.insert(zl.begin() + i, { y, t }); }
    while (zl.back().y < sp.h - 60) { const float y = zl.back().y + 31; auto t = einzeln(y); if (norm(t).size() < 3) break; zl.push_back({ y, t }); }
    std::vector<std::wstring> berufe; struct N { std::wstring nr; int y; }; std::vector<N> wer; // nr leer = AFK
    for (auto& z : zl) {
        auto t = trim(z.t); if (scpUnklar(t)) if (const auto t2 = trim(einzeln(z.y)); !scpBekannt(t2).empty()) t = t2; if (z.y > 10 && z.y < sp.h - 10) berufe.push_back(t); /* oben und unten angeschnittene Zeilen sagen nichts */ const auto n = scpBekannt(t); if (scpBreacht(n) == 1) { wer.push_back({ n, (int)z.y }); continue; } loch |= scpUnklar(t);
        if (norm(t) == L"afk") { const uint8_t* q = &roh.px[((size_t)std::clamp((int)z.y, 0, roh.h - 1) * roh.w + 4) * 4]; const int a = min3(q[0], q[1], q[2]), b = max3(q[0], q[1], q[2]); if (b - a <= 8 && a >= 150 && b <= 210) wer.push_back({ L"", (int)z.y }); } // grau wie alle SCPs
    }
    if (!wer.empty()) { // alle Namen in ein Bild untereinander, das liest Windows besser und schneller als jeden einzeln
        const int oben = std::max(0, wer.front().y - 14), breite = w / 2 - 195 - o.x - 40; const Bild links = kamera(RECT{ o.x + 40, y0 + oben, w / 2 - 195, y0 + std::min(sp.h, wer.back().y + 14) }); std::vector<Bild> st; int breit = 90; const int schritt = 44;
        for (auto& q : wer) { Bild b = kraeftig(brettSchrift(links.ausschnitt({ 0, std::max(0, q.y - 14 - oben), breite, std::min(links.h, q.y + 14 - oben) }))); for (int y = 0; y < b.h; y++) for (int x = b.w - 1; x > breit; x--) if (b.px[((size_t)y * b.w + x) * 4] > 130) { breit = x; break; } st.push_back(std::move(b)); }
        breit = std::min(breite, breit + 14); Bild g; g.w = breit; g.h = schritt * (int)st.size(); g.px.resize((size_t)g.w * g.h * 4); for (size_t i = 0; i < st.size(); i++) for (int y = 0; y < st[i].h; y++) memcpy(&g.px[((i * schritt + 8 + y) * g.w) * 4], &st[i].px[(size_t)y * st[i].w * 4], (size_t)breit * 4);
        std::vector<std::wstring> namen(wer.size()); for (auto& z : l.zeilen(g, 2, 90, 200)) { auto& n = namen[std::clamp((int)(z.y / schritt), 0, (int)wer.size() - 1)]; n += (n.empty() ? L"" : L" ") + trim(z.t); }
        for (size_t i = 0; i < wer.size(); i++) { if (namen[i].empty()) for (auto& q : l.lies(st[i].ausschnitt({ 0, 0, breit, st[i].h }), 3, 90, 200)) namen[i] += (namen[i].empty() ? L"" : L" ") + trim(q); if (wer[i].nr.empty()) r.afk.push_back(namen[i]); else r.scps.push_back({ wer[i].nr, namen[i] }); }
    }
    std::wstring so; for (auto& q : l.lies(kraeftig(brettSchrift(kamera(RECT{ o.x + 5, o.y + 5, o.x + 205, o.y + 30 }))), 2, 90, 200)) so += q + L" "; r.ganz = !loch && brettGanz(berufe, so, zl.back().y < sp.h - 60); return r;
}

#include "clip.h"

class Mitleser {
public:
    clip::Kamera clips; // nimmt jede Suche kurz auf und sucht danach Name und bestes Bild
    std::function<void(const Bild&)> tabFuss; std::function<void(const std::wstring&)> statusZeile;
    std::function<void(const Brett&)> brett; std::function<void(const BrettZeile&)> wechsel; std::atomic<bool> brettLesen = true, codeLesen = true; // andere SCPs: Scoreboard und "... ist nun SCP-049."
    std::function<void(const std::wstring&, const Strahl&, int)> gesperrt; // dieser Behaelter geht erst in so vielen Sekunden wieder
    std::function<void(const std::vector<std::wstring>&)> lager; std::function<void(bool)> vip; // offenes Aufsaetzelager, VIP-Fenster aus !vip
    std::function<bool()> kiAn; std::function<void(KiBilder)> kiBilder; // leer = keine KI
    // Beide Rueckrufe kommen aus dem Hintergrund-Thread.
    std::function<Zeit(std::wstring, Erg, std::wstring, std::optional<Ort3>, std::optional<Strahl>, bool& frage)> gefunden;
    std::function<void(Zeit, std::wstring, bool waffe, bool sicher)> benannt;
    std::function<void()> geaendert;
    std::function<void(Ort3)> ort; // jede gelesene Position
    // Ein Behaelter ist im Blick (Name) oder nichts ist im Blick (leer). Rueckgabe: Datei fuer ein Foto, falls eins gewuenscht ist.
    std::function<std::filesystem::path(const std::wstring&, const Strahl&)> gesehen;
    std::function<bool(const std::wstring&)> bekannt; // steht hier nur ein Name, ohne Hinweis zum Durchsuchen: ist das ein Behaelter?
    std::atomic<Zeit> imSpiel = 0; // wann zuletzt Position, Beruf oder Code zu lesen war
    std::atomic<bool> pause = false, fremd = false, dicht = false; bool steht() const { return pause || fremd; } /* fremd = anderer Server */ // dicht = Aufzeichnung laeuft, Position in jedem Durchgang lesen
    std::function<void(Leben)> leben; // nur bei einem Wechsel
    std::function<void(std::wstring)> beruf; std::atomic<bool> ruht = false; // Berufswechsel. ruht = gerade kein D-Klasse-Beruf, es wird nichts mitgezaehlt
    std::atomic<bool> scp = false; std::function<void(Code)> code; std::function<void()> freigabe; // nur als SCP: Code-Status und Breach-Nachricht im Chat
    std::function<void(Zeit)> nlr;    // wann die Sperre endet, abgelesen vom Bildschirm; 0 = abgelaufen
    std::function<void(Zeit)> ohneNlr; // so lange steht schon kein NLR-Kasten da, obwohl man lebt
    // Woher die Bilder kommen. Der Test setzt hier eine Bildfolge ein.
    std::function<std::optional<RECT>(bool& da)> fenster = [](bool& da) -> std::optional<RECT> {
        HWND h = gmodFenster(); da = h != nullptr;
        // Nur lesen, wenn GMod vorne ist. Sonst wuerden andere Fenster mitgelesen.
        // Das eigene Menue zaehlt mit, solange es in Aufnahmen fehlt: darunter ist GMod ganz zu sehen.
        const HWND v = GetForegroundWindow(); if (!h || IsIconic(h) || (v != h && !(v && v == menueFenster && !streamen))) return {};
        return innen(h);
    };
    std::function<Bild(RECT, int, int)> kamera = [](RECT r, int w, int h) { return vomSchirm(r, w, h); };

    Status status() { std::lock_guard l(m_); return s_; }
    void start() { clips.fenster = fenster; clips.kamera = kamera; clips.start(); th_ = std::thread([this] { lauf(); }); }
    void stopp() { ende_ = true; if (th_.joinable()) th_.join(); clips.stopp(); }
    ~Mitleser() { stopp(); }
private:
    std::thread th_; std::atomic<bool> ende_ = false; std::mutex m_; Status s_;

    Bild kamera0(RECT r) { return kamera(r, 0, 0); }
    void lauf() {
        winrt::init_apartment(winrt::apartment_type::multi_threaded);
        SetThreadPriority(GetCurrentThread(), THREAD_PRIORITY_BELOW_NORMAL); // das Spiel geht vor
        {
            Leser leser; Konsole kons; Tracker tr; PosLeser posLeser;
            std::optional<Ort3> pos; Zeit posZeit = 0; bool suchte = false; int posFehlt = 99;
            std::optional<RECT> feld; std::optional<Strahl> blick; Zeit blickZeit = 0; std::wstring blickOrt, blickVor; // wohin man zuletzt geschaut hat
            NlrBlick nlrBlick; Zeit hudZeit = 0; Zeit berufZeit = 0; std::wstring berufVor, berufJetzt; int berufFehlt = 0; Zeit fussZeit = 0; Zeit codeZeit = 0, chatZeit = 0, fensterZeit = 0, brettZeit = 0, zuSeit = 0; bool zuGesagt = false; std::optional<Brett> brettVor; Code codeVor = Code::Unbekannt; Leben lebt = Leben::Wach; int hell = 0; std::optional<Leben> lebtVor;
            Zeit namenBis = 0, hebenBis = 0, namenId = 0; int bild = 0; bool balkenVor = false;
            std::vector<std::wstring> vorher, kastenVorher, vorherNeu, kastenNeu; std::wstring name, namenOrt; std::map<std::wstring, int> namen;
            struct Kandidat { std::wstring name; bool waffe; int n; }; std::vector<Kandidat> schilder; // Namen auf Schildern und wie oft gelesen
            std::optional<Werte> wertVor, wertNeu;
            // Nur einmal gelesen, dann war das Schild weg: besser als kein Name.
            auto schluss = [&] { if (namenId && namenBis && name.empty() && !schilder.empty()) { auto& k = *std::max_element(schilder.begin(), schilder.end(), [](auto& a, auto& b) { return a.n < b.n; }); benannt(namenId, k.name, k.waffe, false); } schilder.clear(); namenBis = hebenBis = 0; };
            // Bilder fuer die KI: eins vom Ende der Suche, drei aus den Sekunden danach. Da liegt der Fund am Boden oder wird aufgehoben.
            std::deque<Bild> ring; Zeit ringZeit = 0, knipsZeit = 0; int knipsNoch = 0; KiBilder paket;
            auto ab = [&] { if (paket.id && !paket.bilder.empty() && kiBilder) kiBilder(std::move(paket)); paket = {}; knipsNoch = 0; };
            auto stelle = [&](Zeit t) { return t - posZeit < 20000 ? pos : std::nullopt; }; auto blickAuf = [&](Zeit t, const std::wstring& o) { return blick && t - blickZeit < 20000 && gleicherName(blickOrt, o) ? blick : std::nullopt; };
            tr.verloren = [&](const std::wstring& o) { if (ring.empty() || !kiBilder) return; Zeit t = Buch::jetzt(); KiBilder p; p.zeit = t; p.ort = o; p.verpasst = true; p.pos = stelle(t); p.blick = blickAuf(t, o); for (auto& b : ring) p.bilder.push_back(std::move(b)); ring.clear(); kiBilder(std::move(p)); };
            tr.fertig = [&](const std::wstring& ort, Erg e, const std::wstring& item) {
                bool frage = false; Zeit t = Buch::jetzt();
                Zeit id = gefunden(ort, e, item, stelle(t), blickAuf(t, ort), frage);
                ab(); if ((e == Erg::Fund || e == Erg::Unklar) && kiAn && kiAn()) { paket.id = id; paket.zeit = t; paket.ort = ort; if (!ring.empty()) paket.bilder.push_back(std::move(ring.back())); knipsNoch = 3; knipsZeit = t + 300; } ring.clear();
                schluss(); if (frage || e == Erg::Fund) clips.fertig(id, ort, t); else clips.verwirf();
                if (e == Erg::Fund && item.empty()) { namenId = id; namenBis = t + 12000; hebenBis = t + 25000; name.clear(); namen.clear(); namenOrt = ort; }
            };
            while (!ende_) {
                Zeit t = Buch::jetzt();
                Status s; s.ocr = leser.bereit();
                auto rahmen = fenster(s.gmodDa); s.vorne = rahmen.has_value();
                // Spiel zu, auch wenn es beim Start vom SCP-RP-Tool schon zu war: beim naechsten Mal neu lesen. Erst nach fuenf Sekunden, ein einzelner Aussetzer loescht nichts.
                if (s.gmodDa) { zuSeit = 0; zuGesagt = false; } else if (!zuSeit) zuSeit = t; else if (!zuGesagt && t - zuSeit >= 5000) { zuGesagt = true; berufJetzt.clear(); berufVor.clear(); codeVor = Code::Unbekannt; if (beruf) beruf(L""); }
                if (!s.gmodDa && lebt != Leben::Wach) { lebt = Leben::Wach; lebtVor.reset(); hell = 0; if (leben) leben(lebt); } // sonst waere man bis zum naechsten Start tot
                auto zeilen = kons.neue(t);
                if (statusZeile) for (auto& z : zeilen) statusZeile(z);
                s.konsole = kons.aktiv(); if (scp && freigabe && !steht()) for (auto& z : zeilen) if (deuteErlaubnis({ z })) freigabe(); if (brettLesen && wechsel && !steht()) for (auto& z : zeilen) if (auto q = deuteWechsel(z)) wechsel(*q);
                if (!steht()) {
                    if (s.vorne) {
                        RECT r = *rahmen; int w = r.right - r.left, hh = r.bottom - r.top;
                        // Name und Blickrichtung muessen zusammengehoeren: Richtung kurz vor und kurz nach dem Namen aufnehmen.
                        const bool still = ruht; if (still) { tr.takt(t); blickVor.clear(); }
                        Bild vor, nach; if (!still) { if (feld && gesehen) vor = kamera0(versetzt(*feld, r)); auto mb = kamera0(versetzt(bereichMitte(w, hh), r)); if (feld && gesehen) nach = kamera0(versetzt(*feld, r));
                        auto mz = leser.lies(mb); tr.mitte(t, mz);
                        if (feld && gesehen) {
                            auto bl = deuteMitte(mz); std::wstring o = bl.lage != Lage::Nichts ? bl.ort : mz.size() == 1 && bekannt && bekannt(mz[0]) ? trim(mz[0]) : L"";
                            const int sek = o.empty() ? 0 : deuteSperre(mz); const bool frei = mz.empty() && bild % 3 == 0, sicher = !o.empty() && !blickVor.empty() && gleicherName(o, blickVor); blickVor = o; // zweimal hintereinander gleich gelesen
                            if (sicher || frei || sek) { auto s1 = posLeser.liesStand(vor), s2 = vor.px == nach.px ? s1 : posLeser.liesStand(nach);
                                if (!s1) feld.reset();
                                else if (s2 && s1->winkel && s2->winkel && weg(s1->p, s2->p) < 8 && std::abs(s1->winkel->first - s2->winkel->first) < 2 && std::abs(std::remainder(s1->winkel->second - s2->winkel->second, 360.f)) < 3) {
                                    Strahl q{ s2->p, (s1->winkel->first + s2->winkel->first) / 2, s1->winkel->second + std::remainder(s2->winkel->second - s1->winkel->second, 360.f) / 2 };
                                    if (sek && gesperrt) gesperrt(o, q, sek); // die Zeit steht nur an echten Behaeltern, da reicht ein kurzer Blick
                                    if (sicher) { blick = q; blickZeit = t; blickOrt = o; pos = s2->p; posZeit = t; posFehlt = 0; } auto fp = sicher || frei ? gesehen(o, q) : std::filesystem::path(); if (!fp.empty()) speichereBild(kamera(r, 960, 540), fp, GUID_ContainerFormatJpeg); } }
                        }
                        for (auto& z : zeilen) tr.konsole(t, z); }
                        std::vector<std::wstring> meld;
                        if (tr.aktiv() || t < hebenBis) meld = leser.lies(kamera0(versetzt(bereichMeldung(w, hh), r)));
                        if (tr.aktiv()) tr.meldungen(t, meld);
                        // Position: waehrend der Suche oft, sonst nur ab und zu fuer die Anzeige oben.
                        if (tr.aktiv() && !suchte) { posZeit = 0; }
                        if (tr.balken()) clips.balken(t); else if (!tr.aktiv()) clips.verwirf();
                        if (tr.balken() && !balkenVor) { schluss(); vorher.clear(); kastenVorher.clear(); vorherNeu.clear(); kastenNeu.clear(); wertVor.reset(); wertNeu.reset(); } // naechste Suche, der alte Fund ist abgeschlossen
                        // Was waehrend des Balkens dalag, zaehlt erst als alt, wenn der Balken danach noch lief. Der Fund erscheint genau am Ende.
                        if (tr.balken()) { for (auto& v : vorherNeu) vorher.push_back(v); for (auto& v : kastenNeu) kastenVorher.push_back(v); } vorherNeu.clear(); kastenNeu.clear();
                        balkenVor = tr.balken();
                        if (tr.aktiv() && !suchte) { ab(); ring.clear(); }
                        suchte = tr.aktiv();
                        if (kiAn && kiAn()) {
                            auto knipse = [&] { RECT m{ r.left + w / 5, r.top + hh / 5, r.right, r.top + hh * 84 / 100 }; int b = m.right - m.left, zb = std::min(b, 1536); return kamera(m, zb, (m.bottom - m.top) * zb / b); }; // ohne Chat links
                            if (suchte && !tr.balken() && t - ringZeit >= 700) { ringZeit = t; ring.push_back(knipse()); if (ring.size() > 4) ring.pop_front(); }
                            if (knipsNoch && t >= knipsZeit) { paket.bilder.push_back(knipse()); knipsZeit = t + 1500; if (!--knipsNoch) ab(); }
                        }
                        // Beruf: alle drei Sekunden. Ein Wechsel zaehlt erst, wenn er zweimal gleich gelesen wurde. Ohne Anzeige bleibt es beim letzten.
                        if (beruf && !tr.aktiv() && t >= berufZeit) {
                            auto n = deuteBeruf(leser.lies(kamera0(versetzt(bereichBeruf(w, hh, berufFehlt % 4 == 3), r)))); if (n.empty()) { if (berufFehlt < 1000) berufFehlt++; } else berufFehlt = berufFehlt % 4 == 3 ? 3 : 0;
                            const bool doppelt = !n.empty() && !berufVor.empty() && gleicherBeruf(n, berufVor); if (doppelt && !gleicherBeruf(n, berufJetzt)) { berufJetzt = n; beruf(n); }
                            berufZeit = t + (!n.empty() && !doppelt ? 500 : 3000); if (!n.empty()) { berufVor = n; hudZeit = t; imSpiel = t; }
                        }
                        // Tab macht die Maus sichtbar. Ohne Maus wird gar nicht erst nachgesehen.
                        if (tabFuss && !tr.aktiv() && t >= fussZeit) if (CURSORINFO ci{ sizeof ci }; GetCursorInfo(&ci) && (ci.flags & CURSOR_SHOWING)) { fussZeit = t + 900; auto q = fussVomBrett(w, hh, [&](RECT q) { return kamera0(versetzt(q, r)); }); if (!q.px.empty()) tabFuss(q); }
                        if (brettLesen && brett && !tr.aktiv() && t >= brettZeit) { auto q = liesBrett(leser, w, hh, [&](RECT q) { return kamera0(versetzt(q, r)); }); if (q) { brett(*q); brettZeit = t + (q == brettVor ? 1500 : 500); } brettVor = std::move(q); } // steht dasselbe da, reicht es seltener
                        if (lager && vip && !tr.aktiv() && t >= fensterZeit) { const auto f = liesFenster600(leser, w, hh, [&](RECT q) { return kamera0(versetzt(q, r)); }); fensterZeit = t + (f.lager.empty() ? 800 : 2500); if (!f.lager.empty()) lager(f.lager); if (f.vip) vip(*f.vip); }
                        if (codeLesen && code && t >= codeZeit) { const Code c = liesCode(leser, kamera0(versetzt(bereichCode(w, hh), r))); if (c != Code::Unbekannt) { hudZeit = t; imSpiel = t; } if (c != Code::Unbekannt && c == codeVor) code(c); codeZeit = t + (c != codeVor ? 400 : 1500); codeVor = c; }
                        if (scp && freigabe && t >= chatZeit) { chatZeit = t + 2500; if (deuteErlaubnis(leser.lies(farblos(kamera0(versetzt(bereichChat(w, hh), r)))))) freigabe(); }
                        // Bewusstlos oder tot? Die Texterkennung laeuft nur, wenn der Bildschirm dort wirklich schwarz ist.
                        if (leben && (lebt != Leben::Wach || dicht || bild % 3 == 1)) {
                            auto lb = kamera0(versetzt(bereichLeben(w, hh), r));
                            if (schwarz(lb)) { hell = 0; auto l = deuteLeben(leser.lies(farblos(lb))); if (l && lebtVor == l && *l != lebt) { lebt = *l; leben(lebt); } lebtVor = l; }
                            else { lebtVor.reset(); if (lebt != Leben::Wach && ++hell >= 2) { lebt = Leben::Wach; hell = 0; leben(lebt); } }
                        }
                        // NLR: alle paar Sekunden nachsehen. Erst zwei Ablesungen, die zusammenpassen, zaehlen.
                        if (nlr && !tr.aktiv() && nlrBlick.faellig(t)) {
                            const auto nz = liesNlr(leser, kamera0(versetzt(bereichNlr(w, hh), r))); if (auto bis = nlrBlick.sieh(t, deuteNlr(nz), nlrKasten(nz), t - hudZeit < 4500, lebt)) nlr(*bis); if (ohneNlr && nlrBlick.fehlt >= 15000) ohneNlr(nlrBlick.fehlt);
                        }
                        if (suchte ? t - posZeit > 900 : dicht || bild % 3 == 0) {
                            std::optional<PosLeser::Stand> p; if (feld) p = posLeser.liesStand(kamera0(versetzt(*feld, r)));
                            if (!p) { p = posLeser.liesStand(kamera0(versetzt(bereichPos(w, hh), r))); feld.reset(); if (p) feld = RECT{ std::max(0L, p->feld.left), std::max(0L, p->feld.top), std::min<LONG>(w, p->feld.right), p->feld.bottom }; }
                            if (p) { pos = p->p; posZeit = t; posFehlt = 0; imSpiel = t; if (ort) ort(p->p); } else posFehlt++;
                        }
                        // Was schon vor dem Fund herumlag, ist nicht der Fund.
                        if (tr.balken() && bild % 2 == 0) if (auto i = liesItem(leser, kamera0(versetzt(bereichItem(w, hh), r)), bild % 4 == 0); !i.name.empty()) vorherNeu.push_back(i.name);
                        std::vector<std::wstring> sicher; // Namen aus Kaesten und aus "Du hast bereits eine ..."
                        if (t < hebenBis || (suchte && bild % 3 == 0)) sicher = liesKaesten(leser, kamera0(versetzt(bereichAufheben(w, hh), r)));
                        for (auto* v : { &meld, &zeilen }) for (auto& z : *v) if (auto n = deuteBesitz(z); !n.empty()) sicher.push_back(n);
                        for (auto& n : sicher) {
                            // Nur was schon waehrend des Balkens dastand, ist alt. Danach kann es schon zum Fund gehoeren.
                            if (suchte) { if (tr.balken()) kastenNeu.push_back(n); continue; }
                            if (t >= hebenBis) break;
                            bool alt = false; for (auto& v : kastenVorher) alt |= gleicherName(v, n);
                            // Steht schon ein Name vom Schild fest, muss er passen. Sonst wurde etwas anderes aufgehoben.
                            if (alt || (!name.empty() && !gleicherName(name, n)) || ++namen[L"+" + n] < 2) continue;
                            benannt(namenId, n, false, true); schilder.clear(); namenBis = hebenBis = 0; break;
                        }
                        if (t < namenBis) {
                            auto i = liesItem(leser, kamera0(versetzt(bereichItem(w, hh), r)), bild % 3 == 0);
                            bool alt = i.name.empty() || gleicherName(i.name, namenOrt); for (auto& v : vorher) alt |= gleicherName(v, i.name); // der Behaelter selbst ist kein Fund
                            if (!alt) {
                                auto k = std::find_if(schilder.begin(), schilder.end(), [&](auto& q) { return gleicherName(q.name, i.name); });
                                if (k == schilder.end()) { schilder.push_back({ i.name, i.waffe, 0 }); k = schilder.end() - 1; }
                                if (++k->n >= 2 || buchName(i.name)) { name = i.name; benannt(namenId, name, i.waffe, false); schilder.clear(); namenBis = 0; } // zweimal gelesen, oder genau ein bekannter Name
                            }
                        } else if (namenBis) { const Zeit h = hebenBis; schluss(); hebenBis = h; }
                        // Leben und Ruestung: vor dem Fund merken, danach auf einen Sprung achten.
                        if (tr.balken() ? bild % 3 == 0 : t < hebenBis && name.empty()) if (auto q = liesWerte(leser, kamera0(versetzt(bereichWerte(w, hh), r)))) {
                            if (tr.balken() || !wertVor) wertVor = q;
                            else if (q != wertNeu) wertNeu = q; // erst zwei gleiche Ablesungen zaehlen, die Zahl laeuft manchmal hoch
                            else if (auto n = deuteSprung(*wertVor, *q); !n.empty()) { benannt(namenId, n, false, false); schilder.clear(); name = n; namenBis = hebenBis = 0; }
                            else if (q->leben < wertVor->leben || q->ruestung < wertVor->ruestung) wertVor = q; // Schaden dazwischen
                        }
                        bild++;
                    } else { tr.takt(t); ab(); clips.schluss(t); }
                }
                s.sucht = tr.aktiv();
                // Bleibt stehen, solange GMod im Hintergrund ist. Ein einzelner Fehlversuch zaehlt noch nicht als "aus".
                s.position = pos && posFehlt < 3;
                if (s.position) { s.x = (int)pos->x; s.y = (int)pos->y; }
                bool neu;
                { std::lock_guard l(m_); neu = !(s == s_); s_ = s; }
                if (neu) geaendert();
                Zeit rest = 300 - (Buch::jetzt() - t);
                if (rest > 0) Sleep((DWORD)rest);
            }
        }
        winrt::uninit_apartment();
    }
};
