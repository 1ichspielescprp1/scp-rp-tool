// Fundfotos aus dunklen Gaengen beim Zeigen heller machen. Nur die Anzeige: die gespeicherte Datei bleibt, wie sie ist, und das Erkennen liest weiter das Original.
#pragma once
#include "lesen.h"
#include <algorithm>
#include <array>
#include <cmath>

namespace fotohell {
using Kurve = std::array<uint8_t, 256>;
constexpr double ziel = 70, hoechstens = 8; // so hell soll die hellere Haelfte vom Bild werden, staerker als 8-mal gibt nur noch Rauschen
// Schwarz bleibt schwarz und Weiss bleibt weiss, dazwischen gewinnt Dunkles am meisten. Ein Bild, das schon hell genug ist, bleibt genau gleich.
inline Kurve kurve(const Bild& b) {
    Kurve k; for (int i = 0; i < 256; i++) k[i] = (uint8_t)i; std::array<int, 256> h{}; int n = 0;
    for (int y = 0; y < b.h; y += 4) for (int x = 0; x < b.w; x += 4) { const uint8_t* q = &b.px[((size_t)y * b.w + x) * 4]; h[(q[0] * 29 + q[1] * 150 + q[2] * 77) >> 8]++; n++; }
    if (!n) return k; int m = 0; for (int s = 0; m < 255 && (s += h[m]) < n * .7; m++) {}
    const double u = std::max(1, m) / 255., z = ziel / 255, g = std::min(hoechstens, z * (1 - u) / (u * (1 - z))); if (g < 1.15) return k;
    for (int i = 0; i < 256; i++) { const double t = i / 255.; k[i] = (uint8_t)std::lround(255 * g * t / (1 + (g - 1) * t)); } return k;
}
inline void nimm(Bild& b, const Kurve& k) { if (k[128] == 128) return; for (size_t i = 0; i + 3 < b.px.size(); i += 4) for (int c = 0; c < 3; c++) b.px[i + c] = k[b.px[i + c]]; }
inline std::optional<Bild> heller(std::optional<Bild> b) { if (b) nimm(*b, kurve(*b)); return b; }
}
