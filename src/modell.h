// Vollstaendiges 3D-Modell einer Karte: Waende, Decken, Tueren, Moebel, Bodenmarkierungen, Texturen und das echte Licht.
// Alles kommt aus der Workshop-Datei auf diesem PC. Sie wird nur gelesen. Das fertige Modell wird im Datenordner
// abgelegt, damit das Bauen nur einmal noetig ist.
#pragma once
#include "karte.h"
#include <atomic>
#include <thread>
#include <mutex>
#include <unordered_map>
#include <functional>

struct Modell {
    struct Ecke { float p[3]; int8_t n[4]; float uv[2]; uint16_t lm[2]; uint32_t id; };   // Welt
    struct EckeM { float p[3]; int8_t n[4]; uint16_t uv[2]; };                            // Gegenstand
    struct Teil { uint32_t start, zahl; int stoff; };
    enum Art : int { Dicht = 0, Loch = 1, Glas = 2, Leucht = 3 };
    struct Stoff { int bild; int art; int beidseitig; float farbe[4]; };
    struct Bild { int w, h, stufen, form; uint64_t start, zahl; };                         // form = DXGI_FORMAT
    struct Stufe { uint32_t teil0, teile; };
    struct Ding { Stufe st[4]; int stufen; float mitte[3], radius; };
    struct Platz { int ding; float m[12]; uint32_t licht; uint32_t id; float zu, zo; };    // ein aufgestellter Gegenstand
    struct Info { float p[3]; uint32_t art; };                                             // je Flaeche/Gegenstand: Punkt im Raum. art 1 = Boden, 2 = Tuer

    std::vector<Ecke> ecken; std::vector<uint32_t> folge; std::vector<Teil> welt;
    std::vector<EckeM> eckenM; std::vector<uint32_t> folgeM; std::vector<Teil> teileM;
    std::vector<Ding> dinge; std::vector<Platz> plaetze; std::vector<Info> info;
    std::vector<Stoff> stoffe; std::vector<Bild> bilder; std::vector<uint8_t> daten;
    std::vector<uint32_t> licht; int lichtW = 0, lichtH = 0; uint32_t mittel = 0xFF808080;
    struct Behaelter { char mdl[96]; int ding; float a[3], b[3]; };                       // durchsuchbare Sachen: nur die Form, Plaetze kommen vom Mitlesen
    std::vector<Behaelter> behaelter;
    std::string bericht;

    static constexpr uint32_t FASSUNG = 9;
    template <class F> void alles(F f) { f(ecken); f(folge); f(welt); f(eckenM); f(folgeM); f(teileM); f(dinge); f(plaetze); f(info); f(behaelter); f(stoffe); f(bilder); f(daten); f(licht); }
    bool schreibe(const std::filesystem::path& p, const std::string& schluessel) {
        std::error_code e; std::filesystem::create_directories(p.parent_path(), e); auto t = p; t += L".neu";
        { std::ofstream f(t, std::ios::binary); uint32_t v = FASSUNG, n = (uint32_t)schluessel.size(); f.write("FBMO", 4); f.write((char*)&v, 4); f.write((char*)&n, 4); f.write(schluessel.data(), n); f.write((char*)&lichtW, 4); f.write((char*)&lichtH, 4); f.write((char*)&mittel, 4);
          alles([&](auto& x) { uint64_t k = x.size(); f.write((char*)&k, 8); f.write((char*)x.data(), k * sizeof(x[0])); }); if (!f) { f.close(); std::filesystem::remove(t, e); return false; } }
        std::filesystem::rename(t, p, e); return !e;
    }
    bool lies(const std::filesystem::path& p, const std::string& schluessel) {
        std::error_code e; uint64_t gr = std::filesystem::file_size(p, e); if (e) return false;
        std::ifstream f(p, std::ios::binary); char k[4]; uint32_t v = 0, n = 0; f.read(k, 4); f.read((char*)&v, 4); f.read((char*)&n, 4);
        if (!f || memcmp(k, "FBMO", 4) || v != FASSUNG || n != schluessel.size()) return false;
        std::string s(n, 0); f.read(s.data(), n); if (s != schluessel) return false;
        f.read((char*)&lichtW, 4); f.read((char*)&lichtH, 4); f.read((char*)&mittel, 4); bool ok = (bool)f;
        alles([&](auto& x) { uint64_t z = 0; if (!ok) return; f.read((char*)&z, 8); if (!f || z * sizeof(x[0]) > gr) { ok = false; return; } x.resize((size_t)z); f.read((char*)x.data(), z * sizeof(x[0])); ok = (bool)f; });
        return ok && !ecken.empty();
    }
};

// ---------- Dateien finden: in der Karte eingepackt, in der Workshop-Datei, in den Spieldateien ----------
class Fundus {
public:
    struct Ort { int quelle; uint64_t o; uint32_t n, roh; uint16_t art; }; // art 0 = roh, 14 = LZMA
    std::vector<std::filesystem::path> quellen; std::unordered_map<std::string, Ort> da;
    static std::string klein(std::string s) { for (auto& c : s) { c = (char)tolower((unsigned char)c); if (c == '\\') c = '/'; } std::string r; for (char c : s) if (c != '/' || r.empty() || r.back() != '/') r += c; return r; }
    bool hat(const std::string& n) const { return da.count(n) > 0; }

    void paket(const std::filesystem::path& p) {
        std::ifstream f(p, std::ios::binary); char k[4]; if (!f.read(k, 4) || memcmp(k, "GMAD", 4)) return;
        int v = f.get(); f.seekg(16, std::ios::cur); auto wort = [&] { std::string s; std::getline(f, s, '\0'); return s; };
        if (v > 1) while (f && !wort().empty()) {} wort(); wort(); wort(); f.seekg(4, std::ios::cur);
        std::vector<std::pair<std::string, uint64_t>> d; uint32_t nr = 0;
        while (f.read((char*)&nr, 4) && nr && d.size() < 200000) { auto n = wort(); uint64_t g = 0; uint32_t c; f.read((char*)&g, 8); f.read((char*)&c, 4); d.push_back({ n, g }); }
        if (!f) return; uint64_t o = (uint64_t)f.tellg(); quellen.push_back(p); int q = (int)quellen.size() - 1;
        for (auto& [n, g] : d) { if (g < 0x7fffffff) da.insert({ klein(n), { q, o, (uint32_t)g, (uint32_t)g, 0 } }); o += g; }
    }
    // Zip-Verzeichnis im Paket-Teil der Karte
    void zip(const std::filesystem::path& p, uint64_t anfang, uint64_t gross) {
        std::ifstream f(p, std::ios::binary); if (gross < 22) return; uint64_t n = std::min<uint64_t>(gross, 66000); std::vector<uint8_t> e((size_t)n);
        f.seekg(anfang + gross - n); if (!f.read((char*)e.data(), n)) return;
        for (size_t i = (size_t)n - 22;; i--) {
            if (!memcmp(&e[i], "PK\5\6", 4)) {
                uint32_t g, o; memcpy(&g, &e[i + 12], 4); memcpy(&o, &e[i + 16], 4); if (g > gross || o > gross) return;
                std::vector<uint8_t> v(g); f.seekg(anfang + o); if (!f.read((char*)v.data(), g)) return;
                quellen.push_back(p); int q = (int)quellen.size() - 1;
                for (size_t k = 0; k + 46 <= v.size() && !memcmp(&v[k], "PK\1\2", 4);) {
                    uint16_t art, nl, xl, cl; uint32_t gep, roh, lo; memcpy(&art, &v[k + 10], 2); memcpy(&gep, &v[k + 20], 4); memcpy(&roh, &v[k + 24], 4); memcpy(&nl, &v[k + 28], 2); memcpy(&xl, &v[k + 30], 2); memcpy(&cl, &v[k + 32], 2); memcpy(&lo, &v[k + 42], 4);
                    if (k + 46 + nl > v.size()) break;
                    da[klein(std::string((char*)&v[k + 46], nl))] = { q, anfang + lo, gep, roh, (uint16_t)(art | 0x8000) }; k += 46 + nl + xl + cl;
                }
                return;
            }
            if (!i) return;
        }
    }
    void vpk(const std::filesystem::path& p) {
        std::ifstream f(p, std::ios::binary); uint32_t h[3]; if (!f.read((char*)h, 12) || h[0] != 0x55aa1234 || h[2] > 100000000) return; if (h[1] == 2) f.seekg(16, std::ios::cur);
        std::vector<char> t(h[2]); if (!f.read(t.data(), t.size())) return; size_t i = 0; std::map<int, int> q; std::wstring stamm = p.wstring(); stamm = stamm.substr(0, stamm.size() - 7);
        auto wort = [&] { std::string s; while (i < t.size() && t[i]) s += t[i++]; i++; return s; };
        for (std::string e; !(e = wort()).empty();) for (std::string o; !(o = wort()).empty();) for (std::string n; !(n = wort()).empty();) {
            if (i + 18 > t.size()) return; uint16_t vor, ar; uint32_t of, ln; memcpy(&vor, &t[i + 4], 2); memcpy(&ar, &t[i + 6], 2); memcpy(&of, &t[i + 8], 4); memcpy(&ln, &t[i + 12], 4); i += 18 + vor;
            if (vor || ar == 0x7fff || (e != "vtf" && e != "vmt" && e != "mdl" && e != "vvd" && e != "vtx")) continue;
            if (!q.count(ar)) { wchar_t b[16]; swprintf_s(b, L"%03d.vpk", ar); quellen.push_back(stamm + b); q[ar] = (int)quellen.size() - 1; }
            da.insert({ klein((o == " " ? "" : o + "/") + n + "." + e), { q[ar], of, ln, ln, 0 } });
        }
    }
    // Jeder Faden hat seine eigenen offenen Dateien.
    struct Hand { std::map<int, std::unique_ptr<std::ifstream>> f; };
    std::vector<uint8_t> lies(Hand& h, const std::string& n) const {
        auto i = da.find(n); if (i == da.end()) return {}; Ort o = i->second;
        auto& f = h.f[o.quelle]; if (!f) f = std::make_unique<std::ifstream>(quellen[o.quelle], std::ios::binary); f->clear();
        if (o.art & 0x8000) { uint8_t k[30]; f->seekg(o.o); if (!f->read((char*)k, 30) || memcmp(k, "PK\3\4", 4)) return {}; uint16_t a, b; memcpy(&a, k + 26, 2); memcpy(&b, k + 28, 2); o.o += 30 + a + b; o.art &= 0x7fff; }
        if (o.n > 300000000 || o.roh > 300000000) return {};
        std::vector<uint8_t> d(o.n); f->seekg(o.o); if (o.n && !f->read((char*)d.data(), o.n)) return {};
        if (o.art == 0) return d;
        if (o.art != 14 || d.size() < 9) return {};
        std::vector<uint8_t> r(o.roh); if (!Lzma::entpacke(&d[9], d.size() - 9, &d[4], r.data(), r.size())) return {}; return r;
    }
};

