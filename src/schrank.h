// Merkt sich, wo die durchsuchbaren Sachen stehen. Der Server stellt sie selbst auf, darum stehen sie nicht in der Karte.
// Das Spiel zeigt den Namen, sobald man hoechstens 90 Einheiten entfernt draufschaut. Aus Position und Blickrichtung
// wird je Blick ein Strahl. Gesucht ist der Platz, an dem das Modell alle Strahlen trifft und ordentlich an der Wand steht.
#pragma once
#include "karte.h"
#include <unordered_map>

struct SchrankArt { const wchar_t* wort; const char* mdl; float tief, breit, hoch, vorn; bool wand, haengt, rund, sicher; }; // tief = x, breit = y des Modells
// Reihenfolge zaehlt: das erste Wort, das im Namen vorkommt, gewinnt. sicher = auf Fotos wiedererkannt.
inline const std::vector<SchrankArt>& schrankArten() {
    static const std::vector<SchrankArt> v{
        { L"trainingsspind", "models/props_c17/lockers001a.mdl", 17, 48, 71, 0, true, false, false, true },
        { L"kleiderschrank", "models/props_lab/lockers.mdl", 22, 48, 70, 0, true, false, false, true },
        { L"bergbauwagen", "models/props_wasteland/laundry_cart002.mdl", 55, 32, 43, 0, false, false, false, true },
        { L"eurobox", "models/foundation/detail/crate_01.mdl", 28, 40, 26, 0, true, false, false, true },
        { L"sicherungskasten", "models/foundation/electronics/electrical_box.mdl", 21, 40, 50, 3.14159265f, true, true, false, true },
        { L"waschmaschine", "models/props_c17/furniturewashingmachine001a.mdl", 27, 27, 44, 0, true, false, false, true },
        { L"wascheimer", "models/props_junk/metalbucket01a.mdl", 18, 17, 16, 0, false, false, true, true },
        { L"pappkarton", "models/props/cs_office/cardboard_box01.mdl", 25, 23, 19, 0, false, false, false, true },
        { L"verbandskasten", "models/props_interiors/medicalcabinet02.mdl", 9, 27, 33, 0, true, true, false, false },
        { L"mülltonne", "models/props_junk/trashbin01a.mdl", 26, 24, 40, 0, true, false, false, false },
        { L"tonne", "models/props_c17/oildrum001.mdl", 29, 29, 45, 0, false, false, true, false },
        { L"fass", "models/props_c17/oildrum001.mdl", 29, 29, 45, 0, false, false, true, false },
        { L"container", "models/props_junk/trashdumpster01a.mdl", 52, 74, 53, 0, true, false, false, false },
        { L"müll", "models/highrise/trash_can_03.mdl", 34, 34, 48, 0, false, false, true, false },
        { L"eimer", "models/props_junk/metalbucket01a.mdl", 18, 17, 16, 0, false, false, true, false },
        { L"akten", "models/props_wasteland/controlroom_filecabinet002a.mdl", 30, 23, 70, 0, true, false, false, false },
        { L"kühlschrank", "models/props_c17/furniturefridge001a.mdl", 30, 28, 60, 0, true, false, false, false },
        { L"spind", "models/props_c17/lockers001a.mdl", 17, 48, 71, 0, true, false, false, false },
        { L"schrank", "models/props_wasteland/controlroom_storagecloset001a.mdl", 34, 50, 87, 0, true, false, false, false },
        { L"wagen", "models/props_wasteland/laundry_cart002.mdl", 55, 32, 43, 0, false, false, false, false },
        { L"karton", "models/props/cs_office/cardboard_box01.mdl", 25, 23, 19, 0, false, false, false, false },
        { L"kasten", "models/foundation/electronics/electrical_box.mdl", 21, 40, 50, 3.14159265f, true, true, false, false },
        { L"box", "models/foundation/detail/crate_01.mdl", 28, 40, 26, 0, true, false, false, false },
        { L"kiste", "models/foundation/detail/crate_01.mdl", 28, 40, 26, 0, true, false, false, false },
        { L"", "models/props_c17/furnituredrawer001a.mdl", 28, 46, 40, 0, true, false, false, false } }; // nimmt das Beute-System selbst, wenn nichts eingestellt ist
    return v;
}
inline const SchrankArt& schrankArtNeu(const std::wstring& ort) {
    auto n = norm(ort); auto& v = schrankArten(); for (auto& a : v) if (*a.wort && a.sicher && gleicherName(ort, a.wort)) return a;
    for (auto& a : v) if (n.find(norm(a.wort)) != n.npos) return a; return v.back();
}
inline const SchrankArt& schrankArt(const std::wstring& ort) { // haengt nur vom Namen ab, darum je Name nur einmal suchen
    thread_local std::unordered_map<std::wstring, const SchrankArt*> da; if (auto i = da.find(ort); i != da.end()) return *i->second;
    if (da.size() > 2000) da.clear(); auto& a = schrankArtNeu(ort); da.emplace(ort, &a); return a;
}
inline std::vector<std::string> schrankModelle() { std::vector<std::string> r; for (auto& a : schrankArten()) if (std::find(r.begin(), r.end(), a.mdl) == r.end()) r.push_back(a.mdl); return r; }

