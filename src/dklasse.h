// D-Klasse zum Nachschlagen: der Tagesablauf im D-Trakt und was der Tueftler basteln kann. Zahlen stehen so in den Einstellungen des Servers, Stand 26.12.2026.
#pragma once
#include <string>
#include <vector>

namespace dklasse {
struct Punkt { const wchar_t *name, *tu; int min; };
inline constexpr Punkt tag[] = { { L"Freizeit", L"Mach, was du willst.", 20 }, { L"Arbeitszeit", L"Ab in die Mine, Erze abbauen.", 15 }, { L"Duschzeit", L"Ab in die Duschen.", 5 }, { L"Essenszeit", L"Ab in die Cafeteria.", 10 }, { L"Fitnesszeit", L"Ab in den Fitnessraum.", 10 },
    { L"Duschzeit", L"Ab in die Duschen.", 5 }, { L"Essenszeit", L"Ab in die Cafeteria.", 10 }, { L"Freizeit", L"Mach, was du willst.", 20 }, { L"Schlafenszeit", L"Ab in die Zelle. Du hast 2:30 Minuten.", 5 } };
inline constexpr Punkt sonder[] = { { L"Razzia", L"Ab in die Cafeteria, du wirst durchsucht.", 10 }, { L"Lockdown", L"Ab in die Zelle. Draußen darfst du terminiert werden.", 7 } };

enum Stufe { Gewoehnlich, Ungewoehnlich, Selten, Episch, Legendaer };
inline constexpr const wchar_t* stufen[] = { L"Gewöhnlich", L"Ungewöhnlich", L"Selten", L"Episch", L"Legendär" };
inline constexpr unsigned stufenF[] = { 0x9A9AA0, 0x2FB344, 0x2F7FE0, 0xA335EE, 0xFF8000 };
struct Bau { const wchar_t* name; Stufe s; int teile, sek; };
struct BauArt { const wchar_t* name; std::vector<Bau> v; };
inline constexpr int maxTeile = 30;
inline const std::vector<BauArt>& bauen() {
    static const std::vector<BauArt> v{
        { L"Medizin", { { L"Bandage", Gewoehnlich, 1, 60 }, { L"Verbandskasten 25%", Ungewoehnlich, 3, 180 }, { L"Verbandskasten 50%", Selten, 5, 240 }, { L"Alter Defibrillator", Episch, 10, 360 }, { L"Letale Injektion", Legendaer, 20, 900 } } },
        { L"Rüstung und Implantate", { { L"25% Rüstung", Ungewoehnlich, 4, 300 }, { L"Sprunghöhe-Implantat", Selten, 6, 360 }, { L"50% Rüstung", Selten, 7, 360 }, { L"Geschwindigkeits-Implantat", Episch, 8, 480 }, { L"Vitalitäts-Implantat", Episch, 9, 600 }, { L"100% Rüstung", Legendaer, 12, 480 }, { L"Tarnung", Legendaer, 15, 720 }, { L"Altes Riot Schild", Legendaer, 20, 960 } } },
        { L"Nahkampf", { { L"Baseballschläger", Ungewoehnlich, 8, 300 }, { L"Spaten", Ungewoehnlich, 8, 300 }, { L"Kabar", Ungewoehnlich, 8, 300 }, { L"Extrema Ratio MK21", Selten, 9, 330 }, { L"Axt", Selten, 9, 330 }, { L"Machete", Episch, 10, 360 }, { L"Vorschlaghammer", Episch, 11, 420 }, { L"Katana", Legendaer, 13, 480 } } },
        { L"Schusswaffen und Granaten", { { L"Zufällige Granate", Selten, 10, 480 }, { L"Zufällige Pistole", Selten, 15, 600 }, { L"Zufällige Maschinenpistole", Episch, 25, 900 }, { L"Zufällige Schrotflinte", Episch, 26, 900 }, { L"Zufälliges Sturmgewehr", Legendaer, 30, 1200 } } },
        { L"Werkzeug", { { L"Notizblock", Gewoehnlich, 1, 60 }, { L"Taschenlampe", Gewoehnlich, 3, 120 }, { L"Besen", Gewoehnlich, 4, 180 }, { L"Kleine Munitionskiste", Gewoehnlich, 4, 240 }, { L"Nachtsichtgerät", Ungewoehnlich, 4, 300 }, { L"Funkgerät", Ungewoehnlich, 5, 480 }, { L"Bauhammer", Selten, 5, 600 }, { L"Aufsätzekiste", Selten, 8, 360 }, { L"Plastikhandschellen", Episch, 10, 600 } } } };
    return v;
}
inline std::wstring minuten(int sek) { return std::to_wstring(sek / 60) + (sek % 60 ? L",5" : L"") + L" min"; }
}
