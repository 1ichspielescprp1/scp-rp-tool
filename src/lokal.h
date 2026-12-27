// Kostenlose KI auf dem eigenen PC. Sie sieht sich Clips an, bei denen der eingebaute Leser keinen klaren Namen fand.
// Modell: Qwen3-VL-2B (Apache 2.0), gestartet mit llama.cpp (MIT). Beides laedt das SCP-RP-Tool einmal auf Klick von Hugging Face und GitHub.
// Danach geht nichts ins Internet: Das Programm rechnet auf diesem PC und ist nur ueber 127.0.0.1 mit einem Zufallsschluessel erreichbar.
#pragma once
#include "lesen.h"
#include <atomic>
#include <bcrypt.h>
#include <condition_variable>
#include <deque>
#include <dxgi.h>
#include <pdh.h>
#include <pdhmsg.h>
#include <winhttp.h>
#include <winrt/Windows.Data.Json.h>
#pragma comment(lib, "winhttp.lib")
#pragma comment(lib, "bcrypt.lib")
#pragma comment(lib, "pdh.lib")
#pragma comment(lib, "dxgi.lib")

namespace lokal {
namespace fs = std::filesystem;
struct Datei { const wchar_t* name; const wchar_t* rechner; const wchar_t* pfad; uint64_t groesse; const char* sha; };
// Feste Fassungen mit Pruefsumme. Passt sie nicht, wird die Datei weggeworfen.
inline const std::array<Datei, 3>& dateien() {
    static const std::array<Datei, 3> d{ {
        { L"llama.zip", L"github.com", L"/ggml-org/llama.cpp/releases/download/b13708/llama-b13708-bin-win-vulkan-x64.zip", 31191924, "0a3da03bb171c3e587044b727765617c1822f0198318dd86b9f4476a761bb680" },
        { L"augen.gguf", L"huggingface.co", L"/Qwen/Qwen3-VL-2B-Instruct-GGUF/resolve/52d6c8ffea26cc873ac5ad116f8631268d7eb503/mmproj-Qwen3VL-2B-Instruct-Q8_0.gguf", 445053216, "f9a68fabba69c3b81e153367b2c7521030b0fa8bb0de400c9599c8e6725f9c82" },
        { L"modell.gguf", L"huggingface.co", L"/Qwen/Qwen3-VL-2B-Instruct-GGUF/resolve/52d6c8ffea26cc873ac5ad116f8631268d7eb503/Qwen3VL-2B-Instruct-Q4_K_M.gguf", 1107409952, "089d75c52f4b7ffc56ba998ffc50aae89fcafc755f9e7208aacca281dca6c2ae" } } };
    return d;
}
inline uint64_t ganz() { uint64_t s = 0; for (auto& d : dateien()) s += d.groesse; return s; }
inline std::string base64(const JpegB& d) {
    static const char* t = "ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789+/"; std::string s; s.reserve(d.size() * 4 / 3 + 4);
    for (size_t i = 0; i < d.size(); i += 3) { const uint32_t v = d[i] << 16 | (i + 1 < d.size() ? d[i + 1] << 8 : 0) | (i + 2 < d.size() ? d[i + 2] : 0); s += t[v >> 18]; s += t[v >> 12 & 63]; s += i + 1 < d.size() ? t[v >> 6 & 63] : '='; s += i + 2 < d.size() ? t[v & 63] : '='; } return s;
}
inline std::string json(const std::wstring& w) { std::string r = "\""; for (unsigned char c : utf8(w)) { if (c == '"' || c == '\\') { r += '\\'; r += (char)c; } else if (c < 32) { char b[8]; sprintf_s(b, "\\u%04x", c); r += b; } else r += (char)c; } return r + "\""; }

// ---------- Was die Antworten bedeuten ----------
struct Antwort { std::wstring liste, frei; double pListe = 0, pFrei = 0; }; // mit Namensliste gefragt, ohne Liste gefragt, und wie sicher
struct Befund { std::wstring name; bool fest = false; };
inline std::wstring ziffern(const std::wstring& s) { std::wstring r; for (wchar_t c : s) if (c >= L'0' && c <= L'9') r += c; return r; }
inline bool passtZu(const std::wstring& a, const std::wstring& b) {
    const auto x = norm(a), y = norm(b); if (x.empty() || y.empty() || ziffern(a) != ziffern(b)) return false; if (x == y) return true;
    if (std::min(x.size(), y.size()) >= 5 && (x.find(y) != x.npos || y.find(x) != y.npos)) return true; return abstand(x, y) * 3 <= (int)std::max(x.size(), y.size());
}
// Steht oft im Bild und ist nie der Fund.
inline bool keinItem(const std::wstring& t, const std::vector<std::wstring>& behaelter) {
    if (t.size() < 3 || t.size() > 40 || t.find(L'[') != t.npos || t.find(L'/') != t.npos) return true;
    for (auto w : { L"nichts", L"kein Name", L"kann erst", L"durchsucht", L"du hast", L"halte", L"drücke", L"blauen Schild", L"aufheben" }) if (norm(t).find(norm(w)) != std::wstring::npos) return true;
    for (auto w : { L"Munitionskiste", L"Aufsätzelager", L"Mülltonne", L"Mülleimer", L"Waffenkiste", L"Kontraband" }) if (passtZu(t, w)) return true;
    for (auto& b : behaelter) if (gleicherName(t, b)) return true; return false;
}
inline std::wstring putze(const std::wstring& t) { auto n = deuteItem({ t, L"[SHIFT + E] zum Aufheben." }); return n.empty() ? trim(t) : n; } // "Rüstung (K, 25%)" heisst im Buch "25% Rüstung"
// Beide Antworten muessen zusammenpassen. Die Liste allein verfuehrt zum Raten, das freie Lesen allein verliest sich.
inline Befund deute(const Antwort& a, const std::vector<std::wstring>& behaelter, const std::function<std::wstring(const std::wstring&)>& kennt) {
    const bool lNix = keinItem(a.liste, behaelter), fNix = keinItem(a.frei, behaelter); const auto l = lNix ? L"" : kennt(putze(a.liste)), f = fNix ? L"" : kennt(putze(a.frei));
    if (!l.empty() && !fNix && (l == f || passtZu(l, putze(a.frei)))) return { l, true };
    if (!l.empty() && a.pListe >= .95 && (fNix || a.pFrei < .9)) return { l, true };
    if (!f.empty() && a.pFrei >= .9 && (lNix || a.pListe < .95)) return { f, true };
    if (l.empty() && !fNix && f.empty() && a.pFrei >= .95) return { putze(a.frei), false }; // ein Name, den das Buch noch nicht kennt: zaehlt erst, wenn er zweimal dasteht
    return {};
}
inline std::wstring stimmeAb(const std::vector<Befund>& v) {
    std::vector<std::pair<std::wstring, int>> g; for (auto& b : v) { if (b.name.empty()) continue; auto i = std::find_if(g.begin(), g.end(), [&](auto& q) { return gleicherName(q.first, b.name) && ziffern(q.first) == ziffern(b.name); }); if (i == g.end()) i = g.insert(g.end(), { b.name, 0 }); i->second += b.fest ? 2 : 1; }
    std::stable_sort(g.begin(), g.end(), [](auto& a, auto& b) { return a.second > b.second; }); if (g.empty() || g[0].second < 2 || (g.size() > 1 && g[1].second == g[0].second)) return {}; return g[0].first;
}
// Nur die Stelle, an der Items stehen: Mitte und der Kasten rechts. Der Rest (Chat, Namen, Meldungen) lenkt ab. b ist das Fundbild in 1280 x 720.
inline Bild schnitt(const Bild& b) {
    auto t = [&](double l, double o, double r, double u) { return b.ausschnitt({ LONG(b.w * l), LONG(b.h * o), LONG(b.w * r), LONG(b.h * u) }); }; const Bild m = t(.2, .02, .8, .66), k = t(.85, .29, 1, .4);
    Bild r; r.w = m.w; r.h = m.h + 6 + k.h; r.px.assign((size_t)r.w * r.h * 4, 0); memcpy(r.px.data(), m.px.data(), m.px.size());
    for (int y = 0; y < k.h; y++) memcpy(&r.px[((size_t)(m.h + 6 + y) * r.w + (r.w - k.w)) * 4], &k.px[(size_t)y * k.w * 4], (size_t)k.w * 4); return r;
}

struct Frage { Zeit id = 0; std::vector<JpegB> bilder; std::vector<std::wstring> namen, behaelter; bool waffe = false; std::vector<std::wstring> gelesen; bool nochmal = false; }; // gelesen: Text ohne bekannten Namen, fuer Gelernt
enum class Stand { Fehlt, Laedt, Packt, Da, Fehler };

class Ki {
public:
    std::function<std::wstring(const std::wstring&)> kennt; std::function<void(const Frage&, const std::wstring&)> antwort; std::function<void()> geaendert;
    std::atomic<uint64_t> geladen = 0; std::atomic<int> fragen = 0, treffer = 0; std::atomic<bool> grafik = false; int ruheMs = 45000; std::atomic<double> sekunden = 0;
    std::vector<Datei> quellen{ dateien().begin(), dateien().end() }; int tor = 443; // nur der Test stellt das um
    void start(fs::path o) { ordner_ = std::move(o); pruefe(); if (!th_.joinable()) th_ = std::thread([this] { lauf(); }); }
    void stopp() { { std::lock_guard l(m_); ende_ = halt_ = schluss_ = true; } cv_.notify_all(); schliesse(); if (ladeTh_.joinable()) ladeTh_.join(); if (th_.joinable()) th_.join(); }
    ~Ki() { stopp(); }
    Stand stand() const { return stand_; } bool da() const { return stand_ == Stand::Da; }
    std::wstring fehler() { std::lock_guard l(m_); return fehler_; } int wartet() { std::lock_guard l(m_); return (int)offen_.size() + arbeitet_; }
    fs::path ordner() const { return ordner_; }
    void frage(Frage f) { { std::lock_guard l(m_); if (!da() || f.bilder.empty()) return; offen_.push_back(std::move(f)); while (offen_.size() > 60) offen_.pop_front(); } cv_.notify_all(); }
    void lade() { if (stand_ == Stand::Laedt || stand_ == Stand::Packt || da()) return; if (ladeTh_.joinable()) ladeTh_.join(); halt_ = false; setze(Stand::Laedt, L""); ladeTh_ = std::thread([this] { holeAlles(); }); }
    void halt() { halt_ = true; schliesse(); }
    void entferne() { if (!da()) return; { std::lock_guard l(m_); offen_.clear(); weg_ = true; } cv_.notify_all(); }
    std::vector<Befund> sieh(const Frage& f) { std::vector<Befund> v; if (!starte()) return v; for (auto& j : f.bilder) { if (halt2()) break; Antwort a; if (!frageBeide(j, f.namen, a)) break; letzte = a; for (auto* q : { &a.liste, &a.frei }) if ((q == &a.liste ? a.pListe : a.pFrei) >= .6 && !keinItem(*q, f.behaelter)) if (const auto t = putze(*q); kennt(t).empty()) unklar.push_back(t); v.push_back(deute(a, f.behaelter, kennt)); if (v.back().fest) { const auto n = stimmeAb(v); if (!n.empty() && (v.size() >= 2 || !grafik)) break; } } return v; }
    Antwort letzte; std::vector<std::wstring> unklar;
    void beende() { if (job_) { CloseHandle(job_); job_ = nullptr; } if (prozess_) { WaitForSingleObject(prozess_, 3000); CloseHandle(prozess_); prozess_ = nullptr; } }
private:
    fs::path ordner_; std::thread th_, ladeTh_; std::mutex m_; std::condition_variable cv_; std::deque<Frage> offen_; bool ende_ = false, weg_ = false; int arbeitet_ = 0; std::atomic<bool> halt_ = false, schluss_ = false; std::atomic<Stand> stand_ = Stand::Fehlt; std::wstring fehler_;
    HANDLE prozess_ = nullptr, job_ = nullptr; int port_ = 0; std::wstring schluessel_; std::mutex nm_; HINTERNET sitzung_ = nullptr; bool nurCpu_ = false;
    bool halt2() { std::lock_guard l(m_); return ende_ || weg_; }
    void setze(Stand s, std::wstring f) { { std::lock_guard l(m_); fehler_ = std::move(f); } stand_ = s; if (geaendert) geaendert(); }
    void schliesse() { std::lock_guard l(nm_); if (sitzung_) { WinHttpCloseHandle(sitzung_); sitzung_ = nullptr; } }
    HINTERNET neueSitzung(bool lokal) { if (schluss_) return nullptr; auto s = WinHttpOpen(L"SCP-RP-Tool", lokal ? WINHTTP_ACCESS_TYPE_NO_PROXY : WINHTTP_ACCESS_TYPE_AUTOMATIC_PROXY, WINHTTP_NO_PROXY_NAME, WINHTTP_NO_PROXY_BYPASS, 0); std::lock_guard l(nm_); if (schluss_) { if (s) WinHttpCloseHandle(s); return nullptr; } if (sitzung_) WinHttpCloseHandle(sitzung_); return sitzung_ = s; }
    fs::path exe() const { return ordner_ / L"llama" / L"llama-server.exe"; }
    void pruefe() { std::error_code e; bool d = fs::exists(exe(), e); for (size_t i = 1; i < quellen.size(); i++) d = d && fs::file_size(ordner_ / quellen[i].name, e) == quellen[i].groesse && !e; stand_ = d ? Stand::Da : Stand::Fehlt; }
    // ---- Laden ----
    static std::string sha(const fs::path& p, std::atomic<bool>& halt) {
        std::ifstream f(p, std::ios::binary); BCRYPT_ALG_HANDLE a = nullptr; BCRYPT_HASH_HANDLE h = nullptr; std::string r; if (!f || BCryptOpenAlgorithmProvider(&a, BCRYPT_SHA256_ALGORITHM, nullptr, 0) < 0) return r;
        if (BCryptCreateHash(a, &h, nullptr, 0, nullptr, 0, 0) >= 0) { std::vector<char> b(1 << 20); while (!halt && (f.read(b.data(), b.size()), f.gcount() > 0)) BCryptHashData(h, (PUCHAR)b.data(), (ULONG)f.gcount(), 0); uint8_t o[32]; if (!halt && BCryptFinishHash(h, o, 32, 0) >= 0) for (uint8_t c : o) { char t[3]; sprintf_s(t, "%02x", c); r += t; } BCryptDestroyHash(h); }
        BCryptCloseAlgorithmProvider(a, 0); return r;
    }
    // Setzt an der Stelle fort, an der es aufgehoert hat.
    int holeDatei(const Datei& d, const fs::path& teil, uint64_t vorher) {
        std::error_code e; uint64_t da = fs::exists(teil, e) ? fs::file_size(teil, e) : 0; if (da > d.groesse) { fs::remove(teil, e); da = 0; } geladen = vorher + da; if (da == d.groesse) return 1;
        HINTERNET s = neueSitzung(false); if (!s) return 0; WinHttpSetTimeouts(s, 15000, 15000, 30000, 30000); int gut = 0;
        if (HINTERNET c = WinHttpConnect(s, d.rechner, (INTERNET_PORT)tor, 0)) {
            if (HINTERNET r = WinHttpOpenRequest(c, L"GET", d.pfad, nullptr, WINHTTP_NO_REFERER, WINHTTP_DEFAULT_ACCEPT_TYPES, tor == 443 ? WINHTTP_FLAG_SECURE : 0)) {
                const std::wstring k = da ? L"Range: bytes=" + std::to_wstring(da) + L"-" : L"";
                if (WinHttpSendRequest(r, k.empty() ? WINHTTP_NO_ADDITIONAL_HEADERS : k.c_str(), k.empty() ? 0 : (DWORD)-1, nullptr, 0, 0, 0) && WinHttpReceiveResponse(r, nullptr)) {
                    DWORD code = 0, g = sizeof code; WinHttpQueryHeaders(r, WINHTTP_QUERY_STATUS_CODE | WINHTTP_QUERY_FLAG_NUMBER, nullptr, &code, &g, nullptr);
                    if (code == 200 || code == 206) { if (code == 200) da = 0; std::ofstream f(teil, std::ios::binary | (da ? std::ios::app : std::ios::trunc)); std::vector<char> b(1 << 18); DWORD n = 0; ULONGLONG gemeldet = 0;
                        while (f && !halt_ && WinHttpReadData(r, b.data(), (DWORD)b.size(), &n) && n) { f.write(b.data(), n); da += n; if (da > d.groesse) break; geladen = vorher + da; if (const auto t = GetTickCount64(); t - gemeldet > 300) { gemeldet = t; if (geaendert) geaendert(); } }
                        f.close(); gut = !f ? -1 : da == d.groesse ? 1 : 0; } // -1 = Platte voll oder gesperrt
                }
                WinHttpCloseHandle(r);
            }
            WinHttpCloseHandle(c);
        }
        return gut;
    }
    void holeAlles() {
        std::error_code e; fs::create_directories(ordner_, e); if (e) return setze(Stand::Fehler, L"In den Ordner vom SCP-RP-Tool lässt sich nichts speichern.");
        if (auto p = fs::space(ordner_, e); !e && p.available < ganz() + 500'000'000) return setze(Stand::Fehler, L"Auf der Festplatte ist zu wenig Platz. Es braucht etwa 2 GB.");
        uint64_t vorher = 0; for (auto& d : quellen) {
            const auto ziel = ordner_ / d.name; auto teil = ziel; teil += L".teil"; const bool zip = &d == &quellen[0]; if (zip ? fs::exists(exe(), e) : fs::exists(ziel, e) && fs::file_size(ziel, e) == d.groesse) { vorher += d.groesse; geladen = vorher; continue; }
            int g = 0; for (int v = 0; v < 6 && !halt_; v++) { g = holeDatei(d, teil, vorher); if (g) break; for (int i = 0; i < 20 && !halt_; i++) Sleep(100); }
            if (halt_) return setze(Stand::Fehlt, L""); if (g < 0) return setze(Stand::Fehler, L"Speichern hat nicht geklappt. Ist die Festplatte voll?"); if (!g) return setze(Stand::Fehler, L"Die Verbindung ist abgebrochen. Beim nächsten Versuch geht es an dieser Stelle weiter.");
            if (const auto s = sha(teil, halt_); s != d.sha) { if (halt_) return setze(Stand::Fehlt, L""); fs::remove(teil, e); return setze(Stand::Fehler, L"Die geladene Datei ist beschädigt und wurde gelöscht. Versuch es noch einmal."); }
            fs::rename(teil, ziel, e); if (e) return setze(Stand::Fehler, L"Speichern hat nicht geklappt."); vorher += d.groesse;
            if (zip) { stand_ = Stand::Packt; if (geaendert) geaendert(); const bool ok = entpacke(ziel); fs::remove(ziel, e); if (!ok) return setze(Stand::Fehler, L"Entpacken hat nicht geklappt. Blockiert dein Virenschutz die Datei?"); stand_ = Stand::Laedt; }
        }
        pruefe(); if (da()) setze(Stand::Da, L""); else setze(Stand::Fehler, L"Es fehlt noch eine Datei. Versuch es noch einmal.");
    }
    bool entpacke(const fs::path& zip) { // tar.exe gehoert zu Windows
        const auto neu = ordner_ / L"llama.neu", ziel = ordner_ / L"llama"; std::error_code e; fs::remove_all(neu, e); fs::create_directories(neu, e); wchar_t w[MAX_PATH]; GetSystemDirectoryW(w, MAX_PATH);
        std::wstring z = L"\"" + std::wstring(w) + L"\\tar.exe\" -xf \"" + zip.wstring() + L"\" -C \"" + neu.wstring() + L"\""; STARTUPINFOW s{ sizeof s }; PROCESS_INFORMATION p{}; if (!CreateProcessW(nullptr, z.data(), nullptr, nullptr, FALSE, CREATE_NO_WINDOW, nullptr, nullptr, &s, &p)) return false;
        WaitForSingleObject(p.hProcess, 120000); DWORD c = 1; GetExitCodeProcess(p.hProcess, &c); CloseHandle(p.hProcess); CloseHandle(p.hThread); if (c || !fs::exists(neu / L"llama-server.exe", e)) return false; fs::remove_all(ziel, e); fs::rename(neu, ziel, e); return fs::exists(exe(), e);
    }
    // ---- Rechnen ----
    // Freier Speicher der groessten Grafikkarte. Ist es zu wenig, rechnet der Prozessor, damit GMod nicht ruckelt.
    static uint64_t freieGrafik() {
        ComPtr<IDXGIFactory1> f; if (FAILED(CreateDXGIFactory1(IID_PPV_ARGS(&f)))) return 0; uint64_t ganz1 = 0; ComPtr<IDXGIAdapter1> a; for (UINT i = 0; f->EnumAdapters1(i, a.ReleaseAndGetAddressOf()) == S_OK; i++) { DXGI_ADAPTER_DESC1 d; if (SUCCEEDED(a->GetDesc1(&d)) && !(d.Flags & DXGI_ADAPTER_FLAG_SOFTWARE)) ganz1 = std::max<uint64_t>(ganz1, d.DedicatedVideoMemory); }
        uint64_t belegt = 0; PDH_HQUERY q = nullptr; PDH_HCOUNTER c = nullptr; if (PdhOpenQueryW(nullptr, 0, &q)) return 0; bool gut = false;
        if (!PdhAddEnglishCounterW(q, L"\\GPU Adapter Memory(*)\\Dedicated Usage", 0, &c) && !PdhCollectQueryData(q)) { DWORD g = 0, n = 0; if (PdhGetFormattedCounterArrayW(c, PDH_FMT_LARGE, &g, &n, nullptr) == PDH_MORE_DATA) { std::vector<uint8_t> b(g); auto* v = (PDH_FMT_COUNTERVALUE_ITEM_W*)b.data(); if (!PdhGetFormattedCounterArrayW(c, PDH_FMT_LARGE, &g, &n, v)) { gut = true; for (DWORD i = 0; i < n; i++) belegt = std::max<uint64_t>(belegt, v[i].FmtValue.largeValue); } } }
        PdhCloseQuery(q); return gut && ganz1 > belegt ? ganz1 - belegt : 0;
    }
    bool laeuft() const { return prozess_ && WaitForSingleObject(prozess_, 0) == WAIT_TIMEOUT; }
    bool starte() {
        if (laeuft()) return true; beende(); for (int v = 0; v < 2; v++) { const bool gpu = !v && !nurCpu_ && freieGrafik() > 3'200'000'000ull; if (v && !grafik) break; grafik = gpu; if (starteMit(gpu)) return true; beende(); if (halt2()) return false; if (gpu) nurCpu_ = true; } return false;
    }
    bool starteMit(bool gpu) {
        uint8_t z[18]; BCryptGenRandom(nullptr, z, sizeof z, BCRYPT_USE_SYSTEM_PREFERRED_RNG); schluessel_.clear(); for (int i = 0; i < 16; i++) { wchar_t t[3]; swprintf_s(t, L"%02x", z[i]); schluessel_ += t; } port_ = 20000 + (z[16] << 8 | z[17]) % 25000;
        const int kerne = (int)std::thread::hardware_concurrency(), n = std::clamp(kerne / 3, 2, 6); std::wstring b = L"\"" + exe().wstring() + L"\" -m \"" + (ordner_ / quellen[2].name).wstring() + L"\" --mmproj \"" + (ordner_ / quellen[1].name).wstring() + L"\" --host 127.0.0.1 --port " + std::to_wstring(port_) + L" --api-key " + schluessel_ + L" -c 4096 -np 1 --no-webui --threads " + std::to_wstring(n) + (gpu ? L" -ngl 99" : L" -ngl 0 --no-mmproj-offload --device none");
        // Haengt am SCP-RP-Tool: Endet es, endet auch die KI, sogar bei einem Absturz.
        job_ = CreateJobObjectW(nullptr, nullptr); JOBOBJECT_EXTENDED_LIMIT_INFORMATION i{}; i.BasicLimitInformation.LimitFlags = JOB_OBJECT_LIMIT_KILL_ON_JOB_CLOSE; if (!job_ || !SetInformationJobObject(job_, JobObjectExtendedLimitInformation, &i, sizeof i)) return false;
        STARTUPINFOW s{ sizeof s }; PROCESS_INFORMATION p{}; if (!CreateProcessW(exe().c_str(), b.data(), nullptr, nullptr, FALSE, CREATE_NO_WINDOW | CREATE_SUSPENDED | BELOW_NORMAL_PRIORITY_CLASS, nullptr, (ordner_ / L"llama").c_str(), &s, &p)) return false;
        prozess_ = p.hProcess; const bool dran = AssignProcessToJobObject(job_, p.hProcess); if (dran) ResumeThread(p.hThread); else TerminateProcess(p.hProcess, 1); CloseHandle(p.hThread); if (!dran) return false;
        for (int t = 0; t < 600 && laeuft() && !halt2(); t++) { std::string a; if (hole(L"/health", nullptr, a, 2000) == 200) return true; Sleep(100); } return false;
    }
    int hole(const wchar_t* weg, const std::string* rumpf, std::string& aus, int ms) {
        HINTERNET s = neueSitzung(true); if (!s) return 0; WinHttpSetTimeouts(s, 2000, 2000, ms, ms); int st = 0;
        if (HINTERNET c = WinHttpConnect(s, L"127.0.0.1", (INTERNET_PORT)port_, 0)) { if (HINTERNET r = WinHttpOpenRequest(c, rumpf ? L"POST" : L"GET", weg, nullptr, WINHTTP_NO_REFERER, WINHTTP_DEFAULT_ACCEPT_TYPES, 0)) {
            const std::wstring k = L"Authorization: Bearer " + schluessel_ + L"\r\nContent-Type: application/json"; const DWORD n = rumpf ? (DWORD)rumpf->size() : 0;
            if (WinHttpSendRequest(r, k.c_str(), (DWORD)-1, rumpf ? (LPVOID)rumpf->data() : nullptr, n, n, 0) && WinHttpReceiveResponse(r, nullptr)) { DWORD code = 0, g = sizeof code; WinHttpQueryHeaders(r, WINHTTP_QUERY_STATUS_CODE | WINHTTP_QUERY_FLAG_NUMBER, nullptr, &code, &g, nullptr); char b[8192]; DWORD m = 0; bool ok = true; while ((ok = WinHttpReadData(r, b, sizeof b, &m)) && m && aus.size() < 2'000'000) aus.append(b, m); if (ok) st = (int)code; }
            WinHttpCloseHandle(r); } WinHttpCloseHandle(c); } schliesse(); return st;
    }
    bool frageEins(const std::string& bild, const std::wstring& text, std::wstring& aus, double& p) {
        const std::string j = "{\"temperature\":0,\"max_tokens\":24,\"logprobs\":true,\"top_logprobs\":1,\"messages\":[{\"role\":\"user\",\"content\":[{\"type\":\"image_url\",\"image_url\":{\"url\":\"data:image/jpeg;base64," + bild + "\"}},{\"type\":\"text\",\"text\":" + json(text) + "}]}]}"; std::string a; if (hole(L"/v1/chat/completions", &j, a, 180000) != 200) return false;
        try { using namespace winrt::Windows::Data::Json; auto o = JsonObject::Parse(winrt::to_hstring(a)).GetNamedArray(L"choices").GetObjectAt(0); aus = trim(std::wstring(o.GetNamedObject(L"message").GetNamedString(L"content"))); std::replace(aus.begin(), aus.end(), L'\n', L'/'); double k = 0; for (auto q : o.GetNamedObject(L"logprobs").GetNamedArray(L"content")) k = std::min(k, q.GetObject().GetNamedNumber(L"logprob")); p = std::exp(k); return true; } catch (const winrt::hresult_error&) { return false; }
    }
    bool frageBeide(const JpegB& j, const std::vector<std::wstring>& namen, Antwort& a) {
        const auto t = GetTickCount64(); const auto b = base64(j); std::wstring l; for (auto& n : namen) l += (l.empty() ? L"" : L", ") + n;
        if (!frageEins(b, L"Steht auf dem Bild der Name von einem dieser Items? " + l + L". Er steht auf einem blauen Schild, als weiße Überschrift über \"zum Aufheben\" oder im grauen Kasten unten rechts. Antworte nur mit einem Namen, den du auf dem Bild wirklich lesen kannst. Sonst antworte \"kein Name zu sehen\".", a.liste, a.pListe)) return false;
        if (!frageEins(b, L"Lies den Namen vom Item ab. Er steht auf dem blauen Schild, als weiße Überschrift über \"zum Aufheben\" oder im grauen Kasten unten rechts. Antworte nur mit dem Text, der da steht. Ist nichts davon im Bild, antworte \"nichts\".", a.frei, a.pFrei)) return false; sekunden = (GetTickCount64() - t) / 1000.; return true;
    }
    void lauf() {
        winrt::init_apartment(winrt::apartment_type::multi_threaded); SetThreadPriority(GetCurrentThread(), THREAD_PRIORITY_BELOW_NORMAL);
        for (;;) {
            Frage f; bool weg = false, ruhe = false;
            { std::unique_lock l(m_); auto was = [this] { return ende_ || weg_ || !offen_.empty(); }; if (prozess_) ruhe = !cv_.wait_for(l, std::chrono::milliseconds(ruheMs), was); else cv_.wait(l, was); if (ende_) break; weg = weg_; if (!weg && !ruhe) { f = std::move(offen_.front()); offen_.pop_front(); arbeitet_ = 1; } }
            if (ruhe) { beende(); continue; } // gibt den Speicher wieder frei
            if (weg) { beende(); std::error_code e; for (size_t i = 1; i < quellen.size(); i++) fs::remove(ordner_ / quellen[i].name, e); fs::remove_all(ordner_ / L"llama", e); fs::remove(ordner_, e); { std::lock_guard l(m_); weg_ = false; } setze(Stand::Fehlt, L""); continue; }
            fragen++; unklar.clear(); const auto v = sieh(f); f.gelesen = unklar; { std::lock_guard l(m_); arbeitet_ = 0; if (ende_) break; if (weg_) continue; fehler_ = laeuft() ? L"" : L"Die KI ließ sich nicht starten. Vielleicht blockiert sie dein Virenschutz."; }
            const auto n = stimmeAb(v); if (!n.empty()) treffer++; if (antwort) antwort(f, n); if (geaendert) geaendert();
        }
        beende(); winrt::uninit_apartment();
    }
};
}
