// Krankheiten-Helfer: Symptome zu Krankheit. Werte aus sh_sickness.lua und treatment (Stand 12.2026).
#pragma once
#include <array>
#include <string>
#include <vector>
namespace krank {
struct Krank { const wchar_t *name; int husten, temp, brechen; const wchar_t *anst, *hilft; int farbe; }; // husten 1 ja, 0 nein. temp 0 hoch, 1 normal, 2 niedrig. brechen 0 oft, 1 manchmal, 2 nie. farbe 0 egal, 1 Tablette, 2 schlimm
inline constexpr Krank liste[] = {
    { L"Allergie", 1, 1, 2, L"Nein", L"Keine Tablette hilft", 0 },
    { L"Erkältung, Keuchhusten", 1, 0, 2, L"Ja", L"Keine Tablette hilft", 0 },
    { L"Grippe, Bronchitis", 1, 0, 1, L"Ja", L"Antibiotikum Typ A oder B, der Bluttest zeigt welches", 1 },
    { L"SCP-008", 1, 0, 1, L"Sehr", L"Isolieren. Tabletten heilen es nicht, wer stirbt, wird ein Zombie", 2 },
    { L"Lebensmittelvergiftung", 0, 0, 0, L"Nein", L"Elektrolyt-Tabletten", 1 },
    { L"Vergiftung", 0, 2, 1, L"Nein", L"Antitoxin, schnell. Nur wenn der Bluttest es bestätigt", 2 },
};
inline constexpr int Anzahl = (int)std::size(liste);
struct Frage { const wchar_t* text; std::array<const wchar_t*, 4> wahl; int n; }; // die letzte Wahl ist immer "Weiss nicht"
inline constexpr Frage fragen[] = { { L"Hustet er?", { L"Ja", L"Nein", L"Weiß nicht" }, 3 }, { L"Temperatur auf dem Scanner", { L"Zu hoch", L"Normal", L"Zu niedrig", L"Weiß nicht" }, 4 }, { L"Übergibt er sich?", { L"Oft", L"Manchmal", L"Nein", L"Weiß nicht" }, 4 } };
using Antwort = std::array<int, 3>;
inline constexpr Antwort leer{ 2, 3, 3 };
// "Nein" beim Uebergeben schliesst Grippe, SCP-008 und Gift nicht aus: das kommt dort nur ab und zu vor.
inline bool passt(const Krank& k, const Antwort& a) {
    if (a[0] != 2 && k.husten != (a[0] == 0)) return false; if (a[1] != 3 && k.temp != a[1]) return false;
    return a[2] == 3 || (a[2] == 2 ? k.brechen != 0 : k.brechen == a[2]);
}
inline std::vector<int> moeglich(const Antwort& a) { std::vector<int> v; for (int i = 0; i < Anzahl; i++) if (passt(liste[i], a)) v.push_back(i); return v; }
inline std::wstring titel(const Antwort& a) {
    if (a == leer) return L"Klick links an, was du siehst"; const auto v = moeglich(a); if (v.empty()) return L"Passt zu keiner Krankheit"; std::wstring s; for (size_t i = 0; i < v.size(); i++) s += (i ? i + 1 == v.size() ? L" oder " : L", " : L"") + std::wstring(liste[v[i]].name); return s;
}
inline const wchar_t* warnung(const Antwort& a) {
    if (a == leer) return L""; const auto v = moeglich(a); if (v.empty()) return L"Prüf die Symptome noch einmal und teste das Blut."; bool z = false; for (int i : v) z |= i == 3; return z ? v.size() > 1 ? L"Erst Blut testen, es kann SCP-008 sein." : L"Abstand halten, das ist sehr ansteckend." : v.size() > 1 ? L"Erst Blut testen, dann behandeln." : L"";
}
inline const wchar_t* husten(const Krank& k) { return k.husten ? L"Ja" : L"Nein"; }
inline const wchar_t* temp(const Krank& k) { return fragen[1].wahl[k.temp]; }
inline const wchar_t* brechen(const Krank& k) { return fragen[2].wahl[k.brechen]; }
}
