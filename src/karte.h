// Karte: liest Grundriss und Raeume aus der Workshop-Datei, die Steam fuer den Server ohnehin geladen hat.
// Die Datei wird nur gelesen, nie veraendert.
#pragma once
#include "kern.h"
#include <cstdint>
#include <memory>
#include <unordered_map>

// ---------- LZMA (so packt GMod die Teile einer Karte) ----------
class Lzma {
public:
    static bool entpacke(const uint8_t* ein, size_t n, const uint8_t* prop, uint8_t* aus, size_t gross) {
        if (n < 5 || prop[0] >= 9 * 5 * 5) return false;
        Lzma d; d.p_ = ein; d.e_ = ein + n; return d.lauf(prop[0], aus, gross);
    }
private:
    using P = uint16_t;
    const uint8_t* p_ = nullptr; const uint8_t* e_ = nullptr; uint32_t r_ = 0xFFFFFFFF, c_ = 0; bool leer_ = false;
    uint8_t next() { if (p_ < e_) return *p_++; leer_ = true; return 0; }
    void nach() { if (r_ < (1u << 24)) { r_ <<= 8; c_ = (c_ << 8) | next(); } }
    unsigned bit(P& w) {
        uint32_t g = (r_ >> 11) * w; unsigned b;
        if (c_ < g) { r_ = g; w += (2048 - w) >> 5; b = 0; } else { r_ -= g; c_ -= g; w -= w >> 5; b = 1; }
        nach(); return b;
    }
    uint32_t direkt(int n) { uint32_t s = 0; while (n--) { r_ >>= 1; unsigned b = c_ >= r_; if (b) c_ -= r_; s = (s << 1) | b; nach(); } return s; }
    unsigned baum(P* w, int n) { unsigned m = 1; for (int i = 0; i < n; i++) m = (m << 1) + bit(w[m]); return m - (1u << n); }
    unsigned rueck(P* w, int n) { unsigned m = 1, s = 0; for (int i = 0; i < n; i++) { unsigned b = bit(w[m]); m = (m << 1) + b; s |= b << i; } return s; }
    struct Lang { P a = 1024, b = 1024, tief[16][8], mitte[16][8], hoch[256]; Lang() { for (auto& x : tief) for (auto& y : x) y = 1024; for (auto& x : mitte) for (auto& y : x) y = 1024; for (auto& y : hoch) y = 1024; } };
    unsigned lang(Lang& l, unsigned ps) { if (!bit(l.a)) return baum(l.tief[ps], 3); if (!bit(l.b)) return 8 + baum(l.mitte[ps], 3); return 16 + baum(l.hoch, 8); }

    bool lauf(uint8_t d, uint8_t* aus, size_t gross) {
        int lc = d % 9; d /= 9; int lp = d % 5, pb = d / 5;
        std::vector<P> lit((size_t)0x300 << (lc + lp), 1024), w(12 * 16 * 2 + 12 * 4 + 4 * 64 + 128 + 16, 1024);
        P *match = &w[0], *rep0l = match + 192, *rep = rep0l + 192, *g0 = rep + 12, *g1 = g0 + 12, *g2 = g1 + 12, *slot = g2 + 12, *fein = slot + 256, *aus4 = fein + 128;
        Lang len, rlen;
        if (next() != 0) return false;
        for (int i = 0; i < 4; i++) c_ = (c_ << 8) | next();
        uint32_t r0 = 0, r1 = 0, r2 = 0, r3 = 0; unsigned st = 0; size_t pos = 0;
        while (pos < gross) {
            if (leer_) return false;
            unsigned ps = (unsigned)pos & ((1u << pb) - 1), n;
            if (!bit(match[st * 16 + ps])) {
                unsigned vor = pos ? aus[pos - 1] : 0, s = 1;
                P* q = &lit[(size_t)0x300 * (((pos & ((1u << lp) - 1)) << lc) + (vor >> (8 - lc)))];
                if (st >= 7) {
                    if (r0 >= pos) return false;
                    unsigned m = aus[pos - r0 - 1];
                    do { unsigned mb = (m >> 7) & 1; m <<= 1; unsigned b = bit(q[((1 + mb) << 8) + s]); s = (s << 1) | b; if (mb != b) break; } while (s < 0x100);
                }
                while (s < 0x100) s = (s << 1) | bit(q[s]);
                aus[pos++] = (uint8_t)s; st = st < 4 ? 0 : st < 10 ? st - 3 : st - 6; continue;
            }
            if (bit(rep[st])) {
                if (!bit(g0[st])) {
                    if (!bit(rep0l[st * 16 + ps])) { if (r0 >= pos) return false; st = st < 7 ? 9 : 11; aus[pos] = aus[pos - r0 - 1]; pos++; continue; }
                } else {
                    uint32_t x; if (!bit(g1[st])) x = r1; else { if (!bit(g2[st])) x = r2; else { x = r3; r3 = r2; } r2 = r1; }
                    r1 = r0; r0 = x;
                }
                n = lang(rlen, ps); st = st < 7 ? 8 : 11;
            } else {
                r3 = r2; r2 = r1; r1 = r0; n = lang(len, ps); st = st < 7 ? 7 : 10;
                unsigned sl = baum(slot + std::min(n, 3u) * 64, 6); r0 = sl;
                if (sl >= 4) {
                    int k = (int)(sl >> 1) - 1; r0 = (2 | (sl & 1)) << k;
                    if (sl < 14) r0 += rueck(fein + r0 - sl, k); else { r0 += direkt(k - 4) << 4; r0 += rueck(aus4, 4); }
                }
                if (r0 == 0xFFFFFFFF) return false; // Endmarke vor dem Ende
            }
            if (r0 >= pos) return false;
            for (n += 2; n && pos < gross; n--, pos++) aus[pos] = aus[pos - r0 - 1];
        }
        return true;
    }
};

// ---------- Karte ----------
class Karte {
public:
    struct Boden { std::vector<std::pair<float, float>> e; float z = 0, flaeche = 0; Ort3 m; float x0 = 0, y0 = 0, x1 = 0, y1 = 0; int huegel = -1; };
    struct Huegel { int g = 0; std::vector<std::array<float, 3>> p; }; // gewoelbtes Gelaende: g mal g Punkte
    std::vector<Huegel> huegel;
    struct Marke { Ort3 p; std::wstring name; bool schild = false; }; std::vector<Marke> marken; std::vector<Ort3> tueren; // Tueren und Schilder, deren Name einen Ort verraet
    std::vector<std::array<float, 3>> tuerMass; // Groesse in x, y und z, gleiche Reihenfolge wie tueren, 0 = unbekannt
    struct ScpSchild { Ort3 p; double yaw = 0; std::wstring name; }; std::vector<ScpSchild> scpSchilder; // die Tafeln auf Stelzen, die im Gang neben jeder Zelle stehen
    // Echte Bodenhoehe an einer Stelle. Nur Gelaende ist gewoelbt, sonst gilt die Hoehe der Platte.
    float hoehe(const Boden& b, float x, float y) const {
        if (b.huegel < 0) return b.z; auto& h = huegel[b.huegel]; const int g = h.g; float best = 1e9f, r = b.z;
        for (int j = 0; j + 1 < g; j++) for (int i = 0; i + 1 < g; i++) for (int d = 0; d < 2; d++) {
            auto &a = h.p[j * g + i], &c = h.p[(j + 1) * g + i + 1], &e = d ? h.p[(j + 1) * g + i] : h.p[j * g + i + 1]; const float n = (e[1] - c[1]) * (a[0] - c[0]) + (c[0] - e[0]) * (a[1] - c[1]); if (std::abs(n) < 1e-3f) continue;
            const float u = ((e[1] - c[1]) * (x - c[0]) + (c[0] - e[0]) * (y - c[1])) / n, v = ((c[1] - a[1]) * (x - c[0]) + (a[0] - c[0]) * (y - c[1])) / n, w = 1 - u - v, raus = -min3(u, v, w); if (raus < best) { best = raus; const float u1 = std::clamp(u, 0.f, 1.f), v1 = std::clamp(v, 0.f, 1.f), w1 = std::clamp(w, 0.f, 1.f), s = u1 + v1 + w1; r = (a[2] * u1 + e[2] * v1 + c[2] * w1) / s; if (best <= 0) return r; } }
        return r;
    }
    struct Flaeche3 { std::vector<std::array<float, 3>> e; float n[3]; Ort3 m; float unten; float f[3]; }; // Boden oder Wand, f = Grundfarbe aus der Karte
    std::wstring name;
    std::vector<Boden> boden;
    std::vector<Flaeche3> flaechen;
    float haupt = 0; // Hoehe der groessten Etage
    struct Aufzug { Ort3 a, b; float weitA = 60, weitB = 60; double sek = 0; }; // zwei Haltestellen (Boden), weit = wie nah man dran sein muss, sek = Fahrzeit
    std::vector<Aufzug> aufzuege;
    std::filesystem::path paket; long long bsp = 0; // wo die Karte liegt

