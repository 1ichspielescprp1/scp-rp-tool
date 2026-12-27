// Weisse Flecken: welche Teile der Karte man schon gesehen hat. Gespeichert werden nur die Stellen, an denen man stand
// ("gesehen/<karte>.csv"). Was man von dort sehen konnte, wird daraus gerechnet: mit Sichtlinie, nie durch Waende.
#pragma once
#include "karte.h"
#include <filesystem>
#include <fstream>
#include <queue>
#include <thread>
#include <unordered_set>

class Gesehen {
public:
    static constexpr int G = 64, ZH = 48; // Kantenlaenge einer Bodenzelle, Hoehe einer Schicht im Lichtbild
    static constexpr double WEIT = 640, NEBENAN = 230; // so weit sieht man im selben Raum und durch eine offene Tuer
    struct Zelle { float x, y, z; int ix, iy, nach = -1; int zone = -1; bool zaehlt = false, da = false; float hell = 0; };
    struct Stand { int da = 0, alle = 0; double teil() const { return alle ? (double)da / alle : 0; } };

    std::wstring karte; std::vector<Zelle> zellen; int fassung = 0; bool fehler = false; // fassung steigt, wenn sich das Lichtbild aendert
    int nx = 0, ny = 0, nz = 0; float x0 = 0, y0 = 0, z0 = 0; std::vector<uint8_t> bild; // Lichtbild: 0 = dunkel, 255 = gesehen
    int von = 0, bis = 0; // geaenderte Schichten in y seit dem letzten Abholen
    bool leer() const { return zellen.empty(); }

