// Wegweiser: sucht auf dem begehbaren Boden der Karte den Weg zu dem Schrank, der sich gerade am meisten lohnt.
#pragma once
#include "gesehen.h"
#include "schrank.h"
#include <thread>
#include <unordered_map>

struct NaviZiel { int id = 0; std::wstring ort, zone; Ort3 p; double chance = 0; int suchen = 0; bool eigen = false; int treffer = -1; }; // eigen = ein Ort, den man selbst gemerkt hat. treffer = wie oft dort das Wunsch-Item lag, -1 = kein Wunsch
struct NaviFern { int id = 0; double kosten = 0, lang = 0; }; // fuer Listen: was der Weg beim Suchen kostet (Umwege, Fahrten) und wie lang er zu Fuss ist
struct NaviWeg { NaviZiel ziel; double laenge = 0; std::vector<Ort3> p; std::vector<size_t> lift; double sek = 0; // lift = Stellen in p, an denen man aus einem Fahrstuhl kommt. sek = Fahrzeit
    double meter() const { return laenge * .01905; } int dauer() const { return (int)std::lround(laenge / 220 + sek); } size_t bisLift() const { return lift.empty() ? p.size() : lift[0]; } bool faehrt(size_t i) const { return std::find(lift.begin(), lift.end(), i) != lift.end(); } }; // p = Punkte auf Augenhoehe, vom Spieler zum Schrank
