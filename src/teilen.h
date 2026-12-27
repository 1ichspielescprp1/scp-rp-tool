// Funde teilen: eine JSON-Datei je Export. Was von anderen kommt, liegt getrennt von den eigenen Funden im Ordner "geteilt"
// (eine Datei je Person) und wird nur beim Auswerten dazugezaehlt. So geht nie etwas Eigenes verloren und alles laesst sich wieder herausnehmen.
// Die Dateien kommen von anderen Leuten: Alles wird geprueft, was nicht passt, faellt weg.
#pragma once
#include "ki_aus.h"
#include "schrank.h"
#include <random>

struct Person { std::wstring id, name; Zeit stand = 0; bool an = true; std::vector<Suche> suchen; Menge waffen; std::vector<Schrank> schraenke; int funde() const { int n = 0; for (auto& s : suchen) n += s.erg == Erg::Fund; return n; } };

class Teilen {
public:
    static constexpr size_t MAX_DATEI = 40u << 20, MAX_SUCHEN = 300000, MAX_PERSONEN = 100;
    std::filesystem::path ordner; std::wstring id, name; std::vector<Person> personen; std::filesystem::path gemeinsam; std::set<std::wstring> ohne; int fassung = 0; // fassung zaehlt jede Aenderung

    static bool gueltigeId(const std::wstring& s) { return s.size() == 16 && s.find_first_not_of(L"0123456789abcdef") == s.npos; }
    static std::wstring neueId() { std::random_device r; wchar_t b[20]; swprintf_s(b, L"%08x%08x", (unsigned)r(), (unsigned)r()); return b; }
    static std::wstring rein(std::wstring s, size_t laenge) { for (auto& c : s) if (c < 32 || c == L';' || c == 0x7f || (c >= 0x200b && c <= 0x200f) || (c >= 0x2028 && c <= 0x202e) || c == 0xfeff) c = L' '; s = trim(s); if (s.size() > laenge) s = trim(s.substr(0, laenge)); return s; }

