// Auto-Update der Fassung zum Weitergeben. Laeuft einmal beim Start: Ladebild, update.txt holen, vergleichen, laden, tauschen, neu starten.
// Angenommen wird nur, was mit dem Schluessel des Herausgebers unterschrieben ist (ECDSA P-256) und eine hoehere Version hat.
// Klappt etwas nicht (kein Internet, Ordner schreibgeschuetzt), startet einfach die vorhandene Version.
#pragma once
#include "ladebild.h"
#include "version.h"
#include "update_ort.h"
#include <array>
#include <atomic>
#include <bcrypt.h>
#include <d2d1.h>
#include <dwmapi.h>
#include <dwrite.h>
#include <filesystem>
#include <fstream>
#include <mutex>
#include <string>
#include <thread>
#include <vector>
#include <windows.h>
#include <winhttp.h>
#include <wrl/client.h>
#pragma comment(lib, "winhttp.lib")
#pragma comment(lib, "bcrypt.lib")

namespace update {
namespace fs = std::filesystem;
using Bytes = std::vector<uint8_t>;
struct Info { std::string version, sha, sig; size_t groesse = 0; };

inline std::array<int, 3> zahlen(const std::string& s) { std::array<int, 3> v{}; if (sscanf_s(s.c_str(), "%d.%d.%d", &v[0], &v[1], &v[2]) < 1) v = {}; return v; }
inline bool neuer(const std::string& a, const std::string& b) { return zahlen(a) > zahlen(b); }
inline Bytes ausHex(const std::string& h) {
    auto k = [](char c) { return c >= '0' && c <= '9' ? c - '0' : c >= 'a' && c <= 'f' ? c - 'a' + 10 : c >= 'A' && c <= 'F' ? c - 'A' + 10 : -1; };
    Bytes b; if (h.size() % 2) return b; for (size_t i = 0; i < h.size(); i += 2) { int x = k(h[i]), y = k(h[i + 1]); if (x < 0 || y < 0) return {}; b.push_back(uint8_t(x * 16 + y)); } return b;
}
inline Bytes sha256(const void* d, size_t n) {
    Bytes h(32); BCRYPT_ALG_HANDLE a = nullptr; if (BCryptOpenAlgorithmProvider(&a, BCRYPT_SHA256_ALGORITHM, nullptr, 0) < 0) return {};
    BCRYPT_HASH_HANDLE x = nullptr; bool gut = BCryptCreateHash(a, &x, nullptr, 0, nullptr, 0, 0) >= 0 && BCryptHashData(x, (PUCHAR)d, (ULONG)n, 0) >= 0 && BCryptFinishHash(x, h.data(), 32, 0) >= 0;
    if (x) BCryptDestroyHash(x); BCryptCloseAlgorithmProvider(a, 0); return gut ? h : Bytes{};
}
inline bool echt(const std::string& text, const Bytes& sig, const Bytes& oeff) {
    if (sig.size() != 64 || oeff.size() != 64) return false; auto h = sha256(text.data(), text.size()); if (h.empty()) return false;
    struct { BCRYPT_ECCKEY_BLOB k; uint8_t xy[64]; } b{ { BCRYPT_ECDSA_PUBLIC_P256_MAGIC, 32 }, {} }; memcpy(b.xy, oeff.data(), 64);
    BCRYPT_ALG_HANDLE a = nullptr; if (BCryptOpenAlgorithmProvider(&a, BCRYPT_ECDSA_P256_ALGORITHM, nullptr, 0) < 0) return false;
    BCRYPT_KEY_HANDLE s = nullptr; bool gut = BCryptImportKeyPair(a, nullptr, BCRYPT_ECCPUBLIC_BLOB, &s, (PUCHAR)&b, sizeof b, 0) >= 0 && BCryptVerifySignature(s, nullptr, h.data(), 32, (PUCHAR)sig.data(), 64, 0) == 0;
    if (s) BCryptDestroyKey(s); BCryptCloseAlgorithmProvider(a, 0); return gut;
}
// update.txt: version=, groesse=, sha256=, sig=. Unterschrieben ist "SCP-RP-Tool|version|groesse|sha256".
inline bool liesInfo(const std::string& t, const std::string& schluessel, Info& i) {
    for (size_t p = 0; p < t.size();) {
        size_t e = t.find('\n', p); if (e == t.npos) e = t.size(); std::string z = t.substr(p, e - p); p = e + 1; while (!z.empty() && (z.back() == '\r' || z.back() == ' ')) z.pop_back();
        auto g = z.find('='); if (g == z.npos) continue; auto n = z.substr(0, g), w = z.substr(g + 1);
        if (n == "version") i.version = w; else if (n == "groesse") i.groesse = (size_t)strtoull(w.c_str(), nullptr, 10); else if (n == "sha256") i.sha = w; else if (n == "sig") i.sig = w;
    }
    return i.version.size() < 16 && i.groesse > 1000 && i.groesse < 60'000'000 && ausHex(i.sha).size() == 32 && echt("SCP-RP-Tool|" + i.version + "|" + std::to_string(i.groesse) + "|" + i.sha, ausHex(i.sig), ausHex(schluessel));
}

struct Stand { std::atomic<int> schritt = 0; std::atomic<bool> stopp = false, neueste = false; std::atomic<size_t> da = 0, ganz = 0; std::mutex m; Info info; Bytes datei; }; // 0 sucht, 1 laedt, 2 fertig geladen, 3 nichts zu tun

inline bool hole(const std::wstring& name, Bytes& aus, size_t grenze, Stand& st, bool zaehlen) {
    HINTERNET s = WinHttpOpen(L"SCP-RP-Tool", WINHTTP_ACCESS_TYPE_AUTOMATIC_PROXY, WINHTTP_NO_PROXY_NAME, WINHTTP_NO_PROXY_BYPASS, 0); if (!s) return false; WinHttpSetTimeouts(s, 4000, 4000, 5000, 8000); bool gut = false;
    if (HINTERNET c = WinHttpConnect(s, UPDATE_RECHNER, UPDATE_TOR, 0)) {
        if (HINTERNET r = WinHttpOpenRequest(c, L"GET", (std::wstring(UPDATE_PFAD) + name).c_str(), nullptr, WINHTTP_NO_REFERER, WINHTTP_DEFAULT_ACCEPT_TYPES, WINHTTP_FLAG_REFRESH | (UPDATE_TOR == 443 ? WINHTTP_FLAG_SECURE : 0))) {
            if (WinHttpSendRequest(r, WINHTTP_NO_ADDITIONAL_HEADERS, 0, nullptr, 0, 0, 0) && WinHttpReceiveResponse(r, nullptr)) {
                DWORD code = 0, g = sizeof code; WinHttpQueryHeaders(r, WINHTTP_QUERY_STATUS_CODE | WINHTTP_QUERY_FLAG_NUMBER, nullptr, &code, &g, nullptr);
                if (code == 200) { std::vector<uint8_t> b(65536); DWORD n = 0; bool ok = true; while (!st.stopp && (ok = WinHttpReadData(r, b.data(), (DWORD)b.size(), &n)) && n) { aus.insert(aus.end(), b.begin(), b.begin() + n); if (aus.size() > grenze) { ok = false; break; } if (zaehlen) st.da = aus.size(); } gut = ok && !st.stopp; }
            }
            WinHttpCloseHandle(r);
        }
        WinHttpCloseHandle(c);
    }
    WinHttpCloseHandle(s); return gut;
}
inline void arbeite(std::shared_ptr<Stand> st) {
    Bytes t; Info i; if (!hole(L"update.txt", t, 4000, *st, false) || !liesInfo(std::string(t.begin(), t.end()), UPDATE_SCHLUESSEL, i) ) { st->schritt = 3; return; }
    if (!neuer(i.version, VERSION_TEXT)) { st->neueste = true; st->schritt = 3; return; }
    { std::lock_guard l(st->m); st->info = i; } st->ganz = i.groesse; st->schritt = 1; Bytes d;
    if (!hole(L"SCP-RP-Tool.exe", d, i.groesse, *st, true) || d.size() != i.groesse || sha256(d.data(), d.size()) != ausHex(i.sha)) { st->schritt = 3; return; }
    { std::lock_guard l(st->m); st->datei = std::move(d); } st->schritt = 2;
}
inline fs::path altDatei(const fs::path& selbst) { return selbst.parent_path() / (selbst.stem().wstring() + L"-alt.exe"); }
// Das laufende Programm laesst sich umbenennen, aber nicht ueberschreiben. Geht etwas schief, liegt danach wieder das alte da.
inline bool tausche(const fs::path& selbst, const Bytes& d) {
    const auto neu = selbst.parent_path() / (selbst.stem().wstring() + L"-neu.exe"), alt = altDatei(selbst); std::error_code e;
    { std::ofstream f(neu, std::ios::binary); f.write((const char*)d.data(), d.size()); f.close(); if (!f) { fs::remove(neu, e); return false; } }
    DeleteFileW(alt.c_str()); if (!MoveFileExW(selbst.c_str(), alt.c_str(), MOVEFILE_REPLACE_EXISTING)) { fs::remove(neu, e); return false; }
    if (!MoveFileExW(neu.c_str(), selbst.c_str(), MOVEFILE_WRITE_THROUGH)) { MoveFileExW(alt.c_str(), selbst.c_str(), 0); fs::remove(neu, e); return false; } return true;
}
inline bool starte(const fs::path& selbst, bool leise) {
    std::wstring z = L"\"" + selbst.wstring() + L"\" --aktualisiert" + (leise ? L" --leise" : L""); STARTUPINFOW s{ sizeof s }; PROCESS_INFORMATION p{};
    if (CreateProcessW(selbst.c_str(), z.data(), nullptr, nullptr, FALSE, 0, nullptr, selbst.parent_path().c_str(), &s, &p)) { CloseHandle(p.hThread); CloseHandle(p.hProcess); return true; }
    const auto weg = selbst.parent_path() / (selbst.stem().wstring() + L"-neu.exe"); MoveFileExW(selbst.c_str(), weg.c_str(), MOVEFILE_REPLACE_EXISTING); MoveFileExW(altDatei(selbst).c_str(), selbst.c_str(), 0); DeleteFileW(weg.c_str()); return false;
}
inline void raeumeAuf(const fs::path& selbst) { std::thread([alt = altDatei(selbst)] { for (int i = 0; i < 40 && !DeleteFileW(alt.c_str()) && GetLastError() != ERROR_FILE_NOT_FOUND; i++) Sleep(250); }).detach(); }

// true: die neue Version laeuft schon, dieses Programm soll enden. Das Ladebild steht immer 3 Sekunden, ausser beim leisen Start mit Windows.
inline bool pruefe(const fs::path& selbst, HINSTANCE hi, HICON symbol, bool leise, bool ruhig) {
    if (!*UPDATE_PFAD) return false;
    auto st = std::make_shared<Stand>(); std::thread(arbeite, st).detach(); Ladebild f; if (!leise) f.oeffne(hi, symbol, ruhig);
    ULONGLONG fertig = 0; bool neu = false;
    for (;;) {
        const ULONGLONG t = f.zeit(); const int s = st->schritt; f.anteil = -1; const std::string v = VERSION_TEXT; // das Ergebnis steht die letzte Sekunde da
        if (s == 1 || s == 2) { std::lock_guard l(st->m); f.zeile = (s == 1 ? L"Lädt Version " : L"Startet Version ") + std::wstring(st->info.version.begin(), st->info.version.end()); f.anteil = s == 2 ? 1.f : float(st->da) / std::max<size_t>(1, st->ganz); }
        else if (s == 3 && t >= 2000) f.zeile = st->neueste ? L"Version " + std::wstring(v.begin(), v.end()) + L" ist die neueste" : L"Update-Suche ging nicht, startet trotzdem";
        if (s == 0 && t > 7000) break; // Netz zu langsam: normal starten
        if (s >= 2) { if (!fertig) fertig = GetTickCount64(); if (leise || (t >= Ladebild::dauer && GetTickCount64() - fertig > 700)) { neu = s == 2; break; } }
        if (!f.runde()) break;
    }
    st->stopp = true; if (!neu) return false; std::lock_guard l(st->m); return tausche(selbst, st->datei) && starte(selbst, leise);
}
}
