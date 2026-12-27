// Kern: Texte deuten, Suchen erkennen, Chancen rechnen, speichern.
// Hat nichts mit Fenstern oder GMod zu tun und laesst sich deshalb komplett testen.
#pragma once
#include <algorithm>
#include <array>
#include <cmath>
#include <cwctype>
#include <filesystem>
#include <fstream>
#include <functional>
#include <map>
#include <optional>
#include <regex>
#include <set>
#include <sstream>
#include <string>
#include <vector>
#define NOMINMAX
#include <windows.h>

using Zeit = long long; // Millisekunden

enum class Erg { Fund, Muell, Nichts, Unklar };

struct Ort3 { double x = 0, y = 0, z = 0; };
inline double weg(const Ort3& a, const Ort3& b) { return std::sqrt((a.x - b.x) * (a.x - b.x) + (a.y - b.y) * (a.y - b.y) + (a.z - b.z) * (a.z - b.z)); }

// Ein Blick im Spiel: Augen und Richtung in Grad, wie cl_showpos sie zeigt (nick = runter positiv, gier = Himmelsrichtung).
struct Strahl { Ort3 auge; float nick = 0, gier = 0; double bis = -1; }; // bis = Reichweite, einmal gerechnet
inline bool aufKarte(const Ort3& p) { return std::abs(p.x) < 40000 && std::abs(p.y) < 40000 && std::abs(p.z) < 40000; } // eine kaputte Zahl aus einer Datei passt sonst in keinen Text mehr, und das Programm bricht ab
inline std::optional<Strahl> strahlAus(const std::wstring& t) { Strahl s; return swscanf_s(t.c_str(), L"%lf %lf %lf %f %f", &s.auge.x, &s.auge.y, &s.auge.z, &s.nick, &s.gier) == 5 && aufKarte(s.auge) && std::abs(s.nick) < 1000 && std::abs(s.gier) < 1000 ? std::optional(s) : std::nullopt; }
inline std::wstring strahlText(const Strahl& s) { wchar_t b[120]; swprintf_s(b, L"%.1f %.1f %.1f %.1f %.1f", s.auge.x, s.auge.y, s.auge.z, s.nick, s.gier); return b; }

struct Suche {
    Zeit id = 0;            // Zeitpunkt in ms seit 1970, zugleich Kennung
    std::wstring ort;
    Erg erg = Erg::Unklar;
    std::wstring item;      // leer = Fund noch nicht benannt
    std::wstring zone;      // leer = keine Angabe, "?" = noch zu klaeren
    std::optional<Ort3> pos;
    std::wstring karte;     // Karte, zu der die Position gehoert
    std::optional<Strahl> blick; // wohin man beim Suchen geschaut hat
    bool ohneErgebnis() const { return erg == Erg::Unklar || (erg == Erg::Fund && item.empty()); }
    bool ohneZone() const { return zone == L"?"; }
    bool offen() const { return ohneErgebnis() || ohneZone(); }
};

// Vom Spieler gelernt: an dieser Stelle der Karte ist diese Zone.
struct Lehre { std::wstring karte; Ort3 pos; std::wstring zone; };

// ---------- Text ----------
inline std::wstring trim(std::wstring s) {
    auto ws = [](wchar_t c) { return iswspace(c) || c == L'\xFEFF'; };
    while (!s.empty() && ws(s.back())) s.pop_back();
    size_t i = 0;
    while (i < s.size() && ws(s[i])) i++;
    return s.substr(i);
}

// Vereinheitlicht Zeichen, die die Texterkennung gern verwechselt (I/l/1, O/0, Umlaute).
// Die Fassung mit {...} aus der Standardbibliothek ruft fuer drei Werte jedes Mal eine grosse Funktion auf. In Schleifen ueber Bilder zaehlt das.
template <class T> constexpr T min3(T a, T b, T c) { const T m = b < a ? b : a; return c < m ? c : m; }
template <class T> constexpr T max3(T a, T b, T c) { const T m = a < b ? b : a; return m < c ? c : m; }
inline std::wstring norm(const std::wstring& s) {
    std::wstring r; r.reserve(s.size());
    for (wchar_t c : s) {
        c = (wchar_t)towlower(c);
        if (c == L'ä') c = L'a'; else if (c == L'ö') c = L'o'; else if (c == L'ü') c = L'u'; else if (c == L'ß') c = L's';
        if (c == L'i' || c == L'1' || c == L'|' || c == L'!') c = L'l';
        if (c == L'0') c = L'o';
        if ((c >= L'a' && c <= L'z') || (c >= L'0' && c <= L'9')) r += c;
    }
    return r;
}

inline int abstand(const std::wstring& a, const std::wstring& b) {
    std::vector<int> v(b.size() + 1);
    for (size_t j = 0; j <= b.size(); j++) v[j] = (int)j;
    for (size_t i = 1; i <= a.size(); i++) {
        int d = v[0]; v[0] = (int)i;
        for (size_t j = 1; j <= b.size(); j++) {
            int t = v[j];
            v[j] = min3(v[j] + 1, v[j - 1] + 1, d + (a[i - 1] != b[j - 1]));
            d = t;
        }
    }
    return v[b.size()];
}

// Kleinster Fehlerabstand, mit dem "nadel" irgendwo in "text" vorkommt (beide schon norm()).
inline int teilAbstand(const std::wstring& text, const std::wstring& nadel) {
    std::vector<int> v(nadel.size() + 1);
    for (size_t j = 0; j <= nadel.size(); j++) v[j] = (int)j;
    int best = v.back();
    for (wchar_t c : text) {
        int d = v[0]; v[0] = 0;
        for (size_t j = 1; j <= nadel.size(); j++) {
            int t = v[j];
            v[j] = min3(v[j] + 1, v[j - 1] + 1, d + (c != nadel[j - 1]));
            d = t;
        }
        best = std::min(best, v.back());
    }
    return best;
}
inline bool enthaelt(const std::wstring& text, const wchar_t* nadel, int fehler) {
    return teilAbstand(text, norm(nadel)) <= fehler;
}

inline std::wstring gross(std::wstring s) { if (!s.empty()) s[0] = (wchar_t)towupper(s[0]); return s; }
inline std::wstring ziffern(const std::wstring& s) {
    std::wstring r;
    for (wchar_t c : s) if (iswdigit(c)) r += c;
    return r;
}
// Gleicher Name trotz kleiner Lesefehler? Ziffern muessen stimmen ("Kiste 1" ist nicht "Kiste 2").
inline bool gleicherName(const std::wstring& a, const std::wstring& b) {
    if (a == b) return true;
    for (size_t i = 0, j = 0;; i++, j++) { while (i < a.size() && !iswdigit(a[i])) i++; while (j < b.size() && !iswdigit(b[j])) j++; if (i == a.size() || j == b.size()) { if (i != a.size() || j != b.size()) return false; break; } if (a[i] != b[j]) return false; }
    const auto x = norm(a), y = norm(b); const int darf = (int)std::max(x.size(), y.size()) / 6;
    return std::abs((int)x.size() - (int)y.size()) <= darf && abstand(x, y) <= darf; // so viele Fehler wie der Laengenunterschied sind es mindestens
}

// ---------- Was steht in der Bildmitte? ----------
enum class Lage { Nichts, Bereit, Sucht, Gesperrt, Fremd };
struct Blick { Lage lage = Lage::Nichts; std::wstring ort; };