struct Schrank { int id = 0; std::wstring karte, ort; Ort3 p; float gier = 0; std::vector<Strahl> blicke; int leer = 0; }; // p = Mitte am Boden, gier = wohin die Vorderseite zeigt

class Schraenke {
public:
    std::vector<Schrank> liste; int fassung = 0; bool neu = false; // fassung zaehlt jede Aenderung

    static bool trifft(const Ort3& p, float gier, const SchrankArt& a, const Strahl& s, double bis, double luft, double* quer = nullptr) { double d[3]; richtung(s, d); return trifftR(p, std::cos(gier), std::sin(gier), a, s.auge, d, bis, luft, quer); }
    static bool trifftR(const Ort3& p, double c, double n, const SchrankArt& a, const Ort3& auge, const double* d, double bis, double luft, double* quer) {
        double o[3]{ auge.x - p.x, auge.y - p.y, auge.z - p.z - a.hoch / 2. };
        double ol[3]{ c * o[0] + n * o[1], -n * o[0] + c * o[1], o[2] }, dl[3]{ c * d[0] + n * d[1], -n * d[0] + c * d[1], d[2] }, h[3]{ a.tief / 2. + luft, a.breit / 2. + luft, a.hoch / 2. + luft }, t0 = 0, t1 = bis;
        for (int i = 0; i < 3; i++) { if (std::abs(dl[i]) < 1e-9) { if (std::abs(ol[i]) > h[i]) return false; continue; } double x = (-h[i] - ol[i]) / dl[i], y = (h[i] - ol[i]) / dl[i]; if (x > y) std::swap(x, y); t0 = std::max(t0, x); t1 = std::min(t1, y); if (t0 > t1) return false; }
        if (quer) *quer = std::min(1., std::max(std::abs(ol[1] + dl[1] * t0) / h[1], std::abs(ol[0] + dl[0] * t0) / h[0] * .3)); return true;
    }
    // Wie weit reicht der Blick? Die angeschaute Stelle liegt hoechstens 90 von den Fuessen weg und nicht hinter einer Wand.
    static double reichweite(const Karte& k, const Strahl& s) {
        double d[3]; richtung(s, d); float b = k.bodenUnter(s.auge); double fz = s.auge.z - b > 20 && s.auge.z - b < 72 ? b : s.auge.z - 64, bis = 0;
        for (double t = 4; t < 130; t += 3) { Ort3 q{ s.auge.x + d[0] * t, s.auge.y + d[1] * t, s.auge.z + d[2] * t }; if (k.raum(q) <= 0) break; if (std::hypot(std::hypot(q.x - s.auge.x, q.y - s.auge.y), q.z - fz) <= 93) bis = t; }
        return bis > 0 ? bis + 5 : 0;
    }
    Schrank* imBlick(const std::wstring& karte, const std::wstring& ort, const Strahl& s, double bis, double luft = 5) {
        Schrank* best = nullptr; double bq = 9; for (auto& q : liste) if (q.karte == karte && (ort.empty() || q.ort == ort) && weg(q.p, s.auge) < 220) { double w = 0; if (trifft(q.p, q.gier, schrankArt(q.ort), s, bis, luft, &w) && w < bq) { bq = w; best = &q; } } return best;
    }
    // Ein Blick mit sichtbarem Namen. Rueckgabe: der Schrank, den man gerade anschaut.
    int merke(const Karte& k, std::wstring ort, const Strahl& s) {
        for (auto& q : liste) if (gleicherName(q.ort, ort)) { ort = q.ort; break; }
        const double bis = reichweite(k, s); if (bis < 8) return 0;
        if (auto* q = imBlick(k.name, ort, s, bis)) { q->leer = 0; if (!frisch(*q, s)) return q->id; q->blicke.push_back(s); duenne(*q); const int id = q->id; ordne(k, ort, s.auge); if (auto* r = imBlick(k.name, ort, s, bis, 8)) return r->id; return finde(id) ? id : 0; }
        Schrank n; n.id = naechste(); n.karte = k.name; n.ort = ort; n.blicke = { s }; n.p = { s.auge.x, s.auge.y, s.auge.z - 64 }; liste.push_back(n); ordne(k, ort, s.auge);
        auto* r = imBlick(k.name, ort, s, bis, 8); return r ? r->id : 0;
    }
    // Draufgeschaut, aber kein Name da: nach mehreren solchen Blicken steht dort nichts mehr.
    bool nichts(const Karte& k, const Strahl& s) {
        const double bis = reichweite(k, s); for (size_t i = 0; i < liste.size(); i++) { auto& q = liste[i]; if (q.karte != k.name || weg(q.p, s.auge) > 160) continue; double w = 0; if (!trifft(q.p, q.gier, schrankArt(q.ort), s, bis - 14, -6, &w) || w > .6) continue; if (++q.leer < 8) return false; liste.erase(liste.begin() + i); geaendert(); return true; } return false;
    }
    Schrank* finde(int id) { for (auto& q : liste) if (q.id == id) return &q; return nullptr; }
    // Zu welchem Schrank gehoert eine Suche? Alte Suchen haben keine Blickrichtung, da zaehlt nur ein eindeutiger Nachbar.
    const Schrank* zu(const Suche& s, const std::wstring& karte) const {
        if (!s.pos || (!s.karte.empty() && s.karte != karte)) return nullptr; const Schrank* best = nullptr; double b1 = 1e9, b2 = 1e9;
        for (auto& q : liste) { if (weg(q.p, *s.pos) > 230 || q.karte != karte || !gleicherName(q.ort, s.ort)) continue; /* das Billigste zuerst */ auto& a = schrankArt(q.ort); double d;
            if (s.blick) { d = 1e9; for (double l : { 0., 4., 10., 20. }) { double w; if (trifft(q.p, q.gier, a, *s.blick, 130, l, &w)) { d = l * 3 + w * 5; break; } } if (d > 1e8) continue; }
            else { double c = std::cos(q.gier), n = std::sin(q.gier), x = s.pos->x - q.p.x, y = s.pos->y - q.p.y; d = std::hypot(std::max(0., std::abs(c * x + n * y) - a.tief / 2), std::max(0., std::abs(-n * x + c * y) - a.breit / 2)); if (d > 92 || std::abs(s.pos->z - 50 - q.p.z) > 70) continue; }
            if (d < b1) { b2 = b1; b1 = d; best = &q; } else b2 = std::min(b2, d); }
        return s.blick || b2 - b1 > 40 ? best : nullptr;
    }

