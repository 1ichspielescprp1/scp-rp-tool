    // FPS und Ping: die Anzeige ueber GMod und die Seite zum Einstellen. Wird in die Klasse App eingebunden.
    Leistung leistung; LeistWerte leistJetzt; std::wstring serverText; // braucht die Sperre
    struct LeistArt { const wchar_t *n, *lang, *einheit, *info; };
    static constexpr LeistArt leistArten[5] = { { L"FPS", L"FPS", L"", L"Bilder pro Sekunde." }, { L"Ping", L"Ping", L"ms", L"Wie lange der Server zum Antworten braucht." }, { L"Bildzeit", L"Bildzeit", L"ms", L"Wie lange ein Bild dauert." }, { L"Tief", L"Tiefste FPS", L"", L"Der tiefste Wert der letzten Minute." }, { L"Verlust", L"Paketverlust", L"%", L"Wie viele Anfragen der Server verschluckt." } };
    struct LeistSchrift { const wchar_t *n, *f; };
    static constexpr LeistSchrift leistSchriften[] = { { L"Schlicht", L"Segoe UI Variable Display" }, { L"Bahnschrift", L"Bahnschrift" }, { L"Consolas", L"Consolas" }, { L"Cascadia Mono", L"Cascadia Mono" }, { L"Arial Black", L"Arial Black" }, { L"Impact", L"Impact" }, { L"Franklin Gothic", L"Franklin Gothic Medium" }, { L"Trebuchet", L"Trebuchet MS" }, { L"Verdana", L"Verdana" }, { L"Georgia", L"Georgia" }, { L"Courier New", L"Courier New" }, { L"Comic Sans", L"Comic Sans MS" }, { L"Ink Free", L"Ink Free" } };
    std::vector<int> leistFolge() const { std::vector<int> v; for (int r1 = opt.lfolge, i = 0; i < 5; i++, r1 /= 10) v.insert(v.begin(), r1 % 10 - 1); auto s = v; std::sort(s.begin(), s.end()); if (s != std::vector<int>{ 0, 1, 2, 3, 4 }) v = { 0, 1, 2, 3, 4 }; return v; } // 21345 = Ping zuerst
    void schiebeLeist(int platz, int um) { auto v = leistFolge(); if (platz + um < 0 || platz + um > 4) return; std::swap(v[platz], v[platz + um]); int n = 0; for (int i : v) n = n * 10 + i + 1; opt.lfolge = n; merkeOptionen(); }

    // ---- Schrift: jede Groesse und jede Art, darum ein eigener Vorrat ----
    std::map<std::tuple<int, int, int>, ComPtr<IDWriteTextFormat>> leistFmt_;
    IDWriteTextFormat* leistFmt(int g, bool zahl) {
        const int art = std::clamp(opt.lschrift, 0, (int)std::size(leistSchriften) - 1), dick = zahl ? opt.ldick : std::max(1, opt.ldick); auto& f = leistFmt_[{ art, g, dick }]; if (f) return f.Get();
        const wchar_t* n = leistSchriften[art].f; if (!hatSchrift(n)) n = L"Segoe UI"; dw_->CreateTextFormat(n, nullptr, dick == 0 ? DWRITE_FONT_WEIGHT_NORMAL : dick == 1 ? DWRITE_FONT_WEIGHT_SEMI_BOLD : DWRITE_FONT_WEIGHT_BLACK, DWRITE_FONT_STYLE_NORMAL, DWRITE_FONT_STRETCH_NORMAL, (float)g, L"de-DE", &f); if (f) f->SetWordWrapping(DWRITE_WORD_WRAPPING_NO_WRAP); return f.Get();
    }
    struct LMass { float w = 0, h = 0, grund = 0; }; // grund = Abstand von oben bis zur Grundlinie
    ComPtr<IDWriteTextLayout> leistText(const std::wstring& s, int g, bool zahl) { ComPtr<IDWriteTextLayout> l; if (auto* f = leistFmt(g, zahl)) dw_->CreateTextLayout(T(s).c_str(), (UINT32)T(s).size(), f, 2000, 200, &l); return l; }
    LMass leistMiss(const std::wstring& s, int g, bool zahl) { auto l = leistText(s, g, zahl); if (!l || s.empty()) return {}; DWRITE_TEXT_METRICS m; l->GetMetrics(&m); DWRITE_LINE_METRICS z1; UINT32 k; l->GetLineMetrics(&z1, 1, &k); return { m.widthIncludingTrailingWhitespace, m.height, z1.baseline }; }
    void leistMal(const std::wstring& s, float x, float grund, int g, bool zahl, UINT f) { // x links, grund = Grundlinie
        auto l = leistText(s, g, zahl); if (!l) return; DWRITE_LINE_METRICS z1; UINT32 k; l->GetLineMetrics(&z1, 1, &k); const float y = grund - z1.baseline;
        if (opt.lgrund < 75) for (auto [dx, dy] : { std::pair{ -1.f, 0.f }, { 1.f, 0.f }, { 0.f, -1.f }, { 0.f, 1.f }, { 1.f, 1.f } }) rt_->DrawTextLayout({ x + dx, y + dy }, l.Get(), p(0x000000, .75f)); rt_->DrawTextLayout({ x, y }, l.Get(), p(f));
    }

    // ---- Werte ----
    LeistWerte leistZeig(bool beispiel) const { auto w = leistJetzt; if (beispiel && w.fps < 0) { w.fps = 144; w.tief = 97; w.kurve.clear(); for (int i = 0; i < 120; i++) w.kurve.push_back(140 + int(9 * std::sin(i * .31) + 7 * std::sin(i * .83)) - (i % 47 == 30 ? 42 : 0)); } if (beispiel && w.ping < 0 && !w.stumm) { w.ping = 24; w.verlust = 0; } return w; }
    static std::wstring leistZahl(const LeistWerte& w, int i) { if (i == 2) { if (w.fps <= 0) return L"–"; wchar_t b[16]; swprintf_s(b, L"%.1f", 1000. / w.fps); for (auto& c : b) if (c == L'.') c = L','; return b; } const int v = i == 0 ? w.fps : i == 1 ? w.ping : i == 3 ? w.tief : w.verlust; return v < 0 ? L"–" : z(std::min(v, 9999)); }
    static UINT leistAmpel(const LeistWerte& w, int i) { // gut, geht so, schlecht
        const int v = i == 1 ? w.ping : i == 4 ? w.verlust : i == 3 ? w.tief : w.fps; if (v < 0) return oMatt; const int s = i == 1 ? (v < 60 ? 0 : v < 120 ? 1 : 2) : i == 4 ? (v < 2 ? 0 : v < 8 ? 1 : 2) : v >= 60 ? 0 : v >= 30 ? 1 : 2; return s == 0 ? 0x30D158 : s == 1 ? 0xFF9F0A : oRot;
    }
    UINT leistFarbe(const LeistWerte& w, int i) const { return opt.lfarbe == 1 ? aufDunkel(F::gelb) : opt.lfarbe == 2 ? leistAmpel(w, i) : opt.lfarbe == 3 ? ausTon(opt.lfton) : oText; }
    UINT leistNamenFarbe() const { return opt.lnfarbe == 1 ? aufDunkel(F::gelb) : opt.lnfarbe == 2 ? ausTon(opt.lnton) : oMatt; }

    // ---- Anordnung ----
    struct LZelle { int i; std::wstring name, zahl, einheit; LMass n, v, e; float breit; }; // breit = Platz fuer die Zahl, damit beim Zaehlen nichts wackelt
    struct LBild { std::vector<LZelle> z; float w = 0, h = 0, rand = 0, zw = 0, zh = 0, namen = 0, werte = 0, luft = 0, kurveH = 0; int spalten = 1; std::vector<float> xs; };
    static constexpr int lZahl = 28, lKlein = 13;
    LBild leistBild(const LeistWerte& w) {
        LBild b; b.rand = opt.lgrund ? 12.f : 3.f; b.luft = (float)opt.lluft; for (int i : leistFolge()) if (opt.lwas >> i & 1) {
            LZelle q{ i, opt.lname == 2 ? L"" : leistArten[i].n, leistZahl(w, i), leistArten[i].einheit }; q.n = leistMiss(q.name, lKlein, false); q.v = leistMiss(q.zahl, lZahl, true); q.e = leistMiss(q.einheit, lKlein, false);
            float z9 = 0; for (wchar_t c = L'0'; c <= L'9'; c++) z9 = std::max(z9, leistMiss(std::wstring(1, c), lZahl, true).w); const float komma = leistMiss(L",", lZahl, true).w; const int stellen = std::max(i == 4 || i == 2 ? 2 : i == 1 ? 2 : 3, (int)std::count_if(q.zahl.begin(), q.zahl.end(), iswdigit)); q.breit = std::max(q.v.w, z9 * stellen + (i == 2 ? komma : 0)); b.z.push_back(q); }
        if (b.z.empty()) return b; const int n = (int)b.z.size(); b.spalten = opt.lart == 0 ? n : opt.lart == 1 ? 1 : std::min(2, n); const bool oben = opt.lname == 1;
        float zh = 0, eb = 0; for (auto& q : b.z) { zh = std::max(zh, q.v.h); b.namen = std::max(b.namen, q.n.w); b.werte = std::max(b.werte, q.breit); eb = std::max(eb, q.e.w ? q.e.w + 4 : 0); } b.zh = zh * .86f + (oben ? 15 : 0);
        auto zellB = [&](const LZelle& q) { const float v = q.breit + (q.e.w ? q.e.w + 4 : 0); return oben ? std::max(v, q.n.w) : v + (q.n.w ? q.n.w + 8 : 0); };
        const float quer = b.luft + 6, hoch = b.luft * .5f; float x = b.rand;
        if (opt.lart == 0) { for (auto& q : b.z) { b.xs.push_back(x); x += zellB(q) + quer; } b.w = x - quer + b.rand; b.h = b.zh + 2 * b.rand; }
        else { b.zw = oben ? std::max(b.werte + eb, b.namen) : (b.namen ? b.namen + 12 : 0) + b.werte + eb; if (opt.lart == 2) b.zw += 20; for (int i = 0; i < b.spalten; i++) b.xs.push_back(b.rand + i * (b.zw + b.luft)); const int zeilen = (n + b.spalten - 1) / b.spalten; const float h1 = b.zh + (opt.lart == 2 ? 14 : 0); b.w = 2 * b.rand + b.spalten * b.zw + (b.spalten - 1) * b.luft; b.h = 2 * b.rand + zeilen * h1 + (zeilen - 1) * (opt.lart == 2 ? b.luft : hoch); b.zh = h1; }
        if (opt.lkurve) { b.kurveH = 30; b.h += b.kurveH + 6; b.w = std::max(b.w, 110.f); } b.w = std::ceil(b.w); b.h = std::ceil(b.h); return b;
    }
    D2D1_SIZE_F leistMass() { const auto b = leistBild(leistZeig(false)); return { std::max(4.f, b.w), std::max(4.f, b.h) }; }
    void maleLeist(const LeistWerte& w, const LBild& b) { // bei 0, 0
        if (b.z.empty()) return; const float al = opt.lgrund / 100.f, rd = std::min((float)opt.lecken, std::min(b.w, b.h) / 2); const bool kacheln = opt.lart == 2, oben = opt.lname == 1; if (al > 0 && !kacheln) { rund({ 0, 0, b.w, b.h }, rd, oGrund, al); if (opt.lrahmen) ring({ 0, 0, b.w, b.h }, rd, leistFarbe(w, b.z[0].i), .8f, 1.5f); }
        for (size_t k = 0; k < b.z.size(); k++) {
            auto& q = b.z[k]; const int sp = (int)k % b.spalten, ze = (int)k / b.spalten; float x = b.xs[opt.lart ? sp : k], y = b.rand + (opt.lart ? ze * (b.zh + (kacheln ? b.luft : b.luft * .5f)) : 0); const UINT f = leistFarbe(w, q.i);
            if (kacheln) { const R4 t{ x, y, b.zw, b.zh }; const float r1 = std::min((float)opt.lecken, t.h / 2); if (al > 0) { rund(t, r1, oGrund, al); if (opt.lrahmen) ring(t, r1, f, .8f, 1.5f); } x += 10; y += 7; }
            const float innen = b.zw - (kacheln ? 20 : 0), kopf = oben ? 15.f : 0, grund = y + kopf + (b.zh - (kacheln ? 14 : 0) - kopf) / 2 + q.v.grund - q.v.h / 2;
            if (oben) { leistMal(q.name, x, y + 11, lKlein, false, leistNamenFarbe()); leistMal(q.zahl, x, grund, lZahl, true, f); if (q.e.w) leistMal(q.einheit, x + q.v.w + 4, grund, lKlein, false, leistNamenFarbe()); continue; }
            if (q.n.w) leistMal(q.name, x, grund, lKlein, false, leistNamenFarbe()); // Name links, Zahlen rechtsbuendig untereinander
            float xr = opt.lart ? x + innen : x + (q.n.w ? q.n.w + 8 : 0) + q.breit + (q.e.w ? q.e.w + 4 : 0); if (opt.lart) { float eb = 0; for (auto& o : b.z) eb = std::max(eb, o.e.w ? o.e.w + 4 : 0); xr -= eb; } else if (q.e.w) xr -= q.e.w + 4;
            leistMal(q.zahl, xr - q.v.w, grund, lZahl, true, f); if (q.e.w) leistMal(q.einheit, xr + 4, grund, lKlein, false, leistNamenFarbe());
        }
        if (b.kurveH && w.kurve.size() > 1) { // FPS der letzten Minute, rechts ist jetzt
            const R4 q{ b.rand, b.h - b.rand - b.kurveH, b.w - 2 * b.rand, b.kurveH }; const int hoch = std::max(30, *std::max_element(w.kurve.begin(), w.kurve.end())); ComPtr<ID2D1PathGeometry> g; ComPtr<ID2D1GeometrySink> k; d2_->CreatePathGeometry(&g); if (!g || FAILED(g->Open(&k))) return;
            const size_t n = w.kurve.size(); for (size_t i = 0; i < n; i++) { const D2D1_POINT_2F o{ q.x + q.w * (120 - n + i) / 119.f, q.y + q.h - 1 - (q.h - 2) * w.kurve[i] / hoch }; if (i) k->AddLine(o); else k->BeginFigure(o, D2D1_FIGURE_BEGIN_HOLLOW); } k->EndFigure(D2D1_FIGURE_END_OPEN); k->Close();
            if (opt.lgrund < 75) rt_->DrawGeometry(g.Get(), p(0x000000, .6f), 3.5f); rt_->DrawGeometry(g.Get(), p(leistFarbe(w, 0)), 1.5f);
        }
    }
    void leistBildRt(ID2D1RenderTarget* rt) { rt_ = rt; rt->CreateSolidColorBrush(D2D1::ColorF(0), pinsel_.ReleaseAndGetAddressOf()); rt->Clear(D2D1::ColorF(0, 0)); rt->SetTextAntialiasMode(D2D1_TEXT_ANTIALIAS_MODE_GRAYSCALE); const auto w = leistZeig(leistBeispiel); maleLeist(w, leistBild(w)); pinsel_.Reset(); rt_ = nullptr; }
    bool leistBeispiel = false; // beim Einstellen ohne Messung

    // ---- Seite ----
    std::wstring leistStand() const { return !opt.leist ? L"Aus" : leistJetzt.fps < 0 ? L"Wartet auf GMod" : z(leistJetzt.fps) + L" FPS" + (leistJetzt.ping < 0 ? L"" : L", " + z(leistJetzt.ping) + L" ms"); }
    std::filesystem::path serverDatei() const { return buch.ordner / L"server.txt"; }
    void ladeServer() { std::ifstream f(serverDatei()); std::string s; std::getline(f, s); leistung.server(leist::adresse(s) ? s : leist::standardServer); }
    void setzeServer(const std::string& s) { auto a = leist::adresse(s); if (!a) { serverText = L"In der Zwischenablage steht keine Adresse wie 45.157.232.22:27030."; return; } const auto n = a->first + ":" + a->second; serverText.clear(); leistung.server(n); leistJetzt.ping = leistJetzt.verlust = -1; leistJetzt.server.clear(); std::error_code e; if (n == leist::standardServer) std::filesystem::remove(serverDatei(), e); else std::ofstream(serverDatei()) << n << '\n'; }
    void serverAusAblage() { std::string s; if (OpenClipboard(hwnd)) { if (HANDLE h = GetClipboardData(CF_UNICODETEXT)) if (auto* t = (const wchar_t*)GlobalLock(h)) { s = utf8(std::wstring(t, wcsnlen(t, 250))); GlobalUnlock(h); } CloseClipboard(); } setzeServer(s); }
    void vorlage(int i) { // ein Klick, alles passt zusammen. Platz, Groesse und Reihenfolge bleiben.
        struct V { int art, name, schrift, dick, farbe, nfarbe, grund, ecken, rahmen, kurve, luft, was; }; static constexpr V v[] = { { 0, 0, 0, 1, 0, 0, 70, 12, 0, 0, 18, 3 }, { 0, 2, 1, 2, 2, 0, 0, 0, 0, 0, 14, 3 }, { 1, 0, 2, 1, 1, 0, 80, 4, 0, 1, 6, 31 }, { 2, 1, 1, 1, 2, 0, 85, 10, 0, 0, 8, 15 } };
        auto& q = v[i]; opt.lart = q.art; opt.lname = q.name; opt.lschrift = q.schrift; opt.ldick = q.dick; opt.lfarbe = q.farbe; opt.lnfarbe = q.nfarbe; opt.lgrund = q.grund; opt.lecken = q.ecken; opt.lrahmen = q.rahmen; opt.lkurve = q.kurve; opt.lluft = q.luft; opt.lwas = q.was; merkeOptionen();
    }
    void leistSeite(const R4& a) {
        const float x0 = a.x + randS, W1 = a.w - 2 * randS; seitenkopf(a, L"FPS und Ping"); const bool neben = W1 >= 760; float b = neben ? std::min(480.f, W1 - 330) : std::min(W1, 640.f); if (neben) timerVorschau(x0 + b + S::abstand, kopfS, std::min(620.f, W1 - b - S::abstand), {}, 3);
        const Roll q = rollAuf({ x0 - 4, kopfS, b + (neben ? 16.f : 22.f), a.h - kopfS }, rollItems); float y = kopfS - rollItems + 1; const float x = x0; auto an = [this](int& v) { return [this, &v](bool w) { v = w; merkeOptionen(); }; };
        float y1 = auf(600, x, y, b); y1 = schalterZ(x, y1, b, L"Über GMod zeigen", L"GMod muss randlos oder im Fenster laufen.", opt.leist, an(opt.leist)); y1 = schalterZ(x, y1, b, L"Nur, wenn GMod vorne ist", L"", opt.lnur, an(opt.lnur));
        if (!leistJetzt.fpsGeht) y1 = textZ(x, y1, b, L"Die FPS lassen sich gerade nicht messen. Läuft GMod als Administrator, dann starte es normal.", F::warn); y = zu(600, y1); if (!neben) y = timerVorschau(x, y, b, {}, 3);
        y1 = auf(601, x, y, b, L"Vorlagen"); y1 = reihe(x + E1, y1 + 8, b - 2 * E1, { L"Schlicht", L"Nur Zahlen", L"Technik", L"Kacheln" }, -1, [this](int i) { vorlage(i); }) + 12; y = zu(601, y1);
        y1 = auf(602, x, y, b, L"Was drinsteht"); const auto fo = leistFolge();
        for (int k = 0; k < 5; k++) { // Schalter rechts, davor die Pfeile fuer die Reihenfolge
            const int i = fo[k]; const float h = zeile(x, y1, b, leistArten[i].lang, leistArten[i].info, 136), xr = x + b - E1 - 40; wippe(x + b - E1, y1 + h / 2 - 12, opt.lwas >> i & 1, 7000 + i); knopf({ xr - 8, y1, 56, h }, [this, i] { opt.lwas ^= 1 << i; merkeOptionen(); });
            for (int d = 0; d < 2; d++) { const R4 t{ xr - 78 + d * 32, y1 + h / 2 - 15, 30, 30 }; const bool geht = d ? k < 4 : k > 0; if (geht && drauf(t)) rund(t, S::klein, F::ueber, F::hell ? .07f : .12f); symbol(d ? 0xE70D : 0xE70E, t, 12, F::matt, geht ? 1.f : .3f); if (geht) knopf(t, [this, k, d] { schiebeLeist(k, d ? 1 : -1); }); } y1 += h;
        }
        y1 = schalterZ(x, y1, b, L"FPS-Kurve", L"Die letzte Minute als Linie.", opt.lkurve, an(opt.lkurve)); y = zu(602, y1);
        y1 = auf(603, x, y, b, L"Anordnung"); y1 = wahlZ(x, y1, b, L"Aufbau", L"", { L"Zeile", L"Spalte", L"Kacheln" }, opt.lart, [this](int i) { opt.lart = i; merkeOptionen(); }); y1 = wahlZ(x, y1, b, L"Namen", L"", { L"Daneben", L"Darüber", L"Keine" }, opt.lname, [this](int i) { opt.lname = i; merkeOptionen(); });
        y1 = schieberZ(x, y1, b, 20, L"Größe", z(opt.lgroesse) + L" %", (opt.lgroesse - 50) / 250.f, [this](float w) { opt.lgroesse = 50 + (int)std::lround(w * 50) * 5; }); y1 = schieberZ(x, y1, b, 21, L"Abstand", z(opt.lluft), opt.lluft / 40.f, [this](float w) { opt.lluft = (int)std::lround(w * 40); }); y = zu(603, y1);
        y1 = auf(604, x, y, b, L"Schrift"); { std::vector<Punkt1> v; std::vector<int> nr; int wahl1 = 0; for (int i = 0; i < (int)std::size(leistSchriften); i++) if (!i || hatSchrift(leistSchriften[i].f)) { if (i == opt.lschrift) wahl1 = (int)v.size(); v.push_back({ leistSchriften[i].n, L"" }); nr.push_back(i); } const float h = zeile(x, y1, b, L"Schriftart", L"", 220), wb = breite(v[wahl1].n, 14, true) + 54; wahlknopf(x + b - E1 - wb, y1 + (h - S::hoch) / 2, L"leistschrift", L"", v, wahl1, [this, nr](int i) { opt.lschrift = nr[i]; merkeOptionen(); }); y1 += h; }
        y1 = wahlZ(x, y1, b, L"Stärke", L"", { L"Normal", L"Kräftig", L"Fett" }, opt.ldick, [this](int i) { opt.ldick = i; merkeOptionen(); }); y = zu(604, y1);
        y1 = auf(605, x, y, b, L"Farben"); y1 = wahlZ(x, y1, b, L"Zahlen", L"", { L"Weiß", L"Akzent", L"Nach Wert", L"Eigene" }, opt.lfarbe, [this](int i) { opt.lfarbe = i; merkeOptionen(); }); if (opt.lfarbe == 2) y1 = textZ(x, y1, b, L"Grün ab 60 FPS und unter 60 ms, Orange dazwischen, Rot unter 30 FPS oder ab 120 ms.", 0xFF000000, 12);
        if (opt.lfarbe == 3) y1 = schieberZ(x, y1, b, 22, L"Farbe der Zahlen", L"", opt.lfton / 359.f, [this](float w) { opt.lfton = (int)std::lround(w * 359); }, true);
        if (opt.lname != 2 || (opt.lwas & 22)) { y1 = wahlZ(x, y1, b, L"Namen und Einheiten", L"", { L"Grau", L"Akzent", L"Eigene" }, opt.lnfarbe, [this](int i) { opt.lnfarbe = i; merkeOptionen(); }); if (opt.lnfarbe == 2) y1 = schieberZ(x, y1, b, 23, L"Farbe der Namen", L"", opt.lnton / 359.f, [this](float w) { opt.lnton = (int)std::lround(w * 359); }, true); }
        y1 = schieberZ(x, y1, b, 24, L"Hintergrund", !opt.lgrund ? L"unsichtbar" : z(opt.lgrund) + L" %", opt.lgrund / 100.f, [this](float w) { opt.lgrund = (int)std::lround(w * 20) * 5; }); if (opt.lgrund) { y1 = schieberZ(x, y1, b, 25, L"Runde Ecken", opt.lecken ? z(opt.lecken) : L"eckig", opt.lecken / 30.f, [this](float w) { opt.lecken = (int)std::lround(w * 30); }); y1 = schalterZ(x, y1, b, L"Rahmen", L"", opt.lrahmen, an(opt.lrahmen)); } y = zu(605, y1);
        y1 = auf(606, x, y, b, L"Server für den Ping"); const auto sv = weit(leistung.server()); y1 = knopfZ(x, y1, b, leistJetzt.server.empty() ? sv : weit(leistJetzt.server), leistJetzt.stumm ? sv + L". Antwortet gerade nicht." : leistJetzt.server.empty() ? L"Wird gefragt, sobald GMod läuft." : sv + L", Karte " + weit(leistJetzt.karte), L"Einfügen", [this] { serverAusAblage(); });
        if (!serverText.empty()) y1 = textZ(x, y1, b, serverText, F::rot, 12); if (leistung.server() != leist::standardServer) y1 = knopfZ(x, y1, b, L"ModernGaming SCP-RP", L"", L"Zurücksetzen", [this] { setzeServer(leist::standardServer); }); y1 = textZ(x, y1, b, L"Anderer Server? Adresse kopieren, dann auf Einfügen. Der Ping wird alle 2 Sekunden selbst gemessen und kann ein paar ms vom Scoreboard abweichen.", 0xFF000000, 12); y = zu(606, y1);
        rollZu(q, y); blende(1, 212, { a.x, kopfS, a.w, a.h });
    }
