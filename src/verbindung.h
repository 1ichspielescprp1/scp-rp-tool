// Ist GMod gerade mit einem Server verbunden? Das zeigen zwei Dateien, die das Spiel selbst schreibt, ganz ohne Bildschirmlesen:
// cache\demoheader.tmp entsteht beim Verbinden neu, GameState.txt beim Verlassen. In der ersten stehen auch Name und Map des Servers.
// So erkennt das Tool, ob es wirklich der SCP-RP-Server ist. Auf jedem anderen wird nichts gelesen, gezaehlt oder gezeigt.
#pragma once
#include "lesen.h"

namespace verbindung {
enum class Stand { Unklar, Drin, Draussen };
// Alles in ms seit 1970, 0 = gibt es nicht. gelesen = wann zuletzt Position oder Anzeigen aus dem Spiel zu sehen waren.
inline Stand deute(Zeit verbunden, Zeit verlassen, Zeit spielstart, Zeit gelesen) {
    if (gelesen && gelesen > std::max(verlassen, spielstart) + 6000) return Stand::Drin; // steht die Anzeige noch da, ist man noch drin
    if (!verbunden && !verlassen) return Stand::Unklar;
    return verbunden > verlassen && verbunden > spielstart ? Stand::Drin : Stand::Draussen;
}
inline Zeit ausFt(const FILETIME& f) { ULARGE_INTEGER u; u.LowPart = f.dwLowDateTime; u.HighPart = f.dwHighDateTime; return (Zeit)(u.QuadPart / 10000) - 11644473600000LL; }
inline Zeit wann(const std::filesystem::path& p) { WIN32_FILE_ATTRIBUTE_DATA d; return GetFileAttributesExW(p.c_str(), GetFileExInfoStandard, &d) ? ausFt(d.ftLastWriteTime) : 0; }
inline Zeit startVon(DWORD pid) { Zeit r = 0; if (HANDLE h = OpenProcess(PROCESS_QUERY_LIMITED_INFORMATION, FALSE, pid)) { FILETIME a, b, c, d; if (GetProcessTimes(h, &a, &b, &c, &d)) r = ausFt(a); CloseHandle(h); } return r; }

struct Wo { std::string name, map, lade; bool da() const { return !map.empty(); } };
// Die Datei ist ein Bitstrom, der Text kann mitten in einem Byte anfangen. Hinter "garrysmod" stehen Map, Himmel, Servername und Ladebildschirm.
inline Wo leseWo(const std::string& b) {
    static const std::string marke("garrysmod\0", 10); std::string d(b.size(), 0);
    for (int s = 0; s < 8; s++) {
        for (size_t i = 0; i < b.size(); i++) d[i] = (char)(((unsigned char)b[i] >> s) | (s && i + 1 < b.size() ? (unsigned char)b[i + 1] << (8 - s) : 0));
        for (size_t p = 0; (p = d.find(marke, p)) != d.npos;) {
            p += marke.size(); size_t i = p; std::string v[4]; bool ok = true; for (auto& w : v) { const size_t e = d.find('\0', i); if (e == d.npos || e - i > 300) { ok = false; break; } w = d.substr(i, e - i); i = e + 1; }
            if (!ok || v[0].empty() || v[0].size() > 63) continue; for (char c : v[0]) ok &= isalnum((unsigned char)c) || c == '_' || c == '-' || c == '.'; if (ok) return { v[2], v[0], v[3] };
        }
    } return {};
}
// ModernGaming hat mehrere Server. Nur SCP-RP zaehlt: am Namen oder an der Map zu erkennen.
inline bool richtig(const Wo& w) {
    auto kl = [](std::string s) { for (auto& c : s) c = (char)tolower((unsigned char)c); return s; }; const auto n = kl(w.name), l = kl(w.lade);
    return kl(w.map).rfind("rp_mg_", 0) == 0 || ((n.find("scp-rp") != n.npos || n.find("scprp") != n.npos) && (n.find("\xe2\x98\x85 mg \xe2\x98\x85") != n.npos || l.find("modern-gaming.net") != l.npos));
}
inline Wo leseDatei(const std::filesystem::path& p) { std::ifstream f(p, std::ios::binary); std::string s(16384, 0); f.read(s.data(), (std::streamsize)s.size()); s.resize((size_t)f.gcount()); return leseWo(s); }

class Waechter {
    std::vector<std::filesystem::path> o_; DWORD pid_ = 0; Zeit start_ = 0, zuletzt_ = 0; Stand s_ = Stand::Unklar; Wo wo_; Zeit woZeit_ = 0; bool fremd_ = false;
public:
    bool fremd() const { return fremd_; } const Wo& wo() const { return wo_; }
    void ordner(std::vector<std::filesystem::path> v) { o_ = std::move(v); zuletzt_ = 0; } // die garrysmod-Ordner
    Stand sieh(DWORD pid, Zeit jetzt, Zeit gelesen) {
        if (!pid) { pid_ = 0; zuletzt_ = 0; fremd_ = false; return s_ = Stand::Unklar; } if (pid != pid_) { pid_ = pid; start_ = startVon(pid); zuletzt_ = 0; } if (jetzt - zuletzt_ < 1000 && jetzt >= zuletzt_) return s_; zuletzt_ = jetzt;
        Zeit a = 0, b = 0; std::filesystem::path neu; for (auto& p : o_) { const auto q = p / L"cache" / L"demoheader.tmp"; if (const Zeit t = wann(q); t > a) { a = t; neu = q; } b = std::max(b, wann(p / L"GameState.txt")); }
        s_ = deute(a, b, start_, gelesen); const bool hier = a > b && a > start_; // seit diesem Spielstart verbunden
        if (!hier) { fremd_ = false; wo_ = {}; woZeit_ = 0; return s_; } if (a != woZeit_ || !wo_.da()) { wo_ = leseDatei(neu); woZeit_ = a; }
        fremd_ = wo_.da() ? !richtig(wo_) : jetzt - a < 20000; return s_; // die ersten Sekunden ist die Datei noch nicht fertig, solange wird gewartet
    }
};
}
