// Wie lange andere SCPs schon im Job sind, abgelesen vom Scoreboard. Dazu das Protokoll der Codes und der Breach-Erlaubnis.
#pragma once
#include "breach.h"

struct BrettZeile { std::wstring nr, name; bool operator==(const BrettZeile&) const = default; }; // nur SCPs, die breachen koennen. Andere Spieler werden nicht gelesen.
struct Brett { std::vector<BrettZeile> scps; bool ganz = false; std::vector<std::wstring> afk; bool operator==(const Brett&) const = default; }; // afk = Namen aus grauen SCP-Zeilen, in denen gerade "AFK" steht. // ganz = nach Beruf sortiert und der SCP-Teil war komplett zu sehen

// Nur Nummern, die es auf dem Server gibt. Eine verlesene Ziffer wird geradegezogen, wenn es eindeutig ist.
inline std::wstring scpBekannt(const std::wstring& beruf) {
    const auto n = scpNummer(beruf); if (n.empty() || scpBreacht(n) >= 0) return n; std::wstring best; int wie = 0;
    for (auto* s : { L"096", L"173", L"1048", L"049", L"682", L"106", L"3199", L"035", L"966", L"939", L"457", L"999", L"131", L"4287", L"527", L"066", L"662", L"343" }) if (abstand(n, s) == 1) { best = s; wie++; }
    return wie == 1 ? best : L"";
}
// Sieht nach einem SCP aus, aber die Nummer ist nicht sicher zu lesen. Dann darf keiner als weg gelten.
inline bool scpUnklar(const std::wstring& beruf) {
    if (!scpBekannt(beruf).empty()) return false; if (const auto n = scpNummer(beruf); !n.empty()) { for (auto* s : { L"096", L"173", L"1048", L"049", L"682", L"106", L"3199", L"035", L"966", L"939", L"457" }) if (abstand(n, s) <= 1) return true; return false; }
    std::wstring t; int z = 0; for (wchar_t c : beruf) if (iswalnum(c)) { t += (wchar_t)towupper(c); z += iswdigit(c) != 0; } return z && t.size() >= 4 && t.size() <= 8 && (!t.compare(0, 3, L"SCP") || !t.compare(0, 3, L"5CP"));
}
inline int scpPlaetze(const std::wstring& nr) { return nr == L"966" || nr == L"939" ? 2 : 1; }
// Sortiert nach Beruf oder Kategorie stehen alle SCPs zusammen. Komplett ist der Teil, wenn davor und danach andere Berufe zu sehen sind.
// kurz = die Liste fuellt das Feld nicht, also ist ohnehin alles zu sehen.
inline bool brettGanz(const std::vector<std::wstring>& berufe, const std::wstring& sortierung, bool kurz) {
    if (berufe.empty()) return false; if (kurz) return true; const bool nachBeruf = enthaelt(norm(sortierung), L"beruf", 1); if (!nachBeruf && !enthaelt(norm(sortierung), L"kategorie", 2)) return false; bool vor = false, nach = false, scp = false;
    for (auto& b : berufe) { if (!scpNummer(b).empty()) { if (nach && !nachBeruf) return false; scp = true; continue; } std::wstring n; for (wchar_t c : norm(b)) if (iswalnum(c)) n += c; if (n.size() < 3 || n == L"afk") continue; /* wer AFK ist, sagt nichts ueber die Sortierung */ (nachBeruf ? n < L"scp" : !scp) ? vor = true : nach = true; } return vor && nach && (scp || nachBeruf);
}
// "Max ist nun SCP-049." Name und Nummer, wenn die Zeile so aussieht.
inline std::optional<BrettZeile> deuteWechsel(const std::wstring& zeile) {
    const size_t i = zeile.find(L" ist nun "); if (i == zeile.npos || !i) return {}; auto r = trim(zeile.substr(i + 9)); while (!r.empty() && (r.back() == L'.' || r.back() == L'!')) r.pop_back(); const auto n = scpBekannt(r); if (scpBreacht(n) != 1) return {};
    auto w = trim(zeile.substr(0, i)); if (auto k = w.rfind(L"] "); k != w.npos) w = trim(w.substr(k + 2)); if (w.empty() || w.size() > 60 || w.find(L':') != w.npos) return {}; return BrettZeile{ n, w }; // mit Doppelpunkt hat das ein Spieler geschrieben
}

