#pragma once
// Was bringt gerade am meisten Geld? Reihenfolge der naechsten Schritte fuer D-Klasse und Zivilist. Rechnet nur, malt und speichert nichts.
// Belohnung: jede Stunde einmal, haengt davon ab, wer online ist. Im Schnitt etwa 50 $ je Spieler, das ist geschaetzt.
#include "drucker.h"
namespace geld {
using Uhr = long long; // Millisekunden
inline constexpr int ausweis = 1000, jeSpieler = 50, muell = 13; inline constexpr Uhr stunde = 3600000;
enum class Beruf { DKlasse, Zivilist, Anderer };
struct Plan { double netto = 0; unsigned m = 0; int preis = 0; };
// Alles voll abgezogen: Wird der Drucker weggenommen, kommt nichts zurueck.
inline Plan plan(drucker::Lage l, bool faelschen) {
    Plan b; b.netto = -1e9; for (unsigned m = 0; m < 1u << drucker::module; m++) {
        int n = 0; bool ok = true; for (int i = 0; i < drucker::module; i++) if (m >> i & 1) { n++; ok &= l.vip || !drucker::modul[i].vip; } if (!ok || n > drucker::plaetze) continue;
        const auto w = drucker::rechne(l, m); if (const double g = w.geld - w.preis - (faelschen ? ausweis : 0); g > b.netto + .01) b = { g, m, w.preis };
    } return b;
}
inline double schritt(unsigned m) { double s = drucker::takt; for (int i = 0; i < drucker::module; i++) if (m >> i & 1) s -= drucker::modul[i].schnell; return s; }
inline int drin(const drucker::Lage& l, unsigned m, Uhr seit) { const auto w = drucker::rechne(l, m); const double s = schritt(m); return (int)std::min<Uhr>((Uhr)(std::max<Uhr>(0, seit) / 1000 / s), (Uhr)std::llround(w.voll / s)) * w.jeDruck; }
enum class Art { Retten, Leeren, Ausbrechen, Aufstellen, Muell, Garten, Warnung };
struct Schritt { Art a; Uhr in = 0; int wert = -1; bool operator==(const Schritt&) const = default; }; // in: Millisekunden, 0 = jetzt, -1 = nebenbei, -2 = wenn es ruhig ist
struct Eingabe { Beruf b = Beruf::DKlasse; bool gefahr = false, mitDrucker = true, steht = false; Uhr jetzt = 0, belohnung = 0, geleert = 0; int spieler = 60; drucker::Lage l; unsigned module = 0; };
inline Uhr leerenIn(const Eingabe& e) { return std::max<Uhr>(0, e.geleert + std::min(e.l.leeren, drucker::rechne(e.l, e.module).voll) * 1000LL - e.jetzt); }
inline Uhr belohnungIn(const Eingabe& e) { return e.belohnung ? std::clamp<Uhr>(e.belohnung + stunde - e.jetzt, 0, stunde) : 0; }
inline std::vector<Schritt> schritte(const Eingabe& e) {
    std::vector<Schritt> v; if (e.b == Beruf::Anderer) return v; const bool d = e.b == Beruf::DKlasse;
    if (e.steht) { const int g = drin(e.l, e.module, e.jetzt - e.geleert); if (e.gefahr) v.push_back({ Art::Retten, 0, g }); else { const Uhr in = leerenIn(e); v.push_back({ Art::Leeren, in, in ? drin(e.l, e.module, e.jetzt - e.geleert + in) : g }); } }
    if (d) v.push_back({ Art::Ausbrechen, belohnungIn(e), e.spieler * jeSpieler });
    if (!e.steht && e.mitDrucker) { auto l = e.l; l.pass = !d; auto p = plan(l, false); if (d) { l.pass = true; if (const auto q = plan(l, true); q.netto > p.netto) p = q; } v.push_back({ Art::Aufstellen, e.gefahr ? -2 : 0, (int)std::lround(p.netto) }); }
    if (d) v.push_back({ Art::Muell, -1, muell }); else { v.push_back({ Art::Garten, -1 }); if (e.steht || e.mitDrucker) v.push_back({ Art::Warnung, -1 }); }
    std::stable_sort(v.begin(), v.end(), [](auto& a, auto& b) { auto k = [](Uhr i) { return i == -1 ? 4 * stunde : i == -2 ? 3 * stunde : i; }; return k(a.in) < k(b.in); }); return v;
}
}