inline Blick deuteMitte(const std::vector<std::wstring>& zeilen) {
    Blick b;
    for (size_t i = 0; i < zeilen.size(); i++) {
        auto n = norm(zeilen[i]);
        if (n.size() < 8) continue;
        Lage l = Lage::Nichts;
        if (enthaelt(n, L"Kann erst wieder", 3)) l = Lage::Gesperrt;
        else if (enthaelt(n, L"Jemandem durchsucht", 4)) l = Lage::Fremd;
        else if (enthaelt(n, L"zum Durchsuchen", 2)) l = Lage::Bereit;
        else if (enthaelt(n, L"Wird durchsucht", 2)) l = Lage::Sucht;
        if (l == Lage::Nichts) continue;
        b.lage = l;
        if (i > 0) b.ort = trim(zeilen[i - 1]);
        return b;
    }
    return b;
}

// ---------- Was sagt die Meldung? ----------
struct Meldung { bool gueltig = false; Erg erg = Erg::Unklar; std::wstring item; };

inline Meldung deuteMeldung(const std::wstring& roh) {
    Meldung m;
    std::wstring s = trim(roh);
    auto n = norm(s);
    bool gefunden = enthaelt(n, L"gefunden", 1) || enthaelt(n, L"erbeutet", 1);
    bool nichts = false, muell = false;
    std::wstringstream ss(s);
    for (std::wstring w; ss >> w;) {
        auto k = norm(w);
        if (k == norm(L"nichts")) nichts = true;
        if (k == norm(L"Müll") || k == norm(L"Muell")) muell = true; // ganzes Wort, nicht "Mülleimer"
    }
    if (!gefunden && !(muell && enthaelt(n, L"hast", 0))) return m;
    m.gueltig = true;
    if (nichts) { m.erg = Erg::Nichts; return m; }
    if (muell) { m.erg = Erg::Muell; return m; }
    m.erg = Erg::Fund;
    static const std::wregex nach(L"(?:gefunden|erbeutet)\\s*[:\\-]\\s*(.+)$", std::regex::icase);
    static const std::wregex vor(L"^(?:.*\\b)?hast\\s+(.+?)\\s+(?:gefunden|erbeutet)", std::regex::icase);
    static const std::wregex artikel(L"^(?:einen|einem|einer|eine|ein|das|den|die|der)\\s+", std::regex::icase);
    static const std::wregex ortsteil(L"\\s+(?:in|im|aus|bei|auf)\\s+.*$", std::regex::icase);
    std::wsmatch t;
    std::wstring item;
    if (std::regex_search(s, t, nach)) item = t[1];
    else if (std::regex_search(s, t, vor)) item = std::regex_replace(t[1].str(), ortsteil, L"");
    item = trim(std::regex_replace(trim(item), artikel, L""));
    while (!item.empty() && (item.back() == L'.' || item.back() == L'!')) item.pop_back();
    if (item.find(L'$') != std::wstring::npos || item.find(L'€') != std::wstring::npos) item = L"Geld";
    auto k = norm(item);
    if (k == norm(L"etwas") || k == norm(L"was")) item.clear();
    m.item = item;
    return m;
}

// ---------- Schild am Item ----------
// "50% Leben" oder "+25% Rüstung" als Zahl. 0 = steht nicht da.
inline int prozentVon(const std::wstring& s, const wchar_t* wovon) {
    static const std::wregex re(L"(\\d{2,3})\\s*[%°]", std::regex::icase); std::wsmatch m;
    if ((wovon && !enthaelt(norm(s), wovon, 1)) || !std::regex_search(s, m, re)) return 0;
    const int n = _wtoi(m[1].str().c_str()); return n >= 5 && n <= 100 ? n : 0;
}
// Ruestung und Verbandskaesten gibt es in mehreren Groessen. Sie heissen ueberall gleich, egal woran sie erkannt wurden.
inline std::wstring ruestungName(int p) { return p ? std::to_wstring(p) + L"% Rüstung" : L"Rüstung"; }
inline std::wstring verbandName(int p) { return p ? L"Verbandskasten " + std::to_wstring(p) + L"%" : L"Verbandskasten"; }
// Aufbau im Spiel: Name, darunter was es bringt ("+25 Energie") und die Tasten-Zeilen, eine davon "... zum Aufheben".
inline std::wstring deuteItem(const std::vector<std::wstring>& zeilen) {
    // Tasten-Zeile, auch wenn sie verlesen ist ("IE) zurn Benutzen").
    static const std::wregex re(L"^\\s*[\\[({|]|^\\s*\\S{0,3}E\\s*[\\])}|]|\\szu(?:m|rn|rm|n)\\s|\\sum\\s", std::regex::icase);
    static const std::wregex wirkung(L"^\\s*(?:\\+|für\\s|fur\\s|kann\\s|dr[uü]cke\\b|art:|wert:)|^\\W*\\d+\\s*%?\\s*energie|verbesserung\\W*$", std::regex::icase);
    auto keinName = [](const std::wstring& s) { return std::regex_search(s, re) || std::regex_search(s, wirkung); };
    for (size_t i = 0; i < zeilen.size(); i++) {
        const auto n = norm(zeilen[i]); const int lebt = prozentVon(zeilen[i], L"Leben"), schutz = lebt ? 0 : prozentVon(zeilen[i], L"Rüstung");
        bool anker = i > 0 && enthaelt(n, L"Aufheben", 1);
        // Manchmal ist gerade diese Zeile unlesbar. Dann reicht, was man sonst mit dem Item macht.
        for (auto w : { L"zum Regenerieren", L"zum Aufladen", L"für Aufladen", L"zum Ausrüsten", L"zum Verzehren", L"zum Einnehmen" }) anker |= enthaelt(n, w, 1);
        if (!anker) continue;
        size_t j = i; int l = lebt, r = schutz;
        while (j > 0 && keinName(trim(zeilen[j - 1]))) { j--; if (!l) l = prozentVon(zeilen[j], L"Leben"); if (!r) r = prozentVon(zeilen[j], L"Rüstung"); }
        for (size_t k = i + 1; k < zeilen.size() && k < i + 3 && keinName(trim(zeilen[k])); k++) { if (!l) l = prozentVon(zeilen[k], L"Leben"); if (!r) r = prozentVon(zeilen[k], L"Rüstung"); }
        std::wstring name = j ? trim(zeilen[j - 1]) : L""; int p = prozentVon(name, nullptr);
        if (auto q = name.find_first_of(L"(["); q != name.npos && q) name = trim(name.substr(0, q)); // "(G, 50%)" kommt als Zahl zurueck
        if (r || enthaelt(norm(name), L"Rüstung", 1)) return ruestungName(r ? r : p);
        if (enthaelt(norm(name), L"Implantat", 1)) return name; // "25% Lebensverbesserung" ist kein Verbandskasten
        if (l || enthaelt(norm(name), L"Verbandskasten", 2)) return verbandName(l ? l : p);
        if (norm(name).size() >= 3) return name;
        if (j == 0 && enthaelt(n, L"Taschenlampe", 1)) return L"Taschenlampe"; // steht auch in der Tasten-Zeile
        if (j == 0) continue;
        return L"";
    }
    return L"";
}

