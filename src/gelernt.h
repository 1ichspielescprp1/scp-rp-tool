// Was von Hand eingetragen wurde, merkt sich das Tool: welcher verlesene Text welches Item war, und neue Namen schon nach dem ersten Mal.
// Am Bild selbst laesst sich nichts lernen, das Item ist oft winzig oder gar nicht drauf. Verlaesslich ist nur der Schriftzug.
#pragma once
#include "lokal.h"
class Gelernt {
public:
    struct Zeile { Zeit id = 0; std::wstring las, name; }; // name leer = gelesen, aber noch nicht eingetragen. las leer = nur der Name
    std::vector<Zeile> liste;
    void lade(const std::filesystem::path& p) {
        pfad_ = p; liste.clear(); std::ifstream f(p); std::string s; while (std::getline(f, s)) { if (!s.empty() && s.back() == '\r') s.pop_back(); const auto a = s.find('\t'), b = a == s.npos ? a : s.find('\t', a + 1); if (b == s.npos) continue; Zeile q{ _strtoi64(s.c_str(), nullptr, 10), weit(s.substr(a + 1, b - a - 1)), weit(s.substr(b + 1)) }; if (q.id && !(q.las.empty() && q.name.empty())) liste.push_back(q); }
    }
    // Die KI hat etwas gelesen, das keinen bekannten Namen ergab.
    void gelesen(Zeit id, const std::wstring& t) { const auto s = rein(t); if (norm(s).size() < 3) return; for (auto& q : liste) if (q.id == id && norm(q.las) == norm(s)) return; std::wstring n; for (auto& q : liste) if (q.id == id && !q.name.empty()) n = q.name; if (!n.empty() && !taugt(s, n)) return; liste.push_back({ id, s, n }); kuerze(); merke(); }
    // Von Hand eingetragen. vorher = was das Tool selbst dort stehen hatte. Ein zweites Mal fuer denselben Fund ersetzt das erste.
    void eintrag(Zeit id, const std::wstring& vorher, const std::wstring& name) {
        const auto n = rein(name); if (n.empty()) { if (!hat(id)) return; std::erase_if(liste, [&](auto& q) { return q.id == id && q.las.empty(); }); for (auto& q : liste) if (q.id == id) q.name.clear(); merke(); return; } // das Gelesene bleibt fuer spaeter
        if (const auto v = rein(vorher); norm(v).size() >= 3) { bool da = false; for (auto& q : liste) da |= q.id == id && norm(q.las) == norm(v); if (!da) liste.push_back({ id, v, L"" }); }
        std::erase_if(liste, [&](auto& q) { return q.id == id && (q.las.empty() || norm(q.las) == norm(n)); }); for (auto& q : liste) if (q.id == id) q.name = taugt(q.las, n) ? n : L"";
        liste.push_back({ id, L"", n }); kuerze(); merke();
    }
    // Nur wenn derselbe Text noch nie etwas anderes war.
    std::wstring finde(const std::wstring& t) const { const auto s = norm(t); std::wstring r; if (s.size() < 3) return r; for (auto& q : liste) if (!q.name.empty() && !q.las.empty() && norm(q.las) == s && lokal::ziffern(q.las) == lokal::ziffern(t)) { if (r.empty()) r = q.name; else if (norm(r) != norm(q.name)) return {}; } return r; }
    bool hat(Zeit id) const { for (auto& q : liste) if (q.id == id && !q.name.empty()) return true; return false; }
    std::set<std::wstring> namen() const { std::set<std::wstring> r; for (auto& q : liste) if (q.las.empty()) r.insert(q.name); return r; }
    int fehler() const { std::set<std::wstring> r; for (auto& q : liste) if (!q.las.empty() && !finde(q.las).empty()) r.insert(norm(q.las)); return (int)r.size(); }
    void vergiss() { liste.clear(); merke(); }
    // "Keycard - Level" kann 1, 2 oder 3 sein: fehlt nur die Zahl, sagt der Text nichts.
    static bool taugt(const std::wstring& las, const std::wstring& name) {
        const auto a = norm(las), b = norm(name); if (a.size() < 3 || a == b) return false; if (!lokal::ziffern(name).empty() && lokal::ziffern(las) != lokal::ziffern(name)) { auto ohne = [](const std::wstring& s) { std::wstring r; for (wchar_t c : s) if (!iswdigit(c)) r += c; return r; }; const auto x = ohne(a), y = ohne(b); if (y.size() >= 4 && (lokal::passtZu(x, y) || y.find(x) != y.npos || x.find(y) != x.npos)) return false; } return true;
    }
private:
    std::filesystem::path pfad_;
    static std::wstring rein(const std::wstring& t) { std::wstring r; for (wchar_t c : t) r += c < 32 ? L' ' : c; return trim(r.substr(0, 60)); }
    void kuerze() { if (liste.size() > 4000) liste.erase(liste.begin(), liste.begin() + (liste.size() - 4000)); }
    void merke() const { if (pfad_.empty()) return; const auto neu = std::filesystem::path(pfad_) += L".neu"; { std::ofstream f(neu); for (auto& q : liste) f << q.id << '\t' << utf8(q.las) << '\t' << utf8(q.name) << '\n'; if (!f.flush()) return; } MoveFileExW(neu.c_str(), pfad_.c_str(), MOVEFILE_REPLACE_EXISTING); }
};
