// Dunkles heller: dreht die Helligkeitskurve vom Bildschirm hoch, wie der Regler am Monitor. Das Spiel selbst merkt davon nichts. Nur solange GMod vorne ist, danach ist alles wie vorher.
#pragma once
#include <windows.h>
#include <array>
#include <cmath>
#include <filesystem>
#include <fstream>
#include <algorithm>

class Heller {
public:
    using Kurve = std::array<WORD, 768>;
    std::filesystem::path merk; // die normale Kurve, solange es heller ist. Stuerzt das Tool ab, stellt der naechste Start sie zurueck
    bool geht = true;
    // wie = 10 bis 100. Schwarz bleibt schwarz und Weiss bleibt weiss, am meisten gewinnt Dunkles.
    static Kurve heller(const Kurve& k, int wie) {
        Kurve r; const double g = 1 / (1 + std::clamp(wie, 0, 100) * .008); for (int f = 0; f < 3; f++) for (int i = 0; i < 256; i++) { const double t = std::pow(i / 255., g) * 255; const int u = std::min(254, (int)t); const double a = k[f * 256 + u], b = k[f * 256 + u + 1]; r[f * 256 + i] = (WORD)std::clamp(a + (b - a) * (t - u), 0., 65535.); } return r;
    }
    void takt(bool an, int wie, HMONITOR m) {
        if (!an) { aus(); return; } if (an_ && m == m_ && wie == wie_) return; if (an_ && m != m_) aus(); if (!an_) { const auto n = name(m); if (n.empty() || !hol(n, alt_)) { geht = false; return; } name_ = n; m_ = m; if (!merk.empty()) { std::ofstream f(merk, std::ios::binary | std::ios::trunc); const DWORD l = (DWORD)n.size(); f.write((const char*)&l, 4); f.write((const char*)n.data(), l * 2); f.write((const char*)alt_.data(), sizeof alt_); } }
        geht = setz(name_, heller(alt_, wie)); an_ = true; wie_ = wie; if (!geht) aus();
    }
    void aus() { if (!an_) return; setz(name_, alt_); an_ = false; std::error_code e; if (!merk.empty()) std::filesystem::remove(merk, e); }
    void nachAbsturz() { { std::ifstream f(merk, std::ios::binary); DWORD l = 0; std::wstring n; Kurve k; if (!f.read((char*)&l, 4) || l > 64) return; n.resize(l); if (f.read((char*)n.data(), l * 2) && f.read((char*)k.data(), sizeof k)) setz(n, k); } std::error_code e; std::filesystem::remove(merk, e); }
private:
    bool an_ = false; int wie_ = 0; HMONITOR m_ = nullptr; std::wstring name_; Kurve alt_{};
    static std::wstring name(HMONITOR m) { MONITORINFOEXW i{}; i.cbSize = sizeof i; return GetMonitorInfoW(m, &i) ? i.szDevice : L""; }
    static bool hol(const std::wstring& n, Kurve& k) { HDC d = CreateDCW(n.c_str(), nullptr, nullptr, nullptr); if (!d) return false; const bool g = GetDeviceGammaRamp(d, k.data()); DeleteDC(d); return g; }
    static bool setz(const std::wstring& n, const Kurve& k) { HDC d = CreateDCW(n.c_str(), nullptr, nullptr, nullptr); if (!d) return false; const bool g = SetDeviceGammaRamp(d, (void*)k.data()); DeleteDC(d); return g; }
};
