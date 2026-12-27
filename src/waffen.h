// Aufsatz-Rechner. Liest die Waffen und Aufsaetze (CW 2.0) aus den Skripten, die GMod beim Betreten des Servers ohnehin
// auf den PC laedt (garrysmod\cache\lua), und sucht die beste Kombination. Es wird nur Text gelesen, nichts ausgefuehrt oder veraendert.
#pragma once
#include "karte.h"
#include <array>
#include <set>

namespace waffen {
namespace fs = std::filesystem;
enum Mal { Schaden, Takt, Stoss, Huefte, Zielen, Mehr, Lauf_, JeSchuss, Laden, Maus, Ziehen, Tempo, MalN };
inline constexpr const char* malName[MalN] = { "DamageMult", "FireDelayMult", "RecoilMult", "HipSpreadMult", "AimSpreadMult", "MaxSpreadIncMult", "VelocitySensitivityMult", "SpreadPerShotMult", "ReloadSpeedMult", "OverallMouseSensMult", "DrawSpeedMult", "SpeedDec" };

struct Aufsatz { std::string id; std::wstring name; std::array<double, MalN> mal{}; int magazin = 0, kugeln = 0; std::string munition; int preis = 100; bool vip = false; };
struct Platz { std::wstring name; std::vector<std::string> teile; std::vector<std::string> braucht, ohne; };
struct Waffe {
    std::wstring name; std::vector<Platz> plaetze; std::map<std::string, std::vector<std::string>> braucht, ohne;
    double schaden = 0, takt = 0, stoss = 1, huefte = .05, zielen = .01, mehr = .05, lauf = 1, jeSchuss = .005, ladeTempo = 1, laden = 0, ladenLeer = 0; int magazin = 0, kugeln = 1; std::string munition;
    bool einzeln = false; double ladeStart = 0, ladePatrone = 0, ladeEnde = 0; // Schrotflinte, Patrone fuer Patrone
};
struct Werte { double schaden = 0, kugeln = 1, takt = 1, proSek = 0, proMag = 0, dauer = 0, stoss = 0, huefte = 0, zielen = 0, mehr = 0, laden = 0, reichweite = 0, lauf = 0; int magazin = 0; double feuerrate() const { return 60 / takt; } };
struct Daten {
    std::vector<Waffe> waffen; std::map<std::string, Aufsatz> teile; std::map<std::string, std::pair<double, double>> munition; std::map<std::wstring, double> rabatt; // Beruf -> Faktor
    int64_t stand = 0; int dateien = 0; bool scp = false;
    const Waffe* suche(const std::wstring& n) const { for (auto& w : waffen) if (w.name == n) return &w; return nullptr; }
};

// ---------- Lua-Text lesen ----------
// Kommentare weg, Texte in Anfuehrungszeichen bleiben. Zeilenumbrueche bleiben auch, daran haengen die Zeilenmuster.
inline std::string ohneKommentar(const std::string& s) {
    std::string o; o.reserve(s.size()); char q = 0;
    for (size_t i = 0; i < s.size(); i++) {
        const char c = s[i]; if (q) { o += c; if (c == '\\' && i + 1 < s.size()) o += s[++i]; else if (c == q || c == '\n') q = 0; continue; }
        if (c == '"' || c == '\'') { q = c; o += c; continue; }
        const bool lua = c == '-' && s.compare(i, 2, "--") == 0, cpp = c == '/' && s.compare(i, 2, "//") == 0;
        if (lua && s.compare(i, 4, "--[[") == 0) { const size_t e = s.find("]]", i); if (e == s.npos) break; i = e + 1; o += ' '; continue; } if (c == '/' && s.compare(i, 2, "/*") == 0) { const size_t e = s.find("*/", i); if (e == s.npos) break; i = e + 1; o += ' '; continue; }
        if (lua || cpp) { const size_t e = s.find('\n', i); if (e == s.npos) break; i = e - 1; continue; } if (c != '\r') o += c;
    }
    return o;
}
inline bool wortz(char c) { return isalnum((unsigned char)c) || c == '_'; }
inline size_t leer(const std::string& s, size_t i) { while (i < s.size() && isspace((unsigned char)s[i])) i++; return i; }
// Nur Zahlen mit + - * / und Klammern, zum Beispiel 60/850. Alles andere: keine Zahl.
struct Rechne {
    const char* p; const char* e; bool gut = true; void l() { while (p < e && (*p == ' ' || *p == '\t')) p++; }
    double teil() { l(); if (p < e && *p == '-') { p++; return -teil(); } if (p < e && *p == '(') { p++; const double v = summe(); l(); if (p < e && *p == ')') p++; else gut = false; return v; } char b[40]; int n = 0; while (p < e && n < 39 && (isdigit((unsigned char)*p) || *p == '.')) b[n++] = *p++; b[n] = 0; if (!n) { gut = false; return 0; } return strtod(b, nullptr); }
    double mal() { double v = teil(); for (;;) { l(); if (p < e && *p == '*') { p++; v *= teil(); } else if (p < e && *p == '/') { p++; const double t = teil(); if (t == 0) gut = false; else v /= t; } else return v; } }
    double summe() { double v = mal(); for (;;) { l(); if (p < e && *p == '+') { p++; v += mal(); } else if (p < e && *p == '-') { p++; v -= mal(); } else return v; } }
};
inline std::optional<double> zahl(std::string_view s) { Rechne r{ s.data(), s.data() + s.size() }; const double v = r.summe(); r.l(); if (!r.gut || (r.p < r.e && *r.p != ';' && *r.p != ',' && *r.p != '\n')) return {}; return v; }
// Wert hinter "name =". Der letzte zaehlt, wie beim Ausfuehren. Rueckgabe: Rest der Zeile.
inline std::optional<std::string_view> zuweisung(const std::string& s, const std::string& name, size_t ab = 0, size_t bis = std::string::npos) {
    std::optional<std::string_view> r; bis = std::min(bis, s.size());
    for (size_t i = ab; (i = s.find(name, i)) < bis; i += name.size()) { if (i && (wortz(s[i - 1]) || s[i - 1] == '.')) continue; size_t j = i + name.size(); if (j < s.size() && wortz(s[j])) continue; j = leer(s, j); if (j >= bis || s[j] != '=' || s.compare(j, 2, "==") == 0) continue; j = leer(s, j + 1); size_t e = s.find('\n', j); if (e == s.npos) e = s.size(); r = std::string_view(s).substr(j, e - j); }
    return r;
}
inline std::string inTxt(std::string_view s) { if (s.empty() || (s[0] != '"' && s[0] != '\'')) return {}; const size_t e = s.find(s[0], 1); return e == s.npos ? std::string() : std::string(s.substr(1, e - 1)); }
// Ende der geschweiften Klammer, die bei i aufgeht
inline size_t klammer(const std::string& s, size_t i) { int t = 0; char q = 0; for (; i < s.size(); i++) { const char c = s[i]; if (q) { if (c == '\\') i++; else if (c == q) q = 0; continue; } if (c == '"' || c == '\'') q = c; else if (c == '{') t++; else if (c == '}' && --t == 0) return i; } return s.npos; }
// Tabelle zerlegen: Schluessel (leer bei Listen) und Wert als Text, nur die oberste Ebene
inline std::vector<std::pair<std::string, std::string>> tabelle(const std::string& s, size_t i) {
    std::vector<std::pair<std::string, std::string>> v; const size_t e = i < s.size() && s[i] == '{' ? klammer(s, i) : s.npos; if (e == s.npos) return v; i++;
    while (i < e) {
        size_t j = i; int t = 0; char q = 0; size_t gleich = s.npos; for (; j < e; j++) { const char c = s[j]; if (q) { if (c == '\\') j++; else if (c == q) q = 0; continue; } if (c == '"' || c == '\'') q = c; else if (c == '{' || c == '(' || c == '[') t++; else if (c == '}' || c == ')' || c == ']') t--; else if (!t && (c == ',' || c == ';')) break; else if (!t && c == '=' && gleich == s.npos) gleich = j; }
        auto rein = [&](size_t a, size_t b) { while (a < b && isspace((unsigned char)s[a])) a++; while (b > a && isspace((unsigned char)s[b - 1])) b--; return s.substr(a, b - a); }; std::string k, w = rein(gleich == s.npos ? i : gleich + 1, j);
        if (gleich != s.npos) { k = rein(i, gleich); if (k.size() > 2 && k[0] == '[') { k = k.substr(1, k.size() - 2); if (auto t2 = inTxt(k); !t2.empty()) k = t2; } } if (!w.empty()) v.push_back({ k, w }); i = j + 1;
    }
    return v;
}
inline std::vector<std::string> namen(const std::string& t) { std::vector<std::string> v; for (auto& [k, w] : tabelle(t, 0)) if (auto n = k.empty() || isdigit((unsigned char)k[0]) ? inTxt(w) : k; !n.empty()) v.push_back(n); return v; } // {"a","b"} oder {a = true}
inline std::string tab(const std::string& s, std::string_view v) { const size_t i = v.data() - s.data(); if (i >= s.size() || s[i] != '{') return {}; const size_t e = klammer(s, i); return e == s.npos ? std::string() : s.substr(i, e - i + 1); }
inline std::wstring weit(const std::string& s) { if (s.empty()) return {}; UINT cp = CP_UTF8; int n = MultiByteToWideChar(cp, MB_ERR_INVALID_CHARS, s.data(), (int)s.size(), nullptr, 0); if (!n) { cp = 1252; n = MultiByteToWideChar(cp, 0, s.data(), (int)s.size(), nullptr, 0); } std::wstring w(n, 0); MultiByteToWideChar(cp, 0, s.data(), (int)s.size(), w.data(), n); while (!w.empty() && iswspace(w.back())) w.pop_back(); while (!w.empty() && iswspace(w.front())) w.erase(0, 1); return w; }

inline std::string packeAus(const fs::path& p) {
    std::ifstream f(p, std::ios::binary); std::vector<uint8_t> b((std::istreambuf_iterator<char>(f)), {}); if (b.size() < 32 + 13 + 5) return {}; // 32 Bytes Pruefsumme, dann LZMA mit Kopf
    uint64_t g; memcpy(&g, &b[37], 8); if (g > 8'000'000) return {}; std::string s((size_t)g, 0); if (!g || !Lzma::entpacke(&b[45], b.size() - 45, &b[32], (uint8_t*)s.data(), s.size())) return {}; while (!s.empty() && !s.back()) s.pop_back(); return s;
}
struct Datei { std::string text; int64_t zeit; };

inline void liesWaffe(const std::string& s, std::map<std::wstring, Waffe>& aus) {
    auto at = zuweisung(s, "SWEP.Attachments"); if (!at) return; Waffe w; if (auto n = zuweisung(s, "SWEP.PrintName")) w.name = weit(inTxt(*n)); if (w.name.empty()) return;
    auto z = [&](const char* n, double& v) { if (auto t = zuweisung(s, std::string("SWEP.") + n)) if (auto q = zahl(*t)) v = *q; }; double k = 1, m = 0;
    z("Damage", w.schaden); z("FireDelay", w.takt); z("Recoil", w.stoss); z("HipSpread", w.huefte); z("AimSpread", w.zielen); z("MaxSpreadInc", w.mehr); z("VelocitySensitivity", w.lauf); z("SpreadPerShot", w.jeSchuss); z("ReloadSpeed", w.ladeTempo); z("ReloadHalt", w.laden); z("ReloadHalt_Empty", w.ladenLeer); z("Shots", k); z("Primary.ClipSize", m); z("ReloadStartTime", w.ladeStart); z("InsertShellTime", w.ladePatrone); z("ReloadFinishWait", w.ladeEnde);
    if (auto t = zuweisung(s, "SWEP.ShotgunReload")) w.einzeln = t->starts_with("true"); if (auto t = zuweisung(s, "SWEP.Primary.Ammo")) w.munition = inTxt(*t); w.kugeln = (int)k; w.magazin = (int)m; if (w.schaden <= 0 || w.takt <= 0 || w.magazin <= 0) return;
    for (auto& [nr, t] : tabelle(tab(s, *at), 0)) { Platz p; for (auto& [a, b] : tabelle(t, 0)) { if (a == "header") p.name = weit(inTxt(b)); else if (a == "atts") p.teile = namen(b); else if (a == "dependencies") p.braucht = namen(b); else if (a == "exclusions") p.ohne = namen(b); } if (!p.teile.empty()) w.plaetze.push_back(std::move(p)); }
    for (auto& [n, ziel] : { std::pair{ "SWEP.AttachmentDependencies", &w.braucht }, { "SWEP.AttachmentExclusions", &w.ohne } }) if (auto t = zuweisung(s, n)) for (auto& [a, b] : tabelle(tab(s, *t), 0)) (*ziel)[a] = namen(b);
    if (!w.plaetze.empty()) aus[w.name] = std::move(w);
}
inline void liesTeile(const std::string& s, std::map<std::string, Aufsatz>& aus) {
    std::vector<size_t> an; for (size_t i = 0; (i = s.find("local att", i)) != s.npos; i += 9) { size_t j = leer(s, i + 9); if (j < s.size() && s[j] == '=' ) { j = leer(s, j + 1); if (j < s.size() && s[j] == '{') an.push_back(i); } }
    for (size_t k = 0; k < an.size(); k++) {
        const std::string t = s.substr(an[k], (k + 1 < an.size() ? an[k + 1] : s.size()) - an[k]); auto n = zuweisung(t, "att.name"); if (!n) continue; Aufsatz a; a.id = inTxt(*n); if (a.id.empty()) continue;
        if (auto d = zuweisung(t, "att.displayName")) a.name = weit(inTxt(*d)); if (a.name.empty()) a.name = weit(a.id);
        if (auto m = zuweisung(t, "att.statModifiers")) for (auto& [q, w] : tabelle(tab(t, *m), 0)) for (int i = 0; i < MalN; i++) if (q == malName[i]) if (auto v = zahl(w)) a.mal[i] = *v;
        const size_t f = t.find("att:attachFunc"); if (f != t.npos) { size_t e = t.find("att:detachFunc", f); if (e == t.npos) e = t.size(); if (auto q = zuweisung(t, "self.Primary.ClipSize", f, e)) if (auto v = zahl(*q)) a.magazin = (int)*v; if (auto q = zuweisung(t, "self.Shots", f, e)) if (auto v = zahl(*q)) a.kugeln = (int)*v; if (auto q = zuweisung(t, "self.Primary.Ammo", f, e)) a.munition = inTxt(*q); }
        aus[a.id] = std::move(a);
    }
}
// Auf dem PC liegen die Skripte aller Server, auf denen man je war, auch alte Fassungen. Jeder Besuch laedt in einem Rutsch, daher
// gehoeren Dateien mit fast gleicher Zeit zusammen. Von den Besuchen auf SCP-RP zaehlt die neueste Fassung. Gibt es keinen, zaehlen alle.
inline Daten ausDateien(std::vector<Datei> d) {
    std::sort(d.begin(), d.end(), [](auto& a, auto& b) { return a.zeit < b.zeit; }); Daten r; r.dateien = (int)d.size(); std::vector<std::pair<size_t, size_t>> besuch; size_t an = 0;
    for (size_t i = 1; i <= d.size(); i++) if (i == d.size() || d[i].zeit - d[i - 1].zeit > 600) { besuch.push_back({ an, i }); an = i; }
    auto istScp = [&](std::pair<size_t, size_t> b) { int s = 0, a = 0; for (size_t i = b.first; i < b.second; i++) { s += d[i].text.find("SCP:RP") != std::string::npos; a += d[i].text.find("TDM Admin") != std::string::npos || d[i].text.find("PoliceRP") != std::string::npos; } return s > a; };
    std::vector<std::pair<size_t, size_t>> gut; for (auto& b : besuch) if (istScp(b)) gut.push_back(b); r.scp = !gut.empty(); if (gut.empty()) gut = besuch;
    std::map<std::wstring, Waffe> w; std::map<std::string, double> rab; std::map<std::string, std::wstring> beruf; std::map<std::string, int> preis; std::set<std::string> vip; int grund = 100;
    for (auto& b : gut) for (size_t i = b.first; i < b.second; i++) {
        const auto& roh = d[i].text; const bool wa = roh.find("SWEP.Attachments") != roh.npos, te = roh.find("att.name") != roh.npos, mu = roh.find("registerAmmo(") != roh.npos, ha = roh.find("MG_ATTACHMENT_VENDOR.Config") != roh.npos && roh.find("prices") != roh.npos, be = roh.find("DarkRP.createJob(") != roh.npos; if (!wa && !te && !mu && !ha && !be) continue;
        const std::string s = ohneKommentar(roh); if (wa || te) r.stand = std::max(r.stand, d[i].zeit); if (wa) liesWaffe(s, w); if (te) liesTeile(s, r.teile);
        if (mu) for (size_t j = 0; (j = s.find("registerAmmo(", j)) != s.npos;) { j += 13; const size_t e = s.find(')', j); if (e == s.npos) break; auto v = tabelle("{" + s.substr(j, e - j) + "}", 0); if (v.size() >= 4) { auto x = zahl(v[2].second), y = zahl(v[3].second); auto n = inTxt(v[0].second); if (x && y && !n.empty()) r.munition[n] = { *x, *y }; } }
        if (ha) if (auto c = zuweisung(s, "MG_ATTACHMENT_VENDOR.Config")) { if (auto t = tab(s, *c); !t.empty()) { preis.clear(); vip.clear(); rab.clear(); for (auto& [a, q] : tabelle(t, 0)) { if (a == "defaultAttachmentPrice") grund = (int)zahl(q).value_or(100); else if (a == "vip") for (auto& [n, x] : tabelle(q, 0)) { if (x == "true") vip.insert(n); } else if (a == "prices") for (auto& [n, x] : tabelle(q, 0)) if (auto v = zahl(x)) preis[n] = (int)*v; }
            for (size_t j = 0; (j = s.find("PriceModify[", j)) != s.npos;) { j += 12; const size_t e = s.find(']', j); if (e == s.npos) break; const auto n = s.substr(j, e - j); size_t g = leer(s, e + 1); if (g < s.size() && s[g] == '=') { const size_t ende = std::min(s.find('\n', g), s.size()); if (auto v = zahl(std::string_view(s).substr(g + 1, ende - g - 1))) rab[n] = *v; } } } }
        if (be) for (size_t j = 0; (j = s.find("DarkRP.createJob(", j)) != s.npos;) { const size_t g = s.rfind('=', j); j += 17; if (g == s.npos) continue; size_t a = g; while (a && isspace((unsigned char)s[a - 1])) a--; size_t q = a; while (q && wortz(s[q - 1])) q--; const size_t e = std::min(s.find('\n', j), s.size()); const auto n = inTxt(std::string_view(s).substr(leer(s, j), e - leer(s, j))); if (q < a && !n.empty()) beruf[s.substr(q, a - q)] = weit(n); }
    }
    for (auto& [n, a] : r.teile) { auto i = preis.find(n); a.preis = i == preis.end() ? grund : i->second; a.vip = vip.count(n) > 0; } for (auto& [t, f] : rab) if (auto i = beruf.find(t); i != beruf.end()) r.rabatt[i->second] = f;
    for (auto& [n, q] : w) { for (auto& p : q.plaetze) std::erase_if(p.teile, [&](auto& t) { return !r.teile.count(t); }); std::erase_if(q.plaetze, [](auto& p) { return p.teile.empty(); }); if (!q.plaetze.empty()) r.waffen.push_back(q); }
    std::sort(r.waffen.begin(), r.waffen.end(), [](auto& a, auto& b) { return CompareStringOrdinal(a.name.c_str(), -1, b.name.c_str(), -1, TRUE) == CSTR_LESS_THAN; }); return r;
}
inline Daten lade(const std::vector<fs::path>& ordner, const std::atomic<bool>* halt = nullptr) {
    std::vector<std::pair<fs::path, int64_t>> p; std::error_code e; for (auto& o : ordner) for (auto& f : fs::directory_iterator(o, fs::directory_options::skip_permission_denied, e)) if (f.is_regular_file(e) && f.path().extension() == L".lua") p.push_back({ f.path(), std::chrono::duration_cast<std::chrono::seconds>(f.last_write_time(e).time_since_epoch()).count() - 11644473600 });
    std::vector<Datei> d(p.size()); std::atomic<size_t> n = 0; std::vector<std::thread> t; for (unsigned i = 0; i < std::clamp(std::thread::hardware_concurrency() / 4, 1u, 4u); i++) t.emplace_back([&] { SetThreadPriority(GetCurrentThread(), THREAD_PRIORITY_BELOW_NORMAL); for (size_t k; (k = n++) < p.size() && !(halt && *halt);) d[k] = { packeAus(p[k].first), p[k].second }; }); for (auto& q : t) q.join();
    if (halt && *halt) return {}; std::erase_if(d, [](auto& q) { return q.text.empty(); }); return ausDateien(std::move(d));
}

// ---------- Rechnen ----------
// Wie auf dem Server: Die Aenderungen aller Aufsaetze werden zusammengezaehlt und dann einmal mit dem Grundwert malgenommen.
struct Summe { std::array<double, MalN> mal{}; int magazin = 0, kugeln = 0; const std::string* munition = nullptr; void dazu(const Aufsatz& a) { for (int i = 0; i < MalN; i++) mal[i] += a.mal[i]; if (a.magazin) magazin = a.magazin; if (a.kugeln) kugeln = a.kugeln; if (!a.munition.empty()) munition = &a.munition; } };
inline Werte rechne(const Daten& d, const Waffe& w, const Summe& s) {
    auto f = [&](Mal m) { return std::max(.01, 1 + s.mal[m]); }; Werte r; r.schaden = w.schaden * f(Schaden); r.kugeln = s.kugeln ? s.kugeln : w.kugeln; r.takt = w.takt * f(Takt); r.magazin = s.magazin ? s.magazin : w.magazin; r.proSek = r.schaden * r.kugeln / r.takt; r.proMag = r.schaden * r.kugeln * r.magazin;
    r.stoss = std::abs(w.stoss) * f(Stoss); r.huefte = w.huefte * f(Huefte); r.zielen = w.zielen * f(Zielen); r.mehr = w.mehr * f(Mehr); r.lauf = w.lauf * f(Lauf_); const double lt = w.ladeTempo * f(Laden); r.laden = (w.einzeln ? w.ladeStart + w.ladePatrone * r.magazin + w.ladeEnde : w.ladenLeer > 0 ? w.ladenLeer : w.laden) / lt;
    r.dauer = r.proMag / ((r.magazin - 1) * r.takt + std::max(r.laden, r.takt)); if (auto i = d.munition.find(s.munition ? *s.munition : w.munition); i != d.munition.end()) r.reichweite = i->second.second * 10 - i->second.first * 5; return r;
}
enum class Ziel { Schaden, Dauer, Rund, Genau, Ruhig };
struct Note { double a = -1e300, b = 0, c = 0; bool operator<(const Note& o) const { if (std::abs(a - o.a) > 1e-6) return a < o.a; if (std::abs(b - o.b) > 1e-6) return b < o.b; return c < o.c - 1e-9; } };
inline Note note(Ziel z, const Werte& w, const Werte& g, int preis) {
    auto l = [](double a, double b) { return std::log(std::max(a, 1e-6) / std::max(b, 1e-6)); };
    const double ruhe = -.35 * l(w.stoss, g.stoss) - .25 * l(w.zielen, g.zielen) - .10 * l(w.huefte, g.huefte) - .10 * l(w.mehr, g.mehr) - .05 * l(w.lauf, g.lauf), rund = l(w.proSek, g.proSek) + .15 * l(w.dauer, g.dauer) + ruhe;
    switch (z) { case Ziel::Schaden: return { w.proSek, rund, -(double)preis }; case Ziel::Dauer: return { w.dauer, rund, -(double)preis }; case Ziel::Genau: return { -(w.zielen + .15 * w.mehr) * 1000, rund, -(double)preis }; case Ziel::Ruhig: return { -w.stoss * 100, rund, -(double)preis }; default: return { rund, 0, -(double)preis }; }
}
struct Ergebnis { bool da = false; std::vector<std::string> teile; Werte werte, grund; int preis = 0; size_t geprueft = 0; }; // teile je Platz, leer = nichts
// fest: je Platz "" = automatisch, "-" = frei lassen, sonst dieser Aufsatz
inline Ergebnis beste(const Daten& d, const Waffe& w, Ziel ziel, bool vip, const std::vector<std::string>& fest = {}, double rabatt = 1) {
    Ergebnis r; r.grund = rechne(d, w, {}); const size_t N = w.plaetze.size(); struct Wahl { const std::string* id; const Aufsatz* a; }; std::vector<std::vector<Wahl>> o(N); std::set<std::string> wichtig; // wichtig: davon haengt etwas ab
    for (auto& m : { &w.braucht, &w.ohne }) for (auto& [k, v] : *m) { wichtig.insert(k); wichtig.insert(v.begin(), v.end()); } for (auto& p : w.plaetze) { wichtig.insert(p.braucht.begin(), p.braucht.end()); wichtig.insert(p.ohne.begin(), p.ohne.end()); }
    auto kosten = [&](const Aufsatz& a) { return (int)std::ceil(a.preis * rabatt - 1e-9); }; static const std::string nichts;
    for (size_t i = 0; i < N; i++) {
        const std::string f = i < fest.size() ? fest[i] : ""; if (f.empty() || f == "-") o[i].push_back({ &nichts, nullptr }); if (f == "-") continue;
        for (auto& t : w.plaetze[i].teile) { auto q = d.teile.find(t); if (q == d.teile.end() || (!f.empty() && t != f)) continue; auto& a = q->second; if (a.vip && !vip) continue;
            if (f.empty() && !wichtig.count(t)) { bool gleich = false; for (auto& x : o[i]) if (x.a && !wichtig.count(*x.id) && x.a->mal == a.mal && x.a->magazin == a.magazin && x.a->kugeln == a.kugeln && x.a->munition == a.munition) { gleich = true; if (a.preis < x.a->preis) x = { &q->first, &a }; break; } if (gleich) continue; }
            o[i].push_back({ &q->first, &a }); }
        if (o[i].empty()) return r;
    }
    std::vector<size_t> st(N, 0); std::vector<const std::string*> da(N); Note best; auto drin = [&](const std::vector<std::string>& v) { for (auto* q : da) if (!q->empty() && std::find(v.begin(), v.end(), *q) != v.end()) return true; return false; };
    for (;;) {
        Summe s; int preis = 0; for (size_t i = 0; i < N; i++) { auto& x = o[i][st[i]]; da[i] = x.id; if (x.a) { s.dazu(*x.a); preis += kosten(*x.a); } } r.geprueft++;
        const Werte q = rechne(d, w, s); const Note n = note(ziel, q, r.grund, preis);
        if (best < n) { bool ok = true; for (size_t i = 0; i < N && ok; i++) { if (da[i]->empty()) continue; auto& p = w.plaetze[i]; if (!p.braucht.empty() && !drin(p.braucht)) ok = false; if (ok && !p.ohne.empty() && drin(p.ohne)) ok = false; if (auto k = w.braucht.find(*da[i]); ok && k != w.braucht.end() && !k->second.empty() && !drin(k->second)) ok = false; if (auto k = w.ohne.find(*da[i]); ok && k != w.ohne.end() && drin(k->second)) ok = false; } if (ok) { best = n; r.da = true; r.werte = q; r.preis = preis; r.teile.clear(); for (auto* x : da) r.teile.push_back(*x); } }
        size_t i = 0; for (; i < N; i++) { if (++st[i] < o[i].size()) break; st[i] = 0; } if (i == N) break;
    }
    return r;
}
inline double rabattFuer(const Daten& d, const std::wstring& beruf) { const auto b = norm(beruf); if (!b.empty()) for (auto& [n, f] : d.rabatt) if (norm(n) == b) return f; return 1; }
inline std::vector<fs::path> ordner(const std::vector<fs::path>& autoexec) { std::vector<fs::path> v; std::error_code e; for (auto& a : autoexec) { auto o = a.parent_path().parent_path() / L"cache\\lua"; if (fs::is_directory(o, e)) v.push_back(o); } return v; }
}
namespace waffen {
// Welche Waffe steht in dieser Zeile vom Aufsaetzelager? Vorne stehen Pluszeichen und Ordnersymbol, die liest Windows oft als Zeichen mit.
inline const Waffe* imText(const Daten& d, const std::wstring& zeile) {
    // I, l und 1, O und 0, S und 5 sehen in der kleinen Schrift gleich aus
    auto form = [](std::wstring t) { for (auto& c : t) c = c == L'i' || c == L'l' ? L'1' : c == L'o' ? L'0' : c == L's' ? L'5' : c; return t; }; auto ziffern = [](const std::wstring& s) { std::wstring r; for (auto c : s) if (iswdigit(c)) r += c; return r; };
    const auto n = norm(zeile), nf = form(n); if (n.size() < 2) return nullptr; const Waffe* best = nullptr; int bd = 99; size_t bl = 0;
    for (auto& w : d.waffen) { const auto m = norm(w.name), mf = form(m); if (m.size() < 2 || n.size() + 2 < m.size() || n.size() > m.size() + 3) continue; int a = 99; if (n == m) a = 0; else if (nf == mf) a = 1; else if (m.size() >= 4 && n.size() > m.size() && nf.ends_with(mf)) a = 2; else if (m.size() >= 6 && ziffern(nf) == ziffern(mf) && abstand(nf, mf) <= 1) a = 3; if (a < bd || (a == bd && a < 99 && m.size() > bl)) { bd = a; bl = m.size(); best = &w; } }
    return best;
}
}