// ---------- Bauen ----------
class Modellbau {
public:
    std::function<void(float)> stand; // 0 bis 1
    std::atomic<bool>* halt = nullptr;
    std::vector<std::string> behaelter; // Formen, die zusaetzlich gebraucht werden
    std::vector<std::string> namen(const std::vector<std::string>& worte) const { std::vector<std::string> r; for (auto& [n, o] : fun_.da) if (n.size() > 4 && n.substr(n.size() - 4) == ".mdl") for (auto& w : worte) if (n.find(w, n.rfind('/') + 1) != n.npos) { r.push_back(n); break; } return r; }

    // Viele Treppen sind eingesetzte Formen, die Karte selbst kennt dort nur Luft. Hier kommen ihre Flaechen zum Draufsteigen, je drei Punkte in der Welt.
    using Tritt = std::array<std::array<float, 3>, 3>;
    std::vector<Tritt> treppen(const Karte& k, const std::set<std::wstring>& bib) {
        std::vector<Tritt> r; std::ifstream f(k.paket, std::ios::binary); struct { char k[4]; int v; int l[64][4]; } h; f.seekg(k.bsp); if (!f.read((char*)&h, sizeof h)) return r; std::vector<uint8_t> spiel;
        int n = 0; f.seekg(k.bsp + h.l[35][0]); f.read((char*)&n, 4); for (int i = 0; i < n && i < 64; i++) { struct { char id[4]; uint16_t fl, v; int o, l; } g; f.read((char*)&g, 16); if (!memcmp(g.id, "prps", 4)) { int kopf[2]{ g.o, g.l }; auto w = f.tellg(); spiel = Karte::stueck(f, k.bsp, kopf); f.clear(); f.seekg(w); } }
        if (spiel.size() < 8) return r; memcpy(&n, spiel.data(), 4); size_t o = 4; std::vector<std::string> mn; for (int i = 0; i < n && o + 128 <= spiel.size(); i++, o += 128) mn.push_back(Fundus::klein(std::string((char*)&spiel[o], strnlen((char*)&spiel[o], 128)))); int l; if (o + 4 > spiel.size()) return r; memcpy(&l, &spiel[o], 4); if (l < 0) return r; o += 4 + (size_t)l * 2; if (o + 4 > spiel.size()) return r;
        memcpy(&n, &spiel[o], 4); o += 4; const size_t g = n > 0 ? (spiel.size() - o) / n : 0; if (g < 56) return r;
        auto passt = [](const std::string& s) { const auto t = s.substr(s.rfind('/') + 1); auto hat = [&](const char* w) { return t.find(w) != t.npos; }; return (hat("stair") || hat("escalier") || hat("treppe") || hat("steps") || hat("walkway") || hat("catwalk") || hat("triangle_hall")) && !hat("handrail") && !hat("ladder") && !hat("destroyed"); };
        std::map<std::string, Form> da; bool auf = false; Fundus::Hand hand;
        for (int i = 0; i < n; i++) { const uint8_t* q = &spiel[o + i * g]; uint16_t t; memcpy(&t, q + 24, 2); if (t >= mn.size() || q[30] == 0 || !passt(mn[t])) continue; float w[3], wo[3], m[12]; memcpy(wo, q, 12); memcpy(w, q + 12, 12); matrix(w, wo, 1, m);
            if (!auf) { pakete(k, bib, h.l[40][0], h.l[40][1]); auf = true; } auto it = da.find(mn[t]); if (it == da.end()) it = da.emplace(mn[t], form(hand, mn[t], 0, 0)).first; auto& fo = it->second; if (fo.st.empty()) continue;
            for (auto& [stoff, idx] : fo.st[0]) for (size_t d = 0; d + 2 < idx.size(); d += 3) { Tritt x; for (int c = 0; c < 3; c++) { auto& e = fo.e[idx[d + c]]; for (int a = 0; a < 3; a++) x[c][a] = m[a * 4] * e.p[0] + m[a * 4 + 1] * e.p[1] + m[a * 4 + 2] * e.p[2] + m[a * 4 + 3]; } const auto no = norm(kreuz(minus(x[1], x[0]), minus(x[2], x[0]))); if (std::abs(no[2]) > .6f) r.push_back(x); } } // Drehsinn egal: ueber der Unterseite ist kein Platz zum Stehen
        return r;
    }
    bool baue(const Karte& k, const std::set<std::wstring>& bib, Modell& m) {
        k_ = &k; m_ = &m; melde(.01f);
        std::ifstream f(k.paket, std::ios::binary); struct { char k[4]; int v; int l[64][4]; } h; f.seekg(k.bsp); if (!f.read((char*)&h, sizeof h)) return false;
        pakete(k, bib, h.l[40][0], h.l[40][1]);
        auto hol = [&](int i) { return Karte::stueck(f, k.bsp, h.l[i]); };
        ebenen_ = Karte::liste<Ebene>(hol(1)); knoten_ = Karte::liste<Knoten>(hol(5)); { auto b = hol(10); size_t g = h.l[10][2] == 0 ? 56 : 32; for (size_t i = 0; i + g <= b.size(); i += g) { int in; memcpy(&in, &b[i], 4); wand_.push_back(in & 1); } }
        ecken_ = Karte::liste<V3>(hol(3)); kanten_ = Karte::liste<std::array<uint16_t, 2>>(hol(12)); kfolge_ = Karte::liste<int>(hol(13));
        auto fl = hol(h.l[58][1] > 0 ? 58 : 7); if (fl.empty()) fl = hol(7); ti_ = hol(6); td_ = hol(2); auto nd = hol(43), nt = hol(44);
        auto li = hol(h.l[53][1] > 0 && h.l[58][1] > 0 ? 53 : 8); auto di = hol(26); auto dv = Karte::liste<std::array<float, 5>>(hol(33)); auto mo = Karte::liste<Welt>(hol(14)); auto ov = hol(45);
        ambIdx_ = hol(h.l[51][1] > 0 ? 51 : 52); amb_ = hol(h.l[51][1] > 0 ? 55 : 56);
        auto ent = hol(0); std::vector<uint8_t> spiel; { // aufgestellte Gegenstaende stehen im "game lump"
            int n = 0; f.clear(); f.seekg(k.bsp + h.l[35][0]); f.read((char*)&n, 4); for (int i = 0; i < n && i < 64; i++) { struct { char id[4]; uint16_t fl, v; int o, l; } g; f.read((char*)&g, 16); if (!memcmp(g.id, "prps", 4)) { int kopf[2]{ g.o, g.l }; auto w = f.tellg(); spiel = Karte::stueck(f, k.bsp, kopf); propFassung_ = g.v; f.clear(); f.seekg(w); } } }
        if (mo.empty() || ecken_.empty() || fl.empty()) return false; melde(.05f);

        // Stoffnamen der Karte
        std::vector<std::string> namen; for (size_t i = 0; i + 4 <= nt.size(); i += 4) { int o; memcpy(&o, &nt[i], 4); std::string s; for (size_t j = (size_t)std::max(0, o); j < nd.size() && nd[j]; j++) s += (char)nd[j]; namen.push_back(Fundus::klein(s)); }
        auto stoffVon = [&](int tnr, int& art) -> int { // -1 = unsichtbar
            art = 0; if (tnr < 0 || (size_t)(tnr + 1) * 72 > ti_.size()) return -1; int td; memcpy(&art, &ti_[(size_t)tnr * 72 + 64], 4); memcpy(&td, &ti_[(size_t)tnr * 72 + 68], 4);
            if (art & (0x2 | 0x4 | 0x40 | 0x80 | 0x100 | 0x200) || td < 0 || (size_t)(td + 1) * 32 > td_.size()) return -1;
            int nr; float f0[3]; memcpy(&nr, &td_[(size_t)td * 32 + 12], 4); memcpy(f0, &td_[(size_t)td * 32], 12); if (nr < 0 || nr >= (int)namen.size()) return -1; if (namen[nr].rfind("tools/", 0) == 0) return -1;
            return stoff("materials/" + namen[nr] + ".vmt", 512, f0); };

        // Licht: Helligkeit so waehlen, dass ein normaler Raum gut zu sehen ist
        auto rgbe = [](const uint8_t* q, float* o) { float s = std::ldexp(1.f, (int8_t)q[3]) / 255; for (int i = 0; i < 3; i++) o[i] = q[i] * s; };
        { std::vector<float> l; for (size_t i = 0; i + 4 <= li.size(); i += 4 * 997) { float o[3]; rgbe(&li[i], o); float s = o[0] * .3f + o[1] * .6f + o[2] * .1f; if (s > .004f) l.push_back(s); } if (!l.empty()) { std::nth_element(l.begin(), l.begin() + l.size() / 2, l.end()); norm_ = 1 / std::max(.003f, l[l.size() / 2]); } }

        // 1. Flaechen der Welt und der beweglichen Teile (Tueren, Knoepfe, Aufzuege)
        struct Lm { int w, h; uint32_t o; int x, y; }; std::vector<Lm> lm; std::vector<std::vector<uint32_t>> je; // Dreiecke je Stoff
        auto dreiecke = [&](int st) -> std::vector<uint32_t>& { if ((size_t)st >= je.size()) je.resize(st + 1); return je[st]; };
        std::vector<int> eckLm; int fehlt = 0;
        auto flaeche = [&](int i, const float* ver, bool teil, uint32_t art0) {
            if ((size_t)(i + 1) * 56 > fl.size()) return; const uint8_t* q = &fl[(size_t)i * 56]; uint16_t e; int erste, lo, lmi[2], lms[2]; short n, tnr, dn; memcpy(&e, q, 2); memcpy(&erste, q + 4, 4); memcpy(&n, q + 8, 2); memcpy(&tnr, q + 10, 2); memcpy(&dn, q + 12, 2); memcpy(&lo, q + 20, 4); memcpy(lmi, q + 28, 8); memcpy(lms, q + 36, 8);
            int art; int st = stoffVon(tnr, art); if (st < 0 || n < 3 || erste < 0 || (size_t)erste + n > kfolge_.size() || e >= ebenen_.size()) return;
            V3 p[64]; if (n > 64) return; V3 mi{ 0, 0, 0 }; for (int j = 0; j < n; j++) { int s = kfolge_[erste + j]; size_t ke = (size_t)std::abs(s); if (ke >= kanten_.size()) return; size_t v = kanten_[ke][s >= 0 ? 0 : 1]; if (v >= ecken_.size()) return; p[j] = ecken_[v]; for (int c = 0; c < 3; c++) mi[c] += p[j][c] / n; }
            V3 no{ ebenen_[e].n[0], ebenen_[e].n[1], ebenen_[e].n[2] };
            if (!teil) { // Aussenhaut der Karte weglassen: nur was in einen Raum zeigt
                Ort3 v{ mi[0] + no[0] * 6., mi[1] + no[1] * 6., mi[2] + no[2] * 6. }; if (dn < 0 && k.raum(v) <= 0) return;
            }
            uint32_t id = (uint32_t)m.info.size(); { float h1 = no[2] > .7f ? 40.f : 4.f; m.info.push_back({ { mi[0] + ver[0] + no[0] * 10, mi[1] + ver[1] + no[1] * 10, mi[2] + ver[2] + no[2] * 6 + (no[2] > .7f ? h1 : 0) }, art0 ? art0 : no[2] > .7f ? 1u : 0u }); }
            float tv[16], b[2]{ 64, 64 }; int td, tw, th; memcpy(tv, &ti_[(size_t)tnr * 72], 64); memcpy(&td, &ti_[(size_t)tnr * 72 + 68], 4); memcpy(&tw, &td_[(size_t)td * 32 + 16], 4); memcpy(&th, &td_[(size_t)td * 32 + 20], 4); if (tw > 0) b[0] = (float)tw; if (th > 0) b[1] = (float)th;
            int lnr = -1; if (q[16] != 255 && lo >= 0 && lms[0] >= 0 && lms[1] >= 0 && lms[0] < 256 && lms[1] < 256 && (size_t)lo + (size_t)(lms[0] + 1) * (lms[1] + 1) * 4 <= li.size() && !(art & 0x400)) { lnr = (int)lm.size(); lm.push_back({ lms[0] + 1, lms[1] + 1, (uint32_t)lo, 0, 0 }); }
            auto neu = [&](const V3& o, const V3& flach, const V3& nn, float lu, float lv) {
                Modell::Ecke x{}; for (int c = 0; c < 3; c++) { x.p[c] = o[c] + ver[c]; x.n[c] = (int8_t)std::lround(std::clamp(nn[c], -1.f, 1.f) * 127); }
                for (int c = 0; c < 2; c++) x.uv[c] = (tv[c * 4] * flach[0] + tv[c * 4 + 1] * flach[1] + tv[c * 4 + 2] * flach[2] + tv[c * 4 + 3]) / b[c];
                x.lm[0] = (uint16_t)std::clamp(lu * 256, 0.f, 65535.f); x.lm[1] = (uint16_t)std::clamp(lv * 256, 0.f, 65535.f); x.id = id; m.ecken.push_back(x); eckLm.push_back(lnr); return (uint32_t)m.ecken.size() - 1; };
            auto& d = dreiecke(st);
            if (dn >= 0 && (size_t)(dn + 1) * 176 <= di.size() && n == 4) { // gewoelbtes Gelaende
                const uint8_t* w = &di[(size_t)dn * 176]; float s0[3]; int vs, po; memcpy(s0, w, 12); memcpy(&vs, w + 12, 4); memcpy(&po, w + 20, 4); if (po < 1 || po > 4) return; int g = (1 << po) + 1; if (vs < 0 || (size_t)vs + g * g > dv.size()) return;
                int a = 0; float bd = 1e18f; for (int j = 0; j < 4; j++) { float t = 0; for (int c = 0; c < 3; c++) t += (p[j][c] - s0[c]) * (p[j][c] - s0[c]); if (t < bd) { bd = t; a = j; } }
                std::vector<V3> pt(g * g), fp(g * g); for (int y = 0; y < g; y++) for (int x = 0; x < g; x++) { float u = y / (g - 1.f), v = x / (g - 1.f); auto& z = dv[vs + y * g + x]; for (int c = 0; c < 3; c++) { float l = p[a][c] + (p[(a + 1) % 4][c] - p[a][c]) * u, r = p[(a + 3) % 4][c] + (p[(a + 2) % 4][c] - p[(a + 3) % 4][c]) * u; fp[y * g + x][c] = l + (r - l) * v; pt[y * g + x][c] = fp[y * g + x][c] + z[c] * z[3]; } }
                std::vector<uint32_t> nr(g * g); for (int y = 0; y < g; y++) for (int x = 0; x < g; x++) { auto &l = pt[y * g + std::max(0, x - 1)], &r = pt[y * g + std::min(g - 1, x + 1)], &o = pt[std::max(0, y - 1) * g + x], &u = pt[std::min(g - 1, y + 1) * g + x]; V3 nn = norm(kreuz(minus(r, l), minus(u, o))); if (nn[0] * no[0] + nn[1] * no[1] + nn[2] * no[2] < 0) for (auto& c : nn) c = -c; nr[y * g + x] = neu(pt[y * g + x], fp[y * g + x], nn, x / (g - 1.f) * lms[0] + .5f, y / (g - 1.f) * lms[1] + .5f); }
                for (int y = 0; y + 1 < g; y++) for (int x = 0; x + 1 < g; x++) { uint32_t i0 = nr[y * g + x], i1 = nr[y * g + x + 1], i2 = nr[(y + 1) * g + x + 1], i3 = nr[(y + 1) * g + x]; dreh(d, i0, i1, i2, no); dreh(d, i0, i2, i3, no); }
                return;
            }
            uint32_t a = 0, v = 0; for (int j = 0; j < n; j++) { float lu = tv[8] * p[j][0] + tv[9] * p[j][1] + tv[10] * p[j][2] + tv[11] - lmi[0] + .5f, lv = tv[12] * p[j][0] + tv[13] * p[j][1] + tv[14] * p[j][2] + tv[15] - lmi[1] + .5f; uint32_t x = neu(p[j], p[j], no, lu, lv); if (!j) a = x; else { if (j > 1) dreh(d, a, v, x, no); v = x; } }
        };
        const float null[3]{}; for (int i = mo[0].ff; i < mo[0].ff + mo[0].nf; i++) flaeche(i, null, false, 0);
        size_t weltFl = m.info.size();

        // 2. Alles, was in der Karte als eigenes Ding steht
        struct Stell { std::string mdl; float o[3], w[3], gr; int haut, body; uint32_t art; }; std::vector<Stell> stell; int tueren = 0;
        for (auto& e : dingliste(ent)) {
            auto w = [&](const char* s) -> std::string { auto i = e.find(s); return i == e.end() ? "" : i->second; }; std::string kl = w("classname"), mdl = Fundus::klein(w("model")); if (mdl.empty() || w("rendermode") == "10" || w("startdisabled") == "1") continue;
            float o[3]{}, wi[3]{}; sscanf_s(w("origin").c_str(), "%f %f %f", o, o + 1, o + 2); sscanf_s(w("angles").c_str(), "%f %f %f", wi, wi + 1, wi + 2); auto tn = Fundus::klein(w("targetname")); auto in = [](const std::string& t, const char* x) { return t.find(x) != t.npos; }; const bool knopf = in(kl, "button") || in(tn, "button") || in(tn, "btn") || in(tn, "scanner") || in(tn, "light") || in(mdl, "button") || in(mdl, "keypad") || in(mdl, "frame");
            uint32_t art = !knopf && (in(kl, "door") || in(mdl, "door") || (in(tn, "door") && in(kl, "movelinear"))) ? 2u : 3u; // 2 = Tuer, 3 = sonst etwas Bewegliches
            if (mdl[0] == '*') {
                if (kl.rfind("trigger", 0) == 0 || kl.rfind("func_precip", 0) == 0 || kl.rfind("func_dust", 0) == 0 || kl == "func_smokevolume" || kl.rfind("func_areaportal", 0) == 0 || kl.find("clip") != kl.npos || kl == "func_occluder" || kl.rfind("func_no", 0) == 0) continue;
                int nr = atoi(mdl.c_str() + 1); if (nr <= 0 || nr >= (int)mo.size()) continue; tueren += art == 2; for (int i = mo[nr].ff; i < mo[nr].ff + mo[nr].nf; i++) flaeche(i, o, true, art);
            } else if (mdl.size() > 4 && mdl.substr(mdl.size() - 4) == ".mdl") { Stell s{ mdl, { o[0], o[1], o[2] }, { wi[0], wi[1], wi[2] }, 1, atoi(w("skin").c_str()), atoi(w("body").c_str()), art }; if (float g = (float)atof(w("modelscale").c_str()); g > .01f) s.gr = g; tueren += art == 2; stell.push_back(s); }
        }
        size_t lose = stell.size();
        if (spiel.size() > 8) {
            int n; memcpy(&n, spiel.data(), 4); size_t o = 4; std::vector<std::string> mn; for (int i = 0; i < n && o + 128 <= spiel.size(); i++, o += 128) mn.push_back(Fundus::klein(std::string((char*)&spiel[o], strnlen((char*)&spiel[o], 128))));
            int l; memcpy(&l, &spiel[o], 4); o += 4 + (size_t)l * 2; if (o + 4 <= spiel.size()) { memcpy(&n, &spiel[o], 4); o += 4; size_t g = n > 0 ? (spiel.size() - o) / n : 0;
                if (g >= 56) for (int i = 0; i < n; i++) { const uint8_t* q = &spiel[o + i * g]; Stell s{}; uint16_t t; int hd; memcpy(s.o, q, 12); memcpy(s.w, q + 12, 12); memcpy(&t, q + 24, 2); memcpy(&hd, q + 32, 4); s.gr = 1; s.haut = hd; if (t < mn.size()) { s.mdl = mn[t]; s.art = mn[t].find("door") != std::string::npos && mn[t].find("frame") == std::string::npos ? 2u : 0u; stell.push_back(s); } } }
        }
        melde(.12f);

        // 3. Formen der Gegenstaende, jede nur einmal
        struct Bau { std::string mdl; int haut, body; Form f; }; std::vector<Bau> bau; std::map<std::tuple<std::string, int, int>, int> nr; std::vector<int> welches;
        for (auto& s : stell) { auto [i, neu] = nr.insert({ { s.mdl, s.haut, s.body }, (int)bau.size() }); if (neu) bau.push_back({ s.mdl, s.haut, s.body, {} }); welches.push_back(i->second); }
        const size_t eigene = bau.size(); for (auto& b : behaelter) bau.push_back({ b, 0, 0, {} });
        verteile(bau.size(), .12f, .35f, [&](size_t i, Fundus::Hand& h) { bau[i].f = form(h, bau[i].mdl, bau[i].haut, bau[i].body); });
        std::vector<int> dingNr(bau.size(), -1); int kaputt = 0;
        for (size_t i = 0; i < bau.size(); i++) {
            auto& f = bau[i].f; if (f.st.empty()) { kaputt++; continue; } Modell::Ding d{}; d.stufen = (int)f.st.size(); uint32_t v0 = (uint32_t)m.eckenM.size(); m.eckenM.insert(m.eckenM.end(), f.e.begin(), f.e.end());
            float a[3]{ 1e9f, 1e9f, 1e9f }, b[3]{ -1e9f, -1e9f, -1e9f }; for (auto& e : f.e) for (int c = 0; c < 3; c++) { a[c] = std::min(a[c], e.p[c]); b[c] = std::max(b[c], e.p[c]); } for (int c = 0; c < 3; c++) d.mitte[c] = (a[c] + b[c]) / 2; d.radius = std::sqrt((b[0] - a[0]) * (b[0] - a[0]) + (b[1] - a[1]) * (b[1] - a[1]) + (b[2] - a[2]) * (b[2] - a[2])) / 2;
            for (int s = 0; s < d.stufen; s++) { d.st[s] = { (uint32_t)m.teileM.size(), 0 }; for (auto& [vmt, idx] : f.st[s]) { if (idx.empty()) continue; int st = stoff(vmt, 256, nullptr); if (st < 0) continue; Modell::Teil t{ (uint32_t)m.folgeM.size(), (uint32_t)idx.size(), st }; for (auto x : idx) m.folgeM.push_back(x + v0); m.teileM.push_back(t); d.st[s].teile++; } }
            if (i >= eigene) { Modell::Behaelter x{}; strncpy_s(x.mdl, bau[i].mdl.c_str(), _TRUNCATE); x.ding = (int)m.dinge.size(); memcpy(x.a, a, 12); memcpy(x.b, b, 12); m.behaelter.push_back(x); }
            dingNr[i] = (int)m.dinge.size(); m.dinge.push_back(d); f = {};
        }
        for (size_t i = 0; i < stell.size(); i++) {
            int d = dingNr[welches[i]]; if (d < 0) continue; auto& s = stell[i]; auto& di1 = m.dinge[d]; Modell::Platz p{}; p.ding = d; matrix(s.w, s.o, s.gr, p.m);
            float mi[3]; for (int c = 0; c < 3; c++) mi[c] = p.m[c * 4] * di1.mitte[0] + p.m[c * 4 + 1] * di1.mitte[1] + p.m[c * 4 + 2] * di1.mitte[2] + p.m[c * 4 + 3];
            p.zu = 1e9f; p.zo = -1e9f; { float r = di1.radius * s.gr; p.zu = mi[2] - r; p.zo = mi[2] + r; }
            Ort3 or1{ s.o[0], s.o[1], s.o[2] + 8. }, wo{ mi[0], mi[1], mi[2] }; if (i >= lose && k.raum(or1) <= 0 && k.raum(wo) <= 0 && k.raum({ mi[0], mi[1], mi[2] + di1.radius + 8. }) <= 0 && k.raum({ s.o[0], s.o[1], s.o[2] - 12. }) <= 0) { bool frei = false; for (int c = 0; c < 6 && !frei; c++) { Ort3 t = wo; double r = di1.radius + 10; (c / 2 == 0 ? t.x : c / 2 == 1 ? t.y : t.z) += c % 2 ? r : -r; frei = k.raum(t) > 0; } if (!frei) continue; }
            p.licht = umgebung(wo, or1); p.id = (uint32_t)m.info.size(); Ort3 pi = k.raum(or1) > 0 ? or1 : wo; m.info.push_back({ { (float)pi.x, (float)pi.y, (float)pi.z }, s.art }); m.plaetze.push_back(p);
        }

        // 4. Aufgemaltes: Linien, Schilder, Zonennamen auf Boden und Wand
        int gemalt = 0; for (size_t i = 0; i + 352 <= ov.size(); i += 352) {
            const uint8_t* q = &ov[i]; short tnr; float u[2], v[2], uv[4][3], o[3], no[3]; memcpy(&tnr, q + 4, 2); memcpy(u, q + 264, 8); memcpy(v, q + 272, 8); memcpy(uv, q + 280, 48); memcpy(o, q + 328, 12); memcpy(no, q + 340, 12);
            int art; int st = stoffVon(tnr, art); if (st < 0) continue; V3 N{ no[0], no[1], no[2] }, U{ uv[0][2], uv[1][2], uv[2][2] }; V3 V = kreuz(N, U); if (uv[3][2] == 1.f) for (auto& c : V) c = -c;
            uint32_t id = (uint32_t)m.info.size(); m.info.push_back({ { o[0] + N[0] * 10, o[1] + N[1] * 10, o[2] + N[2] * 40 }, 0 }); uint32_t a = (uint32_t)m.ecken.size();
            int mu; { int ofs[1]; memcpy(ofs, q + 8, 4); uint16_t zahl; memcpy(&zahl, q + 6, 2); mu = (zahl & 0x3fff) ? ofs[0] : -1; } int lnr = -1; float tv[8]{}; int lmi[2]{}, lms[2]{};
            if (mu >= 0 && (size_t)(mu + 1) * 56 <= fl.size()) { const uint8_t* g = &fl[(size_t)mu * 56]; short t2; int lo; memcpy(&t2, g + 10, 2); memcpy(&lo, g + 20, 4); memcpy(lmi, g + 28, 8); memcpy(lms, g + 36, 8); short dn; memcpy(&dn, g + 12, 2); if (dn < 0 && g[16] != 255 && lo >= 0 && t2 >= 0 && lms[0] < 256 && lms[1] < 256 && (size_t)lo + (size_t)(lms[0] + 1) * (lms[1] + 1) * 4 <= li.size()) { memcpy(tv, &ti_[(size_t)t2 * 72 + 32], 32); lnr = (int)lm.size(); lm.push_back({ lms[0] + 1, lms[1] + 1, (uint32_t)lo, 0, 0 }); } }
            for (int c = 0; c < 4; c++) { Modell::Ecke x{}; for (int j = 0; j < 3; j++) { x.p[j] = o[j] + U[j] * uv[c][0] + V[j] * uv[c][1] + N[j] * .6f; x.n[j] = (int8_t)std::lround(N[j] * 127); } x.uv[0] = c < 2 ? u[0] : u[1]; x.uv[1] = c == 0 || c == 3 ? v[0] : v[1]; float lu = tv[0] * x.p[0] + tv[1] * x.p[1] + tv[2] * x.p[2] + tv[3] - lmi[0] + .5f, lv = tv[4] * x.p[0] + tv[5] * x.p[1] + tv[6] * x.p[2] + tv[7] - lmi[1] + .5f; x.lm[0] = (uint16_t)std::clamp(std::clamp(lu, .5f, lms[0] + .5f) * 256, 0.f, 65535.f); x.lm[1] = (uint16_t)std::clamp(std::clamp(lv, .5f, lms[1] + .5f) * 256, 0.f, 65535.f); x.id = id; m.ecken.push_back(x); eckLm.push_back(lnr); }
            auto& d = dreiecke(st); dreh(d, a, a + 1, a + 2, N); dreh(d, a, a + 2, a + 3, N); gemalt++;
        }
        for (size_t s = 0; s < je.size(); s++) if (!je[s].empty()) { m.welt.push_back({ (uint32_t)m.folge.size(), (uint32_t)je[s].size(), (int)s }); m.folge.insert(m.folge.end(), je[s].begin(), je[s].end()); }

        // 5. Lichtkarten in ein grosses Bild legen
        { uint64_t sum = 4; for (auto& l : lm) sum += (uint64_t)(l.w + 2) * (l.h + 2); int W = 1024; while ((uint64_t)W * W < sum * 21 / 20 && W < 8192) W *= 2; if (W < 1024) W = 1024;
          std::vector<int> r(lm.size()); for (size_t i = 0; i < r.size(); i++) r[i] = (int)i; std::sort(r.begin(), r.end(), [&](int a, int b) { return lm[a].h > lm[b].h; });
          int x = 6, y = 0, z = 6; for (int i : r) { auto& l = lm[i]; if (x + l.w + 2 > W) { x = 0; y += z; z = 0; } l.x = x + 1; l.y = y + 1; x += l.w + 2; z = std::max(z, l.h + 2); }
          int H = std::min(16384, y + z + 1); m.lichtW = W; m.lichtH = H; m.licht.assign((size_t)W * H, 0xFF000000); double su[3]{}; uint64_t zahl = 0;
          for (int j = 0; j < 4; j++) for (int i = 0; i < 4; i++) m.licht[(size_t)j * W + i] = 0xFF7F7F7F; // Flaechen ohne eigenes Licht
          for (auto& l : lm) { if (l.y + l.h + 1 > H) { l.w = 0; continue; } for (int b = -1; b <= l.h; b++) for (int a = -1; a <= l.w; a++) { int sx = std::clamp(a, 0, l.w - 1), sy = std::clamp(b, 0, l.h - 1); float o[3]; rgbe(&li[l.o + ((size_t)sy * l.w + sx) * 4], o); m.licht[(size_t)(l.y + b) * W + l.x + a] = packe(o); for (int c = 0; c < 3; c++) su[c] += std::min(4.f, o[c] * norm_); zahl++; } }
          for (size_t i = 0; i < m.ecken.size(); i++) { auto& e = m.ecken[i]; float u = 2, v = 2; if (eckLm[i] >= 0 && lm[eckLm[i]].w) { auto& l = lm[eckLm[i]]; u = l.x + e.lm[0] / 256.f; v = l.y + e.lm[1] / 256.f; } e.lm[0] = (uint16_t)std::clamp(std::lround(u / W * 65535), 0L, 65535L); e.lm[1] = (uint16_t)std::clamp(std::lround(v / H * 65535), 0L, 65535L); }
          float mi[3]; for (int c = 0; c < 3; c++) mi[c] = float(su[c] / std::max<uint64_t>(1, zahl)) / norm_; m.mittel = packe(mi); }
        melde(.38f); li.clear(); li.shrink_to_fit();

        // 6. Stoffe und Bilder laden
        std::vector<std::vector<uint8_t>> bd; bildDaten_.resize(bildName_.size()); verteile(bildName_.size(), .38f, .97f, [&](size_t i, Fundus::Hand& h) { bild(h, i); });
        std::vector<int> neuNr(bildName_.size(), -1); int leer = 0; for (size_t i = 0; i < bildName_.size(); i++) { auto& b = bildDaten_[i]; if (b.d.empty()) { leer++; continue; } while (m.daten.size() % 16) m.daten.push_back(0); b.k.start = m.daten.size(); b.k.zahl = b.d.size(); m.daten.insert(m.daten.end(), b.d.begin(), b.d.end()); neuNr[i] = (int)m.bilder.size(); m.bilder.push_back(b.k); b.d = {}; }
        for (auto& s : m.stoffe) if (s.bild >= 0) s.bild = neuNr[s.bild];
        if (halt && *halt) return false;
        char t[500]; sprintf_s(t, "Flaechen %zu, davon beweglich %zu, Dreiecke Welt %zu, Formen %zu (nicht lesbar %d), Gegenstaende %zu, Tueren %d, Aufgemaltes %d, Stoffe %zu, Bilder %zu (fehlen %d), Bilddaten %.0f MB, Formen %.0f MB, Licht %dx%d", weltFl, m.info.size() - weltFl, m.folge.size() / 3, m.dinge.size(), kaputt, m.plaetze.size(), tueren, gemalt, m.stoffe.size(), m.bilder.size(), leer, m.daten.size() / 1e6, (m.eckenM.size() * sizeof(Modell::EckeM) + m.folgeM.size() * 4) / 1e6, m.lichtW, m.lichtH);
        m.bericht = t; for (auto& f1 : fehltForm_) m.bericht += "\n  Form fehlt: " + f1; melde(1); return true;
    }

private:
    using V3 = std::array<float, 3>;
    void pakete(const Karte& k, const std::set<std::wstring>& bib, int zo, int zl) {
        fun_.zip(k.paket, k.bsp + zo, (uint64_t)(uint32_t)zl); fun_.paket(k.paket);
        for (auto& b : bib) { auto g = std::filesystem::path(b) / L"steamapps\\common\\GarrysMod"; std::error_code e;
            for (auto o : { L"garrysmod", L"sourceengine" }) for (auto& q : std::filesystem::directory_iterator(g / o, e)) { auto n = q.path().filename().wstring(); if (n.size() > 8 && n.substr(n.size() - 8) == L"_dir.vpk" && n.find(L"sound") == n.npos) fun_.vpk(q.path()); } }
        for (auto& b : bib) { std::error_code e; for (auto& o : std::filesystem::directory_iterator(std::filesystem::path(b) / L"steamapps\\workshop\\content\\4000", e)) for (auto& q : std::filesystem::directory_iterator(o.path(), e)) if (q.path().extension() == L".gma" && q.path() != k.paket) fun_.paket(q.path()); }
    }
    struct Ebene { float n[3], d; int art; }; struct Knoten { int e, k[2]; short rest[10]; }; struct Welt { float a[3], b[3], o[3]; int kopf, ff, nf; };
    struct Form { std::vector<Modell::EckeM> e; std::vector<std::vector<std::pair<std::string, std::vector<uint32_t>>>> st; };
    struct BildD { Modell::Bild k{}; std::vector<uint8_t> d; };
    const Karte* k_ = nullptr; Modell* m_ = nullptr; Fundus fun_; float norm_ = 1; int propFassung_ = 0;
    std::vector<Ebene> ebenen_; std::vector<Knoten> knoten_; std::vector<bool> wand_; std::vector<V3> ecken_; std::vector<std::array<uint16_t, 2>> kanten_; std::vector<int> kfolge_; std::vector<uint8_t> ti_, td_, amb_, ambIdx_;
    std::map<std::string, int> stoffNr_; std::map<std::string, int> bildNr_; std::vector<std::pair<std::string, int>> bildName_; std::vector<BildD> bildDaten_; Fundus::Hand hand_;
    std::mutex sperre_; std::vector<std::string> fehltForm_;

