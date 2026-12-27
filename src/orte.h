// Eigene Orte fuers Navi: Name und Stelle auf dem Boden, je Karte. Liegt in orte.csv.
#pragma once
#include "kern.h"
struct EigenerOrt { int id = 0; std::wstring name, karte; Ort3 p; }; // p = Boden
class Orte {
public:
    std::vector<EigenerOrt> v;
    static constexpr size_t MAX = 500, NAME = 40;
    static std::wstring rein(std::wstring s) { for (auto& c : s) if (c < 32 || c == L';') c = L' '; s = trim(s); if (s.size() > NAME) s = trim(s.substr(0, NAME)); return s; }
    const EigenerOrt* finde(int id) const { for (auto& o : v) if (o.id == id) return &o; return nullptr; }
    std::wstring freierName(std::wstring n, const std::wstring& karte, int ausser = 0) const { // leer: Ort 1, Ort 2 ... Gibt es den Namen schon, kommt eine Zahl dahinter
        auto da = [&](const std::wstring& s) { for (auto& o : v) if (o.id != ausser && o.karte == karte && klein(o.name) == klein(s)) return true; return false; };
        n = rein(n); const bool leer = n.empty(); if (leer) n = L"Ort"; else if (!da(n)) return n; for (int i = leer ? 1 : 2;; i++) { auto s = n + L" " + std::to_wstring(i); if (!da(s)) return s; }
    }
    int dazu(const std::wstring& name, const std::wstring& karte, const Ort3& p) { if (v.size() >= MAX || karte.empty()) return 0; int id = 1; for (auto& o : v) id = std::max(id, o.id + 1); v.push_back({ id, freierName(name, karte), karte, p }); return id; }
    bool nenne(int id, const std::wstring& name) { const auto n = rein(name); if (n.empty()) return false; for (auto& o : v) if (o.id == id) { o.name = freierName(n, o.karte, id); return true; } return false; }
    void weg1(int id) { std::erase_if(v, [&](auto& o) { return o.id == id; }); }
    bool speichere(const std::filesystem::path& d) const { // erst daneben schreiben, dann tauschen: ein Absturz laesst die alte Datei heil
        auto t = d; t += L".neu"; { std::ofstream f(t, std::ios::binary | std::ios::trunc); f << "\xEF\xBB\xBFNr;Name;Karte;X;Y;Z\r\n"; for (auto& o : v) { char b[96]; sprintf_s(b, "%.1f;%.1f;%.1f", o.p.x, o.p.y, o.p.z); f << o.id << ';' << utf8(o.name) << ';' << utf8(o.karte) << ';' << b << "\r\n"; } f.flush(); if (!f) return false; }
        return MoveFileExW(t.c_str(), d.c_str(), MOVEFILE_REPLACE_EXISTING | MOVEFILE_WRITE_THROUGH) != 0;
    }
    void lade(const std::filesystem::path& d) {
        v.clear(); std::ifstream f(d, std::ios::binary); std::string z; std::set<int> ids; while (std::getline(f, z) && v.size() < MAX) {
            while (!z.empty() && (z.back() == '\r' || z.back() == '\n')) z.pop_back(); std::vector<std::string> t(1); for (char c : z) if (c == ';') t.emplace_back(); else t.back() += c; if (t.size() != 6) continue; EigenerOrt o; o.id = atoi(t[0].c_str()); if (o.id <= 0 || !ids.insert(o.id).second) continue;
            o.name = rein(weit(t[1])); o.karte = weit(t[2]); char* e[3]{}; o.p = { strtod(t[3].c_str(), &e[0]), strtod(t[4].c_str(), &e[1]), strtod(t[5].c_str(), &e[2]) }; if (o.name.empty() || o.karte.empty() || e[0] == t[3].c_str() || e[1] == t[4].c_str() || e[2] == t[5].c_str() || !(std::abs(o.p.x) < 40000 && std::abs(o.p.y) < 40000 && std::abs(o.p.z) < 40000)) continue; v.push_back(o); }
    }
private:
    static std::wstring klein(std::wstring s) { for (auto& c : s) c = (wchar_t)(uintptr_t)CharLowerW((LPWSTR)(uintptr_t)c); return s; }
};

