// SCP-RP-Tool: Fenster und Bedienung. Zeichnet alles selbst mit Direct2D.
#include "leistung.h"
#include "netz_aus.h"
#include "lesen.h"
#include "navi.h"
#include "wunsch.h"
#include "eingang.h"
#include "fotohell.h"
#include "orte.h"
#include "korrektur.h"
#include "version.h"
#include "ladebild.h"
#include "update.h"
#include "ki_aus.h"
#include "discord.h"
#include "gelernt.h"
#include "karotte.h"
#include "spick.h"
#include "album.h"
#include "verbindung.h"
#include "glas.h"
#include "schrank.h"
#include "umzug.h"
#include "spielstart.h"
#include "teilen.h"
#include "gesehen.h"
#include "waffen.h"
#include "drucker.h"
#include "geld.h"
#include <appmodel.h>
#include <csignal>
#include <shobjidl.h>
#include "raum3d.h"
#include "gpu3d.h"
#include "klang.h"
#include <d2d1.h>
#include <dwmapi.h>
#include <dwrite.h>
#include <future>
#include <list>
#include <random>
#include <shellapi.h>
#include <windowsx.h>
#include <mmsystem.h>
#include <shlobj.h>
#include <shellscalingapi.h>
#include <shellapi.h>

constexpr UINT WM_NEU = WM_APP + 1, WM_FENSTER = WM_APP + 2, WM_ORT = WM_APP + 3, WM_UHR = WM_APP + 4, WM_TEILEN = WM_APP + 5, WM_MENUE = WM_APP + 6, WM_ENDE = WM_APP + 7; // WM_ENDE: die andere Exe uebernimmt

#include "stil.h"
#include "frost.h"
#include "faden.h"
#include "menue.h"
static UINT ausTon(int grad) { // Farbton 0 bis 359 bei fester Kraft und Helligkeit
    float h = grad / 60.f, x = 1 - std::abs(std::fmod(h, 2.f) - 1), r = 0, g = 0, b = 0;
    if (h < 1) { r = 1; g = x; } else if (h < 2) { r = x; g = 1; } else if (h < 3) { g = 1; b = x; } else if (h < 4) { g = x; b = 1; } else if (h < 5) { r = x; b = 1; } else { r = 1; b = x; }
    auto k = [](float v) { return (UINT)std::lround((.22f + v * .70f) * 255); }; return k(r) << 16 | k(g) << 8 | k(b);
}

// Alles, was man in den Einstellungen drehen kann. Zahlen, damit es einfach zu speichern ist.
struct Optionen {
    int look = AkzentGelb, ton = -1, hell = 2, ruhe = 0, stil = 2, groesse = 100, deck = 100, schrift = 0;             // Design
    int drei = 1, punkt = 100, muell = 1, folgen = 1, schilder = 1, zonen = 0, tueren = 1, wand = 170; // Karte
    int ecke = 0, kleb = 30, tray = 0, fotos = 3, laut = 100, clips = 1;                  // Fenster festkleben (vorne = 2), Speicher
    int start = 2, vorne = 0, klang = 1, licht = 1, taste = 'Z';                // Beim Spielen
    int ki = 2, kimodell = 0, kitag = 0, kizahl = 0, kikosten = 0;             // KI-Hilfe: 0 aus, 1 nur unklare, 2 jeder Fund. Kosten von heute in hundertstel Cent
    int timer = 1, tart = 0, tziel = 5, tton = 0, tname = 1, tliste = 3, tstelle = 1, theute = 0, tuhr = 0, tgroesse = 100, tgrund = 80, tfarbe = 0, tfton = 200, tx = 12, ty = 350, tnur = 1; // Such-Timer, Platz in Tausendstel
    int breach = 1, bart = 0, bmin = 45, andere = 1, agroesse = 100, ax = 988, ay = 170, wegweiser = 1, wtimer = 1, codeab = 0, wfaden = 1, wfgroesse = 130, wfeigen = 0, wfton = 145, wfx = 500, wfy = 55, wmgroesse = 100, wmx = 992, wmy = 500, bton = 1, bgroesse = 100, bx = 12, by = 170; // Breach-Timer: 0 = Countdown, 1 = Zeit im Job
    int leist = 1, lwas = 3, lfolge = 12345, lart = 0, lname = 0, lgroesse = 100, lluft = 18, lschrift = 0, ldick = 1, lfarbe = 0, lfton = 145, lnfarbe = 0, lnton = 200, lgrund = 70, lecken = 12, lrahmen = 0, lkurve = 0, lnur = 1, lx = 12, ly = 12; // FPS und Ping
    int stream = 0; // Felder ueber GMod auch beim Bildschirm-Teilen zeigen
    int updates = 1; // Auto-Update, nur in der Fassung zum Weitergeben
    int im = 1, imfest = 0, imtaste = VK_PRIOR, imfrage = 1, imschrift = 100, imkarte = 1, imtimer = 1, imweg = 1, imspind = 1, immuell = 1; // Menue im Spiel
    int korrektur = 1; // Autokorrektur beim Tippen
    int nurserver = 1, mapan = 1; // Anzeigen nur, solange man verbunden ist; den Server nach der Map fragen
    int lokal = 1, dc = ((1 << discord::Arten) - 1) & ~(1 << discord::FundBild); // KI auf dem eigenen PC, was an Discord geht (ein Bit je Art)
    int livepos = 1; // Position, Wege und Bereiche live zeigen
    int beruf = 1; // nur als D-Klasse mitzaehlen
    int cuhr = 1, cgroesse = 100, cx = 500, cy = 860, dcwann = 0, album = 1, stichtag = 0, layout = L_D1, design = 0, sprache = 0; // Code-Uhr ueber GMod. Discord: 0 sofort, 1 nur der Bericht nach der Runde, 2 beides
    int vip = 0, vipspiel = 0, wziel = 0, wdruck = 0, dlv = 1, dexp = 0, dpass = 1, dleer = 1, ddauer = 1, dziel = 0, geldan = 1, ggroesse = 100, gx = 12, gy = 420, gspieler = 60, gsteht = 1, gdruck = 1; // Aufsatz-Rechner: VIP, im Spiel abgelesen, wonach gesucht wird
    int nlr = 1, nlrmin = 10, nlrton = 0, nlrover = 0, position = 1, linie = 1, tmit = 1;                                               // cl_showpos beim GMod-Start, Weg auf der Karte
    template <class G> void jede(G g) {
        g(L"sprache", sprache, 0, 2); g(L"timer", timer, 0, 1); g(L"tart", tart, 0, 1); g(L"tziel", tziel, 0, 60); g(L"tton", tton, 0, 1); g(L"tname", tname, 0, 1); g(L"tliste", tliste, 0, 5); g(L"tstelle", tstelle, 0, 1); g(L"theute", theute, 0, 1); g(L"tuhr", tuhr, 0, 1); g(L"tgroesse", tgroesse, 60, 250); g(L"tgrund", tgrund, 0, 100); g(L"tfarbe", tfarbe, 0, 2); g(L"tfton", tfton, 0, 359); g(L"tx", tx, 0, 1000); g(L"ty", ty, 0, 1000); g(L"tnur", tnur, 0, 1);
        g(L"leist", leist, 0, 1); g(L"lwas", lwas, 0, 31); g(L"lfolge", lfolge, 12345, 54321); g(L"lart", lart, 0, 2); g(L"lname", lname, 0, 2); g(L"lgroesse", lgroesse, 50, 300); g(L"lluft", lluft, 0, 40); g(L"lschrift", lschrift, 0, 12); g(L"ldick", ldick, 0, 2); g(L"lfarbe", lfarbe, 0, 3); g(L"lfton", lfton, 0, 359); g(L"lnfarbe", lnfarbe, 0, 2); g(L"lnton", lnton, 0, 359); g(L"lgrund", lgrund, 0, 100); g(L"lecken", lecken, 0, 30); g(L"lrahmen", lrahmen, 0, 1); g(L"lkurve", lkurve, 0, 1); g(L"lnur", lnur, 0, 1); g(L"lx", lx, 0, 1000); g(L"ly", ly, 0, 1000);
        g(L"vip", vip, 0, 1); g(L"vipspiel", vipspiel, 0, 1); g(L"wziel", wziel, 0, 4); g(L"wdruck", wdruck, 0, 1); g(L"dlv", dlv, 1, 6); g(L"dexp", dexp, 0, 95); g(L"dpass", dpass, 0, 1); g(L"dleer", dleer, 0, 3); g(L"ddauer", ddauer, 0, 2); g(L"dziel", dziel, 0, 1); g(L"geldan", geldan, 0, 1); g(L"ggroesse", ggroesse, 60, 250); g(L"gx", gx, 0, 1000); g(L"gy", gy, 0, 1000); g(L"gspieler", gspieler, 10, 120); g(L"gsteht", gsteht, 0, 2); g(L"gdruck", gdruck, 0, 1); g(L"tmit", tmit, 0, 1); g(L"korrektur", korrektur, 0, 1); g(L"nurserver", nurserver, 0, 1); g(L"mapan", mapan, 0, 1); g(L"lokal", lokal, 0, 1); g(L"dc", dc, 0, (1 << discord::Arten) - 1); g(L"stream", stream, 0, 1); g(L"livepos", livepos, 0, 1); g(L"breach", breach, 0, 1); g(L"bart", bart, 0, 1); g(L"bab", bmin, 1, 120); g(L"andere", andere, 0, 1); g(L"agroesse", agroesse, 60, 250); g(L"ax", ax, 0, 1000); g(L"ay", ay, 0, 1000); g(L"wegweiser", wegweiser, 0, 1); g(L"wtimer", wtimer, 0, 1); g(L"codeab", codeab, 0, 1); g(L"wfaden", wfaden, 0, 2); g(L"wfeigen", wfeigen, 0, 1); g(L"wfton", wfton, 0, 359); g(L"wfgroesse", wfgroesse, 60, 200); g(L"wfx", wfx, 0, 1000); g(L"wfy", wfy, 0, 1000); g(L"wmgroesse", wmgroesse, 60, 200); g(L"wmx", wmx, 0, 1000); g(L"wmy", wmy, 0, 1000); g(L"bton", bton, 0, 1); g(L"bgroesse", bgroesse, 60, 250); g(L"bx", bx, 0, 1000); g(L"by", by, 0, 1000); g(L"nlr", nlr, 0, 1); g(L"nlrmin", nlrmin, 1, 60); g(L"nlrton", nlrton, 0, 1); g(L"nlrover", nlrover, 0, 1); g(L"position", position, 0, 1); g(L"linie", linie, 0, 1);
        g(L"updates", updates, 0, 1); g(L"im", im, 0, 1); g(L"imfest", imfest, 0, 1); g(L"imtaste", imtaste, VK_PRIOR, VK_F12); g(L"imfrage", imfrage, 0, 1); g(L"imschrift", imschrift, 70, 200); g(L"imkarte", imkarte, 0, 1); g(L"imtimer", imtimer, 0, 1); g(L"imweg", imweg, 0, 1); g(L"imspind", imspind, 0, 1); g(L"immuell", immuell, 0, 1);
        g(L"cuhr", cuhr, 0, 1); g(L"cgroesse", cgroesse, 60, 250); g(L"cx", cx, 0, 1000); g(L"cy", cy, 0, 1000); g(L"dcwann", dcwann, 0, 2); g(L"album", album, 0, 1); g(L"layout", layout, 0, Layouts - 1); g(L"design", design, 0, 1); g(L"stichtag", stichtag, 0, 99999999);
        g(L"look", look, 0, (int)std::size(akzente) - 1); g(L"hell", hell, 0, 2); g(L"ruhe", ruhe, 0, 1); g(L"stil", stil, 0, 9); g(L"beruf", beruf, 0, 1); g(L"ton", ton, -1, 359); g(L"groesse", groesse, 80, 120); g(L"deck", deck, 40, 100); g(L"schrift", schrift, 0, 2);
        g(L"drei", drei, 0, 1); g(L"punkt", punkt, 50, 175); g(L"muell", muell, 0, 1); g(L"folgt", folgen, 0, 1); g(L"zonen", zonen, 0, 1); g(L"tueren", tueren, 0, 1); g(L"wand", wand, 60, 400); g(L"schilder", schilder, 0, 1);
        g(L"start", start, 0, 2); g(L"vorne", vorne, 0, 2); g(L"ecke", ecke, 0, 3); g(L"kleb", kleb, 20, 45); g(L"tray", tray, 0, 1); g(L"fotos", fotos, 0, 3); g(L"clips", clips, 0, 2); g(L"laut", laut, 0, 100); g(L"klang", klang, 0, 1); g(L"licht", licht, 0, 1); g(L"taste", taste, '0', VK_F12);
        g(L"ki", ki, 0, 2); g(L"kimodell", kimodell, 0, 1); g(L"kitag", kitag, 0, 99999999); g(L"kizahl", kizahl, 0, 999999); g(L"kikosten", kikosten, 0, 999999999);
    }
    void lies(const std::map<std::wstring, int>& m) { jede([&](const wchar_t* n, int& v, int a, int b) { if (auto i = m.find(n); i != m.end()) v = std::clamp(i->second, a, b); }); if (stil < 2 || (!m.count(L"stil") && !m.empty())) { look = 0; ton = -1; schrift = 0; } stil = 2; } // aus der Zeit vor dem neuen Aussehen
    void merke(std::map<std::wstring, int>& m) { jede([&](const wchar_t* n, int& v, int, int) { m[n] = v; }); }
};
static std::wstring tastenName(int t) { return t >= VK_F1 && t <= VK_F12 ? L"F" + std::to_wstring(t - VK_F1 + 1) : std::wstring(1, (wchar_t)t); }
enum Aus { L_, M_, R_ };
enum class Ansicht { Items, Zonen, Karte, Werkzeug, Teilen, Suchen, Einst, Navi, Waffen, Spick, Vergleich, Geld };
static std::wstring dauer(long long s) { s = std::max(0LL, s); wchar_t b[40]; if (s < 3600) swprintf_s(b, L"%lld:%02lld", s / 60, s % 60); else swprintf_s(b, L"%lld:%02lld:%02lld", s / 3600, s / 60 % 60, s % 60); return b; }
// Flaechen auf der Karte: gedaempft, damit Gelb weiter nur fuer Funde steht. Jede Zone ist zusaetzlich beschriftet.
static UINT zonenFarbe(const std::wstring& z) {
    static const std::map<std::wstring, UINT> f{ { L"D-Trakt", 0x6E6142 }, { L"LCZ", 0x456270 }, { L"HCZ", 0x74483C }, { L"EZ", 0x4F6846 }, { L"Schießstand", 0x65557A }, { L"Red Room", 0x93302C }, { L"Oberfläche", 0x55605E } };
    auto i = f.find(z); return i != f.end() ? i->second : z.empty() ? 0x3B3C36 : 0x6A5866;
}

struct R4 {
    float x, y, w, h;
    bool in(float a, float b) const { return a >= x && a < x + w && b >= y && b < y + h; }
};

static std::wstring prozent(double p) {
    wchar_t b[32]; double v = p * 100;
    swprintf_s(b, v > 0 && v < 10 ? L"%.1f %%" : L"%.0f %%", v);
    for (auto& c : b) if (c == L'.') c = L',';
    return b;
}
static std::wstring z(int n) { return std::to_wstring(n); }

// "aus dem Spind", "aus der Tonne"
static std::wstring ausDem(const std::wstring& ort) {
    static const wchar_t* weiblich[] = { L"tonne", L"box", L"kiste", L"maschine", L"truhe", L"schublade", L"tasche", L"vitrine", L"theke", L"dose", L"schüssel", L"kommode", L"leiche", L"palette" };
    auto k = ort; for (auto& c : k) c = (wchar_t)towlower(c); for (auto* w : weiblich) if (k.size() >= wcslen(w) && k.compare(k.size() - wcslen(w), wcslen(w), w) == 0) return L"aus der " + ort;
    return L"aus dem " + ort;
}
static double uhr() { LARGE_INTEGER t, f; QueryPerformanceCounter(&t); QueryPerformanceFrequency(&f); return (double)t.QuadPart / f.QuadPart; }

class App {
public:
    HWND hwnd = nullptr;
    Buch buch;
    Mitleser leser;
    std::mutex sperre;                   // schuetzt buch
    Schraenke schraenke;                 // wo die durchsuchbaren Sachen stehen
    Ki ki; lokal::Ki lokalKi; discord::Bote bote; std::map<Zeit, Zeit> dcWartet; std::set<Zeit> lokalFragt; std::wstring dcHinweis; bool lokalWeg = false, lernWeg = false; std::set<Zeit> vonHandId, sicherId; std::wstring kiHinweis; bool filmNeu = false; // selbst eingetragen, sicher gelesen
    static constexpr int kiGrenze = 300; // Anfragen am Tag, falls einmal etwas schiefgeht
    std::wstring filter, filterZone;     // leer = alle
    Ansicht ansicht = Ansicht::Karte; bool nurWaffen = false;
    Kartenwahl karten; std::optional<Ort3> hier; // hier = letzte gelesene Position
    float zoom = .17f, kx = 0, ky = 0; // Kartenausschnitt
    // Selbst bewegt? Dann bleibt die Kamera, wo sie ist, bis "Zu mir" oder bis man im Spiel weiterlaeuft.
    bool hand = false; double handZeit = 0; std::optional<Ort3> handOrt; bool folgt() const { return opt.folgen && !hand; }
    bool gang = false; double gx = 0, gy = 0, gz = 0, gBoden = 0, gHoch = 0, gGier = 0, gNeig = 0; // Rundgang auf Augenhoehe
    std::set<int> tasten; double tastenZeit = 0;
    std::shared_ptr<Gpu3D> gpu; std::wstring gpuKarte, modellFehler; std::atomic<int> modellStand = -1; // Prozent, -1 = nichts zu tun
    bool drei = true; double gier = -.5, neig = .95; bool dreht = false; // 3D-Ansicht: Drehung und Neigung
    double cx = 0, cy = 0, cz = 0, letzte = 0, schwenk = -10; bool kameraDa = false, faehrt = false, still = false; std::wstring letzteZone; // Kamera gleitet hinterher. still = Vorschau
    std::optional<float> ebeneHand; float ebeneBei = 0;                                 // von Hand gewaehlte Ebene
    struct Moment { Zeit id = 0; double t = -100; std::optional<Ort3> pos; } moment;    // der letzte Fund, leuchtet auf der Karte
    bool zonenAuf = false; int groesseNeu = 0;
    R4 kartenFeld{ 0, 0, 0, 0 };
    Zeit wahl = 0;                       // Eintrag im rechten Feld
    std::optional<Suche> geloescht;
    int fokus = 0;                       // 1 = Item, 2 = Ort, 3 = Zone, 4 = Name beim Teilen, 5 = neuer eigener Ort, 6 = eigenen Ort umbenennen, 7 = Rang suchen, 8 = Verlauf durchsuchen, 9 = Ort suchen (Navi), 10 = Item suchen (Chancen), 11 = Wunsch-Item suchen
    std::wstring eingabe[12]; int suchArt = 0; std::wstring suchVor_, suchVor2_; // suchArt: 0 = alle, 1 = nur Funde, 2 = nur offene Fragen
    float rollOrte = 0, rollItems = 0, rollLog = 0;
    float mx = -1, my = -1, B = 1120, H = 740;
    bool oben = false, demo = false;
    Optionen opt; bool wartetTaste = false, sicherFrage = false; std::wstring tasteFehler;
    float skala = 1; static constexpr float seiteB = S::leiste;
    std::function<bool(int)> setzeTaste; // meldet die Taste bei Windows an
    Status st;

    void init() {
        D2D1CreateFactory(D2D1_FACTORY_TYPE_SINGLE_THREADED, d2_.GetAddressOf());
        DWriteCreateFactory(DWRITE_FACTORY_TYPE_SHARED, __uuidof(IDWriteFactory), (IUnknown**)dw_.GetAddressOf());
    }

    // In einem eigenen Faden: ShellExecute verarbeitet nebenbei Nachrichten, und beim Klick ist die Sperre noch zu. Das hat am 22.12. zum Absturz gefuehrt.
    static void oeffne(const std::wstring& was, const std::wstring& dazu = L"") { if (!stumm) std::thread([was, dazu] { if (SUCCEEDED(CoInitializeEx(nullptr, COINIT_APARTMENTTHREADED | COINIT_DISABLE_OLE1DDE))) { ShellExecuteW(nullptr, L"open", was.c_str(), dazu.empty() ? nullptr : dazu.c_str(), nullptr, SW_SHOWNORMAL); CoUninitialize(); } }).detach(); }
    // ---- Einstellungen ----
    static bool winHell() { DWORD v = 1, n = sizeof v; RegGetValueW(HKEY_CURRENT_USER, L"Software\\Microsoft\\Windows\\CurrentVersion\\Themes\\Personalize", L"AppsUseLightTheme", RRF_RT_REG_DWORD, nullptr, &v, &n); return v != 0; } // "Automatisch" folgt Windows
    bool winBewegt_ = true;
    void farbenAn(bool gelb1 = false) { setzeFarben(opt.hell == 2 ? winHell() : opt.hell == 1, gelb1 ? akzente[AkzentGelb].f : opt.ton < 0 ? akzente[opt.look].f : ausTon(opt.ton), opt.layout == L_D2 ? 2 : 1); }
    void wende() {
        const bool h = opt.hell == 2 ? winHell() : opt.hell == 1; BOOL be = TRUE; SystemParametersInfoW(SPI_GETCLIENTAREAANIMATION, 0, &be, 0); winBewegt_ = be; farbenAn(); sprache::englisch = opt.sprache ? opt.sprache == 2 : !opt.design && !sprache::windowsDeutsch();
        r3_.grund = F::karte; r3Bild_.Reset(); schrift_.clear(); breiten_.clear();
        if (hwnd) {
            SetWindowLongPtrW(hwnd, GWL_EXSTYLE, opt.deck < 100 ? GetWindowLongPtrW(hwnd, GWL_EXSTYLE) | WS_EX_LAYERED : GetWindowLongPtrW(hwnd, GWL_EXSTYLE) & ~WS_EX_LAYERED);
            if (opt.deck < 100) SetLayeredWindowAttributes(hwnd, 0, BYTE(opt.deck * 255 / 100), LWA_ALPHA);
            BOOL dunkel = !h; DwmSetWindowAttribute(hwnd, 20, &dunkel, sizeof dunkel); COLORREF leiste = RGB(F::seite >> 16 & 255, F::seite >> 8 & 255, F::seite & 255); DwmSetWindowAttribute(hwnd, 35, &leiste, sizeof leiste); // Titelleiste wie die Seitenleiste, ab Windows 11
        }
        neuMalen();
    }
    void ladeOptionen() { opt.lies(buch.optionen); if (opt.layout < L_D1) { const int d = opt.design; setzeDesign(L_D1); opt.design = d; } drei = opt.drei; ansicht = klebt() ? Ansicht::Karte : (Ansicht)opt.start; oben = opt.vorne; pruefeBeruf(); wende(); }
    void merkeOptionen() { opt.merke(buch.optionen); sichern(); wende(); }
    void neueTaste(int t) {
        std::lock_guard l(sperre); if (!wartetTaste) return;
        if (t == VK_ESCAPE) { wartetTaste = false; neuMalen(); return; }
        if (!((t >= 'A' && t <= 'Z') || (t >= '0' && t <= '9') || (t >= VK_F1 && t <= VK_F12))) return;
        wartetTaste = false; tasteFehler.clear();
        if (setzeTaste && !setzeTaste(t)) { tasteFehler = L"Strg+Alt+" + tastenName(t) + L" ist schon von einem anderen Programm belegt."; setzeTaste(opt.taste); }
        else { opt.taste = t; merkeOptionen(); }
        neuMalen();
    }
    void zuruecksetzen() { nimmWunsch(L""); const Optionen alt = opt; opt = {}; opt.sprache = sprache::englisch ? 2 : 1; opt.kitag = alt.kitag; opt.kizahl = alt.kizahl; opt.kikosten = alt.kikosten; ki.wahl = 0; drei = opt.drei; if (setzeTaste) setzeTaste(opt.taste); zuMir(); vorneHalten(); tasteFehler.clear(); merkeOptionen(); schreibeStart(); }
    // ---- Fenster: normal, immer vorne oder klein an einer Ecke von GMod festgeklebt ----
    static inline bool nurMenue = false; static inline std::filesystem::path andereExe, eigeneExe; // Ingame-Exe: kein grosses Fenster, nur Menue und Anzeigen ueber dem Spiel
    bool klebt() const { return opt.vorne == 2 && !nurMenue; }
    bool grossAn() const { return ansicht != Ansicht::Karte; }
    bool klein() const { return klebt() && !grossAn(); }
    static HMONITOR spielSchirm() {
        HWND g = gmodFenster(); if (stumm) { struct S { HMONITOR g, r; } s{ MonitorFromWindow(g, MONITOR_DEFAULTTOPRIMARY), nullptr }; EnumDisplayMonitors(nullptr, nullptr, [](HMONITOR m, HDC, LPRECT, LPARAM p) -> BOOL { auto* s = (S*)p; if (m != s->g || !s->r) s->r = m; return TRUE; }, (LPARAM)&s); return s.r; } // die Probe stoert das Spiel nie
        return g ? MonitorFromWindow(g, MONITOR_DEFAULTTOPRIMARY) : MonitorFromPoint({ 0, 0 }, MONITOR_DEFAULTTOPRIMARY); }
    // Der Platz in der Ecke. Mit offenen Einstellungen wird das Fenster gross genug zum Bedienen und danach wieder klein.
    RECT platz(const RECT& m, UINT dp) const {
        const int mw = m.right - m.left, mh = m.bottom - m.top; int w = mw * opt.kleb / 100, h = w * 10 / 16; if (!klein()) { w = std::min<int>(MulDiv(1120, dp, 96), mw); h = std::min<int>(MulDiv(780, dp, 96), mh); }
        const int x = opt.ecke & 1 ? m.right - w : m.left, y = opt.ecke & 2 ? m.bottom - h : m.top; return { x, y, x + w, y + h };
    }
    void vorneHalten() { if (hwnd) PostMessageW(hwnd, WM_FENSTER, 0, 0); } // erst nach dem Klick, sonst wartet das Fenster auf sich selbst
    void stelleFenster() {
        if (!hwnd || IsIconic(hwnd)) return; const LONG_PTR st1 = GetWindowLongPtrW(hwnd, GWL_STYLE), ex = GetWindowLongPtrW(hwnd, GWL_EXSTYLE); HMONITOR sm = spielSchirm();
        if (klebt()) {
            if (!festgeklebt) { frei.length = sizeof frei; GetWindowPlacement(hwnd, &frei); festgeklebt = true; }
            // Klicks auf das kleine Fenster nehmen GMod nicht den Fokus weg. Zum Tippen in den Einstellungen braucht es ihn.
            const LONG_PTR st2 = (st1 & ~WS_OVERLAPPEDWINDOW) | WS_POPUP, ex2 = (klein() ? ex | WS_EX_NOACTIVATE : ex & ~WS_EX_NOACTIVATE) | WS_EX_APPWINDOW; if (st2 != st1) SetWindowLongPtrW(hwnd, GWL_STYLE, st2); if (ex2 != ex) SetWindowLongPtrW(hwnd, GWL_EXSTYLE, ex2);
            MONITORINFO i{ sizeof i }; GetMonitorInfoW(sm, &i); UINT dx = 96, dy; GetDpiForMonitor(sm, MDT_EFFECTIVE_DPI, &dx, &dy); RECT q = platz(i.rcMonitor, dx), da; GetWindowRect(hwnd, &da);
            const bool gleich = EqualRect(&q, &da); SetWindowPos(hwnd, HWND_TOPMOST, q.left, q.top, q.right - q.left, q.bottom - q.top, SWP_NOACTIVATE | (st2 != st1 ? SWP_FRAMECHANGED : 0) | (gleich ? SWP_NOMOVE | SWP_NOSIZE : 0));
        } else {
            if (festgeklebt) { festgeklebt = false; SetWindowLongPtrW(hwnd, GWL_STYLE, (st1 & ~WS_POPUP) | WS_OVERLAPPEDWINDOW); SetWindowLongPtrW(hwnd, GWL_EXSTYLE, ex & ~WS_EX_NOACTIVATE); if (frei.showCmd == SW_SHOWMINIMIZED) frei.showCmd = SW_SHOWNORMAL; SetWindowPlacement(hwnd, &frei); SetWindowPos(hwnd, nullptr, 0, 0, 0, 0, SWP_NOMOVE | SWP_NOSIZE | SWP_NOZORDER | SWP_NOACTIVATE | SWP_FRAMECHANGED); }
            SetWindowPos(hwnd, opt.vorne ? HWND_TOPMOST : HWND_NOTOPMOST, 0, 0, 0, 0, SWP_NOMOVE | SWP_NOSIZE | SWP_NOACTIVATE);
        }
        // Liegt das Fenster ueber dem Spiel, laesst Windows es beim Mitlesen weg. So verdeckt es keine Meldung.
        const bool drauf1 = opt.vorne && MonitorFromWindow(hwnd, MONITOR_DEFAULTTONEAREST) == sm; const DWORD weg1 = drauf1 ? schutz() : 0; eigeneFenster[0] = drauf1 ? hwnd : nullptr; if (weg1 != unsichtbar) { SetWindowDisplayAffinity(hwnd, weg1); unsichtbar = weg1; }
        const bool gross1 = grossAn(); if (stumm) {} else if (klebt() && gross1 && !warGross) { SetForegroundWindow(hwnd); } else if (klebt() && !gross1 && warGross) if (HWND g = gmodFenster(); g && GetForegroundWindow() == hwnd) SetForegroundWindow(g);
        warGross = gross1; neuMalen();
    }
    WINDOWPLACEMENT frei{}; bool festgeklebt = false, warGross = false; DWORD unsichtbar = 0;