    void baue(const Karte& k) {
        karte = k.name; zellen.clear(); erste_.clear(); stand_.clear(); laeuft_.clear(); steh_.clear(); fremd_.clear(); letzte_.reset(); seit = 0; zonen_.clear(); namen_.clear(); bild.clear(); fassung++; if (k.boden.empty()) return;
        float ax = 1e9f, ay = 1e9f, az = 1e9f, bx = -1e9f, by = -1e9f, bz = -1e9f; for (auto& b : k.boden) { ax = std::min(ax, b.x0); ay = std::min(ay, b.y0); az = std::min(az, b.z); bx = std::max(bx, b.x1); by = std::max(by, b.y1); bz = std::max(bz, b.z); }
        x0 = ax - G; y0 = ay - G; z0 = az - ZH; nx = std::min(1024, (int)((bx - x0) / G) + 2); ny = std::min(1024, (int)((by - y0) / G) + 2); nz = std::min(256, (int)((bz - z0 + 260) / ZH) + 1);
        erste_.assign((size_t)nx * ny, -1);
        for (auto& b : k.boden) for (int iy = std::max(0, zy(b.y0)); iy <= std::min(ny - 1, zy(b.y1)); iy++) for (int ix = std::max(0, zx(b.x0)); ix <= std::min(nx - 1, zx(b.x1)); ix++) {
            const float mx = x0 + (ix + .5f) * G, my = y0 + (iy + .5f) * G; static const float v[5][2]{ { 0, 0 }, { -22, -22 }, { 22, -22 }, { -22, 22 }, { 22, 22 } };
            for (auto& o : v) {
                const float x = mx + o[0], y = my + o[1]; if (!Karte::drin(b, x, y)) continue; const float bz1 = k.hoehe(b, x, y); const Ort3 p{ x, y, bz1 + 30. }; if (k.raum(p) <= 0 || k.raum({ x, y, bz1 + 8. }) <= 0) continue;
                bool gibts = false; for (int i = erste_[(size_t)iy * nx + ix]; i >= 0; i = zellen[i].nach) if (std::abs(zellen[i].z - bz1) < 44) { zellen[i].z = std::max(zellen[i].z, bz1); gibts = true; break; }
                if (!gibts) { zellen.push_back({ x, y, bz1, ix, iy, erste_[(size_t)iy * nx + ix] }); erste_[(size_t)iy * nx + ix] = (int)zellen.size() - 1; } break;
            }
        }
        // Kleine Inseln (Schrankdecken, Vorspruenge) erreicht niemand, sie zaehlen nicht in die Prozente.
        std::vector<char> war(zellen.size()); std::vector<int> insel;
        for (int s = 0; s < (int)zellen.size(); s++) if (!war[s]) {
            insel.assign(1, s); war[s] = 1; for (size_t q = 0; q < insel.size(); q++) nachbarn(insel[q], [&](int j) { if (!war[j]) { war[j] = 1; insel.push_back(j); } });
            if (insel.size() >= 14) for (int i : insel) zellen[i].zaehlt = true;
        }
        gross_.resize(zellen.size()); for (size_t i = 0; i < zellen.size(); i++) gross_[i] = zellen[i].zaehlt;
        bild.assign((size_t)nx * ny * nz, 0); von = 0; bis = ny;
    }
    // Was zu Fuss nicht geht, zaehlt nicht: hinter Glas und unsichtbaren Sperren, auf Absaetzen, oder ein Schacht, aus dem man nie wieder rauskommt.
    // Vorsicht geht vor: Steht dort eine Tuer, ein Knopf oder ein Fahrstuhl, zaehlt es trotzdem, dann fuehrt nur ein Weg hin, den die Karte nicht verraet.
    // stellen = wo schon jemand stand (Augenhoehe), das ist der beste Beweis.
    void pruefeWege(const Karte& k, const std::vector<Ort3>& stellen) {
        const int n = (int)zellen.size(); if (!n) return; hin_.assign(n, {}); her_.assign(n, {});
        const int t = (int)std::clamp(std::thread::hardware_concurrency() / 2, 1u, 4u); std::vector<std::vector<std::pair<int, int>>> v(t); std::vector<std::thread> th;
        auto teil = [&](int nr) { for (int b = nr; b * 512 < n; b += t) for (int i = b * 512; i < std::min(n, (b + 1) * 512); i++) runter(i, [&](int j) { if (geht(k, i, j)) v[nr].push_back({ i, j }); }); };
        for (int i = 1; i < t; i++) th.emplace_back(teil, i); teil(0); for (auto& x : th) x.join(); for (auto& w : v) for (auto& [a, b] : w) { hin_[a].push_back(b); her_[b].push_back(a); }
        for (auto& a : k.aufzuege) { const int x = zelleBei({ a.a.x, a.a.y, a.a.z + 60 }, a.weitA + 40), y = zelleBei({ a.b.x, a.b.y, a.b.z + 60 }, a.weitB + 40); if (x < 0 || y < 0) continue; hin_[x].push_back(y); hin_[y].push_back(x); her_[x].push_back(y); her_[y].push_back(x); }
        start_.clear(); for (auto& p : k.starts) if (const int i = zelleBei({ p.x, p.y, p.z + 60 }, 90); i >= 0) start_.push_back(i); for (auto& p : stellen) if (const int i = zelleBei(p, 60); i >= 0 && std::abs(zellen[i].z + 60 - p.z) < 30) start_.push_back(i);
        zeichen_.assign(n, 0); auto marke = [&](const Ort3& p) { for (double tief : { 0., 60. }) umkreis({ p.x, p.y, p.z - tief }, 110, [&](int i) { zeichen_[i] = 1; }); }; for (auto& p : k.zeichen) marke(p); for (auto& a : k.aufzuege) { marke(a.a); marke(a.b); }
        entscheide();
    }
    size_t draussen() const { size_t m = 0; for (size_t i = 0; i < zellen.size(); i++) m += gross_[i] && !zellen[i].zaehlt; return m; } // so viel zaehlt nicht mehr
    // Zonen koennen umgelernt werden, dann stimmen auch die Prozente neu.
    void ordne(const Karte& k, const std::vector<Lehre>& lehren) {
        std::wstring s = k.name; for (auto& l : lehren) s += l.zone + std::to_wstring((int)l.pos.x) + std::to_wstring((int)l.pos.y) + std::to_wstring((int)l.pos.z); if (s == zonen_) return; zonen_ = s; namen_.clear(); std::map<std::wstring, int> nr;
        for (auto& c : zellen) { auto z = k.zone({ c.x, c.y, c.z + 40. }, lehren); if (z.empty()) z = k.zone({ c.x, c.y, c.z + 8. }, lehren); if (z.empty()) { c.zone = -1; continue; } auto [i, neu] = nr.insert({ z, (int)namen_.size() }); if (neu) namen_.push_back(z); c.zone = i->second; }
        zaehle();
    }
    Stand stand(const std::wstring& zone) const { auto i = stand_.find(zone); return i == stand_.end() ? Stand() : i->second; }
    const std::map<std::wstring, Stand>& alle() const { return stand_; }
    Stand ganz() const { Stand s; for (auto& [n, q] : stand_) { s.da += q.da; s.alle += q.alle; } return s; }