// Von Hand steht da auch mal "Rüstung 25%" oder "Aufsatz-Kiste". Auf dem Schild im Spiel steht "Aufsätzekiste". Im Buch hat jedes Item nur einen Namen.
inline std::wstring einheitlich(const std::wstring& n) {
    std::wstring wort; for (wchar_t c : n) { if (c == L'(') break; if (iswalpha(c)) wort += c; } const auto k = norm(wort); if (k == norm(L"Aufsatzkiste") && ziffern(n).empty()) return L"Aufsätzekiste";
    if (const bool r = k == norm(L"Rüstung"); r || k == norm(L"Verbandskasten")) if (const int p = prozentVon(n, nullptr)) return r ? ruestungName(p) : verbandName(p); return n;
}
// Namen, die es auf dem Server wirklich gibt. Steht genau so einer da, reicht einmal Lesen.
inline const std::set<std::wstring>& buchNamen() {
    static const std::set<std::wstring> s = [] { std::set<std::wstring> r; for (auto w : { L"Taschenlampe", L"Nachtsichtgerät", L"Schutzmaske", L"Bandagen", L"Mineralwasser", L"Funkgerät", L"Schlagring", L"Bauhammer", L"Vorschlaghammer", L"Kabar", L"Katana", L"Machete", L"Baseballschläger", L"Spaten", L"Beil", L"Besen", L"Rohrzange", L"Plastik-Handschellen",
        L"Keycard - Level 1", L"Keycard - Level 2", L"Keycard - Level 3", L"Keycard - Level 4", L"Keycard - Level 5", L"Sprunghöhe-Implantat", L"Geschwindigkeits-Implantat", L"Vitalitäts-Implantat", L"Stechkin APS", L"IMI Desert Eagle", L"FN Five-seveN",
        L"25% Rüstung", L"50% Rüstung", L"100% Rüstung", L"Verbandskasten 25%", L"Verbandskasten 50%",
        L"Aufsatz-Kiste", L"Aufsätzekiste", L"Munitionspaket", L"Kleines Munitionspaket", L"Altes Riot Schild", L"Notizblock", L"Wasser", L"Tarnung", L"P99", L"Glock-80", L"H&K G36C", L"Kel-Tec Shotgun", L"Extrema Ratio MK21" }) r.insert(w); return r; }();
    return s;
}
inline bool buchName(const std::wstring& n) { return buchNamen().count(n) > 0; }
// Alles, was es auf dem Server an Waffen und Ausruestung gibt. Hilft beim Verbessern, reicht allein aber nicht fuer einen sicheren Namen: im Spiel heisst manches anders.
inline const std::vector<std::wstring>& serverNamen() {
    static const std::vector<std::wstring> v = {
        L"M4A1", L"M4A4", L"M16A2", L"M16A4", L"Mk18", L"AK-74", L"AK-101", L"AK-12", L"AN-94", L"H&K G36C", L"G3A3", L"FN SCAR-H", L"Magpul Masada", L"FN FAL", L"FAMAS", L"AUG A1", L"HK XM8", L"L85A2", L"FN F2000", L"SR-3M Vikhr",
        L"FAMAS Felin", L"Ferfrans SOAR", L"M4A1 (Custom)", L"Tavor TAR-21", L"AUG A3", L"AK-103", L"H&K G36K", L"M16A3/M4", L"ACR", L"AK-47", L"IMBEL IA2", L"L86A2", L"MSBS Radon", L"Sturmgewehr 44", L"AR-15", L"Bushmaster ACR",
        L"HK G36C Black", L"MP5A5", L"MP7", L"H&K UMP .40", L"FN P90", L"Kriss Vector", L"MAC-11", L"Magpul PDR", L"KAC PDW", L"PP-19 Vityaz", L"Scorpion Evo 3", L"MPX", L"Tavor CTAR-21", L"PP-19 Bizon", L"ACR CQB",
        L"Beretta MX4 Storm", L"FN SCAR-SC", L"Honey Badger", L"PP-2000", L"PM-98S Glauberyt", L"Shpagin PPSh-41", L"HK MP5A3", L"AWM", L"L115", L"M98B", L"PSG-1", L"G3SG1", L"PGM Hecate Ultima Ratio II", L"VSS Vintorez", L"M14 EBR",
        L"Barett M98 Bravo", L"AS50", L"McMillan CS5", L"AX308", L"Steyr Scout", L"M40A5", L"Orsis T-5000", L"AT308", L"Mosin Model 1891/30", L"M249", L"PKM", L"RPK", L"RPD", L"MG34", L"MG42", L"MG4", L"M240", L"LEWIS", L"HAMR",
        L"MK48", L"QBB-95", L"M60e4", L"MG3", L"AA-12", L"SPAS-12", L"Saiga-12K", L"M3 Super 90", L"Serbu Shorty", L"Striker-12", L"AA-12 (Custom)", L"SMR-1216", L"Saiga-12", L"USAS-12", L"Saiga-12C", L"Kel-Tec Shotgun",
        L"Fabarm STF 12 Compact", L"Fabarm XLR5 Prestige", L"Saiga H.G.C. Custom", L"Glock 17", L"IMI Desert Eagle", L"HK USP.40", L"M1911", L"FN Five-seveN", L"Beretta 93R", L"Beretta 92FS Inox", L"P99", L"CZ-75", L"Kriss Kard",
        L"MP-412 REX", L"MR96", L".357 Magnum", L"S&W Model 3", L"G2 Contender", L"Laser Pistol", L"G2 Contender (Custom)", L"Calico M950", L"Stechkin APS", L"SIG Sauer P226 C", L"Glock 18C", L"FN Five-seveN C", L"MP-443 Grach",
        L"Luger", L"PM", L"MGL", L"China Lake", L"M79", L"M32 MGL", L"S.L.A.M", L"M61 Frag Grenade", L"AN-M14 Incendiary", L"Katana", L"Machete", L"Hatchet", L"Vorschlaghammer", L"Baseballschläger", L"Crowbar", L"Stun Stick", L"Kabar",
        L"Brass Knuckles", L"E-Tool", L"Extrema Ratio MK21", L"ACOG", L"ELCAN", L"Kobra", L"Micro T1", L"Suppressor", L"AN/PEQ-15", L"Schweres Schild", L"Riot Schild", L"Platzierbares Schild", L"Emulated Card", L"Erste-Hilfe-Kasten", L"Defibrillator",
        L"Bandagen", L"Syringe", L"Pain Pills", L"Funkgerät", L"Foundation Tablet", L"Notizblock", L"Tool Gun", L"Camera", L"Feuerlöscher", L"Rohrzange", L"Bauhammer", L"Spitzhacke", L"Plastik-Handschellen", L"Müllsack", L"SCP-500", L"SCP-005", L"SCP-268",
        L"SCP-035", L"SCP-178", L"SCP-330", L"SCP-1025",
        L"SVD", L"Double Barrel", L"HK-416", L"DD MK18", L"RGL-80", L"Icarus-37", L"CKC .357", L"Bean-Bag-Schrotflinte", L"Alter Defibrillator", L"Letale Injektion", L"Narkosespritze", L"Nervengift", L"Besen", L"Fernglas", L"Taser", L"Lock Pick", L"Nachtsichtgerät", L"Taschenlampe", L"Splittergranate", L"Blendgranate", L"Rauchgranate", L"Gasgranate", L"Kleine Munitionskiste", L"Munitionskiste", L"Schutzmaske", L"SCP-207", L"SCP-513", L"SCP-1762", L"SCP-458", L"Bauteil" };
    return v;
}
// Diese drei heissen im Spiel deutsch.
inline std::wstring imSpiel(const std::wstring& n) { return n == L"Hatchet" ? L"Beil" : n == L"E-Tool" ? L"Spaten" : n == L"Brass Knuckles" ? L"Schlagring" : n; }
// Verbessert Verlesenes mit den Namen, die es wirklich gibt: feste Liste, Waffen aus den Server-Dateien und alles, was schon mehrmals gefunden wurde.
class Namen {
public:
    void leere() { v_.clear(); }
    std::vector<std::wstring> alle() const { std::vector<std::wstring> r; for (auto& q : v_) r.push_back(q.n); return r; }
    void dazu(const std::wstring& n) { if (norm(n).size() < 3) return; for (auto& q : v_) if (q.n == n) return; v_.push_back({ n, form(n), ziffern(n) }); } // zuerst Genanntes gewinnt bei Gleichstand
    bool verlesen(const std::wstring& n) const { const auto r = finde(n); return !r.empty() && r != n; } // meint offenbar einen Namen, der schon dabei ist
    std::wstring finde(const std::wstring& roh) const {
        for (auto& q : v_) if (q.n == roh) return roh; const auto f = form(roh), z = ziffern(roh); if (f.size() < 3) return {}; for (auto& q : v_) if (q.f == f) return q.n;
        const int darf = f.size() >= 14 ? 3 : f.size() >= 9 ? 2 : f.size() >= 5 ? 1 : 0; int best = 99, zweit = 99; const Name* b = nullptr; if (!darf) return {};
        for (auto& q : v_) { if (q.z != z || q.f.size() > f.size() + darf || f.size() > q.f.size() + darf) continue; const int d = abstand(q.f, f); if (d < best) { zweit = best; best = d; b = &q; } else zweit = std::min(zweit, d); } // Zahlen muessen stimmen: Level 1 ist nicht Level 2
        return b && best <= darf && best < zweit ? b->n : std::wstring();
    }
private:
    struct Name { std::wstring n, f, z; }; std::vector<Name> v_;
    static std::wstring form(const std::wstring& s) { // was in der Spielschrift gleich aussieht, wird gleich
        std::wstring r; for (wchar_t c : norm(s)) r += c == L'i' || c == L'l' || c == L'j' ? L'1' : c == L'o' ? L'0' : c == L's' ? L'5' : c == L'g' || c == L'q' ? L'9' : c == L'b' ? L'8' : c == L'z' ? L'2' : c == L'v' ? L'y' : c;
        for (auto w : { L"rn", L"rr", L"nn" }) for (size_t i; (i = r.find(w)) != r.npos;) r.replace(i, 2, L"m"); return r;
    }
};

