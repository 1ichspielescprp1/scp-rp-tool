#pragma once
// Das Aussehen an einer Stelle: Farben, Abstaende, Rundungen, Schriftgroessen, Bewegung.
// Ruhig wie die Einstellungen von macOS: Grau und Weiss, eine Akzentfarbe, Rot, Orange und Gruen nur fuer einen Stand.

namespace S { // Masse, alles im Raster von 8 (halbe Schritte 4)
constexpr float rand = 32, kopf = 96, zeile = 16;           // Rand der Seite, Inhalt beginnt darunter, Einzug in einer Tafel
constexpr float tafel = 12, knopf = 8, klein = 6;          // Rundungen
constexpr float leiste = 220, eintrag = 34, abstand = 24;   // Seitenleiste, Hoehe eines Eintrags, Luft zwischen Tafeln
constexpr float hoch = 32, reihe = 48;                      // Hoehe von Knopf und Zeile
constexpr float seite = 1240, inhalt = seite - 2 * rand;    // so breit wird eine Seite hoechstens, ohne den Rand links und rechts
constexpr double dauer = .22;                               // Sekunden je Bewegung
// Nur diese Schriftgroessen gibt es: Klein, Text, Zwischentitel, gross, Titel, Zahl
inline int schrift(int g) { return g <= 12 ? 12 : g <= 15 ? 14 : g <= 18 ? 17 : g <= 24 ? 22 : g <= 33 ? 28 : 38; }
}

// Fuenf Layouts: andere Anordnung, gleiche Farben. Farben, Hell und Schrift stellt man getrennt davon ein.
enum Layout { L_D1 = 5, L_D2, Layouts }; // 0 bis 4 waren alte Layouts, wer eins davon hatte, bekommt Design 1
struct Akzent { const wchar_t* name; UINT f; };
static const Akzent akzente[] = { { L"Blau", 0x0071E3 }, { L"Lila", 0x8944AB }, { L"Pink", 0xD6336C }, { L"Rot", 0xD93A32 }, { L"Orange", 0xE8710A }, { L"Gold", 0xD9A300 }, { L"Grün", 0x2E9E4A }, { L"Türkis", 0x0E9AA7 }, { L"Gelb", 0xF5BE1E } };
constexpr int AkzentGelb = 8;

namespace K { constexpr UINT gelb = 0xE6B800, grau = 0x8E8E93; } // Code Yellow und "unbekannt"

namespace F { // gelb = Akzent als Flaeche, akz = Akzent als Schrift, dunkel = Schrift auf dem Akzent, flaeche = Tafel, hoch = Eingabe und Knopf, hover = darunter liegt die Maus, matt = graue Schrift, wahl = gewaehltes Segment
static UINT grund, seite, flaeche, hoch, hover, linie, text, matt, gelb, akz, muell, nichts, rot, warn, gut, dunkel, karte, ueber, wahl;
static bool hell = false;
}
static double leuchte(UINT c) { auto k = [&](int s) { double v = ((c >> s) & 255) / 255.; return v <= .04045 ? v / 12.92 : std::pow((v + .055) / 1.055, 2.4); }; return .2126 * k(16) + .7152 * k(8) + .0722 * k(0); }

static void setzeFarben(bool hell, UINT akzent, int design) { // design: 1 oder 2
    struct Satz { UINT grund, seite, flaeche, hoch, hover, linie, text, matt, muell, nichts, rot, warn, gut, karte, ueber, wahl; };
    static constexpr Satz eins{ 0x141517, 0x0D0E0F, 0x1A1B1E, 0x26282B, 0x303236, 0x2B2D31, 0xF1F1EE, 0xA3A6AB, 0x85888D, 0x4A4D52, 0xFF6257, 0xF4B52E, 0x57C077, 0x141517, 0xFFFFFF, 0x4A4D52 },
        zwei{ 0x1B1D1C, 0x111312, 0x222524, 0x272B2A, 0x323736, 0x323635, 0xF2F3EF, 0xA0A5A2, 0x858A87, 0x4B504E, 0xFF6F61, 0xF5BE1E, 0x5FC37E, 0x1B1D1C, 0xFFFFFF, 0x4B504E },
        hell12{ 0xF7F7F5, 0xECECE9, 0xFFFFFF, 0xEAEAE6, 0xDEDED9, 0xDCDCD7, 0x141517, 0x5F6267, 0x9A9DA1, 0xCFCFCB, 0xC62A1B, 0x8F5A00, 0x1E7A3C, 0xE9E9E5, 0x000000, 0xFFFFFF };
    const Satz& s = hell ? hell12 : design == 1 ? eins : zwei; F::hell = hell; F::grund = s.grund; F::seite = s.seite; F::flaeche = s.flaeche; F::hoch = s.hoch; F::hover = s.hover; F::linie = s.linie; F::text = s.text; F::matt = s.matt; F::muell = s.muell; F::nichts = s.nichts; F::rot = s.rot; F::warn = s.warn; F::gut = s.gut; F::karte = s.karte; F::ueber = s.ueber; F::wahl = s.wahl;
    F::gelb = akzent; F::dunkel = leuchte(akzent) > .36 ? 0x000000 : 0xFFFFFF;
    F::akz = akzent; auto misch = [](UINT f, int nach, float t) { auto k = [&](int q) { const float v = float(f >> q & 255); return (UINT)std::lround(v + (nach - v) * t) << q; }; return k(16) | k(8) | k(0); };
    for (int i = 0; i < 40 && (hell ? leuchte(F::akz) > .18 : leuchte(F::akz) < .30); i++) F::akz = misch(F::akz, hell ? 0 : 255, .06f); // als Schrift immer gut lesbar
}