    // Hier steht man gerade (p = Augenhoehe). true = neue Stelle, die man speichern muss.
    // fremd: ein Kollege stand dort. Das wird hell, gilt aber nicht als eigene Stelle.
    bool steh(const Karte& k, const Ort3& p, bool sofort = false, bool fremd = false) {
        if (zellen.empty() || k.name != karte || k.raum(p) <= 0) return false; const auto s = platz(p); if (fremd ? steh_.count(s) || !fremd_.insert(s).second : !steh_.insert(s).second) return false;
        const int r = k.raum(p), n = (int)(WEIT / G) + 1, cx = zx(p.x), cy = zy(p.y); bool neu = false;
        for (int iy = std::max(0, cy - n); iy <= std::min(ny - 1, cy + n); iy++) for (int ix = std::max(0, cx - n); ix <= std::min(nx - 1, cx + n); ix++) for (int i = erste_[(size_t)iy * nx + ix]; i >= 0; i = zellen[i].nach) {
            auto& c = zellen[i]; if (c.da || std::abs(c.z + 64 - p.z) > 260) continue; const Ort3 q{ c.x, c.y, c.z + 30. }; const double d = std::hypot(q.x - p.x, q.y - p.y); if (d > WEIT) continue;
            const int rq = k.raum(q); if ((d > NEBENAN && rq != r) || !frei(k, p, q)) continue;
            c.da = true; neu = true; if (!hin_.empty()) hellUm(i, sofort); if (c.zaehlt && c.zone >= 0) stand_[namen_[c.zone]].da++; if (sofort) { c.hell = 1; male(i); } else laeuft_.push_back(i);
        }
        if (neu) fassung++; return true;
    }
    // Wie steh, aber fuellt auch die Strecke seit der letzten Meldung. So bleiben beim Rennen keine Luecken.
    std::vector<Ort3> geh(const Karte& k, const Ort3& p, Zeit t) {
        std::vector<Ort3> v; if (letzte_ && t - zeit_ < 4000) { const double d = weg(*letzte_, p); if (d > G && d < 1600 && frei(k, *letzte_, p)) for (double s = G; s < d; s += G) { const double a = s / d; Ort3 q{ letzte_->x + (p.x - letzte_->x) * a, letzte_->y + (p.y - letzte_->y) * a, letzte_->z + (p.z - letzte_->z) * a }; if (steh(k, q)) v.push_back(q); } }
        letzte_ = p; zeit_ = t; if (steh(k, p)) { v.push_back(p); if (const int i = zelleBei(p, 40); !hin_.empty() && i >= 0 && gross_[i] && !zellen[i].zaehlt && std::abs(zellen[i].z + 64 - p.z) < 12) { start_.push_back(i); entscheide(); zaehle(); } } return v; // hier steht doch jemand, also geht es
    }
    void reisseAb() { letzte_.reset(); } // tot oder weg: die naechste Stelle schliesst nicht an
    // Neues wird in einer guten halben Sekunde hell. true = noch nicht fertig.
    bool blende(double dt) {
        if (laeuft_.empty()) return false; for (int i : laeuft_) { zellen[i].hell = std::min(1.f, zellen[i].hell + (float)dt * 1.8f); male(i); } std::erase_if(laeuft_, [&](int i) { return zellen[i].hell >= 1; }); fassung++; return !laeuft_.empty();
    }

