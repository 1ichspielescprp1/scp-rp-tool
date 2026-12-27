// Breach-Timer: wie lange man schon ein SCP ist. Waehrend Code Red steht die Zeit. Alles nur vom Bildschirm abgelesen.
#pragma once
#include "weg.h"

enum class Code { Unbekannt, Gruen, Gelb, Rot };
// Unten in der Mitte steht immer "Status: Code Green / Yellow / Red".
inline Code deuteCode(const std::vector<std::wstring>& zeilen) {
    std::wstring t; for (auto& z : zeilen) t += norm(z) + L" ";
    if (enthaelt(t, L"code yellow", 2)) return Code::Gelb; if (enthaelt(t, L"code green", 2)) return Code::Gruen; if (enthaelt(t, L"code red", 1)) return Code::Rot; return Code::Unbekannt;
}
// Die Nachricht im Chat: "[Breach] Du hast eine Breacherlaubnis erhalten – führe innerhalb der nächsten 5 Minuten den Befehl /breach aus, um deinen Breach zu starten. Danach verfällt die Freigabe."
// Sie bricht um, darum zaehlt der ganze Text. Zwei Stellen muessen passen, damit ein Satz von einem Spieler nicht reicht.
inline bool deuteErlaubnis(const std::vector<std::wstring>& zeilen) {
    std::wstring t; for (auto& z : zeilen) t += norm(z) + L" ";
    return (enthaelt(t, L"breacherlaubnis erhalten", 4) || enthaelt(t, L"du hast eine breacherlaubnis", 4)) && (enthaelt(t, L"verfällt die freigabe", 4) || enthaelt(t, L"innerhalb der nächsten", 4));
}
// "SCP-049" -> "049", leer = kein SCP. Verwechselte Zeichen (O statt 0) werden gerade gezogen.
inline std::wstring scpNummer(const std::wstring& beruf) {
    std::wstring t; for (wchar_t c : beruf) if (c == L'%') t += L"96"; /* so liest Windows die 96 in SCP-096 */ else if (iswalnum(c) || c == L'|') t += (wchar_t)towupper(c); if (t.size() < 6 || t.size() > 8 || (t.compare(0, 3, L"SCP") && t.compare(0, 3, L"5CP"))) return L"";
    std::wstring n = t.substr(3); for (auto& c : n) { c = c == L'O' || c == L'Q' || c == L'D' ? L'0' : c == L'I' || c == L'L' || c == L'|' ? L'1' : c == L'S' ? L'5' : c == L'B' ? L'8' : c == L'Z' ? L'2' : c; if (c < L'0' || c > L'9') return L""; } return n;
}
// Laut Jobliste des Servers: 1 = kann breachen, 0 = sicher, bleibt drin, -1 = steht nicht in der Liste
inline int scpBreacht(const std::wstring& n) {
    for (auto* s : { L"096", L"173", L"1048", L"049", L"682", L"106", L"3199", L"035", L"966", L"939", L"457" }) if (n == s) return 1;
    for (auto* s : { L"999", L"131", L"4287", L"527", L"066", L"662", L"343" }) if (n == s) return 0; return -1;
}
// SCP-1048 muss auf dem Server 2,5-mal so lange warten wie die anderen.
inline double breachFaktor(const std::wstring& n) { return n == L"1048" ? 2.5 : 1.; }
inline bool gleicherBeruf(const std::wstring& a, const std::wstring& b) { const auto n = scpNummer(a); if (n != scpNummer(b)) return false; if (!n.empty()) return true; auto zi = [](const std::wstring& s) { std::wstring r; for (auto c : s) if (iswdigit(c)) r += c; return r; }; return zi(a) == zi(b) && istDKlasse(a) == istDKlasse(b) && gleicherName(a, b); } // Epsilon-6 ist nicht Epsilon-11

struct BreachUhr {
    std::wstring nr; Zeit seit = 0, stand = 0, aktiv = 0; // aktiv = gezaehlte Zeit ohne Code Red, stand = bis wann gerechnet ist
    Code code = Code::Unbekannt; Zeit rotSeit = 0, freiBis = 0, freiVon = 0; // Freigabe aus dem Chat
    bool genau = false; // genau = der Anfang wurde miterlebt
    static constexpr Zeit fenster = 5 * 60000;
    bool an() const { return !nr.empty(); }
    bool rot() const { return code == Code::Rot; }
    bool frei(Zeit t) const { return an() && freiBis > t; }
    void takt(Zeit t) { if (!an()) return; if (t > stand && !rot()) aktiv += t - stand; stand = std::max(stand, t); }
    // true = etwas hat sich geaendert. leer = Spiel zu
    bool beruf(const std::wstring& b, Zeit t, bool vorherBekannt) {
        const auto n = scpNummer(b); if (n == nr) { if (an()) takt(t); return false; }
        if (an() && !n.empty() && scpBreacht(n) < 0 && abstand(n, nr) <= 1) return false; // verlesen, nicht gewechselt
        nr = n; seit = stand = t; aktiv = 0; freiBis = 0; genau = vorherBekannt; if (!an()) { code = Code::Unbekannt; rotSeit = 0; } return true;
    }
    bool setze(Code c, Zeit t) { if (c == code || c == Code::Unbekannt) return false; takt(t); code = c; rotSeit = c == Code::Rot ? t : 0; return true; }
    // Oeffnet man den Chat, steht die alte Nachricht noch da. Darum zaehlt sie nicht gleich wieder.
    bool freigabe(Zeit t, Zeit ziel) {
        if (!an() || (freiVon && t - freiVon < 14 * 60000LL) || (genau && t - seit < 8 * 60000LL)) return false; takt(t); freiVon = t; freiBis = t + fenster; aktiv = std::max(aktiv, ziel); return true;
    }
    void stelle(Zeit dazu, Zeit t) { takt(t); const Zeit d = std::max(dazu, -aktiv); aktiv += d; seit = std::min(t, seit - d); }
    void neu(Zeit t) { seit = stand = t; aktiv = 0; freiBis = 0; if (rot()) rotSeit = t; }
    void versetze(Zeit d) { for (auto* z : { &seit, &stand, &rotSeit, &freiBis, &freiVon }) if (*z) *z += d; } // die Uhr vom PC wurde verstellt
    void vergissCode(Zeit t) { takt(t); code = Code::Unbekannt; rotSeit = 0; }
    std::string text() const { char b[200]; sprintf_s(b, "%s;%lld;%lld;%lld;%d;%lld;%lld;%lld;%d", utf8(nr).c_str(), seit, stand, aktiv, (int)code, rotSeit, freiBis, freiVon, genau); return b; }
    // Nach einem Neustart vom SCP-RP-Tool geht es weiter, wenn es kurz her ist. Ob der Job noch stimmt, zeigt gleich der Bildschirm.
    bool lies(const std::string& s, Zeit t) {
        char n[16]{}; BreachUhr u; int c = 0, g = 0; if (sscanf_s(s.c_str(), "%15[0-9];%lld;%lld;%lld;%d;%lld;%lld;%lld;%d", n, (unsigned)sizeof n, &u.seit, &u.stand, &u.aktiv, &c, &u.rotSeit, &u.freiBis, &u.freiVon, &g) != 9) return false;
        if (t < u.stand || t - u.stand > 15 * 60000LL || u.seit > u.stand || u.aktiv < 0 || u.aktiv > t - u.seit + 1000 || c < 0 || c > 3 || u.freiBis > t + fenster || u.freiVon > t) return false; u.nr = weit(n); u.code = (Code)c; u.genau = g; *this = u; return true;
    }
};