    // ---- Speicher ----
    std::filesystem::path standard, zeiger; std::wstring ortFehler; int fotoZahl = -1; double fotoMb = 0;
    void zaehleFotos() { fotoZahl = 0; uintmax_t g = 0; std::error_code e; for (std::filesystem::directory_iterator i(buch.ordner / L"bilder", e), z1; !e && i != z1; i.increment(e)) { std::error_code f; if (i->path().extension() == L".jpg") { fotoZahl++; g += i->file_size(f); } } fotoMb = g / 1048576.; }
    // Nur beim Start: Fotos, die aelter sind als eingestellt. Was noch eine offene Frage hat, bleibt.
    int raeumeFotos() {
        const int tage = opt.fotos == 1 ? 7 : opt.fotos == 2 ? 30 : 0; if (!tage) return 0; int n = 0; const Zeit grenze = Buch::jetzt() - tage * 86400000LL; std::vector<std::filesystem::path> w; std::error_code e;
        for (std::filesystem::directory_iterator i(buch.ordner / L"bilder", e), z1; !e && i != z1; i.increment(e)) { auto s = i->path().stem().wstring(); if (i->path().extension() != L".jpg" || s.size() != 13 || s.find_first_not_of(L"0123456789") != s.npos) continue; Zeit id = std::stoll(s); auto* q = buch.finde(id); if (id < grenze && !(q && (q->offen() || (opt.album && q->erg == Erg::Fund)))) w.push_back(i->path()); }
        for (auto& p1 : w) n += std::filesystem::remove(p1, e); return n;
    }
    // Clips sind nur zum Nachsehen da. Nach einem Tag (oder sieben) sind sie weg, bei offener Frage spaetestens nach sieben.
    int raeumeClips() {
        int n = 0; const Zeit j = Buch::jetzt(); std::vector<std::filesystem::path> w; std::error_code e;
        for (std::filesystem::directory_iterator i(buch.ordner / L"clips", e), z1; !e && i != z1; i.increment(e)) { auto s = i->path().stem().wstring(); if (i->path().extension() != L".clip" || s.size() != 13 || s.find_first_not_of(L"0123456789") != s.npos) continue; const Zeit id = std::stoll(s); auto* q = buch.finde(id); const int tage = opt.clips == 2 || (q && q->offen()) ? 7 : opt.clips; if (!q || id < j - tage * 86400000LL) w.push_back(i->path()); }
        for (auto& p1 : w) n += std::filesystem::remove(p1, e); return n;
    }
    // Richtiger Name zu etwas Gelesenem, leer = unbekannt
    Gelernt gelernt; Karotten karotten; Namen namen_; size_t namenN_ = (size_t)-1; const void* namenW_ = nullptr;
    std::wstring richtig(const std::wstring& n) {
        if (n.empty()) return {}; if (namenN_ != buch.liste.size() || namenW_ != wd_.get()) { namenN_ = buch.liste.size(); namenW_ = wd_.get(); namen_.leere(); for (auto& q : buchNamen()) namen_.dazu(q); std::set<std::wstring> vonDir; for (auto& q : gelernt.namen()) vonDir.insert(einheitlich(q)); std::map<std::wstring, int> h; for (auto& s : buch.liste) if (!s.item.empty()) h[s.item]++;
            Namen fest = namen_; if (wd_) for (auto& q : wd_->waffen) fest.dazu(q.name); for (auto& q : serverNamen()) fest.dazu(q); for (auto& [q, k] : h) if (vonDir.count(q) || (k >= 2 && !fest.verlesen(q))) namen_.dazu(q); /* zweimal gleich verlesen ist noch kein neuer Name */ for (auto& q : fest.alle()) namen_.dazu(q); }
        const auto r = namen_.finde(n); if (r.empty() || norm(r) != norm(n)) if (const auto g = gelernt.finde(n); !g.empty()) return imSpiel(einheitlich(g)); return imSpiel(r);
    }
    static bool imPaket() { UINT32 n = 0; return GetCurrentPackageFullName(&n, nullptr) != APPMODEL_ERROR_NO_PACKAGE; }
    static constexpr const wchar_t* laufSchluessel = L"Software\\Microsoft\\Windows\\CurrentVersion\\Run";
    static constexpr const wchar_t* laufName = L"SCP-RP-Tool";
    static std::wstring startZeile() { wchar_t p1[MAX_PATH]; GetModuleFileNameW(nullptr, p1, MAX_PATH); return L"\"" + std::wstring(p1) + L"\" --leise"; }
    static bool startetMit() { wchar_t b[700]; DWORD n = sizeof b; return RegGetValueW(HKEY_CURRENT_USER, laufSchluessel, laufName, RRF_RT_REG_SZ, nullptr, b, &n) == ERROR_SUCCESS && !_wcsicmp(b, startZeile().c_str()); }
    static void setzeStart(bool an) { if (stumm) return; if (an) { auto s = startZeile(); RegSetKeyValueW(HKEY_CURRENT_USER, laufSchluessel, laufName, REG_SZ, s.c_str(), DWORD((s.size() + 1) * 2)); } else RegDeleteKeyValueW(HKEY_CURRENT_USER, laufSchluessel, laufName); }
    // Bis 10.1 hiess das Programm anders: Autostart und Sicherungsordner ziehen einmal mit um.
    static void neuerName(std::filesystem::path& sicherung) {
        if (DWORD n = 0; RegGetValueW(HKEY_CURRENT_USER, laufSchluessel, L"Fundbuch", RRF_RT_REG_SZ, nullptr, nullptr, &n) == ERROR_SUCCESS) { setzeStart(true); RegDeleteKeyValueW(HKEY_CURRENT_USER, laufSchluessel, L"Fundbuch"); }
        auto alt = sicherung.parent_path() / L"Fundbuch-Sicherung"; std::error_code e;
        if (std::filesystem::is_directory(alt, e) && !std::filesystem::exists(sicherung, e)) { std::filesystem::rename(alt, sicherung, e); if (e) sicherung = alt; }
    }
    std::optional<bool> mitWindows; // Stand aus der Registrierung, einmal gelesen
    void zieheUm(const std::filesystem::path& ziel) { // vom Fenster aus, ohne Sperre
        std::lock_guard l(sperre); ortFehler.clear(); if (modellStand >= 0) { ortFehler = L"Das 3D-Modell wird gerade gebaut. Warte kurz und versuch es noch einmal."; return; }
        sichern(); if (ungespeichert) { ortFehler = L"Deine Funde lassen sich gerade nicht speichern. Schließ Excel und versuch es noch einmal."; return; }
        SetCursor(LoadCursor(nullptr, IDC_WAIT)); ortFehler = umzug::ziehe(buch.ordner, ziel, standard, zeiger); teilen.ordner = buch.ordner; gelernt.lade(buch.ordner / L"gelernt.txt"); karotten.lade(buch.ordner / L"karotten.txt"); namenN_ = (size_t)-1; fotoId_ = 0; foto_.Reset(); fotoZahl = -1;
    }
    // Schieberegler: beim Ziehen sofort anwenden, erst beim Loslassen speichern.
    bool reglerStart(float x, float y) { std::lock_guard l(sperre); for (auto& g : regler_) if (g.r.in(x, y)) { reglerNr_ = g.nr; reglerAn(x, y); return true; } return false; }
    void reglerZieh(float x, float y) { std::lock_guard l(sperre); reglerAn(x, y); }
    bool reglerEnde() { std::lock_guard l(sperre); if (reglerNr_ < 0) return false; reglerNr_ = -1; if (groesseNeu) { opt.groesse = groesseNeu; groesseNeu = 0; } if (klebt()) vorneHalten(); merkeOptionen(); return true; }
    bool reglerAktiv() const { return reglerNr_ >= 0; }

    // ---- Mit anderen zusammen sammeln ----
    Teilen teilen; std::wstring teilenText, teilenWeg; std::filesystem::path teilenDatei; bool teilenGut = true;
    Quellen alle() const { Quellen q(buch.liste); for (auto& p : teilen.personen) if (p.an) q.v.push_back(&p.suchen); return q; }
    bool zusammen() const { for (auto& p : teilen.personen) if (p.an) return true; return false; }
    Menge waffenAlle() const { // ueber das, was man selbst schon hatte, entscheidet man selbst
        if (!zusammen()) return buch.waffen; Menge w = buch.waffen, e; for (auto& s : buch.liste) if (!s.item.empty()) e.insert(s.item); for (auto& p : teilen.personen) if (p.an) for (auto& x : p.waffen) if (!e.count(x)) w.insert(x); return w;
    }
    std::vector<std::wstring> zonenAlle() const { auto v = buch.zonen(); std::set<std::wstring> da(v.begin(), v.end()); for (auto& p : teilen.personen) if (p.an) for (auto& s : p.suchen) if (!s.zone.empty() && da.insert(s.zone).second) v.push_back(s.zone); return v; }
    std::wstring mitWem() const { int n = 0; std::wstring w; for (auto& p : teilen.personen) if (p.an) { n++; w = p.name; } return !n ? L"" : n == 1 ? L", mit " + w : L", mit " + z(n) + L" anderen"; }
    // Eigene Schraenke und die, die nur andere gefunden haben. Wird nur neu gebaut, wenn sich etwas geaendert hat.
    Schraenke gemischt_; int gemischtA_ = -1, gemischtB_ = -1;
    Schraenke& schraenkeAlle() {
        if (!zusammen()) return schraenke; if (gemischtA_ == schraenke.fassung && gemischtB_ == teilen.fassung) return gemischt_; gemischtA_ = schraenke.fassung; gemischtB_ = teilen.fassung; gemischt_.liste = schraenke.liste; int id = 1000000;
        for (auto& p : teilen.personen) if (p.an) for (auto& c : p.schraenke) { bool da = false; for (auto& q : gemischt_.liste) if (weg(q.p, c.p) < 60 && q.karte == c.karte && gleicherName(q.ort, c.ort)) { da = true; break; } if (!da) { gemischt_.liste.push_back(c); gemischt_.liste.back().id = id++; } }
        gemischt_.fassung++; return gemischt_;
    }
    struct Gruppe { Ort3 p; std::wstring ort, zone; int schrank = 0, n = 0, fund = 0; }; std::vector<Gruppe> gruppen_; std::wstring gruppenKarte_; int gruppenA_ = -1, gruppenB_ = -1;
    const std::vector<Gruppe>& fremde(const std::wstring& karte) { // Suchen der anderen, je Stelle zusammengefasst
        auto& sk = schraenkeAlle(); if (!zusammen()) { gruppen_.clear(); gruppenA_ = -1; return gruppen_; } if (gruppenA_ == sk.fassung && gruppenB_ == teilen.fassung && gruppenKarte_ == karte) return gruppen_; gruppenA_ = sk.fassung; gruppenB_ = teilen.fassung; gruppenKarte_ = karte; gruppen_.clear();
        for (auto& p : teilen.personen) if (p.an) for (auto& s : p.suchen) if (s.pos && s.karte == karte) {
            Gruppe* t = nullptr; auto* c = sk.zu(s, karte); for (auto& g : gruppen_) if (c ? g.schrank == c->id : !g.schrank && g.ort == s.ort && weg(g.p, *s.pos) < 130) { t = &g; break; } if (!t) { gruppen_.push_back({ *s.pos, s.ort, s.zone, c ? c->id : 0 }); t = &gruppen_.back(); } t->n++; t->fund += s.erg == Erg::Fund; }
        return gruppen_;
    }
    void ladeTeilen() { teilen.lade(buch.ordner); teilen.gleicheAn(buch); eingabe[4] = teilen.name; ladeKollegen(); }
    void uebernimmName() { auto n = Teilen::rein(eingabe[4], 24); eingabe[4] = n; if (n == teilen.name) return; teilen.name = n; eigenNeu = liveNeu = true; if (!teilen.merkeMich()) { teilenText = L"Der Name lässt sich gerade nicht speichern."; teilenGut = false; } }
    std::wstring exportName() const { std::wstring n = teilen.name.empty() ? L"Funde" : L"Funde von " + teilen.name; for (auto& c : n) if (wcschr(L"\\/:*?\"<>|", c)) c = L'_'; return n + L".json"; }
    void exportiere(const std::filesystem::path& ziel) { // ohne Sperre
        std::vector<Person> v; { std::lock_guard l(sperre); teilen.merkeMich(); v.push_back(teilen.ich(buch, schraenke)); if (opt.tmit) for (auto& p : teilen.personen) if (p.an) v.push_back(p); }
        const bool ok = Teilen::schreibe(ziel, Teilen::alsText(v)); std::lock_guard l(sperre); teilenGut = ok; teilenDatei = ok ? ziel : std::filesystem::path(); kopiertDatei = false;
        teilenText = ok ? z((int)v[0].suchen.size()) + L" Suchen exportiert" + (v.size() > 1 ? L", dazu die von " + z((int)v.size() - 1) + (v.size() == 2 ? L" anderen Person" : L" anderen") : L"") + L"." : L"Dort darf das SCP-RP-Tool nicht speichern. Nimm einen anderen Ordner.";
    }
    bool kopiertDatei = false; std::wstring personWeg;
    // ---- Abgleich: alle paar Sekunden die eigene Datei in den gemeinsamen Ordner schreiben und die der anderen lesen ----
    std::atomic<bool> eigenNeu = true, schrankNeu = false; enum class Netz { Offen, Gut, Weg, Zu }; Netz netz = Netz::Offen; std::filesystem::path altOrdner; // altOrdner: dort raeumt der Abgleich die eigene Datei noch weg
    struct Ruf { std::wstring titel, wo; double t = -100; Zeit id = 0; } ruf;
    std::thread abgleich; std::atomic<bool> abgleichEnde = false;
    void starteAbgleich() {
        abgleich = std::thread([this] {
            winrt::init_apartment(); Teilen::Ordnerblick blick; std::filesystem::path letzter; double schrankT = uhr();
            for (;;) {
                const bool schluss = abgleichEnde; std::filesystem::path o, weg1; std::wstring id; std::optional<Person> ich; { std::lock_guard l(sperre); o = teilen.gemeinsam; id = teilen.id; weg1.swap(altOrdner); if (o != letzter) { eigenNeu = true; } if (!o.empty() && (eigenNeu || (schrankNeu && (schluss || uhr() - schrankT > 60)))) { ich = teilen.ich(buch, schraenke); eigenNeu = schrankNeu = false; schrankT = uhr(); } }
                std::error_code e; if (!weg1.empty() && weg1 != o) std::filesystem::remove(Teilen::inOrdner(weg1, id), e); if (o != letzter) { blick = {}; letzter = o; }
                if (!o.empty()) {
                    Netz n = Netz::Gut; std::vector<Person> v; if (!std::filesystem::is_directory(o, e)) n = Netz::Weg; else { if (ich && !Teilen::schreibe(Teilen::inOrdner(o, id), Teilen::alsText({ *ich }))) n = Netz::Zu; if (!schluss) v = blick.neues(o, id); }
                    if (n != Netz::Gut && ich) eigenNeu = true; // spaeter noch einmal
                    bool neu = false; { std::lock_guard l(sperre); if (teilen.gemeinsam == o) { if (netz == Netz::Zu && n == Netz::Gut && !ich) n = Netz::Zu; neu = netz != n; netz = n; std::erase_if(v, [&](auto& p) { return teilen.ohne.count(p.id) > 0; }); if (!v.empty()) { if (nimmPersonen(std::move(v))) neu = true; } } }
                    if (neu && !schluss) neuMalen();
                }
                if (schluss) return; for (int i = 0; i < 30 && !abgleichEnde && !(eigenNeu && i > 9); i++) Sleep(100);
            }
        });
    }
    void stoppeAbgleich() { abgleichEnde = true; if (abgleich.joinable()) abgleich.join(); }
    void setzeGemeinsam(const std::filesystem::path& o) { // leer = aus. ohne Sperre
        std::lock_guard l(sperre); if (o == teilen.gemeinsam) return; altOrdner = teilen.gemeinsam; teilen.gemeinsam = o; teilen.ohne.clear(); netz = Netz::Offen; eigenNeu = true; if (!teilen.merkeMich()) { teilenText = L"Der Ordner lässt sich gerade nicht merken."; teilenGut = false; }
    }
    void importiere(const std::vector<std::filesystem::path>& v) { // ohne Sperre
        std::wstring t; bool gut = true; int neu = 0, funde = 0; std::vector<std::wstring> wer; bool eigen = false, aktuell = false;
        for (auto& p : v) { auto d = Teilen::liesDatei(p); std::lock_guard l(sperre); auto g = d ? teilen.hole(*d) : Teilen::Geholt(); if (!g.gelesen) { gut = false; t = L"„" + p.filename().wstring() + L"“ ist keine Datei vom SCP-RP-Tool."; continue; } if (!g.gespeichert) { gut = false; t = L"Die Funde ließen sich nicht speichern."; } neu += g.neu; funde += g.funde; eigen |= g.eigene; aktuell |= g.aktuell > 0; for (auto& w : g.wer) if (std::find(wer.begin(), wer.end(), w) == wer.end()) wer.push_back(w); }
        std::lock_guard l(sperre); teilen.merkeMich(); teilen.gleicheAn(buch); if (!wer.empty()) { std::wstring n; for (size_t i = 0; i < wer.size() && i < 3; i++) n += (i ? L", " : L"") + wer[i]; if (wer.size() > 3) n += L" und mehr"; t = (gut ? L"" : t + L" ") + (neu ? z(neu) + (neu == 1 ? L" neue Suche" : L" neue Suchen") + L" mit " + z(funde) + (funde == 1 ? L" Fund" : L" Funden") : std::wstring(L"Keine neuen Suchen")) + L" von " + n + L" dazugeholt."; }
        else if (gut) t = aktuell ? L"Diese Funde hast du schon." : eigen ? L"Das ist deine eigene Datei. Schick sie jemand anderem." : L"In der Datei sind keine Funde."; teilenText = t; teilenGut = gut; teilenDatei.clear(); ansicht = Ansicht::Teilen; rollItems = 0;
    }

#include "ui_live.inc"
#include "ui_navi.inc"
#include "ui_wunsch.inc"
#include "ui_drucker.inc"
#include "ui_waffen.inc"
    // ---- Beruf: nur als D-Klasse wird mitgezaehlt. Leer = noch nicht gelesen, dann laeuft alles. ----
    std::wstring beruf; bool aufnahmeSpaeter = false; bool ruht() const { return leser.ruht; }
    void pruefeBeruf() { // braucht die Sperre
        const bool r1 = opt.beruf && !beruf.empty() && !istDKlasse(beruf); if (r1 == leser.ruht) return;
        if (r1 && nimmtAuf) { aufnahme(false); aufnahmeSpaeter = true; } leser.ruht = r1; if (!r1 && aufnahmeSpaeter) { aufnahmeSpaeter = false; aufnahme(true); }
    }
    void neuerBeruf(const std::wstring& b) {
        std::lock_guard g(sperre); pruefeUhr(); const bool vor = !beruf.empty(); if (vor && norm(b) == L"afk") return; /* AFK ist kein Beruf, der alte laeuft weiter */ if (!b.empty() && norm(b) != norm(beruf)) dcMelde(discord::Beruf, L"Beruf: " + b, L"", 0x5E5CE6); beruf = b; pruefeBeruf(); const auto nr1 = breach.nr; const Zeit seit1 = breach.seit; const bool genau1 = breach.genau;
        if (breach.beruf(b, Buch::jetzt(), vor)) { if (!nr1.empty()) andere.ohne(nr1, seit1, genau1); if (breach.an() && scpPlaetze(breach.nr) == 1) andere.ohne(breach.nr, breach.seit, breach.genau); breach.setze(codeJetzt(), Buch::jetzt()); if (breach.rot() && codes.jetzt.c == Code::Rot) breach.rotSeit = codes.jetzt.von; merkeBreach(); merkeAndere(); }
        leser.scp = kannBreachen(); if (b.empty()) { andere.leere(); merkeAndere(); } }
    // ---- Befehl beim GMod-Start ----
    spielstart::Stand startStand = spielstart::Stand::Offen;
    void schreibeStart() { startStand = spielstart::setzeAlle(stumm ? std::vector<std::filesystem::path>{ standard / L"autoexec.cfg" } : spielstart::dateien(), opt.position); }

    // ---- Weg aufzeichnen ----
    std::vector<Weg> wege; bool nimmtAuf = false; Zeit wegWahl = 0, wegWeg = 0, ohneSpiel = 0; Leben lebt = Leben::Wach; std::wstring wegFehler; // wegWahl = dieser Weg liegt auf der Karte
    Weg* weg1(Zeit id) { for (auto& w : wege) if (w.start == id) return &w; for (auto& [i, k] : kollegen) for (auto& w : k.wege) if (w.start == id) return &w; return nullptr; }
    void aufnahme(bool an) { // braucht die Sperre
        if (an == nimmtAuf) return; if (an && leser.ruht) { wegFehler = L"Aufzeichnen geht nur als D-Klasse."; return; } const Zeit t = Buch::jetzt(); wegFehler.clear(); wegWeg = 0; aufnahmeSpaeter = false;
        if (an) { Weg w; w.start = w.ende = t; wege.push_back(std::move(w)); wegWahl = t; nimmtAuf = true; dcMelde(discord::Wege, L"Weg wird aufgezeichnet", L"", 0x64D2FF); leser.dicht = true; ohneSpiel = 0; if (hier && (st.position || demo)) merkeWeg(*hier); }
        else { nimmtAuf = false; leser.dicht = false; auto& w = wege.back(); w.ende = t; dcMelde(discord::Wege, L"Aufzeichnen beendet", L"Dauer: " + dauer((t - w.start) / 1000), 0x64D2FF); if (w.p.empty()) { wege.pop_back(); wegWahl = 0; wegFehler = L"Nichts aufgezeichnet, weil die Position aus war."; } else w.haengeAn(buch.ordner, "Ende;" + std::to_string(t) + "\r\n"); wegeNeu = true; }
    }
    void merkeWeg(const Ort3& o) {
        if (!nimmtAuf) return; auto& w = wege.back(); if (w.karte.empty()) { auto* k = karten.jetzt(); if (!k) return; w.karte = k->name; }
        if (w.p.empty() ? w.dazu(Buch::jetzt(), o, lebt) : w.dazu(Buch::jetzt(), lebt == Leben::Tot ? w.p.back().p : o, lebt)) if (!w.haengeAn(buch.ordner, Weg::zeile(w.p.back()))) wegFehler = L"Der Weg lässt sich gerade nicht speichern.";
    }
    // ---- Wo man schon gelaufen ist: daraus lernt das Navi ----
    Gesehen gesehen;
    // Beim ersten Mal je Karte: gespeicherte Stellen, dazu was aus Suchen und Aufzeichnungen schon bekannt ist.
    Gesehen& gesehenAuf(const Karte& k) {
        if (gesehen.karte != k.name) {
            gesehen.baue(k); { auto da = gesehen.lies(buch.ordner); for (auto& s : buch.liste) if (s.pos && s.karte == k.name) da.push_back(*s.pos); gesehen.pruefeWege(k, da); } gesehen.ordne(k, buch.lehren); for (auto& p : gesehen.lies(buch.ordner)) gesehen.steh(k, p, true);
            for (auto& s : buch.liste) if (s.pos && s.karte == k.name && s.id > gesehen.seit) gesehen.steh(k, *s.pos, true);
            for (auto& w : wege) if (w.karte == k.name && w.start > gesehen.seit) for (auto& q : w.p) if (q.l != Leben::Tot) gesehen.steh(k, q.p, true);
            for (auto& p : teilen.personen) if (p.an) { Zeit n = 0; for (auto& q : Gesehen::stellenAus(Gesehen::datei(ordnerVon(p.id), k.name), n)) gesehen.steh(k, q, true, true); }
        } else gesehen.ordne(k, buch.lehren);
        return gesehen;
    }
    void sieheUm(const Ort3& o) { // braucht die Sperre
        auto* k = karten.jetzt(); if (!k || lebt == Leben::Tot) { gesehen.reisseAb(); return; } auto& g = gesehenAuf(*k); auto v = g.geh(*k, o, Buch::jetzt()); g.merke(buch.ordner, v); if (liveDa()) stellenNeu_.insert(stellenNeu_.end(), v.begin(), v.end());
    }
    // ---- New Life Rule ----
    NlrUhr nlru; // wird gemerkt, damit die Zeit einen Neustart vom SCP-RP-Tool uebersteht
    bool nlrLaeuft() const { return opt.nlr && nlru.laeuft(Buch::jetzt()); }
    std::wstring nlrRest() const { return (nlru.sicher ? L"" : L"etwa ") + dauer((nlru.bis - Buch::jetzt() + 999) / 1000); }
    void merkeNlr() { std::ofstream f(buch.ordner / L"nlr.txt", std::ios::binary | std::ios::trunc); f << nlru.text(); }
    void ladeNlr() { std::ifstream f(buch.ordner / L"nlr.txt", std::ios::binary); std::string s; std::getline(f, s); nlru.lies(s, Buch::jetzt()); }
    void neueNlr(Zeit bis) { std::lock_guard g(sperre); if (nlru.gelesen(bis, Buch::jetzt(), opt.nlrmin)) merkeNlr(); }
    bool ohneNlr(Zeit lang) { std::lock_guard g(sperre); if (!nlru.ohneKasten(lang, Buch::jetzt())) return false; merkeNlr(); return true; }
    void neuesLeben(Leben l) { std::lock_guard g(sperre); if (l != lebt) { rundeTot += l == Leben::Tot; rundeOhn += l == Leben::Bewusstlos; } if (l == Leben::Tot && lebt != Leben::Tot && nlru.tot(Buch::jetzt(), opt.nlrmin)) { merkeNlr(); if (opt.nlr) dcMelde(discord::Nlr, L"New Life Rule läuft", L"Noch " + nlrRest(), 0xFF9F0A); } if (l != lebt && (l == Leben::Tot || l == Leben::Bewusstlos || l == Leben::Sterbend || (l == Leben::Wach && lebt != Leben::Schlaf))) dcMelde(discord::Leben_, l == Leben::Tot ? L"Gestorben" : l == Leben::Bewusstlos ? L"Bewusstlos" : l == Leben::Sterbend ? L"Liegt im Sterben" : L"Wieder wach", L"", l == Leben::Wach ? 0x30D158 : 0xFF453A); lebt = l; if (nimmtAuf && !wege.back().p.empty()) { auto o = wege.back().p.back().p; if (l != Leben::Wach) merkeWeg(o); } } // die Stelle, an der es passiert ist, nicht die Ansicht danach
    void loescheWeg(Zeit id) { if (nimmtAuf && wege.back().start == id) return; std::error_code e; std::filesystem::remove(Weg::datei(buch.ordner, id), e); std::erase_if(wege, [&](auto& w) { return w.start == id; }); wegeNeu = true; if (wegWahl == id) wegWahl = 0; wegWeg = 0; }