class Navi {
public:
    std::wstring karte;
    bool leer() const { return kante_.empty(); }
    // Rechnet einmal je Karte, verteilt auf bis zu vier Kerne.
    void baue(const Karte& k, const Gesehen& g) {
        const int n = (int)g.zellen.size(), t = (int)std::clamp(std::thread::hardware_concurrency() / 2, 1u, 4u); karte = k.name; kante_.assign(n, {}); war_.clear(); sprung_.clear(); stufen_ = 0; wieViele_ = (size_t)-1; hoehen(k, g);
        struct Paar { int a, b; float mal; }; std::vector<std::vector<Paar>> v(t); std::vector<std::thread> th; auto teil = [&](int nr) { for (int b1 = nr; b1 * 512 < n; b1 += t) for (int i = b1 * 512; i < std::min(n, (b1 + 1) * 512); i++) g.nachbarn(i, [&](int j) {
                if (j < i) return; auto &a = g.zellen[i], &b = g.zellen[j]; const float h = std::abs(z_[i] - z_[j]); if (h > 40 && !stufe(k, a, b, z_[i], z_[j])) return; if (!frei(k, auf(g, i, 40), auf(g, j, 40)) || !frei(k, auf(g, i, 64), auf(g, j, 64))) return;
                v[nr].push_back({ i, j, h < 10 && !frei(k, auf(g, i, 22), auf(g, j, 22)) ? 4.f : 1.f }); }); }; // etwas Kniehohes im Weg: man kann springen, aber lieber aussen herum
        for (int i = 1; i < t; i++) th.emplace_back(teil, i); teil(0); for (auto& x : th) x.join(); for (auto& w : v) for (auto& p : w) { kante_[p.a].push_back({ p.b, -1, p.mal }); kante_[p.b].push_back({ p.a, -1, p.mal }); }
        lifte_ = 0; for (auto& l : k.aufzuege) { const int a = halt(k, g, l.a, l.weitA), b = halt(k, g, l.b, l.weitB); if (a < 0 || b < 0 || a == b) continue; const int nr = (int)sprung_.size(); sprung_.push_back({ a, b, float((l.sek + 8) * 220), { auf(g, a, 64), auf(g, b, 64) }, l.sek + 8 }); kante_[a].push_back({ b, nr, 1 }); kante_[b].push_back({ a, nr, 1 }); lifte_++; } // 8 Sekunden: Knopf druecken und warten
    }
    int lifte() const { return lifte_; }
    size_t kanten(int i) const { return kante_[i].size(); } float hoehe(int i) const { return z_[i]; }
    // Wie weit jede Zelle von der naechsten dieser Stellen weg ist
    std::vector<float> feld(const Gesehen& g, const std::vector<int>& von, std::vector<int>* her = nullptr) const {
        if (her) her->assign(kante_.size(), -1);
        std::vector<float> d(kante_.size(), 1e18f); using P = std::pair<float, int>; std::priority_queue<P, std::vector<P>, std::greater<P>> q; for (int i : von) if (d[i] > 0) { d[i] = 0; q.push({ 0.f, i }); }
        while (!q.empty()) { auto [w, i] = q.top(); q.pop(); if (w > d[i]) continue; for (auto& e : kante_[i]) { const float n = w + (e.sprung >= 0 ? sprung_[e.sprung].lang : (float)std::hypot(g.zellen[i].x - g.zellen[e.nach].x, g.zellen[i].y - g.zellen[e.nach].y) * e.mal); if (n < d[e.nach]) { d[e.nach] = n; if (her) (*her)[e.nach] = i; q.push({ n, e.nach }); } } } return d;
    }
    // Treppen aus eingesetzten Formen (je drei Punkte). Sie werden fein abgetastet, dann verbindet jede Treppe die Boeden, an die sie stoesst. Vorher muss baue() gelaufen sein.
    int treppen(const Karte& k, const Gesehen& g, const std::vector<std::array<std::array<float, 3>, 3>>& tri) {
        constexpr float R = 8; struct Knoten { int x, y; float z; int nach, frei = 0; bool gut = true; }; std::vector<Knoten> v; std::unordered_map<long long, int> netz; auto platz = [](int x, int y) { return ((long long)x << 32) ^ (unsigned)y; }; auto bei = [&](int x, int y) { auto i = netz.find(platz(x, y)); return i == netz.end() ? -1 : i->second; };
        for (auto& t : tri) { const float ax = min3(t[0][0], t[1][0], t[2][0]), bx = max3(t[0][0], t[1][0], t[2][0]), ay = min3(t[0][1], t[1][1], t[2][1]), by = max3(t[0][1], t[1][1], t[2][1]); const float n = (t[1][1] - t[2][1]) * (t[0][0] - t[2][0]) + (t[2][0] - t[1][0]) * (t[0][1] - t[2][1]); if (std::abs(n) < 1e-3f || bx - ax > 4000 || by - ay > 4000) continue;
            for (int y = (int)std::floor(ay / R); y <= (int)std::floor(by / R); y++) for (int x = (int)std::floor(ax / R); x <= (int)std::floor(bx / R); x++) { const float px = (x + .5f) * R, py = (y + .5f) * R, u = ((t[1][1] - t[2][1]) * (px - t[2][0]) + (t[2][0] - t[1][0]) * (py - t[2][1])) / n, w = ((t[2][1] - t[0][1]) * (px - t[2][0]) + (t[0][0] - t[2][0]) * (py - t[2][1])) / n; if (u < -.001f || w < -.001f || u + w > 1.001f) continue;
                const float z = t[0][2] * u + t[1][2] * w + t[2][2] * (1 - u - w); bool da = false; for (int i = bei(x, y); i >= 0 && !da; i = v[i].nach) if (std::abs(v[i].z - z) < 12) { v[i].z = std::max(v[i].z, z); da = true; } if (!da) { v.push_back({ x, y, z, bei(x, y) }); netz[platz(x, y)] = (int)v.size() - 1; } } }
        const int n = (int)v.size(); auto ort = [&](int i, double h) { return Ort3{ (v[i].x + .5) * R, (v[i].y + .5) * R, v[i].z + h }; }; for (auto& a : v) for (int i = bei(a.x, a.y); i >= 0; i = v[i].nach) if (v[i].z > a.z + 4 && v[i].z < a.z + 66) a.gut = false; // kein Platz zum Stehen
        for (int i = 0; i < n; i++) if (v[i].gut && k.raum(ort(i, 40)) < 0) v[i].gut = false; auto rundum = [&](int i, auto f) { for (int dy = -1; dy <= 1; dy++) for (int dx = -1; dx <= 1; dx++) if (dx || dy) for (int j = bei(v[i].x + dx, v[i].y + dy); j >= 0; j = v[j].nach) if (v[j].gut && std::abs(v[j].z - v[i].z) <= 19) f(j, dx && dy ? 1.41f : 1.f); }; for (int i = 0; i < n; i++) if (v[i].gut) rundum(i, [&](int, float) { v[i].frei++; });
        std::vector<int> teil(n, -1); int neu = 0; for (int s = 0; s < n; s++) if (v[s].gut && teil[s] < 0) {
            std::vector<int> in{ s }; teil[s] = s; for (size_t q = 0; q < in.size(); q++) rundum(in[q], [&](int j, float) { if (teil[j] < 0) { teil[j] = s; in.push_back(j); } }); if (in.size() < 24) continue;
            struct Tor { int knoten, zelle; double d; }; std::vector<Tor> alle, tore; for (int i : in) if (v[i].frei >= 5) { const auto p = ort(i, 0); g.umkreis(p, 72, [&](int c) { if (kante_[c].empty() || std::abs(z_[c] - v[i].z) > 20 || !frei(k, ort(i, 40), auf(g, c, 40))) return; alle.push_back({ i, c, std::hypot(g.zellen[c].x - p.x, g.zellen[c].y - p.y) + std::abs(z_[c] - v[i].z) }); }); }
            std::sort(alle.begin(), alle.end(), [](auto& a, auto& b) { return a.d < b.d; }); for (auto& t : alle) { bool nah = false; for (auto& o : tore) nah |= std::abs(z_[o.zelle] - z_[t.zelle]) < 30 && std::hypot(g.zellen[o.zelle].x - g.zellen[t.zelle].x, g.zellen[o.zelle].y - g.zellen[t.zelle].y) < 150; if (!nah && tore.size() < 12) tore.push_back(t); }
            for (size_t a = 0; a + 1 < tore.size(); a++) { std::unordered_map<int, std::pair<float, int>> d; using P = std::pair<float, int>; std::priority_queue<P, std::vector<P>, std::greater<P>> q; d[tore[a].knoten] = { 0.f, -1 }; q.push({ 0.f, tore[a].knoten });
                while (!q.empty()) { auto [w, i] = q.top(); q.pop(); if (w > d[i].first) continue; rundum(i, [&](int j, float s1) { const float m = w + s1 * R * (v[j].frei >= 8 ? 1.f : v[j].frei >= 5 ? 2.f : 6.f); auto it = d.find(j); if (it != d.end() && it->second.first <= m) return; d[j] = { m, i }; q.push({ m, j }); }); }
                for (size_t b = a + 1; b < tore.size(); b++) { if (!d.count(tore[b].knoten)) continue; std::vector<Ort3> w; for (int i = tore[b].knoten; i >= 0; i = d[i].second) w.push_back(ort(i, 64)); std::reverse(w.begin(), w.end()); w.insert(w.begin(), auf(g, tore[a].zelle, 64)); w.push_back(auf(g, tore[b].zelle, 64)); w = duenn(w); float lang = 0; for (size_t i = 1; i < w.size(); i++) lang += (float)strecke(w[i - 1], w[i]);
                    if (nahe(g, tore[a].zelle, tore[b].zelle, lang * 1.3f + 100)) continue; dazu(tore[a].zelle, tore[b].zelle, lang, w, true); neu++; } } }
        stufen_ += neu; return neu;
    }
    // Wo man schon stand, ist der Weg sicher offen. Anderswo kann eine Tuer zu sein, darum zaehlt er dort mehr.
    void begangen(const Gesehen& g) { if (g.stellen() == wieViele_ && war_.size() == kante_.size()) return; auto w = g.standZellen(); wieViele_ = g.stellen(); war_.assign(kante_.size(), 0); for (int i : w) if (i >= 0 && i < (int)war_.size()) war_[i] = 1; }
    // Lernt aus echten Schritten, was die Karte nicht verraet: Aufzuege, Leitern, Stellen zum Runterspringen. Vorher muss baue() gelaufen sein.
    // t = Zeit in ms oder 0, wenn sie nicht bekannt ist. Rueckgabe: neue Verbindungen.
    struct Schritt { Ort3 p; Zeit t = 0; };
    int gelaufen(const Karte& k, const Gesehen& g, const std::vector<Schritt>& s) {
        if (kante_.size() != g.zellen.size()) return 0; const size_t vorher = sprung_.size(); int letzte = -1; float lang = 0; std::vector<Ort3> via; bool runter = false; auto ab = [&] { letzte = -1; lang = 0; via.clear(); runter = false; };
        for (size_t i = 0; i < s.size(); i++) {
            auto& q = s[i]; if (i) { auto& p = s[i - 1]; const double d = strecke(p.p, q.p), dt = p.t && q.t ? (q.t - p.t) / 1000. : 0; if (dt < 0 || dt > 6 || d > (dt ? std::min(500., 120 + dt * 700) : 130) || !frei(k, p.p, q.p)) ab(); else { lang += (float)d; const double h = p.p.z - q.p.z; if (h > 40 && (!dt || h > dt * 260)) runter = true; } } // schneller als ein Mensch oder durch die Wand: Teleport oder verlesen
            const int c = festeZelle(g, q.p); if (letzte >= 0) via.push_back(q.p); if (c < 0) { if (lang > 3000) ab(); continue; }
            if (letzte >= 0 && c != letzte && !nahe(g, letzte, c, lang * 1.6f + 150)) dazu(letzte, c, lang, via, !runter && z_[letzte] - z_[c] < 60 + lang * .8f && nahe(g, c, letzte, lang * 1.6f + 150) == false);
            letzte = c; lang = 0; via.assign(1, q.p); runter = false;
        }
        return (int)(sprung_.size() - vorher);
    }
    size_t gelernt() const { return sprung_.size() - lifte_ - stufen_; }
    static double wert(const NaviZiel& z, double laenge) { return z.chance / (laenge / 220 + 14); } // Funde je Sekunde: hinlaufen und durchsuchen
    std::optional<NaviWeg> suche(const Karte& k, const Gesehen& g, const Ort3& ich, const std::vector<NaviZiel>& ziele, int bisher = 0, std::vector<NaviFern>* alle = nullptr) const { // alle: nur messen, wie weit jedes Ziel weg ist, kein Weg
        if (ziele.empty() || kante_.size() != g.zellen.size()) return {}; const bool wo = war_.size() == kante_.size();
        std::vector<float> d(kante_.size(), 1e18f); std::vector<int> von(kante_.size(), -1), per(kante_.size(), -1); using P = std::pair<float, int>; std::priority_queue<P, std::vector<P>, std::greater<P>> q;
        const Ort3 boden{ ich.x, ich.y, ich.z - 60 }; auto an = [&](bool blind) { g.umkreis(boden, 110, [&](int i) { auto& c = g.zellen[i]; if (!blind && !frei(k, { ich.x, ich.y, ich.z - 8 }, auf(g, i, 50))) return; const float w = (float)std::hypot(c.x - ich.x, c.y - ich.y) + std::abs(z_[i] - (float)boden.z) * 2; if (w < d[i]) { d[i] = w; q.push({ w, i }); } }); }; an(false);
        std::map<int, std::vector<Ort3>> anfang; for (size_t nr = 0; nr < sprung_.size(); nr++) { auto& s = sprung_[nr]; if (s.sek > 0 || s.via.size() < 2) continue; double bd = 110; size_t bi = 0; Ort3 bp{}; // man steht gerade mitten auf einer Treppe
            for (size_t i = 0; i + 1 < s.via.size(); i++) { auto &a = s.via[i], &b = s.via[i + 1]; const double x = b.x - a.x, y = b.y - a.y, h = b.z - a.z, l2 = x * x + y * y + h * h, t = l2 > 0 ? std::clamp(((ich.x - a.x) * x + (ich.y - a.y) * y + (ich.z - a.z) * h) / l2, 0., 1.) : 0; const Ort3 p{ a.x + x * t, a.y + y * t, a.z + h * t }; if (const double w = strecke(p, ich); w < bd && std::abs(p.z - ich.z) < 45 && frei(k, ich, p)) { bd = w; bi = i; bp = p; } } if (bd >= 110) continue;
            auto los = [&](int zelle, std::vector<Ort3> w) { float l = (float)bd; for (size_t i = 1; i < w.size(); i++) l += (float)strecke(w[i - 1], w[i]); if (l < d[zelle]) { d[zelle] = l; anfang[zelle] = std::move(w); q.push({ l, zelle }); } }; std::vector<Ort3> vor{ bp }, zur{ bp }; vor.insert(vor.end(), s.via.begin() + bi + 1, s.via.end()); for (size_t i = bi + 1; i-- > 0;) zur.push_back(s.via[i]);
            los(s.b, vor); if (std::any_of(kante_[s.b].begin(), kante_[s.b].end(), [&](auto& e) { return e.sprung == (int)nr; })) los(s.a, zur); }
        if (q.empty()) an(true); if (q.empty()) return {};
        while (!q.empty()) { auto [w, i] = q.top(); q.pop(); if (w > d[i]) continue; const float eng = kante_[i].size() < 4 ? 1.2f : 1.f; for (auto& e : kante_[i]) { auto &a = g.zellen[i], &b = g.zellen[e.nach]; const float n = w + (e.sprung >= 0 ? sprung_[e.sprung].lang : (float)std::hypot(std::hypot(a.x - b.x, a.y - b.y), z_[i] - z_[e.nach]) * e.mal * eng * (wo && war_[e.nach] ? 1.f : 2.f)); if (n < d[e.nach]) { d[e.nach] = n; von[e.nach] = i; per[e.nach] = e.sprung; q.push({ n, e.nach }); } } }
        const NaviZiel* best = nullptr; int bz = -1; double bw = 0;
        for (auto& z : ziele) { int c = -1; float cd = 1e17f; for (double um : { 100., 260. }) { if (c >= 0 || (um > 100 && !z.eigen)) break; g.umkreis(z.p, um, [&](int i) { const float x = d[i] + (float)std::hypot(g.zellen[i].x - z.p.x, g.zellen[i].y - z.p.y) * 2; if (d[i] < 1e17f && x < cd && sicht(k, g, i, z.p)) { cd = x; c = i; } }); } if (c < 0) continue; if (alle) { alle->push_back({ z.id, d[c], fern(g, c, d, von, per, z.p) }); continue; } const double w = wert(z, d[c]) * (z.id == bisher ? 1.25 : 1); if (w > bw) { bw = w; best = &z; bz = c; } } // das alte Ziel bleibt, solange kein anderes deutlich besser ist
        if (!best) return {};
        // Der Weg zerfaellt an den gelernten Verbindungen in Stuecke. Dort wird nichts abgekuerzt.
        NaviWeg w; w.ziel = *best; std::vector<std::vector<Ort3>> st(1); std::vector<std::vector<Ort3>> via; std::vector<std::pair<Ort3, Ort3>> fahrt; int start = bz; for (int i = bz; i >= 0; i = von[i]) { start = i; st.back().push_back(auf(g, i, 64)); if (per[i] >= 0) { auto v = sprung_[per[i]].via; if (sprung_[per[i]].a == i) std::reverse(v.begin(), v.end()); if (sprung_[per[i]].sek > 0) { w.sek += sprung_[per[i]].sek; fahrt.push_back({ v[0], v[1] }); } via.push_back(v); st.push_back({}); } }
        if (auto i = anfang.find(start); i != anfang.end()) { st.push_back({}); via.push_back(i->second); } st.back().push_back(ich); for (size_t i = st.size(); i-- > 0;) { std::reverse(st[i].begin(), st[i].end()); for (auto& o : glatt(k, g, st[i])) w.p.push_back(o); if (i) for (auto& o : via[i - 1]) w.p.push_back(o); }
        saeubere(k, w.p); const Ort3 e = auf(g, bz, 64); const Ort3 z{ best->p.x, best->p.y, e.z }; if (w.p.size() > 2 && geht(k, g, w.p[w.p.size() - 2], z, 40)) w.p.pop_back(); w.p.push_back(z); auto eins = [](const Ort3& a, const Ort3& b) { return a.x == b.x && a.y == b.y && a.z == b.z; }; for (size_t i = 1; i < w.p.size(); i++) if (std::any_of(fahrt.begin(), fahrt.end(), [&](auto& f) { return eins(f.first, w.p[i - 1]) && eins(f.second, w.p[i]); })) w.lift.push_back(i); else w.laenge += strecke(w.p[i - 1], w.p[i]); return w;
    }
private:
    // Laenge zu Fuss, ohne die Fahrten. Je sechs Zellen am Stueck, sonst zaehlen die kleinen Zacken von Zelle zu Zelle mit.
    double fern(const Gesehen& g, int c, const std::vector<float>& d, const std::vector<int>& von, const std::vector<int>& per, const Ort3& p) const {
        auto s = [&](int a, int b) { return std::hypot(std::hypot(g.zellen[a].x - g.zellen[b].x, g.zellen[a].y - g.zellen[b].y), z_[a] - z_[b]); }; double l = std::hypot(g.zellen[c].x - p.x, g.zellen[c].y - p.y); int anker = c, n = 0, i = c; for (; von[i] >= 0; i = von[i]) { if (per[i] >= 0) { l += s(anker, i) + (sprung_[per[i]].sek > 0 ? 0 : sprung_[per[i]].lang); anker = von[i]; n = 0; } else if (++n == 6 || von[von[i]] < 0) { l += s(anker, von[i]); anker = von[i]; n = 0; } } return l + d[i];
    }
    struct Kante { int nach, sprung; float mal; }; struct Sprung { int a, b; float lang; std::vector<Ort3> via; double sek = 0; };
    std::vector<std::vector<Kante>> kante_; std::vector<Sprung> sprung_; std::vector<char> war_; std::vector<float> z_; size_t wieViele_ = (size_t)-1; int lifte_ = 0, stufen_ = 0;
    Ort3 auf(const Gesehen& g, int i, double h) const { return { g.zellen[i].x, g.zellen[i].y, z_[i] + h }; }
    // Eine Bodenzelle kennt nur die mittlere Hoehe ihrer Platte. Auf Rampen zaehlt die echte.
    void hoehen(const Karte& k, const Gesehen& g) {
        z_.resize(g.zellen.size()); for (size_t i = 0; i < z_.size(); i++) z_[i] = g.zellen[i].z;
        for (auto& f : k.flaechen) if (f.n[2] >= .7f && f.n[2] < .999f) { double r = 0; for (auto& e : f.e) r = std::max(r, std::hypot(e[0] - f.m.x, e[1] - f.m.y)); g.umkreis({ f.m.x, f.m.y, f.m.z }, r + 1, [&](int i) {
            auto& c = g.zellen[i]; if (std::abs(c.z - f.m.z) > 1) return; bool in = false; for (size_t a = 0, b = f.e.size() - 1; a < f.e.size(); b = a++) if ((f.e[a][1] > c.y) != (f.e[b][1] > c.y) && c.x < (f.e[b][0] - f.e[a][0]) * (c.y - f.e[a][1]) / (f.e[b][1] - f.e[a][1]) + f.e[a][0]) in = !in;
            if (in) z_[i] = (float)(f.m.z - ((c.x - f.m.x) * f.n[0] + (c.y - f.m.y) * f.n[1]) / f.n[2]); }); }
    }
    static double strecke(const Ort3& a, const Ort3& b) { return std::hypot(std::hypot(a.x - b.x, a.y - b.y), a.z - b.z); }
    static bool frei(const Karte& k, const Ort3& a, const Ort3& b) { if (!k.strecke(a, b)) return false; const int n = (int)(strecke(a, b) / 7) + 1; for (int i = 0; i <= n; i++) { const double t = (double)i / n; const Ort3 p{ a.x + (b.x - a.x) * t, a.y + (b.y - a.y) * t, a.z + (b.z - a.z) * t }; if (k.gesperrt(p, 4)) return false; } return true; } // auch Glas, Gitter und unsichtbare Sperren
    bool nahe(const Gesehen& g, int a, int b, float weit) const { // kommt man auch ohne neue Verbindung auf kurzem Weg hin?
        std::unordered_map<int, float> d{ { a, 0.f } }; using P = std::pair<float, int>; std::priority_queue<P, std::vector<P>, std::greater<P>> q; q.push({ 0.f, a });
        while (!q.empty()) { auto [w, i] = q.top(); q.pop(); if (i == b) return true; if (w > d[i]) continue; for (auto& e : kante_[i]) { const float n = w + (e.sprung >= 0 ? sprung_[e.sprung].lang : (float)std::hypot(g.zellen[i].x - g.zellen[e.nach].x, g.zellen[i].y - g.zellen[e.nach].y)); if (n > weit) continue; auto [t, neu] = d.insert({ e.nach, n }); if (!neu && t->second <= n) continue; t->second = n; q.push({ n, e.nach }); } } return false;
    }
    void dazu(int a, int b, float lang, const std::vector<Ort3>& via, bool beide) { const int nr = (int)sprung_.size(); sprung_.push_back({ a, b, std::max(lang, 32.f), via }); kante_[a].push_back({ b, nr, 1 }); if (beide) kante_[b].push_back({ a, nr, 1 }); }
    static std::vector<Ort3> duenn(const std::vector<Ort3>& p) { // Punkte weglassen, die fast auf der Geraden liegen
        if (p.size() < 3) return p; std::vector<char> da(p.size(), 0); da[0] = da.back() = 1; std::vector<std::pair<size_t, size_t>> st{ { 0, p.size() - 1 } }; while (!st.empty()) { auto [a, b] = st.back(); st.pop_back(); double m = 0; size_t mi = 0; const double x = p[b].x - p[a].x, y = p[b].y - p[a].y, z = p[b].z - p[a].z, l2 = x * x + y * y + z * z;
            for (size_t i = a + 1; i < b; i++) { const double t = l2 > 0 ? std::clamp(((p[i].x - p[a].x) * x + (p[i].y - p[a].y) * y + (p[i].z - p[a].z) * z) / l2, 0., 1.) : 0, w = strecke(p[i], { p[a].x + x * t, p[a].y + y * t, p[a].z + z * t }); if (w > m) { m = w; mi = i; } } if (m > 10) { da[mi] = 1; st.push_back({ a, mi }); st.push_back({ mi, b }); } }
        std::vector<Ort3> r; for (size_t i = 0; i < p.size(); i++) if (da[i]) r.push_back(p[i]); return r;
    }
    int halt(const Karte& k, const Gesehen& g, const Ort3& p, double r) const { // naechster Boden an der Haltestelle, ohne Wand dazwischen
        int b = -1; double bd = 1e9; g.umkreis(p, r, [&](int i) { if (std::abs(z_[i] - p.z) > 36 || kante_[i].empty() || !frei(k, { p.x, p.y, p.z + 50 }, auf(g, i, 50))) return; const double d = std::hypot(g.zellen[i].x - p.x, g.zellen[i].y - p.y); if (d < bd) { bd = d; b = i; } }); return b;
    }
    int festeZelle(const Gesehen& g, const Ort3& p) const { int r = -1; double bd = 46; g.umkreis({ p.x, p.y, p.z - 60 }, 46, [&](int i) { const double h = p.z - z_[i]; if (h < 20 || h > 74) return; const double d = std::hypot(g.zellen[i].x - p.x, g.zellen[i].y - p.y); if (d < bd) { bd = d; r = i; } }); return r; } // steht wirklich auf dem Boden, nicht in der Luft
    static bool stufe(const Karte& k, const Gesehen::Zelle& a, const Gesehen::Zelle& b, float az, float bz) { // hoeher als eine Stufe geht nur, wenn dazwischen Boden auf halber Hoehe liegt (Treppe)
        const float mx = (a.x + b.x) / 2, my = (a.y + b.y) / 2, u = std::min(az, bz), o = std::max(az, bz); for (auto& f : k.boden) if (f.z > u + 8 && f.z < o - 8 && mx > f.x0 - 24 && mx < f.x1 + 24 && my > f.y0 - 24 && my < f.y1 + 24) return true; return false;
    }
    bool sicht(const Karte& k, const Gesehen& g, int i, const Ort3& p) const { // vom Boden davor bis kurz vor den Schrank keine Wand
        auto& c = g.zellen[i]; const double x = p.x - c.x, y = p.y - c.y, l = std::hypot(x, y); if (l < 40) return true; const double t = (l - 34) / l; return frei(k, auf(g, i, 50), { c.x + x * t, c.y + y * t, z_[i] + 50. });
    }
    static void saeubere(const Karte& k, std::vector<Ort3>& p) { // kleine Zacken an den Nahtstellen
        for (size_t i = 1; i + 1 < p.size();) if (strecke(p[i - 1], p[i]) < 60 && std::abs(p[i - 1].z - p[i + 1].z) < 20 && std::abs(p[i].z - p[i + 1].z) < 20 && frei(k, p[i - 1], p[i + 1]) && frei(k, { p[i - 1].x, p[i - 1].y, p[i - 1].z - 24 }, { p[i + 1].x, p[i + 1].y, p[i + 1].z - 24 })) p.erase(p.begin() + i); else i++;
    }
    // Geradeaus von a nach b (Augenhoehe): ueberall Boden, keine Wand, und links und rechts Platz fuer die Schultern. vorEnde = so weit vor b aufhoeren
    bool geht(const Karte& k, const Gesehen& g, const Ort3& a, const Ort3& b, double vorEnde = 0) const {
        const double x = b.x - a.x, y = b.y - a.y, l = std::hypot(x, y); if (l > 900 || l < 1) return false; const double t1 = std::max(0., (l - vorEnde) / l); auto o = [&](double t, double q, double h) { return Ort3{ a.x + x * t - y / l * q, a.y + y * t + x / l * q, a.z + (b.z - a.z) * t + h }; };
        for (double q : { 0., -15., 15. }) if (!frei(k, o(0, q, -24), o(t1, q, -24))) return false; if (!frei(k, a, o(t1, 0, 0)) || !frei(k, o(0, 0, -40), o(t1, 0, -40))) return false;
        for (double s = 32; s < l * t1; s += 32) { const auto p = o(s / l, 0, 0); bool ok = false; g.umkreis({ p.x, p.y, p.z - 64 }, 46, [&](int i) { ok |= std::abs(z_[i] + 64 - p.z) < 26; }); if (!ok) return false; } return true;
    }
    std::vector<Ort3> glatt(const Karte& k, const Gesehen& g, const std::vector<Ort3>& r) const { // Ecken abschneiden, solange das geht
        std::vector<Ort3> v{ r[0] }; for (size_t i = 0; i + 1 < r.size();) { size_t j = i + 1; for (size_t n = std::min(r.size() - 1, i + 16); n > j; n--) if (geht(k, g, r[i], r[n])) { j = n; break; } v.push_back(r[j]); i = j; } return v;
    }
};