    // Was einen Spieler aufhaelt, obwohl dort Luft ist: unsichtbare Sperren, Glas und Gitter aus der Karte.
    struct Sperre { float a[3], b[3]; std::vector<std::array<float, 4>> s; int art = 0; };
    std::vector<Sperre> sperren; std::vector<Ort3> starts, zeichen; // starts = wo die Karte Spieler hinstellt, zeichen = Tueren und Knoepfe: da soll jemand hin
    // rand = halbe Schulterbreite, p = irgendwo im Koerper
    bool gesperrt(const Ort3& p, float rand = 13) const {
        const long long x = (long long)std::floor(p.x / 256), y = (long long)std::floor(p.y / 256); auto i = sperrNetz_.find(x * 100003 + y); if (i == sperrNetz_.end()) return false;
        for (int nr : i->second) { auto& q = sperren[nr]; if (p.x < q.a[0] - rand || p.x > q.b[0] + rand || p.y < q.a[1] - rand || p.y > q.b[1] + rand || p.z < q.a[2] || p.z > q.b[2]) continue; bool in = true; for (auto& e : q.s) if (e[0] * p.x + e[1] * p.y + e[2] * p.z - e[3] > rand * (std::abs(e[0]) + std::abs(e[1]))) { in = false; break; } if (in) return true; }
        return false;
    }
    // Raum-Nummer: ab 1000 besondere Kaesten, sonst der Raum aus der Karte. 0 = keiner, -1 = in der Wand.
    int raum(const Ort3& p) const {
        const int r = areal(p); // auch in einem Kasten stehen Waende, sonst geht das Navi hindurch. Nur in den Red Room fuehrt sonst kein Weg (durch).
        for (size_t i = 0; i < kasten_.size(); i++) if ((r > 0 || kasten_[i].durch) && kasten_[i].drin(p)) return 1000 + (int)i;
        return r;
    }
    // Geht die Strecke nirgends durch eine Wand? Genau, nicht in Schritten: manche Waende sind nur 4 Einheiten dick.
    bool strecke(const Ort3& a, const Ort3& b, int n = 0) const {
        if (knoten_.empty()) return false;
        while (n >= 0) { auto& k = knoten_[n]; auto& e = ebenen_[k.e]; const double x = e.n[0] * a.x + e.n[1] * a.y + e.n[2] * a.z - e.d, y = e.n[0] * b.x + e.n[1] * b.y + e.n[2] * b.z - e.d; if (x >= 0 && y >= 0) { n = k.k[0]; continue; } if (x < 0 && y < 0) { n = k.k[1]; continue; }
            const double t = x / (x - y); const Ort3 m{ a.x + (b.x - a.x) * t, a.y + (b.y - a.y) * t, a.z + (b.z - a.z) * t }; return strecke(a, m, k.k[x >= 0 ? 0 : 1]) && strecke(m, b, k.k[x >= 0 ? 1 : 0]); }
        auto& l = blatt_[-1 - n]; if (!l.wand && l.areal >= 0) return true; const Ort3 m{ (a.x + b.x) / 2, (a.y + b.y) / 2, (a.z + b.z) / 2 }; if (std::abs(a.x - b.x) + std::abs(a.y - b.y) + std::abs(a.z - b.z) < .05) return true; return std::any_of(kasten_.begin(), kasten_.end(), [&](auto& q) { return q.durch && q.drin(m); });
    }
    // Grosse Bereiche (lange Gaenge) werden nicht im Ganzen umgelernt, sondern nur rund um die Stelle.
    bool grosserRaum(int r) const { auto i = mass_.find(r); return i != mass_.end() && std::max(i->second.b.x - i->second.a.x, i->second.b.y - i->second.a.y) > 1700; }
    bool gleicherBereich(const Ort3& a, const Ort3& b) const {
        int ra = raum(a), rb = raum(b);
        if (ra != rb) return false;
        return ra <= 0 ? weg(a, b) < 300 : !grosserRaum(ra) || weg(a, b) < 600;
    }
    // Von dir gelernt > feste Zuordnung > Namen aus der Karte. Leer = unbekannt, dann wird gefragt.
    std::wstring zone(const Ort3& p, const std::vector<Lehre>& lehren) const {
        const Lehre* best = nullptr; double bd = 1e18;
        for (auto& l : lehren) if (l.karte == name && gleicherBereich(l.pos, p)) { double d = weg(l.pos, p); if (d < bd) { bd = d; best = &l; } }
        if (best) return best->zone;
        int r = raum(p);
        if (r >= 1000) return kasten_[r - 1000].zone;
        if (r > 0) if (auto i = fest_.find(r); i != fest_.end()) return i->second;
        if (!fest_.empty()) return L"";
        const Name* n = nullptr; bd = 1200;
        for (auto& q : namen_) { double d = weg(q.p, p) * (r > 0 && q.raum == r ? .25 : 1); if (d < bd) { bd = d; n = &q; } }
        return n ? n->zone : L"";
    }
    // Wie gut passt eine Spielerposition (Augenhoehe) zu dieser Karte? 1 = Boden unter den Fuessen.
    double passt(const Ort3& p) const {
        if (areal(p) <= 0) return 0;
        for (auto& b : boden) if (b.z < p.z - 15 && b.z > p.z - 110 && drin(b, (float)p.x, (float)p.y)) return 1;
        return .4;
    }
    // Boden direkt unter dem Spieler, auch wenn er springt oder sich duckt. p ist die Augenhoehe.
    float bodenUnter(const Ort3& p) const {
        float best = -1e9f; for (auto& b : boden) { if ((b.huegel < 0 && (b.z >= p.z - 15 || b.z <= p.z - 300 || b.z <= best)) || !drin(b, (float)p.x, (float)p.y)) continue; const float h = hoehe(b, (float)p.x, (float)p.y); if (h < p.z - 15 && h > p.z - 300 && h > best) best = h; }
        return best > -1e8f ? best : (float)p.z - 64;
    }
    // Naechste Ebene mit genug Boden in der Umgebung. richtung: 1 = hoch, -1 = runter.
    std::optional<float> ebene(double x, double y, float fuss, int richtung) const {
        std::vector<std::pair<float, float>> v; // Abstand in Richtung, Flaeche
        for (auto& b : boden) if (float d = (b.z - fuss) * richtung; d > 100 && std::hypot(b.m.x - x, b.m.y - y) < 2500) v.push_back({ d, b.flaeche });
        std::sort(v.begin(), v.end());
        for (size_t i = 0; i < v.size(); i++) {
            float sum = 0, gr = 0, z = 0; for (size_t j = i; j < v.size() && v[j].first < v[i].first + 60; j++) { sum += v[j].second; if (v[j].second > gr) { gr = v[j].second; z = v[j].first; } }
            if (sum > 1.5e6f) return fuss + z * richtung;
        }
        return {};
    }
    static bool drin(const Boden& b, float x, float y) {
        if (x < b.x0 || x > b.x1 || y < b.y0 || y > b.y1) return false;
        bool in = false;
        for (size_t i = 0, j = b.e.size() - 1; i < b.e.size(); j = i++)
            if ((b.e[i].second > y) != (b.e[j].second > y) && x < (b.e[j].first - b.e[i].first) * (y - b.e[i].second) / (b.e[j].second - b.e[i].second) + b.e[i].first) in = !in;
        return in;
    }
    size_t raeume() const { return mass_.size(); }
    size_t laengeEntities = 0;