// Eingaenge, die jeder auf dieser Karte sucht: immer die Stelle vor der ersten Tuer, von der Gangseite aus. Hat eine Zelle einen Vorraum, zaehlt die Tuer zum Vorraum und nicht das Tor zur Zelle.
// Welche Tuer zu welchem SCP gehoert, sagen die Schilder im Gang (karte.h, scpSchild). Die Tuernamen luegen: auf Area-14 heisst das Tor von SCP-939 noch "914_containment_door" und das von SCP-966 "457_door".
// Die Nummern fangen bei 100000 an, damit sie nie mit eigenen Orten zusammenstossen, und jede Karte hat ihre eigenen tausend.
constexpr int FEST_AB = 100000;
inline const std::vector<EigenerOrt>& festeOrte(const std::wstring& karte) {
    using Liste = std::vector<std::pair<const wchar_t*, Ort3>>; static const auto bau = [](int ab, const wchar_t* k, const Liste& v) { std::vector<EigenerOrt> r; for (auto& [n, p] : v) r.push_back({ ab + (int)r.size(), n, k, p }); return r; };
    static const std::vector<EigenerOrt> leer, site27 = bau(FEST_AB, L"rp_mg_site27", {
        { L"Bunker", { -5891, 8671, -2266 } },
        { L"D-Trakt", { -4650, 10245, -2266 } },
        { L"Medbay", { -6539, 8941, -2266 } },
        { L"Schießstand", { -3834, 8255, -2266 } },
        { L"SCP-002", { -9191, 3239, -2266 } },
        { L"SCP-008", { -8872, 1457, -2266 } },
        { L"SCP-012", { -1790, 9312, -2266 } },
        { L"SCP-035", { -8247, 2258, -2266 } },
        { L"SCP-049", { -6759, 201, -2650 } },
        { L"SCP-079", { -9191, 1991, -2266 } },
        { L"SCP-087", { 4834, -1448, -95 } },
        { L"SCP-096", { -3761, 3239, -2266 } },
        { L"SCP-106", { -8566, 3863, -2266 } },
        { L"SCP-120", { -7628, 653, -2650 } },
        { L"SCP-173", { -5088, 9804, -2266 } },
        { L"SCP-294", { -9157, -1240, -2266 } },
        { L"SCP-457", { -7716, 2514, -2650 } },
        { L"SCP-513", { -7628, 984, -2650 } },
        { L"SCP-527", { -7933, 6564, -2266 } },
        { L"SCP-682", { -6085, 1911, -2650 } },
        { L"SCP-914", { -3032, 10240, -2266 } },
        { L"SCP-939", { -5705, 681, -2650 } },
        { L"SCP-966", { -4651, 2348, -2266 } },
        { L"SCP-1162", { -7319, -401, -2650 } },
        { L"SCP-3199", { -7889, 656, -2650 } } });
    static const std::vector<EigenerOrt> area14 = bau(FEST_AB + 1000, L"rp_mg_area14_v6", {
        { L"Bunker", { 1598, -1598, -3051 } },
        { L"Cafeteria EZ", { 958, 3184, -3051 } },
        { L"Checkpoint EZ-HCZ", { 2513, 2909, -3051 } },
        { L"Checkpoint LCZ-HCZ", { 4433, -931, -3051 } },
        { L"D-Trakt", { 811, -291, -2923 } },
        { L"Gate A", { 542, 1672, -3051 } },
        { L"Gate B", { 2238, 4281, -3051 } },
        { L"Medbay", { 2513, -1571, -3051 } },
        { L"MTF & CT Baracke", { 5583, 1700, -3051 } },
        { L"Schießstand", { 3532, -95, -3051 } },
        { L"UHCZ Treppe", { 4926, 1904, -3051 } },
        { L"Verhörräume", { 261, -1689, -3051 } },
        { L"Warhead", { 2323, 2141, -3435 } },
        { L"SCP-005", { 2492, 494, -3051 } },
        { L"SCP-008", { 4651, 989, -3051 } },
        { L"SCP-012", { 5556, 1570, -3051 } },
        { L"SCP-035", { 6206, -1214, -3051 } },
        { L"SCP-049", { 4115, 1877, -3435 } },
        { L"SCP-079", { 4156, 178, -3435 } },
        { L"SCP-096", { 6461, 1400, -3051 } },
        { L"SCP-106", { 6481, 348, -3051 } },
        { L"SCP-173", { 1745, -131, -2923 } },
        { L"SCP-178", { 2443, 914, -3051 } },
        { L"SCP-207", { 2653, 914, -3051 } },
        { L"SCP-268", { 2561, 284, -3051 } },
        { L"SCP-330", { 3081, 557, -3051 } },
        { L"SCP-372", { 437, -1900, -3051 } },
        { L"SCP-457", { 6488, -931, -3051 } },
        { L"SCP-500", { 2492, 674, -3051 } },
        { L"SCP-513", { 2863, 914, -3051 } },
        { L"SCP-527", { 3972, 306, -3051 } },
        { L"SCP-650", { 2492, 283, -3051 } },
        { L"SCP-662", { 2560, 493, -3051 } },
        { L"SCP-682", { 1931, -1263, -3435 } },
        { L"SCP-914", { 1964, -3397, -3051 } },
        { L"SCP-939", { 2469, -355, -3435 } },
        { L"SCP-966", { 4926, 3184, -3051 } },
        { L"SCP-999", { 3081, 767, -3051 } },
        { L"SCP-1025", { 2560, 674, -3051 } },
        { L"SCP-1762", { 3018, 657, -3051 } },
        { L"SCP-3199", { 2323, 990, -3435 } },
        { L"SCP-74656", { -1358, -231, -2923 } } });
    return karte == L"rp_mg_site27" ? site27 : karte == L"rp_mg_area14_v6" ? area14 : leer;
}
// Die erste Fassung der Suche hat auf Area-14 geratene Eingaenge in orte.csv geschrieben, viele davon falsch. Mit der geprueften Liste sollen sie nicht doppelt danebenstehen.
// Weg kommt nur, was Name UND Stelle genau so hat, wie die alte Suche es geschrieben hat. Umbenannte, verschobene und selbst angelegte Orte bleiben. Gibt die Zahl der geloeschten zurueck.
inline int raeumeGeraten(Orte& o) {
    static const std::vector<std::pair<const wchar_t*, Ort3>> alt{
        { L"Bunker", { 1616, -1668, -3051 } }, { L"D-Trakt", { 208, -1688, -3051 } }, { L"Gate A", { 614, 1682, -3051 } }, { L"Gate B", { -6042, -5422, -188 } },
        { L"Kantine", { 592, 3260, -3139 } }, { L"Medbay", { -602, 338, -2923 } }, { L"SCP-008", { 4646, 1042, -3046 } }, { L"SCP-012", { 5520, 1596, -3051 } },
        { L"SCP-035", { 6182, -1262, -3051 } }, { L"SCP-049", { 4134, 1938, -3435 } }, { L"SCP-106", { 8166, 1106, -3499 } }, { L"SCP-173", { 2214, 210, -2907 } },
        { L"SCP-372", { 166, -1710, -3051 } }, { L"SCP-4016", { 5520, 1660, -3051 } }, { L"SCP-457", { 4902, 3218, -3051 } }, { L"SCP-527", { 4134, 338, -3051 } },
        { L"SCP-682", { 1424, -1156, -3435 } }, { L"SCP-914", { 1446, -622, -3435 } }, { L"Schießstand", { 7910, -2862, -3051 } }, { L"Warhead", { 2300, 2108, -3435 } } };
    const size_t n = o.v.size(); std::erase_if(o.v, [&](auto& q) { return q.karte == L"rp_mg_area14_v6" && !festeOrte(q.karte).empty() && std::any_of(alt.begin(), alt.end(), [&](auto& a) { return q.name == a.first && std::abs(q.p.x - a.second.x) < .06 && std::abs(q.p.y - a.second.y) < .06 && std::abs(q.p.z - a.second.z) < .06; }); }); return int(n - o.v.size());
}
