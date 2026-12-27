// Eingaenge auf Karten, fuer die es keine feste Liste gibt. Am sichersten sind die Tafeln, die im Gang neben jeder Zelle stehen: sie nennen das SCP, und die Tuer daneben ist die erste, durch die man muss.
// Ohne Tafel bleibt der Tuername ("173_door_l", "medbay_eingang_1") oder ein Schild an der Wand. So eine Tuer ist oft das Tor der Zelle selbst, darum geht es von dort zurueck bis zur aeussersten Tuer vor den Hauptwegen.
#pragma once
#include "navi.h"
#include "orte.h"

namespace eingang {
struct Fund { std::wstring name; Ort3 p; bool schild = false; };
struct Tuer { Ort3 m; int a = 0; float dick = 0, breit = 0; // m = Mitte, a = Achse durch die Wand (0 = x, 1 = y)
    double vor(const Ort3& p) const { return a ? p.y - m.y : p.x - m.x; } double quer(const Ort3& p) const { return a ? p.x - m.x : p.y - m.y; }
    Ort3 davor(double s, double d) const { Ort3 r = m; (a ? r.y : r.x) += (s < 0 ? -1 : 1) * std::max(d, dick / 2. + 35); return r; } };
inline std::vector<Tuer> tueren(const Karte& k) { // zwei Fluegel sind eine Tuer
    std::vector<Tuer> r; for (size_t i = 0; i < k.tueren.size() && i < k.tuerMass.size(); i++) { auto& g = k.tuerMass[i]; Tuer t{ k.tueren[i], g[0] < g[1] ? 0 : 1, std::min(g[0], g[1]), std::max(g[0], g[1]) }; if (g[2] < 70 || t.breit < 26 || t.dick > 60) continue;
        auto q = std::find_if(r.begin(), r.end(), [&](auto& o) { return o.a == t.a && std::max(o.breit, t.breit) < 2.5f * std::min(o.breit, t.breit) && std::abs(o.m.z - t.m.z) < 20 && std::abs(o.vor(t.m)) < 14 && std::abs(o.quer(t.m)) < (o.breit + t.breit) / 2 + 12; });
        if (q == r.end()) r.push_back(t); else { const double lo = std::min(-q->breit / 2., q->quer(t.m) - t.breit / 2.), hi = std::max(q->breit / 2., q->quer(t.m) + t.breit / 2.); (q->a ? q->m.x : q->m.y) += (lo + hi) / 2; q->breit = (float)(hi - lo); (q->a ? q->m.y : q->m.x) += q->vor(t.m) / 2; } }
    return r;
}
// Die Tuer zu einer Tafel: am liebsten in derselben Wand, sonst um die Ecke. seite = wo die Tafel hinschaut, da ist der Gang.
inline const Tuer* zurTafel(const Karte::ScpSchild& s, const std::vector<Tuer>& v, double& seite) {
    const double w = s.yaw * 3.14159265358979 / 180, nx = std::sin(w), ny = -std::cos(w); const Ort3 t{ s.p.x + nx * 30, s.p.y + ny * 30, s.p.z }; const Tuer* r = nullptr; double best = 420;
    for (auto& q : v) { if (std::abs(q.m.z - s.p.z - 19) > 60) continue; const bool gleich = std::abs(q.a ? ny : nx) > .7 && std::abs(q.vor(s.p)) < 70; const double d = std::hypot(q.m.x - s.p.x, q.m.y - s.p.y) + (gleich ? 0 : 130); if (d < best) { best = d; r = &q; seite = q.vor(t); } }
    return r;
}
inline std::vector<Fund> suche(const Karte& k, const Gesehen& g, const Navi& nv, bool tafeln = true) {
    const auto tv = tueren(k); auto stelle = [&](const Tuer& t, double s, Ort3& p) { for (double d : { 45., 70. }) { p = t.davor(s, d); double b = 60; int z = -1; g.umkreis({ p.x, p.y, t.m.z - 55 }, 60, [&](int i) { const double w = std::hypot(g.zellen[i].x - p.x, g.zellen[i].y - p.y); if (nv.kanten(i) > 1 && std::abs(nv.hoehe(i) - (t.m.z - 55)) < 60 && w < b) { b = w; z = i; } }); if (z >= 0) { p.z = nv.hoehe(z); return z; } } return -1; };
    auto wand = [&](const Karte::Marke& m) { std::set<std::wstring> n; for (auto& q : k.marken) if (q.schild && q.name != m.name && weg(q.p, m.p) < 500) n.insert(q.name); return n.size() > 2; }; // viele Schilder nebeneinander sind eine Schautafel, kein Eingang
    struct M { Ort3 p; bool schild = false; std::vector<int> zellen; }; std::map<std::wstring, std::vector<M>> je; struct T { std::wstring name; const Tuer* t; Ort3 p; int z; }; std::vector<T> tafel;
    if (tafeln) for (auto& s : k.scpSchilder) { double seite = 0; if (auto* t = zurTafel(s, tv, seite)) { Ort3 p; if (const int z = stelle(*t, seite, p); z >= 0) tafel.push_back({ s.name, t, p, z }); } }
    for (auto& m : k.marken) { if (m.schild && wand(m)) continue; if (m.name.rfind(L"SCP-", 0) == 0 && std::any_of(tafel.begin(), tafel.end(), [&](auto& t) { return t.name == m.name || (!m.schild && weg(t.t->m, m.p) < 260); })) continue; // die Tafel gilt mehr als ein alter Tuername
        M q{ m.p, m.schild, {} }; for (double r : { 90., 150. }) if (q.zellen.empty()) g.umkreis({ m.p.x, m.p.y, m.p.z - 40 }, r, [&](int i) { if (nv.kanten(i) > 1 && std::abs(nv.hoehe(i) - m.p.z) < 130) q.zellen.push_back(i); }); if (!q.zellen.empty()) je[m.name].push_back(std::move(q)); }
    // Steht derselbe Name an mehreren Stellen (zweites Krankenzimmer, eine Tuer fuer D-Klassen im Verhoerraum), zaehlt die Gegend, in der er am oeftesten vorkommt.
    for (auto& [n, v] : je) { size_t b = 0; Ort3 m; for (auto& q : v) if (const size_t c = std::count_if(v.begin(), v.end(), [&](auto& o) { return weg(o.p, q.p) < 2500; }); c > b) { b = c; m = q.p; } std::erase_if(v, [&](auto& q) { return weg(q.p, m) >= 2500; }); }
    // Ein Schild an der Wand haengt im Gang neben der ersten Tuer. Seine Seite der Tuer ist die richtige.
    struct W { const Tuer* t; double seite; }; std::map<std::wstring, W> schildTuer; for (auto& [n, v] : je) { double b = 200; const bool nurSchild = std::all_of(v.begin(), v.end(), [](auto& q) { return q.schild; }); for (auto& q : v) if (q.schild && (nurSchild || std::any_of(v.begin(), v.end(), [&](auto& o) { return !o.schild && weg(o.p, q.p) < 400; }))) for (auto& t : tv) if (const double w = std::hypot(t.m.x - q.p.x, t.m.y - q.p.y); w < b && std::abs(t.m.z - q.p.z) < 70 && std::abs(t.vor(q.p)) > 3) { b = w; schildTuer[n] = { &t, t.vor(q.p) }; } }
    for (auto& [n, v] : je) if (std::any_of(v.begin(), v.end(), [](auto& q) { return !q.schild; })) std::erase_if(v, [](auto& q) { return q.schild; });
    std::vector<int> start; for (auto& s : k.starts) g.umkreis({ s.x, s.y, s.z }, 90, [&](int i) { if (std::abs(nv.hoehe(i) - s.z) < 80) start.push_back(i); });
    std::vector<Fund> r; { // Tafeln: steht ein SCP zweimal da, zaehlt der Eingang, der vom D-Trakt aus naeher ist
        std::vector<int> von = start; if (auto i = je.find(L"D-Trakt"); i != je.end()) for (auto& q : i->second) von.insert(von.end(), q.zellen.begin(), q.zellen.end()); if (von.empty()) for (auto& t : tafel) von.push_back(t.z); const auto d = von.empty() ? std::vector<float>() : nv.feld(g, von); std::map<std::wstring, const T*> best;
        for (auto& t : tafel) { auto& b = best[t.name]; if (!b || (!d.empty() && d[t.z] < d[b->z])) b = &t; } for (auto& [n, t] : best) { r.push_back({ n, t->p, true }); je[n].push_back({ t->p, true, { t->z } }); } }
    const size_t fertig = r.size(); std::set<int> anTuer; for (auto& t : k.tueren) g.umkreis({ t.x, t.y, t.z - 40 }, 60, [&](int i) { if (std::abs(nv.hoehe(i) - t.z) < 130) anTuer.insert(i); });
    // Die Hauptwege: alles, was auf dem kuerzesten Weg zwischen zwei Orten liegt. Von dort geht man in den Seitenweg zum Ort.
    std::map<std::wstring, std::vector<int>> her; std::map<std::wstring, std::vector<float>> weit1; for (auto& [n, v] : je) { std::vector<int> z; for (auto& q : v) z.insert(z.end(), q.zellen.begin(), q.zellen.end()); weit1[n] = nv.feld(g, z, &her[n]); }
    for (auto& [n, v] : je) {
        if (std::any_of(r.begin(), r.begin() + fertig, [&](auto& f) { return f.name == n; })) continue;
        const bool dt = n == L"D-Trakt", scp = n.rfind(L"SCP-", 0) == 0; auto drin = [&](const std::vector<M>& w) { return dt && weg(w[0].p, v[0].p) < 2500; }; // im D-Trakt liegen eigene Orte (Kantine, eine Zelle), der Weg dorthin ist kein Hauptweg
        std::vector<int> von = start; for (auto& [n2, v2] : je) if (n2 != n && !drin(v2)) for (auto& q : v2) von.insert(von.end(), q.zellen.begin(), q.zellen.end()); if (von.empty()) continue;
        std::vector<char> haupt(her[n].size(), 0); for (auto& [a, va] : je) if (a != n && !drin(va)) for (auto& [b, vb] : je) if (b != n && b != a && !drin(vb)) { int best = -1; for (auto& q : vb) for (int i : q.zellen) if (best < 0 || weit1[a][i] < weit1[a][best]) best = i; if (best >= 0 && weit1[a][best] < 1e17f) for (int i = best; i >= 0; i = her[a][i]) haupt[i] = 1; }
        std::vector<int> h; const auto d = nv.feld(g, von, &h); int best = -1; const M* bm = nullptr; for (auto& q : v) for (int i : q.zellen) if (d[i] < 1e17f && (best < 0 || d[i] < d[best])) { best = i; bm = &q; }
        if (best < 0) continue; const Tuer* t = nullptr; double seite = 0; auto ort = [&](int i) { return Ort3{ g.zellen[i].x, g.zellen[i].y, (double)nv.hoehe(i) + 55 }; };
        for (auto& q : tv) if (std::abs(q.m.z - bm->p.z) < 60 && std::abs(q.vor(bm->p)) < 60 && std::abs(q.quer(bm->p)) < q.breit / 2 + 20) { t = &q; seite = q.vor(ort(best)); break; }
        int e = best; const float grenze = dt ? 3500.f : scp && tafel.size() > 7 ? 0.f : scp ? 900.f : 600.f; /* Stehen ueberall Tafeln, hat eine Zelle ohne Tafel keinen Vorraum. */ for (int i = best; i >= 0 && !haupt[i] && d[best] - d[i] < grenze; i = h[i]) {
            if (anTuer.count(i)) e = i; const int j = h[i]; if (j < 0) break; const auto a = ort(i), b = ort(j); // geht dieser Schritt durch eine Tuer?
            for (auto& q : tv) { const double u = q.vor(a), w = q.vor(b); if (std::abs(q.m.z - a.z) > 80 || (u < 0) == (w < 0) || u == w) continue; const double x = q.quer(a) + (q.quer(b) - q.quer(a)) * u / (u - w); if (std::abs(x) < q.breit / 2 + 6) { t = &q; seite = w; } } }
        bool schild = false; if (auto w = schildTuer.find(n); w != schildTuer.end()) if (Ort3 p; stelle(*w->second.t, w->second.seite, p) >= 0) { t = w->second.t; seite = w->second.seite; schild = true; }
        if (t) for (auto& q : tv) if (&q != t && q.a == t->a && q.breit >= 50 && q.breit < t->breit && std::abs(q.m.z - t->m.z) < 40 && std::abs(t->vor(q.m)) < 40 && std::abs(t->quer(q.m)) < t->breit / 2) t = &q; // Tuer in einem breiten Rolltor
        Fund f{ n, { g.zellen[e].x, g.zellen[e].y, (double)nv.hoehe(e) }, bm->schild || schild }; if (Ort3 p; t && stelle(*t, seite, p) >= 0) f.p = p; r.push_back(f);
    }
    std::sort(r.begin(), r.end(), [](auto& a, auto& b) { return a.name < b.name; }); return r;
}
}