    // Alle Karten in einer GMod-Paketdatei (.gma), ohne sie auszupacken.
    static std::vector<Karte> ausPaket(const std::filesystem::path& p) {
        std::vector<Karte> r; std::ifstream f(p, std::ios::binary);
        char k[4]; if (!f.read(k, 4) || memcmp(k, "GMAD", 4)) return r;
        int v = f.get(); f.seekg(16, std::ios::cur);
        auto wort = [&] { std::string s; std::getline(f, s, '\0'); return s; };
        if (v > 1) while (f && !wort().empty()) {}
        wort(); wort(); wort(); f.seekg(4, std::ios::cur);
        std::vector<std::pair<std::string, long long>> d; uint32_t nr = 0;
        while (f.read((char*)&nr, 4) && nr && d.size() < 200000) { auto n = wort(); long long g = 0; uint32_t crc; f.read((char*)&g, 8); f.read((char*)&crc, 4); d.push_back({ n, g }); }
        if (!f) return r;
        long long o = f.tellg();
        for (auto& [n, g] : d) {
            if (n.size() > 9 && n.rfind("maps/", 0) == 0 && n.substr(n.size() - 4) == ".bsp") { Karte q; q.name = weit(n.substr(5, n.size() - 9)); q.paket = p; q.bsp = o; if (q.lies(f, o)) r.push_back(std::move(q)); f.clear(); }
            o += g;
        }
        return r;
    }
    // Sucht in allen Steam-Bibliotheken nach Workshop-Karten fuer Rollenspiel-Server. Neueste zuerst.
    static std::vector<Karte> alle(const std::set<std::wstring>& bibliotheken) {
        std::vector<std::pair<std::filesystem::file_time_type, std::filesystem::path>> d; std::error_code e;
        for (auto& b : bibliotheken) {
            auto w = std::filesystem::path(b) / L"steamapps\\workshop\\content\\4000";
            for (auto& o : std::filesystem::directory_iterator(w, e)) for (auto& q : std::filesystem::directory_iterator(o.path(), e))
                if (q.path().extension() == L".gma") d.push_back({ q.last_write_time(e), q.path() });
        }
        std::sort(d.begin(), d.end(), [](auto& a, auto& b) { return a.first > b.first; });
        std::vector<Karte> r; std::set<std::wstring> da;
        for (auto& [t, q] : d) { for (auto& k : ausPaket(q)) if (k.name.rfind(L"rp_", 0) == 0 && da.insert(k.name).second) r.push_back(std::move(k)); if (r.size() >= 6) break; }
        return r;
    }

    static std::vector<uint8_t> stueck(std::ifstream& f, long long bsp, const int* kopf) {
        std::vector<uint8_t> d; if (kopf[1] <= 0 || kopf[1] > 200000000) return d;
        d.resize(kopf[1]); f.seekg(bsp + kopf[0]); if (!f.read((char*)d.data(), d.size())) return {};
        if (d.size() > 17 && !memcmp(d.data(), "LZMA", 4)) {
            uint32_t g, k; memcpy(&g, &d[4], 4); memcpy(&k, &d[8], 4);
            if (g > 400000000 || k > d.size() - 17) return {};
            std::vector<uint8_t> a(g); if (!Lzma::entpacke(&d[17], k, &d[12], a.data(), g)) return {};
            return a;
        }
        return d;
    }
    template <class T> static std::vector<T> liste(const std::vector<uint8_t>& d) { std::vector<T> r(d.size() / sizeof(T)); if (!r.empty()) memcpy(r.data(), d.data(), r.size() * sizeof(T)); return r; }

private:
    struct Ebene { float n[3], d; int art; };
    struct Knoten { int e, k[2]; short rest[10]; };
    struct Modell { float a[3], b[3], o[3]; int kopf, ff, nf; };
    struct Blatt { bool wand; int areal; };
    struct Mass { Ort3 a{ 1e9, 1e9, 1e9 }, b{ -1e9, -1e9, -1e9 }; };
    struct Name { Ort3 p; std::wstring zone; int raum; };
    struct Kasten { Ort3 a, b; std::wstring zone; bool durch = false; bool drin(const Ort3& p) const { return p.x >= a.x && p.x <= b.x && p.y >= a.y && p.y <= b.y && p.z >= a.z && p.z <= b.z; } };
    std::vector<Ebene> ebenen_; std::vector<Knoten> knoten_; std::vector<Blatt> blatt_;
    std::unordered_map<long long, std::vector<int>> sperrNetz_;
    std::map<int, Mass> mass_; std::map<int, std::wstring> fest_; std::vector<Name> namen_; std::vector<Kasten> kasten_; std::map<int, Ort3> platz_;