    void melde(float f) { if (stand) stand(f); }
    static V3 minus(const V3& a, const V3& b) { return { a[0] - b[0], a[1] - b[1], a[2] - b[2] }; }
    static V3 kreuz(const V3& a, const V3& b) { return { a[1] * b[2] - a[2] * b[1], a[2] * b[0] - a[0] * b[2], a[0] * b[1] - a[1] * b[0] }; }
    static V3 norm(V3 a) { float l = std::sqrt(a[0] * a[0] + a[1] * a[1] + a[2] * a[2]); if (l > 1e-9f) for (auto& c : a) c /= l; return a; }
    // Alle Dreiecke gleich herum, passend zur Richtung der Flaeche
    void dreh(std::vector<uint32_t>& d, uint32_t a, uint32_t b, uint32_t c, const V3& n) const {
        auto P = [&](uint32_t i) { auto& e = m_->ecken[i]; return V3{ e.p[0], e.p[1], e.p[2] }; }; V3 k = kreuz(minus(P(b), P(a)), minus(P(c), P(a))); if (k[0] * n[0] + k[1] * n[1] + k[2] * n[2] < 0) std::swap(b, c); d.push_back(a); d.push_back(b); d.push_back(c); }
    uint32_t packe(const float* o) const { uint32_t r = 0xFF000000; for (int c = 0; c < 3; c++) r |= (uint32_t)std::lround(std::sqrt(std::clamp(o[c] * norm_ / 4, 0.f, 1.f)) * 255) << (c * 8); return r; } // Wurzel, 1 = vierfach normal hell
    static void matrix(const float* w, const float* o, float g, float* m) {
        const float r = 3.14159265f / 180; float sp = std::sin(w[0] * r), cp = std::cos(w[0] * r), sy = std::sin(w[1] * r), cy = std::cos(w[1] * r), sr = std::sin(w[2] * r), cr = std::cos(w[2] * r);
        float t[12]{ cp * cy, sr * sp * cy - cr * sy, cr * sp * cy + sr * sy, o[0], cp * sy, sr * sp * sy + cr * cy, cr * sp * sy - sr * cy, o[1], -sp, sr * cp, cr * cp, o[2] }; for (int i = 0; i < 12; i++) m[i] = i % 4 == 3 ? t[i] : t[i] * g; }
    int blatt(const Ort3& p) const { if (knoten_.empty()) return -1; int n = 0; while (n >= 0) { auto& k = knoten_[n]; auto& e = ebenen_[k.e]; n = k.k[e.n[0] * p.x + e.n[1] * p.y + e.n[2] * p.z - e.d >= 0 ? 0 : 1]; } return -1 - n; }
    // Wie hell ist es an dieser Stelle? Die Karte hat dafuer Messpunkte in jedem Raumstueck.
    uint32_t umgebung(const Ort3& a, const Ort3& b) const {
        for (auto p : { a, b, Ort3{ a.x, a.y, a.z + 24 }, Ort3{ a.x, a.y, a.z - 24 }, Ort3{ a.x + 24, a.y, a.z }, Ort3{ a.x - 24, a.y, a.z }, Ort3{ a.x, a.y + 24, a.z }, Ort3{ a.x, a.y - 24, a.z } }) {
            int l = blatt(p); if (l < 0 || l >= (int)wand_.size() || wand_[l] || (size_t)(l + 1) * 4 > ambIdx_.size()) continue; uint16_t n, e; memcpy(&n, &ambIdx_[(size_t)l * 4], 2); memcpy(&e, &ambIdx_[(size_t)l * 4 + 2], 2); if (!n || (size_t)(e + 1) * 28 > amb_.size()) continue;
            float o[3]{}; for (int s = 0; s < 6; s++) { const uint8_t* q = &amb_[(size_t)e * 28 + s * 4]; float f = std::ldexp(1.f, (int8_t)q[3]) / 255 / 6; for (int c = 0; c < 3; c++) o[c] += q[c] * f; } return packe(o);
        }
        return m_->mittel == 0xFF808080 ? 0xFF7F7F7F : m_->mittel;
    }
    static std::vector<std::map<std::string, std::string>> dingliste(const std::vector<uint8_t>& d) {
        std::vector<std::map<std::string, std::string>> r; std::map<std::string, std::string> e; std::string key; bool wert = false; std::string s((const char*)d.data(), d.size());
        for (size_t i = 0; i < s.size(); i++) { if (s[i] == '{') { e.clear(); wert = false; } else if (s[i] == '}') r.push_back(e); else if (s[i] == '"') { size_t j = s.find('"', i + 1); if (j == s.npos) break; auto w = s.substr(i + 1, j - i - 1); i = j; if (!wert) key = Fundus::klein(w); else e.insert({ key, w }); wert = !wert; } }
        return r;
    }
    void verteile(size_t n, float von, float bis, const std::function<void(size_t, Fundus::Hand&)>& f) {
        std::atomic<size_t> i = 0, fertig = 0; unsigned z = std::max(2u, std::thread::hardware_concurrency() / 2); std::vector<std::thread> t;
        for (unsigned q = 0; q < z; q++) t.emplace_back([&] { SetThreadPriority(GetCurrentThread(), THREAD_PRIORITY_LOWEST); Fundus::Hand h; for (size_t k; (k = i++) < n;) { if (halt && *halt) return; f(k, h); size_t g = ++fertig; if (g % 16 == 0) { std::lock_guard l(sperre_); melde(von + (bis - von) * g / n); } } });
        for (auto& q : t) q.join();
    }

