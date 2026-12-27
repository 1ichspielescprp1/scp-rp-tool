// Autokorrektur beim Tippen: vergleicht mit bekannten Namen und Woertern. Lieber nichts tun als etwas Falsches.
#pragma once
#include "kern.h"
namespace korrektur {
inline std::wstring falte(const std::wstring& s) { std::wstring r; for (wchar_t c : s) { c = (wchar_t)(uintptr_t)CharLowerW((LPWSTR)(uintptr_t)c); if (c == L'ä') r += L"ae"; else if (c == L'ö') r += L"oe"; else if (c == L'ü') r += L"ue"; else if (c == L'ß') r += L"ss"; else r += c; } return r; }
inline int tippfehler(const std::wstring& a, const std::wstring& b) { // Buchstabe falsch, zu viel, vergessen oder zwei vertauscht: je ein Fehler
    const size_t n = a.size(), m = b.size(); std::vector<std::vector<int>> d(n + 1, std::vector<int>(m + 1)); for (size_t i = 0; i <= n; i++) d[i][0] = (int)i; for (size_t j = 0; j <= m; j++) d[0][j] = (int)j;
    for (size_t i = 1; i <= n; i++) for (size_t j = 1; j <= m; j++) { d[i][j] = min3(d[i - 1][j] + 1, d[i][j - 1] + 1, d[i - 1][j - 1] + (a[i - 1] != b[j - 1])); if (i > 1 && j > 1 && a[i - 1] == b[j - 2] && a[i - 2] == b[j - 1]) d[i][j] = std::min(d[i][j], d[i - 2][j - 2] + 1); } return d[n][m];
}
inline std::wstring zahlen(const std::wstring& s) { std::wstring r; for (wchar_t c : s) if (iswdigit(c)) r += c; return r; }
inline std::vector<std::wstring> teile(const std::wstring& s) { std::vector<std::wstring> v(1); for (wchar_t c : s) if (c == L' ') { if (!v.back().empty()) v.emplace_back(); } else v.back() += c; if (v.back().empty()) v.pop_back(); return v; }
inline std::wstring kurze(const std::wstring& s) { std::wstring r; for (auto& t : teile(s)) if (t.size() <= 3) r += t + L' '; return r; } // "Checkpoint A" und "Checkpoint B" sind zwei Orte
inline std::wstring glatt(const std::wstring& s) { std::wstring r; for (wchar_t c : falte(s)) if (c == L' ') { if (!r.empty() && r.back() != L' ') r += c; } else if (iswalnum(c) || c == L'%') r += c; while (!r.empty() && r.back() == L' ') r.pop_back(); return r; } // "Keycard - Level 2" und "keycard level 2" sind dasselbe
inline std::wstring eng(const std::wstring& g) { std::wstring r; for (wchar_t c : g) if (c != L' ') r += c; return r; }
inline std::wstring sortiert(const std::wstring& g) { auto v = teile(g); std::sort(v.begin(), v.end()); std::wstring r; for (auto& t : v) r += t + L' '; return r; }
// Der eine passende Eintrag. Leer = nichts passt sicher genug.
inline std::wstring passt(const std::wstring& s, const std::vector<std::wstring>& liste) {
    if (falte(s).empty()) return {}; for (auto& l : liste) if (l == s) return l; const auto f0 = falte(s); for (auto& l : liste) if (falte(l) == f0) return l;
    const auto f = glatt(s); if (f.empty()) return {}; std::vector<std::wstring> g1; g1.reserve(liste.size()); for (auto& l : liste) g1.push_back(glatt(l));
    if (const auto q = eng(f); q.size() > 3) for (size_t i = 0; i < liste.size(); i++) if (eng(g1[i]) == q) return liste[i]; // hk416, d trakt
    if (f.find(L' ') != f.npos) { const auto q = sortiert(f); for (size_t i = 0; i < liste.size(); i++) if (sortiert(g1[i]) == q) return liste[i]; } // Ruestung 25%
    const int max = f.size() >= 14 ? 3 : f.size() >= 9 ? 2 : f.size() >= 5 ? 1 : 0; if (!max) return {}; const std::wstring* best = nullptr; std::wstring bf; int bd = max + 1; bool zwei = false;
    for (size_t i = 0; i < liste.size(); i++) { const auto& l = liste[i]; const auto& g = g1[i]; if (g.size() < 5 || std::abs((int)g.size() - (int)f.size()) > max || zahlen(g) != zahlen(f) || kurze(g) != kurze(f)) continue;
        if (f[0] != g[0] && !(f[0] == g[1] && f[1] == g[0]) && !(f.size() >= 7 && g.compare(1, g.npos, f) == 0)) continue; // der erste Buchstabe stimmt fast immer, vertauscht oder vergessen geht
        if (f.rfind(g, 0) == 0 && !(f.size() == g.size() + 1 && f.back() == g.back())) continue; // "Zellen" ist kein Tippfehler von "Zelle"
        const int d = tippfehler(f, g); if (d < bd) { bd = d; best = &l; bf = g; zwei = false; } else if (d == bd && d <= max && g != bf) zwei = true; }
    return best && !zwei ? *best : std::wstring();
}
// Alle Items, die es auf dem Server gibt. Was der Nutzer schon hatte, steht vorne und behaelt seine Schreibweise.
inline std::vector<std::wstring> mitServer(std::vector<std::wstring> v, const std::vector<std::wstring>& mehr) {
    std::vector<std::wstring> g; for (auto& n : v) g.push_back(eng(glatt(n))); const size_t eigen = g.size();
    for (auto& n : mehr) { const auto q = eng(glatt(n)); bool da = false; for (size_t i = 0; i < g.size() && !da; i++) da = g[i] == q || (q.size() > 5 && zahlen(q) == zahlen(g[i]) && std::abs((int)q.size() - (int)g[i].size()) < 2 && tippfehler(q, g[i]) < 2 && i < eigen); if (!da) { v.push_back(n); g.push_back(q); } } return v;
}
inline const std::vector<std::wstring>& ortsWoerter() {
    static const std::vector<std::wstring> v{ L"Zelle", L"Zellen", L"Zellentrakt", L"Eingang", L"Ausgang", L"Haupteingang", L"Hintereingang", L"Nebeneingang", L"Notausgang", L"Durchgang", L"Übergang", L"Schleuse", L"Schleusen", L"Tor", L"Tür", L"Treppe", L"Treppen", L"Treppenhaus", L"Aufzug", L"Fahrstuhl", L"Flur", L"Gang", L"Kreuzung", L"Raum", L"Räume", L"Lager", L"Lagerraum", L"Büro", L"Büros", L"Labor", L"Kantine", L"Küche", L"Toilette", L"Dusche", L"Krankenstation", L"Waffenkammer", L"Serverraum", L"Kontrollraum", L"Wachraum", L"Sicherheitsraum", L"Generator", L"Checkpoint", L"Hubschrauber", L"Landeplatz", L"Oberfläche", L"Parkplatz", L"Garage", L"Tunnel", L"Lüftung", L"Lüftungsschacht", L"Schacht", L"Dekontamination", L"Eindämmung", L"Eindämmungskammer", L"Kammer", L"Versteck", L"Spawn", L"Treffpunkt", L"Händler", L"Müllraum", L"Krematorium", L"Forschung", L"Zentrale", L"Kommandozentrale", L"Nebenraum", L"Verhörraum", L"Besprechungsraum", L"Umkleide", L"Schießstand", L"Schrank", L"Kleiderschrank", L"Bereich", L"Zone", L"Trakt", L"D-Trakt", L"D-Klasse", L"Entrance", L"Containment", L"Breach", L"Heavy", L"Light", L"MTF", L"SCP", L"LCZ", L"HCZ", L"EZ", L"Red", L"Room" };
    return v;
}
// Ein Wort nach dem anderen. nie = was der Nutzer schon einmal zurueckgenommen hat, gefaltet.
inline std::wstring wort(const std::wstring& w, const std::vector<std::wstring>& liste, const std::set<std::wstring>& nie) {
    const auto f = falte(w); if (nie.count(f)) return w; if (f.size() > 3) { auto a = f.substr(0, 3); std::sort(a.begin(), a.end()); size_t i = 3; if (f[i] == L'-') i++; if (a == L"cps" && i < f.size() && iswdigit(f[i])) return L"SCP-" + w.substr(i); } // spc-049, scp049
    if (auto p = passt(w, liste); !p.empty()) return p; const size_t i = w.find(L'-'); if (i == w.npos || i == 0 || i + 1 >= w.size()) return w; return wort(w.substr(0, i), liste, nie) + L"-" + wort(w.substr(i + 1), liste, nie);
}
inline std::wstring satz(const std::wstring& s, const std::vector<std::wstring>& liste, const std::set<std::wstring>& nie) { std::wstring r, w; for (size_t i = 0; i <= s.size(); i++) if (i == s.size() || s[i] == L' ') { if (!w.empty()) r += wort(w, liste, nie); w.clear(); if (i < s.size()) r += L' '; } else w += s[i];
    for (size_t i = 0; i + 6 < r.size(); i++) if (!r.compare(i, 4, L"SCP ") && iswdigit(r[i + 4]) && iswdigit(r[i + 5]) && iswdigit(r[i + 6])) r[i + 3] = L'-'; return r; } // SCP 049
}