enum class Anfang { Mindestens, Etwa, Genau };
struct AndererScp { std::wstring nr, name; Zeit seit = 0, aktiv = 0, gesehen = 0; Anfang wie = Anfang::Mindestens; int fehlt = 0, anders = 0; Zeit wegSeit = 0; bool operator==(const AndererScp&) const = default; };
struct AndereScps {
    std::vector<AndererScp> v; Zeit stand = 0, ganzZeit = 0; // ganzZeit = wann die Liste zuletzt komplett zu sehen war
    static constexpr Zeit nah = 3 * 60000, zurueck = 10 * 60000;
    // Zeit laeuft weiter, bei Code Red nicht.
    void takt(Zeit t, bool rot) { const Zeit d = stand && t > stand ? t - stand : 0; stand = std::max(stand, t); if (!rot) for (auto& a : v) a.aktiv += d; std::erase_if(v, [&](auto& a) { return a.wegSeit && t - a.wegSeit > zurueck; }); }
    static bool selber(const std::wstring& a, const std::wstring& b) { if (a.empty() || b.empty() || gleicherName(a, b)) return true; const auto x = norm(a), y = norm(b); return std::min(x.size(), y.size()) >= 4 && (x.find(y) != x.npos || y.find(x) != y.npos || abstand(x, y) * 4 <= (int)std::max(x.size(), y.size())); }
    AndererScp* finde(const std::wstring& nr, const std::wstring& name) { for (auto& a : v) if (a.nr == nr && selber(a.name, name)) return &a; return nullptr; }
    void anfangen(const BrettZeile& z, Zeit t, Anfang wie, Zeit frueher, bool rot) {
        while ((int)std::count_if(v.begin(), v.end(), [&](auto& a) { return a.nr == z.nr; }) >= scpPlaetze(z.nr)) { auto w = v.end(); for (auto a = v.begin(); a != v.end(); ++a) if (a->nr == z.nr && (w == v.end() || (a->wegSeit ? 0 : a->gesehen) < (w->wegSeit ? 0 : w->gesehen))) w = a; v.erase(w); } // mehr Plaetze gibt es nicht, also ist der alte weg
        AndererScp a; a.nr = z.nr; a.name = z.name; a.seit = t - frueher; a.aktiv = rot ? 0 : frueher; a.gesehen = t; a.wie = wie; v.push_back(a); std::sort(v.begin(), v.end(), [](auto& x, auto& y) { return x.nr != y.nr ? x.nr < y.nr : x.seit < y.seit; });
    }
    // Ein Blick aufs Scoreboard. true = es hat sich etwas geaendert.
    bool sieh(const Brett& b, Zeit t, bool rot) {
        takt(t, rot); const auto vor = v; std::vector<BrettZeile> neu;
        // Jeder Eintrag passt nur zu einer Zeile. Erst der genau gleiche Name, dann der aehnliche, zuletzt der nicht gelesene.
        std::vector<char> weg1(v.size()), fertig(b.scps.size()); auto da = [&](size_t i) { auto& a = v[i]; weg1[i] = 1; a.gesehen = t; a.fehlt = a.anders = 0; a.wegSeit = 0; };
        for (int stufe = 0; stufe < 3; stufe++) for (size_t q = 0; q < b.scps.size(); q++) { auto& z = b.scps[q]; if (!fertig[q]) for (size_t i = 0; i < v.size(); i++) if (!weg1[i] && v[i].nr == z.nr && (stufe == 0 ? v[i].name == z.name : stufe == 1 ? !z.name.empty() && !v[i].name.empty() && selber(v[i].name, z.name) : selber(v[i].name, z.name))) { da(i); if (v[i].name.empty()) v[i].name = z.name; fertig[q] = 1; break; } }
        for (size_t q = 0; q < b.scps.size(); q++) if (!fertig[q] && scpBreacht(b.scps[q].nr) == 1) neu.push_back(b.scps[q]);
        bool ganz = b.ganz; for (auto& n : b.afk) { if (n.empty()) ganz = false; else for (size_t i = 0; i < v.size(); i++) if (!weg1[i] && !v[i].name.empty() && selber(v[i].name, n)) { da(i); break; } } // AFK ist nicht weg
        // Alle Plaetze belegt, aber ein anderer Name: erst beim zweiten Mal glauben, vielleicht war er nur verlesen.
        std::erase_if(neu, [&](auto& z) { AndererScp* o = nullptr; int n = 0; for (auto& a : v) if (a.nr == z.nr) { n++; if (a.gesehen != t && !a.wegSeit) o = &a; } if (n < scpPlaetze(z.nr) || !o || ++o->anders >= 2) return false; o->gesehen = t; o->fehlt = 0; return true; });
        // War die Liste eben noch komplett und ohne ihn, ist der Anfang bekannt. Sonst sind es mindestens so viele Minuten.
        const Zeit luecke = ganzZeit ? t - ganzZeit : 0; for (auto& z : neu) { const bool etwa = ganzZeit && luecke <= nah; anfangen(z, t, etwa ? Anfang::Etwa : Anfang::Mindestens, etwa ? luecke / 2 : 0, rot); }
        if (ganz) { for (auto& a : v) if (a.gesehen != t && ++a.fehlt >= 2 && !a.wegSeit) a.wegSeit = t; ganzZeit = t; }
        return vor.size() != v.size() || !std::equal(v.begin(), v.end(), vor.begin(), [](auto& x, auto& y) { return x.nr == y.nr && x.seit == y.seit && !x.wegSeit == !y.wegSeit; });
    }
    bool wechsel(const BrettZeile& z, Zeit t, bool rot) { takt(t, rot); if (auto* a = finde(z.nr, z.name); a && a->wie == Anfang::Genau && t - a->seit < 30000) return false; std::erase_if(v, [&](auto& a) { return a.nr == z.nr && selber(a.name, z.name); }); anfangen(z, t, Anfang::Genau, 0, rot); return true; }
    // Welcher Eintrag man selber ist, wenn man gerade dieses SCP spielt. Bei zwei Plaetzen der, der am ehesten zum eigenen Anfang passt.
    const AndererScp* eigener(const std::wstring& nr, Zeit seit, bool genau) const { const AndererScp* r = nullptr; for (auto& a : v) if (a.nr == nr && !a.wegSeit && !(genau && scpPlaetze(nr) > 1 && a.seit < seit - 2 * 60000) && (!r || std::abs(a.seit - seit) < std::abs(r->seit - seit))) r = &a; return r; }
    // Der eigene Beruf hat gewechselt: der eigene Eintrag muss weg, bei nur einem Platz jeder mit dieser Nummer.
    void ohne(const std::wstring& nr, Zeit seit, bool genau) { if (scpPlaetze(nr) == 1) std::erase_if(v, [&](auto& a) { return a.nr == nr; }); else if (auto* e = eigener(nr, seit, genau)) v.erase(v.begin() + (e - v.data())); }
    void versetze(Zeit d) { for (auto* z : { &stand, &ganzZeit }) if (*z) *z += d; for (auto& a : v) for (auto* z : { &a.seit, &a.gesehen, &a.wegSeit }) if (*z) *z += d; }
    void leere() { v.clear(); ganzZeit = 0; }
    std::string text() const { std::string s = std::to_string(stand) + ";" + std::to_string(ganzZeit) + "\r\n"; for (auto& a : v) { auto n = a.name; for (auto& c : n) if (c == L';' || c < 32) c = L' '; s += utf8(a.nr) + ";" + std::to_string(a.seit) + ";" + std::to_string(a.aktiv) + ";" + std::to_string(a.gesehen) + ";" + std::to_string((int)a.wie) + ";" + std::to_string(a.wegSeit) + ";" + utf8(n) + "\r\n"; } return s; }
    bool lies(std::istream& f, Zeit t) {
        std::string z; AndereScps n; if (!std::getline(f, z) || sscanf_s(z.c_str(), "%lld;%lld", &n.stand, &n.ganzZeit) != 2 || t < n.stand || t - n.stand > 15 * 60000LL) return false; if (n.ganzZeit > n.stand) n.ganzZeit = 0;
        while (std::getline(f, z)) { AndererScp a; char nr[16]{}; int w = 0, p = 0; if (sscanf_s(z.c_str(), "%15[0-9];%lld;%lld;%lld;%d;%lld;%n", nr, (unsigned)sizeof nr, &a.seit, &a.aktiv, &a.gesehen, &w, &a.wegSeit, &p) != 6 || !p || a.aktiv < 0 || a.seit > n.stand || a.aktiv > n.stand - a.seit + 1000 || a.wegSeit > n.stand || w < 0 || w > 2) continue; a.nr = weit(nr); a.wie = (Anfang)w; a.name = trim(weit(z.substr(p))); if (scpBreacht(a.nr) == 1 && std::count_if(n.v.begin(), n.v.end(), [&](auto& q) { return q.nr == a.nr; }) < scpPlaetze(a.nr)) n.v.push_back(a); }
        *this = n; return true;
    }
};