    // ---- schreiben ----
    static std::string alsText(const std::vector<Person>& v) { // eine Suche je Zeile, damit man die Datei auch so lesen kann
        auto zahl = [](double d) { char b[32]; sprintf_s(b, "%.1f", d); return std::string(b); }; std::string r = "{\"fundbuch\":1,\"personen\":[";
        for (size_t i = 0; i < v.size(); i++) {
            auto& p = v[i]; r += (i ? ",\r\n{" : "\r\n{"); r += "\"id\":" + jsonText(p.id) + ",\"name\":" + jsonText(p.name) + ",\"stand\":" + std::to_string(p.stand) + (p.an ? "" : ",\"aus\":true") + ",\r\n\"waffen\":["; bool k = false; for (auto& w : p.waffen) { r += (k ? "," : "") + jsonText(w); k = true; }
            r += "],\r\n\"schraenke\":["; k = false; for (auto& s : p.schraenke) { r += (k ? ",\r\n" : "\r\n"); r += "{\"ort\":" + jsonText(s.ort) + ",\"karte\":" + jsonText(s.karte) + ",\"pos\":[" + zahl(s.p.x) + "," + zahl(s.p.y) + "," + zahl(s.p.z) + "],\"gier\":" + zahl(s.gier * 180 / 3.14159265) + "}"; k = true; }
            r += "],\r\n\"suchen\":["; k = false;
            for (auto& s : p.suchen) {
                r += (k ? ",\r\n" : "\r\n"); k = true; r += "{\"id\":" + std::to_string(s.id) + ",\"ort\":" + jsonText(s.ort) + ",\"ergebnis\":" + jsonText(Buch::ergText(s.erg)); if (!s.item.empty()) r += ",\"item\":" + jsonText(s.item); if (!s.zone.empty() && s.zone != L"?") r += ",\"zone\":" + jsonText(s.zone);
                if (s.pos) r += ",\"karte\":" + jsonText(s.karte) + ",\"pos\":[" + zahl(s.pos->x) + "," + zahl(s.pos->y) + "," + zahl(s.pos->z) + "]"; if (s.pos && s.blick) r += ",\"blick\":" + jsonText(strahlText(*s.blick)); r += "}";
            }
            r += "]}";
        }
        return r + "\r\n]}\r\n";
    }
    // ---- lesen: leer = keine Datei vom SCP-RP-Tool ----
    static std::optional<std::vector<Person>> ausText(const std::string& text) {
        using namespace winrt::Windows::Data::Json; if (text.size() > MAX_DATEI) return {}; std::vector<Person> v;
        try {
            JsonObject o{ nullptr }; std::string t = text.rfind("\xEF\xBB\xBF", 0) == 0 ? text.substr(3) : text; if (!JsonObject::TryParse(winrt::to_hstring(t), o) || (int)o.GetNamedNumber(L"fundbuch", 0) < 1) return {};
            auto str = [](const JsonObject& q, const wchar_t* n, size_t l) { auto w = q.TryLookup(n); return w && w.ValueType() == JsonValueType::String ? rein(std::wstring(w.GetString()), l) : std::wstring(); };
            auto num = [](const JsonObject& q, const wchar_t* n) { auto w = q.TryLookup(n); double d = w && w.ValueType() == JsonValueType::Number ? w.GetNumber() : 0; return std::isfinite(d) && std::abs(d) < 9e15 ? d : 0; };
            auto ort = [](const JsonObject& q) -> std::optional<Ort3> { auto w = q.TryLookup(L"pos"); if (!w || w.ValueType() != JsonValueType::Array || w.GetArray().Size() != 3) return {}; double d[3]; for (int i = 0; i < 3; i++) { auto e = w.GetArray().GetAt(i); if (e.ValueType() != JsonValueType::Number) return {}; d[i] = e.GetNumber(); if (!std::isfinite(d[i]) || std::abs(d[i]) > 40000) return {}; } return Ort3{ d[0], d[1], d[2] }; };
            auto liste = [](const JsonObject& q, const wchar_t* n) { auto w = q.TryLookup(n); return w && w.ValueType() == JsonValueType::Array ? w.GetArray() : JsonArray(); };
            const Zeit spaet = Buch::jetzt() + 2 * 86400000LL;
            for (auto e : liste(o, L"personen")) {
                if (v.size() >= MAX_PERSONEN) break; if (e.ValueType() != JsonValueType::Object) continue; auto q = e.GetObject(); Person p; p.id = str(q, L"id", 16); if (!gueltigeId(p.id)) continue; bool da = false; for (auto& x : v) da |= x.id == p.id; if (da) continue;
                p.name = str(q, L"name", 24); if (p.name.empty() || p.name == L"Ohne Namen") p.name = L"Kollege"; p.stand = std::clamp((Zeit)num(q, L"stand"), 0LL, spaet); p.an = !q.GetNamedBoolean(L"aus", false);
                for (auto w : liste(q, L"waffen")) if (w.ValueType() == JsonValueType::String && p.waffen.size() < 500) if (auto n = rein(std::wstring(w.GetString()), 47); !n.empty()) p.waffen.insert(n);
                for (auto w : liste(q, L"schraenke")) if (w.ValueType() == JsonValueType::Object && p.schraenke.size() < 20000) { auto s = w.GetObject(); Schrank c; c.ort = str(s, L"ort", 47); c.karte = str(s, L"karte", 60); auto po = ort(s); if (!po || c.ort.empty() || c.karte.empty()) continue; c.p = *po; c.gier = float(std::remainder(num(s, L"gier"), 360.) * 3.14159265 / 180); p.schraenke.push_back(c); }
                std::set<Zeit> ids; for (auto w : liste(q, L"suchen")) if (w.ValueType() == JsonValueType::Object && p.suchen.size() < MAX_SUCHEN) {
                    auto s = w.GetObject(); Suche x; x.id = (Zeit)num(s, L"id"); if (x.id < 1000000000000LL || x.id > spaet || ids.count(x.id)) continue; x.ort = str(s, L"ort", 47); if (x.ort.empty()) continue;
                    auto er = str(s, L"ergebnis", 20); bool k = false; for (auto g : { Erg::Fund, Erg::Muell, Erg::Nichts }) if (er == Buch::ergText(g)) { x.erg = g; k = true; } if (!k) continue; if (x.erg == Erg::Fund) x.item = str(s, L"item", 47); x.zone = str(s, L"zone", 40); if (x.zone == L"?") x.zone.clear();
                    x.pos = ort(s); if (x.pos) { x.karte = str(s, L"karte", 60); if (x.karte.empty()) x.pos.reset(); else if (auto b = strahlAus(str(s, L"blick", 120)); b && std::isfinite(b->auge.x) && std::isfinite(b->auge.y) && std::isfinite(b->auge.z) && std::isfinite(b->nick) && std::isfinite(b->gier) && std::abs(b->nick) <= 90 && std::abs(b->gier) <= 360) x.blick = b; }
                    ids.insert(x.id); p.suchen.push_back(std::move(x));
                }
                std::sort(p.suchen.begin(), p.suchen.end(), [](auto& a, auto& b) { return a.id < b.id; }); v.push_back(std::move(p));
            }
        } catch (const winrt::hresult_error&) { return {}; }
        return v;
    }
    static std::optional<std::string> liesDatei(const std::filesystem::path& p) { std::error_code e; auto g = std::filesystem::file_size(p, e); if (e || g > MAX_DATEI) return {}; std::ifstream f(p, std::ios::binary); std::string s((std::istreambuf_iterator<char>(f)), {}); return f.bad() ? std::nullopt : std::optional(std::move(s)); }
    static bool schreibe(const std::filesystem::path& p, const std::string& s) { std::error_code e; if (p.has_parent_path()) std::filesystem::create_directories(p.parent_path(), e); auto t = p; t += L".neu"; { std::ofstream f(t, std::ios::binary | std::ios::trunc); f << s; f.flush(); if (!f) { f.close(); std::filesystem::remove(t, e); return false; } } if (MoveFileExW(t.c_str(), p.c_str(), MOVEFILE_REPLACE_EXISTING | MOVEFILE_WRITE_THROUGH)) return true; std::filesystem::remove(t, e); return false; }