    // ---- Stoffe (.vmt) ----
    static void vmt(const std::string& s, std::map<std::string, std::string>& r, std::string& kopf) {
        std::vector<std::string> w; for (size_t i = 0; i < s.size();) { char c = s[i]; if (isspace((unsigned char)c)) { if (c == '\n') w.push_back("\n"); i++; } else if (c == '/' && i + 1 < s.size() && s[i + 1] == '/') { while (i < s.size() && s[i] != '\n') i++; } else if (c == '{' || c == '}') { w.push_back(std::string(1, c)); i++; } else if (c == '"') { size_t j = s.find('"', i + 1); if (j == s.npos) break; w.push_back(s.substr(i + 1, j - i - 1)); i = j + 1; } else { size_t j = i; while (j < s.size() && !isspace((unsigned char)s[j]) && s[j] != '{' && s[j] != '}' && s[j] != '"') j++; w.push_back(s.substr(i, j - i)); i = j; } }
        int tief = 0; std::string aus; std::vector<std::string> z; auto zeile = [&] { if (z.size() == 1 && tief == 0 && kopf.empty()) kopf = Fundus::klein(z[0]); if (z.size() >= 2 && aus.empty()) { auto k = Fundus::klein(z[0]); if (size_t f = k.find('?'); f != k.npos) k = k.substr(f + 1); r[k] = z[1]; } };
        std::vector<bool> stumm; for (auto& t : w) { if (t == "\n") { if (!z.empty() && !(z.size() == 1 && tief > 0)) { zeile(); z.clear(); } } else if (t == "{") { std::string n = z.empty() ? "" : Fundus::klein(z[0]); if (tief == 0 && kopf.empty()) kopf = n; bool st = tief > 0 && (n == "proxies" || n.find("dx") != n.npos); stumm.push_back(st || (!stumm.empty() && stumm.back())); aus = stumm.back() ? "x" : ""; tief++; z.clear(); } else if (t == "}") { zeile(); z.clear(); if (!stumm.empty()) stumm.pop_back(); aus = !stumm.empty() && stumm.back() ? "x" : ""; tief--; } else z.push_back(t); }
    }
    int stoff(const std::string& name, int groesse, const float* ersatz) {
        auto i = stoffNr_.find(name); if (i != stoffNr_.end()) return i->second;
        std::map<std::string, std::string> w; std::string kopf, n = name;
        for (int t = 0; t < 5; t++) { auto d = fun_.lies(hand_, n); if (d.empty()) break; std::map<std::string, std::string> v; std::string k; vmt(std::string((char*)d.data(), d.size()), v, k); for (auto& [a, b] : v) w.insert({ a, b }); kopf = k; if (k != "patch" || !v.count("include")) break; n = Fundus::klein(v["include"]); }
        auto an = [&](const char* s) { auto q = w.find(s); return q != w.end() && atof(q->second.c_str()) != 0; };
        Modell::Stoff s{ -1, Modell::Dicht, an("$nocull"), { 1, 1, 1, 1 } };
        if (an("$no_draw") || w.count("%compilenodraw") && an("%compilenodraw")) { stoffNr_[name] = -1; return -1; }
        if (an("$additive")) s.art = Modell::Leucht; else if (an("$translucent") || w.count("$alpha") && atof(w["$alpha"].c_str()) < .99) s.art = Modell::Glas; else if (an("$alphatest")) s.art = Modell::Loch;
        if (w.count("$alpha")) s.farbe[3] = std::clamp((float)atof(w["$alpha"].c_str()), 0.f, 1.f);
        for (auto c : { "$color", "$color2" }) if (w.count(c)) { float f[3]; std::string t = w[c]; bool g = t.find('{') != t.npos; for (auto& q : t) if (strchr("[]{}", q)) q = ' '; if (sscanf_s(t.c_str(), "%f %f %f", f, f + 1, f + 2) == 3) for (int j = 0; j < 3; j++) s.farbe[j] *= std::clamp(g ? f[j] / 255 : f[j], 0.f, 2.f); }
        std::string b = Fundus::klein(w["$basetexture"]); while (!b.empty() && b[0] == '/') b.erase(0, 1); if (b.size() > 4 && b.substr(b.size() - 4) == ".vtf") b.resize(b.size() - 4);
        if (kopf.find("water") != kopf.npos) { s = { -1, Modell::Glas, 1, { .10f, .24f, .26f, .75f } }; b.clear(); }
        else if (kopf.find("refract") != kopf.npos && b.empty()) s = { -1, Modell::Glas, 0, { .6f, .75f, .8f, .18f } };
        else if (kopf.rfind("sprite", 0) == 0 || kopf.rfind("decalmodulate", 0) == 0) { if (kopf[0] == 's') s.art = Modell::Leucht; else s.art = Modell::Glas; }
        std::string v = "materials/" + b + ".vtf";
        if (!b.empty() && fun_.hat(v)) { auto [q, neu] = bildNr_.insert({ v, (int)bildName_.size() }); if (neu) bildName_.push_back({ v, groesse }); else bildName_[q->second].second = std::max(bildName_[q->second].second, groesse); s.bild = q->second; }
        else if (s.art == Modell::Dicht || s.art == Modell::Loch) { s.art = Modell::Dicht; for (int j = 0; j < 3; j++) s.farbe[j] = ersatz ? std::pow(std::clamp(ersatz[j], .02f, 1.f), .4545f) : .45f; }
        int nr = (int)m_->stoffe.size(); m_->stoffe.push_back(s); stoffNr_[name] = nr; return nr;
    }