    void lade(const std::filesystem::path& p) {
        liste.clear(); std::ifstream f(p, std::ios::binary); std::string z; while (std::getline(f, z)) { auto w = trim(weit(z)); std::vector<std::wstring> t; std::wstringstream ss(w); for (std::wstring x; std::getline(ss, x, L';');) t.push_back(x); if (t.size() < 6 || t[0].empty() || !iswdigit(t[0][0])) continue;
            Schrank q; q.id = _wtoi(t[0].c_str()); q.karte = t[1]; q.ort = t[2]; if (swscanf_s(t[3].c_str(), L"%lf %lf %lf", &q.p.x, &q.p.y, &q.p.z) != 3 || !aufKarte(q.p)) continue; q.gier = (float)_wtof(t[4].c_str()) * 3.14159265f / 180;
            std::wstringstream b(t[5]); for (std::wstring x; std::getline(b, x, L'|');) if (auto s = strahlAus(x)) q.blicke.push_back(*s); if (q.id > 0 && !q.ort.empty()) liste.push_back(q); }
        fassung++; neu = false;
    }
    bool speichere(const std::filesystem::path& p) {
        std::error_code e; std::filesystem::create_directories(p.parent_path(), e); auto t = p; t += L".neu"; { std::ofstream f(t, std::ios::binary | std::ios::trunc); f << "\xEF\xBB\xBFKennung;Karte;Ort;Stelle;Drehung;Blicke\r\n";
            for (auto& q : liste) { auto o = q.ort; for (auto& c : o) if (c == L';' || c < 32) c = L','; char b[120]; sprintf_s(b, "%.1f %.1f %.1f;%.0f;", q.p.x, q.p.y, q.p.z, q.gier * 180 / 3.14159265); f << q.id << ';' << utf8(q.karte) << ';' << utf8(o) << ';' << b; bool x = false; for (auto& s : q.blicke) { f << (x ? "|" : "") << utf8(strahlText(s)); x = true; } f << "\r\n"; } f.flush(); if (!f) return false; }
        if (!MoveFileExW(t.c_str(), p.c_str(), MOVEFILE_REPLACE_EXISTING | MOVEFILE_WRITE_THROUGH)) return false; neu = false; return true;
    }

private:
    static void richtung(const Strahl& s, double* d) { const double g = 3.14159265358979 / 180; d[0] = std::cos(s.nick * g) * std::cos(s.gier * g); d[1] = std::cos(s.nick * g) * std::sin(s.gier * g); d[2] = -std::sin(s.nick * g); }
    void geaendert() { fassung++; neu = true; }
    int naechste() const { int n = 1; for (auto& q : liste) n = std::max(n, q.id + 1); return n; }
    static double anders(const Strahl& a, const Strahl& b) { double g = std::abs(std::remainder(a.gier - b.gier, 360.)), n = std::abs(a.nick - b.nick); return weg(a.auge, b.auge) / 14 + std::hypot(g * std::cos(a.nick * .01745), n) / 6; }
    static bool frisch(const Schrank& q, const Strahl& s) { for (auto& b : q.blicke) if (anders(b, s) < 1) return false; return true; }
    static void duenne(Schrank& q) { while (q.blicke.size() > 36) { size_t w = 0; double bd = 1e9; for (size_t i = 0; i < q.blicke.size(); i++) { double d = 1e9; for (size_t j = 0; j < q.blicke.size(); j++) if (i != j) d = std::min(d, anders(q.blicke[i], q.blicke[j])); if (d < bd) { bd = d; w = i; } } q.blicke.erase(q.blicke.begin() + w); } }

