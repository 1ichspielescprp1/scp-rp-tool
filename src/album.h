#pragma once
// Rechnet fuer Fotoalbum, Monatsrueckblick und den Vergleich vor und nach einem Update.
#include "kern.h"
namespace album {
inline SYSTEMTIME ortszeit(Zeit ms) { ULARGE_INTEGER u; u.QuadPart = (ULONGLONG)(ms + 11644473600000LL) * 10000ULL; FILETIME f{ u.LowPart, u.HighPart }; SYSTEMTIME a{}, l{}; FileTimeToSystemTime(&f, &a); SystemTimeToTzSpecificLocalTime(nullptr, &a, &l); return l; }
inline int tag(Zeit ms) { const auto l = ortszeit(ms); return l.wYear * 10000 + l.wMonth * 100 + l.wDay; }          // 20261225
inline Zeit beginn(int t) { SYSTEMTIME l{}, a{}; l.wYear = WORD(t / 10000); l.wMonth = WORD(t / 100 % 100); l.wDay = WORD(t % 100); FILETIME f{}; if (!TzSpecificLocalTimeToSystemTime(nullptr, &l, &a) || !SystemTimeToFileTime(&a, &f)) return 0; ULARGE_INTEGER u; u.LowPart = f.dwLowDateTime; u.HighPart = f.dwHighDateTime; return (Zeit)(u.QuadPart / 10000ULL) - 11644473600000LL; }
inline int weiter(int t, int tage) { return tag(beginn(t) + tage * 86400000LL + 43200000LL); }                         // mittags gerechnet, wegen der Zeitumstellung
inline int monat(Zeit ms) { return tag(ms) / 100; }                                                                    // 202612
inline int monatWeiter(int m, int n) { const int k = m / 100 * 12 + m % 100 - 1 + n; return k / 12 * 100 + k % 12 + 1; }
inline const wchar_t* monatName(int m) { static const wchar_t* n[] = { L"Januar", L"Februar", L"März", L"April", L"Mai", L"Juni", L"Juli", L"August", L"September", L"Oktober", L"November", L"Dezember" }; return n[std::clamp(m % 100, 1, 12) - 1]; }
inline std::wstring tagText(int t, Zeit jetzt) {
    if (t == tag(jetzt)) return L"Heute"; if (t == weiter(tag(jetzt), -1)) return L"Gestern"; static const wchar_t* w[] = { L"Sonntag", L"Montag", L"Dienstag", L"Mittwoch", L"Donnerstag", L"Freitag", L"Samstag" };
    std::wstring s = std::wstring(w[ortszeit(beginn(t) + 43200000LL).wDayOfWeek % 7]) + L", " + std::to_wstring(t % 100) + L". " + monatName(t / 100); if (t / 10000 != tag(jetzt) / 10000) s += L" " + std::to_wstring(t / 10000); return s;
}
struct Rueckblick { int suchen = 0, fund = 0, waffen = 0, tage = 0, pech = 0, zoneN = 0, seltenN = 0, bestTag = 0, bestFund = 0; std::wstring zone, selten; Zeit seltenId = 0; };
// Pechstraehne = Suchen ohne Fund hintereinander. Am seltensten ist, was im ganzen Buch am wenigsten vorkommt, bei Gleichstand das Neuere.
inline Rueckblick rueckblick(const std::vector<Suche>& l, int m, const Menge& waffen) {
    Rueckblick r; std::map<std::wstring, int> ganz, zonen; std::map<int, int> tage; int lauf = 0; for (auto& s : l) if (s.erg == Erg::Fund && !s.item.empty()) ganz[s.item]++;
    for (auto& s : l) {
        if (monat(s.id) != m || s.erg == Erg::Unklar) continue; r.suchen++; auto& t = tage[tag(s.id)]; if (!s.zone.empty() && !s.ohneZone()) zonen[s.zone]++;
        if (s.erg != Erg::Fund) { r.pech = std::max(r.pech, ++lauf); continue; } lauf = 0; r.fund++; t++; if (s.item.empty()) continue; r.waffen += (int)waffen.count(s.item); const int n = ganz[s.item]; if (!r.seltenN || n <= r.seltenN) { r.seltenN = n; r.selten = s.item; r.seltenId = s.id; }
    }
    r.tage = (int)tage.size(); for (auto& [t, n] : tage) if (n > r.bestFund) { r.bestFund = n; r.bestTag = t; } for (auto& [z, n] : zonen) if (n > r.zoneN) { r.zoneN = n; r.zone = z; } return r;
}
struct Paar { std::wstring name; int kv = 0, nv = 0, kn = 0, nn = 0; int urteil() const { return sicherHoeher(kn, nn, kv, nv) ? 1 : sicherHoeher(kv, nv, kn, nn) ? -1 : 0; } }; // vorher, nachher
inline std::vector<Paar> vergleiche(const Quellen& q, int stichtag, const std::wstring& ort, const std::wstring& zone, const Menge& waffen) {
    const Zeit g = beginn(stichtag); std::vector<Suche> v, n; q.jede([&](const Suche& s) { (s.id < g ? v : n).push_back(s); }); const auto a = werteAus(v, ort, zone, waffen), b = werteAus(n, ort, zone, waffen); std::vector<Paar> r{ { L"Irgendein Fund", a.fund, a.n, b.fund, b.n }, { L"Irgendeine Waffe", a.waffen, a.n, b.waffen, b.n } };
    std::map<std::wstring, Paar> m; for (auto& i : a.items) m[i.name] = { i.name, i.k, a.n, 0, b.n }; for (auto& i : b.items) { auto& p = m[i.name]; p.name = i.name; p.kn = i.k; p.nv = a.n; p.nn = b.n; } std::vector<Paar> w; for (auto& [k, p] : m) w.push_back(p); std::stable_sort(w.begin(), w.end(), [](auto& x, auto& y) { return x.kv + x.kn > y.kv + y.kn; }); r.insert(r.end(), w.begin(), w.end()); return r;
}
}