    // ---- Datei ----
    Zeit seit = 0; // aeltere Suchen und Wege zaehlen nicht mehr, sobald man die Karte wieder dunkel gemacht hat
    static std::filesystem::path datei(const std::filesystem::path& ordner, const std::wstring& karte) { std::wstring n = karte; for (auto& c : n) if (!iswalnum(c) && c != L'_' && c != L'-') c = L'_'; return ordner / L"gesehen" / (n + L".csv"); }
    std::vector<Ort3> lies(const std::filesystem::path& ordner) { return stellenAus(datei(ordner, karte), seit); }
    static std::vector<Ort3> stellenAus(const std::filesystem::path& p1, Zeit& seit) {
        std::vector<Ort3> v; std::ifstream f(p1, std::ios::binary); std::string z; while (std::getline(f, z) && v.size() < 200000) { Ort3 p; long long t; if (sscanf_s(z.c_str(), "%lf;%lf;%lf", &p.x, &p.y, &p.z) == 3) { if (std::abs(p.x) < 40000 && std::abs(p.y) < 40000 && std::abs(p.z) < 40000) v.push_back(p); } else if (sscanf_s(z.c_str(), "Neu;%lld", &t) == 1) { seit = t; v.clear(); } } return v;
    }
    bool merke(const std::filesystem::path& ordner, const std::vector<Ort3>& v) { // haengt nur an
        if (v.empty()) return true; std::string s; for (auto& p : v) { char b[90]; sprintf_s(b, "%.0f;%.0f;%.0f\r\n", p.x, p.y, p.z); s += b; } return haenge(ordner, s, false);
    }
    bool vergiss(const std::filesystem::path& ordner, Zeit jetzt) {
        if (!haenge(ordner, "Neu;" + std::to_string(jetzt) + "\r\n", true)) return false; seit = jetzt; for (auto& c : zellen) { c.da = false; c.hell = 0; } steh_.clear(); fremd_.clear(); laeuft_.clear(); letzte_.reset(); std::fill(bild.begin(), bild.end(), 0); von = 0; bis = ny; fassung++; zaehle(); return true;
    }
    size_t stellen() const { return steh_.size(); }
    // ---- fuer den Wegweiser ----
    template <class F> void umkreis(const Ort3& p, double r, F f) const { // p = Boden. Alle Zellen auf etwa dieser Hoehe
        if (zellen.empty()) return; const int n = (int)(r / G) + 1, cx = zx(p.x), cy = zy(p.y); for (int iy = std::max(0, cy - n); iy <= std::min(ny - 1, cy + n); iy++) for (int ix = std::max(0, cx - n); ix <= std::min(nx - 1, cx + n); ix++) for (int i = erste_[(size_t)iy * nx + ix]; i >= 0; i = zellen[i].nach) if (std::abs(zellen[i].z - p.z) < 72 && std::hypot(zellen[i].x - p.x, zellen[i].y - p.y) <= r) f(i);
    }
    int zelleBei(const Ort3& auge, double r) const { int b = -1; double bd = 1e9; umkreis({ auge.x, auge.y, auge.z - 60 }, r, [&](int i) { const double d = std::hypot(zellen[i].x - auge.x, zellen[i].y - auge.y) + std::abs(zellen[i].z + 60 - auge.z) * .8; if (d < bd) { bd = d; b = i; } }); return b; }
    std::vector<int> standZellen() const { std::vector<int> v; for (auto* m : { &steh_, &fremd_ }) for (long long s : *m) { auto w = [&](int sh, int g) { return (((s >> sh) & 0xFFFFF) - 4096 + .5) * g; }; v.push_back(zelleBei({ w(40, G), w(20, G), w(0, 72) }, 60)); } return v; }
    static bool frei(const Karte& k, const Ort3& a, const Ort3& b) { const double d = Karte_fern(a, b); const int n = (int)(d / 12) + 1; for (int i = 1; i <= n; i++) { const double t = (double)i / n; if (k.raum({ a.x + (b.x - a.x) * t, a.y + (b.y - a.y) * t, a.z + (b.z - a.z) * t }) < 0) return false; } return true; }
    // Wie nachbarn, aber auch alles, wo man von hier runterspringen koennte
    template <class F> void runter(int i, F f) const { auto& c = zellen[i]; static const int v[4][2]{ { 1, 0 }, { -1, 0 }, { 0, 1 }, { 0, -1 } }; for (auto& o : v) { const int x = c.ix + o[0], y = c.iy + o[1]; if (x < 0 || y < 0 || x >= nx || y >= ny) continue; for (int j = erste_[(size_t)y * nx + x]; j >= 0; j = zellen[j].nach) if (zellen[j].z - c.z <= 66 && c.z - zellen[j].z < 700) f(j); } }
    template <class F> void nachbarn(int i, F f) const { auto& c = zellen[i]; static const int v[4][2]{ { 1, 0 }, { -1, 0 }, { 0, 1 }, { 0, -1 } }; for (auto& o : v) { const int x = c.ix + o[0], y = c.iy + o[1]; if (x < 0 || y < 0 || x >= nx || y >= ny) continue; for (int j = erste_[(size_t)y * nx + x]; j >= 0; j = zellen[j].nach) if (std::abs(zellen[j].z - c.z) <= 66) f(j); } }
private:
    std::vector<int> erste_, laeuft_; std::unordered_set<long long> steh_, fremd_; std::map<std::wstring, Stand> stand_; std::vector<std::wstring> namen_; std::wstring zonen_; std::optional<Ort3> letzte_; Zeit zeit_ = 0;
    int zx(double x) const { return (int)std::floor((x - x0) / G); }
    int zy(double y) const { return (int)std::floor((y - y0) / G); }
    static long long platz(const Ort3& p) { auto q = [](double v, int g) { return (long long)std::floor(v / g) + 4096; }; return q(p.x, G) << 40 | q(p.y, G) << 20 | q(p.z, 72); }
    bool haenge(const std::filesystem::path& ordner, const std::string& s, bool neu) {
        std::error_code e; auto d = datei(ordner, karte); std::filesystem::create_directories(d.parent_path(), e); std::ofstream f(d, std::ios::binary | (neu ? std::ios::trunc : std::ios::app)); f << s; f.flush(); fehler = !f.good(); return !fehler;
    }
    std::vector<std::vector<int>> hin_, her_; std::vector<int> start_; std::vector<char> gross_, zeichen_;
    // Vom Boden i zum Boden j: hoechstens so hoch, wie man geduckt springt, und ueberall Platz zum Ducken
    bool geht(const Karte& k, int i, int j) const {
        auto &c = zellen[i], &e = zellen[j]; if (e.z - c.z > 66) return false; auto fr = [&](const Ort3& p) { return k.raum(p) >= 0 && !k.gesperrt(p); }; const float o = std::max(c.z, e.z);
        for (int s = 0; s <= 6; s++) { const double t = s / 6., x = c.x + (e.x - c.x) * t, y = c.y + (e.y - c.y) * t; if (!fr({ x, y, o + 24. }) || !fr({ x, y, o + 34. })) return false; } for (float q = e.z + 34; q < o; q += 24) if (!fr({ e.x, e.y, q })) return false; return true;
    }
    void entscheide() {
        const int n = (int)zellen.size(); auto flut = [&](const std::vector<std::vector<int>>& kante) { std::vector<char> d(n); std::vector<int> q; for (int i : start_) if (!d[i]) { d[i] = 1; q.push_back(i); } for (size_t i = 0; i < q.size(); i++) for (int j : kante[q[i]]) if (!d[j]) { d[j] = 1; q.push_back(j); } return d; };
        const auto a = flut(hin_), b = flut(her_); for (int i = 0; i < n; i++) zellen[i].zaehlt = gross_[i] && a[i] && b[i]; if (start_.empty()) { for (int i = 0; i < n; i++) zellen[i].zaehlt = gross_[i]; return; }
        std::vector<char> war(n); std::vector<int> v; for (int s = 0; s < n; s++) if (gross_[s] && !zellen[s].zaehlt && !war[s]) { v.assign(1, s); war[s] = 1; bool z = false; for (size_t i = 0; i < v.size(); i++) { z |= zeichen_[v[i]] != 0; nachbarn(v[i], [&](int j) { if (gross_[j] && !zellen[j].zaehlt && !war[j]) { war[j] = 1; v.push_back(j); } }); } if (z) for (int i : v) zellen[i].zaehlt = true; }
    }
    // Was nicht zaehlt, soll neben Gesehenem auch nicht als grauer Fleck stehen bleiben.
    void hellUm(int nr, bool sofort) {
        auto& c = zellen[nr]; for (int y = std::max(0, c.iy - 5); y <= std::min(ny - 1, c.iy + 5); y++) for (int x = std::max(0, c.ix - 5); x <= std::min(nx - 1, c.ix + 5); x++) for (int i = erste_[(size_t)y * nx + x]; i >= 0; i = zellen[i].nach) { auto& e = zellen[i]; if (e.zaehlt || e.da || e.hell > 0 || c.z - e.z > 700 || e.z - c.z > 250) continue; e.hell = sofort ? 1.f : .01f; male(i); if (!sofort) laeuft_.push_back(i); }
    }
    void zaehle() { stand_.clear(); for (auto& n : namen_) stand_[n]; for (auto& c : zellen) if (c.zaehlt && c.zone >= 0) { auto& s = stand_[namen_[c.zone]]; s.alle++; s.da += c.da; } std::erase_if(stand_, [](auto& x) { return !x.second.alle; }); }
    static double Karte_fern(const Ort3& a, const Ort3& b) { return std::hypot(std::hypot(a.x - b.x, a.y - b.y), a.z - b.z); }
    // Eine Zelle faerbt die Luft ueber sich bis knapp unter den naechsten Boden, dazu die Wandstuecke daneben.
    void male(int nr) {
        auto& c = zellen[nr]; const uint8_t w = (uint8_t)std::lround(c.hell * 255); float oben = c.z + 230; for (int j = erste_[(size_t)c.iy * nx + c.ix]; j >= 0; j = zellen[j].nach) if (zellen[j].z > c.z + 60) oben = std::min(oben, zellen[j].z - 20);
        const int a = std::clamp((int)((c.z - 40 - z0) / ZH), 0, nz - 1), b = std::clamp((int)((oben - z0) / ZH), a, nz - 1);
        for (int dy = -1; dy <= 1; dy++) for (int dx = -1; dx <= 1; dx++) {
            const int x = c.ix + dx, y = c.iy + dy; if (x < 0 || y < 0 || x >= nx || y >= ny) continue;
            if (dx || dy) { bool boden = false; for (int j = erste_[(size_t)y * nx + x]; j >= 0; j = zellen[j].nach) if (std::abs(zellen[j].z - c.z) < 100) boden = true; if (boden) continue; }
            for (int z = a; z <= b; z++) { auto& t = bild[((size_t)z * ny + y) * nx + x]; t = std::max(t, w); }
        }
        if (von >= bis) { von = std::max(0, c.iy - 1); bis = std::min(ny, c.iy + 2); } else { von = std::min(von, std::max(0, c.iy - 1)); bis = std::max(bis, std::min(ny, c.iy + 2)); }
    }
};