    struct Lage3 { Ort3 p; float gier = 0; double wert = -1e9; std::vector<char> drin; };
    // Bester Platz fuer ein Modell, das moeglichst viele dieser Blicke trifft.
    static Lage3 passe(const Karte& k, const SchrankArt& a, const std::vector<Strahl>& v, const std::vector<double>& bis, int anker, const std::vector<Schrank>& belegt, const Ort3* start = nullptr) {
        Ort3 m{}; if (start) m = *start; else { double d[3], t = bis[anker] * .85; richtung(v[anker], d); m.x = v[anker].auge.x + d[0] * t; m.y = v[anker].auge.y + d[1] * t; }
        double zm = 0; for (auto& s : v) zm += s.auge.z / v.size();
        // Alles, was sich nicht aendert, nur einmal rechnen: Richtungen und die Boeden in der Naehe.
        struct D3 { double d[3], lang; }; std::vector<D3> ri(v.size()); for (size_t i = 0; i < v.size(); i++) { richtung(v[i], ri[i].d); ri[i].lang = std::max(.2, std::hypot(ri[i].d[0], ri[i].d[1])); }
        std::vector<const Karte::Boden*> bo; for (auto& b : k.boden) if (b.x0 < m.x + 90 && b.x1 > m.x - 90 && b.y0 < m.y + 90 && b.y1 > m.y - 90 && b.z < zm - 15 && b.z > zm - 300) bo.push_back(&b);
        Lage3 best; std::vector<char> drin(v.size()); double zx = 1e18, zy = 0, zz = 0; bool zl = false; auto pruefe = [&](double x, double y, float g) {
            Lage3 l; l.gier = g; if (x != zx || y != zy) { zx = x; zy = y; zl = k.raum({ x, y, zm - 24 }) > 0; zz = -1e9; if (zl) for (auto* b : bo) if (b->z > zz && Karte::drin(*b, (float)x, (float)y)) zz = b->z; if (zz < -1e8) zz = zm - 64; } if (!zl) return; l.p = { x, y, zz }; const double c = std::cos(g), n = std::sin(g);
            if (a.haengt) { double s = 0; for (size_t i = 0; i < v.size(); i++) s += v[i].auge.z + ri[i].d[2] * std::min(bis[i], std::hypot(x - v[i].auge.x, y - v[i].auge.y) / ri[i].lang); l.p.z = std::max(l.p.z, s / v.size() - a.hoch / 2.); }
            else { double hoch = 0; for (size_t i = 0; i < v.size(); i++) hoch += (v[i].auge.z + ri[i].d[2] * std::hypot(x - v[i].auge.x, y - v[i].auge.y) / ri[i].lang) / v.size(); if (hoch > l.p.z + a.hoch + 12 && hoch < l.p.z + 90) l.p.z = hoch - a.hoch / 2.; } // steht auf etwas drauf
            double w = 0, quer = 0; for (size_t i = 0; i < v.size(); i++) { double q = 0; if (trifftR(l.p, c, n, a, v[i].auge, ri[i].d, bis[i], 2, &q)) { drin[i] = 1; w += 1; quer += q; } else { drin[i] = 0; w -= 1; } }
            if ((anker >= 0 && !drin[anker]) || w + .6 < best.wert) return; w -= .8 * quer / v.size();
            const double h = l.p.z + std::min(30.f, a.hoch / 2); auto frei = [&](double u, double q) { return k.raum({ x + c * u - n * q, y + n * u + c * q, h }) > 0; };
            for (auto [u, q] : { std::pair{ a.tief / 2. - 3, a.breit / 2. - 4 }, { a.tief / 2. - 3, -a.breit / 2. + 4 }, { -a.tief / 2. + 3, a.breit / 2. - 4 }, { -a.tief / 2. + 3, -a.breit / 2. + 4 } }) if (!frei(u, q)) w -= .8;
            for (auto& o : belegt) { double c2 = std::cos(o.gier), n2 = std::sin(o.gier); for (double u : { -.5, 0., .5 }) for (double q : { -.5, -.25, 0., .25, .5 }) { double ox = x + c * u * a.tief - n * q * a.breit - o.p.x, oy = y + n * u * a.tief + c * q * a.breit - o.p.y; if (std::abs(c2 * ox + n2 * oy) < a.tief / 2 - 3 && std::abs(-n2 * ox + c2 * oy) < a.breit / 2 - 3) w -= .25; } }
            for (auto& s : v) { double ex = s.auge.x - x, ey = s.auge.y - y, u = c * ex + n * ey, q = -n * ex + c * ey; if (std::abs(u) < a.tief / 2 + 8 && std::abs(q) < a.breit / 2 + 8) w -= 1. / v.size(); if (!a.rund && a.wand && u < 0) w -= .5 / v.size(); }
            if (w > best.wert) { double spalt = 0; if (a.wand) { while (spalt < 40 && frei(-a.tief / 2 - spalt - 1, 0)) spalt += 2; w -= 1.2 * std::min(1., spalt / 24); // Rueckwand eben? Beide Ecken muessen gleich nah an der Wand sein.
                    for (double q : { a.breit * .42, -a.breit * .42 }) { double e = 0; while (e < 40 && frei(-a.tief / 2 - e - 1, q)) e += 2; w -= .5 * std::min(1., std::abs(e - spalt) / 10); } } if (w > best.wert) { l.wert = w; l.drin = drin; best = l; } } };
        std::vector<float> gs; for (int i = 0; i < (a.rund ? 1 : 8); i++) gs.push_back(i * .78539816f);
        const double gr = start ? 36 : 66; for (double dy = -gr; dy <= gr; dy += 6) for (double dx = -gr; dx <= gr; dx += 6) for (float g : gs) pruefe(m.x + dx, m.y + dy, g);
        if (best.wert > -1e8) for (double s : { 3., 1. }) { auto b = best; for (int i = -2; i <= 2; i++) for (int j = -2; j <= 2; j++) pruefe(b.p.x + i * s, b.p.y + j * s, b.gier); }
        return best;
    }
    // Teilt alle Blicke auf gleichnamige Schraenke in der Naehe neu auf: so wenige Schraenke wie moeglich, die alles erklaeren.
    void ordne(const Karte& k, const std::wstring& ort, const Ort3& bei) {
        std::vector<Schrank> alt; for (size_t i = 0; i < liste.size();) if (liste[i].karte == k.name && liste[i].ort == ort && weg(liste[i].p, bei) < 260) { alt.push_back(liste[i]); liste.erase(liste.begin() + i); } else i++;
        std::vector<Strahl> v; std::vector<double> bis; for (auto& q : alt) for (auto& s : q.blicke) { v.push_back(s); if (s.bis < 0) v.back().bis = reichweite(k, s); bis.push_back(v.back().bis); }
        auto& a = schrankArt(ort); std::vector<Schrank> r;
        while (!v.empty() && r.size() < 12) {
            // Von aussen nach innen: der Schrank muss den Blick treffen, der am weitesten vom Rest weg ist. So zerfaellt eine Reihe Spinde richtig.
            std::vector<Ort3> e(v.size()); Ort3 m{}; for (size_t i = 0; i < v.size(); i++) { double d[3], t = bis[i] * .85; richtung(v[i], d); e[i] = { v[i].auge.x + d[0] * t, v[i].auge.y + d[1] * t, 0 }; m.x += e[i].x / v.size(); m.y += e[i].y / v.size(); }
            size_t an = 0; for (size_t i = 0; i < v.size(); i++) if (weg(e[i], m) > weg(e[an], m)) an = i; size_t anN = 0;
            std::vector<Strahl> n; std::vector<double> nb; std::vector<size_t> nr; for (size_t i = 0; i < v.size(); i++) if (weg(v[i].auge, v[an].auge) < 230) { if (i == an) anN = n.size(); n.push_back(v[i]); nb.push_back(bis[i]); nr.push_back(i); }
            auto l = passe(k, a, n, nb, (int)anN, r); size_t z = std::count(l.drin.begin(), l.drin.end(), 1);
            if (l.wert < -1e8 || !z) { v.erase(v.begin() + an); bis.erase(bis.begin() + an); continue; }
            Schrank q; q.karte = k.name; q.ort = ort; q.p = l.p; q.gier = l.gier; for (size_t i = nr.size(); i-- > 0;) if (l.drin[i]) { q.blicke.insert(q.blicke.begin(), v[nr[i]]); v.erase(v.begin() + nr[i]); bis.erase(bis.begin() + nr[i]); } r.push_back(q);
        }
        // Stehen mehrere nebeneinander, ruecken sie sich gegenseitig zurecht: jeder Blick geht an den Schrank, den er am mittigsten trifft.
        for (int runde = 0; runde < 4 && r.size() > 1; runde++) {
            std::vector<std::vector<Strahl>> t(r.size()); for (auto& q : r) for (auto& s : q.blicke) { int w = -1; double bq = 1e9; for (size_t i = 0; i < r.size(); i++) { double x; if (trifft(r[i].p, r[i].gier, a, s, s.bis, 2, &x) && x < bq) { bq = x; w = (int)i; } } t[w < 0 ? size_t(&q - &r[0]) : w].push_back(s); }
            for (size_t i = 0; i < r.size(); i++) if (!t[i].empty()) { std::vector<double> nb; for (auto& s : t[i]) nb.push_back(s.bis); auto rest = r; rest.erase(rest.begin() + i); auto l = passe(k, a, t[i], nb, -1, rest, &r[i].p); if (l.wert > -1e8 && std::count(l.drin.begin(), l.drin.end(), 1) == (int)t[i].size()) { r[i].p = l.p; r[i].gier = l.gier; } }
            for (size_t i = r.size(); i-- > 0;) { r[i].blicke = t[i]; if (t[i].empty()) r.erase(r.begin() + i); }
        }
        // Ueberfluessig ist ein Schrank, dessen Blicke alle auch ein anderer erklaert.
        for (size_t i = r.size(); i-- > 0 && r.size() > 1;) { bool weg1 = true; for (auto& s : r[i].blicke) { bool da = false; for (size_t j = 0; j < r.size(); j++) da |= j != i && trifft(r[j].p, r[j].gier, a, s, s.bis, 6); weg1 &= da; } if (!weg1) continue;
            for (auto& s : r[i].blicke) for (size_t j = 0; j < r.size(); j++) if (j != i && trifft(r[j].p, r[j].gier, a, s, s.bis, 6)) { r[j].blicke.push_back(s); break; } r.erase(r.begin() + i); }
        // Kennungen behalten: jeder neue Platz bekommt die Nummer des naechsten alten.
        for (auto& q : r) { int w = -1; double bd = 90; for (size_t i = 0; i < alt.size(); i++) if (alt[i].id) { double d = weg(alt[i].p, q.p); if (d < bd) { bd = d; w = (int)i; } } if (w >= 0) { q.id = alt[w].id; alt[w].id = 0; } }
        for (auto& q : r) { if (!q.id) { int n = naechste(); for (auto& x : r) n = std::max(n, x.id + 1); q.id = n; } }
        liste.insert(liste.end(), r.begin(), r.end()); geaendert();
    }
};
