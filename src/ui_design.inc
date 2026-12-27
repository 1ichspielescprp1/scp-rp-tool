    // Design 1 (nach Aufgabe, Menue oben) und Design 2 (Tabelle, Menue links mit Werten). Karte, Navi und alle anderen Seiten sind dieselben wie in den Layouts. Wird in die Klasse App eingebunden.
public:
    bool zeigWahl = false, zeigSprache = false; std::wstring spFilterN_; int spFilter_ = 0;
    void setzeDesign(int l) { opt.layout = l; opt.design = 1; opt.look = AkzentGelb; opt.ton = -1; menue_ = {}; }
private:
    static constexpr float d1H = 56; bool imKlein_ = false;
    float eck(const R4& a, float rd) const { return rd < a.h / 2 - .6f ? std::min(rd, 3.f) : rd; } // fast eckig, runde Knoepfe bleiben rund
    // Grosse Ziffern
    float ziffern(const std::wstring& s, float x, float y, int g, UINT f, bool malen = true) {
        auto& q = schrift_[200000 + g]; if (!q) { dw_->CreateTextFormat(hatSchrift(L"Bahnschrift") ? L"Bahnschrift" : L"Segoe UI", nullptr, DWRITE_FONT_WEIGHT_SEMI_BOLD, DWRITE_FONT_STYLE_NORMAL, DWRITE_FONT_STRETCH_NORMAL, (float)g, L"de-DE", &q); q->SetWordWrapping(DWRITE_WORD_WRAPPING_NO_WRAP); }
        const std::wstring& t = T(s); ComPtr<IDWriteTextLayout> l; dw_->CreateTextLayout(t.c_str(), (UINT32)t.size(), q.Get(), 2000, g * 1.3f, &l); if (!l) return 0; if (malen) { if (protokoll && malt_) worte_.push_back({ { x, y, 10, (float)g }, s, g }); rt_->DrawTextLayout({ x, y }, l.Get(), p(f)); } DWRITE_TEXT_METRICS m; l->GetMetrics(&m); return m.widthIncludingTrailingWhitespace;
    }
    // ---- Menue von Design 1: eine Zeile oben
    void d1Leiste() {
        voll({ 0, 0, B, d1H }, F::seite); voll({ 0, d1H - 1, B, 1 }, F::ueber, .10f); zeichen({ 16, 12, 32, 32 }); const Bereich jetzt1 = abschnitt(); const int of = offene(); float sum = 0; for (auto& e : eintraege()) sum += breite(e.n, 14, e.b == jetzt1);
        const float st1 = breite(standKurz().kurz, 12, true) + 48, platz1 = B - 60 - sum; const bool punkt = platz1 - st1 < 13 * 14; const float l = std::clamp((platz1 - (punkt ? 50 : st1)) / 13, 6.f, 28.f); float x = 60;
        for (auto& e : eintraege()) { const bool an = e.b == jetzt1; const float w = breite(e.n, 14, an) + l; const R4 q{ x, 0, w, d1H - 1 }; if (!an && drauf(q)) voll(q, F::ueber, .05f); text(e.n, q, 14, an ? F::text : F::matt, M_, an); if (an) voll({ x + 2, d1H - 3, w - 4, 3 }, F::text); if (e.b == B_Verlauf && of) rt_->FillEllipse({ { x + w - 4, 19 }, 3.5f, 3.5f }, p(F::rot)); leistenKnopf(q, [this, b = e.b] { zuBereich(b); }); x += w; }
        if (punkt) standFeld({ B - 46, 11, 34, 34 }, true, 0); else standRechts(B - 10, 11, st1);
    }
    // ---- Menue von Design 2: links, mit den Zahlen von gerade
    void d2Leiste() {
        voll({ 0, 0, seiteB, H }, F::seite); zeichen({ 18, 16, 36, 36 }); text(L"SCP-RP-Tool", { 64, 15, seiteB - 74, 20 }, 14, F::text, L_, true); text(L"Version " + weit(VERSION_TEXT), { 64, 34, seiteB - 74, 17 }, 12, F::matt); const Bereich jetzt1 = abschnitt(); const int of = offene(); const auto w1 = werteAus(alle(), L"", L"", waffenAlle()); float y = 72; int g1 = 0; const float h = std::clamp((H - 72 - 90 - 3 * 14) / 13, 28.f, 38.f);
        for (auto& e : eintraege()) {
            if (e.gruppe != g1) { if (e.gruppe < 4) y += 14; g1 = e.gruppe; } const R4 q{ 0, y, seiteB, h }; const bool an = e.b == jetzt1; if (an) voll(q, F::gelb); else if (drauf(q)) voll(q, F::ueber, .06f); std::wstring w; bool rot1 = false;
            if (e.b == B_Karte) { if (const auto zo = kartenZone(); zo) w = *zo; } else if (e.b == B_Chancen && w1.n) w = prozent((double)w1.fund / w1.n); else if (e.b == B_Verlauf && w1.n) { rot1 = of > 0; w = of ? z(of) + L" offen" : z(w1.n); } else if (e.b == B_Spick) w = z((int)spick::scps().size()) + L" SCPs"; else if (e.b == B_Mitlesen) w = leser.pause ? L"Pause" : L"an"; else if (e.b == B_Wege && !wege.empty()) w = z((int)wege.size());
            text(e.n, { 20, y, 130, h }, 14, an ? F::dunkel : F::text, L_, an); if (!w.empty()) text(w, { 124, y, seiteB - 140, h }, 12, an ? F::dunkel : rot1 ? F::rot : F::matt, R_, an); leistenKnopf(q, [this, b = e.b] { zuBereich(b); }); y += h;
        }
        standUnten(y);
    }
    // ---- Reiter als Text, der gewaehlte ist unterstrichen
    float spReiter(float x, float y, float b) {
        const auto t = spTeile(); float s = 0; for (int i = 0; i < (int)t.size(); i++) s += breite(t[i], 14, i == spTeil_); const float l = std::clamp((b - s) / t.size(), 10.f, 26.f); const UINT f = opt.layout == L_D2 ? F::gelb : F::text;
        for (int i = 0; i < (int)t.size(); i++) { const bool an = i == spTeil_; const float w = breite(t[i], 14, an); const R4 q{ x - l / 2, y, w + l, 32 }; text(t[i], { x, y, w + 4, 32 }, 14, an || drauf(q) ? F::text : F::matt, L_, an); if (an) voll({ x, y + 30, w, 2 }, f); knopf(q, [this, i] { spTeil_ = i; rollItems = rollOrte = 0; fokus = 0; }); x += w + l; } return y + 32;
    }
    static UINT spFarbe(int g) { return g == 0 ? F::warn : g == 1 ? F::rot : F::gut; }
    bool spImJob(const std::wstring& nr) const { for (auto* s : andereListe()) if (s->nr == nr) return true; return false; }
    static std::pair<std::wstring, std::wstring> spTeileSchritt(const std::wstring& s) { const auto i = s.find(L": "); if (i != s.npos && i + 2 < s.size() && iswdigit(s[i + 2])) return { s.substr(0, i), s.substr(i + 2) }; return { s, L"" }; }
    static constexpr const wchar_t* spUnsicher = L"Nicht sicher, kann falsch sein.";
    // ---- SCPs in Design 1: links nach Aufgabe sortiert, rechts gross eins davon
    void spDesign1(const R4& a) {
        auto& v = spick::scps(); int an = -1; for (int i = 0; i < (int)v.size(); i++) if (spScp_ == v[i].nr) an = i; if (an < 0) { an = 2; } const float lw = a.w < 1200 ? 300.f : 344.f; voll({ 0, 0, lw, H }, F::flaeche); voll({ lw - 1, 0, 1, H }, F::linie);
        static const wchar_t* gn[] = { L"Einfangen", L"Abknallen", L"Friedlich" }; const float zh = std::clamp((H - 24 - 3 * 34) / v.size(), 20.f, 32.f); float y = 6;
        for (int g = 0; g < 3; g++) { text(gn[g], { 24, y + 8, lw - 40, 22 }, 14, spFarbe(g), L_, true); y += 34; for (int i = 0; i < (int)v.size(); i++) { auto& s = v[i]; auto& k = spick::kurz(s.nr); if (k.gruppe != g) continue; const R4 q{ 0, y, lw - 1, zh }; const bool da = i == an; if (da) voll(q, F::text); else if (drauf(q)) voll(q, F::ueber, .06f); const UINT f = da ? F::grund : F::text; const float zg = zh < 24 ? 14.f : 17.f; ziffern(s.nr, 24, y + zh / 2 - zg * .62f, (int)zg, f); const float ub = s.sicher ? 0 : breite(L"nicht sicher", 12) + 10; text(k.kurz, { 82, y, lw - 96 - ub, zh }, 14, da ? f : F::matt); if (ub) text(L"nicht sicher", { lw - 14 - ub, y, ub, zh }, 12, f, R_); if (spImJob(s.nr)) rt_->FillEllipse({ { 13, y + zh / 2 }, 4, 4 }, p(F::rot)); knopf(q, [this, n = std::wstring(s.nr)] { spScp_ = n; rollItems = 0; }); y += zh; } }
        const float x = lw + (a.w < 1200 ? 36.f : 56.f), b = std::min(a.w - x - 40, 940.f); spReiter(x, 20, b); auto q = rollAuf({ x - 4, 60, a.w - x, H - 60 }, rollItems); y = 60 - rollItems; auto& s = v[an]; auto& k = spick::kurz(s.nr);
        const float zb = ziffern(s.nr, x - 4, y + 2, 132, F::text) + 22, kb = b - zb; const float hh = hoehe(k.kurz, 28, kb, true); text(gn[k.gruppe], { x + zb, y + 124 - hh - 30, kb, 28 }, 22, spFarbe(k.gruppe), L_, true); umbruch(k.kurz, x + zb, y + 126 - hh, kb, 28, F::text, true); y += 156;
        if (spImJob(s.nr)) { text(L"Ist gerade als SCP im Job.", { x, y, b, 22 }, 14, F::rot, L_, true); y += 32; }
        if (k.rot >= 0) { const std::wstring w = s.schritte[k.rot]; const float h = hoehe(w, 17, b - 36, true) + 28; rund({ x, y, b, h }, S::tafel, F::rot, F::hell ? .14f : .24f); umbruch(w, x + 18, y + 14, b - 36, 17, F::text, true); y += h + 12; }
        const auto st = spSteck(s); const bool neben = b >= 640; const float sb = neben ? 200.f : b, tb = neben ? b - sb - 48 : b; float y1 = y; int nr = 1; std::vector<std::wstring> t; for (int i = 0; i < (int)s.schritte.size(); i++) { if (i == k.rot) { if (*k.statt) t.push_back(k.statt); } else t.push_back(s.schritte[i]); }
        for (auto& c : t) { const auto [n, u] = spTeileSchritt(c); if (nr > 1) voll({ x, y1, tb, 1 }, F::linie); const float ex = t.size() > 1 ? 44.f : 0; if (ex) ziffern(z(nr), x, y1 + 13, 22, F::matt); y1 += 14 + umbruch(n, x + ex, y1 + 13, tb - ex, 22, F::text); if (!u.empty()) { text(u, { x + ex, y1, tb - ex, 20 }, 14, F::matt); y1 += 20; } y1 += 14; nr++; }
        if (!s.sicher) { text(spUnsicher, { x, y1, tb, 22 }, 14, F::warn); y1 += 30; } float y2 = neben ? y + 16 : y1 + 12; for (auto& [n, w] : st) { const float fx = neben ? x + b - sb : x; text(n, { fx, y2, sb, 18 }, 12, F::matt); y2 += 19 + umbruch(w, fx, y2 + 19, sb, 14, F::text, true) + 14; }
        y = std::max(y1, y2) + 24; for (auto [n, w] : { std::pair{ L"Bei jedem Breach", L"Hilfst du beim Einfangen? Dann ab in den MTF/CT-Funk." }, { L"Gegenstände", L"Zurück in die Zelle oder auf den Persistenztisch. 178 nicht aufsetzen, 513 nicht läuten." } }) { voll({ x, y, b, 1 }, F::linie); text(n, { x, y + 11, 140, 20 }, 14, F::text, L_, true); y += 12 + std::max(20.f, umbruch(w, x + 144, y + 11, b - 144, 14, F::matt)) + 12; } rollZu(q, y);
    }
    // ---- SCPs in Design 2: eine Tabelle mit Filter, die angeklickte Zeile klappt auf
    void spDesign2(const R4& a) {
        const float x = randS, b = a.w - 2 * randS; text(L"Spickzettel", { x, 22, 220, 40 }, 28, F::text, L_, true); const float tw = breite(L"Spickzettel", 28, true) + 36; float rb = 0; for (auto& t : spTeile()) rb += breite(t, 14, true) + 10; const bool tief = rb > b - tw; /* kleines Fenster, grosse Schrift: Reiter unter die Ueberschrift */ spReiter(tief ? x : x + tw, tief ? 64.f : 27.f, tief ? b : b - tw); auto& v = spick::scps();
        static const wchar_t* fn[] = { L"Alle", L"Taser wirkt", L"Leine", L"Handschellen", L"Mit Waffen nicht zu töten" }; auto passt = [](const spick::Scp& s, int f) { const std::wstring m = s.fessel; return f == 0 || (f == 1 && s.taser == 1) || (f == 2 && m.starts_with(L"Leine")) || (f == 3 && m.starts_with(L"Handschellen")) || (f == 4 && s.leben >= 100000); };
        float cx = x, y = tief ? 112.f : 78.f; for (int i = 0; i < 5; i++) { int n = 0; for (auto& s : v) n += passt(s, i); const float w1 = breite(fn[i], 14, true), w = w1 + breite(z(n), 14) + 34; if (cx > x && cx + w > x + b) { cx = x; y += 38; } const R4 q{ cx, y, w, 32 }; const bool an = i == spFilter_; if (an) voll(q, F::text); else { if (drauf(q)) voll(q, F::ueber, .06f); ring(q, 0, F::linie); } text(fn[i], { cx + 13, y, w1 + 4, 32 }, 14, an ? F::grund : F::text, L_, true); text(z(n), { cx, y, w - 13, 32 }, 14, an ? F::grund : F::matt, R_); knopf(q, [this, i] { spFilter_ = i; rollItems = 0; }); cx += w + 8; } y += 42;
        const bool eng = b < 700; const float c1 = 74, c2 = b * (eng ? .44f : .46f), c3 = b * (eng ? .645f : .665f), c4 = b * .895f; auto zelle = [&, sg = eng ? 12 : 14](const std::wstring& t, float x1, float x2, float y1, float h, UINT f, Aus r1 = L_, bool fett = false, int g = 0) { if (!g) g = sg; text(t, { x + x1, y1, x2 - x1 - (r1 == L_ ? 10 : 0), h }, g, f, r1, fett); };
        zelle(L"Nummer", 12, c1, y, 24, F::matt, L_, false, 12); zelle(L"Was tun", c1, c2, y, 24, F::matt, L_, false, 12); zelle(L"Taser", c2, c3, y, 24, F::matt, L_, false, 12); zelle(L"Mitnehmen mit", c3, c4 - 70, y, 24, F::matt, L_, false, 12); zelle(L"Leben", c4 - 130, c4, y, 24, F::matt, R_, false, 12); zelle(L"Ab Level", c4, b - 10, y, 24, F::matt, R_, false, 12); y += 26;
        auto q = rollAuf({ x - 2, y, b + 22, H - y }, rollItems); y -= rollItems; static const wchar_t* tn[] = { L"wirkt nicht", L"wirkt", L"nur ganz kurz", L"nur normaler Teddy" };
        for (auto& s : v) if (passt(s, spFilter_)) {
            auto& k = spick::kurz(s.nr); const bool auf1 = spScp_ == s.nr; float eh = 0; const int n = (int)s.schritte.size(), sp = n <= 4 ? n : 3; const float sw = (b - c1 - 14 - (sp - 1) * 20) / sp; std::vector<float> rh; if (auf1) { for (int i = 0; i < n; i += sp) { float h = 0; for (int j = i; j < std::min(n, i + sp); j++) h = std::max(h, hoehe(s.schritte[j], 14, sw)); rh.push_back(h + 22); eh += h + 22; } eh += s.sicher ? 6 : 28; }
            const R4 r1{ x, y, b, 33 + eh }; if (auf1) voll(r1, F::hoch); else if (drauf(r1)) voll(r1, F::ueber, .05f); voll({ x, y, b, 1 }, F::linie); const float h = 33; ziffern(s.nr, x + 12, y + 6, 17, F::text); if (spImJob(s.nr)) rt_->FillEllipse({ { x + 5, y + 17 }, 3.5f, 3.5f }, p(F::rot)); const float ub = s.sicher ? 0 : breite(L"nicht sicher", 12) + 10; zelle(k.kurz, c1, c2 - ub, y, h, F::text, L_, auf1); if (ub) zelle(L"nicht sicher", c1 + std::min(breite(k.kurz, 14, auf1) + 10, c2 - c1 - ub), c2, y, h, F::rot, L_, false, 12);
            if (s.taser >= 0) { const R4 t{ x + c2, y + 11, 12, 12 }; if (s.taser == 1) voll(t, F::akz); else { ring(t, 0, s.taser ? F::akz : F::matt, 1, 1.5f); if (s.taser >= 2) voll({ t.x, t.y, 6, 12 }, F::akz); } zelle(tn[s.taser], c2 + 20, c3, y, h, F::text); } else zelle(L"unbekannt", c2, c3, y, h, F::matt);
            const std::wstring m = s.fessel; const std::wstring mk = m.empty() ? L"unbekannt" : m.starts_with(L"Nur der ") ? m.substr(8) : m.substr(0, m.find(L',')); zelle(mk, c3, c4 - 70, y, h, m.empty() ? F::matt : F::text); zelle(!s.leben ? L"unbekannt" : s.leben >= 100000 ? L"nicht zu töten" : z(s.leben), c4 - 130, c4, y, h, s.leben && s.leben < 100000 ? F::text : F::matt, R_); zelle(s.level ? z(s.level) + (s.vip ? L" VIP" : L"") : L"unbekannt", c4, b - 10, y, h, s.level ? F::text : F::matt, R_);
            if (auf1) { float ey = y + 36; for (int i = 0; i < n; i++) { const float ex = x + c1 + (i % sp) * (sw + 20); if (i && i % sp == 0) ey += rh[i / sp - 1]; const bool ro = i == k.rot; voll({ ex, ey, sw, 2 }, ro ? F::rot : F::text); umbruch(s.schritte[i], ex, ey + 7, sw, 14, ro ? F::rot : F::text); } if (!s.sicher) text(spUnsicher, { x + c1, y + r1.h - 26, b - c1, 20 }, 12, F::warn); }
            knopf(r1, [this, n1 = std::wstring(s.nr)] { spScp_ = spScp_ == n1 ? L"" : n1; }); y += r1.h;
        }
        voll({ x, y, b, 1 }, F::linie); y = textZ(x - 4, y + 4, b, L"Hilfst du beim Einfangen? Dann ab in den MTF/CT-Funk. Gegenstände: zurück in die Zelle oder auf den Persistenztisch. 178 nicht aufsetzen, 513 nicht läuten."); rollZu(q, y);
    }
    // ---- Echtes, verkleinertes Bild von einem Design, nichts darin ist anklickbar
    void kleinesDesign(const R4& q, int l) {
        const auto o = opt.layout; const auto an = ansicht; const int te = spTeil_, fi = spFilter_; const auto sc = spScp_; const float ro = rollItems, b0 = B, h0 = H, x0 = mx, y0 = my; const auto kf = kf_, pl = platz_, kfe = kartenFeld; const size_t k0 = knopf_.size(), g0 = regler_.size(), f0 = rollFeld_.size(), w0 = worte_.size(); const bool e0 = erste_, me = menueNeu_, gl = glasDa_;
        opt.layout = l; ansicht = Ansicht::Spick; spTeil_ = spFilter_ = 0; spScp_ = L"049"; rollItems = 0; mx = my = -9999; B = 1320; H = 825; imKlein_ = true; malt_ = false; farbenAn(true); D2D1_MATRIX_3X2_F alt; rt_->GetTransform(&alt); rt_->PushAxisAlignedClip(r(q), D2D1_ANTIALIAS_MODE_PER_PRIMITIVE); const float s = q.w / B; rt_->SetTransform(D2D1::Matrix3x2F::Scale(s, s) * D2D1::Matrix3x2F::Translation(q.x, q.y) * *D2D1::Matrix3x2F::ReinterpretBaseType(&alt));
        voll({ 0, 0, B, H }, F::grund); rahmen(); rt_->SetTransform(alt); rt_->PopAxisAlignedClip(); opt.layout = o; ansicht = an; spTeil_ = te; spFilter_ = fi; spScp_ = sc; rollItems = ro; B = b0; H = h0; mx = x0; my = y0; kf_ = kf; platz_ = pl; kartenFeld = kfe; knopf_.resize(k0); regler_.resize(g0); rollFeld_.resize(f0); worte_.resize(w0); erste_ = e0; menueNeu_ = me; glasDa_ = gl; imKlein_ = false; malt_ = true; farbenAn();
    }
    void designKarte(const R4& q, int l, bool an) { kleinesDesign(q, l); const R4 g{ q.x - 4, q.y - 4, q.w + 8, q.h + 8 }; if (an || drauf(q)) ring(g, 4, an ? F::gelb : F::text, an ? 1.f : .5f, 2.5f); else ring(q, 0, F::ueber, .2f); }
    // ---- Beim allerersten Start: welche Sprache?
    bool fragtSprache() const { return !imKlein_ && !klein() && (zeigSprache || (!opt.sprache && !opt.design && (stumm ? GetEnvironmentVariableW(L"FUNDBUCH_DESIGNWAHL", nullptr, 0) != 0 : !demo))); }
    void sprachWahl() {
        const float w = std::min((B - 2 * 48 - 24) / 2, 340.f), h = 168, x = std::floor((B - 2 * w - 24) / 2); float y = std::max(24.f, std::floor((H - h - 130) / 2)); text(L"Sprache / Language", { x, y, 2 * w + 24, 44 }, 28, F::text, L_, true); text(L"Du kannst sie jederzeit in den Einstellungen wechseln. You can change it in the settings at any time.", { x, y + 44, 2 * w + 24, 44 }, 14, F::matt, L_, false, false, true); y += 104;
        for (int i = 0; i < 2; i++) { const R4 q{ x + i * (w + 24), y, w, h }; const bool d = drauf(q); rund(q, S::tafel, F::ueber, d ? .1f : .05f); ring(q, S::tafel, d ? F::gelb : F::ueber, d ? 1.f : .16f, d ? 2.f : 1.f); text(i ? L"English" : L"Deutsch", { q.x + 22, q.y + 18, w - 44, 40 }, 28, F::text, L_, true); text(i ? L"Everything in English. Item names stay German, like on the server." : L"Alles auf Deutsch.", { q.x + 22, q.y + 60, w - 44, 44 }, 14, F::matt, L_, false, false, true); const R4 t{ q.x + 22, q.y + h - 54, 150, 36 }; rund(t, S::knopf, F::text, d ? .85f : 1); text(i ? L"Use English" : L"Deutsch nehmen", t, 14, F::grund, M_, true); knopf(q, [this, i] { opt.sprache = i + 1; zeigSprache = false; merkeOptionen(); }); }
    }
    // ---- Beim ersten Start: welches Design?
    bool fragtDesign() const { return !imKlein_ && !klein() && (zeigWahl || (!opt.design && (stumm ? GetEnvironmentVariableW(L"FUNDBUCH_DESIGNWAHL", nullptr, 0) != 0 : !demo))); }
    void designWahl() {
        const float w = min3((B - 2 * 48 - 32) / 2, 760.f, (H - 270) * 1.6f), h = std::floor(w * .625f), x = std::floor((B - 2 * w - 32) / 2); float y = std::max(24.f, std::floor((H - h - 246) / 2)); text(L"Welches Design willst du?", { x, y, 2 * w + 32, 44 }, 28, F::text, L_, true); text(L"Beide können dasselbe. Du kannst jederzeit in den Einstellungen wechseln.", { x, y + 44, 2 * w + 32, 24 }, 14, F::matt); y += 90;
        for (int i = 0; i < 2; i++) { const R4 q{ x + i * (w + 32), y, w, h }; designKarte(q, L_D1 + i, false); text(i ? L"Design 2" : L"Design 1", { q.x, y + h + 14, w, 30 }, 22, F::text, L_, true); text(i ? L"Alles in einer Tabelle, Menü links mit Zahlen" : L"Groß und übersichtlich, Menü oben", { q.x, y + h + 44, w, 22 }, 14, F::matt); const R4 t{ q.x, y + h + 80, 180, 38 }; rund(t, S::knopf, F::text, drauf(t) ? .85f : 1); text(i ? L"Design 2 nehmen" : L"Design 1 nehmen", t, 14, F::grund, M_, true); knopf(t, [this, i] { nimmDesign(L_D1 + i); }); knopf(q, [this, i] { nimmDesign(L_D1 + i); }); }
    }
    void nimmDesign(int l) { if (fragtDesign() && !opt.design) opt.imfrage = 0; /* nur beim ersten Start, nicht beim Wechseln in den Einstellungen */ setzeDesign(l); zeigWahl = false; merkeOptionen(); }
    // ---- Danach beim ersten Start: Menue im Spiel, ja oder nein, und mit welcher Taste?