// ---------- Leben, Ruestung und Energie links unten ----------
struct Werte { int leben = 0, ruestung = 0, zahl = 3; bool operator==(const Werte&) const = default; };
inline std::optional<Werte> deuteWerte(const std::vector<std::wstring>& zeilen) {
    static const std::wregex re(L"(\\d{1,3}|[Oo])\\s*%");
    static const std::wregex bruch(L"[0oO°]\\s?/\\s?[0oO]"); // "%" wird manchmal als "0/0" gelesen
    for (auto z : zeilen) {
        z = std::regex_replace(z, bruch, L"%");
        if (z.find_first_not_of(L"0123456789oO% ") != z.npos) continue; // irgendetwas nicht sauber gelesen: lieber kein Wert
        std::vector<int> v; for (std::wsregex_iterator i(z.begin(), z.end(), re), e; i != e; ++i) v.push_back(_wtoi((*i)[1].str().c_str()));
        if ((v.size() == 2 || v.size() == 3) && (int)v.size() == std::count(z.begin(), z.end(), L'%') && v[0] > 0 && v[0] <= 400 && v[1] <= 255) return Werte{ v[0], v[1], (int)v.size() };
    }
    return {};
}
// Springt nach dem Fund ein Wert hoch, hat man das Item gleich benutzt. Leer = kein klarer Sprung.
inline std::wstring deuteSprung(const Werte& vor, const Werte& nach) {
    if (vor.zahl != 3 || nach.zahl != 3) return L""; // D-Klasse hat immer drei Kaesten. Sonst fehlt eine Zahl, und Energie saehe wie Ruestung aus.
    const int r = nach.ruestung - vor.ruestung, l = nach.leben - vor.leben;
    auto groesse = [](int d) { return d == 25 || d == 50 || d == 100; };
    if (r >= 5 && (groesse(r) || nach.ruestung == 100)) return ruestungName(groesse(r) ? r : 0);
    if (r == 0 && l >= 8 && (groesse(l) || nach.leben == 100)) return verbandName(groesse(l) ? l : 0);
    return L"";
}

// Auf den Schildern sieht ein kleines i oft wie l aus. Zwischen zwei Konsonanten steht im Deutschen aber nie ein l.
inline std::wstring schildName(std::wstring s) {
    auto kons = [](wchar_t c) { return iswalpha(c) && !wcschr(L"aeiouyäöüAEIOUYÄÖÜ", c); };
    s = trim(s);
    for (size_t i = 1; i + 1 < s.size(); i++)
        if ((s[i] == L'l' || s[i] == L'I') && iswlower(s[i - 1]) && iswlower(s[i + 1]) && kons(s[i - 1]) && kons(s[i + 1])) s[i] = L'i';
    return s;
}
// "Du hast bereits eine Taschenlampe": gefunden wurde also eine Taschenlampe, sie passt nur nicht mehr rein.
inline std::wstring deuteBesitz(const std::wstring& s) {
    static const std::wregex re(L"\\bhast\\s+(?:bereits|schon)\\s+(?:einen\\s+|eine\\s+|ein\\s+)(.+)$", std::regex::icase);
    static const std::wregex rest(L"\\s+(?:in|im|bei|dabei|ausger|an|auf|und)\\b.*$|\\s*[.!,].*$", std::regex::icase);
    std::wsmatch m;
    if (!std::regex_search(s, m, re)) return L"";
    auto n = trim(std::regex_replace(m[1].str(), rest, L""));
    return norm(n).size() >= 3 && iswupper(n[0]) && std::count(n.begin(), n.end(), L' ') <= 3 ? n : L"";
}
// Der Kasten rechts beim Aufheben enthaelt nur den Namen. Munition hat "+Zahl" dahinter.
inline std::wstring deuteAufgehoben(std::wstring s) {
    for (auto w : { L"getasert", L"gefesselt", L"verhaftet", L"betäubt", L"bewusstlos" }) if (norm(s).find(norm(w)) != std::wstring::npos) return L""; // Zustand der Figur, kein Item
    static const std::wregex satz(L"^(?:du\\s+hast\\s+)?(?:einen\\s+|eine\\s+|ein\\s+)?(.+?)(?:\\s+aufgehoben)?[.!]?$", std::regex::icase);
    std::wsmatch m; s = trim(s);
    if (s.find(L'+') != s.npos || s.find(L'$') != s.npos || deuteMeldung(s).gueltig || !std::regex_match(s, m, satz)) return L"";
    bool ganzerSatz = _wcsnicmp(s.c_str(), L"du ", 3) == 0 && !enthaelt(norm(s), L"aufgehoben", 1);
    s = trim(m[1]);
    // Saetze wie "Du kannst erst wieder in 00 min. plündern" sind keine Item-Namen.
    if (ganzerSatz || std::count(s.begin(), s.end(), L' ') > 4 || s.find(L". ") != s.npos || norm(s).find(L"duhast") != s.npos) return L"";
    int bu = 0; for (wchar_t c : s) bu += iswalpha(c) != 0;
    return bu >= 3 && bu * 2 > (int)s.size() && s.size() <= 40 ? s : L"";
}

// ---------- Positionsanzeige (cl_showpos 1) ----------
inline std::optional<Ort3> deutePosition(const std::vector<std::wstring>& zeilen) {
    static const std::wregex re(L"p[o0]s\\s*[:;.]?\\s*(-?\\s?\\d+[.,]\\s?\\d+)\\s+(-?\\s?\\d+[.,]\\s?\\d+)\\s+(-?\\s?\\d+[.,]\\s?\\d+)", std::regex::icase);
    for (auto z : zeilen) {
        for (auto& c : z) if (c == L'–' || c == L'—' || c == L'−' || c == L'_') c = L'-';
        std::wsmatch m;
        if (!std::regex_search(z, m, re)) continue;
        auto d = [](std::wstring s) { std::wstring r; for (wchar_t c : s) if (c != L' ') r += c == L',' ? L'.' : c; return _wtof(r.c_str()); };
        Ort3 p{ d(m[1]), d(m[2]), d(m[3]) };
        if (std::abs(p.x) < 40000 && std::abs(p.y) < 40000 && std::abs(p.z) < 40000) return p;
    }
    return {};
}

// Die Zeile darunter: "ang:  37.88 178.83 0.00"
inline std::optional<std::pair<float, float>> deuteWinkel(const std::wstring& z) {
    float n, g; if (z.rfind(L"ang:", 0) != 0 || swscanf_s(z.c_str() + 4, L"%f %f", &n, &g) != 2 || std::abs(n) > 90.1f || std::abs(g) > 360.1f) return {};
    return std::pair{ n, g };
}