// Wann ein Schrank wieder geht. Der Server sagt es beim Hinschauen: "Kann erst wieder in 04:58 min. durchsucht werden".
inline int deuteSperre(const std::vector<std::wstring>& zeilen) { // Sekunden, 0 = steht nicht da
    for (auto& z : zeilen) if (enthaelt(norm(z), L"kann erst wieder", 3)) for (size_t i = 1; i + 2 < z.size(); i++) if ((z[i] == L':' || z[i] == L'.') && iswdigit(z[i - 1]) && iswdigit(z[i + 1]) && iswdigit(z[i + 2])) { int m = z[i - 1] - L'0'; if (i > 1 && iswdigit(z[i - 2])) m += (z[i - 2] - L'0') * 10; const int s = (z[i + 1] - L'0') * 10 + z[i + 2] - L'0'; if (s < 60 && m < 60) return m * 60 + s; } return 0;
}
class Sperren {
public:
    std::map<int, Zeit> bis; Zeit dauer = 5 * 60000; // dauer = laengste gesehene Sperre, gilt nach jeder eigenen Suche
    std::map<std::wstring, Zeit> art; // jede Art hat ihre eigene Zeit, gelernt beim Hinschauen (Pappkarton 6 Minuten, Aktenschrank 3)
    bool zu(int id, Zeit t) const { auto i = bis.find(id); return i != bis.end() && i->second > t; }
    void gelesen(int id, int sek, Zeit t, const std::wstring& ort = {}) { bis[id] = t + sek * 1000LL; if (!ort.empty() && sek <= 1800) { auto& a = art[norm(ort)]; a = std::max(a, sek * 1000LL); } if (sek * 1000LL > dauer && sek <= 1800) dauer = sek * 1000LL; }
    void gesucht(int id, Zeit t, const std::wstring& ort = {}) { auto a = art.find(norm(ort)); bis[id] = t + (!ort.empty() && a != art.end() ? a->second : dauer); }
    void lade(const std::filesystem::path& o, Zeit t) { std::ifstream f(o / L"sperren.csv", std::ios::binary); std::string z; while (std::getline(f, z)) { int i; long long b; if (z.starts_with("Art;")) { const auto e = z.rfind(';'); if (e > 4) { b = atoll(z.c_str() + e + 1); if (b >= 10000 && b <= 1800000) art[weit(z.substr(4, e - 4))] = b; } } else if (sscanf_s(z.c_str(), "Dauer;%lld", &b) == 1) { if (b >= 60000 && b <= 1800000) dauer = b; } else if (sscanf_s(z.c_str(), "%d;%lld", &i, &b) == 2 && b > t && b < t + 3600000) bis[i] = b; } }
    void merke(const std::filesystem::path& o, Zeit t) { std::erase_if(bis, [&](auto& x) { return x.second <= t; }); std::ofstream f(o / L"sperren.csv", std::ios::binary | std::ios::trunc); f << "Dauer;" << dauer << "\r\n"; for (auto& [n, b] : art) f << "Art;" << utf8(n) << ';' << b << "\r\n"; for (auto& [i, b] : bis) f << i << ';' << b << "\r\n"; }
};
