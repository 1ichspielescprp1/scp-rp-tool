// Der weiche Hintergrund hinter den Tafeln: Kartenbild auf ein Vierzehntel verkleinert und zweimal weichgezeichnet.
// Laeuft bei jedem Bild der Karte. Rechnet zeilenweise, damit der Uebersetzer mehrere Werte auf einmal nimmt; das Ergebnis ist Punkt fuer Punkt wie frueher (test.cpp).
#pragma once
#include <algorithm>
#include <cstdint>
#include <vector>

inline std::vector<uint32_t> glasBild(const uint32_t* px, int w, int h, int b, int hh) {
    constexpr int T = 14; const size_t z = (size_t)b * 3; static thread_local std::vector<float> v, u; v.resize(z * hh); u.resize(z * hh);
    std::vector<int> xs((size_t)b * 4); for (int x = 0; x < b; x++) for (int i = 0; i < 4; i++) xs[(size_t)x * 4 + i] = std::min(w - 1, x * w / b + 1 + i * 4);
    for (int y = 0; y < hh; y++) { const uint32_t* r[4]; for (int j = 0; j < 4; j++) r[j] = px + (size_t)std::min(h - 1, y * h / hh + 1 + j * 4) * w; float* o = &v[y * z];
        for (int x = 0; x < b; x++) { uint32_t rb = 0, g = 0; const int* q = &xs[(size_t)x * 4]; for (auto* l : r) for (int i = 0; i < 4; i++) { const uint32_t c = l[q[i]]; rb += c & 0xFF00FF; g += c >> 8 & 255; } o[x * 3] = (rb & 0xFFFF) / 16.f; o[x * 3 + 1] = g / 16.f; o[x * 3 + 2] = (rb >> 16) / 16.f; } }
    static_assert((T - 1 + 3) / 4 == 4);
    for (int mal = 0; mal < 2; mal++) {
        for (int y = 0; y < hh; y++) { const float* q = &v[y * z]; float* o = &u[y * z]; auto rand = [&](int x) { for (int k = 0; k < 3; k++) { float s = 0; for (int d = -2; d <= 2; d++) s += q[(size_t)std::clamp(x + d, 0, b - 1) * 3 + k]; o[(size_t)x * 3 + k] = s / 5; } };
            for (int x = 0; x < b; x++) if (x < 2 || x >= b - 2) rand(x); for (int i = 6; i < (b - 2) * 3; i++) o[i] = (q[i - 6] + q[i - 3] + q[i] + q[i + 3] + q[i + 6]) / 5; }
        v.swap(u);
        for (int y = 0; y < hh; y++) { const float* r[5]; for (int d = -2; d <= 2; d++) r[d + 2] = &v[(size_t)std::clamp(y + d, 0, hh - 1) * z]; const float *a = r[0], *c = r[1], *e = r[2], *f = r[3], *g = r[4]; float* __restrict o = &u[y * z]; for (size_t i = 0; i < z; i++) o[i] = (a[i] + c[i] + e[i] + f[i] + g[i]) / 5; }
        v.swap(u);
    }
    std::vector<uint32_t> o((size_t)b * hh); for (size_t i = 0; i < o.size(); i++) o[i] = 0xFF000000u | (uint32_t)v[i * 3 + 2] << 16 | (uint32_t)v[i * 3 + 1] << 8 | (uint32_t)v[i * 3]; return o;
}
