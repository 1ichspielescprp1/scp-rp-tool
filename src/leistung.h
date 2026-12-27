// FPS und Ping, von aussen gemessen. GMod selbst wird dabei nicht angefasst: kein Speicher, kein Skript, kein Haken.
// FPS: Windows zaehlt je Programm mit, wie viele Bilder es zeigt (D3DKMTQueryStatistics, geht ohne Adminrechte).
// Ping: die uebliche Server-Anfrage der Steam-Serverliste (A2S_INFO) an den Spielserver, alle 2 Sekunden, gestoppt wird die Zeit bis zur Antwort.
#pragma once
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <winsock2.h>
#include <ws2tcpip.h>
#include <windows.h>
#include <dxgi1_4.h>
#include <d3dkmthk.h>
#include <algorithm>
#include <atomic>
#include <cmath>
#include <condition_variable>
#include <deque>
#include <mutex>
#include <optional>
#include <string>
#include <thread>
#include <vector>
#pragma comment(lib, "ws2_32.lib")
#pragma comment(lib, "gdi32.lib")

struct LeistWerte {
    int fps = -1, ping = -1, tief = -1, verlust = -1; // -1 = noch nichts gemessen
    std::vector<int> kurve;                           // FPS der letzten Minute, zwei Werte je Sekunde
    std::string server, karte;                        // was der Server ueber sich sagt
    bool fpsGeht = true, stumm = false;               // stumm = der Server antwortet nicht
    bool operator==(const LeistWerte&) const = default;
};

