// 3D-Ansicht der Karte: rechnet selbst in ein Bild (Tiefenpuffer), ohne Grafikkarte, damit GMod sie fuer sich hat.
// Decken fehlen, und Waende, die von der Kamera weg zeigen, auch. So schaut man wie in ein Puppenhaus.
#pragma once
#include "karte.h"

struct Kamera {
    double x = 0, y = 0, z = 0;       // Blickpunkt
    double gier = -.5, neig = .95;    // Drehung, Neigung nach unten (Bogenmass)
    double zoom = .1;                 // Pixel je Einheit am Blickpunkt
    bool frei = false;                // Rundgang: x y z ist das Auge selbst, neig 0 = geradeaus
    bool operator==(const Kamera&) const = default;
};

class Render3D {
public:
    struct Teil { const Karte::Flaeche3* f; float r, g, b; bool glut = false; };
    // Leuchten eines Raums: eigenes Bild mit Deckkraft, damit man es ohne neues Rechnen ein- und ausblenden kann.
    struct Glut { double x = 0, y = 0; float weit = 0; uint32_t farbe = 0; std::vector<uint32_t> aus; }; // weit 0 = ganzer Raum
    std::vector<Teil> teile; uint32_t grund = 0x141513;
    static constexpr float nah = 60;

    struct Blick {
        double f[3], r[3], u[3], c[3], brenn, weit; int w, h;
        Blick(const Kamera& k, int w_, int h_) : w(w_), h(h_) {
            double sg = std::sin(k.gier), cg = std::cos(k.gier), sn = std::sin(k.neig), cn = std::cos(k.neig);
            double F[3]{ sg * cn, cg * cn, -sn }, R[3]{ cg, -sg, 0 }, U[3]{ sg * sn, cg * sn, cn }, t[3]{ k.x, k.y, k.z };
            brenn = (k.frei ? .78 : 1.3) * h; weit = k.frei ? 0 : brenn / k.zoom;
            for (int i = 0; i < 3; i++) { f[i] = F[i]; r[i] = R[i]; u[i] = U[i]; c[i] = t[i] - F[i] * weit; }
        }
        void lokal(const float* p, float* o) const {
            double d[3]{ p[0] - c[0], p[1] - c[1], p[2] - c[2] };
            o[0] = float(d[0] * r[0] + d[1] * r[1]); o[1] = float(d[0] * u[0] + d[1] * u[1] + d[2] * u[2]); o[2] = float(d[0] * f[0] + d[1] * f[1] + d[2] * f[2]);
        }
        bool punkt(const Ort3& p, float& x, float& y) const {
            float q[3]{ (float)p.x, (float)p.y, (float)p.z }, o[3]; lokal(q, o); if (o[2] < nah) return false;
            x = float(w / 2. + brenn * o[0] / o[2]); y = float(h / 2. - brenn * o[1] / o[2]); return true;
        }
    };