    // ---- Such-Timer ----
    struct TimerInhalt { std::wstring name, zahl; bool um = false; bool rot = false; UINT sy = 0xE916; int teil = -1; /* Prozent bis zum Ziel, -1 = kein Ziel */ std::vector<std::pair<std::wstring, std::wstring>> z; bool operator==(const TimerInhalt&) const = default; };
    Zeit timerHand = 0, timerGemeldet = 0; bool timerTasteGeht = true, wegTasteGeht = true; int werkzeug = 0, einstTeil = 0; std::function<void()> tasten2; // meldet die beiden Tasten neu an
    void starteTimer() { std::lock_guard l(sperre); timerHand = Buch::jetzt(); neuMalen(); }
    Zeit letzteSuche() const { return std::max(timerHand, buch.liste.empty() ? 0 : buch.liste.back().id); }
    TimerInhalt timerInhalt() const { // braucht die Sperre
        TimerInhalt r1; if (opt.nlrover && nlrLaeuft()) r1.z.push_back({ L"NLR", nlrRest() }); const Zeit j = Buch::jetzt(), t = letzteSuche(); const long long sek = (j - t) / 1000; const bool frisch = t && sek < 6 * 3600, hand1 = timerHand && timerHand == t; auto* s = frisch && !hand1 ? &buch.liste.back() : nullptr;
        const int ziel1 = opt.tart ? std::max(1, opt.tziel) * 60 : opt.tziel * 60; r1.um = frisch && ziel1 && sek >= ziel1; if (ziel1) r1.teil = frisch ? (int)std::clamp(sek * 100 / ziel1, 0LL, 100LL) : 0; r1.zahl = !frisch ? L"0:00" : opt.tart ? dauer(ziel1 - sek) : dauer(sek);
        if (opt.tname) r1.name = !frisch ? L"Noch keine Suche" : hand1 ? L"Von Hand gestartet" : s->ort;
        if (opt.tliste || opt.tstelle) { // jede Stelle einmal, die neueste zuerst
            struct S { const Suche* s; int schrank; }; std::vector<S> v; auto* k = karten.jetzt(); const Suche* nah = nullptr; double bn = 110;
            for (auto i = buch.liste.rbegin(); i != buch.liste.rend() && j - i->id < 6 * 3600000LL && v.size() < 200; ++i) {
                auto* c = k && i->pos ? schraenke.zu(*i, k->name) : nullptr; const int id = c ? c->id : 0; bool da = false; for (auto& q : v) da |= id ? q.schrank == id : !q.schrank && q.s->ort == i->ort && (!i->pos || !q.s->pos ? !i->pos && !q.s->pos : weg(*i->pos, *q.s->pos) < 60); if (da) continue; v.push_back({ &*i, id });
                if (hier && i->pos && k && (i->karte.empty() || i->karte == k->name)) { double d = weg(*i->pos, *hier); if (d < bn) { bn = d; nah = &*i; } }
            }
            int n = 0; for (auto& q : v) { if (q.s == s) continue; if (n++ >= opt.tliste) break; r1.z.push_back({ q.s->ort, dauer((j - q.s->id) / 1000) }); }
            if (opt.tstelle && nah && nah != s) r1.z.push_back({ L"Hier zuletzt", dauer((j - nah->id) / 1000) });
        }
        SYSTEMTIME l; GetLocalTime(&l); if (opt.theute) { const Zeit null = j - ((l.wHour * 60LL + l.wMinute) * 60 + l.wSecond) * 1000 - l.wMilliseconds; int n = 0, f = 0; for (auto i = buch.liste.rbegin(); i != buch.liste.rend() && i->id >= null; ++i) { n++; f += i->erg == Erg::Fund; } r1.z.push_back({ L"Heute", z(n) + (n == 1 ? L" Suche, " : L" Suchen, ") + z(f) + (f == 1 ? L" Fund" : L" Funde") }); }
        if (opt.tuhr) { wchar_t b[8]; swprintf_s(b, L"%d:%02d", l.wHour, l.wMinute); r1.z.push_back({ L"Uhrzeit", b }); }
        if (opt.wtimer && this->ziel1) r1.z.push_back({ L"Nächster", zielText() });
        if (nimmtAuf) r1.z.push_back({ lebt == Leben::Wach ? L"Aufnahme" : L"Aufnahme, " + std::wstring(lebenText(lebt)), dauer((j - wege.back().start) / 1000) });
        return r1;
    }
    // ---- Breach-Timer: Zeit als SCP, steht still bei Code Red ----
    BreachUhr breach; Zeit breachGemerkt = 0, breachGemeldet = 0;
    static constexpr Zeit breachEnde = 180 * 60000LL; // spaetestens nach drei Stunden kommt die Erlaubnis
    Zeit breachZiel(const std::wstring& nr) const { return Zeit(opt.bmin * 60000LL * breachFaktor(nr)); } Zeit breachZiel() const { return breachZiel(breach.nr); }
    void merkeBreach() { breachGemerkt = Buch::jetzt(); std::ofstream f(buch.ordner / L"breach.txt", std::ios::binary | std::ios::trunc); f << breach.text(); }
    void ladeBreach() { std::ifstream f(buch.ordner / L"breach.txt", std::ios::binary); std::string s; std::getline(f, s); breach.lies(s, Buch::jetzt()); leser.scp = kannBreachen(); }
    bool kannBreachen() const { return breach.an() && scpBreacht(breach.nr) != 0; } // sichere SCPs bekommen keinen Timer
    // true = der Code hat gewechselt
    bool neuerCode(Code c) { std::lock_guard g(sperre); pruefeUhr(); const Zeit j = Buch::jetzt(); const Code vor = codeJetzt(); andere.takt(j, vor == Code::Rot); if (vor != c && c != Code::Unbekannt) dcMelde(discord::CodeT, c == Code::Rot ? L"Code Red" : c == Code::Gelb ? L"Code Yellow" : L"Code Green", L"", c == Code::Rot ? 0xFF453A : c == Code::Gelb ? 0xFFD60A : 0x30D158); if (breach.setze(c, j)) merkeBreach(); if (auto p1 = codes.lies(c, j)) { CodeBuch::haenge(buch.ordner, *p1); codes.merke(buch.ordner); } return vor != c; }
    // ---- Andere SCPs, Codes, Erlaubnis ----
    AndereScps andere; CodeBuch codes; ErlaubnisBuch erlaubnis; Zeit andereGemerkt = 0, codesGemerkt = 0, uhrVor = 0; ULONGLONG uhrTick = 0;
    Code codeJetzt() const { return codes.zuletzt(Buch::jetzt()); } // letzter bekannter Stand
    // Wurde die Uhr vom PC verstellt, ziehen alle Zeiten mit. War der PC ueber eine Viertelstunde weg, zaehlt diese Zeit nicht.
    void pruefeUhr() {
        const Zeit j = Buch::jetzt(); const ULONGLONG k = GetTickCount64(); const Zeit echt = (Zeit)(k - uhrTick), d = j - uhrVor - echt; const bool war = uhrVor != 0; uhrVor = j; uhrTick = k; if (!war) return;
        if (std::abs(d) > 5000) { andere.versetze(d); breach.versetze(d); codes.versetze(d); } if (echt > 15 * 60000) { andere.leere(); const Zeit f = breach.freiBis; breach.versetze(echt); breach.freiBis = f; }
    }
    void merkeAndere() { andereGemerkt = Buch::jetzt(); codesGemerkt = codes.jetzt.bis; std::ofstream f(buch.ordner / L"andere_scps.txt", std::ios::binary | std::ios::trunc); f << andere.text(); f.close(); codes.merke(buch.ordner); }
    void ladeAndere() { const Zeit j = Buch::jetzt(); codes.lade(buch.ordner, j); erlaubnis.lade(buch.ordner); sperren.lade(buch.ordner, j); std::ifstream f(buch.ordner / L"andere_scps.txt", std::ios::binary); andere.lies(f, j); breach.setze(codeJetzt(), j); } // beide rechnen die Pause mit demselben Code
    std::vector<const AndererScp*> andereListe() const { std::vector<const AndererScp*> r; const auto* ich = breach.an() ? andere.eigener(breach.nr, breach.seit, breach.genau) : nullptr; for (auto& a : andere.v) if (!a.wegSeit && !(breach.an() && a.nr == breach.nr && (scpPlaetze(a.nr) == 1 || &a == ich))) r.push_back(&a); std::stable_sort(r.begin(), r.end(), [](auto* x, auto* y) { return x->aktiv > y->aktiv; }); return r; }
    static std::wstring wieLange(const AndererScp& a) { return (a.wie == Anfang::Mindestens ? L"über " : a.wie == Anfang::Etwa ? L"etwa " : L"") + dauer(a.aktiv / 1000); }
    TimerInhalt andereInhalt(bool beispiel = false) const { // braucht die Sperre
        TimerInhalt r1; r1.sy = 0xE716; AndereScps b1; auto v = andereListe(); if (v.empty() && beispiel) { b1.v = { { L"049", L"", 0, breachZiel() + 312000, 0, Anfang::Genau }, { L"096", L"", 0, 1267000, 0, Anfang::Mindestens }, { L"1048", L"", 0, 488000, 0, Anfang::Etwa } }; for (auto& a : b1.v) v.push_back(&a); } if (v.empty()) return r1;
        const bool rot = codeJetzt() == Code::Rot && !(beispiel && !b1.v.empty()); r1.rot = rot; r1.name = rot ? L"Pausiert, Code Red" : L"SCPs im Job"; r1.zahl = z((int)v.size());
        for (auto* a : v) { if (r1.z.size() >= 8) break; r1.z.push_back({ L"SCP-" + a->nr + (a->aktiv >= breachZiel(a->nr) ? L"  bereit" : L""), wieLange(*a) }); } return r1;
    }
    // ---- Code-Uhr: wie lange der Code schon gilt ----
    static constexpr Zeit rotLang = 10 * 60000; // ab hier faellt Code Red auf
    bool codeDa() const { return codes.jetzt.c != Code::Unbekannt && codeJetzt() == codes.jetzt.c; }
    TimerInhalt codeInhalt(bool beispiel = false) const { // braucht die Sperre
        TimerInhalt r1; const Zeit j = Buch::jetzt(); Code c = codes.jetzt.c; Zeit d = j - codes.jetzt.von; bool genau = codes.jetzt.anfang; if (!codeDa()) { if (!beispiel) return r1; c = Code::Rot; d = 11 * 60000 + 24000; genau = true; }
        r1.name = c == Code::Rot ? L"Code Red" : c == Code::Gelb ? L"Code Yellow" : L"Code Green"; r1.sy = c == Code::Rot ? 0xFF453A : c == Code::Gelb ? 0xFFD60A : 0x30D158; r1.zahl = (genau ? L"" : L"über ") + dauer(d / 1000); r1.rot = c == Code::Rot; r1.um = r1.rot && d >= rotLang; return r1;
    }
    // ---- Wegweiser ----
    Navi navi; Sperren sperren; std::optional<NaviWeg> ziel1; Orte eigeneOrte; int zielOrt = 0; bool keinWeg = false; std::map<int, Zeit> nichtHin; Zeit ziel1T = 0; Ort3 ziel1Von; int ziel1Offen = 0; // nichtHin = uebersprungen bis
    std::vector<NaviZiel> naviZiele(const Karte& k, Zeit j) {
        std::map<std::wstring, std::pair<int, int>> jeOrt, jeZone; for (auto& s : buch.liste) if (s.erg == Erg::Fund || s.erg == Erg::Nichts) { auto &a = jeOrt[norm(s.ort)], &b = jeZone[norm(s.ort) + L"|" + s.zone]; a.first += s.erg == Erg::Fund; a.second++; b.first += s.erg == Erg::Fund; b.second++; }
        std::optional<wunsch::Zaehlung> wz; if (wuensche.an()) wz.emplace(alle(), wuensche.item);
        std::vector<NaviZiel> v; ziel1Offen = 0; for (auto& c : schraenkeAlle().liste) { if (c.karte != k.name) continue; if (wz && !wz->echt(c.ort, sperren)) continue; const bool gesperrt = c.id > 0 && sperren.zu(c.id, j); ziel1Offen += !gesperrt; if (gesperrt) continue; if (auto i = nichtHin.find(naviNr(c)); i != nichtHin.end() && i->second > j) continue;
            NaviZiel q; q.id = naviNr(c); q.ort = c.ort; q.p = c.p; q.zone = k.zone({ c.p.x, c.p.y, c.p.z + 40 }, buch.lehren); const auto a = jeOrt[norm(c.ort)], b = jeZone[norm(c.ort) + L"|" + q.zone]; const double art = (a.first + 1.) / (a.second + 2.); q.chance = (b.first + 3 * art) / (b.second + 3.); q.suchen = b.second; if (wz) { const auto e = wz->fuer(c.ort); q.chance = e.p; q.suchen = e.n; q.treffer = e.k; } v.push_back(q); } return v; // wenig Suchen in dieser Zone: dann zaehlt mehr, was der Behaelter sonst bringt
    }
    static int naviNr(const Schrank& c) { return c.id > 0 ? c.id : -1 - (int)(((long long)c.p.x * 73856093LL ^ (long long)c.p.y * 19349663LL ^ (long long)c.p.z * 83492791LL) & 0x3FFFFFFF); }
    bool wegweiserAn() const { return opt.wegweiser && !leser.ruht && !nlrLaeuft() && lebt == Leben::Wach && !breach.an() && hier && (st.position || demo); }
    // Das Navi zu einem eigenen Ort geht mit jedem Beruf, auch waehrend der NLR. Es braucht nur die Position.
    bool naviAn() const { auto* o = ziel(); auto* k = karten.jetzt(); return o && k && o->karte == k->name && lebt == Leben::Wach && hier && (st.position || demo); }
    void rechneWeg() { // braucht die Sperre. Hoechstens alle anderthalb Sekunden, und nur wenn man sich bewegt hat oder etwas neu ist.
        const bool eigen = naviAn(); if (zielOrt ? !eigen : !wegweiserAn()) { ziel1.reset(); ziel1T = 0; return; } auto* k = karten.jetzt(); if (!k) return;
        if (eigen) if (auto* o = ziel(); std::hypot(hier->x - o->p.x, hier->y - o->p.y) < 110 && std::abs(hier->z - 64 - o->p.z) < 70) { ortText = L"Angekommen: " + o->name; ortGut = true; beendeNavi(); if (opt.klang) ton(opt.laut); neuMalen(); return; }
        const Zeit j = Buch::jetzt(); if (j - ziel1T < 1500 || (ziel1T && weg(ziel1Von, *hier) < 40 && j - ziel1T < 10000)) return;
        auto& g = gesehenAuf(*k); if (!naviDa(*k, g)) return; navi.begangen(g); std::vector<NaviZiel> z1; if (eigen) { auto* o = ziel(); NaviZiel q; q.id = -2000000000 - o->id; q.ort = o->name; q.zone = ortZone(*o); q.p = o->p; q.chance = 1; q.eigen = true; z1.push_back(q); } else z1 = naviZiele(*k, j); auto n = navi.suche(*k, g, *hier, z1, ziel1 ? ziel1->ziel.id : 0); ziel1T = j; ziel1Von = *hier; if (n || !ziel1 || navi_fehlt_++ > 3) { ziel1 = std::move(n); navi_fehlt_ = 0; keinWeg = eigen && !ziel1; } neuMalen();
    }
    int navi_fehlt_ = 0; std::future<Navi> naviBau_;
    bool naviDa(const Karte& k, const Gesehen& g) { // Das Wegenetz dauert eine knappe halbe Sekunde, darum entsteht es nebenher aus Kopien. Es lernt auch aus echten Laufwegen.
        if (navi.karte == k.name && !navi.leer()) return true; using namespace std::chrono_literals;
        if (naviBau_.valid()) { if (naviBau_.wait_for(0ms) != std::future_status::ready) return false; navi = naviBau_.get(); if (navi.karte == k.name && !navi.leer()) return true; }
        std::vector<std::vector<Navi::Schritt>> alle; for (auto& w : wege) if (w.karte == k.name) { auto& s = alle.emplace_back(); for (auto& q : w.p) if (q.l == Leben::Wach) s.push_back({ q.p, q.t }); } Gesehen g2 = g; { auto& s = alle.emplace_back(); for (auto& q : g2.lies(buch.ordner)) s.push_back({ q }); }
        naviBau_ = std::async(std::launch::async, [k, g = std::move(g2), alle = std::move(alle)] { SetThreadPriority(GetCurrentThread(), THREAD_PRIORITY_BELOW_NORMAL); Navi n; n.baue(k, g); n.treppen(k, g, treppenVon(k)); for (auto& s : alle) n.gelaufen(k, g, s); return n; }); if (!still) return false; naviBau_.wait(); return naviDa(k, g);
    }
    // Neue Karte ohne feste Liste: einmal die Eingaenge suchen und als eigene Orte eintragen. Umbenennen und loeschen geht wie sonst auch.
    std::future<std::vector<eingang::Fund>> einSuche_; std::wstring einKarte_; std::optional<std::set<std::wstring>> einDa_;
    void raeumeOrte() { // einmal nach dem Laden. Vorher kommt eine Kopie daneben, falls doch jemand einen alten Punkt vermisst.
        const auto v = eigeneOrte.v; const int n = raeumeGeraten(eigeneOrte); if (!n) return; std::error_code e; std::filesystem::copy_file(buch.ordner / L"orte.csv", buch.ordner / L"orte_vorher.csv", std::filesystem::copy_options::skip_existing, e);
        if (e && !std::filesystem::exists(buch.ordner / L"orte_vorher.csv")) { eigeneOrte.v = v; return; } sichereOrte(); if (ortGut) ortText = z(n) + L" geratene Eingänge sind weg, dafür gibt es die geprüfte Liste.";
    }
    void eingaengeTakt() { // braucht die Sperre
        const auto datei = buch.ordner / L"eingaenge.txt"; using namespace std::chrono_literals; if (!einDa_) { einDa_.emplace(); std::ifstream f(datei, std::ios::binary); std::string s; while (std::getline(f, s)) { while (!s.empty() && (s.back() == '\r' || s.back() == '\n')) s.pop_back(); einDa_->insert(weit(s)); } }
        if (einSuche_.valid()) { if (einSuche_.wait_for(0ms) != std::future_status::ready) return; std::vector<eingang::Fund> v; try { v = einSuche_.get(); } catch (const std::exception&) {} int n = 0;
            for (auto& f : v) if (std::none_of(eigeneOrte.v.begin(), eigeneOrte.v.end(), [&](auto& o) { return o.karte == einKarte_ && (korrektur::falte(o.name) == korrektur::falte(f.name) || weg(o.p, f.p) < 60); })) n += eigeneOrte.dazu(f.name, einKarte_, f.p) != 0;
            einDa_->insert(einKarte_); { std::ofstream f(datei, std::ios::binary | std::ios::app); f << utf8(einKarte_) << "\r\n"; } if (n) { sichereOrte(); ortText = z(n) + L" Eingänge auf der neuen Karte gefunden. Einer kann danebenliegen, dann lösch ihn."; ortGut = true; } neuMalen(); return; }
        if (fremd || weitWeg() || karten.server().empty()) return; const Karte* k = nullptr; for (auto& q : karten.karten) if (q.name == karten.server()) k = &q; if (!k || (k->marken.empty() && k->scpSchilder.empty()) || !festeOrte(k->name).empty() || einDa_->count(k->name)) return;
        einKarte_ = k->name; einSuche_ = std::async(std::launch::async, [k = *k] { SetThreadPriority(GetCurrentThread(), THREAD_PRIORITY_LOWEST); Gesehen g; g.baue(k); Navi n; n.baue(k, g); n.treppen(k, g, treppenVon(k)); return eingang::suche(k, g, n); });
    }
    void ueberspringe() { if (!ziel1) return; nichtHin[ziel1->ziel.id] = Buch::jetzt() + 10 * 60000; ziel1.reset(); ziel1T = 0; rechneWeg(); }
    FadenBoden naheBoden; Ort3 naheVon{}; std::wstring naheKarte;
    FadenDaten fadenDaten() { // braucht die Sperre. Leer = nichts ueber GMod zeigen.
        FadenDaten f; if ((!opt.wegweiser && !zielOrt) || !opt.wfaden || !hier || !(st.position || demo) || lebt != Leben::Wach) return f; f.schirm = spielSchirm(); f.art = opt.wfaden; f.farbe = opt.wfeigen ? ausTon(opt.wfton) : F::gelb; f.gross = f.art == 2 ? opt.wmgroesse : opt.wfgroesse; f.x = f.art == 2 ? opt.wmx : opt.wfx; f.y = f.art == 2 ? opt.wmy : opt.wfy; if (ziel1) { f.p.assign(ziel1->p.begin(), ziel1->p.begin() + ziel1->bisLift()); f.ort = ziel1->lift.empty() ? ziel1->ziel.ort : L"Fahrstuhl nehmen"; } // nach der Fahrt geht der Weg von dort neu los
        if (f.art != 2) return f; auto* k = karten.jetzt(); if (!k) return f;
        if (!naheBoden || naheKarte != k->name || std::hypot(naheVon.x - hier->x, naheVon.y - hier->y) > 250 || std::abs(naheVon.z - hier->z) > 24) { // der Ausschnitt reicht 900 Einheiten weit
            auto v = std::make_shared<std::vector<std::vector<std::pair<float, float>>>>(); const float x = (float)hier->x, y = (float)hier->y, fuss = (float)hier->z - 64; for (auto& b : k->boden) if (std::abs(b.z - fuss) < 100 && b.x1 > x - 1200 && b.x0 < x + 1200 && b.y1 > y - 1200 && b.y0 < y + 1200) v->push_back(b.e); naheBoden = v; naheVon = *hier; naheKarte = k->name; }
        f.boden = naheBoden; for (auto& c : schraenkeAlle().liste) if (c.karte == k->name && std::abs(c.p.z - naheVon.z + 40) < 110 && std::hypot(c.p.x - naheVon.x, c.p.y - naheVon.y) < 1200) f.schraenke.push_back({ (float)c.p.x, (float)c.p.y }); return f;
    }
    std::wstring zielText() const { return ziel1 ? ziel1->ziel.ort + L", " + z((int)std::lround(ziel1->meter())) + L" m" : L""; }
    void neueFreigabe() { std::lock_guard g(sperre); pruefeUhr(); if (!kannBreachen()) return; const Zeit j1 = Buch::jetzt(); breach.takt(j1); const Erlaubnis e1{ j1, breach.aktiv, j1 - breach.seit, breach.nr, breach.genau && breach.freiVon < breach.seit }; /* nur die erste Erlaubnis im Job sagt etwas ueber die Wartezeit */ if (breach.freigabe(j1, breachZiel())) { erlaubnis.dazu(buch.ordner, e1); merkeBreach(); dcMelde(discord::BreachT, L"Breach-Erlaubnis da", L"SCP-" + breach.nr + L" darf in den nächsten 5 Minuten breachen.", 0xFF453A); if (opt.breach && opt.bton) App::ton(opt.laut); } }
    TimerInhalt breachInhalt(bool beispiel = false) const { // braucht die Sperre
        TimerInhalt r1; r1.sy = 0xE7BA; const Zeit j = Buch::jetzt(), ziel1 = breachZiel(); BreachUhr u = breach; if (!kannBreachen()) u = {}; if (!u.an() && beispiel) { u.nr = L"049"; u.seit = u.stand = j; u.aktiv = ziel1 * 2 / 5; u.seit -= u.aktiv; }
        if (!u.an()) return r1; u.takt(j); const std::wstring scp = L"SCP-" + u.nr, job = dauer((j - u.seit) / 1000); const long long rest = (ziel1 - u.aktiv + 999) / 1000;
        if (u.frei(j)) { r1.name = L"Du darfst jetzt breachen"; r1.zahl = dauer((u.freiBis - j + 999) / 1000); r1.um = true; r1.teil = (int)std::clamp((u.freiBis - j) * 100 / BreachUhr::fenster, 0LL, 100LL); r1.z = { { L"Im Chat", L"/breach" }, { L"Im Job", job } }; }
        else {
            const bool reif = rest <= 0; const Zeit ende1 = std::max(breachEnde, ziel1 + 60000); r1.teil = (int)std::clamp(reif ? (u.aktiv - ziel1) * 100 / (ende1 - ziel1) : u.aktiv * 100 / ziel1, 0LL, 100LL); r1.rot = u.rot(); r1.um = reif && !u.rot();
            r1.name = u.rot() ? L"Pausiert, Code Red" : reif ? L"Erlaubnis kann jetzt kommen" : opt.bart ? scp + L": im Job" : scp + L": Breach in"; r1.zahl = opt.bart || reif ? dauer(u.aktiv / 1000) : dauer(rest); if (reif && u.aktiv < ende1) r1.z.push_back({ L"Spätestens in", dauer((ende1 - u.aktiv + 999) / 1000) });
            if (u.rot()) r1.z.push_back({ L"Code Red seit", dauer((j - u.rotSeit) / 1000) }); r1.z.push_back({ L"Im Job", job }); if (u.freiBis) r1.z.push_back({ L"Freigabe", L"abgelaufen" });
        }
        if (opt.nlrover && nlrLaeuft()) r1.z.push_back({ L"NLR", nlrRest() }); return r1;
    }
    // ---- Server und Map ----
    verbindung::Waechter waechter; verbindung::Stand drin = verbindung::Stand::Unklar; std::wstring mapText; Zeit mapTextBis = 0; std::atomic<bool> kartenNeu = false; Zeit kartenGesucht = 0; std::function<void(const std::wstring&, const std::wstring&)> bescheid;
    std::filesystem::path mapDatei() const { return buch.ordner / L"map.txt"; }
    void ladeMap() { std::ifstream f(mapDatei()); std::string s; std::getline(f, s); if (!s.empty() && s.size() < 64) karten.setze(trim(weit(s))); }
    // Der Server sagt, welche Map laeuft. Behaelter, Orte, Wege und Sperren gehoeren immer zu ihrer Map und bleiben gespeichert.
    void neueMap(const std::wstring& m) { // braucht die Sperre
        if (m.empty() || m.size() > 63 || m == karten.server()) return; for (wchar_t c : m) if (!iswalnum(c) && c != L'_' && c != L'-' && c != L'.') return;
        const bool erste = karten.server().empty(), da = karten.setze(m); { std::ofstream f(mapDatei(), std::ios::trunc); f << utf8(m); } if (!da && karten.geladen) { kartenNeu = true; kartenGesucht = Buch::jetzt(); } if (erste) return;
        if (nimmtAuf) aufnahme(false); if (zielOrt) if (auto* o = ziel(); o && o->karte != m) beendeNavi(); ziel1.reset(); ziel1T = 0; hier.reset(); gesehen.reisseAb();
        const std::wstring t = L"Neue Map: " + m, i = da ? L"Die Karte ist gewechselt. Alles von der alten Map bleibt gespeichert." : L"Sobald Garry's Mod sie geladen hat, wechselt die Karte von selbst."; mapText = t; mapTextBis = Buch::jetzt() + 10 * 60000; dcMelde(discord::Server, t, L"", 0x64D2FF); if (bescheid) bescheid(t, i);
    }
    void mapTakt(HWND g, Zeit j) { // braucht die Sperre
        if (opt.mapan) neueMap(weit(leistung.map())); if (!mapText.empty() && j > mapTextBis) { mapText.clear(); neuMalen(); }
        if (g && !karten.server().empty() && karten.geladen && !kartenNeu && j - kartenGesucht > 60000) { kartenGesucht = j; bool da = false; for (auto& k : karten.karten) da |= k.name == karten.server(); if (!da) kartenNeu = true; } // vielleicht ist sie inzwischen heruntergeladen
        DWORD pid = 0; if (g) GetWindowThreadProcessId(g, &pid); using verbindung::Stand; const auto roh = waechter.sieh(pid, j, leser.imSpiel); const bool fr = waechter.fremd(); if (fr != fremd) { fremd = fr; leser.fremd = fr; if (fr && nimmtAuf) aufnahme(false); neuMalen(); }
        const auto n = fr ? Stand::Draussen : roh; if (n == drin) return; const auto vor = drin; drin = n;
        if (n == Stand::Drin) { leistung.fragMap(); if (vor == Stand::Draussen) dcMelde(discord::Server, L"Mit dem Server verbunden", L"", 0x30D158); } else if (n == Stand::Draussen && vor == Stand::Drin) dcMelde(discord::Server, L"Vom Server getrennt"); neuMalen();
    }
    bool fremd = false; // auf einem anderen Server: nichts lesen, zaehlen, zeigen oder senden
    std::wstring fremdName() const { std::wstring r; for (wchar_t c : weit(waechter.wo().name)) if (c >= 32 && c != 0x2605) r += c; r = trim(r); return r.size() > 60 ? r.substr(0, 60) : r; }
    bool weitWeg() const { if (fremd) return true; return opt.nurserver && drin == verbindung::Stand::Draussen; } // nicht auf dem Server: nichts ueber GMod zeigen
    // ---- Meldungen an Discord ----
    bool dcAn(discord::Art a) { return opt.dcwann != 1 && (opt.dc >> a & 1) && bote.da(); }
    // Bericht nach der Runde: eine Meldung mit allem, sobald GMod zu ist.
    Zeit rundeVon = 0; int rundeTot = 0, rundeOhn = 0;
    void rundeAn(Zeit j) { rundeVon = j; rundeTot = rundeOhn = 0; }
    std::pair<std::wstring, std::wstring> rundeText(Zeit j) const {
        int su = 0, fu = 0, ohne = 0, cl = 0; std::map<std::wstring, int> h; for (auto& s : buch.liste) { if (s.id < rundeVon || s.erg == Erg::Unklar) continue; su++; std::error_code e; cl += std::filesystem::exists(clip::datei(buch.ordner, s.id), e); if (s.erg != Erg::Fund) continue; fu++; if (s.item.empty()) ohne++; else h[s.item]++; }
        std::vector<std::pair<int, std::wstring>> v; for (auto& [n, k] : h) v.push_back({ -k, n }); std::sort(v.begin(), v.end()); std::wstring t = z(su) + (su == 1 ? L" Suche, " : L" Suchen, ") + z(fu) + (fu == 1 ? L" Fund" : L" Funde"), it;
        for (size_t i = 0; i < v.size() && i < 25; i++) it += (it.empty() ? L"" : L", ") + (v[i].first < -1 ? z(-v[i].first) + L"x " : L"") + v[i].second; if (v.size() > 25) it += L" und " + z((int)v.size() - 25) + L" mehr"; if (ohne) it += (it.empty() ? L"" : L", ") + z(ohne) + L" ohne Namen"; if (!it.empty()) t += L"\n" + it;
        if (rundeTot || rundeOhn) t += L"\n" + (rundeTot ? z(rundeTot) + L" mal gestorben" : L"") + (rundeTot && rundeOhn ? L", " : L"") + (rundeOhn ? z(rundeOhn) + L" mal bewusstlos" : L"");
        std::wstring co; for (Code c : { Code::Rot, Code::Gelb, Code::Gruen }) { const auto q = codes.zahlen(c, rundeVon); if (q.mal) co += (co.empty() ? L"" : L", ") + std::wstring(c == Code::Rot ? L"Code Red " : c == Code::Gelb ? L"Code Yellow " : L"Code Green ") + z(q.mal) + L" mal"; } if (!co.empty()) t += L"\n" + co;
        if (cl) t += L"\n" + z(cl) + (cl == 1 ? L" Clip aufgenommen" : L" Clips aufgenommen"); const int m = (int)((j - rundeVon) / 60000); return { L"Runde vorbei nach " + (m >= 60 ? z(m / 60) + L" Std. " : std::wstring()) + z(m % 60) + L" Min.", t };
    }
    void rundeAus(Zeit j) { // braucht die Sperre
        if (!rundeVon) return; if (opt.dcwann && bote.da() && j - rundeVon > 60000) { auto [t, i] = rundeText(j); discord::Meldung m; m.titel = t; m.text = i; m.farbe = 0x5E5CE6; bote.sende(std::move(m)); } rundeVon = 0;
    }
    void dcMelde(discord::Art a, const std::wstring& titel, const std::wstring& text1 = L"", uint32_t farbe = 0x8E8E93) { if (dcAn(a)) { discord::Meldung m; m.titel = titel; m.text = text1; m.farbe = farbe; bote.sende(std::move(m)); } }
    void dcSuche(Zeit id) { // braucht die Sperre
        auto* s = buch.finde(id); if (!s || s->erg == Erg::Unklar) return; const auto a = s->erg == Erg::Fund ? discord::Fund : s->erg == Erg::Muell ? discord::Muell : discord::Nichts; if (!dcAn(a)) return; discord::Meldung m; m.t = id;
        m.titel = s->erg == Erg::Fund ? s->item.empty() ? L"Etwas gefunden" : L"Fund: " + s->item : s->erg == Erg::Muell ? L"Nur Müll" : L"Nichts gefunden"; m.farbe = s->erg == Erg::Fund ? 0x0A84FF : s->erg == Erg::Muell ? 0x8E8E93 : 0x48484A; m.text = s->ort + (s->zone.empty() || s->ohneZone() ? L"" : L" in " + s->zone);
        if (s->erg == Erg::Fund && (opt.dc >> discord::FundBild & 1)) { std::ifstream d(buch.bild(id), std::ios::binary); m.bild.assign(std::istreambuf_iterator<char>(d), {}); if (m.bild.size() > 7'000'000) m.bild.clear(); } bote.sende(std::move(m));
    }
    // Ein Fund wartet kurz, bis sein Name feststeht.
    void dcNeu(Zeit id, Erg e) { if (!bote.da()) return; if (e == Erg::Fund) dcWartet[id] = Buch::jetzt() + 25000; else dcSuche(id); }
    void dcBereit(Zeit id) { if (auto i = dcWartet.find(id); i != dcWartet.end()) i->second = 0; }
    void dcTakt(bool alles = false) { const Zeit j = Buch::jetzt(); for (auto i = dcWartet.begin(); i != dcWartet.end();) if (alles || i->second <= j) { dcSuche(i->first); i = dcWartet.erase(i); } else ++i; }
    void dcLink() {
        std::string s; if (stumm) { std::ifstream f(buch.ordner / L"link.txt"); std::getline(f, s); } else if (OpenClipboard(hwnd)) { if (HANDLE d = GetClipboardData(CF_UNICODETEXT)) if (auto* w = (const wchar_t*)GlobalLock(d)) { s = utf8(trim(std::wstring(w).substr(0, 400))); GlobalUnlock(d); } CloseClipboard(); }
        if (!discord::lies(s)) { dcHinweis = L"Da ist kein Webhook-Link kopiert. Er fängt mit https://discord.com/api/webhooks/ an."; return; } if (!stumm && !discord::Ablage::schreibe(s)) { dcHinweis = L"Windows hat den Link nicht gespeichert."; return; } dcHinweis.clear(); bote.setze(s, true);
    }
    void dcTrenne() { if (!stumm) discord::Ablage::loesche(); bote.setze("", false); dcWartet.clear(); dcHinweis.clear(); }
    // ---- KI auf diesem PC ----
    std::vector<std::wstring> lokalNamen() { richtig(L"-"); auto v = namen_.alle(); if (v.size() > 400) v.resize(400); return v; } // 400 Namen sind hoechstens 3000 Tokens, dazu kommt das Bild
    std::vector<std::wstring> behaelterNamen() const { std::set<std::wstring> s; for (auto& a : schrankArten()) if (a.sicher) s.insert(a.wort); for (auto& q : buch.liste) if (!q.ort.empty()) s.insert(q.ort); return { s.begin(), s.end() }; }
    bool lokalFrage(Zeit id, const std::wstring& ort, const std::vector<Bild>& v, bool schild) { // braucht die Sperre
        auto* s = buch.finde(id); if (!opt.lokal || !lokalKi.da() || !s || s->erg != Erg::Fund || vonHandId.count(id) || sicherId.count(id) || (!s->item.empty() && richtig(s->item) == s->item)) return false;
        lokal::Frage f; f.id = id; f.waffe = schild; f.namen = lokalNamen(); f.behaelter = behaelterNamen(); f.behaelter.push_back(ort); for (auto& b : v) if (auto j = packeJpeg(wic().Get(), lokal::schnitt(b), .9f); !j.empty()) f.bilder.push_back(std::move(j)); if (f.bilder.empty()) return false; lokalFragt.insert(id); lokalKi.frage(std::move(f)); return true;
    }
    // Von Hand noch einmal: Die KI bekommt andere Bilder aus dem Clip als beim ersten Mal, je Versuch acht, zusammen alle.
    struct Nochmal { int mal = 0; std::wstring liest; }; std::map<Zeit, Nochmal> nochmal_; std::list<std::future<void>> nochmalBau_; std::map<Zeit, int> nochmalBilder_; static constexpr int NOCHMAL = 8;
    int nochmalZahl(Zeit id) { auto i = nochmalBilder_.find(id); if (i == nochmalBilder_.end()) { std::error_code e; auto* c = film(id); i = nochmalBilder_.emplace(id, (c ? (int)c->f.size() : 0) + (int)std::filesystem::exists(buch.bild(id), e)).first; } return i->second; }
    bool nochmalGeht(Zeit id) { auto i = nochmal_.find(id); const int n = nochmalZahl(id); return lokalKi.da() && n && !lokalFragt.count(id) && (i == nochmal_.end() || i->second.mal * NOCHMAL < n); }
    void lokalNochmal(Zeit id) { // braucht die Sperre
        auto* s = buch.finde(id); if (!s || !s->ohneErgebnis() || !nochmalGeht(id)) return; auto& no = nochmal_[id]; const int mal = no.mal++, je = (nochmalZahl(id) + NOCHMAL - 1) / NOCHMAL; no.liest.clear(); lokalFragt.insert(id);
        lokal::Frage f; f.id = id; f.nochmal = true; f.namen = lokalNamen(); f.behaelter = behaelterNamen(); f.behaelter.push_back(s->ort); std::vector<std::shared_ptr<const JpegB>> alle; std::error_code e;
        if (std::filesystem::exists(buch.bild(id), e)) { std::ifstream d(buch.bild(id), std::ios::binary); alle.push_back(std::make_shared<JpegB>((std::istreambuf_iterator<char>(d)), std::istreambuf_iterator<char>())); } if (auto* c = film(id)) for (auto& q : c->f) alle.push_back(q.j);
        std::vector<std::shared_ptr<const JpegB>> v; for (size_t i = 0; i < alle.size(); i++) if ((int)i % je == mal % je) v.push_back(alle[i]);
        std::erase_if(nochmalBau_, [](auto& q) { return q.wait_for(std::chrono::seconds(0)) == std::future_status::ready; });
        nochmalBau_.push_back(std::async(std::launch::async, [this, id, f = std::move(f), v = std::move(v)]() mutable { // Bilder auspacken dauert, das Fenster soll so lange weiterlaufen
            winrt::init_apartment(winrt::apartment_type::multi_threaded); { auto w = wic(); for (auto& j : v) if (auto b = entpackeJpeg(w.Get(), *j, 1280, 720)) if (auto k = packeJpeg(w.Get(), lokal::schnitt(*b), .9f); !k.empty()) f.bilder.push_back(std::move(k)); } winrt::uninit_apartment();
            if (f.bilder.empty() || !lokalKi.da()) { std::lock_guard l(sperre); lokalFragt.erase(id); neuMalen(); } else lokalKi.frage(std::move(f)); }));
    }
    static bool istVerlesen(const std::wstring& alt, const std::wstring& neu) { if (lokal::passtZu(alt, neu)) return true; std::wstring o; for (wchar_t c : neu) if (!iswdigit(c)) o += c; return lokal::ziffern(alt).empty() && lokal::passtZu(alt, o); }
    void lokalAntwort(Zeit id, const std::wstring& n, bool schild, const std::vector<std::wstring>& gelesen = {}, bool nochmal = false) { // braucht die Sperre
        if (nochmal) { // schlaegt nur vor: Im spaeteren Teil vom Video steht auch anderes, zum Beispiel ein Getraenkeautomat
            lokalFragt.erase(id); auto& no = nochmal_[id]; if (!lokalKi.fehler().empty()) no.mal--; /* nicht gestartet: zaehlt nicht */ if (auto* q = buch.finde(id); q && q->ohneErgebnis()) { no.liest = !n.empty() ? n : gelesen.empty() ? L"" : gelesen[0]; if (karotten.falsch(id, no.liest)) no.liest.clear(); } return;
        }
        lokalFragt.erase(id); if (n.empty()) for (auto& t : gelesen) gelernt.gelesen(id, t); if (!gelesen.empty()) namenN_ = (size_t)-1; auto* s = buch.finde(id); if (s && !n.empty() && !karotten.falsch(id, n) && s->erg == Erg::Fund && !vonHandId.count(id) && !sicherId.count(id)) { const auto vor = s->item; const bool w = schild || (wd_ && std::any_of(wd_->waffen.begin(), wd_->waffen.end(), [&](auto& q) { return q.name == n; }));
            if (vor.empty()) buch.benenne(id, n, w, false); else if (richtig(vor) != vor && (richtig(vor) == n || istVerlesen(vor, n))) buch.verbessere(id, n, w);
            if (s->item != vor) { karotten.genannt(id, s->item); sichern(); if (moment.id == id && opt.licht) moment.t = std::max(moment.t, uhr() - .45); if (wahl == id && !fokus) { if (s->offen()) waehle(id); else naechsterOffener(); } } }
        dcBereit(id);
    }
    // Einmal ueber das, was schon im Buch steht: Verlesenes richtigstellen und Funde ohne Namen noch einmal ansehen.
    void lokalAlte() { // braucht die Sperre
        if (!opt.lokal || !lokalKi.da()) return; const auto p1 = buch.ordner / L"ki_alt.txt"; std::set<Zeit> da; { std::ifstream f(p1); Zeit q; while (f >> q) da.insert(q); } std::vector<Zeit> neu; std::error_code e; bool anders = false;
        { std::map<std::wstring, std::wstring> wird; std::vector<std::pair<Zeit, std::wstring>> um; for (auto& q : buch.liste) if (q.erg == Erg::Fund && !q.item.empty() && !vonHandId.count(q.id) && !gelernt.hat(q.id)) { auto i = wird.find(q.item); if (i == wird.end()) i = wird.emplace(q.item, richtig(q.item)).first; if (!i->second.empty() && i->second != q.item) um.push_back({ q.id, i->second }); }
          for (auto& [id, n] : um) anders |= buch.verbessere(id, n, buch.waffen.count(buch.finde(id)->item) > 0); } // das kostet nichts und gilt auch fuer Funde, die die KI schon angesehen hat: die Namensliste waechst
        for (auto i = buch.liste.rbegin(); i != buch.liste.rend() && neu.size() < 50; ++i) { if (i->erg != Erg::Fund || da.count(i->id) || lokalFragt.count(i->id) || vonHandId.count(i->id)) continue; const auto r1 = richtig(i->item); if (!i->item.empty() && r1 == i->item) continue; neu.push_back(i->id); }
        for (Zeit id : neu) { auto* s = buch.finde(id); if (std::filesystem::exists(buch.bild(id), e)) { std::ifstream d(buch.bild(id), std::ios::binary); JpegB j((std::istreambuf_iterator<char>(d)), {}); if (auto b = entpackeJpeg(wic().Get(), j, 1280, 720)) lokalFrage(id, s->ort, { *b }, false); } }
        if (!neu.empty()) { std::ofstream f(p1, std::ios::app); for (Zeit id : neu) f << id << '\n'; } if (anders) sichern();
    }
    // ---- KI-Hilfe ----
    void kiTag() { SYSTEMTIME s; GetLocalTime(&s); int t = s.wYear * 10000 + s.wMonth * 100 + s.wDay; if (opt.kitag != t) { opt.kitag = t; opt.kizahl = opt.kikosten = 0; } }
    bool kiDarf() { kiTag(); return opt.ki && ki.da() && opt.kizahl < kiGrenze; }
    void kiFrage(KiFrage f) { // braucht die Sperre
        if (!kiDarf() || f.bilder.empty()) return; std::set<std::wstring> n; for (auto& s : buch.liste) if (!s.item.empty()) n.insert(s.item); f.namen.assign(n.begin(), n.end());
        if (auto* s = f.id ? buch.finde(f.id) : nullptr) f.vermutung = s->item; opt.kizahl++; opt.merke(buch.optionen); ki.frage(std::move(f));
    }
    static bool kiOffen(const Suche& s) { return s.item.empty() && (s.erg == Erg::Fund || s.erg == Erg::Unklar); }
    std::vector<Zeit> alteFotos() const { std::vector<Zeit> v; std::error_code e; for (auto& s : buch.liste) if (kiOffen(s) && !vonHandId.count(s.id) && !kiGefragt_.count(s.id) && std::filesystem::exists(buch.bild(s.id), e)) v.push_back(s.id); return v; }
    void frageAlte() { for (Zeit id : alteFotos()) { auto* s = buch.finde(id); std::ifstream d(buch.bild(id), std::ios::binary); Jpeg j((std::istreambuf_iterator<char>(d)), {}); if (j.empty()) continue; kiGefragt_.insert(id); KiFrage f; f.id = id; f.zeit = id; f.ort = s->ort; f.bilder.push_back(std::move(j)); kiFrage(std::move(f)); } sichern(); }

