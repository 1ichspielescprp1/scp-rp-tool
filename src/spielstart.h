// Befehle, die GMod bei jedem Start selbst ausfuehrt (garrysmod\cfg\autoexec.cfg).
// Das SCP-RP-Tool schreibt nur seinen eigenen Block, alles andere in der Datei bleibt Byte fuer Byte gleich.
#pragma once
#include "lesen.h"

namespace spielstart {
inline const std::string anfang = "// SCP-RP-Tool Anfang (im SCP-RP-Tool unter Mitlesen ausschalten)", schluss = "// SCP-RP-Tool Ende";
inline std::string ohne(std::string s) {
    for (auto [von, zu] : { std::pair<const char*, const char*>{ "// Fundbuch Anfang (im Fundbuch unter Werkzeuge ausschalten)", anfang.c_str() }, { "// Fundbuch Anfang", "// SCP-RP-Tool Anfang" }, { "// Fundbuch Ende", schluss.c_str() } }) // so hiess das Programm bis 10.1
        for (size_t a = 0; (a = s.find(von, a)) != s.npos; a += strlen(zu)) s.replace(a, strlen(von), zu);
    for (size_t a; (a = s.find("// SCP-RP-Tool Anfang")) != s.npos;) {
        size_t e = s.find(schluss, a); if (e == s.npos) { size_t z = s.find('\n', a); s.erase(a, z == s.npos ? s.npos : z - a + 1); continue; } // Ende fehlt: nur die Marke weg
        e += schluss.size(); if (s.compare(e, 2, "\r\n") == 0) e += 2; else if (e < s.size() && s[e] == '\n') e++;
        if (a >= 2 && s.compare(a - 2, 2, "\r\n") == 0) a -= 2; s.erase(a, e - a);
    }
    return s;
}
inline std::string mische(const std::string& alt, bool an) { auto s = ohne(alt); return an ? s + "\r\n" + anfang + "\r\ncl_showpos 1\r\n" + schluss + "\r\n" : s; }
inline std::vector<std::filesystem::path> dateien() {
    std::vector<std::filesystem::path> v; std::error_code e;
    for (auto& l : steamOrdner()) { auto o = std::filesystem::path(l) / L"steamapps\\common\\GarrysMod\\garrysmod\\cfg"; if (!std::filesystem::is_directory(o, e)) continue; bool da = false; for (auto& x : v) da |= std::filesystem::equivalent(x.parent_path(), o, e); if (!da) v.push_back(o / L"autoexec.cfg"); }
    return v;
}
enum class Stand { Offen, Gut, KeinSpiel, Fehler };
inline bool setze(const std::filesystem::path& p, bool an) {
    std::error_code e; std::string alt; const bool da = std::filesystem::exists(p, e); if (e) return false;
    if (da) { std::ifstream f(p, std::ios::binary); if (!f) return false; alt.assign(std::istreambuf_iterator<char>(f), {}); if (f.bad()) return false; }
    auto neu = mische(alt, an); if (neu == alt || (!da && !an)) return true;
    auto t = p; t += L".fundbuch"; { std::ofstream f(t, std::ios::binary | std::ios::trunc); f << neu; f.close(); if (!f) { std::filesystem::remove(t, e); return false; } }
    if (MoveFileExW(t.c_str(), p.c_str(), MOVEFILE_REPLACE_EXISTING | MOVEFILE_WRITE_THROUGH)) return true; std::filesystem::remove(t, e); return false;
}
inline Stand setzeAlle(const std::vector<std::filesystem::path>& v, bool an) { if (v.empty()) return Stand::KeinSpiel; bool gut = true; for (auto& p : v) gut &= setze(p, an); return gut ? Stand::Gut : Stand::Fehler; }
}
