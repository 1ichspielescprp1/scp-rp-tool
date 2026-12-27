// Platzhalter: diese Fassung hat keine KI im Internet. Nichts in diesem Programm geht dann ins Internet.
#pragma once
#include "lesen.h"
#include <condition_variable>
#include <deque>
#include <winrt/Windows.Data.Json.h>
using Jpeg = std::vector<uint8_t>;
inline Jpeg alsJpeg(const Bild&, float = 0) { return {}; }
inline std::string jsonText(const std::wstring& w) {
    std::string r = "\""; for (unsigned char c : utf8(w)) { if (c == '"' || c == '\\') { r += '\\'; r += (char)c; } else if (c < 32) { char b[8]; sprintf_s(b, "\\u%04x", c); r += b; } else r += (char)c; } return r + "\"";
}
struct Tresor { static std::string lies() { return {}; } static void loesche() {} };
struct KiFrage { Zeit id = 0, zeit = 0; std::wstring ort, vermutung; bool verpasst = false; std::optional<Ort3> pos; std::optional<Strahl> blick; std::vector<Jpeg> bilder; std::vector<std::wstring> namen; };
struct KiAntwort { bool gut = false; Erg erg = Erg::Unklar; std::wstring item; bool waffe = false; int sicher = 0; double cent = 0; std::wstring fehler; };
class Ki {
public:
    std::function<void(const KiFrage&, const KiAntwort&)> antwort; std::function<void()> geaendert; std::atomic<int> wahl = 0;
    void start(std::string) {} void setze(std::string) {} void stopp() {} void frage(KiFrage) {} bool da() { return false; }
};