    // ---- Daten ----
    bool ungespeichert = false;
    void sichern() { eigenNeu = liveNeu = true; ungespeichert = !buch.speichere(); if (ungespeichert) fehler_ = L"Speichern hat nicht geklappt. Ist funde.csv gerade in Excel offen?"; else fehler_.clear(); fotoZahl = -1; if (schraenke.neu) schraenke.speichere(buch.ordner / L"schraenke.csv"); }
    void waehle(Zeit id) {
        wahl = id; fokus = 0; for (int i : { 1, 2, 3 }) eingabe[i].clear();
        if (auto* s = buch.finde(id)) { eingabe[1] = s->item; eingabe[2] = s->ort; }
    }
    void naechsterOffener() {
        for (auto i = buch.liste.rbegin(); i != buch.liste.rend(); ++i) if (i->offen()) { waehle(i->id); return; }
        waehle(0);
    }
    void setze(Erg e, std::wstring item, bool weiter) {
        auto* s = buch.finde(wahl); if (!s) return;
        const auto vorher = s->item; const auto vor1 = gelernt.hat(wahl) || vorher.empty() || richtig(vorher) == vorher ? std::wstring() : vorher; vonHandId.insert(wahl); s->erg = e; s->item = e == Erg::Fund ? gross(einheitlich(trim(item))) : L"";
        if (!s->item.empty()) for (auto& a : buch.liste) if (&a != s && !a.item.empty() && norm(a.item) == norm(s->item)) { s->item = a.item; break; }
        if (s->item != vorher || s->item.empty()) { gelernt.eintrag(wahl, vor1, s->item); namenN_ = (size_t)-1; } /* nur bestaetigt ist nicht eingetragen */ karotten.eingetragen(wahl, s->item, uhr()); sichern();
        if (weiter && !s->offen()) naechsterOffener(); else eingabe[1] = s->item;
    }
    void setzeZone(std::wstring zone) {
        zone = trim(zone); auto* s = buch.finde(wahl);
        if (!s || zone.empty() || zone == L"?") return;
        for (auto& b : buch.zonen()) if (norm(b) == norm(zone)) zone = b;
        bool frage = s->offen();
        auto* k = s->pos ? karten.nach(s->karte) : nullptr;
        if (k && k->raum(*s->pos) > 0) lerne(buch, *k, *s->pos, zone); else buch.setzeZone(wahl, zone);
        s->zone = zone; eingabe[3].clear(); sichern();
        if (frage && !s->offen()) naechsterOffener();
    }
    void naechsteZone() {
        std::lock_guard l(sperre);
        auto v = buch.zonen();
        if (kartenZone()) { // Karte kennt die Stelle: weiterschalten heisst korrigieren
            auto i = std::find(v.begin(), v.end(), *kartenZone());
            hierIst(i == v.end() || i + 1 == v.end() ? v[0] : *(i + 1)); neuMalen(); return;
        }
        v.insert(v.begin(), L"");
        auto i = std::find(v.begin(), v.end(), buch.zoneJetzt);
        buch.zoneJetzt = i == v.end() || i + 1 == v.end() ? L"" : *(i + 1);
        sichern(); neuMalen();
    }
    // Zone aus Karte und Position. Leer im Inneren = Karte passt, Raum aber unbekannt.
    std::optional<std::wstring> kartenZone() const {
        auto* k = karten.jetzt(); if (!k || !hier || !(st.position || demo)) return {};
        return k->zone(*hier, buch.lehren);
    }
    std::wstring zoneFuer(const std::optional<Ort3>& p) const {
        if (auto* k = karten.jetzt(); k && p) if (auto z = k->zone(*p, buch.lehren); !z.empty()) return z;
        return buch.zoneFuer(p);
    }
    void hierIst(const std::wstring& zone) { if (auto* k = karten.jetzt(); k && hier) { lerne(buch, *k, *hier, zone); sichern(); } }
    void setzeOrt() {
        auto* s = buch.finde(wahl); auto o = trim(eingabe[2]);
        if (!s || o.empty()) return;
        for (auto& a : buch.liste) if (&a != s && norm(a.ort) == norm(o)) { o = a.ort; break; }
        s->ort = o; eingabe[2] = o; sichern();
    }
    void loesche() {
        for (size_t i = 0; i < buch.liste.size(); i++) if (buch.liste[i].id == wahl) {
            geloescht = buch.liste[i]; buch.liste.erase(buch.liste.begin() + i); break;
        }
        sichern(); naechsterOffener();
    }
    void zurueck() {
        if (!geloescht) return;
        auto p = std::lower_bound(buch.liste.begin(), buch.liste.end(), geloescht->id, [](auto& s, Zeit t) { return s.id < t; });
        buch.liste.insert(p, *geloescht); waehle(geloescht->id); geloescht.reset(); sichern();
    }
    void vonHand() {
        std::wstring o = !filter.empty() ? filter : !buch.liste.empty() ? buch.liste.back().ort : L"Mülleimer";
        waehle(buch.neu(o, Erg::Unklar, L"", Buch::jetzt(), !filterZone.empty() ? filterZone : buch.zoneFuer({}))); sichern();
    }

    // ---- Fund-Moment und Kamera ----
    static constexpr double momentAuf = .35, momentBleibt = 7, momentAb = 1.4;
    void starteMoment(Zeit id) { if (auto* s = buch.finde(id); s && opt.licht) { moment = { id, uhr(), s->pos }; if (auto* q = s->pos ? schraenke.zu(*s, s->karte) : nullptr) moment.pos = Ort3{ q->p.x, q->p.y, q->p.z + 64 }; } }
    float momentKraft() const { // 0 bis 1
        if (!moment.id) return 0; double t = uhr() - moment.t; if (t < 0 || t > momentBleibt + momentAb) return 0;
        double k = t < momentAuf ? t / momentAuf : t < momentBleibt ? 1 : 1 - (t - momentBleibt) / momentAb; return float(k * k * (3 - 2 * k));
    }
    // Wie bald muss neu gemalt werden? 0 = gar nicht
    int takt() const { if (uhr() < bewegtBis_) return 15; const int t1 = takt1(); return korrDa() ? t1 ? std::min(t1, 250) : 250 : t1; }
    int takt1() const { double t = uhr() - moment.t; if (const double q = uhr() - ruf.t; q < 10.3 && !faehrt && tasten.empty() && (!moment.id || t > momentBleibt + momentAb + .3)) return q < .3 || q > 9.3 ? 40 : 250; if (faehrt || !tasten.empty()) return !gpu ? 50 : st.vorne ? 33 : 15; if (!moment.id || t > momentBleibt + momentAb + .3) return 0; return t < momentAuf + .2 || t > momentBleibt - .3 ? 40 : 250; }
    void zeigeWeg() { // Karte aufschlagen, der ganze Weg passt ins Bild
        auto* w = weg1(wegWahl); if (!w || w->p.empty()) return; if (!opt.linie) { opt.linie = 1; merkeOptionen(); } ansicht = Ansicht::Karte; if (gang) verlasse(); double x0 = 1e9, x1 = -1e9, y0 = 1e9, y1 = -1e9; for (auto& q : w->p) { x0 = std::min(x0, q.p.x); x1 = std::max(x1, q.p.x); y0 = std::min(y0, q.p.y); y1 = std::max(y1, q.p.y); }
        hand = true; handZeit = uhr(); handOrt = hier; kx = float((x0 + x1) / 2); ky = float((y0 + y1) / 2); cx = kx; cy = ky; zoom = std::clamp(float(std::min((platz_.w - 200) / std::max(300., x1 - x0), (platz_.h - 330) / std::max(300., y1 - y0))), .02f, .6f);
        if (auto* k = karteHier()) { ebeneHand = k->bodenUnter(w->p.back().p); ebeneBei = hier && karten.jetzt() ? k->bodenUnter(*hier) : eigenHoehe_; }
    }
    void zuMir() { folgeWem.clear(); hand = gang = false; ebeneHand.reset(); kx = ky = 0; }
    void vonHandBewegt() { if (!hand) { kx = (float)cx; ky = (float)cy; } hand = true; handZeit = uhr(); handOrt = hier; }
    // Welcher Punkt am Boden liegt unter der Maus?
    std::optional<Ort3> amBoden(float x, float y) const {
        x -= kf_.x + kf_.w / 2; y -= kf_.y + kf_.h / 2; if (!drei) return Ort3{ cx + x / zoom, cy - y / zoom, cz };
        Render3D::Blick b({ cx, cy, cz, gier, neig, zoom }, (int)kf_.w, (int)kf_.h); double d[3], a = x / b.brenn, u = -y / b.brenn; for (int i = 0; i < 3; i++) d[i] = b.f[i] + b.r[i] * a + b.u[i] * u;
        if (d[2] > -.06) return {}; double t = (cz - b.c[2]) / d[2]; return Ort3{ b.c[0] + d[0] * t, b.c[1] + d[1] * t, cz };
    }
    // Rundgang: durch die Karte laufen, mit Decken und allem. Startet auf dem naechsten echten Boden.
    void betrete(Ort3 o) {
        auto* k = karteHier(); if (!k || !gpu) return; vonHandBewegt();
        if (k->raum({ o.x, o.y, o.z + 40 }) <= 0) { const Karte::Boden* best = nullptr; double bd = 1e18; for (auto& b : k->boden) if (std::abs(b.z - o.z) < 200 && b.flaeche > 3000) { double d = std::hypot(b.m.x - o.x, b.m.y - o.y); if (d < bd) { bd = d; best = &b; } } if (best) o = { best->m.x, best->m.y, best->z }; }
        gx = o.x; gy = o.y; gBoden = k->bodenUnter({ o.x, o.y, o.z + 70 }); gHoch = 0; gz = gBoden + 64; gGier = gier; gNeig = .08; gang = true; neuMalen();
    }
    void verlasse() { if (!gang) return; gang = false; kx = (float)gx; ky = (float)gy; cx = gx; cy = gy; gier = gGier; hand = true; handZeit = uhr(); ebeneHand = (float)gBoden; ebeneBei = eigenHoehe_; neuMalen(); }
    void doppel(float x, float y) { if (lupe_) return; std::lock_guard l(sperre); if (gang) return; if (auto o = amBoden(x, y)) betrete(*o); }
    bool halte(int t, bool an) { // W A S D, Pfeile, Q und E
        std::lock_guard l(sperre); if (!an) { tasten.erase(t); return false; }
        if (fokus || (ansicht != Ansicht::Karte && !gang) || !strchr("WASDQE%&'(", t) || t == 0 || GetKeyState(VK_CONTROL) < 0) return false;
        if (tasten.empty()) tastenZeit = uhr(); tasten.insert(t); neuMalen(); return true;
    }
    void tastenLos() { std::lock_guard l(sperre); tasten.clear(); }
    // Waende halten auf, Tueren nicht. Schraeg gegen die Wand: man gleitet an ihr entlang.
    void schreite(const Karte& k, double dx, double dy) {
        auto frei = [&](double x, double y) { for (auto [a, b] : { std::pair{ 0., 0. }, { 18., 0. }, { -18., 0. }, { 0., 18. }, { 0., -18. } }) if (k.raum({ x + a, y + b, gBoden + 52 + gHoch }) <= 0) return false; return true; };
        const bool drin = frei(gx, gy); const int n = std::max(1, (int)std::ceil(std::hypot(dx, dy) / 10)); dx /= n; dy /= n;
        for (int i = 0; i < n; i++) { if (!drin || frei(gx + dx, gy + dy)) { gx += dx; gy += dy; } else if (frei(gx + dx, gy)) gx += dx; else if (frei(gx, gy + dy)) gy += dy; else break;
            if (!gHoch) if (float b = k.bodenUnter({ gx, gy, gBoden + 64 }); k.raum({ gx, gy, b + 30. }) > 0) gBoden = b; }
    }
    void laufe(const Karte& k) {
        const double t = uhr(), dt = std::clamp(t - tastenZeit, 0., .1); tastenZeit = t; auto an = [&](int a, int b = 0) { return tasten.count(a) || (b && tasten.count(b)); };
        double vor = (an('W', VK_UP) ? 1 : 0) - (an('S', VK_DOWN) ? 1 : 0), seit = (an('D', gang ? 0 : VK_RIGHT) ? 1 : 0) - (an('A', gang ? 0 : VK_LEFT) ? 1 : 0), dr = (an('E') ? 1 : 0) - (an('Q') ? 1 : 0); const bool schnell = GetKeyState(VK_SHIFT) < 0;
        if (gang) {
            gGier += ((an(VK_RIGHT) ? 1 : 0) - (an(VK_LEFT) ? 1 : 0)) * dt * 2; gHoch = std::clamp(gHoch + dr * dt * 200, -40., 900.); double v = (schnell ? 900 : 330) * dt, s = std::sin(gGier), c = std::cos(gGier); schreite(k, (vor * s + seit * c) * v, (vor * c - seit * s) * v);
            if (float b = k.bodenUnter({ gx, gy, gBoden + 64 }); k.raum({ gx, gy, gBoden + 30 }) > 0) gBoden = b;
            const double ziel = gBoden + 64 + gHoch; if (std::abs(ziel - gz) > .5) { gz += (ziel - gz) * (1 - std::exp(-dt * 12)); faehrt = true; } else gz = ziel;
        } else if (!tasten.empty()) {
            if (vor || seit) { vonHandBewegt(); double v = (schnell ? 1800 : 750) * dt / zoom, s = drei ? std::sin(gier) : 0, c = drei ? std::cos(gier) : 1; kx += float((vor * s + seit * c) * v); ky += float((vor * c - seit * s) * v); }
            if (dr && drei) gier -= dr * dt * 1.6;
        }
    }

    // ---- Zeichnen ----
    void male(ID2D1RenderTarget* rt) {
        std::lock_guard l(sperre); if (klebt() && warGross != grossAn()) vorneHalten();
        rt_ = rt; knopf_.clear(); regler_.clear(); worte_.clear(); kartenFeld = { 0, 0, 0, 0 }; malt_ = true; folge_ = 0; glasDa_ = menueNeu_ = false;
        rt->CreateSolidColorBrush(D2D1::ColorF(0), pinsel_.ReleaseAndGetAddressOf());
        rt->Clear(D2D1::ColorF(F::grund)); vx_ = vy_ = 0; kf_ = platz_ = { 0, 0, B, H };
        rollFeld_.clear(); if (klein()) { zonenAuf = false; karteBild({ 0, 0, B, H }); kopfKlein(); maleRuf(0); pinsel_.Reset(); rt_ = nullptr; malt_ = false; return; }
        rahmen(); maleLupe(); maleMenue(); maleTab();
        pinsel_.Reset(); rt_ = nullptr; malt_ = false;
    }
    void oeffneMenue(const std::wstring& id, const std::wstring& such = L"") { menue_ = {}; menue_.id = id; menue_.such = such; } // fuer die Vorschau
    ID2D1Factory* d2() { return d2_.Get(); }
    void zielWeg() { glas_.Reset(); fotoRt_ = glasRt_ = gpuRt_ = r3Rt_ = zeichenRt_ = nullptr; } // Bilder der alten Zeichenflaeche nie weiter benutzen

