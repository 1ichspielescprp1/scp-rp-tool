// Zieht den Datenordner an einen anderen Ort um und merkt sich, wo er liegt.
// Erst wird alles kopiert und verglichen, dann der neue Ort gemerkt, und erst danach verschwinden die alten Dateien.
#pragma once
#include <filesystem>
#include <fstream>
#include <string>
#include <vector>
#include <windows.h>

namespace umzug {
namespace fs = std::filesystem;
inline fs::path glatt(const fs::path& p) { std::error_code e; auto q = fs::weakly_canonical(p, e); return e ? p.lexically_normal() : q; }
inline bool leer(const fs::path& p) { std::error_code e; return !fs::exists(p, e) || (fs::is_directory(p, e) && fs::is_empty(p, e)); }
inline bool gleich(const fs::path& a, const fs::path& b) {
    std::ifstream f(a, std::ios::binary), g(b, std::ios::binary); if (!f || !g) return false; std::vector<char> x(1 << 20), y(1 << 20);
    for (;;) { f.read(x.data(), x.size()); g.read(y.data(), y.size()); if (f.gcount() != g.gcount() || memcmp(x.data(), y.data(), (size_t)f.gcount())) return false; if (!f.gcount()) return true; }
}
// Nur was dem SCP-RP-Tool gehoert. Fremde Dateien im Ordner bleiben, wo sie sind.
inline std::vector<fs::path> eigene(const fs::path& o) {
    std::vector<fs::path> v; std::error_code e;
    for (auto n : { L"funde.csv", L"einstellungen.txt", L"schraenke.csv", L"nlr.txt", L"breach.txt", L"andere_scps.txt", L"codes.csv", L"codes_laufend.txt", L"breach_zeiten.csv", L"sperren.csv", L"orte.csv", L"waffen.txt", L"gelernt.txt", L"karotten.txt", L"geld.txt", L"wunsch.txt", L"funde_kaputt.csv", L"eingaenge.txt", L"map.txt", L"menue.ini", L"ki_alt.txt", L"absturz.txt", L"helligkeit.bin" }) if (fs::is_regular_file(o / n, e)) v.push_back(n);
    auto nimm = [&](const wchar_t* d, const wchar_t* endung) { std::error_code f; for (fs::directory_iterator i(o / d, f), z; !f && i != z; i.increment(f)) { std::error_code g; if (i->is_regular_file(g) && i->path().extension() == endung) v.push_back(fs::path(d) / i->path().filename()); } };
    nimm(L"bilder", L".jpg"); nimm(L"clips", L".clip"); nimm(L"behaelter", L".jpg"); nimm(L"Modelle", L".modell"); nimm(L"wege", L".csv"); nimm(L"geteilt", L".json"); nimm(L"gesehen", L".csv"); return v;
}
inline fs::path liesOrt(const fs::path& zeiger) { std::ifstream f(zeiger, std::ios::binary); std::string s; std::getline(f, s); while (!s.empty() && (s.back() == '\r' || s.back() == ' ')) s.pop_back(); return s.empty() ? fs::path() : fs::path(std::u8string(s.begin(), s.end())); }
inline bool merkeOrt(const fs::path& zeiger, const fs::path& ort) {
    std::error_code e; if (ort.empty()) { fs::remove(zeiger, e); return !fs::exists(zeiger, e); }
    auto neu = zeiger; neu += L".neu"; { std::ofstream f(neu, std::ios::binary); auto s = ort.u8string(); f.write((const char*)s.data(), s.size()); f << "\r\n"; f.flush(); if (!f) return false; }
    return MoveFileExW(neu.c_str(), zeiger.c_str(), MOVEFILE_REPLACE_EXISTING | MOVEFILE_WRITE_THROUGH) != 0;
}
// ort: vorher der alte Ordner, danach der neue. Rueckgabe: leer = geklappt, sonst was nicht ging.
inline std::wstring ziehe(fs::path& ort, fs::path ziel, const fs::path& standard, const fs::path& zeiger) {
    std::error_code e; const auto alt = glatt(ort); ziel = glatt(ziel);
    if (ziel == alt) return L"Da liegen deine Daten schon.";
    const bool heim = ziel == glatt(standard) && eigene(ziel).empty(); // neben das Programm darf es immer zurueck, auch wenn dort Fremdes liegt
    if (!heim && !leer(ziel)) { ziel /= L"SCP-RP-Tool"; if (glatt(ziel) == alt) return L"Da liegen deine Daten schon."; if (!leer(ziel)) return L"In dem Ordner liegt schon ein Ordner „SCP-RP-Tool“ mit Dateien. Nimm einen anderen."; }
    for (auto p = ziel; p.has_relative_path(); p = p.parent_path()) if (p == alt) return L"Der neue Ordner darf nicht im alten liegen.";
    const auto v = eigene(alt); uintmax_t groesse = 0; for (auto& d : v) groesse += fs::file_size(alt / d, e);
    const bool gabs = fs::exists(ziel, e); fs::create_directories(ziel, e); if (!fs::is_directory(ziel, e)) return L"Dort darf das SCP-RP-Tool keinen Ordner anlegen.";
    std::vector<fs::path> da; auto zurueck = [&](std::wstring s) { std::error_code f; for (auto& d : da) fs::remove(ziel / d, f); for (auto n : { L"bilder", L"clips", L"behaelter", L"Modelle", L"wege", L"geteilt", L"gesehen" }) if (leer(ziel / n)) fs::remove(ziel / n, f); if (!gabs && leer(ziel)) fs::remove(ziel, f); return s; };
    if (auto s = fs::space(ziel, e); !e && s.available < groesse + (20u << 20)) return zurueck(L"Dort ist zu wenig Platz.");
    for (auto& d : v) {
        fs::create_directories((ziel / d).parent_path(), e); if (!CopyFileW((alt / d).c_str(), (ziel / d).c_str(), TRUE)) return zurueck(L"Dort darf das SCP-RP-Tool nicht schreiben. Es bleibt alles, wo es war.");
        da.push_back(d); if (!gleich(alt / d, ziel / d)) return zurueck(L"Das Kopieren hat nicht geklappt. Es bleibt alles, wo es war.");
    }
    if (!merkeOrt(zeiger, ziel == glatt(standard) ? fs::path() : ziel)) return zurueck(L"Der neue Ort ließ sich nicht merken. Es bleibt alles, wo es war.");
    ort = ziel; for (auto& d : v) fs::remove(alt / d, e); for (auto n : { L"bilder", L"clips", L"behaelter", L"Modelle", L"wege", L"geteilt", L"gesehen" }) if (leer(alt / n)) fs::remove(alt / n, e); if (leer(alt)) fs::remove(alt, e);
    return {};
}
}