    // ---- Bilder (.vtf) ----
    void bild(Fundus::Hand& h, size_t i) {
        auto d = fun_.lies(h, bildName_[i].first); if (d.size() < 64 || memcmp(d.data(), "VTF", 3)) return;
        uint32_t v2, kopf, form, fl; uint16_t w, ho, frames, tiefe = 1; memcpy(&v2, &d[8], 4); memcpy(&kopf, &d[12], 4); memcpy(&w, &d[16], 2); memcpy(&ho, &d[18], 2); memcpy(&fl, &d[20], 4); memcpy(&frames, &d[24], 2); memcpy(&form, &d[52], 4); int stufen = d[56], lw = d[61], lh = d[62]; if (v2 >= 2) memcpy(&tiefe, &d[63], 2);
        if (!w || !ho || !frames || stufen < 1 || stufen > 14) return; if (!tiefe) tiefe = 1; int seiten = fl & 0x4000 ? 6 : 1; if (seiten == 6) return;
        size_t o = kopf + (lw && lh ? (size_t)((lw + 3) / 4) * ((lh + 3) / 4) * 8 : 0);
        if (v2 >= 3 && d.size() > 80) { uint32_t n; memcpy(&n, &d[68], 4); for (uint32_t r = 0; r < n && 88 + r * 8 <= d.size(); r++) if (d[80 + r * 8] == 0x30 && !d[81 + r * 8]) { uint32_t q; memcpy(&q, &d[84 + r * 8], 4); o = q; } }
        int bl = form == 13 || form == 20 ? 8 : form == 14 || form == 15 ? 16 : 0, bpp = form == 0 || form == 1 || form == 11 || form == 12 || form == 16 ? 4 : form == 2 || form == 3 ? 3 : form == 4 || form == 6 || form == 17 ? 2 : form == 5 || form == 8 ? 1 : form == 24 || form == 25 ? 8 : 0; if (!bl && !bpp) return;
        auto gross = [&](int x, int y) { return bl ? (size_t)((x + 3) / 4) * ((y + 3) / 4) * bl : (size_t)x * y * bpp; };
        std::vector<size_t> an(stufen); for (int s = stufen - 1; s >= 0; s--) { an[s] = o; o += gross(std::max(1, w >> s), std::max(1, ho >> s)) * frames * tiefe; } if (o > d.size()) return;
        int s0 = 0, ziel = bildName_[i].second; while (s0 + 1 < stufen && std::max(w >> s0, ho >> s0) > ziel) s0++;
        auto& b = bildDaten_[i]; b.k.w = std::max(1, w >> s0); b.k.h = std::max(1, ho >> s0); if (bl && (b.k.w % 4 || b.k.h % 4)) return;
        b.k.form = bl == 8 ? 71 : form == 14 ? 74 : bl ? 77 : 28; // BC1, BC2, BC3, RGBA
        for (int s = s0; s < stufen; s++) { int x = std::max(1, w >> s), y = std::max(1, ho >> s); const uint8_t* q = &d[an[s]]; size_t g = gross(x, y); b.k.stufen++; if (bl) { b.d.insert(b.d.end(), q, q + g); continue; }
            for (int k = 0; k < x * y; k++, q += bpp) { uint8_t c[4]{ 0, 0, 0, 255 }; uint16_t z; switch (form) { case 0: memcpy(c, q, 4); break; case 1: c[0] = q[3]; c[1] = q[2]; c[2] = q[1]; c[3] = q[0]; break; case 11: c[0] = q[1]; c[1] = q[2]; c[2] = q[3]; c[3] = q[0]; break; case 12: case 16: c[0] = q[2]; c[1] = q[1]; c[2] = q[0]; if (form == 12) c[3] = q[3]; break; case 2: memcpy(c, q, 3); break; case 3: c[0] = q[2]; c[1] = q[1]; c[2] = q[0]; break; case 5: c[0] = c[1] = c[2] = q[0]; break; case 6: c[0] = c[1] = c[2] = q[0]; c[3] = q[1]; break; case 8: c[0] = c[1] = c[2] = 255; c[3] = q[0]; break;
                case 4: case 17: memcpy(&z, q, 2); c[form == 4 ? 0 : 2] = uint8_t((z & 31) * 255 / 31); c[1] = uint8_t((z >> 5 & 63) * 255 / 63); c[form == 4 ? 2 : 0] = uint8_t((z >> 11) * 255 / 31); break; default: for (int e = 0; e < 4; e++) { memcpy(&z, q + e * 2, 2); c[e] = form == 25 ? uint8_t(z >> 8) : (uint8_t)std::lround(std::clamp(std::pow(std::max(0.f, halb(z)), .4545f), 0.f, 1.f) * 255); } } b.d.insert(b.d.end(), c, c + 4); }
        }
    }
    static float halb(uint16_t h) { int e = h >> 10 & 31; float m = (h & 1023) / 1024.f; float v = e == 31 ? 65504.f : e ? std::ldexp(1 + m, e - 15) : std::ldexp(m, -14); return h & 0x8000 ? -v : v; }
    static uint16_t zuHalb(float f) { if (f != f) f = 0; f = std::clamp(f, -65000.f, 65000.f); uint32_t x; memcpy(&x, &f, 4); uint32_t s = x >> 16 & 0x8000; int e = (int)(x >> 23 & 255) - 112; if (e <= 0) return (uint16_t)s; return (uint16_t)(s | e << 10 | (x >> 13 & 1023)); }