    // ---- Eingaben ----
    void klick(float x, float y) {
        std::function<void()> f;
        { std::lock_guard l(sperre); if (fokus == 4) uebernimmName(); const bool um1 = fokus == 6; fokus = 0; bool auf = zonenAuf; for (auto i = knopf_.rbegin(); i != knopf_.rend(); ++i) if (i->r.in(x, y)) { f = i->f; break; } tab_.reset(); if (um1) nimmNamen(); if (f) f(); if (auf && !zonenFeld_.in(x - vx_, y - vy_)) zonenAuf = false; }
        neuMalen();
    }
    bool ueberKnopf() const { for (auto i = knopf_.rbegin(); i != knopf_.rend(); ++i) if (i->r.in(mx, my)) return (bool)i->f; return false; }
    // Tab, Umschalt+Tab und Pfeile. Rueckgabe: verbraucht
    bool tabTaste(int t) {
        int nr = -1; { std::lock_guard l(sperre); if (klein() || wartetTaste) return false; const bool me = !menue_.id.empty(), quer = t == VK_LEFT || t == VK_RIGHT, pfeil = quer || t == VK_UP || t == VK_DOWN; if (t != VK_TAB && !(pfeil && !fokus && (tab_ || me))) return false;
            auto v = halte1(); if (v.empty()) return true; const int j = beiTab(v); const bool zurueck1 = t == VK_TAB ? GetKeyState(VK_SHIFT) < 0 : t == VK_LEFT || t == VK_UP;
            if (pfeil && j >= 0 && v[j].regler) { auto& g = regler_[v[j].i]; const float r1 = zurueck1 ? -1.f : 1.f;
                if (g.xy) { int& o = quer ? *g.ox : *g.oy; o = std::clamp(o + (int)r1 * 10, 0, 1000); nr = g.nr; }
                else if (quer) { const Optionen alt = opt; const int gr = groesseNeu; for (float d = .01f; d < .3f; d += .01f) { const float w = std::clamp(std::max(0.f, g.w) + r1 * d, 0.f, 1.f); g.f(w); if (memcmp(&alt, &opt, sizeof opt) || groesseNeu != gr || w <= 0 || w >= 1) break; } nr = g.nr; } }
            if (nr < 0) { if (fokus == 4) uebernimmName(); if (fokus == 6) nimmNamen(); fokus = 0; const int n = (int)v.size(), k = j < 0 ? (zurueck1 ? n - 1 : 0) : (j + (zurueck1 ? n - 1 : 1)) % n; tabZu(v[k]); if (!v[k].regler && knopf_[v[k].i].feld) fokus = knopf_[v[k].i].feld; } else reglerNr_ = nr; }
        if (nr >= 0) reglerEnde(); neuMalen(); return true;
    }
    bool tabDruck() { // Leertaste oder Enter auf dem Rahmen. Braucht die Sperre
        if (!tab_) return false; auto v = halte1(); const int j = beiTab(v); if (j < 0 || v[j].regler) return false; auto f = knopf_[v[j].i].f; const bool auf = zonenAuf, me = !menue_.id.empty(); const R4 an = menue_.an; if (f) f(); if (me) tab_ = Tab{ an, false, -1 }; if (auf && !zonenFeld_.in(v[j].ganz.x + 1 - vx_, v[j].ganz.y + 1 - vy_)) zonenAuf = false; return true;
    }
    void rad(float d) {
        if (lupe_) { std::lock_guard l(sperre); lupeAn(mx, my, lupeZ_ * std::pow(1.25f, d)); neuMalen(); return; }
        if (kartenFeld.in(mx, my)) {
            std::lock_guard l(sperre); if (gang) { double v = d * 90, s = std::sin(gGier), c = std::cos(gGier); if (auto* k = karteHier()) schreite(*k, s * v, c * v); faehrt = true; neuMalen(); return; }
            auto a = amBoden(mx, my); zoom = std::clamp(zoom * std::pow(1.2f, d), .02f, 2.5f); // was unter der Maus liegt, bleibt dort
            if (hand) if (auto b = amBoden(mx, my); a && b && weg(*a, *b) < 6000) { handZeit = uhr(); kx += float(a->x - b->x); ky += float(a->y - b->y); cx = kx; cy = ky; }
            neuMalen(); return;
        }
        std::lock_guard l(sperre); float* r1 = nullptr; for (auto& [q, w] : rollFeld_) if (q.in(mx, my)) r1 = w; if (!r1 && rollFeld_.size() == 1 && platz_.in(mx, my)) r1 = rollFeld_[0].second; if (!r1) return; // neben der Liste rollt trotzdem die Seite
        float& r = *r1;
        r = std::max(0.f, r - d * 60); neuMalen();
    }
    bool ziehbar(float x, float y) const { if (lupe_) { for (auto& k : knopf_) if (!k.punkt && k.r.in(x, y)) return false; return true; } if (!kartenFeld.in(x, y)) return false; for (auto& k : knopf_) if (!k.punkt && k.r.in(x, y)) return false; return true; }
    void losgelassen() { dreht = zonenAuf = false; neuMalen(); }
    // Links ziehen: die Karte greifen und schieben. Rechts ziehen: drehen und kippen. Im Rundgang: umsehen.
    void ziehe(float ax, float ay, float nx, float ny, bool drehen) {
        std::lock_guard l(sperre); if (lupe_) { lupeX_ += nx - ax; lupeY_ += ny - ay; neuMalen(); return; } dreht = true; const float dx = nx - ax, dy = ny - ay;
        if (gang) { gGier -= dx * .0042; gNeig = std::clamp(gNeig - dy * .0042, -1.45, 1.45); }
        else if (drehen && drei) { gier += dx * .007; neig = std::clamp(neig + dy * .006, .16, 1.55); }
        else { vonHandBewegt(); cx = kx; cy = ky; if (auto a = amBoden(ax, ay), b = amBoden(nx, ny); a && b && weg(*a, *b) < 5000) { kx += float(a->x - b->x); ky += float(a->y - b->y); cx = kx; cy = ky; } }
        neuMalen();
    }
    void taste(wchar_t c) {
        std::lock_guard l(sperre);
        if (!fokus && (c == 13 || c == L' ') && tabDruck()) { neuMalen(); return; }
        if (c == 27 && lupe_) { lupe_ = 0; neuMalen(); return; }
        if (c == 27 && !menue_.id.empty()) { const R4 an = menue_.an; menue_ = {}; if (tab_) tab_ = Tab{ an, false, -1 }; neuMalen(); return; }
        if (!fokus && !menue_.id.empty() && menue_.lang()) { auto& m = menue_; m.rolle = 0; // offene lange Liste: tippen sucht, Enter nimmt den ersten Treffer
            if (c == 8) { if (!m.such.empty()) m.such.pop_back(); } else if (c >= 32 && m.such.size() < 40) m.such += c; else if (c == 13 && !m.such.empty()) for (int i = 0; i < (int)m.v.size(); i++) if (m.passt(i)) { auto f = m.f; menue_ = {}; if (f) f(i); break; }
            neuMalen(); return; }
        if (!fokus) { if (c == 27) { tab_.reset(); if (neuP) neuP.reset(); else if (zonenAuf) zonenAuf = false; else if (gang) verlasse(); else if (ansicht != Ansicht::Karte) geheZu(Ansicht::Karte); neuMalen(); } return; }
        auto& e = eingabe[fokus];
        if (c == 8) { if (korrDa() && korr.f == fokus && !korr.feldNach.empty() && e == korr.feldNach) { const auto v = korr.feldVor; nieWieder(korr.vor); korr = {}; e = v; } else if (!e.empty()) e.pop_back(); }
        else if (c == 13) { const int f1 = fokus; fokus = 0; if (f1 == 1) nimmItem(); else if (f1 == 2) nimmOrt(); else if (f1 == 4) uebernimmName(); else if (f1 == 5) nimmNeuen(); else if (f1 == 6) nimmNamen(); else if (f1 == 3) nimmZone(); else if (f1 == 9 && ersterOrt_ && !e.empty()) starteNavi(ersterOrt_); else if (f1 == WUNSCH_FELD) wunschEnter(); }
        else if (c == 27) { if (fokus == 4) eingabe[4] = teilen.name; if (fokus == 5) { neuP.reset(); e.clear(); } if (fokus == 6) ortUm = 0; if (fokus >= 7) e.clear(); fokus = 0; }
        else if (c >= 32 && e.size() < (fokus >= 5 ? Orte::NAME : 48)) { if (c == L' ') nachWort(); e += c; }
        neuMalen();
    }
    void neuMalen() { if (hwnd) InvalidateRect(hwnd, nullptr, FALSE); }

private:
    std::set<Zeit> kiGefragt_; struct Knopf { R4 r; std::function<void()> f; bool punkt = false; int folge = 0; R4 ganz{ 0, 0, 0, 0 }; float* rolle = nullptr; R4 sicht{ 0, 0, 0, 0 }; int feld = 0; bool leiste = false; }; float eigenHoehe_ = 0; int folge_ = 0;
    struct Regler { int nr; R4 r; float x, b; std::function<void(float)> f; std::function<void(float, float)> xy; int folge = 0; R4 ganz{ 0, 0, 0, 0 }; float w = 0; int *ox = nullptr, *oy = nullptr; float* rolle = nullptr; R4 sicht{ 0, 0, 0, 0 }; float vx = 0, vy = 0; }; std::vector<Regler> regler_; int reglerNr_ = -1;
    void reglerAn(float x, float y) { for (auto& g : regler_) if (g.nr == reglerNr_) { if (g.xy) { auto f = g.xy; f(x - g.vx, y - g.vy); neuMalen(); return; } g.f(std::clamp((x - g.vx - g.x) / g.b, 0.f, 1.f)); wende(); return; } }
    struct Wort { R4 r; std::wstring s; int g; }; std::vector<Wort> worte_; bool malt_ = false;
public:
    bool protokoll = false; // nur Pruefung: was steht wo, was laesst sich druecken
    std::string stehtDa() { std::lock_guard l(sperre); std::ostringstream o; o << "S " << skala << ' ' << (int)ansicht << ' ' << werkzeug << ' ' << einstTeil << ' ' << fokus << '\n'; for (auto& w : worte_) { auto t = utf8(w.s); for (auto& c : t) if (c == '\n') c = ' '; o << "T " << w.r.x << ' ' << w.r.y << ' ' << w.r.w << ' ' << w.r.h << ' ' << w.g << ' ' << t << '\n'; } for (auto& k : knopf_) o << "K " << k.r.x << ' ' << k.r.y << ' ' << k.r.w << ' ' << k.r.h << ' ' << (k.f ? k.punkt ? 2 : 1 : 0) << ' ' << k.feld << '\n'; for (auto& g : regler_) o << "R " << g.r.x << ' ' << g.r.y << ' ' << g.r.w << ' ' << g.r.h << ' ' << g.nr << ' ' << g.w << '\n'; if (tab_) o << "F " << tab_->q.x << ' ' << tab_->q.y << ' ' << tab_->q.w << ' ' << tab_->q.h << " 0 0\n"; return o.str(); }
private:
    std::vector<Knopf> knopf_; R4 zonenFeld_{ 0, 0, 0, 0 };
    std::wstring fehler_;
    ComPtr<ID2D1Factory> d2_; ComPtr<IDWriteFactory> dw_;
    ID2D1RenderTarget* rt_ = nullptr; ComPtr<ID2D1SolidColorBrush> pinsel_;
    std::map<int, ComPtr<IDWriteTextFormat>> schrift_;
    ComPtr<ID2D1Bitmap> zeichen_; int zeichenN_ = 0; ID2D1RenderTarget* zeichenRt_ = nullptr;
    ComPtr<ID2D1Bitmap> foto_; Zeit fotoId_ = -1; std::filesystem::file_time_type fotoZeit_{}; ID2D1RenderTarget* fotoRt_ = nullptr;

    ID2D1Brush* p(UINT f, float a = 1) { pinsel_->SetColor(D2D1::ColorF(f, a)); return pinsel_.Get(); }
    static D2D1_RECT_F r(const R4& a) { return { a.x, a.y, a.x + a.w, a.y + a.h }; }
    void voll(const R4& a, UINT f, float al = 1) { rt_->FillRectangle(r(a), p(f, al)); }
    void strich(float x, float y, float x2, float y2, UINT f, float d = 1) { rt_->DrawLine({ x, y }, { x2, y2 }, p(f), d); }
    bool hatSchrift(const wchar_t* n) { static std::map<std::wstring, bool> m; auto i = m.find(n); if (i != m.end()) return i->second; ComPtr<IDWriteFontCollection> c; UINT32 k; BOOL da = FALSE; if (SUCCEEDED(dw_->GetSystemFontCollection(&c))) c->FindFamilyName(n, &k, &da); return m[n] = da; } // Windows 10 hat die neuen nicht
    // Groesse, fett, schmal.
    IDWriteTextFormat* fmt(int g, bool fett, bool schmal) {
        g = S::schrift(g);
        const bool d2 = opt.layout == L_D2; auto& f = schrift_[g * 4 + fett * 2 + schmal + (d2 ? 1000 : 0)];
        if (!f) {
            const wchar_t* art = g >= 20 ? L"Segoe UI Variable Display" : L"Segoe UI Variable Text"; if (!hatSchrift(art)) art = L"Segoe UI"; const int s1 = opt.schrift ? opt.schrift : d2; if (s1) art = s1 == 1 ? L"Bahnschrift" : L"Consolas";
            dw_->CreateTextFormat(art, nullptr, fett ? s1 || g >= 28 ? DWRITE_FONT_WEIGHT_BOLD : DWRITE_FONT_WEIGHT_SEMI_BOLD : DWRITE_FONT_WEIGHT_NORMAL, DWRITE_FONT_STYLE_NORMAL,
                schmal ? DWRITE_FONT_STRETCH_CONDENSED : DWRITE_FONT_STRETCH_NORMAL, (float)g, L"de-DE", &f);
            f->SetWordWrapping(DWRITE_WORD_WRAPPING_NO_WRAP);
            f->SetParagraphAlignment(DWRITE_PARAGRAPH_ALIGNMENT_CENTER);
            DWRITE_TRIMMING t{ DWRITE_TRIMMING_GRANULARITY_CHARACTER, 0, 0 }; ComPtr<IDWriteInlineObject> e;
            dw_->CreateEllipsisTrimmingSign(f.Get(), &e); f->SetTrimming(&t, e.Get());
        }
        return f.Get();
    }
    bool roh_ = false; // Getipptes wird nie uebersetzt
    float text(const std::wstring& s, const R4& a, int g, UINT f, Aus aus = L_, bool fett = false, bool schmal = false, bool umbruch = false) {
        if (protokoll && malt_) worte_.push_back({ a, s, g });
        ComPtr<IDWriteTextLayout> l; const std::wstring& t = roh_ ? s : T(s);
        dw_->CreateTextLayout(t.c_str(), (UINT32)t.size(), fmt(g, fett, schmal), std::max(1.f, a.w), std::max(1.f, a.h), &l);
        if (!l) return 0;
        l->SetTextAlignment(aus == L_ ? DWRITE_TEXT_ALIGNMENT_LEADING : aus == M_ ? DWRITE_TEXT_ALIGNMENT_CENTER : DWRITE_TEXT_ALIGNMENT_TRAILING);
        if (umbruch) { l->SetWordWrapping(DWRITE_WORD_WRAPPING_WRAP); l->SetParagraphAlignment(DWRITE_PARAGRAPH_ALIGNMENT_NEAR); }
        rt_->DrawTextLayout({ a.x, a.y }, l.Get(), p(f), D2D1_DRAW_TEXT_OPTIONS_CLIP);
        DWRITE_TEXT_METRICS m; l->GetMetrics(&m);
        return umbruch ? m.height : m.widthIncludingTrailingWhitespace;
    }
    std::map<IDWriteTextFormat*, std::unordered_map<std::wstring, float>> breiten_;
    float breite(const std::wstring& s, int g, bool fett = false, bool schmal = false) {
        auto* f = fmt(g, fett, schmal); auto& q = breiten_[f]; if (auto i = q.find(s); i != q.end()) return i->second; // dieselben Woerter kommen in jedem Bild vor
        const std::wstring& t = T(s); ComPtr<IDWriteTextLayout> l; dw_->CreateTextLayout(t.c_str(), (UINT32)t.size(), f, 4000, 200, &l); if (!l) return 0;
        DWRITE_TEXT_METRICS m; l->GetMetrics(&m); if (q.size() > 1500) q.clear(); return q[s] = m.widthIncludingTrailingWhitespace;
    }
    int passend(const std::wstring& s, int g, float b) { while (g > 24 && breite(s, g, true, true) > b) g -= 2; return g; } // grosse Schrift, die noch hineinpasst
    void verlauf(const R4& a, UINT f, float oben, float unten) {
        D2D1_GRADIENT_STOP st2[] = { { 0, D2D1::ColorF(f, oben) }, { .45f, D2D1::ColorF(f, oben * .62f + unten * .38f) }, { 1, D2D1::ColorF(f, unten) } };
        ComPtr<ID2D1GradientStopCollection> c; ComPtr<ID2D1LinearGradientBrush> b; rt_->CreateGradientStopCollection(st2, 3, &c); if (!c) return;
        rt_->CreateLinearGradientBrush(D2D1::LinearGradientBrushProperties({ 0, a.y }, { 0, a.y + a.h }), c.Get(), &b); if (b) rt_->FillRectangle(r(a), b.Get());
    }
    void dreieck(float x, float y, float g, bool hoch, UINT f) {
        ComPtr<ID2D1PathGeometry> q; ComPtr<ID2D1GeometrySink> k; d2_->CreatePathGeometry(&q); if (!q || FAILED(q->Open(&k))) return; float d = hoch ? -g * .6f : g * .6f;
        k->BeginFigure({ x - g, y - d }, D2D1_FIGURE_BEGIN_FILLED); k->AddLine({ x + g, y - d }); k->AddLine({ x, y + d }); k->EndFigure(D2D1_FIGURE_END_CLOSED); k->Close(); rt_->FillGeometry(q.Get(), p(f));
    }
    void zahnrad(float x, float y, float g, UINT f, UINT loch) {
        ComPtr<ID2D1PathGeometry> q; ComPtr<ID2D1GeometrySink> k; d2_->CreatePathGeometry(&q); if (!q || FAILED(q->Open(&k))) return;
        for (int i = 0; i < 32; i++) { float w = (i - 1.5f) * 6.2831853f / 32, l = i % 4 < 2 ? g * .74f : g; if (i % 4 == 2) w += .03f; if (i % 4 == 1) w -= .03f; D2D1_POINT_2F o{ x + std::cos(w) * l, y + std::sin(w) * l }; if (i) k->AddLine(o); else k->BeginFigure(o, D2D1_FIGURE_BEGIN_FILLED); }
        k->EndFigure(D2D1_FIGURE_END_CLOSED); k->Close(); rt_->FillGeometry(q.Get(), p(f)); rt_->FillEllipse({ { x, y }, g * .34f, g * .34f }, p(loch));
    }
    #include "ui_bausteine.inc"
    #include "ui_rahmen.inc"
    #include "ui_layout.inc"
#include "ui_design.inc"
public:
    static inline bool stumm = false;
    static void ton(int laut) {
        if (stumm || !laut) return; static std::vector<unsigned char> b; PlaySoundW(nullptr, nullptr, 0); b.assign(std::begin(klangFund), std::end(klangFund)); // 16 Bit, Daten ab Byte 44
        if (laut < 100) for (size_t i = 44; i + 1 < b.size(); i += 2) { int16_t v; memcpy(&v, &b[i], 2); v = int16_t(v * laut * laut / 10000); memcpy(&b[i], &v, 2); } PlaySoundW((LPCWSTR)b.data(), nullptr, SND_MEMORY | SND_ASYNC | SND_NODEFAULT);
    }
private:

public:
    #include "ui_overlay.inc"
    #include "ui_leistung.inc"
private:
    #include "ui_karte.inc"
#include "ui_karotte.inc"
    #include "ui_daten.inc"
    #include "ui_werkzeug.inc"
    #include "ui_teilen.inc"
    #include "ui_einst.inc"
    #include "ui_spick.inc"
    #include "ui_album.inc"
    #include "ui_geld.inc"
    #include "ui_imgui.inc"
};

static App app;
static ComPtr<ID2D1HwndRenderTarget> ziel;
static float dpi = 96;
static bool zieht = false; static float ziehX = 0, ziehY = 0, ziehWeg = 0; // eigene Merker, damit fremde Mausmeldungen die Ansicht nicht springen lassen