    // ---- Ablage ----
    std::filesystem::path ab() const { return ordner / L"geteilt"; }
    bool merkeMich() { return schreibe(ab() / L"ich.json", "{\"id\":" + jsonText(id) + ",\"name\":" + jsonText(name) + (gemeinsam.empty() ? "" : ",\"ordner\":" + jsonText(gemeinsam.wstring())) + ohneText() + "}\r\n"); }
    std::string ohneText() const { if (ohne.empty()) return ""; std::string s; for (auto& i : ohne) s += (s.empty() ? "" : ",") + jsonText(i); return ",\"ohne\":[" + s + "]"; }
    void lade(const std::filesystem::path& o) {
        ordner = o; personen.clear(); id.clear(); name.clear(); gemeinsam.clear(); bool alt1 = false; ohne.clear(); fassung++; if (auto t = liesDatei(ab() / L"ich.json")) try { using namespace winrt::Windows::Data::Json; JsonObject q{ nullptr }; if (JsonObject::TryParse(winrt::to_hstring(*t), q)) { id = q.GetNamedString(L"id", L""); name = rein(std::wstring(q.GetNamedString(L"name", L"")), 24); gemeinsam = std::wstring(q.GetNamedString(L"ordner", L"")); alt1 = q.HasKey(L"live"); for (auto w : q.GetNamedArray(L"ohne", JsonArray())) if (w.ValueType() == JsonValueType::String && gueltigeId(std::wstring(w.GetString()))) ohne.insert(std::wstring(w.GetString())); } } catch (const winrt::hresult_error&) {}
        if (!gueltigeId(id)) id = neueId(); std::error_code e; if (alt1) merkeMich(); // der Code der frueheren Live-Verbindung kommt weg
        for (std::filesystem::directory_iterator i(ab(), e), z; !e && i != z; i.increment(e)) if (i->path().extension() == L".json" && gueltigeId(i->path().stem().wstring())) if (auto t = liesDatei(i->path())) if (auto v = ausText(*t)) for (auto& p : *v) if (p.id == i->path().stem() && p.id != id) personen.push_back(std::move(p));
        std::sort(personen.begin(), personen.end(), [](auto& a, auto& b) { return a.name < b.name; });
    }
    bool sichere(const Person& p) const { return schreibe(ab() / (p.id + L".json"), alsText({ p })); }
    void entferne(const std::wstring& wer) { if (!gueltigeId(wer)) return; std::error_code e; std::filesystem::remove(ab() / (wer + L".json"), e); std::erase_if(personen, [&](auto& p) { return p.id == wer; }); fassung++; }

    // ---- holen: je Person gilt immer der neueste Stand. Damit kommen auch Korrekturen an, und nichts zaehlt doppelt. ----
    struct Geholt { bool gelesen = false, eigene = false, gespeichert = true; int neu = 0, funde = 0, aktuell = 0; std::vector<std::wstring> wer; Suche fund; std::wstring von; };
    Geholt hole(const std::string& text) {
        auto v = ausText(text); if (!v) return {}; for (auto& p : *v) ohne.erase(p.id); return hole(std::move(*v)); // von Hand geholt gilt auch wieder fuer den Abgleich
    }
    Geholt hole(std::vector<Person> v, bool auchLeere = false) {
        Geholt g; g.gelesen = true;
        for (auto& p : v) {
            if (p.id == id) { g.eigene = true; continue; } if (!auchLeere && p.suchen.empty() && p.schraenke.empty()) continue; Person* alt = nullptr; for (auto& q : personen) if (q.id == p.id) alt = &q; p.an = alt ? alt->an : true;
            if (alt && alt->stand >= p.stand) { g.aktuell++; continue; } if (!alt && personen.size() >= MAX_PERSONEN) continue;
            std::set<Zeit> da; if (alt) for (auto& s : alt->suchen) da.insert(s.id); int n = 0, f = 0; for (auto& s : p.suchen) if (!da.count(s.id)) { n++; if (s.erg == Erg::Fund) { f++; if (s.id > g.fund.id) { g.fund = s; g.von = p.name; } } }
            if (!sichere(p)) { g.gespeichert = false; continue; } g.neu += n; g.funde += f; g.wer.push_back(p.name); if (alt) *alt = std::move(p); else personen.push_back(std::move(p));
        }
        std::sort(personen.begin(), personen.end(), [](auto& a, auto& b) { return a.name < b.name; }); fassung++; return g;
    }

