// Wunsch-Item: welches Ding man gerade sucht und wie gut die Chance darauf in jeder Art Behaelter ist. Dazu die Auswahl fuer "Bald wieder frei". Nur Rechnung, kein Fenster.
#pragma once
#include "navi.h"

namespace wunsch {
// Im Buch steht manches in zwei Schreibweisen: "25% Ruestung" und "Ruestung 25%". Die Zahl vorn kommt nach hinten.
inline std::wstring glatt(const std::wstring& s) { size_t i = 0; while (i < s.size() && iswdigit(s[i])) i++; if (!i || i >= s.size() || s[i] != L'%') return s; const auto rest = trim(s.substr(i + 1)); return rest.empty() ? s : rest + L" " + s.substr(0, i + 1); }
inline bool gleich(const std::wstring& a, const std::wstring& b) { return a == b || (!(buchName(a) && buchName(b)) && gleicherName(glatt(a), glatt(b))); } // zwei Namen, die es beide wirklich gibt, sind zwei Dinge (Aufsatz-Kiste, Aufsaetzekiste)

struct Zahl { int k = 0, n = 0; double p = 0; }; // k = so oft lag es drin, n = Suchen in dieser Art, p = vorsichtig gerechnete Chance
// Zaehlt einmal alle Suchen. Muell und "Nichts" sind Suchen ohne das Item. Gerechnet wird je Art, nicht je Zone: bei so wenig Funden sagt die Zone nichts Sicheres (nachgerechnet an 453 echten Suchen).
class Zaehlung {
public:
    static constexpr double STARK = 8; // so viele gedachte Suchen mit der Durchschnitts-Chance kommen dazu. 8 sagte die echten Funde am besten voraus
    struct Art { std::wstring name; int k = 0, n = 0; }; std::map<std::wstring, Art> arten; int k = 0, n = 0;
    Zaehlung(const Quellen& v, const std::wstring& item) {
        std::unordered_map<std::wstring, bool> ist; v.jede([&](const Suche& s) { if (s.erg == Erg::Unklar) return; bool ja = false; if (s.erg == Erg::Fund && !s.item.empty()) { auto [i, neu] = ist.try_emplace(s.item, false); if (neu) i->second = gleich(s.item, item); ja = i->second; }
            auto& a = arten[norm(s.ort)]; if (a.name.empty()) a.name = s.ort; a.n++; a.k += ja; n++; k += ja; });
    }
    double grund() const { return (k + .5) / (n + 20.); } // Chance in irgendeinem Behaelter. Nie genau 0
    // Eine Art, die noch nie dran war, bekommt den Durchschnitt. Eine Art mit vielen Suchen ohne das Item faellt weit darunter.
    Zahl fuer(const std::wstring& ort) const { auto i = arten.find(norm(ort)); const int k1 = i == arten.end() ? 0 : i->second.k, n1 = i == arten.end() ? 0 : i->second.n; return { k1, n1, (k1 + STARK * grund()) / (n1 + STARK) }; }
    // Manches Schild sieht aus wie ein Behaelter, laesst sich aber nicht durchsuchen (Filter). Wer schon etwas gesammelt hat, bekommt nur Arten, die er durchsucht hat oder bei denen er eine Sperrzeit gelesen hat.
    bool echt(const std::wstring& ort, const Sperren& s) const { const auto o = norm(ort); return n < 20 || arten.count(o) || s.art.count(o); }
    std::vector<std::pair<std::wstring, Zahl>> beste(size_t viele) const { std::vector<std::pair<std::wstring, Zahl>> v; for (auto& [o, a] : arten) if (a.k) v.push_back({ a.name, fuer(a.name) }); std::stable_sort(v.begin(), v.end(), [](auto& a, auto& b) { return a.second.p > b.second.p; }); if (v.size() > viele) v.resize(viele); return v; }
};

// Alle Namen zum Aussuchen: erst was man schon oft hatte, dann der Rest vom Server. Verlesene Einzelstuecke bleiben weg.
struct Name { std::wstring name; int k = 0; };
inline std::vector<Name> namen(const Quellen& v, const std::vector<std::wstring>& bekannt) {
    std::map<std::wstring, int> h; v.jede([&](const Suche& s) { if (s.erg == Erg::Fund && !s.item.empty()) h[s.item]++; }); std::vector<std::pair<int, std::wstring>> o; for (auto& [n, k] : h) o.push_back({ -k, n }); std::sort(o.begin(), o.end());
    std::vector<Name> r; std::vector<bool> sicher; for (auto& [k, n] : o) { const std::wstring* b = nullptr; for (auto& q : bekannt) if (q == n) { b = &q; break; } const std::wstring* mehr = nullptr; if (!b) for (auto& q : bekannt) if (gleich(q, n)) { if (q.starts_with(n) || n.starts_with(q)) mehr = &q; else { b = &q; break; } } const auto& name = b ? *b : n; /* "P226" und "P226 C": der eigene Name bleibt */ size_t i = 0; while (i < r.size() && !gleich(r[i].name, name)) i++; if (i == r.size()) { r.push_back({ name, 0 }); sicher.push_back(false); } r[i].k -= k; if (b || mehr) sicher[i] = true; }
    for (size_t i = r.size(); i-- > 0;) if (!sicher[i] && r[i].k < 2) { r.erase(r.begin() + i); sicher.erase(sicher.begin() + i); } std::stable_sort(r.begin(), r.end(), [](auto& a, auto& b) { return a.k > b.k; });
    const size_t eigene = r.size(); for (auto& q : bekannt) { bool da = false; for (size_t i = 0; i < r.size() && !da; i++) da = i < eigene ? gleich(r[i].name, q) : r[i].name == q; if (!da) r.push_back({ q, 0 }); } std::sort(r.begin() + eigene, r.end(), [](auto& a, auto& b) { return CompareStringEx(L"de-DE", LINGUISTIC_IGNORECASE | SORT_DIGITSASNUMBERS, a.name.c_str(), -1, b.name.c_str(), -1, nullptr, nullptr, 0) == CSTR_LESS_THAN; }); return r;
}
// Suchfeld: jedes getippte Wort muss vorkommen. "keycard 2" findet "Keycard - Level 2". Zahlen gelten genau, der Rest wie beim Lesen.
inline bool passt(const std::wstring& name, const std::wstring& frage) {
    const auto n = norm(name); std::wstringstream w(frage); bool eins = false; for (std::wstring t; w >> t;) { if (std::any_of(t.begin(), t.end(), [](wchar_t c) { return iswdigit(c) != 0; })) { auto kl = [](std::wstring s) { for (auto& c : s) c = (wchar_t)towlower(c); return s; }; if (kl(name).find(kl(t)) == std::wstring::npos) return false; } else { const auto q = norm(t); if (q.empty()) continue; if (n.find(q) == std::wstring::npos) return false; } eins = true; } return eins;
}

// Was gewaehlt ist. Bleibt in wunsch.txt, auch nach einem Neustart.
struct Merker {
    std::wstring item; bool vorher = true; // vorher = war der Wegweiser schon an, bevor der Wunsch kam
    bool an() const { return !item.empty(); }
    static std::wstring rein(std::wstring s) { for (auto& c : s) if (c < 32) c = L' '; s = trim(s); if (s.size() > 48) s = trim(s.substr(0, 48)); return s; }
    void lade(const std::filesystem::path& d) { item.clear(); vorher = true; std::ifstream f(d, std::ios::binary); std::string z; while (std::getline(f, z)) { while (!z.empty() && (z.back() == '\r' || z.back() == '\n')) z.pop_back(); if (z.starts_with("Item;")) item = rein(weit(z.substr(5))); else if (z == "Wegweiser;0") vorher = false; } }
    bool speichere(const std::filesystem::path& d) const { // erst daneben schreiben, dann tauschen
        auto t = d; t += L".neu"; { std::ofstream f(t, std::ios::binary | std::ios::trunc); if (an()) f << "Item;" << utf8(item) << "\r\nWegweiser;" << (vorher ? 1 : 0) << "\r\n"; f.flush(); if (!f) return false; } return MoveFileExW(t.c_str(), d.c_str(), MOVEFILE_REPLACE_EXISTING | MOVEFILE_WRITE_THROUGH) != 0;
    }
};

// ---- Bald wieder frei ----
struct Bald { int nr = 0; std::wstring ort, zone; Ort3 p; Zeit bis = 0; double meter = -1, kosten = -1; bool luft = false; int k = -1, n = 0; double chance = 1; }; // bis = 0: schon frei. meter < 0: Position unbekannt. luft = Luftlinie, weil kein Weg bekannt ist. k = -1: kein Wunsch
struct Liste { std::vector<Bald> zu, frei; int gesperrt = 0, offen = 0; };
// Gesperrte: die naechsten zuerst. Freie: die naehesten zuerst. Mit Wunsch kommen die mit der besten Aussicht in die Liste.
inline Liste ordne(std::vector<Bald> v, Zeit j, size_t viele, bool wunsch) {
    Liste r; for (auto& b : v) { if (b.bis > j) r.zu.push_back(std::move(b)); else { b.bis = 0; r.frei.push_back(std::move(b)); } } r.gesperrt = (int)r.zu.size(); r.offen = (int)r.frei.size();
    auto wert = [&](const Bald& b) { NaviZiel z; z.chance = b.chance; const double rest = b.bis ? (b.bis - j) / 1000. * 220 : 0; return Navi::wert(z, std::max(rest, std::max(0., b.kosten))); }; // warten und hinlaufen geht gleichzeitig
    auto frueh = [](const Bald& a, const Bald& b) { return a.bis != b.bis ? a.bis < b.bis : a.kosten < b.kosten; }; std::stable_sort(r.frei.begin(), r.frei.end(), [&](auto& a, auto& b) { return wert(a) > wert(b); }); if (r.frei.size() > viele) r.frei.resize(viele);
    if (wunsch) std::stable_sort(r.zu.begin(), r.zu.end(), [&](auto& a, auto& b) { return wert(a) > wert(b); }); else std::stable_sort(r.zu.begin(), r.zu.end(), frueh); if (r.zu.size() > viele) r.zu.resize(viele); std::stable_sort(r.zu.begin(), r.zu.end(), frueh); return r;
}
}