static std::filesystem::path spur; // nur --probe: schreibt je Bild Kamera und Rechenzeit mit
// Symbol neben der Uhr, nur mit "Nach dem Schliessen weiterlaufen".
// Das eigene Symbol (src/fundbuch.rc, gezeichnet von symbol/zeichne.py). Jede Groesse wird nur einmal geladen.
static HICON symbolFuer(int n) { static std::map<int, HICON> m; auto& h = m[n]; if (!h) h = (HICON)LoadImageW(GetModuleHandleW(nullptr), MAKEINTRESOURCEW(101), IMAGE_ICON, n, n, 0); return h ? h : LoadIcon(nullptr, IDI_APPLICATION); }
static void fensterSymbol(HWND h) { const UINT d = GetDpiForWindow(h); SendMessageW(h, WM_SETICON, ICON_BIG, (LPARAM)symbolFuer(GetSystemMetricsForDpi(SM_CXICON, d))); SendMessageW(h, WM_SETICON, ICON_SMALL, (LPARAM)symbolFuer(GetSystemMetricsForDpi(SM_CXSMICON, d))); }
static void uhrSymbol(HWND h, bool an) {
    static bool da = false; NOTIFYICONDATAW n{ sizeof n }; n.hWnd = h; n.uID = 1; if (!an) { if (da) Shell_NotifyIconW(NIM_DELETE, &n); da = false; return; }
    n.uFlags = NIF_ICON | NIF_MESSAGE | NIF_TIP; n.uCallbackMessage = WM_UHR; n.hIcon = symbolFuer(GetSystemMetricsForDpi(SM_CXSMICON, GetDpiForSystem())); wcscpy_s(n.szTip, App::nurMenue ? L"SCP-RP-Tool Ingame" : L"SCP-RP-Tool"); da = Shell_NotifyIconW(da ? NIM_MODIFY : NIM_ADD, &n) || Shell_NotifyIconW(NIM_ADD, &n);
}
static void schreibeFehlt() { wchar_t p[MAX_PATH]; if (!GetEnvironmentVariableW(L"FUNDBUCH_FEHLT", p, MAX_PATH)) return; std::lock_guard l(sprache::fehltM); std::ofstream f(p, std::ios::binary | std::ios::app); for (auto& x : sprache::fehlt) { auto t = utf8(x); for (auto& c : t) if (c == '\n') c = ' '; f << t << "\n"; } } // nur im Test
static void menueAuf();
static void zeigeFenster(HWND h) { if (App::nurMenue) { menueAuf(); return; } ShowWindow(h, IsIconic(h) ? SW_RESTORE : SW_SHOW); app.stelleFenster(); SetForegroundWindow(h); }
static std::filesystem::path waehleDatei(HWND h, bool speichern, const std::wstring& name) {
    ComPtr<IFileDialog> d; if (FAILED(CoCreateInstance(speichern ? CLSID_FileSaveDialog : CLSID_FileOpenDialog, nullptr, CLSCTX_INPROC_SERVER, IID_PPV_ARGS(&d)))) return {}; const std::wstring alle = T(L"Alle Dateien"); const COMDLG_FILTERSPEC f[]{ { L"SCP-RP-Tool-Funde", L"*.json" }, { alle.c_str(), L"*.*" } }; d->SetFileTypes(2, f); d->SetDefaultExtension(L"json");
    DWORD o = 0; d->GetOptions(&o); d->SetOptions(o | FOS_FORCEFILESYSTEM | FOS_PATHMUSTEXIST | (speichern ? FOS_OVERWRITEPROMPT : FOS_FILEMUSTEXIST)); d->SetTitle(T(speichern ? L"Funde exportieren" : L"Funde importieren").c_str()); if (speichern) d->SetFileName(name.c_str());
    ComPtr<IShellItem> i; PWSTR s = nullptr; if (FAILED(d->Show(h)) || FAILED(d->GetResult(&i)) || FAILED(i->GetDisplayName(SIGDN_FILESYSPATH, &s))) return {}; std::filesystem::path p(s); CoTaskMemFree(s); return p;
}
// Legt die Datei selbst in die Zwischenablage, so wie Strg+C im Ordner.
static bool kopiereDatei(HWND h, const std::filesystem::path& p) {
    std::error_code e; if (!std::filesystem::exists(p, e) || !OpenClipboard(h)) return false; EmptyClipboard(); auto s = p.wstring(); bool ok = false;
    if (HGLOBAL g = GlobalAlloc(GMEM_MOVEABLE | GMEM_ZEROINIT, sizeof(DROPFILES) + (s.size() + 2) * 2)) { auto* d = (DROPFILES*)GlobalLock(g); if (!d) { GlobalFree(g); CloseClipboard(); return false; } d->pFiles = sizeof(DROPFILES); d->fWide = TRUE; memcpy(d + 1, s.c_str(), s.size() * 2); GlobalUnlock(g); if (SetClipboardData(CF_HDROP, g)) ok = true; else GlobalFree(g); }
    CloseClipboard(); return ok;
}
static std::filesystem::path waehleOrdner(HWND h) {
    ComPtr<IFileOpenDialog> d; if (FAILED(CoCreateInstance(CLSID_FileOpenDialog, nullptr, CLSCTX_INPROC_SERVER, IID_PPV_ARGS(&d)))) return {}; DWORD o = 0; d->GetOptions(&o); d->SetOptions(o | FOS_PICKFOLDERS | FOS_FORCEFILESYSTEM | FOS_PATHMUSTEXIST); d->SetTitle(T(L"Wohin sollen die Funde?").c_str());
    ComPtr<IShellItem> i; PWSTR s = nullptr; if (FAILED(d->Show(h)) || FAILED(d->GetResult(&i)) || FAILED(i->GetDisplayName(SIGDN_FILESYSPATH, &s))) return {}; std::filesystem::path p(s); CoTaskMemFree(s); return p;
}
// Der Such-Timer ueber GMod: ein eigenes Fenster ohne Rahmen. Klicks gehen hindurch, es nimmt nie den Fokus, und beim Mitlesen laesst Windows es weg.
struct TimerFenster {
    int br = 0; /* 1 = Breach-Timer, 2 = andere SCPs, 3 = FPS und Ping, 4 = Code-Uhr */ int platz() const { return br == 5 ? 8 : br == 4 ? 6 : br == 3 ? 5 : 1 + br; } HWND h = nullptr; DWORD schutz1 = 1; App::TimerInhalt alt; std::wstring altStil; ComPtr<ID2D1DCRenderTarget> rt; bool da = false;
    void weg() { if (h && da) ShowWindow(h, SW_HIDE); da = false; }
    void ende() { rt.Reset(); eigeneFenster[platz()] = nullptr; if (h) DestroyWindow(h); h = nullptr; da = false; }
    void zeige(HMONITOR mo) { // braucht die Sperre
        if (!h) {
            WNDCLASSW wc{}; wc.lpfnWndProc = DefWindowProcW; wc.hInstance = GetModuleHandleW(nullptr); wc.lpszClassName = L"FundbuchTimer"; RegisterClassW(&wc);
            h = CreateWindowExW(WS_EX_LAYERED | WS_EX_TRANSPARENT | WS_EX_TOPMOST | WS_EX_NOACTIVATE | WS_EX_TOOLWINDOW, wc.lpszClassName, br == 5 ? L"Geld" : br == 4 ? L"Code-Uhr" : br == 3 ? L"FPS und Ping" : br == 2 ? L"Andere SCPs" : br ? L"Breach-Timer" : L"Such-Timer", WS_POPUP, 0, 0, 10, 10, nullptr, nullptr, wc.hInstance, nullptr); if (!h) return; schutz1 = 1; eigeneFenster[platz()] = h;
        }
        if (const DWORD s1 = App::stumm && GetEnvironmentVariableW(L"FUNDBUCH_SICHTBAR", nullptr, 0) ? 0 : schutz(); s1 != schutz1) { SetWindowDisplayAffinity(h, s1); schutz1 = s1; }
        auto i = br == 5 ? app.geldInhalt(true) : br == 4 ? app.codeInhalt(true) : br == 3 ? App::TimerInhalt{} : br == 2 ? app.andereInhalt(true) : br ? app.breachInhalt(true) : app.timerInhalt(); auto& o = app.opt; const int gr = br == 5 ? o.ggroesse : br == 4 ? o.cgroesse : br == 3 ? o.lgroesse : br == 2 ? o.agroesse : br ? o.bgroesse : o.tgroesse, ox = br == 5 ? o.gx : br == 4 ? o.cx : br == 3 ? o.lx : br == 2 ? o.ax : br ? o.bx : o.tx, oy = br == 5 ? o.gy : br == 4 ? o.cy : br == 3 ? o.ly : br == 2 ? o.ay : br ? o.by : o.ty; MONITORINFO mi{ sizeof mi }; if (!GetMonitorInfoW(mo, &mi)) return; const RECT s = mi.rcMonitor; UINT dx = 96, dy; GetDpiForMonitor(mo, MDT_EFFECTIVE_DPI, &dx, &dy);
        std::wostringstream st; st << gr << ' ' << o.tgrund << ' ' << o.tfarbe << ' ' << o.tfton << ' ' << ox << ' ' << oy << ' ' << o.look << ' ' << o.ton << ' ' << o.schrift << ' ' << s.left << ' ' << s.top << ' ' << s.right << ' ' << s.bottom << ' ' << dx;
        App::LBild lb; if (br == 3) { const auto w = app.leistZeig(app.leistBeispiel); lb = app.leistBild(w); if (lb.z.empty()) { weg(); return; } for (int v : { o.lwas, o.lfolge, o.lart, o.lname, o.lluft, o.lschrift, o.ldick, o.lfarbe, o.lfton, o.lnfarbe, o.lnton, o.lgrund, o.lecken, o.lrahmen, o.lkurve, w.fps, w.ping, w.tief, w.verlust }) st << ' ' << v; if (o.lkurve) for (int v : w.kurve) st << ' ' << v; }
        if (!da || !(i == alt) || st.str() != altStil) {
            alt = i; altStil = st.str(); const float k = dx / 96.f * gr / 100; const auto m = br == 3 ? D2D1::SizeF(lb.w, lb.h) : br == 4 ? app.codeMass(i) : app.timerMass(i); SIZE g{ (LONG)std::ceil(m.width * k), (LONG)std::ceil(m.height * k) };
            if (!rt && FAILED(app.d2()->CreateDCRenderTarget([] { static auto pr = D2D1::RenderTargetProperties(D2D1_RENDER_TARGET_TYPE_DEFAULT, D2D1::PixelFormat(DXGI_FORMAT_B8G8R8A8_UNORM, D2D1_ALPHA_MODE_PREMULTIPLIED)); return &pr; }(), &rt))) return;
            HDC sd = GetDC(nullptr), dc = CreateCompatibleDC(sd); BITMAPINFO bi{}; bi.bmiHeader = { sizeof(BITMAPINFOHEADER), g.cx, -g.cy, 1, 32, BI_RGB }; void* bits = nullptr; HBITMAP bm = CreateDIBSection(dc, &bi, DIB_RGB_COLORS, &bits, nullptr, 0); HGDIOBJ vor = SelectObject(dc, bm); RECT q{ 0, 0, g.cx, g.cy };
            if (SUCCEEDED(rt->BindDC(dc, &q))) {
                rt->SetDpi(96 * k, 96 * k); rt->BeginDraw(); if (br == 3) app.leistBildRt(rt.Get()); else app.timerBild(rt.Get(), i, m, br == 4); HRESULT hr = rt->EndDraw(); if (hr == D2DERR_RECREATE_TARGET) { rt.Reset(); altStil.clear(); }
                else { GdiFlush(); POINT wo{ s.left + LONG((s.right - s.left - g.cx) * (long long)ox / 1000), s.top + LONG((s.bottom - s.top - g.cy) * (long long)oy / 1000) }, null{}; BLENDFUNCTION bf{ AC_SRC_OVER, 0, 255, AC_SRC_ALPHA }; UpdateLayeredWindow(h, sd, &wo, &g, dc, &null, 0, &bf, ULW_ALPHA); }
            }
            SelectObject(dc, vor); DeleteObject(bm); DeleteDC(dc); ReleaseDC(nullptr, sd);
        }
        if (!da) { da = true; SetWindowPos(h, HWND_TOPMOST, 0, 0, 0, 0, SWP_NOMOVE | SWP_NOSIZE | SWP_NOACTIVATE | SWP_SHOWWINDOW); }
    }
};
static FadenFenster fadenFenster;
static TimerFenster timerFenster, breachFenster{ 1 }, andereFenster{ 2 }, leistFenster{ 3 }, codeFenster{ 4 }, geldFenster{ 5 };
// Die Menuetaste gilt nur, solange GMod oder das Menue vorne ist. Sonst ginge sie in keinem anderen Programm mehr. Haengt GMod, gilt sie immer, damit man auftauen kann.
static void menueTaste(HWND g) { if (App::stumm) return; static int an = 0; const HWND v = GetForegroundWindow(); const int soll = (app.opt.im || App::nurMenue) && ((g && v == g) || app.menue.vorne() || app.friert()) ? app.opt.imtaste : 0; if (soll == an) return; if (an) UnregisterHotKey(app.hwnd, 5); an = 0; app.imTasteGeht = !soll || RegisterHotKey(app.hwnd, 5, MOD_NOREPEAT, soll) != 0; if (app.imTasteGeht) an = soll; }
static void menueUm(bool ohneSpiel = false) { // ohne Sperre
    auto& m = app.menue; if (m.offen()) { if (m.fest()) m.festMachen(false); else if (app.friert()) m.zu(false); else if (app.opt.imfest && (App::stumm || gmodFenster())) m.festMachen(true); else m.zu(); return; } const HWND g = gmodFenster(); if (app.friert()) ohneSpiel = true; if (!App::stumm) { if (!g && !ohneSpiel) return; app.imVoll = MenueFenster::vollbild(); if (app.imVoll && !ohneSpiel) { if (App::nurMenue && app.bescheid) app.bescheid(L"Das Menü geht nicht im Vollbild", L"Stell GMod in den Videooptionen auf randloses Fenster."); app.neuMalen(); return; } }
    if (!m.inhalt) { m.probe = App::stumm; m.inhalt = [] { std::lock_guard l(app.sperre); app.imBild(); }; m.gebaut = [] { app.imDanach(); }; m.gewechselt = [](bool) { app.neuMalen(); }; app.imGross = [] { if (!App::stumm) zeigeFenster(app.hwnd); }; }
    m.schrift = app.opt.imschrift / 100.f; app.imOeffnet(); m.auf(g);
}
// Ingame-Exe: Klick in der Taskleiste. Geht auch ohne GMod, dann liegt das Menue ueber dem Desktop.
static void menueAuf() { if (app.menue.vorne()) return; menueUm(true); }
static void timerTakt(HWND h) {
    static long long letzte = -1; static bool vorne = false; std::lock_guard l(app.sperre); app.pruefeUhr(); auto& o = app.opt; const Zeit j = Buch::jetzt(); if (streamen != (o.stream != 0)) { streamen = o.stream != 0; app.vorneHalten(); }
    HWND g = gmodFenster(); app.mapTakt(g, j); const bool fern = app.weitWeg(), spielt = g && !fern && !IsIconic(g) && (GetForegroundWindow() == g || app.menue.vorne()); menueTaste(g); app.menue.festPruefen(g);
    app.dcTakt(); { static bool lief = g != nullptr; static Zeit fehlt = 0; if (g && !app.rundeVon && !App::stumm) app.rundeAn(j); if (g) { fehlt = 0; if (!lief) { lief = true; app.dcMelde(discord::Spiel, L"Garry's Mod gestartet", L"", 0x30D158); } } else if (lief && !fehlt) fehlt = j; else if (lief && j - fehlt > 8000) { lief = false; app.dcTakt(true); app.dcMelde(discord::Spiel, L"Garry's Mod beendet"); app.rundeAus(j); } } // beim Laden ist das Fenster manchmal kurz weg
    if (o.timer && !app.leser.ruht) { // mit einem anderen Beruf als D-Klasse ist er weg
        // Beim Einstellen steht er auch da, solange das SCP-RP-Tool auf einem anderen Bildschirm liegt.
        const HMONITOR sm = App::spielSchirm(); const bool stellt = app.ansicht == Ansicht::Werkzeug && app.werkzeug == 0 && g && IsWindowVisible(h) && !IsIconic(h) && GetForegroundWindow() == h && MonitorFromWindow(h, MONITOR_DEFAULTTONEAREST) != sm;
        if ((App::stumm && !fern) || spielt || stellt || (!o.tnur && !fern && g && !IsIconic(g))) { timerFenster.zeige(sm); if (spielt && !vorne) SetWindowPos(timerFenster.h, HWND_TOPMOST, 0, 0, 0, 0, SWP_NOMOVE | SWP_NOSIZE | SWP_NOACTIVATE); } else timerFenster.weg();
        { static Zeit gesagt = 0; const Zeit t1 = app.letzteSuche(), um1 = t1 + std::max(o.tziel, o.tart) * 60000LL; if (t1 && !app.fremd && o.tziel && j >= um1 && j < um1 + 3000 && gesagt != t1) { gesagt = t1; app.dcMelde(discord::SuchTimer, L"Such-Timer abgelaufen", z(std::max(o.tziel, o.tart)) + L" Minuten seit der letzten Suche.", 0x30D158); } }
        const Zeit t = app.letzteSuche(), um = t + std::max(o.tziel, o.tart) * 60000LL; if (t && o.tziel && o.tton && !fern && j >= um && j < um + 3000 && app.timerGemeldet != t) { app.timerGemeldet = t; App::ton(o.laut); }
    } else timerFenster.weg();
    if (app.breach.rot() && app.codeJetzt() == Code::Unbekannt) app.breach.vergissCode(j); // zu lange nichts gelesen
    if (app.breach.an()) { app.breach.takt(j); if (j - app.breachGemerkt > 10000) app.merkeBreach(); }
    { // Breach-Timer: nur als SCP. Beim Einstellen steht er mit Beispielwerten da.
        const HMONITOR sm = App::spielSchirm(); const bool stellt = app.ansicht == Ansicht::Werkzeug && app.werkzeug == 8 && g && IsWindowVisible(h) && !IsIconic(h) && GetForegroundWindow() == h && MonitorFromWindow(h, MONITOR_DEFAULTTONEAREST) != sm;
        if (o.breach && (stellt || (app.kannBreachen() && ((App::stumm && !fern) || spielt || (!o.tnur && !fern && g && !IsIconic(g)))))) { breachFenster.zeige(sm); if (spielt && !vorne) SetWindowPos(breachFenster.h, HWND_TOPMOST, 0, 0, 0, 0, SWP_NOMOVE | SWP_NOSIZE | SWP_NOACTIVATE); } else breachFenster.weg();
        static bool warReif = true; const bool reif = app.kannBreachen() && !app.breach.rot() && app.breach.aktiv >= app.breachZiel(); if (reif && !warReif && !app.fremd && app.breachGemeldet != app.breach.seit && !app.breach.freiBis) { app.breachGemeldet = app.breach.seit; app.dcMelde(discord::BreachT, L"Breach-Erlaubnis kann jetzt kommen", L"SCP-" + app.breach.nr, 0xFF9F0A); if (o.breach && o.bton) App::ton(o.laut); } warReif = reif;
    }
    app.leser.brettLesen = (bool)o.andere; app.andere.takt(j, app.codeJetzt() == Code::Rot); if (j - app.andereGemerkt > 10000 && (!app.andere.v.empty() || app.codes.jetzt.bis != app.codesGemerkt)) app.merkeAndere(); // sonst steht schon alles in den Dateien
    { const HMONITOR sm = App::spielSchirm(); const bool stellt = app.ansicht == Ansicht::Werkzeug && app.werkzeug == 9 && g && IsWindowVisible(h) && !IsIconic(h) && GetForegroundWindow() == h && MonitorFromWindow(h, MONITOR_DEFAULTTONEAREST) != sm;
        if (o.andere && (stellt || (!app.andereListe().empty() && ((App::stumm && !fern) || spielt || (!o.tnur && !fern && g && !IsIconic(g)))))) { andereFenster.zeige(sm); if (spielt && !vorne) SetWindowPos(andereFenster.h, HWND_TOPMOST, 0, 0, 0, 0, SWP_NOMOVE | SWP_NOSIZE | SWP_NOACTIVATE); } else andereFenster.weg(); }
    { // FPS und Ping, mit jedem Beruf. Gemessen wird nur, wenn man es sieht.
        const HMONITOR sm = App::spielSchirm(); const bool seite = app.ansicht == Ansicht::Werkzeug && app.werkzeug == 12 && IsWindowVisible(h) && !IsIconic(h), stellt = seite && g && GetForegroundWindow() == h && MonitorFromWindow(h, MONITOR_DEFAULTTONEAREST) != sm, zeigt = o.leist && ((App::stumm && !fern) || spielt || stellt || (!o.lnur && !fern && g && !IsIconic(g)));
        if (!App::stumm) { DWORD pid = 0; if (g) GetWindowThreadProcessId(g, &pid); app.leistung.misst(zeigt || (seite && g), pid); } auto w = app.leistung.werte(); if (!(w == app.leistJetzt)) { app.leistJetzt = std::move(w); if (seite) app.neuMalen(); } app.leistBeispiel = stellt && !spielt;
        if (zeigt) { leistFenster.zeige(sm); if (spielt && !vorne && leistFenster.h) SetWindowPos(leistFenster.h, HWND_TOPMOST, 0, 0, 0, 0, SWP_NOMOVE | SWP_NOSIZE | SWP_NOACTIVATE); } else leistFenster.weg(); }
    { // Code-Uhr, mit jedem Beruf
        const HMONITOR sm = App::spielSchirm(); const bool stellt = app.ansicht == Ansicht::Werkzeug && app.werkzeug == 13 && g && IsWindowVisible(h) && !IsIconic(h) && GetForegroundWindow() == h && MonitorFromWindow(h, MONITOR_DEFAULTTONEAREST) != sm;
        if (o.cuhr && (stellt || (app.codeDa() && ((App::stumm && !fern) || spielt || (!o.tnur && !fern && g && !IsIconic(g)))))) { codeFenster.zeige(sm); if (spielt && !vorne) SetWindowPos(codeFenster.h, HWND_TOPMOST, 0, 0, 0, 0, SWP_NOMOVE | SWP_NOSIZE | SWP_NOACTIVATE); } else codeFenster.weg(); }
    { // Geld: der naechste Schritt
        const HMONITOR sm = App::spielSchirm(); const bool stellt = app.ansicht == Ansicht::Geld && !o.wdruck && g && IsWindowVisible(h) && !IsIconic(h) && GetForegroundWindow() == h && MonitorFromWindow(h, MONITOR_DEFAULTTONEAREST) != sm;
        if (o.geldan && (stellt || (app.geldDa() && ((App::stumm && !fern) || spielt || (!o.tnur && !fern && g && !IsIconic(g)))))) { geldFenster.zeige(sm); if (spielt && !vorne) SetWindowPos(geldFenster.h, HWND_TOPMOST, 0, 0, 0, 0, SWP_NOMOVE | SWP_NOSIZE | SWP_NOACTIVATE); } else geldFenster.weg(); }
    app.eingaengeTakt();
    app.rechneWeg(); fadenFenster.setze((App::stumm && !fern) || spielt ? app.fadenDaten() : FadenDaten{}, App::stumm);
    { const Zeit vor = app.nlru.bis; const bool eben = app.nlru.takt(j, (Zeit)GetTickCount64()); if (eben && o.nlr) app.dcMelde(discord::Nlr, L"New Life Rule vorbei", L"", 0x30D158); if (eben && o.nlr && o.nlrton) App::ton(o.laut); if (app.nlru.bis != vor) { app.merkeNlr(); app.neuMalen(); } }
    vorne = spielt;
    if (app.nimmtAuf && !app.demo) { if (g) app.ohneSpiel = 0; else if (!app.ohneSpiel) app.ohneSpiel = j; else if (j - app.ohneSpiel > 60000) app.aufnahme(false); } // GMod ist zu
    if (j / 1000 != letzte) { letzte = j / 1000; if (app.nimmtAuf || app.nlrLaeuft() || app.ansicht == Ansicht::Werkzeug || app.ansicht == Ansicht::Geld) app.neuMalen(); }
}
// Liegt GMod ganz ueber dem Fenster, sieht man davon nichts. Dann reicht ein Bild pro Sekunde. Taucht es wieder auf, kommt sofort ein frisches.
static ULONGLONG gemalt = 0; static bool warVerdeckt = false;
static bool verdeckt(HWND h) {
    if (streamen || IsIconic(h) || (GetWindowLongPtrW(h, GWL_EXSTYLE) & WS_EX_TOPMOST)) return false; const HWND g = gmodFenster(); if (!g || IsIconic(g) || GetForegroundWindow() != g) return false;
    auto r = [](HWND f, RECT& q) { return SUCCEEDED(DwmGetWindowAttribute(f, DWMWA_EXTENDED_FRAME_BOUNDS, &q, sizeof q)) || GetWindowRect(f, &q); }; RECT a, b, s; return r(h, a) && r(g, b) && IntersectRect(&s, &a, &b) && EqualRect(&s, &a);
}
static void maleBald(HWND h) { if (const ULONGLONG t = GetTickCount64() - gemalt; t < 1000 && verdeckt(h)) { warVerdeckt = true; SetTimer(h, 2, UINT(1001 - t), nullptr); return; } InvalidateRect(h, nullptr, FALSE); }
static LRESULT CALLBACK proc(HWND h, UINT m, WPARAM w, LPARAM l) {
    static const UINT leisteNeu = RegisterWindowMessageW(L"TaskbarCreated"); if (m == leisteNeu) { if (app.opt.tray) uhrSymbol(h, true); return 0; }
    auto px = [](int v) { return v * 96.f / (dpi * app.skala); };
    switch (m) {
    case WM_CREATE: {
        dpi = (float)GetDpiForWindow(h); BOOL an = TRUE; DwmSetWindowAttribute(h, 20, &an, sizeof an); fensterSymbol(h);
        return 0;
    }
    case WM_SIZE: if (ziel) ziel->Resize({ LOWORD(l), HIWORD(l) }); InvalidateRect(h, nullptr, FALSE); return 0;
    case WM_FENSTER: app.stelleFenster(); if (!App::stumm) uhrSymbol(h, app.opt.tray); return 0;
    case WM_TEILEN: { // Fenster zum Auswaehlen nie mit geschlossener Sperre oeffnen
        const auto probe1 = app.standard / L"austausch.json"; std::wstring n; std::filesystem::path da; { std::lock_guard g(app.sperre); app.uebernimmName(); app.fokus = 0; n = app.exportName(); da = app.teilenDatei; }
        if (w == 4) { app.setzeGemeinsam({}); app.neuMalen(); return 0; } if (w == 3) { auto o = App::stumm ? app.standard.parent_path() / L"gemeinsam" : waehleOrdner(h); if (!o.empty()) app.setzeGemeinsam(o); app.neuMalen(); return 0; }
        if (w == 2) { if (!App::stumm && kopiereDatei(h, da)) app.kopiertDatei = true; } else if (auto p = App::stumm ? probe1 : waehleDatei(h, !w, n); !p.empty()) { if (w) app.importiere({ p }); else app.exportiere(p); } app.neuMalen(); return 0; }
    case WM_DROPFILES: { auto d = (HDROP)w; std::vector<std::filesystem::path> v; for (UINT i = 0, k = std::min(20u, DragQueryFileW(d, 0xFFFFFFFF, nullptr, 0)); i < k; i++) { std::wstring s(DragQueryFileW(d, i, nullptr, 0) + 1, 0); s.resize(DragQueryFileW(d, i, s.data(), (UINT)s.size())); v.push_back(s); } DragFinish(d); if (!v.empty()) app.importiere(v); app.neuMalen(); return 0; }
    case WM_ORT: { auto z = w ? app.standard : App::stumm ? app.standard.parent_path() / L"umzugsziel" : waehleOrdner(h); if (!z.empty()) app.zieheUm(z); app.neuMalen(); return 0; }
    case WM_UHR:
        if (l == WM_LBUTTONUP) zeigeFenster(h);
        else if (l == WM_RBUTTONUP) { HMENU me = CreatePopupMenu(); AppendMenuW(me, MF_STRING, 1, T(L"Öffnen").c_str()); AppendMenuW(me, MF_STRING, 2, T(L"Beenden").c_str()); POINT q; GetCursorPos(&q); SetForegroundWindow(h); int n = TrackPopupMenu(me, TPM_RETURNCMD | TPM_RIGHTBUTTON, q.x, q.y, 0, h, nullptr); DestroyMenu(me); if (n == 1) zeigeFenster(h); else if (n == 2) DestroyWindow(h); }
        return 0;
    case WM_ENDE: DestroyWindow(h); return 0;
    case WM_SYSCOMMAND: if (App::nurMenue && ((w & 0xFFF0) == SC_RESTORE || (w & 0xFFF0) == SC_MAXIMIZE)) { menueAuf(); return 0; } break;
    case WM_CLOSE: if (app.opt.tray && !App::stumm && !App::nurMenue) { ShowWindow(h, SW_HIDE); return 0; } break;
    case WM_DPICHANGED: {
        dpi = HIWORD(w); fensterSymbol(h); auto* q = (RECT*)l; if (app.klebt()) { if (ziel) ziel->SetDpi(dpi, dpi); app.vorneHalten(); return 0; }
        SetWindowPos(h, nullptr, q->left, q->top, q->right - q->left, q->bottom - q->top, SWP_NOZORDER | SWP_NOACTIVATE); return 0;
    }
    case WM_GETMINMAXINFO: { if (app.festgeklebt) break; auto* i = (MINMAXINFO*)l; UINT d = GetDpiForWindow(h); if (!d) d = 96; i->ptMinTrackSize = { MulDiv(1040, d, 96), MulDiv(720, d, 96) }; return 0; }
    case WM_PAINT: {
        PAINTSTRUCT ps; BeginPaint(h, &ps); gemalt = GetTickCount64();
        RECT r; GetClientRect(h, &r);
        if (r.right < 1 || r.bottom < 1) { EndPaint(h, &ps); return 0; } // minimiert: nichts zu malen, und der Massstab waere null
        if (!ziel) app.d2()->CreateHwndRenderTarget(D2D1::RenderTargetProperties(D2D1_RENDER_TARGET_TYPE_DEFAULT, D2D1::PixelFormat(), dpi, dpi),
            D2D1::HwndRenderTargetProperties(h, { (UINT32)r.right, (UINT32)r.bottom }), &ziel);
        if (ziel) {
            // Alles waechst mit dem Fenster, dazu kommt die eigene Schriftgroesse. Nie so gross, dass etwas nicht mehr hineinpasst.
            float bw = r.right * 96.f / dpi, bh = r.bottom * 96.f / dpi, gr = std::clamp(std::min(bw / 1360, bh / 850), 1.f, 1.6f);
            app.skala = std::min(gr * app.opt.groesse / 100.f, std::min(bw / 1020, bh / 660)); if (app.klein()) app.skala = std::clamp(bw / 440 * app.opt.groesse / 100.f, .7f, 2.f); ziel->SetDpi(dpi * app.skala, dpi * app.skala);
            app.B = px(r.right); app.H = px(r.bottom); if (!app.demo) app.st = app.leser.status();
            double t0 = uhr(); ziel->BeginDraw(); app.male(ziel.Get());
            if (!spur.empty()) { std::ofstream f(spur, std::ios::app); char b[200]; sprintf_s(b, "%.3f %.0f %.0f %.0f %.1f %d %.2f\n", t0, app.cx, app.cy, app.cz, (uhr() - t0) * 1000, (int)app.faehrt, app.momentKraft()); f << b; sprintf_s(b, "%.3f %.3f %.3f %d %d %.0f %.0f %.0f\n", app.zoom, app.gier, app.neig, (int)app.hand, (int)app.gang, app.gx, app.gy, app.gz); std::ofstream(spur.parent_path() / L"kamera.txt") << b; }
            if (app.protokoll) { auto t = app.stehtDa(); const auto p1 = app.buch.ordner / L"texte.neu"; std::ofstream(p1, std::ios::binary) << t; std::error_code e; std::filesystem::rename(p1, app.buch.ordner / L"texte.txt", e); }
            if (ziel->EndDraw() == D2DERR_RECREATE_TARGET) { ziel.Reset(); app.zielWeg(); InvalidateRect(h, nullptr, FALSE); }
            if (int t = app.takt()) SetTimer(h, 2, t, nullptr); else KillTimer(h, 2);
        }
        EndPaint(h, &ps); return 0;
    }
    case WM_ERASEBKGND: return 1;
    case WM_NEU: maleBald(h); return 0;
    case WM_MOUSEMOVE: {
        float nx = px(GET_X_LPARAM(l)), ny = px(GET_Y_LPARAM(l));
        if (zieht && !(w & (MK_LBUTTON | MK_RBUTTON | MK_MBUTTON))) { zieht = false; app.losgelassen(); }
        if (zieht && (w & (MK_LBUTTON | MK_RBUTTON | MK_MBUTTON))) { { ziehWeg += std::abs(nx - ziehX) + std::abs(ny - ziehY); app.ziehe(ziehX, ziehY, nx, ny, (w & (MK_RBUTTON | MK_MBUTTON | MK_SHIFT)) != 0); ziehX = nx; ziehY = ny; } }
        if (app.reglerAktiv() && (w & MK_LBUTTON)) app.reglerZieh(nx, ny);
        app.mx = nx; app.my = ny;
        if (!App::stumm) { TRACKMOUSEEVENT t{ sizeof t, TME_LEAVE, h, 0 }; TrackMouseEvent(&t); } // im Test ist die echte Maus woanders
        InvalidateRect(h, nullptr, FALSE); return 0;
    }
    case WM_MOUSELEAVE: app.mx = app.my = -1; InvalidateRect(h, nullptr, FALSE); return 0;
    case WM_SETCURSOR: if (LOWORD(l) == HTCLIENT) { SetCursor(LoadCursor(nullptr, app.ueberKnopf() ? IDC_HAND : IDC_ARROW)); return TRUE; } break;
    case WM_KEYDOWN: case WM_SYSKEYDOWN: if (app.imWartet_ || app.wartetTaste) { MSG q; PeekMessageW(&q, h, WM_CHAR, WM_CHAR, PM_REMOVE); /* das Zeichen dazu verfaellt, sonst springt Esc auch noch zur Karte */ if (app.imWartet_) app.imNeueTaste((int)w); else app.neueTaste((int)w); return 0; } if (m == WM_KEYDOWN && app.tabTaste((int)w)) return 0; if (m == WM_KEYDOWN && app.halte((int)w, true)) return 0; break;
    case WM_KEYUP: app.halte((int)w, false); break;
    case WM_SETTINGCHANGE: { std::lock_guard g(app.sperre); app.wende(); } break; // Windows wechselt zwischen hell und dunkel
    case WM_KILLFOCUS: app.tastenLos(); break;
    case WM_LBUTTONDBLCLK: if (float x = px(GET_X_LPARAM(l)), y = px(GET_Y_LPARAM(l)); app.ziehbar(x, y)) { app.doppel(x, y); return 0; } [[fallthrough]];
    case WM_LBUTTONDOWN: if (app.reglerStart(px(GET_X_LPARAM(l)), px(GET_Y_LPARAM(l)))) { SetCapture(h); return 0; } zieht = app.ziehbar(px(GET_X_LPARAM(l)), px(GET_Y_LPARAM(l))); if (zieht) { SetCapture(h); ziehWeg = 0; ziehX = px(GET_X_LPARAM(l)); ziehY = px(GET_Y_LPARAM(l)); return 0; } app.klick(px(GET_X_LPARAM(l)), px(GET_Y_LPARAM(l))); return 0;
    case WM_RBUTTONDOWN: case WM_MBUTTONDOWN: app.mx = px(GET_X_LPARAM(l)); app.my = px(GET_Y_LPARAM(l)); zieht = app.ziehbar(app.mx, app.my); ziehX = app.mx; ziehY = app.my; ziehWeg = 0; if (zieht) SetCapture(h); return 0;
    case WM_LBUTTONUP: case WM_RBUTTONUP: case WM_MBUTTONUP: if (app.reglerAktiv()) { app.reglerEnde(); ReleaseCapture(); return 0; } if (zieht) { zieht = false; ReleaseCapture(); app.losgelassen(); if (m == WM_LBUTTONUP && ziehWeg < 4) app.klick(px(GET_X_LPARAM(l)), px(GET_Y_LPARAM(l))); if (m == WM_RBUTTONUP && ziehWeg < 4) app.rechtsklick(px(GET_X_LPARAM(l)), px(GET_Y_LPARAM(l))); } return 0;
    case WM_CAPTURECHANGED: app.reglerEnde(); return 0; // Ziehen endet erst, wenn wirklich keine Taste mehr gedrueckt ist
    case WM_MOUSEWHEEL: { POINT q{ GET_X_LPARAM(l), GET_Y_LPARAM(l) }; ScreenToClient(h, &q); app.mx = px(q.x); app.my = px(q.y); } app.rad(GET_WHEEL_DELTA_WPARAM(w) / 120.f); return 0;
    case WM_MENUE: menueUm(); return 0;
    case WM_HOTKEY: if (w == 5) { menueUm(); return 0; } if (w == 4) app.ortTaste(); else if (w == 2) app.starteTimer(); else if (w == 3) { { std::lock_guard g(app.sperre); app.aufnahme(!app.nimmtAuf); } app.neuMalen(); } else app.naechsteZone(); return 0;
    case WM_TIMER: if (w == 3) { timerTakt(h); if (warVerdeckt && !verdeckt(h)) { warVerdeckt = false; InvalidateRect(h, nullptr, FALSE); } return 0; } if (w == 2) { KillTimer(h, 2); if (!IsIconic(h)) maleBald(h); return 0; } if (app.opt.vorne) app.stelleFenster(); { std::lock_guard g(app.sperre); if (app.ungespeichert) { app.sichern(); app.neuMalen(); } return 0; } // war gesperrt, noch einmal versuchen
    case WM_CHAR: app.taste((wchar_t)w); return 0;

    case WM_DESTROY: uhrSymbol(h, false); PostQuitMessage(0); return 0;
    }
    return DefWindowProcW(h, m, w, l);
}