namespace leist {
constexpr const char* standardServer = "45.157.232.22:27030"; // ModernGaming SCP-RP
// "1.2.3.4:27015" oder "name.de:27015", sonst nichts. Auch "connect 1.2.3.4:27015" aus der Konsole.
inline std::optional<std::pair<std::string, std::string>> adresse(std::string s) {
    auto weg = [&] { while (!s.empty() && (unsigned char)s.front() <= ' ') s.erase(0, 1); while (!s.empty() && (unsigned char)s.back() <= ' ') s.pop_back(); }; weg();
    if (s.rfind("connect ", 0) == 0) { s.erase(0, 8); weg(); }
    const size_t i = s.rfind(':'); if (i == s.npos || !i || s.size() > 200) return {}; const auto h = s.substr(0, i), p = s.substr(i + 1);
    if (p.empty() || p.size() > 5 || p.find_first_not_of("0123456789") != p.npos || atoi(p.c_str()) < 1 || atoi(p.c_str()) > 65535) return {};
    for (char c : h) if (!((c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z') || (c >= '0' && c <= '9') || c == '.' || c == '-')) return {};
    if (h.find('.') == h.npos && h != "localhost") return {}; return std::pair{ h, p };
}
// Name und Karte aus der Antwort. Kommt von aussen, darum wird jede Laenge geprueft.
inline bool deute(const char* b, int n, std::string& name, std::string& karte) {
    if (n < 7 || memcmp(b, "\xff\xff\xff\xffI", 5)) return false; int i = 6; auto wort = [&](std::string& s) { s.clear(); while (i < n && b[i]) { if (s.size() < 120) s += b[i]; i++; } if (i >= n) return false; i++; return true; };
    return wort(name) && wort(karte);
}

class Bilder { // Bilder eines Programms zaehlen
    HANDLE h_ = nullptr; DWORD pid_ = 0; std::vector<LUID> karten_; std::vector<ULONG> alt_; double t_ = 0;
    static double zeit() { LARGE_INTEGER t, f; QueryPerformanceCounter(&t); QueryPerformanceFrequency(&f); return (double)t.QuadPart / f.QuadPart; }
public:
    bool geht = true;
    ~Bilder() { zu(); }
    void zu() { if (h_) CloseHandle(h_); h_ = nullptr; pid_ = 0; alt_.clear(); }
    // Bilder je Sekunde seit dem letzten Aufruf, -1 beim ersten Mal
    double lies(DWORD pid) {
        if (!pid) { zu(); return -1; }
        if (pid != pid_) {
            zu(); h_ = OpenProcess(PROCESS_QUERY_INFORMATION, FALSE, pid); if (!h_) { geht = false; return -1; } pid_ = pid; karten_.clear();
            IDXGIFactory1* f = nullptr; if (SUCCEEDED(CreateDXGIFactory1(IID_PPV_ARGS(&f)))) { IDXGIAdapter1* a = nullptr; for (UINT i = 0; i < 8 && f->EnumAdapters1(i, &a) == S_OK; i++) { DXGI_ADAPTER_DESC1 d; if (SUCCEEDED(a->GetDesc1(&d))) karten_.push_back(d.AdapterLuid); a->Release(); } f->Release(); }
        }
        std::vector<ULONG> neu; bool eins = false; const double t = zeit();
        for (auto& l : karten_) for (UINT s = 0; s < 8; s++) { D3DKMT_QUERYSTATISTICS q{}; q.Type = D3DKMT_QUERYSTATISTICS_PROCESS_VIDPNSOURCE; q.AdapterLuid = l; q.hProcess = h_; q.QueryProcessVidPnSource.VidPnSourceId = s; const bool ok = D3DKMTQueryStatistics(&q) == 0; eins |= ok; neu.push_back(ok ? q.QueryResult.ProcessVidPnSourceInformation.Frame : 0); }
        geht = eins; if (!eins) { zu(); return -1; }
        double r = -1; if (alt_.size() == neu.size() && t > t_) { ULONG m = 0; for (size_t i = 0; i < neu.size(); i++) if (neu[i] >= alt_[i]) m = std::max(m, neu[i] - alt_[i]); r = m / (t - t_); } // ueber mehrere Bildschirme zaehlt der hoechste, nicht die Summe
        alt_ = std::move(neu); t_ = t; return r;
    }
};
}

class Leistung {
    std::mutex m_; std::condition_variable cv_; bool ende_ = false; std::thread f_, p_; LeistWerte w_; std::string ziel_ = leist::standardServer; int zielNr_ = 0; std::atomic<DWORD> pid_{ 0 }; std::atomic<bool> an_{ false }, frag_{ false }, mapAn_{ true }; std::string map_;
    bool warte(int ms) { std::unique_lock l(m_); return cv_.wait_for(l, std::chrono::milliseconds(ms), [&] { return ende_; }); }
    void fps() {
        leist::Bilder b; std::deque<int> v; DWORD vor = 0;
        while (!warte(500)) {
            const DWORD pid = an_ ? pid_.load() : 0; if (pid != vor) { v.clear(); vor = pid; } const double r = b.lies(pid); if (r >= 0) { v.push_back((int)std::lround(r)); if (v.size() > 120) v.pop_front(); }
            // gezeigt wird das Mittel der letzten Sekunde, sonst zappelt die Zahl
            std::lock_guard l(m_); if (v.empty()) { w_.fps = w_.tief = -1; w_.kurve.clear(); } else { w_.fps = v.size() > 1 ? (v.back() + v[v.size() - 2] + 1) / 2 : v.back(); w_.tief = *std::min_element(v.begin(), v.end()); w_.kurve.assign(v.begin(), v.end()); } w_.fpsGeht = b.geht || !pid;
        }
    }
    void ping() {
        WSADATA wd; if (WSAStartup(MAKEWORD(2, 2), &wd)) return; SOCKET s = INVALID_SOCKET; int nr = -1, falsch = 0, versuche = 0; ULONGLONG map = 0; std::string marke; std::deque<int> v; auto zu = [&] { if (s != INVALID_SOCKET) closesocket(s); s = INVALID_SOCKET; marke.clear(); };
        auto leer = [&] { v.clear(); falsch = 0; std::lock_guard l(m_); w_.ping = w_.verlust = -1; w_.server.clear(); w_.karte.clear(); w_.stumm = false; };
        while (true) {
            bool nurMap = false; if (!an_ || !pid_) { const auto jetzt = GetTickCount64(); nurMap = mapAn_ && (frag_ || (pid_ && jetzt - map > 300000)); if (nurMap) map = jetzt; } // die Map: beim Start, beim Verbinden und beim Spielen alle fuenf Minuten
            if ((!an_ || !pid_) && !nurMap) { if (s != INVALID_SOCKET || !v.empty()) { zu(); leer(); } if (warte(300)) break; continue; } // sonst wird nichts gesendet
            std::string z; int n1; { std::lock_guard l(m_); z = ziel_; n1 = zielNr_; } if (n1 != nr) { zu(); leer(); nr = n1; }
            if (s == INVALID_SOCKET) if (auto a = leist::adresse(z)) {
                addrinfo h{}, *r = nullptr; h.ai_family = AF_INET; h.ai_socktype = SOCK_DGRAM; if (!getaddrinfo(a->first.c_str(), a->second.c_str(), &h, &r) && r) { s = socket(AF_INET, SOCK_DGRAM, IPPROTO_UDP); if (s != INVALID_SOCKET && connect(s, r->ai_addr, (int)r->ai_addrlen)) zu(); freeaddrinfo(r); } } // verbunden: nur Antworten von diesem Server kommen an
            int ms = -1; std::string name, karte;
            if (s != INVALID_SOCKET) {
                char b[2048]; while (true) { u_long da = 0; if (ioctlsocket(s, FIONREAD, &da) || !da) break; if (recv(s, b, sizeof b, 0) < 0 && WSAGetLastError() != WSAECONNRESET && WSAGetLastError() != WSAEMSGSIZE) break; } // verspaetete Antworten weg
                std::string q("\xff\xff\xff\xffTSource Engine Query\0", 25); LARGE_INTEGER t0, t1, f; QueryPerformanceFrequency(&f);
                for (int mal = 0; mal < 2; mal++) {
                    const auto a = q + marke; QueryPerformanceCounter(&t0); if (send(s, a.data(), (int)a.size(), 0) < 0) break;
                    fd_set l; FD_ZERO(&l); FD_SET(s, &l); timeval tv{ 0, 900000 }; if (select(0, &l, nullptr, nullptr, &tv) != 1) { marke.clear(); break; } const int n = recv(s, b, sizeof b, 0); QueryPerformanceCounter(&t1); if (n < 5) break;
                    const int d = (int)std::lround((t1.QuadPart - t0.QuadPart) * 1000. / f.QuadPart); if (n >= 9 && !memcmp(b, "\xff\xff\xff\xff" "A", 5)) { marke.assign(b + 5, 4); ms = d; continue; } // erst die Losung, dann die Antwort
                    if (leist::deute(b, n, name, karte)) ms = d; break;
                }
            }
            if (ms < 0 && ++falsch >= 5) { zu(); falsch = 0; } else if (ms >= 0) falsch = 0;
            if (!karte.empty()) { std::lock_guard l(m_); if (zielNr_ == nr) map_ = karte; } if (ms >= 0 || ++versuche >= 5) { frag_ = false; versuche = 0; }
            if (nurMap) { if (!frag_) zu(); if (warte(2000)) break; continue; }
            v.push_back(ms); if (v.size() > 30) v.pop_front(); int weg = 0; std::vector<int> gut; for (int x : v) if (x < 0) weg++; 
            for (size_t i = v.size() > 3 ? v.size() - 3 : 0; i < v.size(); i++) if (v[i] >= 0) gut.push_back(v[i]); std::sort(gut.begin(), gut.end()); // die mittlere der letzten drei, damit ein Ausreisser nicht springt
            { std::lock_guard l(m_); if (zielNr_ == nr) { w_.ping = gut.empty() ? -1 : gut[gut.size() / 2]; w_.verlust = weg * 100 / (int)v.size(); w_.stumm = gut.empty(); if (!name.empty()) { w_.server = name; w_.karte = karte; } } }
            if (warte(2000)) break;
        }
        zu(); WSACleanup();
    }
public:
    void start() { if (f_.joinable()) return; f_ = std::thread([this] { fps(); }); p_ = std::thread([this] { ping(); }); }
    void stopp() { { std::lock_guard l(m_); ende_ = true; } cv_.notify_all(); if (f_.joinable()) f_.join(); if (p_.joinable()) p_.join(); }
    void misst(bool an, DWORD pid) { an_ = an; pid_ = pid; } // nur messen, wenn es jemand sieht
    void server(const std::string& a) { std::lock_guard l(m_); if (a == ziel_) return; ziel_ = a; zielNr_++; map_.clear(); frag_ = true; }
    void fragMap() { frag_ = true; } void mapAn(bool an) { mapAn_ = an; }
    std::string map() { std::lock_guard l(m_); return map_; }
    std::string server() { std::lock_guard l(m_); return ziel_; }
    LeistWerte werte() { std::lock_guard l(m_); return w_; }
    void probeMap(const std::string& m) { std::lock_guard l(m_); map_ = m; }
    void probe(LeistWerte w) { std::lock_guard l(m_); w_ = std::move(w); }
    ~Leistung() { stopp(); }
};
