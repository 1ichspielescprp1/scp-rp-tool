#pragma once
// Welche Module lohnen sich im Gelddrucker? Werte aus den Dateien, die der Server an jeden Spieler schickt (entities/money_printer/shared.lua, 12.2026).
// Nicht darin steht, was nur der Server rechnet. Angenommen ist: voller Speicher = er druckt nicht und lernt nicht. Bei 100 % Hitze macht er Pause und kuehlt doppelt so schnell ab, wie er heiss wird.
#include <algorithm>
#include <array>
#include <cmath>
#include <vector>
namespace drucker {
struct Level { int braucht; double mal; int speicher; };
inline constexpr Level level[] = { { 250, 1, 150 }, { 500, 1.2, 200 }, { 750, 1.4, 250 }, { 1000, 1.6, 300 }, { 1250, 1.8, 350 }, { 1500, 2, 400 } };
inline constexpr int hoechst = (int)std::size(level), plaetze = 3, takt = 10; // Sekunden je Druck
inline constexpr double menge = 12, hitze = 2.5, lernt = 25, ohnePass = .4, zurueck = .5;
struct Modul { const wchar_t* name; const wchar_t* was; int preis; bool vip; double mal, kuehl, schnell, speicher, lern; };
inline constexpr Modul modul[] = {
    { L"Tuner", L"Druckt mehr Geld", 200, false, .2, 0, 0, 0, 0 }, { L"Kühler", L"Halb so viel Hitze", 300, false, 0, .5, 0, 0, 0 }, { L"Overclocker", L"Druckt schneller, wird etwas heißer", 500, true, 0, -.1, 2.5, 0, 0 },
    { L"Großer Speicher", L"Doppelt so viel Platz", 300, false, 0, 0, 0, 1, 0 }, { L"Lernmodul", L"20 % mehr Erfahrung", 400, false, 0, 0, 0, 0, .2 } }; // Leiser Motor und Sicherung bringen weder Geld noch Erfahrung
inline constexpr int module = (int)std::size(modul);
struct Lage { int lv = 1; double exp = 0; bool pass = true, vip = false; int leeren = 180, dauer = 3600; bool operator==(const Lage&) const = default; }; // leeren, dauer in Sekunden
struct Werte { double geld = 0, gewinn = 0; int preis = 0, lv = 1, bis6 = -1, naechst = -1, voll = 0, heiss = 0, jeDruck = 0; }; // Zeiten in Sekunden, -1 = in der Zeit nicht
inline Werte rechne(const Lage& l, unsigned drin) {
    double mal = 0, kuehl = 0, schnell = 0, sp = 0, lern = 0; Werte w; for (int i = 0; i < module; i++) if (drin >> i & 1) { auto& m = modul[i]; mal += m.mal; kuehl += m.kuehl; schnell += m.schnell; sp += m.speicher; lern += m.lern; w.preis += m.preis; }
    const double pass = l.pass ? 1 : ohnePass, schritt = takt - schnell, heiz = hitze * (1 - kuehl); auto je = [&](int lv) { return (int)std::lround(menge * pass * (level[lv - 1].mal + mal)); }; auto platz = [&](int lv) { return (int)std::lround(level[lv - 1].speicher * (1 + sp) * pass); };
    int lv = std::clamp(l.lv, 1, hoechst), geld = 0; double exp = std::clamp(l.exp, 0., level[lv - 1].braucht - 1.), t = 0, heiss = 0, besuch = l.leeren; bool pause = false; w.jeDruck = je(lv); w.voll = (int)std::ceil(std::ceil((double)platz(lv) / std::max(1, je(lv))) * schritt); w.heiss = (int)std::ceil(std::ceil(100 / heiz - 1e-9) * schritt); if (lv == hoechst) w.bis6 = 0;
    for (t = schritt; t <= l.dauer; t += schritt) {
        while (besuch <= t) { w.geld += geld; geld = 0; besuch += l.leeren; }
        const bool voll = geld >= platz(lv); if (pause || voll) { heiss = std::max(0., heiss - hitze * 2 * schritt / takt); if (heiss <= 0) pause = false; continue; }
        geld = std::min(platz(lv), geld + je(lv)); heiss += heiz; if (heiss >= 100) pause = true;
        if (lv < hoechst && (exp += lernt * (1 + lern)) >= level[lv - 1].braucht) { exp -= level[lv - 1].braucht; lv++; if (w.naechst < 0) w.naechst = (int)t; if (lv == hoechst) w.bis6 = (int)t; }
    }
    w.geld += geld; w.lv = lv; w.gewinn = w.geld - w.preis * (1 - zurueck); return w; // beim Verkaufen kommt die Haelfte zurueck
}
// ziel 0 = am meisten Geld, 1 = am schnellsten auf Level 6
inline unsigned beste(const Lage& l, int ziel) {
    unsigned b = 0; Werte bw = rechne(l, 0); auto dauer = [&](const Werte& w) { return w.bis6 >= 0 ? w.bis6 : 1 << 28; };
    for (unsigned m = 1; m < 1u << module; m++) {
        int n = 0; bool ok = true; for (int i = 0; i < module; i++) if (m >> i & 1) { n++; ok &= l.vip || !modul[i].vip; } if (!ok || n > plaetze) continue; const auto w = rechne(l, m); bool besser;
        if (ziel == 1 && l.lv < hoechst) { const int a = dauer(w), c = dauer(bw); besser = a != c ? a < c : a == 1 << 28 && w.lv != bw.lv ? w.lv > bw.lv : w.gewinn > bw.gewinn; } else besser = w.gewinn > bw.gewinn;
        if (besser) { b = m; bw = w; }
    } return b;
}
}