static void verbinde(HWND h) {
    app.leser.clips.kennt = [](const std::wstring& n) { std::lock_guard l(app.sperre); return app.richtig(n); };
    app.leser.clips.foto = [h](Zeit id, const Bild& b) { std::filesystem::path p; { std::lock_guard l(app.sperre); if (app.opt.fotos && app.buch.finde(id)) p = app.buch.bild(id); } if (!p.empty()) { speichereBild(b, p, GUID_ContainerFormatJpeg); PostMessageW(h, WM_NEU, 0, 0); } };
    app.leser.clips.film = [h](Zeit id, const clip::Film& f) { std::filesystem::path o; { std::lock_guard l(app.sperre); if (app.opt.clips && app.buch.finde(id)) o = app.buch.ordner; } if (!o.empty()) clip::speichere(f, clip::datei(o, id)); { std::lock_guard l(app.sperre); app.raeumeClips(); app.filmNeu = true; app.nochmalBilder_.erase(id); if (app.lokalFragt.count(id)) { if (app.dcWartet.count(id)) app.dcWartet[id] = Buch::jetzt() + 120000; } else app.dcBereit(id); } PostMessageW(h, WM_NEU, 0, 0); };
    app.leser.clips.unklar = [](Zeit id, const std::wstring& ort, std::vector<Bild> v, bool schild) { std::lock_guard l(app.sperre); app.lokalFrage(id, ort, v, schild); };
    app.lokalKi.kennt = [](const std::wstring& n) { std::lock_guard l(app.sperre); return app.richtig(n); };
    app.lokalKi.antwort = [h](const lokal::Frage& f, const std::wstring& n) { { std::lock_guard l(app.sperre); app.lokalAntwort(f.id, n, f.waffe, f.gelesen, f.nochmal); } PostMessageW(h, WM_NEU, 0, 0); };
    app.lokalKi.geaendert = [h] { static std::atomic<bool> warDa = true; const bool da = app.lokalKi.da(); if (da && !warDa.exchange(true)) { std::lock_guard l(app.sperre); app.lokalAlte(); } if (!da) warDa = false; PostMessageW(h, WM_NEU, 0, 0); };
    app.bote.geaendert = [h] { PostMessageW(h, WM_NEU, 0, 0); };
    app.leser.clips.name = [h](Zeit id, const std::wstring& n, bool waffe, bool kasten, int stimmen) {
        { std::lock_guard l(app.sperre); auto* s = app.buch.finde(id); if (!s || app.vonHandId.count(id)) return; const auto vor = s->item;
          if (vor.empty() || gleicherName(vor, n)) { if (app.richtig(vor) == vor && !vor.empty()) return; app.buch.benenne(id, n, waffe, false); if (s->item != n && app.richtig(n) == n) app.buch.verbessere(id, n, waffe); }
          else if (stimmen >= 3 && !app.sicherId.count(id)) app.buch.verbessere(id, n, waffe); else return;
          if (s->item == vor) return; if (kasten && stimmen >= 3) app.sicherId.insert(id); app.sichern(); if (app.moment.id == id && app.opt.licht) app.moment.t = std::max(app.moment.t, uhr() - .45);
          if (app.wahl == id && !app.fokus) { if (s->offen()) app.waehle(id); else app.naechsterOffener(); } }
        PostMessageW(h, WM_NEU, 0, 0);
    };
    app.leser.geaendert = [h] { PostMessageW(h, WM_NEU, 0, 0); };
    // Neue Suche ins Buch. Der Blick sagt, vor welchem Schrank man stand. Braucht die Sperre.
    static auto trageEin = [](const std::wstring& o, Erg e, const std::wstring& i, Zeit t, std::optional<Ort3> pos, std::optional<Strahl> blick) {
        Zeit id = app.buch.neu(o, e, i, t, app.zoneFuer(pos), pos); auto* s = app.buch.finde(id); auto* k = app.karten.jetzt();
        if (k && pos) { s->karte = k->name; s->blick = blick; if (blick) app.schraenke.merke(*k, s->ort, *blick); }
        if (k && pos) if (auto* c = app.schraenke.zu(*s, k->name)) { app.sperren.gesucht(c->id, Buch::jetzt(), c->ort); app.sperren.merke(app.buch.ordner, Buch::jetzt()); app.ziel1T = 0; }
        if (e == Erg::Fund) { if (app.opt.klang) App::ton(app.opt.laut); app.starteMoment(id); }
        app.sichern(); app.dcNeu(id, e); return id;
    };
    app.leser.gefunden = [h](std::wstring o, Erg e, std::wstring i, std::optional<Ort3> pos, std::optional<Strahl> blick, bool& frage) {
        Zeit id; { std::lock_guard l(app.sperre); id = trageEin(o, e, i, Buch::jetzt(), pos, blick); if (auto* s = app.buch.finde(id)) frage = s->offen(); }
        PostMessageW(h, WM_NEU, 0, 0); return id;
    };
    app.leser.gesehen = [h](const std::wstring& o, const Strahl& s) -> std::filesystem::path {
        std::filesystem::path foto; bool neu = false;
        { std::lock_guard l(app.sperre); auto* k = app.karten.jetzt(); if (!k) return {};
          if (o.empty()) app.schraenke.nichts(*k, s); else { app.schraenke.merke(*k, o, s); if (!schrankArt(o).sicher) { std::error_code e; auto f = app.buch.ordner / L"behaelter" / (norm(o) + L".jpg"); if (!norm(o).empty() && !std::filesystem::exists(f, e)) foto = f; } }
          neu = app.schraenke.neu; if (neu) app.schrankNeu = app.schrankLive = true; if (neu) app.schraenke.speichere(app.buch.ordner / L"schraenke.csv"); }
        if (neu) PostMessageW(h, WM_NEU, 0, 0); return foto;
    };
    app.leser.bekannt = [](const std::wstring& n) {
        std::lock_guard l(app.sperre); for (auto& a : schrankArten()) if (a.sicher && gleicherName(n, a.wort)) return true;
        for (auto& q : app.schraenke.liste) if (gleicherName(q.ort, n)) return true; for (auto& s : app.buch.liste) if (gleicherName(s.ort, n)) return true; for (auto& p : app.teilen.personen) for (auto& c : p.schraenke) if (gleicherName(c.ort, n)) return true; return false;
    };
    app.leser.kiAn = [] { std::lock_guard l(app.sperre); return app.kiDarf(); };
    app.leser.kiBilder = [h](KiBilder b) {
        KiFrage f; f.id = b.id; f.zeit = b.zeit; f.ort = b.ort; f.verpasst = b.verpasst; f.pos = b.pos; f.blick = b.blick; for (auto& q : b.bilder) if (auto j = alsJpeg(q); !j.empty()) f.bilder.push_back(std::move(j));
        { std::lock_guard l(app.sperre); if (auto* s = b.id ? app.buch.finde(b.id) : nullptr; s && app.opt.ki == 1 && !App::kiOffen(*s)) return; app.kiFrage(std::move(f)); } PostMessageW(h, WM_NEU, 0, 0);
    };
    app.ki.geaendert = [h] { PostMessageW(h, WM_NEU, 0, 0); };
    app.ki.antwort = [h](const KiFrage& f, const KiAntwort& a) {
        {
            std::lock_guard l(app.sperre); app.kiTag(); app.opt.kikosten += (int)std::lround(a.cent * 100); app.opt.merke(app.buch.optionen); Zeit id = f.id;
            if (a.gut && f.verpasst && a.sicher == 2 && a.erg != Erg::Unklar) { // der eingebaute Leser hat diese Suche verpasst
                bool doppelt = false; for (auto& s : app.buch.liste) doppelt |= std::abs(s.id - f.zeit) < 15000 && gleicherName(s.ort, f.ort); if (!doppelt) id = trageEin(f.ort, a.erg, L"", f.zeit, f.pos, f.blick);
            }
            if (auto* s = a.gut && id ? app.buch.finde(id) : nullptr; s && !app.vonHandId.count(id)) {
                if (s->erg == Erg::Unklar && (a.sicher == 2 || (a.erg == Erg::Fund && a.sicher && !a.item.empty()))) s->erg = a.erg;
                if (s->erg == Erg::Fund && a.erg == Erg::Fund && !a.item.empty() && a.sicher) {
                    const bool gleich = !s->item.empty() && gleicherName(s->item, a.item);
                    if (s->item.empty() || gleich || (a.sicher == 2 && !app.sicherId.count(id))) { // sicher Gelesenes bleibt, wie es ist
                        if (!gleich && !s->item.empty()) { auto alt = s->item; s->item.clear(); bool noch = false; for (auto& q : app.buch.liste) noch |= q.item == alt; if (!noch) app.buch.waffen.erase(alt); }
                        if (app.buch.benenne(id, a.item, a.waffe, a.sicher == 2 && !app.sicherId.count(id)) && app.moment.id == id && app.opt.licht) app.moment.t = std::max(app.moment.t, uhr() - .45);
                    }
                }
                if (app.wahl == id && !app.fokus) { if (s->offen()) app.waehle(id); else app.naechsterOffener(); }
            }
            app.sichern();
        }
        PostMessageW(h, WM_NEU, 0, 0);
    };
    app.leser.ort = [h](Ort3 p) {
        { std::lock_guard l(app.sperre); app.karten.sieh(p); app.merkeWeg(p); app.sieheUm(p); app.hierT = uhr(); if (app.hier && weg(*app.hier, p) < 6) return; app.hier = p; }
        PostMessageW(h, WM_NEU, 0, 0);
    };
    app.leser.nlr = [h](Zeit bis) { app.neueNlr(bis); PostMessageW(h, WM_NEU, 0, 0); }; app.leser.ohneNlr = [h](Zeit lang) { if (app.ohneNlr(lang)) PostMessageW(h, WM_NEU, 0, 0); };
    app.leser.code = [h](Code c) { if (app.neuerCode(c)) PostMessageW(h, WM_NEU, 0, 0); };
    app.leser.brett = [h](const Brett& b) { bool neu; { std::lock_guard g(app.sperre); app.pruefeUhr(); neu = app.andere.sieh(b, Buch::jetzt(), app.codeJetzt() == Code::Rot); if (neu) app.merkeAndere(); } if (neu) PostMessageW(h, WM_NEU, 0, 0); };
    app.leser.wechsel = [h](const BrettZeile& b) { { std::lock_guard g(app.sperre); app.pruefeUhr(); if (!app.andere.wechsel(b, Buch::jetzt(), app.codeJetzt() == Code::Rot)) return; app.merkeAndere(); } PostMessageW(h, WM_NEU, 0, 0); };
    app.leser.gesperrt = [h](const std::wstring& o, const Strahl& s, int sek) { { std::lock_guard l(app.sperre); auto* k = app.karten.jetzt(); auto* c = k ? app.schraenke.imBlick(k->name, L"", s, Schraenke::reichweite(*k, s)) : nullptr; if (!c || !gleicherName(c->ort, o)) return; const Zeit j = Buch::jetzt(); const bool neu = !app.sperren.zu(c->id, j); app.sperren.gelesen(c->id, sek, j, o); if (!neu) return; app.sperren.merke(app.buch.ordner, j); app.ziel1T = 0; } PostMessageW(h, WM_NEU, 0, 0); }; app.leser.freigabe = [h] { app.neueFreigabe(); PostMessageW(h, WM_NEU, 0, 0); };
    app.leser.lager = [h](const std::vector<std::wstring>& v) { { std::lock_guard l(app.sperre); if (!app.neuesLager(v)) return; } PostMessageW(h, WM_NEU, 0, 0); }; app.leser.vip = [h](bool an) { { std::lock_guard l(app.sperre); if (!app.neuesVip(an)) return; } PostMessageW(h, WM_NEU, 0, 0); };
    app.leser.beruf = [h](std::wstring b) { app.neuerBeruf(b); PostMessageW(h, WM_NEU, 0, 0); };
    app.leser.leben = [h](Leben n) { app.neuesLeben(n); PostMessageW(h, WM_NEU, 0, 0); };
    app.leser.benannt = [h](Zeit id, std::wstring n, bool waffe, bool sicher) {
        {
            std::lock_guard l(app.sperre); if (auto q = app.richtig(n); !q.empty()) n = q;
            if (app.buch.benenne(id, n, waffe, sicher)) {
                if (sicher) app.sicherId.insert(id);
                app.sichern(); auto* s = app.buch.finde(id);
                if (app.moment.id == id && app.opt.licht) app.moment.t = std::max(app.moment.t, uhr() - .45); // Name kam nach: Schild noch einmal voll zeigen
                if (app.wahl == id && !app.fokus) { if (s->offen()) app.waehle(id); else app.naechsterOffener(); }
            }
        }
        PostMessageW(h, WM_NEU, 0, 0);
    };
}

// Im Hintergrund, damit das Fenster sofort da ist.
static void ladeKarten(HWND h) {
    auto k = Karte::alle(steamOrdner());
    { std::lock_guard l(app.sperre); app.karten.nimm(std::move(k)); if (app.hier) app.karten.sieh(*app.hier); int n = 0; for (auto& q : app.karten.karten) n += trageNach(app.buch, q); if (n) app.sichern(); }
    if (h) PostMessageW(h, WM_NEU, 0, 0);
}

// Waffen und Aufsaetze aus dem Cache von GMod. Kommt beim Spielen etwas Neues dazu, wird neu gelesen, sobald eine Minute Ruhe ist.
static void ladeWaffendaten(HWND h, const std::atomic<bool>* ende) {
    auto d = std::make_shared<waffen::Daten>(waffen::lade(waffen::ordner(spielstart::dateien()), ende)); if (ende && *ende) return;
    { std::lock_guard l(app.sperre); if (!d->waffen.empty() || !app.wd_) app.wd_ = std::move(d); app.wGeladen_ = true; } if (h) PostMessageW(h, WM_NEU, 0, 0);
}
static const HANDLE schlussE = CreateEventW(nullptr, TRUE, FALSE, nullptr); // geht beim Beenden an, darauf warten die Hintergrundfaeden
static void waechterWaffen(HWND h, std::atomic<bool>& ende) {
    auto stand = [] { std::filesystem::file_time_type t{}; std::error_code e; for (auto& o : waffen::ordner(spielstart::dateien())) t = std::max(t, std::filesystem::last_write_time(o, e)); return t; };
    auto da = stand(), vor = da; ladeWaffendaten(h, &ende);
    while (!ende) { WaitForSingleObject(schlussE, 60000); if (ende) return; const auto n = stand(); if (n != da && n == vor) { da = n; ladeWaffendaten(h, &ende); } vor = n; }
}

// Baut das 3D-Modell der gezeigten Karte oder holt das fertige aus dem Datenordner.
static bool ladeModell(HWND h, std::atomic<bool>& ende) {
    const Karte* k = nullptr; std::filesystem::path daten; { std::lock_guard l(app.sperre); daten = app.buch.ordner; k = app.karteHier(); if (!k || app.gpuKarte == k->name) return false; }
    std::error_code e; wchar_t um[MAX_PATH]{}; GetEnvironmentVariableW(L"FUNDBUCH_MODELLE", um, MAX_PATH); auto ort = (um[0] ? std::filesystem::path(um) : daten / L"Modelle") / (k->name + L".modell");
    std::string schl = utf8(k->name) + "|" + std::to_string(std::filesystem::file_size(k->paket, e)) + "|" + std::to_string(std::filesystem::last_write_time(k->paket, e).time_since_epoch().count());
    auto sag = [&](int p) { if (app.modellStand.exchange(p) != p && h) PostMessageW(h, WM_NEU, 0, 0); }; auto m = std::make_unique<Modell>(); std::wstring fehler;
    try {
    if (!m->lies(ort, schl)) {
        *m = {}; sag(0); Modellbau b; b.halt = &ende; b.behaelter = schrankModelle(); b.stand = [&](float f) { sag((int)(f * 100)); }; bool ok = false; try { ok = b.baue(*k, steamOrdner(), *m); } catch (const std::exception&) {}
        if (ende) return false; if (ok) m->schreibe(ort, schl); else fehler = L"Diese Karte ließ sich nicht vollständig lesen.";
    }
    } catch (const std::exception&) { fehler = L"Dafür ist gerade zu wenig Speicher frei."; }
    auto g = std::make_shared<Gpu3D>(); try { if (fehler.empty() && (!g->start() || !g->lade(*m))) fehler = L"Die Grafikkarte macht nicht mit."; } catch (const std::exception&) { fehler = L"Dafür ist gerade zu wenig Speicher frei."; }
    { std::lock_guard l(app.sperre); app.gpuKarte = k->name; app.gpu = fehler.empty() ? g : nullptr; app.modellFehler = fehler; } app.modellStand = -1; if (h) PostMessageW(h, WM_NEU, 0, 0); return true;
}

// Beispieldaten nur fuer Vorschau und Test, landen nie im echten Buch.
static void beispiel(Buch& b) {
    std::mt19937 g(7); struct O { const wchar_t* n; int zahl; double fund, muell; std::vector<std::pair<const wchar_t*, double>> i; };
    std::vector<O> o{ { L"Mülleimer", 142, .34, .45, { { L"Batterie", 5 }, { L"Plastikflasche", 6 }, { L"Klebeband", 3 }, { L"Keycard Level 1", 1.4 }, { L"Messer", .7 } } },
                      { L"Spind", 58, .55, .15, { { L"Klebeband", 4 }, { L"Geld", 5 }, { L"Keycard Level 2", 1 }, { L"Taschenlampe", 3 } } },
                      { L"Aktenschrank", 21, .4, .3, { { L"Dokument", 5 }, { L"Geld", 2 } } } };
    Zeit t = Buch::jetzt() - 86400000LL * 3; std::uniform_real_distribution<> u(0, 1);
    std::vector<int> folge; for (int i = 0; i < 3; i++) folge.insert(folge.end(), o[i].zahl, i);
    std::shuffle(folge.begin(), folge.end(), g);
    for (int i : folge) {
        t += 40000 + (Zeit)(u(g) * 900000); double p = u(g); Erg e = p < o[i].fund ? Erg::Fund : p < o[i].fund + o[i].muell ? Erg::Muell : Erg::Nichts;
        std::wstring it;
        if (e == Erg::Fund) { double s = 0; for (auto& q : o[i].i) s += q.second; double k = u(g) * s; for (auto& q : o[i].i) { if ((k -= q.second) <= 0) { it = q.first; break; } } }
        bool hcz = u(g) < .4, stand = !hcz && u(g) < .2; if (hcz && e != Erg::Fund && u(g) < .4) { e = Erg::Fund; it = u(g) < .4 ? L"Messer" : L"Schlagring"; }
        b.liste.push_back({ t, o[i].n, e, it, hcz ? L"HCZ" : stand ? (u(g) < .5 ? L"Schießstand" : L"Red Room") : L"D-Trakt", {} });
    }
    b.waffen = { L"Messer", L"Schlagring" };
    b.liste.push_back({ t + 60000, L"Mülleimer", Erg::Muell, L"", L"?", Ort3{ 1, 2, 3 } });
}

