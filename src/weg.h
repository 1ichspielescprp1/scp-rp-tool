// Aufzeichnung: wo man langgelaufen ist und wo man bewusstlos wurde oder starb. Eine Datei je Aufzeichnung in "wege".
#pragma once
#include "kern.h"
#include <filesystem>
#include <fstream>

enum class Leben { Wach, Schlaf, Bewusstlos, Sterbend, Tot };
// Die Texte stehen auf schwarzem Grund ueber der Bildmitte.
inline std::optional<Leben> deuteLeben(const std::vector<std::wstring>& zeilen) {
    std::wstring t; for (auto& z : zeilen) t += norm(z) + L" ";
    if (enthaelt(t, L"du bist gestorben", 2)) return Leben::Tot;
    if (enthaelt(t, L"du liegst im sterben", 3) || enthaelt(t, L"du stirbst in", 2)) return Leben::Sterbend;
    if (enthaelt(t, L"du bist bewusstlos", 2) || enthaelt(t, L"du wurdest überrannt", 3)) return Leben::Bewusstlos;
    if (enthaelt(t, L"du schläfst", 1)) return Leben::Schlaf;
    return {};
}
inline const wchar_t* lebenText(Leben l) { static const wchar_t* n[] = { L"Wach", L"Geschlafen", L"Bewusstlos", L"Im Sterben", L"Gestorben" }; return n[(int)l]; }

// Links unten steht "Beruf: ...". Rueckgabe: was hinter dem Doppelpunkt steht, leer = nicht gelesen.
inline std::wstring deuteBeruf(const std::vector<std::wstring>& zeilen) {
    for (auto& z : zeilen) { // davor kann das Symbol als Zeichen gelesen worden sein, statt des Doppelpunkts auch mal ein Punkt
        for (size_t i = 0; i + 5 <= z.size() && i < 8; i++) if (abstand(norm(z.substr(i, 5)), L"beruf") <= 1 && (towlower(z[i]) == L'b' || z[i] == L'8')) {
            size_t j = i + 5; bool punkt = false; while (j < z.size() && (z[j] == L' ' || z[j] == L':' || z[j] == L'.' || z[j] == L';')) punkt |= z[j++] != L' '; if (!punkt) continue;
            auto n = trim(z.substr(j)); if (n.size() >= 3 && n.size() <= 60) return n;
        }
    }
    return L"";
}
// Alles mit "D-Klasse" im Namen: Senior, Light, Tueftler, Heavy, Schlaeger ... Andere Klassen (E-Klasse) nicht.
inline bool istDKlasse(const std::wstring& beruf) {
    std::wstring t; for (wchar_t c : beruf) if (iswalnum(c)) { c = (wchar_t)towlower(c); t += c == L'1' || c == L'i' || c == L'|' ? L'l' : c == L'0' ? L'o' : c == L'5' ? L's' : c; }
    for (size_t i = 1; i + 5 <= t.size(); i++) if (t.compare(i, 5, L"klass") == 0 && (t[i - 1] == L'd' || t[i - 1] == L'o')) return true;
    return false;
}

// Der Kasten "NLR-Timer:" mit der Restzeit darunter, oder "Deine NLR ist abgelaufen!"
inline bool nlrTitel(const std::wstring& z) { const auto n = norm(z); return n.size() <= 24 && enthaelt(n, L"nlr timer", 2); }
inline bool nlrKasten(const std::vector<std::wstring>& zeilen) { for (auto& z : zeilen) if (nlrTitel(z) || enthaelt(norm(z), L"nlr ist abgelaufen", 3)) return true; return false; }
// Rueckgabe: Sekunden, 0 = abgelaufen, leer = steht nicht da oder nicht lesbar.
inline std::optional<int> deuteNlr(const std::vector<std::wstring>& zeilen) {
    bool titel = false; for (auto& z : zeilen) {
        if (enthaelt(norm(z), L"nlr ist abgelaufen", 3)) return 0; const bool t1 = nlrTitel(z); titel |= t1; if (!titel) continue;
        for (size_t i = 1; i + 2 < z.size(); i++) if ((z[i] == L':' || z[i] == L'.') && iswdigit(z[i - 1]) && iswdigit(z[i + 1]) && iswdigit(z[i + 2]) && (i + 3 >= z.size() || !iswdigit(z[i + 3])) && (i < 3 || !iswdigit(z[i - 3]))) {
            int m = z[i - 1] - L'0'; if (i > 1 && iswdigit(z[i - 2])) m += (z[i - 2] - L'0') * 10; const int s = (z[i + 1] - L'0') * 10 + z[i + 2] - L'0'; if (s < 60 && m < 61) return m * 60 + s;
        }
        // Verlesene Zeichen (O4:4S, 04 45, 04;45): nur wenn die ganze Zeile eine Uhrzeit ist. In der Titelzeile zaehlt, was hinter dem Doppelpunkt steht.
        std::wstring q; for (wchar_t c : t1 ? z.substr(std::min(z.size(), z.find(L':'))) : z) if (iswalnum(c) || c == L'|' || c == L'!') q += wcschr(L"OoQD", c) ? L'0' : wcschr(L"lIi|!", c) ? L'1' : wcschr(L"Ss", c) ? L'5' : c == L'B' ? L'8' : wcschr(L"Zz", c) ? L'2' : c;
        if (q.size() == 4 && std::all_of(q.begin(), q.end(), [](wchar_t c) { return c >= L'0' && c <= L'9'; })) { const int m = (q[0] - L'0') * 10 + q[1] - L'0', s = (q[2] - L'0') * 10 + q[3] - L'0'; if (s < 60 && m < 61) return m * 60 + s; }
    }
    return {};
}

