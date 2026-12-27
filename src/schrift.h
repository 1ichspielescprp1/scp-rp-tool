// Vorbereitung fuer die Texterkennung: helle Schrift herausloesen, vergroessern, schwarz auf weiss. Laeuft dreimal pro Sekunde, darum mit SSE2.
// Die Rechnung ist Punkt fuer Punkt dieselbe wie frueher in Leser::zeilen, test.cpp vergleicht beide.
#pragma once
#include <algorithm>
#include <cstdint>
#include <cstring>
#include <emmintrin.h>
#include <unknwn.h>
#include <vector>

namespace schrift {
struct __declspec(uuid("5B0D3235-4DBA-4D44-865E-8F1D0E4FD04D")) __declspec(novtable) Zugriff : ::IUnknown { virtual HRESULT __stdcall GetBuffer(uint8_t** bytes, uint32_t* zahl) = 0; };

// Je Punkt der kleinste der drei Farbwerte, hell zaehlt alle ueber 200.
inline void grau(const uint8_t* px, size_t n, std::vector<uint8_t>& g, size_t& hell) {
    g.resize(n); size_t i = 0; hell = 0; const __m128i ff = _mm_set1_epi32(255), grenze = _mm_set1_epi8((char)201); 
    for (; i + 16 <= n; i += 16) {
        __m128i t[4]; for (int k = 0; k < 4; k++) { const __m128i p = _mm_loadu_si128((const __m128i*)(px + (i + k * 4) * 4)); t[k] = _mm_and_si128(_mm_min_epu8(_mm_min_epu8(p, _mm_srli_epi32(p, 8)), _mm_srli_epi32(p, 16)), ff); }
        const __m128i r = _mm_packus_epi16(_mm_packs_epi32(t[0], t[1]), _mm_packs_epi32(t[2], t[3])); _mm_storeu_si128((__m128i*)&g[i], r);
        unsigned m = (unsigned)_mm_movemask_epi8(_mm_cmpeq_epi8(_mm_max_epu8(r, grenze), r)); for (; m; m &= m - 1) hell++;
    }
    for (; i < n; i++) { const uint8_t* q = px + i * 4; uint8_t m = q[1] < q[0] ? q[1] : q[0]; if (q[2] < m) m = q[2]; g[i] = m; hell += m > 200; }
}
// f-mal so gross, weich gezogen, ab bis bis auf Schwarz bis Weiss gestreckt und umgedreht. Rundherum ein weisser Rand.
inline void gross(const std::vector<uint8_t>& g, int bw, int bh, int f, float ab, float bis, int rand, std::vector<uint8_t>& o) {
    const int gw = bw * f, gh = bh * f, w = gw + rand * 2, h = gh + rand * 2; o.assign((size_t)w * h, 255);
    static thread_local std::vector<int> x0, x1; static thread_local std::vector<float> fx, zeile[2]; x0.resize(gw); x1.resize(gw); fx.resize(gw); for (auto& z : zeile) z.resize((size_t)gw + 4); int da[2]{ -1, -1 };
    for (int x = 0; x < gw; x++) { const float sx = std::clamp((x + .5f) / f - .5f, 0.f, bw - 1.f); x0[x] = (int)sx; x1[x] = std::min(x0[x] + 1, bw - 1); fx[x] = sx - x0[x]; }
    auto reihe = [&](int y, int behalte) -> int { for (int k = 0; k < 2; k++) if (da[k] == y) return k; const int k = da[0] == behalte ? 1 : 0; const uint8_t* q = &g[(size_t)y * bw]; float* z = zeile[k].data(); for (int x = 0; x < gw; x++) z[x] = q[x0[x]] * (1 - fx[x]) + q[x1[x]] * fx[x]; da[k] = y; return k; };
    const __m128 m1 = _mm_set1_ps(ab), m2 = _mm_set1_ps(255.f), m3 = _mm_set1_ps(bis - ab), null = _mm_setzero_ps();
    for (int y = 0; y < gh; y++) {
        const float sy = std::clamp((y + .5f) / f - .5f, 0.f, bh - 1.f); const int y0 = (int)sy, y1 = std::min(y0 + 1, bh - 1); const float fy = sy - y0; const int k0 = reihe(y0, y1), k1 = reihe(y1, y0); const float *a = zeile[k0].data(), *b = zeile[k1].data();
        uint8_t* z = &o[(size_t)(y + rand) * w + rand]; const __m128 n0 = _mm_set1_ps(1 - fy), n1 = _mm_set1_ps(fy); int x = 0;
        auto vier = [&](int p) { const __m128 v = _mm_add_ps(_mm_mul_ps(_mm_loadu_ps(a + p), n0), _mm_mul_ps(_mm_loadu_ps(b + p), n1)); return _mm_cvttps_epi32(_mm_sub_ps(m2, _mm_min_ps(_mm_max_ps(_mm_div_ps(_mm_mul_ps(_mm_sub_ps(v, m1), m2), m3), null), m2))); };
        for (; x + 16 <= gw; x += 16) _mm_storeu_si128((__m128i*)(z + x), _mm_packus_epi16(_mm_packs_epi32(vier(x), vier(x + 4)), _mm_packs_epi32(vier(x + 8), vier(x + 12))));
        for (; x < gw; x++) { const float v = a[x] * (1 - fy) + b[x] * fy; z[x] = (uint8_t)(255 - std::clamp((v - ab) * 255.f / (bis - ab), 0.f, 255.f)); }
    }
}
inline void bunt(const uint8_t* q, int n, uint8_t* z) { // ein Wert -> Blau, Gruen, Rot, 255
    int i = 0; const __m128i voll = _mm_set1_epi8((char)255); for (; i + 16 <= n; i += 16) { const __m128i v = _mm_loadu_si128((const __m128i*)(q + i)), a = _mm_unpacklo_epi8(v, v), b = _mm_unpackhi_epi8(v, v), c = _mm_unpacklo_epi8(v, voll), d = _mm_unpackhi_epi8(v, voll); _mm_storeu_si128((__m128i*)(z + i * 4), _mm_unpacklo_epi16(a, c)); _mm_storeu_si128((__m128i*)(z + i * 4 + 16), _mm_unpackhi_epi16(a, c)); _mm_storeu_si128((__m128i*)(z + i * 4 + 32), _mm_unpacklo_epi16(b, d)); _mm_storeu_si128((__m128i*)(z + i * 4 + 48), _mm_unpackhi_epi16(b, d)); }
    for (; i < n; i++) { z[i * 4] = z[i * 4 + 1] = z[i * 4 + 2] = q[i]; z[i * 4 + 3] = 255; }
}
inline uint64_t kennzahl(const std::vector<uint8_t>& v) { uint64_t h = 1469598103934665603ull ^ v.size(); size_t i = 0; for (; i + 8 <= v.size(); i += 8) { uint64_t q; memcpy(&q, &v[i], 8); h = (h ^ q) * 1099511628211ull; h ^= h >> 29; } for (; i < v.size(); i++) h = (h ^ v[i]) * 1099511628211ull; return h; }
}