    // fuss = Boden der gezeigten Etage. Waende werden knapp ueber Kopfhoehe abgeschnitten.
    void male(const Kamera& k, int w, int h, float fuss, std::vector<uint32_t>& aus, Glut* glut = nullptr) {
        Blick b(k, w, h); size_t n = (size_t)w * h;
        tiefe_.assign(n, 0); farbe_.assign(n, 0); art_.assign(n, 0);
        const float oben = fuss + 150;
        for (auto& t : teile) {
            auto& f = *t.f;
            if ((b.c[0] - f.m.x) * f.n[0] + (b.c[1] - f.m.y) * f.n[1] + (b.c[2] - f.m.z) * f.n[2] <= 0) continue;
            float unten = 1e9f; for (auto& e : f.e) unten = std::min(unten, e[2]);
            if (unten >= oben || unten < fuss - 900) continue;
            // Licht von schraeg oben, Waende unten dunkler: so sitzt der Raum auf dem Boden.
            float licht = .52f + .48f * std::max(0.f, f.n[0] * .36f - f.n[1] * .48f + f.n[2] * .8f);
            if (unten < fuss - 130) licht *= .34f; // tiefere Etagen
            ecken_.clear();
            for (auto& e : f.e) { float o[3]; b.lokal(e.data(), o); float s = std::abs(f.n[2]) > .7f ? 1.f : .62f + .38f * std::clamp((e[2] - unten) / 130, 0.f, 1.f); ecken_.push_back({ o[0], o[1], o[2], s, e[2] }); }
            schneide([&](const Ecke& e) { return oben - e.hoch; }); schneide([](const Ecke& e) { return e.t - nah; });
            if (ecken_.size() < 3) continue;
            schirm_.clear(); for (auto& e : ecken_) { float i = 1 / e.t; schirm_.push_back({ float(w / 2. + b.brenn * e.x * i), float(h / 2. - b.brenn * e.y * i), i, e.s * i }); }
            // Kennung der Richtung, fuer die Kantenlinien
            uint16_t art = uint16_t(1 + int((f.n[0] + 1) * 7) * 225 + int((f.n[1] + 1) * 7) * 15 + int((f.n[2] + 1) * 7));
            for (size_t i = 1; i + 1 < schirm_.size(); i++) dreieck(schirm_[0], schirm_[i], schirm_[i + 1], w, h, t.r * licht, t.g * licht, t.b * licht, art, t.glut ? 0x01000000u : 0u);
        }
        // Kanten und Lichtkreis um den Blickpunkt
        aus.resize(n); if (glut) glut->aus.assign(n, 0);
        for (int y = 0; y < h; y++) for (int x = 0; x < w; x++) {
            size_t i = (size_t)y * w + x; float d = tiefe_[i];
            if (d <= 0) { aus[i] = 0xFF000000 | grund; continue; }
            float t = 1 / d, lx = float(x - w / 2.) / (float)b.brenn * t, ly = float(h / 2. - y) / (float)b.brenn * t;
            float px = float(b.c[0] + b.f[0] * t + b.r[0] * lx + b.u[0] * ly - k.x), py = float(b.c[1] + b.f[1] * t + b.r[1] * lx + b.u[1] * ly - k.y);
            float g = .5f + .62f / (1 + (px * px + py * py) / (1500.f * 1500.f));
            if (x + 1 < w && y + 1 < h) { bool kante = art_[i] != art_[i + 1] || art_[i] != art_[i + w] || std::abs(tiefe_[i + 1] - d) > d * .02f || std::abs(tiefe_[i + w] - d) > d * .02f; if (kante) g *= .66f; }
            uint32_t c = farbe_[i]; auto m = [&](int s) { return (uint32_t)std::min(255.f, ((c >> s) & 255) * g); };
            aus[i] = 0xFF000000 | m(16) << 16 | m(8) << 8 | m(0);
            if (glut && c >> 24) { // Farbe des Leuchtens nach der Helligkeit des Bodens, sonst wirkt es wie aufgeklebt
                float hell = (m(16) * .3f + m(8) * .6f + m(0) * .1f) / 255, k2 = std::clamp(.32f + 1.5f * hell, .3f, 1.f), al = 1;
                if (glut->weit > 0) { float gx = px + float(k.x - glut->x), gy = py + float(k.y - glut->y); al = std::clamp((glut->weit - std::sqrt(gx * gx + gy * gy)) / (glut->weit * .4f), 0.f, 1.f); }
                auto q = [&](int s) { return (uint32_t)(((glut->farbe >> s) & 255) * k2 * al); };
                glut->aus[i] = (uint32_t)(255 * al) << 24 | q(16) << 16 | q(8) << 8 | q(0);
            }
        }
    }
private:
    struct Ecke { float x, y, t, s, hoch; };
    struct Px { float x, y, i, s; };
    std::vector<float> tiefe_; std::vector<uint32_t> farbe_; std::vector<uint16_t> art_;
    std::vector<Ecke> ecken_, neu_; std::vector<Px> schirm_;
    template <class F> void schneide(F wert) {
        neu_.clear();
        for (size_t i = 0; i < ecken_.size(); i++) {
            auto &a = ecken_[i], &b = ecken_[(i + 1) % ecken_.size()]; float wa = wert(a), wb = wert(b);
            if (wa >= 0) neu_.push_back(a);
            if ((wa >= 0) != (wb >= 0)) { float t = wa / (wa - wb); neu_.push_back({ a.x + (b.x - a.x) * t, a.y + (b.y - a.y) * t, a.t + (b.t - a.t) * t, a.s + (b.s - a.s) * t, a.hoch + (b.hoch - a.hoch) * t }); }
        }
        ecken_.swap(neu_);
    }
    void dreieck(const Px& a, const Px& b, const Px& c, int w, int h, float r, float g, float bl, uint16_t art, uint32_t marke) {
        float fl = (b.x - a.x) * (c.y - a.y) - (c.x - a.x) * (b.y - a.y); if (std::abs(fl) < 1e-4f) return;
        int y0 = (int)std::max(0.f, std::ceil(min3(a.y, b.y, c.y) - .5f)), y1 = (int)std::min(h - 1.f, std::floor(max3(a.y, b.y, c.y) - .5f));
        // Tiefe und Schatten sind auf dem Schirm linear.
        float ix = ((b.i - a.i) * (c.y - a.y) - (c.i - a.i) * (b.y - a.y)) / fl, iy = ((c.i - a.i) * (b.x - a.x) - (b.i - a.i) * (c.x - a.x)) / fl;
        float sx = ((b.s - a.s) * (c.y - a.y) - (c.s - a.s) * (b.y - a.y)) / fl, sy = ((c.s - a.s) * (b.x - a.x) - (b.s - a.s) * (c.x - a.x)) / fl;
        const Px* q[3]{ &a, &b, &c };
        for (int y = y0; y <= y1; y++) {
            float m = y + .5f, l = 1e9f, re = -1e9f;
            for (int k = 0; k < 3; k++) { auto &u = *q[k], &v = *q[(k + 1) % 3]; if ((u.y <= m) != (v.y <= m)) { float x = u.x + (v.x - u.x) * (m - u.y) / (v.y - u.y); l = std::min(l, x); re = std::max(re, x); } }
            if (re < 0 || l > w) continue;
            int x0 = (int)std::max(0.f, std::ceil(l - .5f)), x1 = (int)std::min(w - 1.f, std::ceil(re - .5f) - 1);
            float i = a.i + ix * (x0 + .5f - a.x) + iy * (m - a.y), s = a.s + sx * (x0 + .5f - a.x) + sy * (m - a.y);
            size_t o = (size_t)y * w + x0;
            for (int x = x0; x <= x1; x++, o++, i += ix, s += sx) if (i > tiefe_[o]) {
                tiefe_[o] = i; art_[o] = art; float k = std::clamp(s / i, 0.f, 1.f);
                farbe_[o] = marke | (uint32_t)std::min(255.f, r * k) << 16 | (uint32_t)std::min(255.f, g * k) << 8 | (uint32_t)std::min(255.f, bl * k);
            }
        }
    }
};
