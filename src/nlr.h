// New Life Rule: wann die Sperre endet. Beide Teile rechnen nur, ohne Bildschirm und Fenster, damit der Test sie pruefen kann.
#pragma once
#include "weg.h"

// Im Mitleser: macht aus einzelnen Ablesungen des Kastens etwas Verlaessliches.
struct NlrBlick {
    Zeit vor = 0, fest = 0, naechste = 0, letzter = 0, fehlt = 0; int gleich = 0, aus = 0; // fest = bestaetigtes Ende, fehlt = so lange steht sicher kein Kasten da
    bool faellig(Zeit t) { if (t < letzter - 1000) *this = {}; return t >= naechste; } // Uhr zurueckgestellt: neu anfangen
    // z = was im Kasten steht, kasten = Kasten ist da, anzeige = der Rest der Anzeige war gerade zu lesen. Rueckgabe: Ende der Sperre, 0 = abgelaufen, leer = nichts Neues
    std::optional<Zeit> sieh(Zeit t, std::optional<int> z, bool kasten, bool anzeige, Leben l) {
        const Zeit seither = letzter ? std::clamp<Zeit>(t - letzter, 0, 5000) : 0; letzter = t; naechste = t + (l == Leben::Tot ? 1500 : 4000);
        if (kasten || l != Leben::Wach) fehlt = 0; else if (anzeige) fehlt += seither;
        if (l == Leben::Tot) fest = 0; // nach dem Tod faengt die Zeit neu an, ein Sprung ist dann richtig
        if (!z) { vor = 0; gleich = aus = 0; return {}; }
        if (!*z) { vor = 0; gleich = 0; if (++aus < (fest && fest - t < 4000 ? 1 : 2)) { naechste = t + 700; return {}; } fest = 0; return 0; }
        const Zeit bis = t + *z * 1000LL; aus = 0; gleich = vor && std::abs(bis - vor) < 2600 ? gleich + 1 : 1; vor = bis;
        // Springt die Zeit, ohne dass man gestorben ist, muss sie oefter stimmen. Genau volle Minuten daneben heisst fast immer: eine Ziffer verlesen (14:45 statt 04:45).
        const Zeit d = bis - fest; const bool sprung = fest > t && std::abs(d) > 5000, ziffer = sprung && std::abs(d - (d + (d < 0 ? -30000 : 30000)) / 60000 * 60000) < 2600;
        if (gleich < (ziffer ? 12 : sprung ? 3 : 2)) { naechste = t + (sprung ? 2000 : 700); return {}; } fest = bis; return bis;
    }
};

// Im Programm: der Timer, der angezeigt wird.
struct NlrUhr {
    Zeit bis = 0, ganz = 0, seit = 0, vorbei = 0; bool sicher = false; // sicher = vom Bildschirm abgelesen, sonst ab dem Tod gerechnet. ganz = Laenge der Sperre, vorbei = dieses Ende ist erledigt
    Zeit versatz = 0; // Abstand der Uhr zur Laufzeit von Windows, damit eine verstellte Uhr nichts ausmacht
    bool laeuft(Zeit t) const { return bis > t; }
    float teil(Zeit t) const { return ganz > 0 ? std::clamp(1 - float(bis - t) / ganz, 0.f, 1.f) : 0.f; }
    // Alle melden: true = etwas hat sich geaendert
    bool tot(Zeit t, int minuten) {
        if (sicher && bis > t && t - seit < 20000) return false; // die neue Zeit war schon vor der Todesmeldung zu lesen
        ganz = minuten * 60000LL; bis = t + ganz; seit = t; vorbei = 0; sicher = false; return true;
    }
    bool gelesen(Zeit b, Zeit t, int minuten) {
        if (!b) { if (bis <= t) return false; bis = t; return true; } // den Rest macht takt()
        if (b <= t || (vorbei && std::abs(b - vorbei) < 5000) || (sicher && std::abs(b - bis) < 1500)) return false;
        if (!sicher || bis <= t || std::abs(b - bis) > 5000) { ganz = std::max(b - t, minuten * 60000LL); seit = t; } bis = b; sicher = true; return true;
    }
    // So lange steht schon kein Kasten mehr da, obwohl man lebt und die Anzeige zu sehen ist: die Sperre gibt es nicht (mehr).
    bool ohneKasten(Zeit lang, Zeit t) { if (bis <= t || lang < (sicher ? 40000 : 15000)) return false; bis = 0; return true; }
    void frei() { vorbei = bis; bis = 0; } // von Hand beendet
    // true = gerade eben zu Ende gegangen, genau einmal. lauf = Laufzeit von Windows
    bool takt(Zeit t, Zeit lauf) {
        const Zeit v = t - lauf; if (versatz && std::abs(v - versatz) > 3000) { if (bis) bis += v - versatz; if (vorbei) vorbei += v - versatz; seit += v - versatz; } versatz = v;
        if (!bis || bis > t) return false; const bool eben = t - bis < 3000; vorbei = bis; bis = 0; return eben;
    }
    std::string text() const { char b[120]; sprintf_s(b, "%lld;%lld;%d;%lld", bis, ganz, (int)sicher, vorbei); return b; }
    bool lies(const std::string& s, Zeit t) { NlrUhr u; int g = 0; if (sscanf_s(s.c_str(), "%lld;%lld;%d;%lld", &u.bis, &u.ganz, &g, &u.vorbei) != 4 || u.bis - t > 61 * 60000LL) return false; if (u.bis <= t) u.bis = 0; u.sicher = g; bis = u.bis; ganz = u.ganz; sicher = u.sicher; vorbei = u.vorbei; seit = 0; return bis > 0; }
};