// ---------- Ablauf einer Suche ----------
class Tracker {
public:
    std::function<void(const std::wstring& ort, Erg, const std::wstring& item)> fertig;
    std::function<void(const std::wstring& ort)> verloren; // Balken lief, aber es kam kein Ergebnis an
    int abgebrochen = 0;

    bool aktiv() const { return z_ != Z::Leer; }
    bool balken() const { return z_ == Z::Sucht && zuletzt_ == jetzt_; } // der Suchbalken ist gerade zu sehen

    void mitte(Zeit t, const std::vector<std::wstring>& zeilen) {
        Blick b = deuteMitte(zeilen);
        if (b.lage != Lage::Nichts && !b.ort.empty()) { blickOrt_ = b.ort; blickZeit_ = t; }
        if (b.lage == Lage::Sucht) {
            if (z_ == Z::Wartet && (t - zuletzt_ > 1500 || gesperrt_)) abschluss(t);
            if (z_ == Z::Leer) {
                z_ = Z::Sucht; start_ = t; stimmen_.clear(); basis_.clear();
                gesperrt_ = bereit_ = false;
            }
            z_ = Z::Sucht; zuletzt_ = t;
            if (!b.ort.empty()) stimmen_[b.ort]++;
        } else if (z_ != Z::Leer) {
            bool hier = b.ort.empty() || stimmen_.empty() || gleicherName(b.ort, ort());
            if (hier && b.lage == Lage::Gesperrt) { gesperrt_ = true; z_ = Z::Wartet; }
            if (hier && b.lage == Lage::Bereit) { bereit_ = true; z_ = Z::Wartet; }
            if (t - zuletzt_ > 700) z_ = Z::Wartet;
        }
        takt(t);
    }

    // Alle gerade sichtbaren Zeilen unten rechts.
    void meldungen(Zeit t, const std::vector<std::wstring>& zeilen) {
        if (z_ == Z::Leer) return;
        std::vector<std::wstring> da;
        for (auto& z : zeilen) if (deuteMeldung(z).gueltig) da.push_back(z);
        // Alte Meldungen von der vorigen Suche merken, damit sie nicht doppelt zaehlen.
        std::vector<std::wstring> neu;
        for (auto& b : basis_) b.gesehen = false;
        for (auto& z : da) {
            bool alt = false;
            for (auto& b : basis_)
                if (!b.gesehen && abstand(norm(b.text), norm(z)) <= 2) { b.gesehen = alt = true; b.fehlt = 0; break; }
            if (!alt) neu.push_back(z);
        }
        for (auto& b : basis_) if (!b.gesehen) b.fehlt++;
        std::erase_if(basis_, [](const Alt& b) { return b.fehlt >= 3; });
        if (z_ == Z::Sucht) {
            if (t - start_ < 1000) for (auto& z : neu) basis_.push_back({ z, 0, true });
            return; // Das Ergebnis kommt erst, wenn die Suche vorbei ist.
        }
        if (!neu.empty()) { auto m = deuteMeldung(neu.back()); melde(m.erg, m.item); }
    }

    void konsole(Zeit t, std::wstring zeile) {
        auto p = zeile.find(L"[DarkRP]");
        if (p == std::wstring::npos) return;
        auto m = deuteMeldung(zeile.substr(p + 8));
        if (!m.gueltig) return;
        if (z_ != Z::Leer) melde(m.erg, m.item);
        else if (!blickOrt_.empty() && t - blickZeit_ < 3000 && t - fertigZeit_ > 3000) {
            stimmen_ = { { blickOrt_, 1 } };
            melde(m.erg, m.item);
        }
    }

    void takt(Zeit t) {
        jetzt_ = t;
        if (z_ != Z::Wartet) return;
        Zeit d = t - zuletzt_;
        if (gesperrt_ ? d > 5000 : bereit_ ? d > 2500 : d > 6000) abschluss(t);
    }

private:
    enum class Z { Leer, Sucht, Wartet } z_ = Z::Leer;
    struct Alt { std::wstring text; int fehlt; bool gesehen; };
    std::map<std::wstring, int> stimmen_;
    std::vector<Alt> basis_;
    Zeit start_ = 0, zuletzt_ = 0, blickZeit_ = -99999, fertigZeit_ = -99999, jetzt_ = 0;
    bool gesperrt_ = false, bereit_ = false;
    std::wstring blickOrt_;

    std::wstring ort() const {
        std::wstring o; int n = 0;
        for (auto& [k, v] : stimmen_) if (v > n) { n = v; o = k; }
        return o;
    }
    void melde(Erg e, const std::wstring& item) {
        auto o = ort();
        z_ = Z::Leer; fertigZeit_ = jetzt_;
        if (fertig) fertig(o.empty() ? L"Unbekannter Ort" : o, e, item);
    }
    void abschluss(Zeit) {
        if (gesperrt_) melde(Erg::Unklar, L""); // Wartezeit laeuft = Suche war fertig, Meldung verpasst
        else { const bool lang = zuletzt_ - start_ >= 3000; auto o = ort(); z_ = Z::Leer; abgebrochen++; if (lang && verloren && !o.empty()) verloren(o); }
    }
};

// ---------- Rechnen ----------
struct Spanne { double p = 0, lo = 0, hi = 1; };
// Wilson-Bereich: darin liegt die echte Chance mit etwa 95 % Sicherheit.
inline Spanne chance(int k, int n) {
    if (n <= 0) return {};
    const double z = 1.959964, p = (double)k / n, zz = z * z;
    double m = (p + zz / (2 * n)) / (1 + zz / n);
    double h = z * std::sqrt(p * (1 - p) / n + zz / (4.0 * n * n)) / (1 + zz / n);
    return { p, std::max(0.0, m - h), std::min(1.0, m + h) };
}
// Ist Chance A wirklich hoeher als B? (Newcombe-Bereich der Differenz, 95 %)
inline bool sicherHoeher(int ka, int na, int kb, int nb) {
    if (na <= 0 || nb <= 0) return false;
    auto a = chance(ka, na), b = chance(kb, nb);
    double d = a.p - b.p;
    return d - std::sqrt((a.p - a.lo) * (a.p - a.lo) + (b.hi - b.p) * (b.hi - b.p)) > 0;
}
// Wie viele Suchen, bis man es mit 90 % Wahrscheinlichkeit mindestens einmal hat?
inline int suchenBis90(double p) {
    if (p <= 0) return 0;
    if (p >= 1) return 1;
    return (int)std::ceil(std::log(0.1) / std::log(1 - p) - 1e-9);
}

struct ItemZeile { std::wstring name; int k = 0; Spanne s; };
struct Auswertung {
    int gesamt = 0, n = 0, fund = 0, muell = 0, nichts = 0, unklar = 0, unbenannt = 0, waffen = 0;
    std::vector<ItemZeile> items;
};
using Menge = std::set<std::wstring>;
// Eigene Funde und die von anderen, ohne sie zu kopieren
struct Quellen { std::vector<const std::vector<Suche>*> v; Quellen() = default; Quellen(const std::vector<Suche>& e) { v.push_back(&e); } template <class F> void jede(F f) const { for (auto* l : v) for (auto& s : *l) f(s); } bool leer() const { for (auto* l : v) if (!l->empty()) return false; return true; } size_t zahl() const { size_t n = 0; for (auto* l : v) n += l->size(); return n; } };
// ort/zone leer = alle. Unklare Suchen zaehlen nicht in die Chancen.
inline Auswertung werteAus(const Quellen& v, const std::wstring& ort, const std::wstring& zone = L"", const Menge& waffen = {}) {
    Auswertung a;
    std::map<std::wstring, int> m;
    v.jede([&](const Suche& s) {
        if (!ort.empty() && s.ort != ort) return;
        if (!zone.empty() && s.zone != zone) return;
        a.gesamt++;
        if (s.erg == Erg::Unklar) { a.unklar++; return; }
        a.n++;
        if (s.erg == Erg::Muell) a.muell++;
        else if (s.erg == Erg::Nichts) a.nichts++;
        else { a.fund++; if (s.item.empty()) a.unbenannt++; else { m[s.item]++; a.waffen += (int)waffen.count(s.item); } }
    });
    for (auto& [k, c] : m) a.items.push_back({ k, c, chance(c, a.n) });
    std::stable_sort(a.items.begin(), a.items.end(), [](auto& x, auto& y) { return x.k > y.k; });
    return a;
}