    int areal(const Ort3& p) const {
        if (knoten_.empty()) return -1;
        int n = 0;
        while (n >= 0) { auto& k = knoten_[n]; auto& e = ebenen_[k.e]; n = k.k[e.n[0] * p.x + e.n[1] * p.y + e.n[2] * p.z - e.d >= 0 ? 0 : 1]; }
        auto& b = blatt_[-1 - n]; return b.wand ? -1 : b.areal;
    }
    bool lies(std::ifstream& f, long long bsp) {
        struct { char k[4]; int v; int l[64][4]; } h;
        f.seekg(bsp); if (!f.read((char*)&h, sizeof h) || memcmp(h.k, "VBSP", 4) || h.v < 19 || h.v > 21) return false;
        auto hol = [&](int i) { return stueck(f, bsp, h.l[i]); };
        ebenen_ = liste<Ebene>(hol(1)); knoten_ = liste<Knoten>(hol(5));
        auto bl = hol(10); size_t bg = h.l[10][2] == 0 ? 56 : 32;
        for (size_t i = 0; i + bg <= bl.size(); i += bg) {
            int inhalt; unsigned short ar; short m[6]; memcpy(&inhalt, &bl[i], 4); memcpy(&ar, &bl[i + 6], 2); memcpy(m, &bl[i + 8], 12);
            Blatt b{ (inhalt & 1) != 0, ar & 511 }; blatt_.push_back(b);
            if (!b.wand && b.areal) { auto& q = mass_[b.areal]; q.a = { std::min(q.a.x, (double)m[0]), std::min(q.a.y, (double)m[1]), std::min(q.a.z, (double)m[2]) }; q.b = { std::max(q.b.x, (double)m[3]), std::max(q.b.y, (double)m[4]), std::max(q.b.z, (double)m[5]) }; }
        }
        for (auto& k : knoten_) { if (k.e < 0 || k.e >= (int)ebenen_.size()) return false; for (int c : k.k) if (c >= (int)knoten_.size() || (c < 0 && -1 - c >= (int)blatt_.size())) return false; }
        auto mo = liste<Modell>(hol(14)); if (ebenen_.empty() || knoten_.empty() || mo.empty()) return false;
        { const auto o = hol(0); namenAus(o, mo); aufzuegeAus(o, mo); sperrenAus(o, mo, hol(17), hol(18), hol(19), bl, bg); markenAus(o, mo); } schilderAus(mo, liste<std::array<float, 3>>(hol(3)), liste<std::array<uint16_t, 2>>(hol(12)), liste<int>(hol(13)), hol(7), hol(6), hol(2), hol(43), liste<int>(hol(44)), hol(45)); vorgaben(); boeden(liste<std::array<float, 3>>(hol(3)), liste<std::array<uint16_t, 2>>(hol(12)), liste<int>(hol(13)), hol(7), hol(6), hol(2), mo[0], hol(26), liste<std::array<float, 5>>(hol(33)));
        schilderDaAus(f, bsp, h.l[35]); return !boden.empty();
    }
    // Welches SCP steht auf dem Schild? Bei den Karten von MG (Area-14, Site-27, Site-05) steht neben jeder Zelle scp_sign.mdl oder scp_sign_2.mdl, die Nummer des Anstrichs sagt welches. Leer = keins oder ein Nebenraum.
public:
    static std::wstring scpSchild(std::string mdl, int haut) {
        for (auto& c : mdl) c = c == '\\' ? '/' : (char)tolower((unsigned char)c); if (const auto s = mdl.rfind('/'); s != mdl.npos) mdl = mdl.substr(s + 1);
        static const std::vector<const wchar_t*> eins{ L"", L"049", L"035", L"527", L"999", L"966", L"939", L"682", L"527", L"173", L"131", L"106", L"096", L"079", L"066", L"008", L"005", L"500", L"650", L"8192", L"268", L"662", L"966", L"457", L"914", L"1025", L"", L"294" }, zwei{ L"", L"178", L"207", L"1762", L"513", L"087", L"330", L"3199", L"74656", L"1437", L"", L"120", L"1048", L"4287", L"012", L"002" };
        const auto* v = mdl == "scp_sign.mdl" ? &eins : mdl == "scp_sign_2.mdl" ? &zwei : nullptr; if (!v || haut < 0 || haut >= (int)v->size() || !*(*v)[haut]) return {}; return std::wstring(L"SCP-") + (*v)[haut];
    }
private:
    void schilderDaAus(std::ifstream& f, long long bsp, const int* kopf35) { // aufgestellte Gegenstaende stehen im "game lump"
        std::vector<uint8_t> d; int n = 0; f.clear(); f.seekg(bsp + kopf35[0]); f.read((char*)&n, 4); for (int i = 0; f && i < n && i < 64; i++) { struct { char id[4]; uint16_t fl, v; int o, l; } g; if (!f.read((char*)&g, 16)) break; if (!memcmp(g.id, "prps", 4)) { const int k[2]{ g.o, g.l }; d = stueck(f, bsp, k); break; } } f.clear(); if (d.size() < 8) return;
        size_t o = 4; memcpy(&n, d.data(), 4); std::vector<std::string> mn; for (int i = 0; i < n && o + 128 <= d.size(); i++, o += 128) mn.emplace_back((char*)&d[o], strnlen((char*)&d[o], 128)); int l; if (o + 4 > d.size()) return; memcpy(&l, &d[o], 4); if (l < 0) return; o += 4 + (size_t)l * 2; if (o + 4 > d.size()) return; memcpy(&n, &d[o], 4); o += 4; const size_t g = n > 0 ? (d.size() - o) / n : 0; if (g < 56) return;
        for (int i = 0; i < n; i++) { const uint8_t* q = &d[o + i * g]; uint16_t t; int haut; float w[6]; memcpy(w, q, 24); memcpy(&t, q + 24, 2); memcpy(&haut, q + 32, 4); if (t < mn.size()) if (auto s = scpSchild(mn[t], haut); !s.empty()) scpSchilder.push_back({ { w[0], w[1], w[2] }, w[4], s }); }
    }
    void boeden(const std::vector<std::array<float, 3>>& ecken, const std::vector<std::array<uint16_t, 2>>& kanten, const std::vector<int>& folge, const std::vector<uint8_t>& fl, const std::vector<uint8_t>& ti, const std::vector<uint8_t>& td, const Modell& welt, const std::vector<uint8_t>& di, const std::vector<std::array<float, 5>>& dv) {
        std::map<int, double> hoehe;
        for (int i = welt.ff; i < welt.ff + welt.nf && (size_t)(i + 1) * 56 <= fl.size(); i++) {
            const uint8_t* q = &fl[(size_t)i * 56]; uint16_t e; int erste; short n; memcpy(&e, q, 2); memcpy(&erste, q + 4, 4); memcpy(&n, q + 8, 2);
            if (e >= ebenen_.size()) continue;
            const float* en = ebenen_[e].n; // zeigt schon in den Raum, das Feld "side" darf man nicht noch einmal anwenden
            short tnr; memcpy(&tnr, q + 10, 2); float farbe[3]{ .3f, .3f, .3f }; int art = 0, tdn = -1;
            if (tnr >= 0 && (size_t)(tnr + 1) * 72 <= ti.size()) { memcpy(&art, &ti[(size_t)tnr * 72 + 64], 4); memcpy(&tdn, &ti[(size_t)tnr * 72 + 68], 4); }
            if (tdn >= 0 && (size_t)(tdn + 1) * 32 <= td.size()) memcpy(farbe, &td[(size_t)tdn * 32], 12);
            // Himmel, unsichtbare Flaechen und Decken weglassen
            if (!(art & (0x2 | 0x4 | 0x40 | 0x80 | 0x100 | 0x200)) && en[2] > -.35f && n >= 3 && erste >= 0 && (size_t)erste + n <= folge.size()) {
                Flaeche3 w; w.unten = 1e9f; double x = 0, y = 0, zz = 0;
                for (int k = 0; k < n; k++) { int s = folge[erste + k]; size_t ke = (size_t)std::abs(s); if (ke >= kanten.size()) break; size_t v = kanten[ke][s >= 0 ? 0 : 1]; if (v >= ecken.size()) break; w.e.push_back(ecken[v]); x += ecken[v][0]; y += ecken[v][1]; zz += ecken[v][2]; w.unten = std::min(w.unten, ecken[v][2]); }
                w.m = { x / n, y / n, zz / n }; for (int k = 0; k < 3; k++) { w.n[k] = en[k]; w.f[k] = farbe[k]; }
                if ((int)w.e.size() == n && areal({ w.m.x + w.n[0] * 6, w.m.y + w.n[1] * 6, w.m.z + w.n[2] * 6 }) > 0) flaechen.push_back(std::move(w));
            }
            if (en[2] < .7f || n < 3 || erste < 0 || (size_t)erste + n > folge.size()) continue;
            Boden b; b.x0 = b.y0 = 1e9f; b.x1 = b.y1 = -1e9f; double x = 0, y = 0, zz = 0; bool ok = true;
            for (int k = 0; k < n; k++) {
                int s = folge[erste + k]; size_t ke = (size_t)std::abs(s); if (ke >= kanten.size()) { ok = false; break; }
                size_t v = kanten[ke][s >= 0 ? 0 : 1]; if (v >= ecken.size()) { ok = false; break; }
                auto& c = ecken[v]; b.e.push_back({ c[0], c[1] }); x += c[0]; y += c[1]; zz += c[2];
                b.x0 = std::min(b.x0, c[0]); b.x1 = std::max(b.x1, c[0]); b.y0 = std::min(b.y0, c[1]); b.y1 = std::max(b.y1, c[1]);
            }
            if (!ok) continue;
            b.m = { x / n, y / n, zz / n }; b.z = (float)b.m.z;
            for (size_t k = 0, j = b.e.size() - 1; k < b.e.size(); j = k++) b.flaeche += (b.e[k].first * b.e[j].second - b.e[j].first * b.e[k].second) / 2;
            b.flaeche = std::abs(b.flaeche);
            int r = areal({ b.m.x, b.m.y, b.m.z + 40 }); if (r <= 0) r = areal({ b.m.x, b.m.y, b.m.z + 8 });
            if (r <= 0) continue; // unter der Erde oder im Himmel, da kommt niemand hin
            if (fest_.empty() || (fest_.count(r) && fest_[r] != L"Oberfläche")) hoehe[(int)std::floor(b.z / 32)] += b.flaeche;
            short dn; memcpy(&dn, q + 12, 2); if (dn >= 0 && (size_t)(dn + 1) * 176 <= di.size() && n == 4) { // gewoelbtes Gelaende
                const uint8_t* w = &di[(size_t)dn * 176]; float s0[3]; int vs, po; memcpy(s0, w, 12); memcpy(&vs, w + 12, 4); memcpy(&po, w + 20, 4); const int g = (1 << std::clamp(po, 1, 4)) + 1;
                if (po >= 1 && po <= 4 && vs >= 0 && (size_t)vs + g * g <= dv.size()) {
                    std::array<float, 3> e4[4]; for (int c = 0; c < 4; c++) { const int s = folge[erste + c]; e4[c] = ecken[kanten[std::abs(s)][s >= 0 ? 0 : 1]]; } int a = 0; float bd = 1e18f; for (int j = 0; j < 4; j++) { float t = 0; for (int c = 0; c < 3; c++) t += (e4[j][c] - s0[c]) * (e4[j][c] - s0[c]); if (t < bd) { bd = t; a = j; } }
                    Huegel hu; hu.g = g; hu.p.resize((size_t)g * g); double sum = 0; for (int y1 = 0; y1 < g; y1++) for (int x1 = 0; x1 < g; x1++) { const float u = y1 / (g - 1.f), v = x1 / (g - 1.f); auto& d = dv[(size_t)vs + y1 * g + x1]; auto& o = hu.p[(size_t)y1 * g + x1]; for (int c = 0; c < 3; c++) { const float l = e4[a][c] + (e4[(a + 1) % 4][c] - e4[a][c]) * u, r1 = e4[(a + 3) % 4][c] + (e4[(a + 2) % 4][c] - e4[(a + 3) % 4][c]) * u; o[c] = l + (r1 - l) * v + d[c] * d[3]; } sum += o[2]; }
                    b.huegel = (int)huegel.size(); b.z = float(sum / (g * g)); huegel.push_back(std::move(hu)); } }
            boden.push_back(std::move(b));
        }
        double m = 0; for (auto& [z, a] : hoehe) if (a > m) { m = a; haupt = z * 32.f + 16; }
    }
    void namenAus(const std::vector<uint8_t>& d, const std::vector<Modell>& mo) {
        laengeEntities = d.size(); std::string s((const char*)d.data(), d.size()), k, n, o, m; bool wert = false; std::string key;
        for (size_t i = 0; i < s.size(); i++) {
            if (s[i] == '{') { n.clear(); o.clear(); m.clear(); wert = false; }
            else if (s[i] == '"') {
                size_t j = s.find('"', i + 1); if (j == s.npos) break;
                std::string w = s.substr(i + 1, j - i - 1); i = j;
                if (!wert) key = w; else if (key == "targetname") n = w; else if (key == "origin") o = w; else if (key == "model") m = w;
                wert = !wert;
            } else if (s[i] == '}' && !n.empty()) {
                Ort3 p; bool da = sscanf_s(o.c_str(), "%lf %lf %lf", &p.x, &p.y, &p.z) == 3;
                if (m.size() > 1 && m[0] == '*') { size_t q = (size_t)atoi(m.c_str() + 1); if (q < mo.size()) { auto& a = mo[q]; p.x += (a.a[0] + a.b[0]) / 2; p.y += (a.a[1] + a.b[1]) / 2; p.z += (a.a[2] + a.b[2]) / 2; da = true; } }
                if (da) if (auto z = ausName(n); !z.empty()) namen_.push_back({ p, z, areal(p) });
            }
        }
    }
    // Welcher Ort steckt in diesem Namen? Nur was jeder sucht: Zellen und die paar grossen Orte. Leer = keiner.
public:
    static std::wstring ortAus(std::string n, bool schild) {
        for (auto& c : n) c = c == '\\' ? '/' : c == '-' || c == ' ' ? '_' : (char)tolower((unsigned char)c); if (const auto s = n.rfind('/'); s != n.npos) n = n.substr(s + 1); auto zahl = [](char c) { return c >= '0' && c <= '9'; }; auto hat = [&](const char* w) { return n.find(w) != n.npos; };
        auto scp = [&](size_t i) -> std::wstring { size_t j = i; while (j < n.size() && zahl(n[j])) j++; if (j - i < 3 || j - i > 4 || (j - i == 4 && n[i] == '0')) return {}; if (n.find_first_not_of(n[i], i) >= j) return {}; return L"SCP-" + weit(n.substr(i, j - i)); };
        if (const auto s = n.find("scp"); s != n.npos && (!s || !isalpha((unsigned char)n[s - 1]))) if (auto r = scp(s + 3 + (s + 3 < n.size() && n[s + 3] == '_')); !r.empty()) return r;
        if (schild && (hat("schild") || hat("sign") || hat("label"))) if (const auto u = n.rfind('_'); u != n.npos && n.size() - u > 3 && n.find_first_not_of("0123456789", u + 1) == n.npos) if (auto r = scp(u + 1); !r.empty()) return r;
        if (!schild && n.size() > 4 && zahl(n[0])) { size_t j = 0; while (j < n.size() && zahl(n[j])) j++; if (j < n.size() && !zahl(n[j])) if (auto r = scp(0); !r.empty()) return r; }
        if (hat("lockdown") || hat("poster") || hat("scam") || hat("dodont") || hat("elev") || hat("vent") || hat("red_wall") || hat("blue_wall")) return {};
        if (hat("medbay") || hat("medicalbay") || (!schild && n.rfind("med_door", 0) == 0)) return L"Medbay"; if (hat("cafeteria") || hat("kantine")) return L"Kantine"; if (hat("armory") || hat("waffenkammer")) return L"Waffenkammer";
        if (hat("gate_a") || hat("gatea") || hat("sign_gate_01a")) return L"Gate A"; if (hat("gate_b") || hat("gateb") || hat("sign_gate_01b")) return L"Gate B"; if (schild) return {};
        if (hat("dclass") || hat("classd") || hat("classed") || hat("d_block") || hat("dtrakt") || hat("dtract")) return L"D-Trakt"; if (n.rfind("range_", 0) == 0 || hat("shooting") || hat("schiess")) return L"Schießstand"; if (hat("bunker") || hat("shelter")) return L"Bunker"; if (hat("warhead")) return L"Warhead"; return {};
    }
private:
    void markenAus(const std::vector<uint8_t>& d, const std::vector<Modell>& mo) {
        std::map<std::string, std::string> o; std::string s((const char*)d.data(), d.size()), key; bool wert = false;
        for (size_t i = 0; i < s.size(); i++) {
            if (s[i] == '{') { o.clear(); wert = false; }
            else if (s[i] == '"') { const size_t j = s.find('"', i + 1); if (j == s.npos) break; auto w = s.substr(i + 1, j - i - 1); i = j; if (!wert) key = w; else o.insert({ key, w }); wert = !wert; }
            else if (s[i] == '}') { const auto& c = o["classname"]; if (const auto& m1 = o["model"]; m1.size() > 1 && m1[0] == '*') { Ort3 q; if (sscanf_s(o["origin"].c_str(), "%lf %lf %lf", &q.x, &q.y, &q.z) == 3) platz_[atoi(m1.c_str() + 1)] = q; } const bool tuer = c == "func_door" || c == "func_door_rotating" || c == "prop_door_rotating" || c == "func_movelinear", decal = c == "infodecal"; if (!tuer && !decal) continue; const auto n = ortAus(o[decal ? "texture" : "targetname"], decal);
                Ort3 p; const bool da = sscanf_s(o["origin"].c_str(), "%lf %lf %lf", &p.x, &p.y, &p.z) == 3; const auto& m = o["model"]; if (const size_t q = m.size() > 1 && m[0] == '*' ? (size_t)atoi(m.c_str() + 1) : 0; q && q < mo.size()) { p.x += (mo[q].a[0] + mo[q].b[0]) / 2; p.y += (mo[q].a[1] + mo[q].b[1]) / 2; p.z += (mo[q].a[2] + mo[q].b[2]) / 2; } else if (!da) continue; if (tuer && c != "func_movelinear") { tueren.push_back(p); std::array<float, 3> g{}; if (const size_t q = m.size() > 1 && m[0] == '*' ? (size_t)atoi(m.c_str() + 1) : 0; q && q < mo.size()) for (int a = 0; a < 3; a++) g[a] = mo[q].b[a] - mo[q].a[a]; tuerMass.push_back(g); } if (!n.empty()) marken.push_back({ p, n, decal }); }
        }
    }
    void schilderAus(const std::vector<Modell>& mo, const std::vector<std::array<float, 3>>& ecken, const std::vector<std::array<uint16_t, 2>>& kanten, const std::vector<int>& folge, const std::vector<uint8_t>& fl, const std::vector<uint8_t>& ti, const std::vector<uint8_t>& td, const std::vector<uint8_t>& text, const std::vector<int>& tab, const std::vector<uint8_t>& ov) {
        std::vector<std::wstring> ort(ti.size() / 72); bool eins = false; for (size_t i = 0; i < ort.size(); i++) { int t; memcpy(&t, &ti[i * 72 + 68], 4); if (t < 0 || (size_t)(t + 1) * 32 > td.size()) continue; int nr; memcpy(&nr, &td[(size_t)t * 32 + 12], 4); if (nr < 0 || nr >= (int)tab.size() || tab[nr] < 0 || tab[nr] >= (int)text.size()) continue; size_t e = tab[nr]; std::string n; while (e < text.size() && text[e] && n.size() < 200) n += (char)text[e++]; ort[i] = ortAus(n, true); eins |= !ort[i].empty(); } if (!eins) return;
        for (size_t mn = 0; mn < mo.size(); mn++) for (int i = std::max(0, mo[mn].ff); i < mo[mn].ff + mo[mn].nf && (size_t)(i + 1) * 56 <= fl.size(); i++) { const uint8_t* q = &fl[(size_t)i * 56]; int erste; short n, t; memcpy(&erste, q + 4, 4); memcpy(&n, q + 8, 2); memcpy(&t, q + 10, 2); if (t < 0 || t >= (int)ort.size() || ort[t].empty() || n < 3 || erste < 0 || (size_t)erste + n > folge.size()) continue;
            Ort3 p; int z = 0; for (int k = 0; k < n; k++) { const int s = folge[erste + k]; const size_t ke = (size_t)std::abs(s); if (ke >= kanten.size()) break; const size_t v = kanten[ke][s >= 0 ? 0 : 1]; if (v >= ecken.size()) break; p.x += ecken[v][0]; p.y += ecken[v][1]; p.z += ecken[v][2]; z++; } if (z) { const auto o = platz_.count((int)mn) ? platz_[(int)mn] : Ort3{}; marken.push_back({ { p.x / z + o.x, p.y / z + o.y, p.z / z + o.z }, ort[t], true }); } }
        for (size_t i = 0; (i + 1) * 352 <= ov.size(); i++) { short t; float p[3]; memcpy(&t, &ov[i * 352 + 4], 2); memcpy(p, &ov[i * 352 + 328], 12); if (t >= 0 && t < (int)ort.size() && !ort[t].empty()) marken.push_back({ { p[0], p[1], p[2] }, ort[t], true }); }
    }
    // Fahrstuehle stehen in der Karte: entweder zwei Kabinen, die sich gegenseitig teleportieren, oder eine Plattform, die wirklich faehrt.
    void aufzuegeAus(const std::vector<uint8_t>& d, const std::vector<Modell>& mo) {
        using Obj = std::map<std::string, std::string>; std::vector<Obj> v; Obj o; std::string s((const char*)d.data(), d.size()), key; bool wert = false;
        for (size_t i = 0; i < s.size(); i++) {
            if (s[i] == '{') { o.clear(); wert = false; }
            else if (s[i] == '"') { const size_t j = s.find('"', i + 1); if (j == s.npos) break; auto w = s.substr(i + 1, j - i - 1); i = j; if (!wert) key = w; else o.insert({ key, w }); wert = !wert; }
            else if (s[i] == '}') { const auto& c = o["classname"]; if (c == "trigger_teleport" || c == "info_teleport_destination" || c == "info_landmark" || c == "func_movelinear") v.push_back(o); }
        }
        auto ort = [](Obj& q) { Ort3 p; sscanf_s(q["origin"].c_str(), "%lf %lf %lf", &p.x, &p.y, &p.z); return p; }; auto modell = [&](Obj& q) -> const Modell* { const auto& m = q["model"]; const size_t n = m.size() > 1 && m[0] == '*' ? (size_t)atoi(m.c_str() + 1) : 0; return n && n < mo.size() ? &mo[n] : nullptr; };
        auto such = [&](const std::string& n, const char* c) -> std::optional<Ort3> { if (n.empty()) return {}; for (auto& q : v) if (q["targetname"] == n && q["classname"] == c) return ort(q); return {}; };
        struct T { Ort3 von, nach; }; std::vector<T> t;
        for (auto& q : v) if (q["classname"] == "trigger_teleport") {
            auto nach = such(q["target"], "info_teleport_destination"); if (!nach) continue; auto von = such(q["landmark"], "info_landmark");
            if (!von) { auto* m = modell(q); if (!m) continue; von = ort(q); von->x += (m->a[0] + m->b[0]) / 2; von->y += (m->a[1] + m->b[1]) / 2; von->z += m->a[2]; } t.push_back({ *von, *nach });
        }
        for (size_t i = 0; i < t.size(); i++) for (size_t j = i + 1; j < t.size(); j++) if (weg(t[i].von, t[j].nach) < 150 && weg(t[j].von, t[i].nach) < 150) { aufzuege.push_back({ t[i].von, t[j].von, 70, 70, 10 }); break; } // hin und zurueck, sonst ist es eine Falle oder ein Schacht
        for (auto& q : v) if (q["classname"] == "func_movelinear") {
            std::string n = q["targetname"]; for (auto& c : n) c = (char)tolower((unsigned char)c); if (n.find("elev") == n.npos && n.find("lift") == n.npos && n.find("aufzug") == n.npos) continue; auto* m = modell(q); if (!m) continue;
            float nick = 0; sscanf_s(q["movedir"].c_str(), "%f", &nick); const double w = atof(q["movedistance"].c_str()), v1 = atof(q["speed"].c_str()); if (std::abs(std::abs(nick) - 90) > 1 || w < 100 || v1 <= 0) continue;
            Ort3 a = ort(q); a.x += (m->a[0] + m->b[0]) / 2; a.y += (m->a[1] + m->b[1]) / 2; a.z += m->b[2]; const float r = std::max(m->b[0] - m->a[0], m->b[1] - m->a[1]) / 2 + 60; Ort3 b = a; b.z += nick < 0 ? w : -w; aufzuege.push_back({ a, b, r, r, w / v1 });
        }
    }
    void sperrenAus(const std::vector<uint8_t>& d, const std::vector<Modell>& mo, const std::vector<uint8_t>& lb, const std::vector<uint8_t>& br, const std::vector<uint8_t>& se, const std::vector<uint8_t>& bl, size_t bg) {
        std::set<int> da; auto nimm = [&](int kopf, int maske, const Ort3& o) { // alle Bausteine unter diesem Knoten
            std::vector<int> st{ kopf }; std::set<int> v; while (!st.empty()) { const int n = st.back(); st.pop_back(); if (n >= 0) { if (n < (int)knoten_.size()) { st.push_back(knoten_[n].k[0]); st.push_back(knoten_[n].k[1]); } continue; }
                const size_t i = (size_t)(-1 - n) * bg; if (i + 28 > bl.size()) continue; uint16_t e, z; memcpy(&e, &bl[i + 24], 2); memcpy(&z, &bl[i + 26], 2); for (int k = e; k < e + z && (size_t)(k + 1) * 2 <= lb.size(); k++) { uint16_t b; memcpy(&b, &lb[(size_t)k * 2], 2); v.insert(b); } }
            for (int b : v) { if ((size_t)(b + 1) * 12 > br.size()) continue; int w[3]; memcpy(w, &br[(size_t)b * 12], 12); if (!(w[2] & maske)) continue; Sperre q; q.art = w[2]; for (int k = 0; k < 3; k++) { q.a[k] = -1e9f; q.b[k] = 1e9f; }
                for (int k = w[0]; k < w[0] + w[1] && (size_t)(k + 1) * 8 <= se.size(); k++) { uint16_t e; memcpy(&e, &se[(size_t)k * 8], 2); if (e >= ebenen_.size()) continue; auto& p = ebenen_[e]; const float t = p.d + (float)(p.n[0] * o.x + p.n[1] * o.y + p.n[2] * o.z); q.s.push_back({ p.n[0], p.n[1], p.n[2], t }); for (int c = 0; c < 3; c++) if (p.n[c] > .999f) q.b[c] = std::min(q.b[c], t); else if (p.n[c] < -.999f) q.a[c] = std::max(q.a[c], -t); }
                if (q.s.size() < 4 || q.a[0] < -1e8f || q.b[0] > 1e8f || q.a[1] < -1e8f || q.b[1] > 1e8f || q.a[2] < -1e8f || q.b[2] > 1e8f) continue; sperren.push_back(std::move(q)); } };
        nimm(mo[0].kopf, 0x10000 | 0x2 | 0x8, {});
        std::map<std::string, std::string> o; std::string s((const char*)d.data(), d.size()), key; bool wert = false;
        for (size_t i = 0; i < s.size(); i++) {
            if (s[i] == '{') { o.clear(); wert = false; }
            else if (s[i] == '"') { const size_t j = s.find('"', i + 1); if (j == s.npos) break; auto w = s.substr(i + 1, j - i - 1); i = j; if (!wert) key = w; else o.insert({ key, w }); wert = !wert; }
            else if (s[i] == '}') { const auto& c = o["classname"]; Ort3 p; sscanf_s(o["origin"].c_str(), "%lf %lf %lf", &p.x, &p.y, &p.z); if (c.rfind("info_player", 0) == 0 || c == "gmod_player_start") starts.push_back(p);
                const auto& m = o["model"]; const size_t n = m.size() > 1 && m[0] == '*' ? (size_t)atoi(m.c_str() + 1) : 0;
                if (c == "func_door" || c == "func_door_rotating" || c == "prop_door_rotating" || c == "func_button" || c == "func_rot_button") { Ort3 q = p; if (n && n < mo.size()) { q.x += (mo[n].a[0] + mo[n].b[0]) / 2; q.y += (mo[n].a[1] + mo[n].b[1]) / 2; q.z += (mo[n].a[2] + mo[n].b[2]) / 2; } zeichen.push_back(q); }
                if (n && n < mo.size() && ((c == "func_brush" && o["targetname"].empty() && o["Solidity"] != "1" && o["StartDisabled"] != "1") || c == "func_wall" || c == "func_lod")) nimm(mo[n].kopf, 0x1 | 0x10000 | 0x2 | 0x8, p); } // ohne Namen: kann nie aufgehen
        }
        for (int i = 0; i < (int)sperren.size(); i++) { auto& q = sperren[i]; for (long long x = (long long)std::floor((q.a[0] - 20) / 256); x <= (long long)std::floor((q.b[0] + 20) / 256); x++) for (long long y = (long long)std::floor((q.a[1] - 20) / 256); y <= (long long)std::floor((q.b[1] + 20) / 256); y++) sperrNetz_[x * 100003 + y].push_back(i); }
    }
    // "lcz_door_2" oder "tesla_hcz1" -> LCZ, HCZ
    static std::wstring ausName(std::string n) {
        for (auto& c : n) c = (char)tolower((unsigned char)c);
        if (n.find("classd") != n.npos || n.find("classed") != n.npos || n.find("dblock") != n.npos || n.find("d_block") != n.npos) return L"D-Trakt";
        for (auto [k, z] : { std::pair{ "lcz", L"LCZ" }, { "hcz", L"HCZ" }, { "ez", L"EZ" } }) {
            size_t i = n.find(k), l = strlen(k);
            for (; i != n.npos; i = n.find(k, i + 1)) if ((i == 0 || !isalpha((unsigned char)n[i - 1])) && (i + l == n.size() || !isalpha((unsigned char)n[i + l]))) return z;
        }
        return L"";
    }
    // Handverlesene Zonen: ein Punkt je Raum. Als Punkte statt Raum-Nummern, damit kleine Karten-Updates nichts verschieben.
    void vorgaben() {
        using Liste = std::vector<std::pair<const wchar_t*, const char*>>; const bool a14 = name.rfind(L"rp_mg_area14", 0) == 0; if (!a14 && name.rfind(L"rp_mg_site27", 0) != 0) return;
        static const Liste site27{
            { L"D-Trakt", "-3936,15236,-2450 -3939,14050,-2450 -4480,12889,-2450 -4948,11050,-2185 -5603,11272,-2094 -5131,13813,-2450 -4652,13980,-2449 -5132,12603,-3334" },
            { L"Schießstand", "-851,12938,-2176" },
            { L"LCZ", "-4799,10817,-2226 -4139,11151,-2226 -3111,10880,-2226 -3051,9614,-2226 -4651,9509,-2226 -2504,8994,-2226 -3855,9631,-2226 -3021,8055,-2226 -3377,8979,-2225 -3032,8984,-2226 -4583,9009,-2226 -5148,8607,-2226 -5596,8994,-2226 -6346,9335,-2226 -6437,10178,-2226 -7491,10200,-2226 -7582,8965,-2226 -6701,8994,-2226 -8450,8986,-2226 -3166,7303,-2226 -5009,7940,-2226 -1784,8102,-2226 -5941,6953,-2866 -6589,7098,-2226 -4902,7374,-2474 -4727,5839,-2226 -6441,8333,-1962 -6852,7573,-1961 -6511,8395,-2225 -7892,8435,-2226 -7892,5025,-2226" },
            { L"HCZ", "-8718,11865,-520 -7463,13098,-511 -7352,11527,-520 -4652,5097,-2226 -9677,5834,-533 -7298,5294,-2226 -7271,4872,-2311 -6120,2564,-1966 -2843,3668,-2224 -4414,3241,-2804 -5773,4661,-2226 -5305,4661,-2226 -6212,4468,-2226 -5933,3233,-2226 -6524,3135,-2370 -6687,1834,-2610 -6524,1131,-2226 -7148,3419,-2226 -7624,3923,-3324 -8300,3290,-2226 -9517,4185,-2614 -10088,2980,-2418 -8481,2636,-2226 -8924,3223,-2226 -7715,1911,-2866 -8910,1996,-2226 -8169,1257,-2226 -8924,2615,-2618 -9161,780,-2226 -9749,1969,-2226 -9923,694,-2226 -8607,157,-2226 -6860,1120,-2638 -4271,1931,-2843 -5487,1806,-2891 -5527,783,-2610 -7884,-256,-2610 -8158,654,-2610 -8847,1859,-2658 -7641,2863,-2610 -7164,185,-2610 -7537,984,-2609 -7368,6487,-3524 -7047,5219,-3574" },
            { L"EZ", "-4983,-581,-2226 -6017,-254,-2226 -6524,-2156,-2253 -5839,-202,-2226 -7240,-269,-2226 -8251,144,-2226" },
            { L"Oberfläche", "5471,-3640,73 9289,5416,96 7557,5882,-55 7793,5269,137 7905,4656,137 7519,2759,-54 -5810,2673,-55 9289,5416,-55 -3334,-2900,-489 -3981,-2493,-489 -3973,-3426,-489 -6168,-3234,-339 -4944,-3473,-489" } };
        static const Liste area14{ // die Tueren heissen dort nur zum Teil nach der Zone, in der sie stehen
            { L"D-Trakt", "-1882,1618,-2727 -1178,2834,-2906 -2052,2172,-2883 -2842,1746,-2665 -1050,1106,-2426 -154,658,-2523 -986,530,-2883 -1968,2664,-2876 -2842,3090,-2883 -3226,2258,-2883 -3610,1234,-2883 -1050,-1070,-2883" },
            { L"LCZ", "2022,274,-2867 3046,722,-3011 2854,-46,-3011 848,-216,-2888 3814,-942,-3011 3728,-2244,-3011 2342,-1966,-1365 486,-1646,-3011 -560,-1284,-2992 3216,-324,-3011 2342,-814,-3011 3110,-1262,-3011 2278,-1582,-3011 1574,-1134,-3005 1894,-2414,-3651 2278,-2670,-3011 1702,-3438,-3011" },
            { L"HCZ", "8038,1106,-3459 5734,2642,-3010 6246,2002,-2843 5734,2002,-2843 4048,3004,-3011 5072,1980,-3011 6246,786,-3011 5542,1426,-3011 4262,3346,-3011 4262,1618,-3011 7334,402,-3006 5606,1042,-3011 4838,530,-3381 4198,1298,-3395 4390,1682,-3395 4390,1362,-3395 6928,636,-3459 6566,338,-3459 5840,700,-3444 4134,18,-3395 2790,-558,-3505 3622,3474,-3395 1574,2066,-3395 2406,1426,-3395 3750,594,-3395 2982,594,-3395 5414,-942,-3011 6800,-900,-3011 6268,-1604,-3011 1830,-430,-3395 2022,-878,-3343 1190,-878,-3395 1638,-1262,-3406" },
            { L"EZ", "2214,4242,-3011 1574,4562,-2974 1574,4178,-3011 934,4178,-3011 1104,2236,-3011 2512,2216,-2979 742,3474,-3139 550,2066,-3011 2214,3602,-3011 2448,1276,-3011 1638,1362,-3011" },
            { L"Schießstand", "7398,-2862,-3011" },
            { L"Oberfläche", "5414,-2158,252 -2138,1746,368 4326,-1582,-92 4710,-2798,-92 1830,-4398,108 2790,-5486,108 -3802,2002,-1372 -4442,2258,108 -3098,-1134,-156 -4698,1682,-348 -5658,914,108 -4634,-46,-348 -1434,-878,532 -986,-1518,676 -2010,-942,108 -4186,-174,-156 -3632,-1112,-244 -3866,-5166,-230" } };
        for (auto& [zone, punkte] : a14 ? area14 : site27) { std::istringstream s(punkte); for (std::string t; s >> t;) { Ort3 p; if (sscanf_s(t.c_str(), "%lf,%lf,%lf", &p.x, &p.y, &p.z) == 3) if (int r = areal(p); r > 0) fest_[r] = zone; } }
        if (a14) { // Raeume, durch die eine Zonengrenze geht: die Checkpoints (die HCZ faengt hinter den Tueren mit dem Schild "Heavy Containment Zone" an), die Schleuse zwischen LCZ und HCZ und der Aufzug aus der EZ
            kasten_.push_back({ { 4480, -1240, -3100 }, { 4862, -620, -2860 }, L"LCZ" }); kasten_.push_back({ { 2560, 2640, -3100 }, { 2942, 3180, -2860 }, L"EZ" });
            kasten_.push_back({ { 3000, -340, -3100 }, { 5300, 590, -2800 }, L"LCZ" }); kasten_.push_back({ { 4700, 590, -3100 }, { 5300, 676, -2860 }, L"LCZ" }); kasten_.push_back({ { 2570, 1100, -3480 }, { 2800, 1420, -3200 }, L"HCZ" }); return;
        }
        // Der Red Room (in der Karte "redroom") liegt als obere Etage in einem Raum des D-Trakts.
        kasten_.push_back({ { -5805, 13600, -2285 }, { -5255, 13920, -2085 }, L"Red Room", true });
    }
};