public:
    bool zeigMenue = false, imWartet_ = false, imFalsch_ = false;
    bool fragtMenue() const { return !imKlein_ && !klein() && (zeigMenue || !opt.imfrage); }
    void nimmMenue(bool an) { opt.im = an; opt.imfrage = 1; zeigMenue = imWartet_ = imFalsch_ = false; merkeOptionen(); }
    void imNeueTaste(int t) { // nur Tasten, die man zum Schreiben und Laufen nicht braucht
        std::lock_guard l(sperre); if (t == VK_ESCAPE) { imWartet_ = imFalsch_ = false; neuMalen(); return; }
        for (auto& [k, n] : imTasten) if (k == t) { opt.imtaste = t; imWartet_ = imFalsch_ = false; merkeOptionen(); neuMalen(); return; }
        imFalsch_ = true; neuMalen();
    }
    void menueWahl() {
        const float w = std::min(B - 96, 640.f), x = std::floor((B - w) / 2); float y = std::max(24.f, std::floor((H - 380) / 2)); text(L"Menü direkt im Spiel?", { x, y, w, 44 }, 28, F::text, L_, true);
        umbruch(L"Eine Taste öffnet das Tool über GMod: Funde, Navi, Timer und Spickzettel, ohne Alt+Tab. GMod muss dafür randlos oder im Fenster laufen.", x, y + 48, w, 14, F::matt); y += 114;
        const R4 q{ x, y, w, 116 }; rund(q, S::tafel, F::ueber, .05f); ring(q, S::tafel, imWartet_ ? F::gelb : F::ueber, imWartet_ ? 1.f : .16f, imWartet_ ? 2.f : 1.f);
        text(L"Taste zum Öffnen", { q.x + 22, q.y + 16, 300, 22 }, 14, F::matt); text(imWartet_ ? L"Drück jetzt eine Taste" : imTastenNamen()[imTasteNr(opt.imtaste)], { q.x + 22, q.y + 38, w - 220, 40 }, 28, F::text, L_, true);
        text(imFalsch_ ? L"Die geht nicht. Nimm zum Beispiel Bild hoch, Einfg, F7 oder eine Taste vom Nummernblock." : imWartet_ ? L"Esc bricht ab." : L"Hast du die nicht? Dann nimm eine andere.", { q.x + 22, q.y + 82, w - 44, 22 }, 14, imFalsch_ ? F::warn : F::matt);
        const R4 a{ q.x + w - 172, q.y + 38, 150, 38 }; rund(a, S::knopf, F::ueber, drauf(a) ? .2f : .12f); text(imWartet_ ? L"Abbrechen" : L"Andere Taste", a, 14, F::text, M_, true); knopf(a, [this] { imWartet_ = !imWartet_; imFalsch_ = false; }); y += 116 + 24;
        const R4 j{ x, y, 200, 42 }, n{ x + 212, y, 200, 42 }; rund(j, S::knopf, F::text, drauf(j) ? .85f : 1); text(L"Ja, mit Menü", j, 14, F::grund, M_, true); knopf(j, [this] { nimmMenue(true); }); ring(n, S::knopf, F::ueber, drauf(n) ? .5f : .25f); text(L"Nein, nur das Fenster", n, 14, F::text, M_, true); knopf(n, [this] { nimmMenue(false); });
        text(L"Ändern kannst du beides in den Einstellungen unter „Menü im Spiel“.", { x, y + 58, w, 22 }, 14, F::matt);
    }
