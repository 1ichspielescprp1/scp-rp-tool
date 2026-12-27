// Discord-Webhook: schickt Meldungen in einen Channel. Ist kein Link eingetragen, passiert hier nichts.
// Der Link liegt in der Windows-Anmeldeinformationsverwaltung und nicht im Ordner. Wer ihn hat, kann in den Channel schreiben.
#pragma once
#include "lokal.h"
#include <wincred.h>
#pragma comment(lib, "advapi32.lib")

namespace discord {
enum Art { Fund, Muell, Nichts, FundBild, Spiel, Server, Tool, Beruf, Leben_, SuchTimer, BreachT, Nlr, CodeT, Navi, Wege, Arten };
struct Meldung { std::wstring titel, text; uint32_t farbe = 0; Zeit t = 0; JpegB bild; };
struct Ziel { std::wstring rechner, pfad; };
inline std::optional<Ziel> lies(std::string s) { // nur echte Webhook-Adressen von Discord
    static const std::regex re("^https://((?:ptb\\.|canary\\.)?discord(?:app)?\\.com)(/api/(?:v\\d+/)?webhooks/\\d{15,22}/[A-Za-z0-9_-]{40,120})/?$"); std::smatch m; if (s.size() > 300 || !std::regex_match(s, m, re)) return {}; return Ziel{ weit(m[1]), weit(m[2]) };
}
struct Ablage {
    static constexpr const wchar_t* name = L"SCP-RP-Tool/Discord";
    static std::string lies() { CREDENTIALW* c = nullptr; std::string s; if (CredReadW(name, CRED_TYPE_GENERIC, 0, &c)) { s.assign((char*)c->CredentialBlob, c->CredentialBlobSize); CredFree(c); } return s; }
    static bool schreibe(const std::string& s) { CREDENTIALW c{}; c.Type = CRED_TYPE_GENERIC; c.TargetName = (LPWSTR)name; c.CredentialBlob = (LPBYTE)s.data(); c.CredentialBlobSize = (DWORD)s.size(); c.Persist = CRED_PERSIST_LOCAL_MACHINE; return CredWriteW(&c, 0) != 0; }
    static void loesche() { CredDeleteW(name, CRED_TYPE_GENERIC, 0); }
};
inline std::string zeit(Zeit t) { const std::time_t s = (std::time_t)(t / 1000); std::tm g{}; gmtime_s(&g, &s); char b[32]; strftime(b, sizeof b, "%Y-%m-%dT%H:%M:%SZ", &g); return b; }
inline std::string rumpf(const Meldung& m) {
    std::string j = "{\"username\":\"scp-logs\",\"allowed_mentions\":{\"parse\":[]},\"embeds\":[{\"title\":" + lokal::json(m.titel.substr(0, 200)) + ",\"color\":" + std::to_string(m.farbe); if (!m.text.empty()) j += ",\"description\":" + lokal::json(m.text.substr(0, 1500));
    if (m.t) j += ",\"timestamp\":\"" + zeit(m.t) + "\""; if (!m.bild.empty()) j += ",\"image\":{\"url\":\"attachment://fund.jpg\"}"; return j + "}]}";
}

class Bote {
public:
    enum class Lage { Aus, Prueft, Bereit, Fehler };
    std::function<void()> geaendert; std::vector<uint8_t> icon; std::atomic<int> gesendet = 0;
    std::wstring rechner; int tor = 443; bool sicher = true; // nur der Test stellt das um
    void start(const std::string& link) { setze(link, false); if (!th_.joinable()) th_ = std::thread([this] { lauf(); }); }
    // neu = eben eingefuegt: Name und Bild vom Webhook setzen
    bool setze(const std::string& link, bool neu) { auto z = lies(link); { std::lock_guard l(m_); ziel_ = z; offen_.clear(); richte_ = z && neu; lage_ = !z ? Lage::Aus : neu ? Lage::Prueft : Lage::Bereit; fehler_.clear(); } cv_.notify_all(); return z.has_value(); }
    bool da() { std::lock_guard l(m_); return ziel_.has_value() && !tot_; }
    std::pair<Lage, std::wstring> lage() { std::lock_guard l(m_); return { lage_, fehler_ }; }
    void sende(Meldung m) { { std::lock_guard l(m_); if (!ziel_ || lage_ == Lage::Fehler && hin_) return; if (!m.t) m.t = Buch::jetzt(); offen_.push_back(std::move(m)); while (offen_.size() > 100) offen_.pop_front(); } cv_.notify_all(); }
    // Was noch wartet, darf beim Beenden kurz raus.
    void stopp(int ms = 2500) { if (!th_.joinable()) return; { std::unique_lock l(m_); cv2_.wait_for(l, std::chrono::milliseconds(ms), [this] { return (offen_.empty() && !arbeitet_) || !ziel_ || wartet_; }); ende_ = tot_ = true; } cv_.notify_all(); { std::lock_guard l(nm_); if (sitzung_) { WinHttpCloseHandle(sitzung_); sitzung_ = nullptr; } } th_.join(); }
    ~Bote() { stopp(0); }
private:
    std::thread th_; std::mutex m_, nm_; std::condition_variable cv_, cv2_; std::deque<Meldung> offen_; std::optional<Ziel> ziel_; bool ende_ = false, tot_ = false, richte_ = false, arbeitet_ = false, wartet_ = false, hin_ = false; Lage lage_ = Lage::Aus; std::wstring fehler_; HINTERNET sitzung_ = nullptr;
    struct Http { int status = 0; std::string text; double warte = 0; };
    Http schicke(const Ziel& z, const wchar_t* art, const wchar_t* frage, const std::string& b, const std::wstring& typ) {
        Http h; HINTERNET s; { std::lock_guard l(nm_); s = sitzung_; } if (!s) return h; HINTERNET c = WinHttpConnect(s, rechner.empty() ? z.rechner.c_str() : rechner.c_str(), (INTERNET_PORT)tor, 0); if (!c) return h;
        if (HINTERNET r = WinHttpOpenRequest(c, art, (z.pfad + frage).c_str(), nullptr, WINHTTP_NO_REFERER, WINHTTP_DEFAULT_ACCEPT_TYPES, sicher ? WINHTTP_FLAG_SECURE : 0)) {
            DWORD nie = WINHTTP_OPTION_REDIRECT_POLICY_NEVER; WinHttpSetOption(r, WINHTTP_OPTION_REDIRECT_POLICY, &nie, sizeof nie); const std::wstring k = L"Content-Type: " + typ;
            if (WinHttpSendRequest(r, k.c_str(), (DWORD)-1, (LPVOID)b.data(), (DWORD)b.size(), (DWORD)b.size(), 0) && WinHttpReceiveResponse(r, nullptr)) {
                DWORD st = 0, g = sizeof st; WinHttpQueryHeaders(r, WINHTTP_QUERY_STATUS_CODE | WINHTTP_QUERY_FLAG_NUMBER, nullptr, &st, &g, nullptr); wchar_t w[32]{}; g = sizeof w; if (WinHttpQueryHeaders(r, WINHTTP_QUERY_RETRY_AFTER, nullptr, w, &g, nullptr)) h.warte = _wtof(w);
                char p[4096]; DWORD n = 0; while (WinHttpReadData(r, p, sizeof p, &n) && n && h.text.size() < 100'000) h.text.append(p, n); h.status = (int)st; }
            WinHttpCloseHandle(r); }
        WinHttpCloseHandle(c); return h;
    }
    bool pause(double s) { std::unique_lock l(m_); wartet_ = true; cv2_.notify_all(); cv_.wait_for(l, std::chrono::milliseconds((int)(s * 1000)), [this] { return ende_ || richte_ || !ziel_; }); wartet_ = false; return !ende_ && !richte_ && ziel_; }
    void melde(Lage l, std::wstring f, bool hin = false) { { std::lock_guard g(m_); if (!ziel_) return; lage_ = l; fehler_ = std::move(f); hin_ = hin; if (hin) offen_.clear(); } if (geaendert) geaendert(); }
    // true = erledigt oder aufgegeben
    void versuche(const std::function<Http()>& f) {
        for (int v = 0; v < 4; v++) {
            auto h = f(); if (h.status >= 200 && h.status < 300) { gesendet++; melde(Lage::Bereit, L""); return; }
            if (h.status == 401 || h.status == 403 || h.status == 404) return melde(Lage::Fehler, L"Den Webhook gibt es nicht mehr. Erstell in Discord einen neuen und füg den Link noch einmal ein.", true);
            if (h.status == 429) { if (!pause(std::clamp(h.warte, 1., 60.))) return; v = std::min(v, 1); continue; }
            if (h.status >= 400 && h.status < 500) return melde(Lage::Fehler, L"Discord hat eine Meldung nicht angenommen (" + std::to_wstring(h.status) + L").");
            melde(Lage::Fehler, L"Gerade keine Verbindung zu Discord."); if (v < 3 && !pause(2 << v)) return;
        }
    }
    void lauf() {
        { std::lock_guard l(nm_); sitzung_ = WinHttpOpen(L"SCP-RP-Tool", WINHTTP_ACCESS_TYPE_AUTOMATIC_PROXY, WINHTTP_NO_PROXY_NAME, WINHTTP_NO_PROXY_BYPASS, 0); if (sitzung_) WinHttpSetTimeouts(sitzung_, 8000, 8000, 15000, 15000); }
        for (;;) {
            Meldung m; Ziel z; bool r = false; { std::unique_lock l(m_); arbeitet_ = false; cv2_.notify_all(); cv_.wait(l, [this] { return ende_ || (ziel_ && (richte_ || !offen_.empty())); }); if (ende_) break; z = *ziel_; r = richte_; richte_ = false; if (!r) { m = std::move(offen_.front()); offen_.pop_front(); } arbeitet_ = true; }
            if (r) { const auto b = "{\"name\":\"scp-logs\",\"avatar\":\"data:image/png;base64," + lokal::base64(icon) + "\"}"; versuche([&] { return schicke(z, L"PATCH", L"", b, L"application/json"); }); continue; }
            const auto j = rumpf(m); if (m.bild.empty()) { versuche([&] { return schicke(z, L"POST", L"?wait=true", j, L"application/json"); }); continue; }
            const std::string g = "scprptool7f3a91c2"; std::string b = "--" + g + "\r\nContent-Disposition: form-data; name=\"payload_json\"\r\nContent-Type: application/json\r\n\r\n" + j + "\r\n--" + g + "\r\nContent-Disposition: form-data; name=\"files[0]\"; filename=\"fund.jpg\"\r\nContent-Type: image/jpeg\r\n\r\n"; b.append((const char*)m.bild.data(), m.bild.size()); b += "\r\n--" + g + "--\r\n";
            versuche([&] { return schicke(z, L"POST", L"?wait=true", b, L"multipart/form-data; boundary=" + weit(g)); });
        }
        std::lock_guard l(nm_); if (sitzung_) { WinHttpCloseHandle(sitzung_); sitzung_ = nullptr; }
    }
};
}
