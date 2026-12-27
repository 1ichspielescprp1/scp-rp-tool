// Deutsch oder Englisch. Das ganze Programm rechnet und speichert deutsch, uebersetzt wird erst beim Malen.
// Was nicht in der Liste steht (Items, Raenge, eigene Namen), bleibt, wie es ist.
#pragma once
#include <atomic>
#include <mutex>
#include <algorithm>
#include <set>
#include <string>
#include <unordered_map>
#include <vector>
#include <windows.h>

namespace sprache {
struct Paar { const wchar_t *de, *en; };
inline const Paar liste[] = {
#include "sprache_en.inc"
};
inline bool windowsDeutsch() { return PRIMARYLANGID(GetUserDefaultUILanguage()) == LANG_GERMAN; }
inline std::atomic<bool> englisch{ !windowsDeutsch() }; // bis die Einstellungen gelesen sind

struct Muster { std::vector<std::wstring> de; std::wstring en; size_t fest; };
struct Buch {
    std::unordered_map<std::wstring, std::wstring> genau; std::vector<Muster> muster;
    static std::vector<std::wstring> teile(const std::wstring& s) { std::vector<std::wstring> v; size_t a = 0, i; while ((i = s.find(L"{}", a)) != s.npos) { v.push_back(s.substr(a, i - a)); a = i + 2; } v.push_back(s.substr(a)); return v; }
    void dazu(const std::wstring& d, const std::wstring& e) { Muster m{ teile(d), e, d.size() - 2 * (teile(d).size() - 1) }; if (m.fest >= 2) muster.push_back(std::move(m)); }
    Buch() {
        for (const auto& p : liste) {
            const std::wstring d = p.de, e = p.en; if (d.find(L"{}") != d.npos) { dazu(d, e); continue; } genau.emplace(d, e);
            const bool v = d.front() == L' ' || d.front() == L',' || d.front() == L'.' || d.front() == L'\n', h = d.back() == L' '; if (v || h) dazu((v ? L"{}" : L"") + d + (h ? L"{}" : L""), (v ? L"{}" : L"") + e + (h ? L"{}" : L"")); // Stuecke, die im Programm an andere gehaengt werden
        }
        std::stable_sort(muster.begin(), muster.end(), [](const Muster& a, const Muster& b) { return a.fest > b.fest; });
    }
};
inline const Buch& buch() { static const Buch b; return b; }
inline bool ziffer(wchar_t c) { return c >= L'0' && c <= L'9'; }
inline bool nurZahl(const std::wstring& s) { bool z = false; for (wchar_t c : s) { if (ziffer(c)) z = true; else if (!wcschr(L" .,:%$+-\x2212\xD7/", c)) return false; } return z; }
inline std::wstring punkt(std::wstring s) { for (size_t i = 1; i + 1 < s.size(); i++) if (s[i] == L',' && ziffer(s[i - 1]) && ziffer(s[i + 1])) s[i] = L'.'; return s; } // 3,5 wird 3.5
inline bool passt(const std::wstring& s, const std::vector<std::wstring>& t, std::vector<std::wstring>& f) {
    f.clear(); if (s.size() < t.front().size() + t.back().size() || s.compare(0, t.front().size(), t.front()) || s.compare(s.size() - t.back().size(), t.back().size(), t.back())) return false;
    size_t a = t.front().size(); const size_t e = s.size() - t.back().size();
    for (size_t i = 1; i + 1 < t.size(); i++) { const size_t q = s.find(t[i], a); if (q == s.npos || q + t[i].size() > e) return false; f.push_back(s.substr(a, q - a)); a = q + t[i].size(); }
    f.push_back(s.substr(a, e - a)); return true;
}
inline bool uebersetze(const std::wstring& s, std::wstring& aus, int tiefe = 0) { // false = nichts davon bekannt
    const Buch& b = buch(); if (auto i = b.genau.find(s); i != b.genau.end()) { aus = i->second; return true; }
    if (s.size() < 2 || tiefe > 12) { aus = s; return false; } if (nurZahl(s)) { aus = punkt(s); return true; }
    auto muster = [&](bool stark) { // stark = viel fester Text. Schwache wie "{} mit {}" gelten nur, wenn kein langes deutsches Stueck uebrig bleibt
        std::vector<std::wstring> f; for (const auto& m : b.muster) if ((m.fest >= 12) == stark && passt(s, m.de, f)) {
            std::wstring w; size_t a = 0, k = 0, i; bool gut = true; while ((i = m.en.find(L"{}", a)) != m.en.npos) { w += m.en.substr(a, i - a); std::wstring t; if (k < f.size()) { if (!uebersetze(f[k], t, tiefe + 1) && !stark && f[k].size() > 24) gut = false; k++; } w += t; a = i + 2; }
            if (gut) { aus = w + m.en.substr(a); return true; }
        } return false; };
    auto trenne = [&](const wchar_t* tr, bool alle) { const size_t i = s.find(tr); if (i == s.npos) return false; const size_t n = wcslen(tr), k = tr[0] == L'.' ? 1 : 0; std::wstring l, r;
        const auto vorn = s.substr(0, i + k), hinten = s.substr(i + n); const bool x = uebersetze(vorn, l, tiefe + 1), y = hinten.empty() || uebersetze(hinten, r, tiefe + 1); if (alle ? !(x || y) : !((x && !nurZahl(vorn)) || (y && !hinten.empty() && !nurZahl(hinten)))) return false; aus = l + (tr + k) + r; return true; };
    if (muster(true) || trenne(L"\n", true)) return true;
    for (size_t i = s.size(); i > 0 && (i = s.find_last_of(L".!", i - 1)) != s.npos && i > 0;) if (i + 1 < s.size() && s[i + 1] == L' ') for (size_t n : { i + 1, i }) if (auto g = b.genau.find(s.substr(0, n)); g != b.genau.end()) { std::wstring r; uebersetze(s.substr(i + 2), r, tiefe + 1); aus = g->second + (n == i ? s.substr(i, 1) : L"") + L" " + r; return true; } // ein ganzer Eintrag, danach geht es weiter
    if (trenne(L". ", true)) return true;
    if (s.back() == L'.' && uebersetze(s.substr(0, s.size() - 1), aus, tiefe + 1)) { aus += L'.'; return true; }
    if (muster(false) || trenne(L"  ", false) || trenne(L": ", false) || trenne(L", ", false)) return true;
    if (s.size() < 12 && ziffer(s[0])) { aus = punkt(s); return true; } // 1,9 s
    aus = s; return false;
}
inline std::mutex fehltM; inline std::set<std::wstring> fehlt; inline bool merkeFehlt = false; // nur im Test: was noch deutsch ist
inline const std::wstring& T(const std::wstring& s) {
    if (!englisch || s.empty()) return s; thread_local std::unordered_map<std::wstring, std::wstring> q; if (auto i = q.find(s); i != q.end()) return i->second;
    if (q.size() > 6000) q.clear(); std::wstring a; if (!uebersetze(s, a) && merkeFehlt) { std::lock_guard l(fehltM); fehlt.insert(s); } return q[s] = std::move(a);
}
inline std::wstring T(const wchar_t* s) { return T(std::wstring(s)); }
// Fuer das Menue im Spiel (ImGui, UTF-8). E = Beschriftung, der deutsche Name bleibt dahinter als Kennung. Et = nur Text.
inline const char* imT(const char* n, bool kennung) {
    if (!englisch || !n || !*n) return n; thread_local std::unordered_map<std::string, std::string> q[2]; auto& c = q[kennung]; const std::string s = n; if (auto i = c.find(s); i != c.end()) return i->second.c_str();
    const size_t p = s.find("##"); const std::string sicht = s.substr(0, p); if (sicht.empty()) return n; std::wstring w(sicht.size() + 1, 0); w.resize(MultiByteToWideChar(CP_UTF8, 0, sicht.data(), (int)sicht.size(), w.data(), (int)w.size())); const std::wstring& t = T(w);
    std::string u(t.size() * 3 + 1, 0); u.resize(WideCharToMultiByte(CP_UTF8, 0, t.data(), (int)t.size(), u.data(), (int)u.size(), nullptr, nullptr)); if (c.size() > 6000) return n; if (u == sicht) return (c[s] = kennung ? s : u).c_str(); return (c[s] = kennung ? u + "###" + s : u).c_str();
}
inline const char* E(const char* n) { return imT(n, true); }
inline const char* Et(const char* n) { return imT(n, false); }
}
using sprache::T; using sprache::E; using sprache::Et;