int WINAPI wWinMain(HINSTANCE hi, HINSTANCE, PWSTR, int zeigen) {
    SetProcessDpiAwarenessContext(DPI_AWARENESS_CONTEXT_PER_MONITOR_AWARE_V2);
    CoInitializeEx(nullptr, COINIT_APARTMENTTHREADED);
    int n; PWSTR* a = CommandLineToArgvW(GetCommandLineW(), &n);
    wchar_t selbst[MAX_PATH]; GetModuleFileNameW(nullptr, selbst, MAX_PATH);
    app.init();
    // --vorschau datei.png breite hoehe [leer|demo] [ordner]: malt nur ein Bild, oeffnet kein Fenster.
    if (n >= 9 && !wcscmp(a[1], L"--faden")) { // --faden ziel.png ordner b h x y z gier: der Faden allein, auf durchsichtigem Grund
        app.demo = app.still = true; app.wende(); app.buch.ordner = a[3]; app.buch.lade(); app.schraenke.lade(app.buch.ordner / L"schraenke.csv"); ladeKarten(nullptr); app.hier = Ort3{ _wtof(a[6]), _wtof(a[7]), _wtof(a[8]) }; app.karten.sieh(*app.hier); app.st.ocr = true; { std::lock_guard l(app.sperre); app.rechneWeg(); } if (!app.ziel1) return 5;
        app.opt.wfaden = GetEnvironmentVariableW(L"FUNDBUCH_MINI", nullptr, 0) ? 2 : 1; const FadenDaten f = app.fadenDaten(); const auto& S = fadenkern::sicht(f.art); const UINT w = _wtoi(a[4]), h = _wtoi(a[5]); ComPtr<IWICBitmap> bm; wic()->CreateBitmap(w, h, GUID_WICPixelFormat32bppPBGRA, WICBitmapCacheOnLoad, &bm); ComPtr<ID2D1RenderTarget> rt; app.d2()->CreateWicBitmapRenderTarget(bm.Get(), D2D1::RenderTargetProperties(), &rt); if (!rt) return 2;
        ComPtr<IDWriteFactory> dw; DWriteCreateFactory(DWRITE_FACTORY_TYPE_SHARED, __uuidof(IDWriteFactory), (IUnknown**)dw.GetAddressOf()); fadenkern::Maler m; const int zahl = n - 9; rt->BeginDraw(); rt->Clear(D2D1::ColorF(0x9A9890)); const float s1 = w / (S.b * std::max(1, zahl)); for (int i = 0; i < zahl; i++) { rt->SetTransform(D2D1::Matrix3x2F::Translation(S.b * i, 0) * D2D1::Matrix3x2F::Scale(s1, s1)); m.male(rt.Get(), dw.Get(), f, *app.hier, _wtof(a[9 + i])); } if (FAILED(rt->EndDraw())) return 3;
        Bild b; b.w = w; b.h = h; b.px.resize((size_t)w * h * 4); bm->CopyPixels(nullptr, w * 4, (UINT)b.px.size(), b.px.data()); return speichereBild(b, a[2], GUID_ContainerFormatPng) ? 0 : 4;
    }
    sprache::merkeFehlt = GetEnvironmentVariableW(L"FUNDBUCH_FEHLT", nullptr, 0) != 0;
    if (n >= 6 && !wcscmp(a[1], L"--vorschau")) {
        app.demo = app.still = true; app.st.ocr = true; { wchar_t b1[80]; if (GetEnvironmentVariableW(L"FUNDBUCH_BERUF", b1, 80)) { app.beruf = b1; app.pruefeBeruf(); } } app.ansicht = Ansicht::Items; app.opt.hell = 0; app.wende();
        if (n > 6) { app.buch.ordner = a[6]; app.schraenke.lade(app.buch.ordner / L"schraenke.csv"); }
        if (!wcscmp(a[5], L"demo") || !wcscmp(a[5], L"zonen")) beispiel(app.buch);
        if (!wcscmp(a[5], L"buch")) app.buch.lade(); // ein echtes Buch zeigen, zum Ansehen
        if (!wcscmp(a[5], L"zonen")) { app.ansicht = Ansicht::Zonen; app.nurWaffen = true; app.filter = L"Mülleimer"; app.wahl = app.buch.liste[app.buch.liste.size() - 5].id; app.waehle(app.wahl); }
        // "live": liest 8 Sekunden echt mit und malt dann, ohne je ein Fenster zu oeffnen
        if (!wcscmp(a[5], L"live")) { app.demo = false; app.buch.lade(); ladeKarten(nullptr); verbinde(nullptr); if (n > 7) { app.ansicht = Ansicht::Karte; } app.leser.start(); Sleep(8000); app.st = app.leser.status(); app.leser.stopp(); }
        if (!wcscmp(a[5], L"karte")) { // Beispiel mit echter Karte: x y z zoom [mausx mausy]
            beispiel(app.buch); app.ansicht = Ansicht::Karte; ladeKarten(nullptr); std::mt19937 g(3);
            if (auto* k = app.karten.gezeigt()) for (auto& s : app.buch.liste) { auto& b = k->boden[g() % k->boden.size()]; if (std::abs(b.z - k->haupt) < 110 && b.flaeche > 9000) { s.pos = Ort3{ b.m.x, b.m.y, b.z + 64. }; s.karte = k->name; s.zone = k->zone(*s.pos, {}); } }
            if (n > 9) { app.hier = Ort3{ _wtof(a[7]), _wtof(a[8]), _wtof(a[9]) }; app.karten.sieh(*app.hier); } if (n > 10) app.zoom = (float)_wtof(a[10]); if (n > 12) { app.mx = (float)_wtof(a[11]); app.my = (float)_wtof(a[12]); }
        }
        UINT w = _wtoi(a[3]), h = _wtoi(a[4]); app.B = (float)w; app.H = (float)h;
        if (app.demo && n > 6 && wcscmp(a[5], L"buch") && !app.buch.liste.empty()) { std::error_code e; std::filesystem::copy_file(app.buch.ordner / L"probe.jpg", app.buch.bild(app.buch.liste.back().id), e); }
        ComPtr<IWICBitmap> bm; wic()->CreateBitmap(w, h, GUID_WICPixelFormat32bppPBGRA, WICBitmapCacheOnLoad, &bm);
        ComPtr<ID2D1RenderTarget> rt; app.d2()->CreateWicBitmapRenderTarget(bm.Get(), D2D1::RenderTargetProperties(), &rt);
        if (!rt) return 2;
        // Schalter fuer die Vorschau: opt look ton schrift, dazu fund, liste, einst, zonen, rolle n
        app.drei = false;
        for (int i = 7; i < n; i++) {
            auto ist = [&](const wchar_t* w2) { return !wcscmp(a[i], w2); };
            if (ist(L"opt") && i + 3 < n) { app.opt.look = _wtoi(a[i + 1]); app.opt.ton = _wtoi(a[i + 2]); app.opt.schrift = _wtoi(a[i + 3]); app.wende(); }
            if (ist(L"geld") && i + 4 < n) { app.ansicht = Ansicht::Geld; app.opt.wdruck = 0; app.opt.gsteht = std::clamp(_wtoi(a[i + 1]), 0, 2); app.gSteht = _wtoi(a[i + 2]); app.gGefahr_ = _wtoi(a[i + 3]); app.gCode_ = app.codeJetzt(); app.gLeer = Buch::jetzt() - 100000; if (_wtoi(a[i + 4])) app.gBel = Buch::jetzt() - 2150000; }
            if (ist(L"drucker") && i + 6 < n) { app.ansicht = Ansicht::Geld; app.opt.wdruck = 1; app.opt.dlv = std::clamp(_wtoi(a[i + 1]), 1, 6); app.opt.dziel = _wtoi(a[i + 2]); app.opt.dleer = _wtoi(a[i + 3]); app.opt.ddauer = _wtoi(a[i + 4]); app.opt.dpass = _wtoi(a[i + 5]); app.opt.vip = _wtoi(a[i + 6]); }
            if (ist(L"waffen") && i + 3 < n) { ladeWaffendaten(nullptr, nullptr); app.ansicht = Ansicht::Waffen; app.waffe = a[i + 1]; app.opt.wziel = _wtoi(a[i + 2]); app.opt.vip = app.opt.vipspiel = _wtoi(a[i + 3]); app.waffenDabei = { L"AR-15", L"FN Five-seveN" }; } if (ist(L"menue") && i + 1 < n) app.oeffneMenue(a[i + 1]); if (ist(L"menuetippe") && i + 2 < n) app.oeffneMenue(a[i + 1], a[i + 2]); if (ist(L"festw") && i + 3 < n) { auto& f = app.waffeFest[a[i + 1]]; f.resize(20); f[_wtoi(a[i + 2])] = utf8(a[i + 3]); }
            if (ist(L"eintrag") && i + 2 < n) { wchar_t w1[MAX_PATH]{}; if (GetEnvironmentVariableW(L"FUNDBUCH_LOKAL", w1, MAX_PATH)) app.lokalKi.start(w1); std::lock_guard l1(app.sperre); app.ansicht = Ansicht::Suchen; const Zeit id1 = _wtoll(a[i + 1]); app.waehle(id1); if (a[i + 2][0] != L'-') app.nochmal_[id1] = { 1, a[i + 2][0] == L'0' ? L"" : a[i + 2] }; }
            if (ist(L"karotte") && i + 2 < n) { app.karotten.v[_wtoll(a[i + 1])] = { a[i + 2], Karotten::Offen }; if (i + 3 < n && !wcscmp(a[i + 3], L"gut")) { app.karotten.v[_wtoll(a[i + 1])].urteil = Karotten::Gut; app.karotten.frisch = _wtoll(a[i + 1]); app.karotten.seit = -9; } }
            if (ist(L"designwahl")) app.zeigWahl = true; if (ist(L"sprachwahl")) app.zeigSprache = true; if (ist(L"menuewahl")) app.zeigMenue = true; if (ist(L"wartet")) app.imWartet_ = true; if (ist(L"tippe") && i + 2 < n) app.eingabe[std::clamp(_wtoi(a[i + 1]), 0, 11)] = a[i + 2]; if (ist(L"suchart") && i + 1 < n) app.suchArt = _wtoi(a[i + 1]); if (ist(L"englisch")) { app.opt.sprache = 2; app.wende(); } if (ist(L"hell")) { app.opt.hell = 1; app.wende(); } if (ist(L"einst")) { app.ansicht = Ansicht::Einst; if (i + 1 < n) app.einstTeil = _wtoi(a[i + 1]); } if (ist(L"maus") && i + 2 < n) { app.mx = (float)_wtof(a[i + 1]); app.my = (float)_wtof(a[i + 2]); } if (ist(L"klebt")) app.opt.vorne = 2; if (ist(L"ki")) app.ki.setze("vorschau"); if (ist(L"liste")) { app.ansicht = Ansicht::Suchen; if (!app.wahl) app.naechsterOffener(); } if (ist(L"wahl")) app.zonenAuf = true; if (ist(L"rolle") && i + 1 < n) app.rollItems = app.rollLog = (float)_wtof(a[i + 1]);
            if (ist(L"spick") && i + 1 < n) { app.ansicht = Ansicht::Spick; app.spTeil_ = _wtoi(a[i + 1]); if (i + 2 < n) { app.spScp_ = a[i + 2]; app.spMed_ = _wtoi(a[i + 2]); if (app.spTeil_ == 5 && wcslen(a[i + 2]) == 3) for (int j = 0; j < 3; j++) app.spKrank_[j] = std::clamp(a[i + 2][j] - L'0', 0, j ? 3 : 2); if (app.spTeil_ == 1 && app.spMed_) { app.spRang_ = app.spMed_; app.spAbt_ = 1; } } }
            if (ist(L"update") && i + 1 < n) { app.ansicht = Ansicht::Vergleich; app.opt.stichtag = _wtoi(a[i + 1]); }
            if (ist(L"lupe") && i + 2 < n) { app.lupe_ = _wtoll(a[i + 1]); app.lupeZ_ = (float)_wtof(a[i + 2]); }
            if (ist(L"layout") && i + 1 < n) { app.setzeDesign(std::clamp(_wtoi(a[i + 1]), (int)L_D1, (int)L_D2)); app.wende(); }
            if (ist(L"codeuhr")) { app.ansicht = Ansicht::Werkzeug; app.werkzeug = 13; }
            if (ist(L"leist")) { app.ansicht = Ansicht::Werkzeug; app.werkzeug = 12; if (i + 1 < n && _wtoi(a[i + 1]) < 4) app.vorlage(_wtoi(a[i + 1])); }
            if (ist(L"nlr") && i + 2 < n) { app.nlru.tot(Buch::jetzt() - 1, 10); const Zeit b1 = Buch::jetzt() + _wtoi(a[i + 1]) * 1000LL; if (_wtoi(a[i + 2])) app.nlru.gelesen(b1, Buch::jetzt(), 10); else app.nlru.bis = b1; } if (ist(L"tot")) app.lebt = Leben::Tot; if (ist(L"ohnmacht")) app.lebt = Leben::Bewusstlos; if (ist(L"nlrover")) app.opt.nlrover = 1; if (ist(L"minimap")) app.opt.wfaden = 2; if (ist(L"wfton")) { app.opt.wfeigen = 1; } if (ist(L"andere")) app.ladeAndere(); if (ist(L"wegweiser")) { app.demo = true; app.ladeAndere(); std::lock_guard l1(app.sperre); app.rechneWeg(); }
            if (ist(L"wunsch") && i + 4 < n) { app.demo = true; if (!app.karten.jetzt()) ladeKarten(nullptr); std::lock_guard l1(app.sperre); app.vorschauWunsch({ _wtof(a[i + 1]), _wtof(a[i + 2]), _wtof(a[i + 3]) }, wcscmp(a[i + 4], L"-") ? a[i + 4] : L""); } if (ist(L"los") && i + 1 < n) { std::lock_guard l1(app.sperre); app.vorschauLos(_wtoi(a[i + 1])); } if (ist(L"tippt") && i + 2 < n) { app.fokus = _wtoi(a[i + 1]); app.eingabe[std::clamp(app.fokus, 0, 8)] = a[i + 2]; } // Wunsch-Item und "Bald wieder frei": x y z Item
            if (ist(L"navi") && i + 1 < n) { app.demo = true; app.eigeneOrte.lade(app.buch.ordner / L"orte.csv"); if (_wtoi(a[i + 1])) { std::lock_guard l1(app.sperre); app.starteNavi(_wtoi(a[i + 1])); app.ziel1T = 0; app.rechneWeg(); } app.ansicht = Ansicht::Karte; } if (ist(L"naviseite")) app.ansicht = Ansicht::Navi; if (ist(L"korr")) { app.merkeKorr(5, L"Eingnag D-Trakt", L"Eingang D-Trakt"); } if (ist(L"neuort") && i + 2 < n) { rt->BeginDraw(); app.male(rt.Get()); rt->EndDraw(); app.rechtsklick((float)_wtof(a[i + 1]), (float)_wtof(a[i + 2])); } if (ist(L"items")) app.ansicht = Ansicht::Items; if (ist(L"vergleich")) app.ansicht = Ansicht::Zonen; if (ist(L"menue") || ist(L"menuetippe")) { rt->BeginDraw(); app.male(rt.Get()); rt->EndDraw(); app.klick(app.mx, app.my); } if (ist(L"werkzeug") && i + 1 < n) { app.ansicht = Ansicht::Werkzeug; app.werkzeug = _wtoi(a[i + 1]); app.startStand = spielstart::Stand::Gut; app.wege = Weg::alle(app.buch.ordner); app.timerHand = Buch::jetzt() - 192000; } if (ist(L"weg")) { app.wege = Weg::alle(app.buch.ordner); if (!app.wege.empty()) { app.wegWahl = app.wege.back().start; app.zeigeWeg(); } } if (ist(L"teilen")) { app.ansicht = Ansicht::Teilen; app.ladeTeilen(); } if (ist(L"rollw") && i + 1 < n) app.rollItems = (float)_wtof(a[i + 1]); if (ist(L"teigen")) { app.opt.tgrund = 0; app.opt.tfarbe = 2; app.opt.theute = app.opt.tuhr = 1; app.opt.tart = 1; } if (ist(L"vergleich")) app.ansicht = Ansicht::Zonen;
            if (ist(L"fund") && i + 3 < n && !app.buch.liste.empty()) { auto& s = app.buch.liste.back(); s.erg = Erg::Fund; s.item = L"Beil"; s.ort = L"Spind"; app.buch.waffen.insert(L"Beil"); s.pos = Ort3{ _wtof(a[i + 1]), _wtof(a[i + 2]), _wtof(a[i + 3]) }; if (auto* k = app.karten.gezeigt()) { s.karte = k->name; s.zone = k->zone(*s.pos, {}); } app.moment = { s.id, uhr() - 1, s.pos }; }
        }
        if (std::atomic<bool> nie = false; app.ansicht == Ansicht::Karte && GetEnvironmentVariableW(L"FUNDBUCH_MODELLE", nullptr, 0)) ladeModell(nullptr, nie);
        if (n > 13 && !wcscmp(a[13], L"3d")) { app.drei = true; if (n > 15) { app.gier = _wtof(a[14]); app.neig = _wtof(a[15]); } }
        else if (n > 13 && !wcscmp(a[13], L"klick")) { rt->BeginDraw(); app.male(rt.Get()); rt->EndDraw(); app.klick(app.mx, app.my); } // Klick nachspielen
        for (int i = 7; i < n; i++) if (!wcscmp(a[i], L"gang") && i + 5 < n) { app.betrete({ _wtof(a[i + 1]), _wtof(a[i + 2]), _wtof(a[i + 3]) }); app.gGier = _wtof(a[i + 4]); app.gNeig = _wtof(a[i + 5]); } else if (!wcscmp(a[i], L"zonenfarbe")) app.opt.zonen = 1;
        for (int i = 0; i < 3; i++) { rt->BeginDraw(); app.male(rt.Get()); if (FAILED(rt->EndDraw())) return 3; } // die Tafeln kennen ihre Hoehe erst nach dem ersten Bild
        if (app.drei) if (FILE* f = nullptr; !_wfopen_s(&f, (std::wstring(a[2]) + L".txt").c_str(), L"w")) { fprintf(f, "%.1f ms, %zu Flaechen\n", app.r3ms, app.r3Teile()); fclose(f); }
        Bild b; b.w = w; b.h = h; b.px.resize((size_t)w * h * 4); bm->CopyPixels(nullptr, w * 4, (UINT)b.px.size(), b.px.data());
        schreibeFehlt(); return speichereBild(b, a[2], GUID_ContainerFormatPng) ? 0 : 4;
    }
    // --menue ziel.png breite hoehe ordner x y z seite [grund.png]: das Menue im Spiel als Bild
    if (n >= 10 && !wcscmp(a[1], L"--menue")) {
        app.demo = app.still = App::stumm = true; app.buch.ordner = a[5]; app.buch.lade(); app.opt.lies(app.buch.optionen); app.wende(); app.schraenke.lade(app.buch.ordner / L"schraenke.csv"); app.eigeneOrte.lade(app.buch.ordner / L"orte.csv"); ladeKarten(nullptr); ladeWaffendaten(nullptr, nullptr); app.hier = Ort3{ _wtof(a[6]), _wtof(a[7]), _wtof(a[8]) }; app.karten.sieh(*app.hier); app.st.ocr = true;
        app.codes.lies(Code::Gruen, Buch::jetzt() - 760000); app.codes.lies(Code::Gruen, Buch::jetzt()); app.imTab = _wtoi(a[9]); { std::lock_guard l(app.sperre); if (n > 12 && !wcscmp(a[11], L"wunsch")) app.vorschauWunsch(*app.hier, wcscmp(a[12], L"-") ? a[12] : L""); app.rechneWeg(); } auto& m = app.menue; m.probe = true; m.schrift = app.opt.imschrift / 100.f; m.inhalt = [] { std::lock_guard l(app.sperre); app.imBild(); }; std::optional<Bild> gr; if (n > 10) gr = ladeBild(a[10]);
        auto b = m.foto(_wtoi(a[3]), _wtoi(a[4]), gr ? &*gr : nullptr, 6); const bool gut = b && speichereBild(*b, a[2], GUID_ContainerFormatPng); m.ende(); schreibeFehlt(); return gut ? 0 : 4;
    }
    // --probe ordner: eigenes Fenster mit eigenen Daten, stoert ein laufendes SCP-RP-Tool nicht.
    bool probe = n > 2 && !wcscmp(a[1], L"--probe"); const bool zwei = probe && GetEnvironmentVariableW(L"FUNDBUCH_ZWEI", nullptr, 0); const wchar_t* klasse = zwei ? L"FundbuchProbe2" : probe ? L"FundbuchProbe" : L"Fundbuch"; // zwei: der andere PC im Test
    const bool frisch = n > 1 && !wcscmp(a[1], L"--aktualisiert"); // gerade vom Auto-Update gestartet
    const bool suchen = n > 1 && !wcscmp(a[n - 1], L"--suchen"); // "Jetzt suchen": einmal suchen, auch wenn Auto-Update aus ist
#ifdef UPDATE_TEST // die neue Fassung meldet sich nur kurz
    if (frisch) { std::ofstream(std::filesystem::path(selbst).parent_path() / L"frisch.txt") << VERSION_TEXT; update::raeumeAuf(selbst); Sleep(4000); return 0; }
#endif
    { auto s = std::filesystem::path(selbst).stem().wstring(); for (auto& c : s) c = (wchar_t)towlower(c); App::nurMenue = s.find(L"ingame") != s.npos || (probe && GetEnvironmentVariableW(L"FUNDBUCH_INGAME", nullptr, 0)); App::eigeneExe = selbst; App::andereExe = std::filesystem::path(selbst).parent_path() / (App::nurMenue ? L"SCP-RP-Tool.exe" : L"SCP-RP-Tool Ingame.exe"); } // dieselbe Exe, der Name entscheidet
    const wchar_t* titel = App::nurMenue ? L"SCP-RP-Tool Ingame" : L"SCP-RP-Tool";
    wchar_t eigenes[32] = L"Fundbuch-Probe2"; if (zwei) { wchar_t w[8]{}; if (GetEnvironmentVariableW(L"FUNDBUCH_ZWEI", w, 8) < 8 && wcscmp(w, L"1")) wcscat_s(eigenes, w); } /* mehrere Tests nebeneinander */ const wchar_t* schloss = zwei ? eigenes : probe ? L"Fundbuch-Probe" : L"Fundbuch-laeuft"; HANDLE einmal = CreateMutexW(nullptr, TRUE, schloss); // zwei Programme wuerden doppelt zaehlen
    bool belegt = GetLastError() == ERROR_ALREADY_EXISTS;
    for (int i = 0; (frisch || suchen) && belegt && i < 150; i++) { CloseHandle(einmal); Sleep(100); einmal = CreateMutexW(nullptr, TRUE, L"Fundbuch-laeuft"); belegt = GetLastError() == ERROR_ALREADY_EXISTS; } // das alte schliesst sich noch
    if (HWND h = belegt ? FindWindowW(klasse, nullptr) : nullptr) { // laeuft die andere Exe, loest diese sie ab
        wchar_t t[64]{}; GetWindowTextW(h, t, 64); if (wcscmp(t, titel)) { PostMessageW(h, WM_ENDE, 0, 0); for (int i = 0; belegt && i < 150; i++) { CloseHandle(einmal); Sleep(100); einmal = CreateMutexW(nullptr, TRUE, schloss); belegt = GetLastError() == ERROR_ALREADY_EXISTS; } }
        else if (App::nurMenue) { AllowSetForegroundWindow(ASFW_ANY); PostMessageW(h, WM_SYSCOMMAND, SC_RESTORE, 0); return 0; }
    }
    if (belegt) {
        if (HWND h = FindWindowW(klasse, nullptr)) { ShowWindow(h, IsIconic(h) ? SW_RESTORE : SW_SHOW); SetForegroundWindow(h); }
        return 0;
    }
    const bool leise = n > 1 && !wcscmp(a[n - 1], L"--leise");
    app.standard = std::filesystem::path(probe ? a[2] : (std::filesystem::path(selbst).parent_path() / L"Daten").c_str()); app.zeiger = probe ? app.standard.parent_path() / (app.standard.filename().wstring() + L"-ort.txt") : app.standard.parent_path() / L"speicherort.txt"; app.buch.ordner = app.standard;
    if (auto o = umzug::liesOrt(app.zeiger); !o.empty()) {
        std::error_code e; app.buch.ordner = o; // Fehlt der Ordner, zum Beispiel weil ein Stick fehlt, faengt das SCP-RP-Tool nicht heimlich ein leeres Buch an.
        while (!std::filesystem::is_directory(o, e)) if (MessageBoxW(nullptr, T(L"Der Ordner mit deinen Funden ist nicht da:\n\n" + o.wstring() + L"\n\nSchließ das Laufwerk an und versuch es noch einmal.").c_str(), L"SCP-RP-Tool", MB_RETRYCANCEL | MB_ICONINFORMATION) != IDRETRY) return 0;
    }
    { static std::filesystem::path absturz = app.buch.ordner / L"absturz.txt"; signal(SIGABRT, [](int) { // hinterlaesst, wo es passiert ist. set_terminate gilt nur fuer den Faden, der es aufruft, das hier fuer alle
        void* s[40]; int z = CaptureStackBackTrace(0, 40, s, nullptr); auto b = (char*)GetModuleHandleW(nullptr); std::ofstream f(absturz, std::ios::app); f << "Absturz " << utf8(Buch::zeitText(Buch::jetzt(), true)) << " Thread " << GetCurrentThreadId() << ":";
        for (int i = 0; i < z; i++) f << " " << std::hex << ((char*)s[i] - b); try { if (auto x = std::current_exception()) std::rethrow_exception(x); } catch (const std::exception& x) { f << " | " << x.what(); } catch (const winrt::hresult_error& x) { f << " | winrt " << std::hex << (uint32_t)x.code(); } catch (...) { f << " | anderes"; } f << std::endl; }); }
    // Zweiter Ort fuer die Funde: ueberlebt auch, wenn der Programmordner geloescht wird. Die Probe sichert in ihren eigenen Ordner.
    App::stumm = probe; app.protokoll = probe && GetEnvironmentVariableW(L"FUNDBUCH_TEXTE", nullptr, 0);
    if (probe) app.buch.sicherung = app.buch.ordner / L"Sicherung";
    else { PWSTR d = nullptr; if (SHGetKnownFolderPath(FOLDERID_Documents, 0, nullptr, &d) == S_OK) app.buch.sicherung = std::filesystem::path(d) / 
        L"SCP-RP-Tool-Kopien"; CoTaskMemFree(d); }
    for (int i = 0; i < 20 && app.buch.gesperrt(); i++) Sleep(100);
    if (app.buch.gesperrt()) { MessageBoxW(nullptr, T(L"Ein anderes Programm sperrt gerade deine Funde (funde.csv). Schließ es und starte das SCP-RP-Tool dann noch einmal.").c_str(), L"SCP-RP-Tool", MB_OK | MB_ICONINFORMATION); return 0; }
    app.buch.lade(); app.gelernt.lade(app.buch.ordner / L"gelernt.txt"); app.karotten.lade(app.buch.ordner / L"karotten.txt"); app.ladeGeld(); app.schraenke.lade(app.buch.ordner / L"schraenke.csv"); app.wege = Weg::alle(app.buch.ordner); app.ladeTeilen(); app.ladeOptionen(); app.ladeNlr(); app.ladeBreach(); app.ladeAndere(); app.ladeWunsch(); app.ladeWaffen(); app.eigeneOrte.lade(app.buch.ordner / L"orte.csv"); app.raeumeOrte(); app.ki.wahl = app.opt.kimodell; if (!app.buch.liste.empty()) { app.sichern(); app.raeumeFotos(); app.raeumeClips(); }
   
    app.wende(); const bool ladebild = !leise && (!probe || GetEnvironmentVariableW(L"FUNDBUCH_LADEBILD", nullptr, 0));
#ifdef UPDATE_TEST // nur im Test: die Probe sucht auch
    if (probe && (app.opt.updates || suchen) && update::pruefe(selbst, hi, symbolFuer(256), leise, app.opt.ruhe)) { CloseHandle(einmal); return 0; }
#endif
    if (!probe) { if (frisch) update::raeumeAuf(selbst); else if ((app.opt.updates || suchen) && update::pruefe(selbst, hi, symbolFuer(256), leise, app.opt.ruhe)) { CloseHandle(einmal); return 0; } }
    if (ladebild && !frisch && !app.opt.updates && !suchen) { Ladebild l; l.zeile = L"Auto-Update ist aus"; l.oeffne(hi, symbolFuer(256), app.opt.ruhe); l.warte(); }
    WNDCLASSW wc{}; wc.lpfnWndProc = proc; wc.style = CS_DBLCLKS; wc.hInstance = hi; wc.lpszClassName = klasse; wc.hIcon = symbolFuer(32);
    RegisterClassW(&wc);
    // Am liebsten auf den Monitor, auf dem GMod nicht laeuft.
    RECT platz{}; SystemParametersInfoW(SPI_GETWORKAREA, 0, &platz, 0);
    struct Such { HMONITOR spiel; RECT* r; } such{ MonitorFromPoint({ 0, 0 }, MONITOR_DEFAULTTOPRIMARY), &platz };
    if (HWND g = gmodFenster()) such.spiel = MonitorFromWindow(g, MONITOR_DEFAULTTOPRIMARY);
    EnumDisplayMonitors(nullptr, nullptr, [](HMONITOR m, HDC, LPRECT, LPARAM p) -> BOOL {
        auto* s = (Such*)p; if (m == s->spiel) return TRUE; MONITORINFO i{ sizeof i }; GetMonitorInfoW(m, &i); *s->r = i.rcWork; return FALSE; }, (LPARAM)&such);
    UINT dp = 96, dp2; GetDpiForMonitor(MonitorFromRect(&platz, MONITOR_DEFAULTTONEAREST), MDT_EFFECTIVE_DPI, &dp, &dp2);
    int bw = std::min<int>(MulDiv(1376, dp, 96), platz.right - platz.left), bh = std::min<int>(MulDiv(890, dp, 96), platz.bottom - platz.top);
    HWND h = CreateWindowExW(0, klasse, titel, WS_OVERLAPPEDWINDOW, platz.left + (platz.right - platz.left - bw) / 2, platz.top + (platz.bottom - platz.top - bh) / 2, bw, bh, nullptr, nullptr, hi, nullptr);
    app.hwnd = h; DragAcceptFiles(h, TRUE);
    verbinde(h);
    if (!probe) { app.setzeTaste = [h](int t) { UnregisterHotKey(h, 1); return RegisterHotKey(h, 1, MOD_CONTROL | MOD_ALT | MOD_NOREPEAT, t) != 0; }; app.setzeTaste(app.opt.taste); }
    if (!probe) { app.tasten2 = [h] { UnregisterHotKey(h, 2); app.timerTasteGeht = !app.opt.timer || RegisterHotKey(h, 2, MOD_CONTROL | MOD_ALT | MOD_NOREPEAT, 'T'); }; app.tasten2(); app.wegTasteGeht = RegisterHotKey(h, 3, MOD_CONTROL | MOD_ALT | MOD_NOREPEAT, 'R') != 0; app.ortTasteGeht = RegisterHotKey(h, 4, MOD_CONTROL | MOD_ALT | MOD_NOREPEAT, 'O') != 0; }
    app.schreibeStart(); app.wende();
    SetTimer(h, 1, 2000, nullptr); SetTimer(h, 3, 200, nullptr);
    std::atomic<bool> ende = false; std::thread laden([h, &ende] { ladeKarten(h); while (!ende) { if (app.kartenNeu.exchange(false)) ladeKarten(h); ladeModell(h, ende); WaitForSingleObject(schlussE, 1000); } });
    std::thread wlad([h, &ende] { waechterWaffen(h, ende); });
    { std::lock_guard l(app.sperre); app.ladeMap(); std::vector<std::filesystem::path> v; if (!probe) for (auto& q : spielstart::dateien()) v.push_back(q.parent_path().parent_path()); else v.push_back(app.buch.ordner / L"gmod"); app.waechter.ordner(std::move(v)); }
    if (!probe) app.bescheid = [h](const std::wstring& t, const std::wstring& i) { if (!app.opt.tray) return; NOTIFYICONDATAW n{ sizeof n }; n.hWnd = h; n.uID = 1; n.uFlags = NIF_INFO; n.dwInfoFlags = NIIF_NONE; wcsncpy_s(n.szInfoTitle, t.c_str(), _TRUNCATE); wcsncpy_s(n.szInfo, i.c_str(), _TRUNCATE); Shell_NotifyIconW(NIM_MODIFY, &n); };
    app.ladeServer(); app.leistung.mapAn(app.opt.mapan); if (app.opt.mapan) app.leistung.fragMap(); if (!probe) app.leistung.start();
    { HMODULE m1 = nullptr; if (HRSRC r1 = FindResourceW(m1, MAKEINTRESOURCEW(102), MAKEINTRESOURCEW(10))) if (HGLOBAL g1 = LoadResource(m1, r1)) { auto* d1 = (const uint8_t*)LockResource(g1); app.bote.icon.assign(d1, d1 + SizeofResource(m1, r1)); } }
    { wchar_t w1[MAX_PATH]{}; const DWORD n1 = probe ? GetEnvironmentVariableW(L"FUNDBUCH_LOKAL", w1, MAX_PATH) : 0; if (n1) app.lokalKi.start(w1); else if (!probe) app.lokalKi.start(std::filesystem::path(selbst).parent_path() / L"KI"); if (app.lokalKi.da()) { std::lock_guard l(app.sperre); app.lokalAlte(); } }
    if (char tor[16]{}; probe && GetEnvironmentVariableA("FUNDBUCH_DC_PROBE", tor, sizeof tor)) { app.bote.rechner = L"localhost"; app.bote.tor = atoi(tor); app.bote.sicher = false; app.bote.start(""); } else if (!probe) app.bote.start(discord::Ablage::lies()); // im Test nie das echte Discord
    app.dcMelde(discord::Tool, L"SCP-RP-Tool gestartet", L"Version " + weit(VERSION_TEXT), 0x30D158);
    if (!probe) { app.leser.start(); app.ki.start(Tresor::lies()); }
    std::thread nach;
    if (std::error_code e; probe && std::filesystem::exists(app.buch.ordner / L"eingabe.txt", e)) { // nachgestellt: "ort x y z" oder "fund Behaelter Item x y z"
        app.demo = true; spur = app.buch.ordner / L"spur.txt";
        nach = std::thread([&] { std::string alt; while (!ende) { Sleep(60); std::ifstream f(app.buch.ordner / L"eingabe.txt"); std::string z; std::getline(f, z); if (z == alt || z.empty()) continue; alt = z;
            std::istringstream q(z); std::string art, o, i; Ort3 p; q >> art; if (art != "ort") q >> o; if (art == "fund") q >> i; q >> p.x >> p.y >> p.z; if (!q) continue; Strahl bl; bl.auge = p; const bool mit = (bool)(q >> bl.nick >> bl.gier);
            if (art == "ort") app.leser.ort(p); else if (art == "leben") { app.leser.ort(p); app.leser.leben((Leben)std::clamp(atoi(o.c_str()), 0, 4)); } else if (art == "lager") { std::vector<std::wstring> v; std::istringstream w(o); for (std::string x; std::getline(w, x, ',');) v.push_back(weit(x)); app.leser.lager(v); } else if (art == "clip") { Zeit id = 0; { std::lock_guard l(app.sperre); if (!app.buch.liste.empty()) id = app.buch.liste.back().id; } auto n = weit(o); std::replace(n.begin(), n.end(), L'_', L' '); app.leser.clips.name(id, n, p.x > 0, p.y > 0, (int)p.z); } else if (art == "leist") { LeistWerte w; if (sscanf_s(o.c_str(), "%d,%d,%d,%d", &w.fps, &w.ping, &w.tief, &w.verlust) == 4) { for (int k = 0; k < 120; k++) w.kurve.push_back(std::max(1, w.fps - (k * 7) % 13)); app.leistung.probe(w); } } else if (art == "vip") app.leser.vip(o == "1"); else if (art == "nlr") { app.leser.nlr(atoi(o.c_str()) ? Buch::jetzt() + atoi(o.c_str()) * 1000LL : 0); } else if (art == "ohnenlr") { if (app.leser.ohneNlr) app.leser.ohneNlr(atoi(o.c_str()) * 1000LL); } else if (art == "navi") { { std::lock_guard l1(app.sperre); app.hier = p; if (atoi(o.c_str()) > 0) app.starteNavi(atoi(o.c_str())); else if (o == "aus") app.beendeNavi(); } Sleep(500); std::lock_guard l1(app.sperre); app.ziel1T = 0; app.rechneWeg(); std::ofstream(app.buch.ordner / L"navi.txt") << app.zielOrt << ';' << (app.ziel1 ? (int)app.ziel1->meter() : -1) << ';' << (app.ziel1 ? app.ziel1->lift.size() : 0) << ';' << app.keinWeg << ';' << utf8(app.ortText) << ';' << utf8(app.fadenDaten().ort) << ';' << app.fadenDaten().p.size() << '\n'; app.neuMalen(); } else if (art == "beruf") app.leser.beruf(o == "-" ? L"" : weit(o)); else if (art == "code") app.leser.code(o == "rot" ? Code::Rot : o == "gelb" ? Code::Gelb : Code::Gruen); else if (art == "brett") { Brett b; b.ganz = p.x > 0; std::string n, q1 = o; for (auto& c : q1) if (c == ',') c = ' '; std::istringstream t(q1); while (t >> n) { const auto i1 = n.find('='); const auto w1 = weit(n.substr(0, i1)), w2 = i1 == n.npos ? std::wstring() : weit(n.substr(i1 + 1)); if (w1 == L"afk") b.afk.push_back(w2); else if (w1 != L"-") b.scps.push_back({ w1, w2 }); } app.leser.brett(b); } else if (art == "gesperrt") { if (mit) app.leser.gesperrt(weit(o), bl, 240); } else if (art == "ueber") { std::lock_guard l1(app.sperre); app.ueberspringe(); } else if (art == "freigabe") app.leser.freigabe(); else if (art == "jobzeit") { std::lock_guard l1(app.sperre); app.breach.stelle(atoi(o.c_str()) * 1000LL, Buch::jetzt()); } else if (art == "aufnahme") { { std::lock_guard l1(app.sperre); app.aufnahme(o == "an"); } app.neuMalen(); } else if (art == "blick") { app.leser.ort(p); if (mit) app.leser.gesehen(o == "-" ? L"" : weit(o), bl); }
            else if (art == "map") app.leistung.probeMap(o); else if (art == "runde") { std::lock_guard l(app.sperre); if (o == "an") app.rundeAn(Buch::jetzt() - (Zeit)p.x * 60000); else app.rundeAus(Buch::jetzt()); } else if (art == "schlaf") { app.leser.ort(p); std::lock_guard l(app.sperre); app.lokalAlte(); } else if (art == "dreh") { app.leser.ort(p); if (mit) fadenFenster.probeStand(p, bl.gier); std::ofstream(app.buch.ordner / L"faden.txt") << fadenFenster.bilder << ' ' << fadenFenster.msLesen << ' ' << fadenFenster.msMalen << '\n'; }
            else if (art == "ki") { bool frage = false; app.leser.ort(p); KiBilder k; k.zeit = Buch::jetzt(); k.id = app.leser.gefunden(weit(o), Erg::Fund, L"", p, mit ? std::optional(bl) : std::nullopt, frage); k.ort = weit(o); if (auto b = ladeBild(app.buch.ordner / L"probe.jpg")) k.bilder.push_back(*b); app.leser.kiBilder(std::move(k)); }
            else { bool frage = false; Zeit id = app.leser.gefunden(weit(o), Erg::Fund, L"", p, mit ? std::optional(bl) : std::nullopt, frage); Sleep(700); app.leser.benannt(id, weit(i), true, true); } } });
    }
    app.starteAbgleich(); app.starteLive();
    if (leise) zeigen = app.opt.tray ? SW_HIDE : SW_SHOWMINNOACTIVE; if (App::nurMenue) zeigen = SW_SHOWMINNOACTIVE; ShowWindow(h, zeigen); app.vorneHalten();
    MSG m; for (bool laeuft = true; laeuft;) { // ist das Menue offen, wird zwischen den Nachrichten gemalt
        if (!app.menue.offen()) { if (GetMessageW(&m, nullptr, 0, 0) <= 0) break; TranslateMessage(&m); DispatchMessageW(&m); continue; }
        while (PeekMessageW(&m, nullptr, 0, 0, PM_REMOVE)) { if (m.message == WM_QUIT) { laeuft = false; break; } TranslateMessage(&m); DispatchMessageW(&m); } if (laeuft) app.menue.bild();
    }
    app.menue.ende();
    { std::lock_guard l(app.sperre); app.aufnahme(false); if (app.breach.an()) app.merkeBreach(); app.merkeAndere(); } timerFenster.ende(); breachFenster.ende(); andereFenster.ende(); leistFenster.ende(); codeFenster.ende(); geldFenster.ende(); app.leistung.stopp(); fadenFenster.ende(); ende = true; SetEvent(schlussE); if (nach.joinable()) nach.join(); laden.join(); wlad.join(); app.leser.stopp(); app.lokalKi.stopp(); { std::lock_guard l(app.sperre); app.dcTakt(true); app.rundeAus(Buch::jetzt()); app.dcMelde(discord::Tool, L"SCP-RP-Tool beendet"); } app.bote.stopp(); app.ki.stopp(); app.live.stopp(); app.stoppeAbgleich(); ziel.Reset(); { std::lock_guard l(app.sperre); app.gpu.reset(); app.hwnd = nullptr; }
    CloseHandle(einmal);
    return 0;
}