// ---------- Speichern ----------
inline std::string utf8(const std::wstring& s) {
    int n = WideCharToMultiByte(CP_UTF8, 0, s.data(), (int)s.size(), nullptr, 0, nullptr, nullptr);
    std::string r(n, 0);
    WideCharToMultiByte(CP_UTF8, 0, s.data(), (int)s.size(), r.data(), n, nullptr, nullptr);
    return r;
}
inline std::wstring weit(const std::string& s) {
    int n = MultiByteToWideChar(CP_UTF8, 0, s.data(), (int)s.size(), nullptr, 0);
    std::wstring r(n, 0);
    MultiByteToWideChar(CP_UTF8, 0, s.data(), (int)s.size(), r.data(), n);
    return r;
}

// Das blaue Schild haben alle Dinge, die man in der Hand haelt, auch Keycards. Die sind keine Waffen.
inline bool keycard(const std::wstring& n) { return norm(n).find(L"keycard") != std::wstring::npos; }
inline bool werkzeug(const std::wstring& n) { // damit kann man auf dem Server nicht kaempfen
    auto s = norm(n); for (auto w : { L"bauhammer", L"besen", L"rohrzange" }) if (s.find(w) != s.npos) return true; return false;
}
inline bool immerWaffe(const std::wstring& n) { return norm(n) == norm(L"Machete") || norm(n) == norm(L"Vorschlaghammer"); } // zaehlt auch ohne erkanntes Schild
inline bool keineWaffe(const std::wstring& n) {
    if (werkzeug(n)) return true; auto s = norm(n);
    for (auto w : { L"keycard", L"taschenlampe", L"verband", L"medkit", L"funkger", L"dietrich", L"batterie" }) if (s.find(norm(w)) != s.npos) return true; // norm macht aus i ein l
    return false;
}

class Buch {
public:
    std::vector<Suche> liste; // aelteste zuerst
    std::filesystem::path ordner;
    Menge waffen;
    std::vector<Lehre> lehren;
    std::map<std::wstring, int> optionen; // Aussehen und Verhalten der Oberflaeche
    std::wstring zoneJetzt; // leer = automatisch

    std::filesystem::path datei() const { return ordner / L"funde.csv"; }
    std::filesystem::path einstellung() const { return ordner / L"einstellungen.txt"; }
    std::filesystem::path bild(Zeit id) const { return ordner / L"bilder" / (std::to_wstring(id) + L".jpg"); }

    // ---- Sicherung: je Tag eine Kopie an einem zweiten Ort. Leer = aus (Tests, Vorschau). ----
    std::filesystem::path sicherung; mutable bool gesichert = false; bool zurueckgeholt = false;
    static int zeilen(const std::filesystem::path& p) { // Suchen in einer Datei, -1 = fehlt oder ist kein SCP-RP-Tool
        std::ifstream f(p, std::ios::binary); std::string z; int n = 0; if (!f || !std::getline(f, z) || z.find("Kennung;") == z.npos) return -1;
        while (std::getline(f, z)) if (!z.empty() && z[0] >= '0' && z[0] <= '9') n++;
        return n;
    }
    static bool heil(const std::filesystem::path& p) { std::ifstream f(p, std::ios::binary); return f && f.peek() > 0; } // nach einem Stromausfall stehen manchmal nur Nullen darin
    std::filesystem::path neuesteSicherung(const wchar_t* anfang) const { // die neueste, die man noch lesen kann
        std::filesystem::path best; std::error_code e; const bool funde = !wcscmp(anfang, L"funde_");
        for (auto& d : std::filesystem::directory_iterator(sicherung, e)) { auto n = d.path().filename().wstring(); if (n.rfind(anfang, 0) == 0 && n.find(L"_vor_") == n.npos && (best.empty() || n > best.filename().wstring()) && (funde ? zeilen(d.path()) > 0 : heil(d.path()))) best = d.path(); }
        return best;
    }
    static constexpr std::pair<const wchar_t*, const wchar_t*> nebenbei[] = { { L"orte", L".csv" }, { L"gelernt", L".txt" }, { L"waffen", L".txt" }, { L"karotten", L".txt" }, { L"wunsch", L".txt" } }; // was man selbst eingetragen hat
    bool sichere() const {
        if (sicherung.empty() || liste.empty()) return false; // ein leeres Buch ueberschreibt nie eine Kopie
        std::error_code e; std::filesystem::create_directories(sicherung, e);
        SYSTEMTIME t; GetLocalTime(&t); wchar_t tag[16], zeit[16]; swprintf_s(tag, L"%04d-%02d-%02d", t.wYear, t.wMonth, t.wDay); swprintf_s(zeit, L"%02d%02d%02d", t.wHour, t.wMinute, t.wSecond);
        auto ziel = sicherung / (std::wstring(L"funde_") + tag + L".csv");
        // Fehlt auf einmal viel, bleibt die alte Kopie zusaetzlich liegen.
        if (zeilen(ziel) > (int)liste.size() + 3) std::filesystem::rename(ziel, sicherung / (std::wstring(L"funde_") + tag + L"_vor_" + zeit + L".csv"), e);
        auto neu = sicherung / L"kopie.neu";
        for (auto& [von, nach] : { std::pair{ datei(), ziel }, std::pair{ einstellung(), sicherung / (std::wstring(L"einstellungen_") + tag + L".txt") } })
            if (!CopyFileW(von.c_str(), neu.c_str(), FALSE) || !MoveFileExW(neu.c_str(), nach.c_str(), MOVEFILE_REPLACE_EXISTING | MOVEFILE_WRITE_THROUGH)) return false;
        if (auto s = ordner / L"schraenke.csv"; std::filesystem::exists(s, e)) CopyFileW(s.c_str(), (sicherung / (std::wstring(L"schraenke_") + tag + L".csv")).c_str(), FALSE);
        for (auto& [n, x] : nebenbei) if (auto s = ordner / (std::wstring(n) + x); heil(s)) CopyFileW(s.c_str(), (sicherung / (std::wstring(n) + L"_" + tag + x)).c_str(), FALSE);
        return true;
    }
    // Fehlt funde.csv oder ist sie kaputt, kommt die neueste Kopie zurueck. Die kaputte Datei bleibt daneben liegen.
    void holeZurueck() {
        zurueckgeholt = false; if (sicherung.empty()) return;
        if (std::error_code e1; !std::filesystem::exists(einstellung(), e1)) return; // frisch entpackt: leer anfangen, keine alten Kopien vom selben PC holen
        const bool gut = zeilen(datei()) >= 0; if (std::error_code e1; (gut || std::filesystem::exists(einstellung(), e1)) && !heil(einstellung())) if (auto o = neuesteSicherung(L"einstellungen_"); !o.empty()) CopyFileW(o.c_str(), einstellung().c_str(), FALSE);
        for (auto& [n, x] : nebenbei) if (const auto s = ordner / (std::wstring(n) + x); GetFileAttributesW(s.c_str()) != INVALID_FILE_ATTRIBUTES ? !heil(s) : !gut) if (auto o = neuesteSicherung((std::wstring(n) + L"_").c_str()); !o.empty()) { std::error_code e; std::filesystem::create_directories(ordner, e); CopyFileW(o.c_str(), s.c_str(), FALSE); } // selbst geloescht bleibt geloescht
        if (gut) return; auto k = neuesteSicherung(L"funde_"); if (k.empty()) return;
        std::error_code e; std::filesystem::create_directories(ordner, e);
        if (std::filesystem::exists(datei(), e)) { if (!MoveFileExW(datei().c_str(), (ordner / L"funde_kaputt.csv").c_str(), MOVEFILE_REPLACE_EXISTING)) return; }
        zurueckgeholt = CopyFileW(k.c_str(), datei().c_str(), TRUE) != 0;
        if (auto o = neuesteSicherung(L"einstellungen_"); !o.empty()) CopyFileW(o.c_str(), einstellung().c_str(), TRUE); // nur, wenn sie auch fehlen
    }
    // Vorhanden, aber von einem anderen Programm gesperrt: dann nicht leer starten und spaeter ueberschreiben.
    bool gesperrt() const { std::error_code e; return std::filesystem::exists(datei(), e) && !std::ifstream(datei(), std::ios::binary); }