struct WegPunkt { Zeit t = 0; Ort3 p; Leben l = Leben::Wach; };
struct Weg {
    Zeit start = 0, ende = 0; std::wstring karte; std::vector<WegPunkt> p;
    static double fern(const Ort3& a, const Ort3& b) { return std::hypot(std::hypot(a.x - b.x, a.y - b.y), a.z - b.z); }
    // Nach dem Tod oder einem Teleport geht die Linie nicht weiter.
    bool bruch(size_t i) const { if (!i) return true; auto& a = p[i - 1]; auto& b = p[i]; double d = fern(a.p, b.p); return d > 1200 || (b.t - a.t > 15000 && d > 300) || (a.l == Leben::Tot && b.l != Leben::Tot); }
    double meter() const { double s = 0; for (size_t i = 1; i < p.size(); i++) if (!bruch(i)) s += fern(p[i - 1].p, p[i].p); return s * .01905; }
    struct Ereignis { size_t i; Leben l; Zeit dauer; };
    std::vector<Ereignis> ereignisse() const { // Schlafen zaehlt nicht. Bewusstlos und danach im Sterben ist ein einziges Ereignis, der Tod ein eigenes.
        std::vector<Ereignis> v; bool offen = false;
        for (size_t i = 0; i < p.size(); i++) {
            const Leben l = p[i].l, vor = i ? p[i - 1].l : Leben::Wach; const bool liegt = l == Leben::Bewusstlos || l == Leben::Sterbend;
            if (offen && !liegt) { v.back().dauer = p[i].t - p[v.back().i].t; offen = false; }
            if (liegt && !offen) { v.push_back({ i, l, 0 }); offen = true; } else if (liegt && l == Leben::Sterbend) v.back().l = l;
            if (l == Leben::Tot && vor != Leben::Tot) v.push_back({ i, l, 0 });
        }
        if (offen) v.back().dauer = std::max(ende, p.back().t) - p[v.back().i].t; return v;
    }
    // true = neuer Punkt, den man speichern muss
    bool dazu(Zeit t, const Ort3& o, Leben l) {
        ende = t; if (!p.empty()) { auto& a = p.back(); if (a.l == l && (l == Leben::Tot || fern(a.p, o) < 15)) return false; }
        p.push_back({ t, o, l }); return true;
    }
    static std::filesystem::path datei(const std::filesystem::path& ordner, Zeit start) { return ordner / L"wege" / (std::to_wstring(start) + L".csv"); }
    static std::string zeile(const WegPunkt& q) { char b[120]; sprintf_s(b, "%lld;%.0f;%.0f;%.0f;%d\r\n", q.t, q.p.x, q.p.y, q.p.z, (int)q.l); return b; }
    // Haengt nur an. Bei einem Absturz fehlt hoechstens der letzte Punkt.
    bool haengeAn(const std::filesystem::path& ordner, const std::string& s) const {
        std::error_code e; auto d = datei(ordner, start); std::filesystem::create_directories(d.parent_path(), e); const bool neu = !std::filesystem::exists(d, e);
        std::ofstream f(d, std::ios::binary | std::ios::app); if (neu) f << "Weg;" << utf8(karte) << "\r\n"; f << s; f.flush(); return f.good();
    }
    static std::optional<Weg> lies(const std::filesystem::path& d) {
        auto n = d.stem().wstring(); if (n.size() != 13 || n.find_first_not_of(L"0123456789") != n.npos) return {}; Weg w; w.start = std::stoll(n);
        std::ifstream f(d, std::ios::binary); std::string z; if (!std::getline(f, z) || z.rfind("Weg;", 0)) return {}; w.karte = trim(weit(z.substr(4)));
        while (std::getline(f, z)) { WegPunkt q; int l = 0; if (sscanf_s(z.c_str(), "%lld;%lf;%lf;%lf;%d", &q.t, &q.p.x, &q.p.y, &q.p.z, &l) == 5 && l >= 0 && l <= 4 && aufKarte(q.p)) { q.l = (Leben)l; w.p.push_back(q); } else if (sscanf_s(z.c_str(), "Ende;%lld", &q.t) == 1) w.ende = q.t; }
        if (w.p.empty()) return {}; w.ende = std::max(w.ende, w.p.back().t); return w;
    }
    static std::vector<Weg> alle(const std::filesystem::path& ordner) { std::vector<Weg> v; std::error_code e; for (std::filesystem::directory_iterator i(ordner / L"wege", e), z; !e && i != z; i.increment(e)) if (i->path().extension() == L".csv") if (auto w = lies(i->path())) v.push_back(std::move(*w)); std::sort(v.begin(), v.end(), [](auto& a, auto& b) { return a.start < b.start; }); return v; }
};