    // ---- Abgleich ueber einen gemeinsamen Ordner: jeder schreibt nur seine eigene Datei, "fundbuch-<kennung>.json" ----
    static std::filesystem::path inOrdner(const std::filesystem::path& o, const std::wstring& id) { return o / (L"fundbuch-" + id + L".json"); }
    static std::wstring ausName(const std::filesystem::path& p) { auto n = p.stem().wstring(); return p.extension() == L".json" && n.rfind(L"fundbuch-", 0) == 0 && gueltigeId(n.substr(9)) ? n.substr(9) : L""; }
    // Was sich seit dem letzten Mal geaendert hat. Eine Datei darf nur die Person enthalten, nach der sie heisst.
    struct Ordnerblick {
        std::map<std::wstring, std::pair<long long, uintmax_t>> kennt; std::map<std::wstring, int> kaputt;
        std::vector<Person> neues(const std::filesystem::path& o, const std::wstring& ich) {
            std::vector<Person> r; std::error_code e; int n = 0;
            for (std::filesystem::directory_iterator i(o, e), z; !e && i != z && n < 1000; i.increment(e)) {
                n++; const auto id = ausName(i->path()); if (id.empty() || id == ich) continue; std::error_code f; const auto g = i->file_size(f); const auto t = i->last_write_time(f).time_since_epoch().count(); if (f) continue; const std::pair<long long, uintmax_t> k{ (long long)t, g }; if (auto a = kennt.find(id); a != kennt.end() && a->second == k) continue;
                auto s = liesDatei(i->path()); auto v = s ? ausText(*s) : std::nullopt; if (!v) { if (++kaputt[id] >= 5) { kennt[id] = k; kaputt[id] = 0; } continue; } // vielleicht noch nicht fertig uebertragen
                kennt[id] = k; kaputt[id] = 0; for (auto& p : *v) if (p.id == id) r.push_back(std::move(p));
            }
            return r;
        }
    };
    Person ich(const Buch& b, const Schraenke& s) const { Person p; p.id = id; p.name = name.empty() ? L"Kollege" : name; p.stand = Buch::jetzt(); p.waffen = b.waffen; p.schraenke = s.liste; for (auto& x : b.liste) if (x.erg != Erg::Unklar) p.suchen.push_back(x); return p; }

    // ---- Schreibweisen angleichen, damit "Mülleimer" und "Mulleimer" ein Ort sind ----
    void gleicheAn(const Buch& b) {
        std::vector<std::wstring> orte, items; auto dazu = [](std::vector<std::wstring>& v, const std::wstring& s) { if (!s.empty() && std::find(v.begin(), v.end(), s) == v.end()) v.push_back(s); }; for (auto& s : b.liste) { dazu(orte, s.ort); dazu(items, s.item); } std::map<std::wstring, std::wstring> mo, mi;
        auto n = [&](std::vector<std::wstring>& bekannt, std::map<std::wstring, std::wstring>& m, std::wstring& s) { if (s.empty()) return; auto i = m.find(s); if (i == m.end()) { const bool it = &m == &mi; auto z = it ? einheitlich(s) : s; if (std::find(bekannt.begin(), bekannt.end(), z) == bekannt.end()) { bool da = it && (buchName(z) || std::find(serverNamen().begin(), serverNamen().end(), z) != serverNamen().end()); /* echte Namen nie zusammenwerfen */ if (da) bekannt.push_back(z); else for (auto& k : bekannt) if (gleicherName(k, s)) { z = k; da = true; break; } if (!da) bekannt.push_back(z); } i = m.emplace(s, z).first; } s = i->second; };
        for (auto& p : personen) { for (auto& s : p.suchen) { n(orte, mo, s.ort); n(items, mi, s.item); } for (auto& s : p.schraenke) n(orte, mo, s.ort); Menge w; for (auto x : p.waffen) { n(items, mi, x); w.insert(x); } p.waffen = std::move(w); }
    }
};