// ---------- Protokoll der Codes ----------
struct CodePhase { Code c = Code::Unbekannt; Zeit von = 0, bis = 0, gesehen = 0; bool anfang = false, ende = false; }; // gesehen = so lange stand es wirklich auf dem Bildschirm, anfang/ende = Wechsel miterlebt
struct CodeZahlen { int mal = 0, ganze = 0; Zeit zeit = 0, laengste = 0, summe = 0; Zeit schnitt() const { return ganze ? summe / ganze : 0; } };
class CodeBuch {
public:
    std::vector<CodePhase> alt; CodePhase jetzt; static constexpr Zeit dicht = 15000, pause = 10 * 60000;
    // Jede Ablesung. Rueckgabe: eine Phase ist fertig und muss gespeichert werden.
    std::optional<CodePhase> lies(Code c, Zeit t) {
        if (c == Code::Unbekannt) return {}; if (jetzt.c == Code::Unbekannt) { jetzt = { c, t, t }; return {}; } const Zeit d = t - jetzt.bis; if (d < 0) return {};
        if (c == jetzt.c && d <= pause) { if (d <= dicht) jetzt.gesehen += d; jetzt.bis = t; return {}; }
        const bool nahtlos = d <= dicht && c != jetzt.c; if (nahtlos) { jetzt.gesehen += d; jetzt.bis = t; jetzt.ende = true; } const auto f = jetzt; alt.push_back(f); jetzt = { c, t, t, 0, nahtlos }; return f;
    }
    // Der letzte bekannte Code, hoechstens eine halbe Stunde alt. Auch nach einem Neustart, wenn die laufende Phase schon abgelegt ist.
    Code zuletzt(Zeit t) const { const bool l = jetzt.c != Code::Unbekannt; if (!l && (alt.empty() || alt.back().ende)) return Code::Unbekannt; const auto& p = l ? jetzt : alt.back(); return t - p.bis < 30 * 60000 ? p.c : Code::Unbekannt; }
    void versetze(Zeit d) { if (jetzt.c != Code::Unbekannt) { jetzt.von += d; jetzt.bis += d; } }
    CodeZahlen zahlen(Code c, Zeit ab) const {
        CodeZahlen r; auto dazu = [&](const CodePhase& p) { if (p.c != c || p.bis < ab) return; r.mal++; r.zeit += p.gesehen; if (p.anfang && p.ende) { const Zeit d = p.bis - p.von; r.ganze++; r.summe += d; r.laengste = std::max(r.laengste, d); } };
        for (auto& p : alt) dazu(p); dazu(jetzt); return r;
    }
    static std::string zeile(const CodePhase& p) { static const char* n[] = { "", "Green", "Yellow", "Red" }; char b[160]; sprintf_s(b, "%lld;%lld;%s;%lld;%d;%d", p.von, p.bis, n[(int)p.c], p.gesehen, p.anfang, p.ende); return b; }
    static std::optional<CodePhase> aus(const std::string& z) {
        CodePhase p; char n[12]{}; int a = 0, e = 0; if (sscanf_s(z.c_str(), "%lld;%lld;%11[A-Za-z];%lld;%d;%d", &p.von, &p.bis, n, (unsigned)sizeof n, &p.gesehen, &a, &e) != 6 || p.bis < p.von || p.von <= 0 || p.gesehen < 0) return {};
        const std::string s = n; p.c = s == "Green" ? Code::Gruen : s == "Yellow" ? Code::Gelb : s == "Red" ? Code::Rot : Code::Unbekannt; if (p.c == Code::Unbekannt) return {}; p.anfang = a; p.ende = e; return p;
    }
    // Fertige Phasen werden nur angehaengt, die laufende steht in einer eigenen kleinen Datei.
    void lade(const std::filesystem::path& o, Zeit t) {
        alt.clear(); jetzt = {}; std::string z; { std::ifstream f(o / L"codes.csv", std::ios::binary); while (std::getline(f, z)) if (auto p = aus(z)) alt.push_back(*p); }
        { std::ifstream f(o / L"codes_laufend.txt", std::ios::binary); if (!std::getline(f, z)) return; } auto p = aus(z); if (!p || (!alt.empty() && p->von <= alt.back().von)) return; if (t >= p->bis && t - p->bis <= pause) jetzt = *p; else { alt.push_back(*p); haenge(o, *p); }
    }
    static void haenge(const std::filesystem::path& o, const CodePhase& p) { std::error_code e; const auto d = o / L"codes.csv"; const bool neu = !std::filesystem::exists(d, e); std::ofstream f(d, std::ios::binary | std::ios::app); if (neu) f << "von;bis;code;gesehen_ms;anfang;ende\r\n"; f << zeile(p) + "\r\n"; }
    void merke(const std::filesystem::path& o) const { if (jetzt.c == Code::Unbekannt) return; std::ofstream f(o / L"codes_laufend.txt", std::ios::binary | std::ios::trunc); f << zeile(jetzt); }
};
// ---------- Wann die Breach-Erlaubnis wirklich kam ----------
struct Erlaubnis { Zeit t = 0, aktiv = 0, ganz = 0; std::wstring nr; bool genau = false; }; // aktiv = ohne Code Red
class ErlaubnisBuch {
public:
    std::vector<Erlaubnis> v;
    void lade(const std::filesystem::path& o) { v.clear(); std::ifstream f(o / L"breach_zeiten.csv", std::ios::binary); std::string z; while (std::getline(f, z)) { Erlaubnis e; char n[16]{}; int g = 0; if (sscanf_s(z.c_str(), "%lld;%15[0-9];%lld;%lld;%d", &e.t, n, (unsigned)sizeof n, &e.aktiv, &e.ganz, &g) == 5 && e.t > 0 && e.aktiv >= 0) { e.nr = weit(n); e.genau = g; v.push_back(e); } } }
    void dazu(const std::filesystem::path& o, const Erlaubnis& e) { v.push_back(e); std::error_code x; const auto d = o / L"breach_zeiten.csv"; const bool neu = !std::filesystem::exists(d, x); std::ofstream f(d, std::ios::binary | std::ios::app); if (neu) f << "zeit;scp;ohne_code_red_ms;im_job_ms;anfang_gesehen\r\n"; char b[160]; sprintf_s(b, "%lld;%s;%lld;%lld;%d\r\n", e.t, utf8(e.nr).c_str(), e.aktiv, e.ganz, e.genau); f << b; }
    // Mittlerer Wert aus allen, bei denen der Anfang bekannt ist. 0 = noch keine.
    Zeit mitte() const { std::vector<Zeit> w; for (auto& e : v) if (e.genau) w.push_back(e.aktiv); if (w.empty()) return 0; std::sort(w.begin(), w.end()); return w[w.size() / 2]; }
    int genaue() const { return (int)std::count_if(v.begin(), v.end(), [](auto& e) { return e.genau; }); }
};