// Merkt sich, welche Karte gerade zu den Positionen passt.
class Kartenwahl {
public:
    std::vector<Karte> karten; bool geladen = false;
    const Karte* jetzt() const { return karten.empty() || wert_.empty() || wert_[i_] < .3 ? nullptr : &karten[i_]; }
    const Karte* gezeigt() const { return karten.empty() ? nullptr : &karten[i_]; } // auch ohne Position
    const Karte* nach(const std::wstring& n) const { if (n.empty()) return gezeigt(); for (auto& k : karten) if (k.name == n) return &k; return nullptr; }
    // Neu eingelesene Karten. Die Wahl faengt von vorn an.
    void nimm(std::vector<Karte> k) { karten = std::move(k); geladen = true; wert_.clear(); i_ = 0; setze(server_); }
    // Diese Map laeuft laut Server. Ohne Position wird sie gezeigt, bei gleicher Passung gewinnt sie. false = hier fehlt sie.
    bool setze(const std::wstring& n) { server_ = n; for (size_t k = 0; k < karten.size(); k++) if (karten[k].name == n) { if (i_ != k) { i_ = k; wert_.clear(); } return true; } return false; }
    const std::wstring& server() const { return server_; }
    void sieh(const Ort3& p) {
        if (karten.empty()) return;
        bool neu = wert_.size() != karten.size();
        if (!neu && weg(p, zuletzt_) < 40) return;
        zuletzt_ = p; if (neu) wert_.assign(karten.size(), 0);
        for (size_t k = 0; k < karten.size(); k++) { double g = karten[k].passt(p); wert_[k] = neu ? g : wert_[k] * .8 + g * .2; }
        for (size_t k = 0; k < karten.size(); k++) if (wert_[k] + (karten[k].name == server_ ? .2 : 0) > wert_[i_] + (karten[i_].name == server_ ? .2 : 0) + (neu ? 0 : .25)) i_ = k;
    }
private:
    std::vector<double> wert_; size_t i_ = 0; std::wstring server_; Ort3 zuletzt_{ 1e9, 1e9, 1e9 };
};

// Der Spieler sagt: hier ist diese Zone. Gilt fuer den Raum, auch rueckwirkend.
inline void lerne(Buch& b, const Karte& k, const Ort3& p, const std::wstring& zone) {
    auto alt = k.zone(p, b.lehren);
    std::erase_if(b.lehren, [&](const Lehre& l) { return l.karte == k.name && k.gleicherBereich(l.pos, p); });
    if (k.zone(p, b.lehren) != zone) b.lehren.push_back({ k.name, p, zone });
    for (auto& s : b.liste) if (s.pos && (s.karte.empty() || s.karte == k.name) && (s.ohneZone() || s.zone == alt) && k.gleicherBereich(*s.pos, p)) s.zone = zone;
}
// Offene Suchen mit Position nachtragen, sobald die Karte da ist.
inline int trageNach(Buch& b, const Karte& k) {
    int n = 0;
    for (auto& s : b.liste) if (s.ohneZone() && s.pos && (s.karte.empty() || s.karte == k.name) && k.passt(*s.pos) > 0) if (auto z = k.zone(*s.pos, b.lehren); !z.empty()) { s.zone = z; s.karte = k.name; n++; }
    return n;
}