    // ---- Formen (.mdl, .vvd, .vtx) ----
    Form form(Fundus::Hand& h, const std::string& mdl, int haut, int body) {
        Form f; std::string st = mdl.substr(0, mdl.size() - 4); auto m = fun_.lies(h, mdl), v = fun_.lies(h, st + ".vvd"), x = fun_.lies(h, st + ".dx90.vtx"); if (x.empty()) x = fun_.lies(h, st + ".dx80.vtx"); if (x.empty()) x = fun_.lies(h, st + ".sw.vtx"); if (x.empty()) x = fun_.lies(h, st + ".vtx");
        auto I = [](const std::vector<uint8_t>& d, size_t o) { int r = 0; if (o + 4 <= d.size()) memcpy(&r, &d[o], 4); return r; }; auto S = [](const std::vector<uint8_t>& d, size_t o) { uint16_t r = 0; if (o + 2 <= d.size()) memcpy(&r, &d[o], 2); return r; }; auto T = [](const std::vector<uint8_t>& d, size_t o) { std::string s; while (o < d.size() && d[o]) s += (char)d[o++]; return s; };
        auto fehlt = [&](const char* w) { std::lock_guard l(sperre_); if (fehltForm_.size() < 12) fehltForm_.push_back(mdl + " (" + w + ")"); return Form{}; };
        if (m.size() < 240 || memcmp(m.data(), "IDST", 4)) return fehlt("mdl"); if (v.size() < 64 || memcmp(v.data(), "IDSV", 4)) return fehlt("vvd"); if (x.size() < 36) return fehlt("vtx");
        // Ecken, wenn noetig neu geordnet
        int lods = I(v, 12), fix = I(v, 48), fixO = I(v, 52), vo = I(v, 56), zahl = I(v, 16); if (zahl <= 0 || zahl > 2000000 || vo < 0 || lods < 1) return fehlt("vvd"); std::vector<uint32_t> ord; if (fix > 0) { for (int i = 0; i < fix; i++) { int s = I(v, fixO + i * 12 + 4), n = I(v, fixO + i * 12 + 8); if (s < 0 || n < 0 || n > 2000000) return fehlt("fix"); for (int k = 0; k < n; k++) ord.push_back(s + k); } } else for (int i = 0; i < zahl; i++) ord.push_back(i);
        // Namen der Stoffe
        int nt = I(m, 204), to = I(m, 208), nc = I(m, 212), co = I(m, 216), sr = I(m, 220), sf = I(m, 224), so = I(m, 228); std::vector<std::string> dirs; for (int i = 0; i < nc && i < 64; i++) dirs.push_back(Fundus::klein(T(m, I(m, co + i * 4)))); if (haut < 0 || haut >= sf) haut = 0;
        auto stoffName = [&](int mat) { int t = mat; if (sr > 0 && mat < sr) t = S(m, so + ((size_t)haut * sr + mat) * 2); if (t >= nt) t = 0; std::string n = Fundus::klein(T(m, to + t * 64 + (size_t)I(m, to + t * 64))), r; for (auto& d : dirs) { auto p = Fundus::klein("materials/" + d + "/" + n + ".vmt"); if (fun_.hat(p)) return p; if (r.empty()) r = p; } auto p = Fundus::klein("materials/" + n + ".vmt"); return fun_.hat(p) || r.empty() ? p : r; };
        int bp = I(m, 232), bo = I(m, 236), xl = std::clamp(I(x, 20), 1, 8), xb = I(x, 28), xo = I(x, 32); if (bp != xb) return fehlt("teile"); std::vector<int> neu(ord.size(), -1);
        int flags = I(m, 152); (void)flags;
        for (int l = 0; l < std::min(xl, 8) && f.st.size() < 4; l++) {
            std::vector<std::pair<std::string, std::vector<uint32_t>>> teile; size_t dr = 0;
            for (int b = 0; b < bp; b++) {
                size_t mb = bo + b * 16, xb1 = xo + b * 8; int nm = I(m, mb + 4), base = std::max(1, I(m, mb + 8)), mi = I(m, mb + 12); if (nm <= 0) continue; int w = (body / base) % nm; size_t mm = mb + mi + w * 148, xm = xb1 + I(x, xb1 + 4) + w * 8; if (l >= I(x, xm)) continue; size_t lo = xm + I(x, xm + 4) + l * 12; int ne = I(m, mm + 72), eo = I(m, mm + 76), vi = I(m, mm + 84) / 48;
                for (int e = 0; e < ne && e < I(x, lo); e++) {
                    size_t me = mm + eo + e * 116, xe = lo + I(x, lo + 4) + e * 9; int mat = I(m, me), voff = I(m, me + 12); std::vector<uint32_t> idx;
                    for (int g = 0; g < I(x, xe); g++) { size_t sg = xe + I(x, xe + 4) + g * 25; int nv = I(x, sg), nvo = I(x, sg + 4), ni = I(x, sg + 8), nio = I(x, sg + 12); if (ni < 0 || ni > 3000000 || nv < 0) return fehlt("vtx");
                        for (int i = 0; i + 2 < ni; i += 3) { uint32_t t[3]; bool ok = true; for (int c = 0; c < 3; c++) { int a = S(x, sg + nio + (size_t)(i + c) * 2); int q = S(x, sg + nvo + (size_t)a * 9 + 4); size_t z = (size_t)vi + voff + q; if (a >= nv || z >= ord.size()) { ok = false; break; }
                                if (neu[z] < 0) { size_t p = (size_t)vo + (size_t)ord[z] * 48; if (p + 48 > v.size()) { ok = false; break; } Modell::EckeM k{}; memcpy(k.p, &v[p + 16], 12); float n[3], uv[2]; memcpy(n, &v[p + 28], 12); memcpy(uv, &v[p + 40], 8); for (int j = 0; j < 3; j++) k.n[j] = (int8_t)std::lround(std::clamp(n[j], -1.f, 1.f) * 127); k.uv[0] = zuHalb(uv[0]); k.uv[1] = zuHalb(uv[1]); neu[z] = (int)f.e.size(); f.e.push_back(k); } t[c] = neu[z]; }
                            if (!ok) continue; auto &A = f.e[t[0]], &B = f.e[t[1]], &C = f.e[t[2]]; V3 kr = kreuz({ B.p[0] - A.p[0], B.p[1] - A.p[1], B.p[2] - A.p[2] }, { C.p[0] - A.p[0], C.p[1] - A.p[1], C.p[2] - A.p[2] }); float r = 0; for (int j = 0; j < 3; j++) r += kr[j] * ((float)A.n[j] + B.n[j] + C.n[j]); if (r < 0) std::swap(t[1], t[2]); idx.insert(idx.end(), t, t + 3); } }
                    if (!idx.empty()) { dr += idx.size() / 3; auto n = stoffName(mat); bool da = false; for (auto& q : teile) if (q.first == n) { q.second.insert(q.second.end(), idx.begin(), idx.end()); da = true; break; } if (!da) teile.push_back({ n, std::move(idx) }); }
                }
            }
            if (teile.empty()) break; size_t alt = 0; if (!f.st.empty()) for (auto& q : f.st.back()) alt += q.second.size() / 3; if (!f.st.empty() && dr > alt * 7 / 10) continue; f.st.push_back(std::move(teile));
        }
        if (f.st.empty()) return fehlt("leer"); return f;
    }
};

inline std::vector<Modellbau::Tritt> treppenVon(const Karte& k) { try { Modellbau b; return b.treppen(k, steamOrdner()); } catch (const std::exception&) { return {}; } }