    // In Excel gespeichert: Umlaute sind dann kein UTF-8 mehr, und aus der Kennung wird "1,798E+12". Der Zeitpunkt steht noch daneben.
    static std::wstring ausDatei(const std::string& s) { const UINT cp = s.empty() || MultiByteToWideChar(CP_UTF8, MB_ERR_INVALID_CHARS, s.data(), (int)s.size(), nullptr, 0) ? CP_UTF8 : CP_ACP; const int n = MultiByteToWideChar(cp, 0, s.data(), (int)s.size(), nullptr, 0); std::wstring r(n, 0); MultiByteToWideChar(cp, 0, s.data(), (int)s.size(), r.data(), n); return r; }
    static Zeit zeitAus(const std::wstring& t) {
        int d = 0, m = 0, j = 0, h = 0, n = 0, s = 0; if (swscanf_s(t.c_str(), L"%d.%d.%d %d:%d:%d", &d, &m, &j, &h, &n, &s) < 5) return 0; SYSTEMTIME l{ (WORD)j, (WORD)m, 0, (WORD)d, (WORD)h, (WORD)n, (WORD)s }, u; FILETIME ft;
        if (j < 2010 || j > 2100 || !TzSpecificLocalTimeToSystemTime(nullptr, &l, &u) || !SystemTimeToFileTime(&u, &ft)) return 0; ULARGE_INTEGER q; q.LowPart = ft.dwLowDateTime; q.HighPart = ft.dwHighDateTime; return (Zeit)(q.QuadPart / 10000ULL) - 11644473600000LL;
    }

