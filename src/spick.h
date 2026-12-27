// Spickzettel: Texte zum Nachschlagen beim Spielen. Grundlage ist Server-Wissen.md, am 26.12.2026 mit den Lua-Dateien vom Server abgeglichen.
#pragma once
#include "dklasse.h"
#include "krank.h"
#include <string>
#include <vector>
namespace spick {
struct Scp { const wchar_t *nr, *name; std::vector<const wchar_t*> schritte; bool sicher; // ab hier aus den Server-Dateien
    int leben = 0, taser = -1; const wchar_t* fessel = L""; int level = 0; bool vip = false; int zahl = 1; }; // leben 0 = nicht bekannt. taser 0 wirkt nicht, 1 ja, 2 nur kurz, 3 nur beim normalen Teddy
struct To { const wchar_t *wer, *name, *ab, *bei, *info, *themen, *test; };
struct Med { const wchar_t* name; std::vector<const wchar_t*> zeilen; const wchar_t* achtung; };
inline const std::vector<Scp>& scps() { static const std::vector<Scp> v = {
    { L"008", L"", { L"CT macht das, mit Hazmat", L"Zombies abknallen", L"Wer noch lebt: zum Arzt" }, true },
    { L"035", L"", { L"Wer die Maske trägt: abknallen", L"Hazmat an", L"Maske zurück in die Zelle" }, true, 3000, 2, L"", 40 },
    { L"049", L"", { L"Zombies zuerst töten", L"Mit Waffen bedrohen: 5 Leute, mit Hazmat reichen 3", L"Nur mit Hazmat fesseln, sonst bist du sofort tot", L"Handschellen dran, ab in die Zelle" }, true, 5000, 2, L"Handschellen, aber nur im Hazmat", 60 },
    { L"066", L"", { L"Leine dran, ab in die Glaszelle", L"Zickt es rum: Taser" }, true, 250, 1, L"Leine" },
    { L"096", L"", { L"Nicht angucken!", L"Warten, bis es ruhig ist", L"Sack übern Kopf, dann erst geht die Leine", L"Ab in die Zelle", L"In die Zelle locken ist verboten" }, true, 100000, 2, L"Leine, erst mit Sack auf dem Kopf", 40 },
    { L"106", L"", { L"Zelle runterfahren", L"D-Klasse in den Femur Breaker", L"Sound und Femur Breaker an", L"30 Sekunden warten, bis es drin ist", L"Zelle hochfahren", L"Restliche Portale suchen" }, true, 100000, 0, L"", 90 },
    { L"131", L"", { L"Zurückscheuchen", L"Klappt nicht: Leine oder Taser" }, true, 0, 1, L"Leine", 35, false, 2 },
    { L"173", L"", { L"Mindestens 3 Leute", L"Alle gucken es an, nicht weggucken", L"Einer kommt von hinten mit dem Käfig" }, true, 100000, 0, L"Nur der Käfig", 50 },
    { L"343", L"", { L"Nichts machen, ist friedlich", L"Spielen nur Admins" }, true, 100000, 0, L"" },
    { L"457", L"", { L"CT im Hazmat geht vor", L"Erst alles löschen, was brennt", L"Dann 457 löschen, bis es ganz klein ist", L"Leine dran, vorher geht sie nicht" }, true, 100000, 0, L"Leine, erst wenn es ganz klein ist", 50, true },
    { L"527", L"", { L"Darf nur in der LCZ frei rumlaufen, nicht in HCZ oder EZ", L"Will unbedingt ausbrechen: immer im Auge behalten", L"Baut es Mist: 5 oder 10 Minuten Einzelhaft", L"Wehrt es sich: Taser", L"Hat es eine Waffe, kann es jeden abschießen", L"Darf D-Klassen nur folgen, nicht mit ihnen zusammenarbeiten" }, true, 200, 1, L"Handschellen", 20, true },
    { L"662", L"", { L"Zum Butler sagen: „Wir brauchen dich nicht mehr“", L"Wegschicken kann ihn nur, wer ihn gerufen hat, denn nur auf den hört er" }, true, 400, 1, L"Handschellen" },
    { L"682", L"", { L"Mit Waffen und Gas lähmen", L"Genau 1 Morphium, bei 2 kommt es frei", L"Leine dran, Handschellen gehen nicht" }, true, 8000, 0, L"Leine", 80 },
    { L"939", L"", { L"Alle abknallen, es kann zwei geben", L"Eier kaputt machen" }, true, 7500, 2, L"Leine", 40, true, 2 },
    { L"966", L"", { L"Nachtsicht an: Alt + F", L"Alle abknallen, es kann zwei geben" }, true, 4000, 2, L"Leine", 30, true, 2 },
    { L"999", L"", { L"Mit Süßigkeiten anlocken" }, true, 1000, 2, L"Leine", 25 },
    { L"1048", L"", { L"Normaler Teddy: darf frei in der LCZ rumlaufen", L"Mutierter Teddy: Heavy-Einheiten gehen vor", L"In die Ecke drängen", L"Nah ran! Auf Distanz macht er mehr Schaden", L"Er schreit alle 90 Sekunden: 40 Schaden im Umkreis von 8 Metern", L"Abknallen: 3500 Leben, Taser wirkt nicht" }, true, 0, 3, L"Leine", 55 },
    { L"3199", L"", { L"Wunderwaffe kaufen, MTF/CT-Baracke", L"Huhn abknallen", L"Eier suchen und weglasern, etwa 40 Sekunden draufhalten" }, true, 4000, 2, L"Leine", 70 },
    { L"4287", L"Taube", { L"Taser", L"Leine dran" }, true, 50, 1, L"Leine", 50 },
}; return v; }
// Kurz fuer die Listen: gruppe 0 einfangen, 1 abknallen, 2 friedlich. rot = der gefaehrliche Schritt (-1 keiner), statt = was an seiner Stelle in der Liste steht
struct Kurz { const wchar_t* nr; int gruppe; const wchar_t* kurz; int rot = -1; const wchar_t* statt = L""; };
inline constexpr Kurz kurze[] = { { L"008", 1, L"Zombies, mit Hazmat" }, { L"035", 1, L"Wer die Maske trägt, Hazmat an" }, { L"049", 0, L"Handschellen, nur mit Hazmat", 2, L"Hazmat an, dann fesseln" }, { L"066", 0, L"Leine, ab in die Glaszelle" }, { L"096", 0, L"Nicht angucken, Sack und Leine", 0 }, { L"106", 0, L"Femur Breaker" }, { L"131", 2, L"Zurückscheuchen" }, { L"173", 0, L"Alle gucken, Käfig von hinten", 1 }, { L"343", 2, L"Nichts machen" }, { L"457", 0, L"Löschen, dann Leine" }, { L"527", 2, L"Darf nur in der LCZ laufen" }, { L"662", 2, L"Nur sein Besitzer schickt ihn weg" }, { L"682", 0, L"Gas, 1 Morphium, Leine", 1, L"Genau 1 Morphium geben" }, { L"939", 1, L"Alle, dann die Eier" }, { L"966", 1, L"Erst Nachtsicht: Alt + F" }, { L"999", 2, L"Mit Süßigkeiten anlocken" }, { L"1048", 1, L"Nur mutiert, nah ran", 3 }, { L"3199", 1, L"Wunderwaffe, Eier weglasern" }, { L"4287", 0, L"Taser, dann Leine" } };
inline const Kurz& kurz(const std::wstring& nr) { for (auto& k : kurze) if (nr == k.nr) return k; static const Kurz leer{ L"", 0, L"" }; return leer; }
inline constexpr const wchar_t* abteilungen[5] = { L"MTF", L"CT", L"Wissenschaftler", L"Mediziner", L"Sicherheitsdienst" };
inline constexpr const wchar_t* raenge[18][5] = {
    { L"Colonel", L"Director of Containment", L"Head of Research", L"Ärzteratsmitglied", L"" },
    { L"Lieutenant Colonel", L"Head of Containment", L"Lead of Department", L"Generaloberstabsarzt", L"Security Chief" },
    { L"Major", L"Overseer of Containment", L"Overseer of Research", L"Generaloberarzt", L"Vice-Security Chief" },
    { L"Captain", L"Supervisor of Containment", L"Sr. Researcher", L"Generalstabsarzt", L"Security-Overwatch" },
    { L"First Lieutenant", L"Protector of Containment", L"", L"", L"Watch-Commander" },
    { L"Second Lieutenant", L"Inspector of Containment", L"Advanced Researcher", L"Generalarzt", L"Watch-Captain" },
    { L"Command Sergeant Major", L"Hazard Overseer", L"Research Instructor", L"Oberster Leitender Arzt", L"Watch-Lieutenant" },
    { L"Sergeant Major", L"Hazard Leader", L"Experienced Researcher", L"Leitender Arzt", L"Security Staff Sergeant" },
    { L"First Sergeant", L"Hazard Expert", L"Qualified Researcher", L"", L"Security Sergeant" },
    { L"Sergeant First Class", L"Hazard Controller", L"", L"Oberstabsarzt", L"Security Deputy" },
    { L"Staff Sergeant", L"Hazard Guard", L"Developed Researcher", L"Oberarzt", L"Security Principal Officer" },
    { L"Sergeant", L"Hazard Unit", L"Intermediate Researcher", L"Stabsarzt", L"Senior Security Officer" },
    { L"Corporal", L"Containment Engineer", L"Researcher", L"", L"Security Officer" },
    { L"Lance Corporal", L"Containment Specialist", L"Prospective Researcher", L"Arzt", L"Senior Security Guard" },
    { L"Specialist", L"Containment Unit", L"Jr. Researcher", L"Assistenzarzt", L"Security Guard" },
    { L"Private First Class", L"Containment Assistant", L"Novice Researcher", L"Auszubildender Arzt", L"Assistant Security Guard" },
    { L"Private", L"Containment Intern", L"Assistant Researcher", L"Oberfähnrich", L"Security Intern" },
    { L"Rekrut", L"Containment Recruit", L"Research Student", L"Fähnrich", L"Security Recruit" },
};
// Gruppen ausserhalb der fuenf Abteilungen, oberster Rang zuerst. Aus den Server-Dateien (scp_ranksystem), kuerzel steht im Spiel vor dem Namen.
struct Rang { const wchar_t *name, *kuerzel; };
struct RangGruppe { const wchar_t* name; std::vector<Rang> v; };
inline const std::vector<RangGruppe>& gruppenRaenge() { static const std::vector<RangGruppe> v = {
    { L"Chaos Insurgency (CI)", { { L"Commando", L"CMO" }, { L"Second Commando", L"SCMO" }, { L"Renegade Overseer", L"RO" }, { L"Renegade Leader", L"RL" }, { L"Renegade Marshal", L"RM" }, { L"First Renegade", L"1R" }, { L"Second Renegade", L"2R" }, { L"Advanced Renegade", L"AR" }, { L"Experienced Renegade", L"ER" }, { L"Renegade", L"R" }, { L"First Insurgent", L"1I" }, { L"Second Insurgent", L"2I" }, { L"Insurgent Veteran", L"IV" }, { L"Senior Insurgent", L"SI" }, { L"Insurgent", L"I" }, { L"Enlisted", L"E" } } },
    { L"Serpent's Hand (SH)", { { L"Commander", L"CMD" }, { L"Vize-Commander", L"VCMD" }, { L"First-Overwatch", L"F-OV" }, { L"Second-Overwatch", L"S-OV" }, { L"Overwatch", L"OV" }, { L"Major-Lieutenant", L"M-L" }, { L"Senior-Lieutenant", L"S-L" }, { L"Lieutenant-A", L"L-A" }, { L"Lieutenant-B", L"L-B" }, { L"Lieutenant-C", L"L-C" }, { L"Major-Operator", L"M-OP" }, { L"Senior-Operator", L"S-OP" }, { L"Operator-A", L"OP-A" }, { L"Operator-B", L"OP-B" }, { L"Operator-C", L"OP-C" }, { L"Rekrut", L"R" } } },
    { L"Zifferagenten", { { L"Director of Intelligence", L"DI" }, { L"Deputy Director of Intelligence", L"DDI" }, { L"Head of Operations", L"HoO" }, { L"Commander of Operations", L"CoO" }, { L"Chief Intelligence Officer", L"CIO" }, { L"Intelligence Officer", L"IO" }, { L"Intelligence Expert", L"IE" }, { L"Intelligence Agent", L"IA" }, { L"Supervisory Agent", L"SVA" }, { L"Special Agent", L"SPA" }, { L"Agent", L"A" }, { L"Trainee", L"T" } } },
    { L"Alpha-1", { { L"Field Marshal", L"FMS" }, { L"Marshal", L"MS" }, { L"Senior Commanding Operative", L"SCO" }, { L"Commanding Defense Operative", L"CDO" }, { L"Beta Operative", L"BO" }, { L"Alpha Operative", L"AO" }, { L"Green Cap", L"" } } },
    { L"Omega-1", { { L"Commander", L"COM" }, { L"Operation Officer", L"OO" }, { L"Lead Operator", L"LO" }, { L"Executive Operator", L"EO" }, { L"Deputy Operator", L"DO" }, { L"Recruit", L"" } } },
    { L"Ethikkommission", { { L"Chairman", L"" }, { L"Vice Chairman", L"" }, { L"Senior Kommissar", L"" }, { L"Kommissar", L"" }, { L"Novize Kommissar", L"" } } },
    { L"Techniker", { { L"Ingenieur", L"ING" }, { L"Meister", L"MST" }, { L"Elektrofachkraft", L"EFK" } } },
    { L"Service Personal", { { L"Hausmeister", L"HA" }, { L"Putzkraft", L"PK" } } },
}; return v; }
// So heissen Raenge auf dem Bild der Rangordnung. Die Suche findet beides.
inline std::wstring auch(const std::wstring& r) { for (auto [a, b] : { std::pair{ L"Jr. Researcher", L"Junior Researcher" }, { L"Sr. Researcher", L"Senior Researcher" }, { L"Security Chief", L"Sicherheitsleitung" }, { L"Vice-Security Chief", L"Vize-Sicherheitsleitung" } }) if (r == a) return b; return L""; }
struct Einheit { const wchar_t *name, *wann, *code; };
inline constexpr Einheit einheiten[] = { { L"MTF Epsilon-11", L"Bei SCP-Ausbrüchen", L"Red" }, { L"MTF Lambda-9", L"Bei Raids und bei D-Klassen in der Foundation", L"Red" }, { L"MTF Chi-7", L"Bei Krankheitsausbrüchen", L"Yellow und Red" }, { L"Riot Trooper", L"Bei Revolten im D-Trakt", L"Yellow" } };
inline const std::vector<To>& tos() { static const std::vector<To> v = {
    { L"MTF", L"PFC-TO (Private zu Private First Class)", L"Private", L"SGT+", L"10 Minuten. Nach zweimal nicht bestanden geht es mündlich, mit LRS sofort", L"https://sites.google.com/view/mgmtf/tryouts/pfc-to", L"https://docs.google.com/forms/d/e/1FAIpQLSfTEg3DHgjGaxhT4yFDjnYMoXK65mvM9jt7gGp3JnBlUIzI9A/viewform" },
    { L"MTF", L"SGT-TO", L"", L"", L"10 Tage, Theorie und Praxis", L"https://sites.google.com/view/mgmtf/tryouts/sgt-to", L"" },
    { L"MTF", L"2LT-TO", L"", L"", L"Theorie und Praxis", L"https://sites.google.com/view/mgmtf/tryouts/2lt-to", L"" },
    { L"MTF", L"Nu-7 und Delta-5", L"", L"", L"Je 5 Tage", L"https://sites.google.com/view/mgmtf/tryouts/spezialeinheiten", L"" },
    { L"MTF", L"Lambda-9", L"", L"", L"Notfalleinheit", L"https://sites.google.com/view/mgmtf/tryouts/notfalleinheiten", L"" },
    { L"CT", L"CA-TO", L"", L"Hazard Unit+", L"25 von 30 Punkten, schriftlich", L"https://sites.google.com/view/mg-containment/tryouts/ca-tryout", L"" },
    { L"CT", L"HU-TO", L"", L"", L"Psychologischer Eignungstest ist Pflicht", L"https://sites.google.com/view/mg-containment/tryouts/hu-tryout", L"" },
    { L"CT", L"IOC-TO (Offizier)", L"", L"", L"Theorie und Praxis", L"https://sites.google.com/view/mg-containment/tryouts/offiziers-tryout-ioc-to", L"" },
    { L"CT", L"Pionier", L"Hazard Unit", L"Pionier-Leitung", L"Schriftlich und praktisch", L"https://sites.google.com/view/mg-containment/tryouts/pionier-tryout", L"" },
    { L"CT", L"Ingenieur", L"Hazard Controller", L"Einheitsleitung oder Ausbilder", L"Schriftlich und praktisch", L"", L"" },
    { L"CT", L"Epsilon-11", L"", L"", L"Notfalleinheit", L"https://sites.google.com/view/mg-containment/tryouts/e-11-tryout", L"" },
    { L"SHD", L"ASG-TO", L"Security Intern", L"SSO+", L"Theorie und Videoanalyse", L"https://sites.google.com/view/sicherheitsdienst2/tryouts/asg-tryout", L"" },
    { L"SHD", L"SSO-TO", L"Security Officer, 5 Tage", L"SGT+", L"7 Tage, vorher medizinisches Gutachten", L"https://sites.google.com/view/sicherheitsdienst2/tryouts/sso-tryout", L"" },
    { L"SHD", L"Riot Trooper", L"Security Deputy", L"Watch Lieutenant+", L"Theorie und Videoanalyse", L"https://sites.google.com/view/sicherheitsdienst2/tryouts/riot-tryout", L"" },
    { L"SHD", L"Sicherheitskommando", L"SSO", L"Leitung des Kommandos", L"Theorie und Praxis", L"https://sites.google.com/view/sicherheitsdienst2/tryouts/kommando-tryout", L"" },
    { L"SHD", L"W-L-TO", L"Staff Sergeant, 20 Tage, Berechtigung", L"Watch Commander+", L"Theorie in einem Stück", L"https://sites.google.com/view/sicherheitsdienst2/tryouts/w-l-tryout", L"" },
    { L"Mediziner", L"Arzt-TO und Stabsarzt-TO", L"", L"", L"Themen stehen hier noch nicht, frag die Leitung", L"", L"" },
    { L"Mediziner", L"Psychiater-TO, FS-TO und Chi-7 TO", L"", L"", L"Themen stehen hier noch nicht, frag die Leitung", L"", L"" },
    { L"Wissenschaftler", L"RS-TO und ER-TO", L"", L"", L"Themen stehen hier noch nicht, frag die Leitung", L"", L"" },
}; return v; }
}