    void lade() {
        holeZurueck();
        liste.clear(); std::set<Zeit> ids;
        std::ifstream f(datei(), std::ios::binary);
        std::string z;
        while (std::getline(f, z)) {
            auto w = trim(ausDatei(z));
            std::vector<std::wstring> t;
            std::wstringstream ss(w);
            for (std::wstring x; std::getline(ss, x, L';');) t.push_back(x);
            if (t.size() < 4 || t[0].empty() || !iswdigit(t[0][0])) continue;
            Suche s;
            s.id = _wtoi64(t[0].c_str()); if (s.id < 1000000000000LL && t[0].find(L'E') != t[0].npos) if (const Zeit q = zeitAus(t[1])) { s.id = q; while (ids.count(s.id)) s.id++; } ids.insert(s.id);
            s.ort = t[2];
            s.erg = t[3] == L"Fund" ? Erg::Fund : t[3] == L"Müll" ? Erg::Muell : t[3] == L"Nichts" ? Erg::Nichts : Erg::Unklar;
            if (t.size() > 4) s.item = t[4];
            if (t.size() > 5) s.zone = t[5];
            Ort3 p; if (t.size() > 6 && swscanf_s(t[6].c_str(), L"%lf %lf %lf", &p.x, &p.y, &p.z) == 3 && aufKarte(p)) s.pos = p;
            if (t.size() > 7) s.karte = t[7];
            if (t.size() > 8) s.blick = strahlAus(t[8]);
            liste.push_back(s);
        }
        // Fruehere Fassungen haben hier ganze Meldungen als Namen gespeichert.
        for (auto& s : liste) if (auto n = deuteBesitz(s.item); !n.empty()) s.item = n;
        // "schlagring" und "Schlagring" sind dasselbe Item.
        std::map<std::wstring, std::wstring> form;
        for (auto& s : liste) if (!s.item.empty()) { s.item = einheitlich(s.item); s.item = form.try_emplace(norm(s.item), gross(s.item)).first->second; }
        waffen.clear(); zoneJetzt.clear(); lehren.clear(); optionen.clear();
        std::ifstream g(einstellung(), std::ios::binary);
        while (std::getline(g, z)) {
            auto w = trim(weit(z));
            if (w.rfind(L"waffe=", 0) == 0) { auto n = gross(einheitlich(w.substr(6))); if (keycard(n)) continue; auto i = form.find(norm(n)); waffen.insert(i == form.end() ? n : i->second); }
            if (w.rfind(L"zone=", 0) == 0) zoneJetzt = w.substr(5);
            if (w.rfind(L"opt.", 0) == 0) if (auto i = w.find(L'='); i != w.npos) optionen[w.substr(4, i - 4)] = _wtoi(w.c_str() + i + 1);
            if (w.rfind(L"raum=", 0) == 0) { // raum=Zone|Karte|x y z
                auto a = w.find(L'|'), b = w.rfind(L'|'); Lehre l;
                if (a != w.npos && b > a && swscanf_s(w.c_str() + b + 1, L"%lf %lf %lf", &l.pos.x, &l.pos.y, &l.pos.z) == 3 && aufKarte(l.pos)) { l.zone = w.substr(5, a - 5); l.karte = w.substr(a + 1, b - a - 1); lehren.push_back(l); }
            }
        }
        // Fruehere Fassungen haben Werkzeuge als Waffe gemerkt. Nur einmal aufraeumen, danach gilt, was man selbst anklickt.
        int& stand = optionen[L"werkzeug"]; if (stand < 1) std::erase_if(waffen, [](const std::wstring& n) { return werkzeug(n); });
        auto dazu = [&](const wchar_t* n) { auto i = form.find(norm(n)); waffen.insert(i == form.end() ? n : i->second); };
        if (stand < 2) dazu(L"Machete"); if (stand < 3) dazu(L"Vorschlaghammer"); stand = 3;
    }
    // Erst in eine Nebendatei, dann tauschen: so geht bei einem Absturz nichts verloren.
    bool speichere() const {
        std::error_code e;
        std::filesystem::create_directories(ordner, e);
        auto neu = ordner / L"funde.neu";
        {
            std::ofstream f(neu, std::ios::binary | std::ios::trunc);
            f << "\xEF\xBB\xBF" << "Kennung;Zeit;Ort;Ergebnis;Item;Zone;Position;Karte;Blick\r\n";
            for (auto& s : liste) {
                f << s.id << ';' << utf8(zeitText(s.id, true)) << ';' << utf8(sauber(s.ort)) << ';' << utf8(ergText(s.erg)) << ';' << utf8(sauber(s.item)) << ';' << utf8(sauber(s.zone)) << ';';
                if (s.pos) { char b[80]; sprintf_s(b, "%.0f %.0f %.0f", s.pos->x, s.pos->y, s.pos->z); f << b; }
                f << ';' << utf8(sauber(s.karte)) << ';' << (s.blick ? utf8(strahlText(*s.blick)) : "") << "\r\n";
            }
            f.flush(); if (!f) return false; // eine volle Platte faellt erst beim letzten Stueck auf
        }
        {
            const auto e1 = ordner / L"einstellungen.neu"; std::ofstream g(e1, std::ios::binary | std::ios::trunc); // auch hier erst nebenan, damit Design und Schalter nie halb geschrieben sind
            if (!zoneJetzt.empty()) g << "zone=" << utf8(sauber(zoneJetzt)) << "\r\n";
            for (auto& l : lehren) { char b[80]; sprintf_s(b, "%.0f %.0f %.0f", l.pos.x, l.pos.y, l.pos.z); auto z = sauber(l.zone); std::replace(z.begin(), z.end(), L'|', L'/'); g << "raum=" << utf8(z) << '|' << utf8(l.karte) << '|' << b << "\r\n"; }
            for (auto& [k, v] : optionen) g << "opt." << utf8(k) << '=' << v << "\r\n";
            for (auto& w : waffen) g << "waffe=" << utf8(sauber(w)) << "\r\n";
            g.flush(); if (!g) return false; g.close(); if (!MoveFileExW(e1.c_str(), einstellung().c_str(), MOVEFILE_REPLACE_EXISTING | MOVEFILE_WRITE_THROUGH)) return false;
        }
        if (!MoveFileExW(neu.c_str(), datei().c_str(), MOVEFILE_REPLACE_EXISTING | MOVEFILE_WRITE_THROUGH)) return false;
        gesichert = sichere(); return true;
    }
    Suche* finde(Zeit id) {
        for (auto& s : liste) if (s.id == id) return &s;
        return nullptr;
    }
    // Zone der naechsten schon eingelernten Stelle. Eng gehalten, damit besondere Raeume (Schießstand)
    // nicht still die Zone von nebenan bekommen. Lieber einmal mehr fragen.
    static constexpr double umkreis = 200;
    std::wstring zoneBei(const Ort3& p) const {
        const Suche* best = nullptr; double bd = umkreis;
        for (auto& s : liste) if (s.pos && !s.zone.empty() && !s.ohneZone()) {
            double d = weg(*s.pos, p);
            if (d < bd || (best && std::abs(d - bd) < 1)) { bd = d; best = &s; }
        }
        return best ? best->zone : L"";
    }
    // Zone fuer eine neue Suche: von Hand gewaehlt > wiedererkannt > nachfragen.
    std::wstring zoneFuer(const std::optional<Ort3>& p) const {
        if (!zoneJetzt.empty()) return zoneJetzt;
        if (p) if (auto z = zoneBei(*p); !z.empty()) return z;
        return L"?";
    }
    // Setzt die Zone und klaert alle offenen Suchen an derselben Stelle gleich mit.
    void setzeZone(Zeit id, const std::wstring& zone) {
        auto* s = finde(id); if (!s) return;
        auto alt = s->zone; s->zone = zone;
        if (!s->pos) return;
        for (auto& a : liste) if (a.pos) {
            double d = weg(*a.pos, *s->pos);
            // Offene Suchen daneben mitklaeren. Bei einer Korrektur denselben Schrank ueberall berichtigen.
            if ((a.ohneZone() && d < umkreis) || (a.ort == s->ort && a.zone == alt && d < 150)) a.zone = zone;
        }
    }
    std::vector<std::wstring> zonen() const {
        std::vector<std::wstring> v{ L"D-Trakt", L"LCZ", L"HCZ", L"EZ", L"Schießstand", L"Red Room", L"Oberfläche" }; // EZ = Entrance Zone. Besondere Raeume zaehlen extra.
        auto dazu = [&](const std::wstring& z) { if (!z.empty() && z != L"?" && std::find(v.begin(), v.end(), z) == v.end()) v.push_back(z); };
        for (auto& s : liste) dazu(s.zone);
        for (auto& l : lehren) dazu(l.zone);
        dazu(zoneJetzt);
        return v;
    }
    // Name vom Schild oder aus dem Aufheben-Kasten. sicher = Kasten, dessen Schreibweise gewinnt.
    bool benenne(Zeit id, const std::wstring& name, bool waffe, bool sicher) {
        auto* s = finde(id);
        if (!s || s->erg != Erg::Fund || !(s->item.empty() || gleicherName(s->item, name))) return false; // Eintrag von Hand geaendert
        std::wstring n = gross(sicher ? name : bekannt(name));
        if (sicher) for (auto& a : liste) if (norm(a.item) == norm(n) && a.item != n) {
            if (waffen.erase(a.item)) waffen.insert(n);
            a.item = n;
        }
        bool war = waffen.count(s->item) > 0;
        s->item = n;
        if ((waffe && !keineWaffe(n)) || war || immerWaffe(n)) waffen.insert(n);
        return true;
    }
    // Der Clip hat denselben Fund oefter und besser gelesen: ersetzt, was vorher nur kurz zu sehen war.
    bool verbessere(Zeit id, const std::wstring& name, bool waffe) {
        auto* s = finde(id); if (!s || s->erg != Erg::Fund || s->item.empty() || s->item == name) return false; const auto alt = s->item; s->item = gross(name);
        bool noch = false; for (auto& a : liste) noch |= a.item == alt; if (!noch) waffen.erase(alt); if ((waffe && !keineWaffe(name)) || immerWaffe(name)) waffen.insert(s->item); return true;
    }
    std::wstring bekannt(const std::wstring& roh) const {
        const auto item = einheitlich(roh); for (auto& s : liste) if (!s.item.empty() && norm(s.item) == norm(item) && gleicherName(s.item, item)) return s.item;
        if (buchName(item) || std::find(serverNamen().begin(), serverNamen().end(), item) != serverNamen().end()) return item; // steht genau so in der Liste: "H&K G36K" ist nicht die "H&K G36C" von gestern
        for (auto& s : liste) if (!s.item.empty() && gleicherName(s.item, item)) return s.item;
        return item;
    }

    Zeit neu(std::wstring ort, Erg e, std::wstring item, Zeit t, std::wstring zone = L"", std::optional<Ort3> pos = {}) {
        for (auto& s : liste) if (gleicherName(s.ort, ort)) { ort = s.ort; break; } // bekannte Schreibweise
        if (!item.empty()) item = bekannt(item);
        while (finde(t)) t++;
        liste.push_back({ t, ort, e, item, zone, pos });
        return t;
    }

    static std::wstring ergText(Erg e) {
        return e == Erg::Fund ? L"Fund" : e == Erg::Muell ? L"Müll" : e == Erg::Nichts ? L"Nichts" : L"Unklar";
    }
    static std::wstring zeitText(Zeit ms, bool lang) {
        ULARGE_INTEGER u; u.QuadPart = (ULONGLONG)(ms + 11644473600000LL) * 10000ULL;
        FILETIME ft{ u.LowPart, u.HighPart }; SYSTEMTIME a, l;
        FileTimeToSystemTime(&ft, &a);
        SystemTimeToTzSpecificLocalTime(nullptr, &a, &l);
        wchar_t b[40];
        if (lang) swprintf_s(b, L"%02d.%02d.%04d %02d:%02d:%02d", l.wDay, l.wMonth, l.wYear, l.wHour, l.wMinute, l.wSecond);
        else swprintf_s(b, L"%02d.%02d. %02d:%02d", l.wDay, l.wMonth, l.wHour, l.wMinute);
        return b;
    }
    static Zeit jetzt() {
        FILETIME ft; GetSystemTimeAsFileTime(&ft);
        ULARGE_INTEGER u; u.LowPart = ft.dwLowDateTime; u.HighPart = ft.dwHighDateTime;
        return (Zeit)(u.QuadPart / 10000ULL) - 11644473600000LL;
    }
private:
    static std::wstring sauber(std::wstring s) {
        for (auto& c : s) if (c == L';' || c == L'\n' || c == L'\r') c = L',';
        return s;
    }
};
