    // Bausteine der Oberflaeche, ruhig wie die Einstellungen von macOS. Masse, Farben und Schriftgroessen stehen in stil.h. Wird in die Klasse App eingebunden.
    // Regeln: eine Hauptaktion je Seite in der Akzentfarbe, Zeilen ohne Symbole, Milchglas nur bei der Seitenleiste und den Feldern ueber der Karte.
    static constexpr float randS = S::rand, kopfS = S::kopf, E1 = S::zeile;
    bool drauf(const R4& a) const { return !menueAuf() && a.in(mx, my); }
    void knopf(const R4& a, std::function<void()> f) { knopf_.push_back({ a, std::move(f), false, folge_++, a }); }
    void decke(const R4& a) { knopf_.push_back({ a, {}, false, folge_++, a }); } // faengt Klicks ab, macht nichts
    void rund(const R4& a, float rd, UINT f, float al = 1) { rd = eck(a, rd); rt_->FillRoundedRectangle({ r(a), rd, rd }, p(f, al)); }
    void ring(const R4& a, float rd, UINT f, float al = 1, float d = 1) { rd = eck(a, rd); rt_->DrawRoundedRectangle({ { a.x + d / 2, a.y + d / 2, a.x + a.w - d / 2, a.y + a.h - d / 2 }, rd, rd }, p(f, al), d); }
    void schatten(const R4& a, float rd, float al = 1) { for (int i = 1; i <= 6; i++) { const float d = i * 1.6f; rund({ a.x - d, a.y - d + 3, a.w + 2 * d, a.h + 2 * d }, rd + d, 0x000000, (F::hell ? .012f : .028f) * al); } }
    void tafel(const R4& a, float rd = S::tafel) { rund(a, rd, F::flaeche); ring(a, rd, F::linie); }
    // Milchglas: das unscharfe Kartenbild scheint durch. Ohne Kartenbild fast deckend.
    ComPtr<ID2D1Bitmap> glas_; ID2D1RenderTarget* glasRt_ = nullptr; R4 glasFeld_{ 0, 0, 0, 0 }; bool glasDa_ = false;
    void glasGrund(const R4& a, float rd, UINT f, float deckt, float al = 1) {
        rd = eck(a, rd);
        if (glasDa_ && glas_ && glasRt_ == rt_) { ComPtr<ID2D1BitmapBrush> b; rt_->CreateBitmapBrush(glas_.Get(), D2D1::BitmapBrushProperties(D2D1_EXTEND_MODE_MIRROR, D2D1_EXTEND_MODE_CLAMP, D2D1_BITMAP_INTERPOLATION_MODE_LINEAR), D2D1::BrushProperties(al), &b);
            if (b) { const auto g = glas_->GetSize(); b->SetTransform(D2D1::Matrix3x2F(glasFeld_.w / g.width, 0, 0, glasFeld_.h / g.height, glasFeld_.x, glasFeld_.y)); rt_->FillRoundedRectangle({ r(a), rd, rd }, b.Get()); rund(a, rd, f, deckt * al); return; } }
        rund(a, rd, f, .95f * al);
    }
    void glas(const R4& a, float rd = S::tafel, float al = 1) { schatten(a, rd, al); glasGrund(a, rd, F::flaeche, .74f, al); ring(a, rd, F::ueber, .10f * al); }
    void baueGlas(const uint32_t* px, int w, int h, const R4& feld) { // verkleinert und zweimal weichgezeichnet, kostet weniger als eine Millisekunde
        const int b = std::max(2, w / 14), hh = std::max(2, h / 14); const auto o = glasBild(px, w, h, b, hh);
        const auto g = glas_ && glasRt_ == rt_ ? glas_->GetPixelSize() : D2D1::SizeU(0, 0); if ((int)g.width == b && (int)g.height == hh) glas_->CopyFromMemory(nullptr, o.data(), b * 4); else { glas_.Reset(); glasRt_ = rt_; rt_->CreateBitmap(D2D1::SizeU(b, hh), o.data(), b * 4, D2D1::BitmapProperties({ DXGI_FORMAT_B8G8R8A8_UNORM, D2D1_ALPHA_MODE_IGNORE }), &glas_); } glasFeld_ = feld;
    }
    // Alles, was g malt, wird von den runden Ecken abgeschnitten. Keine Schrift darin malen.
    template <class G> void imRund(const R4& a, float rd, G g) { ComPtr<ID2D1RoundedRectangleGeometry> m; d2_->CreateRoundedRectangleGeometry({ r(a), rd, rd }, &m); if (!m) return; rt_->PushLayer(D2D1::LayerParameters(r(a), m.Get()), nullptr); g(); rt_->PopLayer(); }
    // Fortschrittsbalken, teil 0 bis 1
    void balkenLeer(const R4& a, float teil, UINT f) { const float rd = a.h / 2; rund(a, rd, F::hoch); if (teil > 0) rund({ a.x, a.y, std::max(a.h, a.w * std::min(1.f, teil)), a.h }, rd, f); }
    IDWriteTextFormat* symFmt(int g) {
        auto& f = schrift_[100000 + g]; if (!f) { dw_->CreateTextFormat(hatSchrift(L"Segoe Fluent Icons") ? L"Segoe Fluent Icons" : L"Segoe MDL2 Assets", nullptr, DWRITE_FONT_WEIGHT_NORMAL, DWRITE_FONT_STYLE_NORMAL, DWRITE_FONT_STRETCH_NORMAL, (float)g, L"de-DE", &f); f->SetParagraphAlignment(DWRITE_PARAGRAPH_ALIGNMENT_CENTER); f->SetTextAlignment(DWRITE_TEXT_ALIGNMENT_CENTER); f->SetWordWrapping(DWRITE_WORD_WRAPPING_NO_WRAP); }
        return f.Get();
    }
    void symbol(UINT c, const R4& a, int g, UINT f, float al = 1) { const wchar_t s[2]{ (wchar_t)c, 0 }; rt_->DrawText(s, 1, symFmt(g), r(a), p(f, al)); }
    // Umbrochener Text, Rueckgabe: Hoehe. hoehe() misst nur.
    float hoehe(const std::wstring& s, int g, float b, bool fett = false) { const std::wstring& t = T(s); ComPtr<IDWriteTextLayout> l; dw_->CreateTextLayout(t.c_str(), (UINT32)t.size(), fmt(g, fett, false), std::max(1.f, b), 4000, &l); if (!l) return 0; l->SetWordWrapping(DWRITE_WORD_WRAPPING_WRAP); l->SetParagraphAlignment(DWRITE_PARAGRAPH_ALIGNMENT_NEAR); DWRITE_TEXT_METRICS m; l->GetMetrics(&m); return m.height; }
    float umbruch(const std::wstring& s, float x, float y, float b, int g, UINT f, bool fett = false) { return text(s, { x, y, b, 4000 }, g, f, L_, fett, false, true); }
    static std::wstring gross1(std::wstring s) { s = T(s); CharUpperBuffW(s.data(), (DWORD)s.size()); return s; }
    // Ueberschrift ueber einer Tafel. Rueckgabe: y darunter.
    float gruppe(float x, float y, float b, const std::wstring& s) { text(s, { x + 2, y, b, 20 }, 14, F::text, L_, true); return y + 28; }

    // ---- Bewegung: ein Wert gleitet in S::dauer zu seinem Ziel. key je Stelle gleich.
    struct Gleit { float von, nach; double t; }; std::unordered_map<size_t, Gleit> gleit_; double bewegtBis_ = 0;
    bool ruhig() const { return still || opt.ruhe || !winBewegt_; }
    static float weich(double t) { const double u = 1 - std::clamp(t, 0., 1.); return float(1 - u * u * u); }
    size_t key1(const std::wstring& s, int n = 0) const { return std::hash<std::wstring>()(s) * 31 + (size_t)ansicht * 1009 + (size_t)n * 7919 + (ansicht == Ansicht::Werkzeug ? werkzeug * 65537 : 0); }
    float gleit(size_t key, float ziel) {
        const double t = uhr(); auto [i, neu] = gleit_.try_emplace(key, Gleit{ ziel, ziel, -10 }); auto& g = i->second; auto wert = [&] { return g.von + (g.nach - g.von) * weich((t - g.t) / S::dauer); };
        if (ruhig()) { g = { ziel, ziel, -10 }; return ziel; } if (g.nach != ziel) g = { wert(), ziel, t }; if (t - g.t < S::dauer) bewegtBis_ = std::max(bewegtBis_, g.t + S::dauer + .03); return wert();
    }
    // Neuer Inhalt blendet ein. platz: 0 ganze Seite, 1 rechter Teil. Danach aufrufen, wenn der Inhalt gemalt ist.
    struct Blende { size_t key = 0; double t = -10; } blende_[2];
    void blende(int platz, size_t key, const R4& a) { auto& b = blende_[platz]; const double t = uhr(); if (b.key != key) { b.t = b.key ? t : -10; b.key = key; } if (ruhig() || t - b.t >= S::dauer) return; bewegtBis_ = std::max(bewegtBis_, b.t + S::dauer + .03); voll(a, F::grund, 1 - weich((t - b.t) / S::dauer)); }

    // ---- Tafel mit Zeilen. auf() malt den Grund mit der Hoehe vom letzten Bild, zu() merkt sich die neue. id je Tafel einmalig: Seite * 100 + Nummer.
    std::map<int, float> tafelH_; float tafelY_ = 0; bool erste_ = true;
    float auf(int id, float x, float y, float b, const std::wstring& ueber = L"") { if (!ueber.empty()) y = gruppe(x, y, b, ueber); tafelY_ = y; auto i = tafelH_.find(id); tafel({ x, y, b, i == tafelH_.end() ? 60 : i->second }); erste_ = true; return y + 4; }
    float zu(int id, float y) { const float h = y + 4 - tafelY_; auto& a = tafelH_[id]; if (std::abs(a - h) > .5f) { a = h; neuMalen(); } return tafelY_ + h + S::abstand; }
    void trenner(float x, float y, float b) { if (!erste_) voll({ x + E1, y, b - 2 * E1, 1 }, F::linie); erste_ = false; }
    // Alle Zeilen nehmen x und b der Tafel (aussen), ruecken selbst ein und geben das naechste y zurueck.
    // zeile(): links der Name, darunter klein eine Erklaerung. rechts = Platz, der frei bleibt. Rueckgabe: Hoehe der Zeile.
    float zeile(float x, float y, float b, const std::wstring& t, const std::wstring& info = L"", float rechts = 0, UINT infoF = 0xFF000000) {
        trenner(x, y, b); const float w = b - 2 * E1 - rechts, ih = info.empty() ? 0 : hoehe(info, 12, w), h = ih ? ih + 36 : S::reihe, y0 = y + (h - 20 - ih) / 2;
        text(t, { x + E1, y0, w, 20 }, 14, F::text); if (ih) umbruch(info, x + E1, y0 + 20, w, 12, infoF == 0xFF000000 ? F::matt : infoF); return h;
    }
    void wippe(float x, float y, bool an, size_t key = 0) { // rechter Rand, oberer Rand. 40 x 24
        const float t = key ? gleit(key, an ? 1.f : 0.f) : an ? 1.f : 0.f; const R4 q{ x - 40, y, 40, 24 }; rund(q, 12, F::ueber, F::hell ? .16f : .24f); if (t > 0) rund(q, 12, F::gelb, t); const float mx1 = x - 28 + 16 * t;
        rt_->FillEllipse({ { mx1, y + 13 }, 10.4f, 10.4f }, p(0x000000, .14f)); rt_->FillEllipse({ { mx1, y + 12 }, 10, 10 }, p(0xFFFFFF));
    }
    float schalterZ(float x, float y, float b, const std::wstring& t, const std::wstring& info, bool an, std::function<void(bool)> g) { const float h = zeile(x, y, b, t, info, 56); wippe(x + b - E1, y + h / 2 - 12, an, key1(t)); knopf({ x + 4, y, b - 8, h }, [g, an] { g(!an); }); return y + h; }
    // Knopf. grund = F::gelb macht ihn zum Hauptknopf, F::hoch ist normal.
    void taster(const R4& a, const std::wstring& s, UINT grund, UINT schrift, std::function<void()> f, int g = 14) { const bool d = drauf(a), haupt = grund == F::gelb; if (haupt) rund(a, S::knopf, grund); else rund(a, S::knopf, F::ueber, F::hell ? .055f : .11f); if (d) rund(a, S::knopf, F::ueber, haupt ? .12f : .05f); text(s, { a.x + 6, a.y, a.w - 12, a.h }, g, schrift, M_, haupt); knopf(a, std::move(f)); }
    // Segmente: eins ist gewaehlt, das Feld dahinter gleitet mit. an < 0: einzelne Knoepfe nebeneinander.
    float reihe(float x, float y, float b, const std::vector<std::wstring>& n, int an, std::function<void(int)> f, size_t key = 0) {
        const int k = (int)n.size(); if (an < 0) { const float w = (b - 8.f * (k - 1)) / k; for (int i = 0; i < k; i++) taster({ x + i * (w + 8), y, w, S::hoch }, n[i], F::hoch, F::text, [f, i] { f(i); }); return y + S::hoch; }
        rund({ x, y, b, S::hoch }, S::knopf, F::ueber, F::hell ? .06f : .12f); const float w = (b - 4) / k; std::wstring alle1 = std::to_wstring((int)x); for (auto& s : n) alle1 += s; const float gx = x + 2 + w * gleit(key ? key : key1(alle1, 3), (float)std::min(an, k - 1));
        if (an < k) { rund({ gx, y + 3, w, S::hoch - 4 }, S::klein, 0x000000, .10f); rund({ gx, y + 2, w, S::hoch - 4 }, S::klein, F::wahl); }
        for (int i = 0; i < k; i++) { const R4 q{ x + 2 + i * w, y, w, S::hoch }; if (i != an && drauf(q)) rund({ q.x, y + 2, w, S::hoch - 4 }, S::klein, F::ueber, .05f); const float lr = w < 46 ? 1.f : 4.f; text(n[i], { q.x + lr, y, w - 2 * lr, S::hoch }, 14, F::text, M_, i == an); knopf(q, [f, i] { f(i); }); } return y + S::hoch;
    }
    float reiheB(const std::vector<std::wstring>& n) { float k = 0; for (auto& s : n) k = std::max(k, breite(s, 14, true) + 28); return k * n.size() + 4; } // so breit will sie sein
    // Auswahl: passt sie nicht neben den Namen, steht sie darunter.
    float wahlZ(float x, float y, float b, const std::wstring& t, const std::wstring& info, const std::vector<std::wstring>& n, int an, std::function<void(int)> g) {
        const float w = reiheB(n); if (w < b - 2 * E1 - std::max(120.f, breite(t, 14) + 16)) { const float h = std::max(S::reihe, zeile(x, y, b, t, info, w + 16)); reihe(x + b - E1 - w, y + h / 2 - S::hoch / 2, w, n, an, g, key1(t, 2)); return y + h; }
        const float h = zeile(x, y, b, t, info); return reihe(x + E1, y + h, b - 2 * E1, n, an, g, key1(t, 2)) + 12;
    }
    float knopfZ(float x, float y, float b, const std::wstring& t, const std::wstring& info, const std::wstring& auf1, std::function<void()> g, bool haupt = false) { const float w = breite(auf1, 14, true) + 28, h = zeile(x, y, b, t, info, w + 16); taster({ x + b - E1 - w, y + h / 2 - S::hoch / 2, w, S::hoch }, auf1, haupt ? F::gelb : F::hoch, haupt ? F::dunkel : F::text, std::move(g)); return y + h; }
    // Schieberegler. nr je Regler einmalig. w 0 bis 1, w < 0 = kein Knopf. bunt = Farbkreis.
    float schieberZ(float x, float y, float b, int nr, const std::wstring& t, const std::wstring& wert, float w, std::function<void(float)> g, bool bunt = false) {
        trenner(x, y, b); const float x0 = x + E1, b0 = b - 2 * E1, m = y + 44, kx2 = x0 + 10 + (b0 - 20) * w; text(t, { x0, y + 10, b0, 20 }, 14, F::text); text(wert, { x0, y + 10, b0, 20 }, 14, F::matt, R_);
        if (bunt) imRund({ x0, m - 3, b0, 6 }, 3, [&] { for (int i = 0; i < 48; i++) voll({ x0 + i * b0 / 48, m - 3, b0 / 48 + 1, 6 }, ausTon(i * 359 / 47)); }); else { rund({ x0, m - 2, b0, 4 }, 2, F::ueber, F::hell ? .12f : .20f); if (w > 0) rund({ x0, m - 2, kx2 - x0, 4 }, 2, F::gelb); }
        if (w >= 0) { rt_->FillEllipse({ { kx2, m + 1 }, 10.5f, 10.5f }, p(0x000000, .20f)); rt_->FillEllipse({ { kx2, m }, 10, 10 }, p(0xFFFFFF)); } const R4 q{ x0 - 4, m - 14, b0 + 8, 28 }; regler_.push_back({ nr, q, x0 + 10, b0 - 20, std::move(g), {}, folge_++, q, w }); return y + 64;
    }
    // Text in einer Tafel, eingerueckt wie die Zeilen.
    float textZ(float x, float y, float b, const std::wstring& s, UINT f = 0xFF000000, int g = 14) { return y + 8 + umbruch(s, x + E1, y + 8, b - 2 * E1, g, f == 0xFF000000 ? F::matt : f) + 8; }
    void feld(const R4& a, int nr, const wchar_t* leer) { // Eingabefeld, nr = Platz in eingabe[]
        const bool an = fokus == nr; if (an) ring({ a.x - 3, a.y - 3, a.w + 6, a.h + 6 }, S::knopf + 3, F::gelb, .35f, 3); rund(a, S::knopf, F::hell ? 0xFFFFFF : F::grund); ring(a, S::knopf, an ? F::gelb : F::ueber, an ? 1.f : .16f); auto& e = eingabe[nr]; roh_ = !(e.empty() && !an);
        text(e.empty() && !an ? leer : e + (an ? L"|" : L""), { a.x + 10, a.y, a.w - 20, a.h }, 14, e.empty() && !an ? F::matt : F::text); roh_ = false; knopf(a, [this, nr] { fokus = nr; }); knopf_.back().feld = nr;
    }

    // ---- Menue zum Aufklappen: ein Knopf mit dem gewaehlten Wert, darunter die Liste. Liegt ueber allem.
    struct Punkt1 { std::wstring n, dazu; }; struct Menue { std::wstring id; R4 an{ 0, 0, 0, 0 }; std::vector<Punkt1> v; int wahl = 0; std::function<void(int)> f; float rolle = 0; double t = 0; std::wstring such; bool lang() const { return v.size() > 12; } bool passt(int i) const { const auto s = norm(trim(such)); return s.empty() || norm(v[i].n).find(s) != s.npos; } } menue_; // lange Listen: tippen sucht
    bool menueAuf() const { return !menue_.id.empty() && !inMenue_; } bool inMenue_ = false, menueNeu_ = false;
    float wahlknopf(float x, float y, const std::wstring& id, const std::wstring& t, std::vector<Punkt1> v, int wahl, std::function<void(int)> f, float max = 300) {
        const std::wstring w = wahl >= 0 && wahl < (int)v.size() ? v[wahl].n : L"–"; const float tb = breite(t, 14), b = std::min(max, tb + breite(w, 14, true) + 54); const R4 q{ x, y, b, S::hoch }; const bool offen = menue_.id == id; rund(q, S::knopf, F::ueber, F::hell ? .055f : .11f); if (drauf(q) || offen) rund(q, S::knopf, F::ueber, .05f);
        text(t, { x + 12, y, tb + 4, S::hoch }, 14, F::matt); text(w, { x + 18 + tb, y, b - tb - 46, S::hoch }, 14, F::text, L_, true); symbol(0xE70D, { x + b - 26, y, 16, S::hoch }, 10, F::matt); if (offen) { menue_.an = q; menue_.v = v; menue_.wahl = wahl; menue_.f = f; menueNeu_ = true; }
        knopf(q, [this, id, q, v = std::move(v), wahl, f = std::move(f)] { if (menue_.id == id) menue_ = {}; else menue_ = { id, q, v, wahl, f, 0, uhr() }; tab_.reset(); }); return b;
    }
    void maleMenue() {
        if (menue_.id.empty()) return; if (!menueNeu_) { menue_ = {}; return; } auto& m = menue_; inMenue_ = true; float b = m.an.w; for (auto& q : m.v) b = std::max(b, breite(q.n, 14, true) + (q.dazu.empty() ? 0 : breite(q.dazu, 12) + 24) + 62); b = std::min(b, 460.f); const float zh = 32, kopf1 = m.lang() ? 40.f : 0.f, ganz = m.v.size() * zh + 12 + kopf1, unten = H - m.an.y - m.an.h - 20, darueber = m.an.y - 16; const bool hoch1 = unten < std::min(ganz, 300.f) && darueber > unten; const float h = std::min(ganz, hoch1 ? darueber : unten); // unten kein Platz: nach oben
        const R4 q{ std::min(m.an.x, B - b - 12), hoch1 ? m.an.y - 4 - h : m.an.y + m.an.h + 4, b, h }; knopf({ 0, 0, B, H }, [this] { menue_ = {}; }); const size_t erste = knopf_.size(); schatten(q, S::tafel, 1.6f); rund(q, S::tafel, F::hell ? 0xFFFFFF : 0x323235); ring(q, S::tafel, F::ueber, .12f); decke(q); if (kopf1 > 0) { symbol(0xE721, { q.x + 12, q.y + 4, 18, 34 }, 12, F::matt); roh_ = !m.such.empty(); text(m.such.empty() ? std::wstring(L"Tippen zum Suchen") : m.such + L"|", { q.x + 36, q.y + 4, b - 48, 34 }, 14, m.such.empty() ? F::matt : F::text); roh_ = false; voll({ q.x + 12, q.y + 39, b - 24, 1 }, F::linie); }
        const R4 si{ q.x + 1, q.y + 6 + kopf1, q.w - 2, q.h - 12 - kopf1 }; auto ro = rollAuf(si, m.rolle); float y = si.y - m.rolle; auto fn = m.f;
        bool treffer = false; for (int i = 0; i < (int)m.v.size(); i++) { if (!m.passt(i)) continue; treffer = true; const R4 z1{ q.x + 6, y, b - 12, zh }; y += zh; const bool d = z1.in(mx, my) && si.in(mx, my); if (d) rund(z1, S::klein, F::gelb); const UINT f = d ? F::dunkel : F::text; if (i == m.wahl) symbol(0xE73E, { z1.x + 6, z1.y, 18, zh }, 12, f); text(m.v[i].n, { z1.x + 30, z1.y, b - 48, zh }, 14, f); if (!m.v[i].dazu.empty()) text(m.v[i].dazu, { z1.x + 30, z1.y, b - 54, zh }, 12, d ? F::dunkel : F::matt, R_); knopf(z1, [this, fn, i] { menue_ = {}; if (fn) fn(i); }); }
        if (!treffer) text(L"Nichts gefunden", { q.x + 36, y, b - 48, zh }, 14, F::matt); rollZu(ro, y); if (!ruhig()) { const double t = uhr() - m.t; if (t < .12) { bewegtBis_ = std::max(bewegtBis_, m.t + .15); rund(q, S::tafel, F::grund, float(1 - t / .12) * .9f); } } menueAb_ = erste; inMenue_ = false;
    }
    size_t menueAb_ = 0; // ab hier gehoeren die Knoepfe zum offenen Menue

    // ---- Seite: grosser Titel, Knoepfe oben rechts, rollbarer Bereich. Rand links und rechts S::rand, Inhalt ab S::kopf.
    void seitenkopf(const R4& a, const std::wstring& t, const std::wstring& info = L"", float rechts = 0) {
        const float b = a.w - 2 * randS - rechts;
        text(t, { a.x + randS, info.empty() ? 28.f : 20.f, b, 38 }, 28, F::text, L_, true); if (!info.empty()) text(info, { a.x + randS, 58, b, 20 }, 14, F::matt); }
    // Knopf oben rechts, xr = rechter Rand. Rueckgabe: xr fuer den naechsten links daneben. schwebt = ueber der Karte
    float chip(float xr, float y, UINT sy, const std::wstring& t, std::function<void()> f, UINT farbe = 0xFF000000, bool haupt = false, bool schwebt = false) {
        const float w = breite(t, 14, true) + (sy ? 48 : 28), h = schwebt ? 36.f : S::hoch; const R4 q{ xr - w, y, w, h }; if (schwebt) glas(q, h / 2); else if (haupt) rund(q, S::knopf, F::gelb); else rund(q, S::knopf, F::ueber, F::hell ? .055f : .11f); if (drauf(q)) rund(q, schwebt ? h / 2 : S::knopf, F::ueber, haupt ? .12f : .05f);
        const UINT s = haupt ? F::dunkel : F::text; if (sy) symbol(sy, { q.x + 12, y, 16, h }, 14, farbe == 0xFF000000 ? s : farbe); text(t, { q.x + (sy ? 34 : 14), y, w, h }, 14, s, L_, haupt || schwebt); knopf(q, std::move(f)); return q.x - 8;
    }
    struct Roll { R4 s; size_t k, g; float* r; };
    std::vector<std::pair<R4, float*>> rollFeld_; // wo das Mausrad was bewegt
    Roll rollAuf(const R4& s, float& w) { rt_->PushAxisAlignedClip(r(s), D2D1_ANTIALIAS_MODE_ALIASED); rollFeld_.push_back({ s, &w }); return { s, knopf_.size(), regler_.size(), &w }; } // Inhalt danach ab s.y - w malen
    void rollZu(const Roll& q, float y) { // y = wo der Inhalt aufhoert
        rt_->PopAxisAlignedClip(); auto& s = q.s; auto kappe = [&](auto& e) { if (!e.rolle) { e.rolle = q.r; e.sicht = s; } auto& k = e.r; float o = std::max(k.y, s.y), u = std::min(k.y + k.h, s.y + s.h); k.y = o; k.h = std::max(0.f, u - o); }; for (size_t i = q.k; i < knopf_.size(); i++) kappe(knopf_[i]); for (size_t i = q.g; i < regler_.size(); i++) kappe(regler_[i]);
        const float ganz = y + *q.r - s.y, max = std::max(0.f, ganz - s.h); if (*q.r > max) { *q.r = max; neuMalen(); } if (max > 0) { const float h = std::max(24.f, s.h * s.h / ganz); rund({ s.x + s.w - 7, s.y + (s.h - h) * *q.r / max, 5, h }, 2.5f, F::ueber, .22f); }
    }
    // Leere Seite oder Tafel: Symbol, Titel, Erklaerung in der Mitte.
    void leer(const R4& a, UINT sy, const std::wstring& t, const std::wstring& info) { const float b = std::min(400.f, a.w - 40), h = 48 + 12 + 26 + hoehe(info, 14, b); float y = a.y + std::max(10.f, (a.h - h) / 2); symbol(sy, { a.x + a.w / 2 - 28, y, 56, 48 }, 36, F::matt); y += 60; text(t, { a.x, y, a.w, 24 }, 17, F::text, M_, true); ComPtr<IDWriteTextLayout> l; dw_->CreateTextLayout(T(info).c_str(), (UINT32)T(info).size(), fmt(14, false, false), b, 400, &l); if (l) { l->SetWordWrapping(DWRITE_WORD_WRAPPING_WRAP); l->SetTextAlignment(DWRITE_TEXT_ALIGNMENT_CENTER); l->SetParagraphAlignment(DWRITE_PARAGRAPH_ALIGNMENT_NEAR); rt_->DrawTextLayout({ a.x + (a.w - b) / 2, y + 28 }, l.Get(), p(F::matt)); } }
    // Liste links: gewaehlter Eintrag grau hinterlegt. Rueckgabe: ob die Maus darueber liegt.
    void listenGrund(const R4& q, bool an) { if (an) rund(q, S::knopf, F::ueber, F::hell ? .07f : .12f); else if (drauf(q)) rund(q, S::knopf, F::ueber, F::hell ? .035f : .06f); }

    // ---- Bedienung mit der Tastatur: Tab und Umschalt+Tab wandern, Leertaste oder Enter druecken, Pfeile bewegen Regler und Listen.
    struct Tab { R4 q; bool regler; int nr; }; std::optional<Tab> tab_; // gemerkt wird die Stelle, damit der Rahmen auch nach einer Aenderung richtig sitzt
    struct Halt { R4 q, ganz; float* rolle; R4 sicht; bool regler; size_t i; int folge; bool leiste = false; };
    std::vector<Halt> halte1() { // alles Bedienbare in der Reihenfolge, in der man es liest: Seitenleiste, dann der Inhalt
        std::vector<Halt> v; const bool me = !menue_.id.empty(); for (size_t i = me ? menueAb_ : 0; i < knopf_.size(); i++) { auto& k = knopf_[i]; if (k.f && !k.punkt && k.ganz.w > 0) v.push_back({ k.r, k.ganz, k.rolle, k.sicht, false, i, k.folge, k.leiste }); } if (!me) for (size_t i = 0; i < regler_.size(); i++) v.push_back({ regler_[i].r, regler_[i].ganz, regler_[i].rolle, regler_[i].sicht, true, i, regler_[i].folge });
        std::stable_sort(v.begin(), v.end(), [&](auto& a, auto& b) { return a.leiste != b.leiste ? a.leiste : a.folge < b.folge; }); return v;
    }
    int beiTab(const std::vector<Halt>& v) const { if (!tab_) return -1; int best = -1; float bd = 40; for (int i = 0; i < (int)v.size(); i++) { auto& a = v[i].ganz; auto& b = tab_->q; const float d = std::abs(a.x - b.x) + std::abs(a.y - b.y) + std::abs(a.w - b.w) * .3f + (v[i].regler != tab_->regler ? 30 : 0); if (d < bd) { bd = d; best = i; } } return best; }
    void tabZu(const Halt& h) { R4 q = h.ganz; if (h.rolle) { const float luft = 60, vor = *h.rolle; if (q.y < h.sicht.y + luft) *h.rolle = std::max(0.f, *h.rolle - (h.sicht.y + luft - q.y)); else if (q.y + q.h > h.sicht.y + h.sicht.h - luft) *h.rolle += q.y + q.h - (h.sicht.y + h.sicht.h - luft); q.y += vor - *h.rolle; } tab_ = Tab{ q, h.regler, h.regler ? regler_[h.i].nr : -1 }; }
    void maleTab() { if (!tab_) return; auto v = halte1(); const int i = beiTab(v); if (i < 0) return; tab_->q = v[i].ganz; auto& s = v[i]; if (s.q.h <= 2) return; const R4 q{ s.q.x - 2, s.q.y - 2, s.q.w + 4, s.q.h + 4 }; ring(q, S::knopf + 2, F::akz, 1, 2.5f); }

    ID2D1Bitmap* foto(Zeit id) {
        std::error_code e; const auto neu = std::filesystem::last_write_time(buch.bild(id), e); // das Bild wird ersetzt, wenn ein besseres kommt
        if (id != fotoId_ || rt_ != fotoRt_ || !foto_ || neu != fotoZeit_) { foto_.Reset(); fotoId_ = id; fotoRt_ = rt_; fotoZeit_ = neu; if (std::filesystem::exists(buch.bild(id), e)) if (auto b = fotohell::heller(ladeBild(buch.bild(id)))) rt_->CreateBitmap(D2D1::SizeU(b->w, b->h), b->px.data(), b->w * 4, D2D1::BitmapProperties({ DXGI_FORMAT_B8G8R8A8_UNORM, D2D1_ALPHA_MODE_IGNORE }), &foto_); }
        return foto_.Get();
    }
    // ---- Clip zu einer Suche ----
    std::optional<clip::Film> film_; Zeit filmId_ = -1; int filmNr_ = 0, filmBildNr_ = -1; ComPtr<ID2D1Bitmap> filmBild_; ID2D1RenderTarget* filmRt_ = nullptr; double filmAb_ = 0; Zeit filmVon_ = 0; std::optional<fotohell::Kurve> filmHell_; // eine Kurve fuer den ganzen Clip, sonst flackert er
    clip::Film* film(Zeit id) { if (id != filmId_ || filmNeu) { filmNeu = false; filmId_ = id; filmHell_.reset(); filmBild_.Reset(); filmBildNr_ = -1; filmAb_ = 0; film_ = clip::lade(clip::datei(buch.ordner, id)); filmNr_ = film_ ? film_->best : 0; } return film_ ? &*film_ : nullptr; }
    ID2D1Bitmap* filmBild(clip::Film& f) { if (filmBildNr_ != filmNr_ || filmRt_ != rt_ || !filmBild_) { filmBild_.Reset(); filmBildNr_ = filmNr_; filmRt_ = rt_; auto w = wic(); if (auto b = entpackeJpeg(w.Get(), *f.f[filmNr_].j)) { if (!filmHell_) filmHell_ = fotohell::kurve(*b); fotohell::nimm(*b, *filmHell_); rt_->CreateBitmap(D2D1::SizeU(b->w, b->h), b->px.data(), b->w * 4, D2D1::BitmapProperties({ DXGI_FORMAT_B8G8R8A8_UNORM, D2D1_ALPHA_MODE_IGNORE }), &filmBild_); } } return filmBild_.Get(); }
    // Bild, darunter Abspielen und ein Regler zum Durchziehen. Gibt das naechste y zurueck.
    float clipFeld(float x, float y, float b, Zeit id, clip::Film& f) {
        const int n = (int)f.f.size(); if (filmAb_ > 0) { const Zeit t = filmVon_ + Zeit((uhr() - filmAb_) * 1000); while (filmNr_ + 1 < n && f.f[filmNr_ + 1].t <= t) filmNr_++; if (filmNr_ + 1 >= n) filmAb_ = 0; bewegtBis_ = std::max(bewegtBis_, uhr() + .1); neuMalen(); }
        filmNr_ = std::clamp(filmNr_, 0, n - 1); const R4 q{ x, y, b, b * 9 / 16 }; if (auto* m = filmBild(f)) { bildRund(m, q, 8); ring(q, 8, F::linie); } y += q.h + 8; const bool an = filmAb_ > 0;
        const float w = (float)filmNr_ / std::max(1, n - 1), x0 = x + 44, b0 = b - 44 - 58, m = y + 16; const R4 k{ x, y, 34, 32 }; taster(k, L"", F::hoch, F::text, [this, n, an, v = f.f] { if (an) { filmAb_ = 0; return; } if (filmNr_ + 1 >= n) filmNr_ = 0; filmAb_ = uhr(); filmVon_ = v[filmNr_].t; }); symbol(an ? 0xE769 : 0xE768, k, 14, F::text);
        rund({ x0, m - 2, b0, 4 }, 2, F::ueber, F::hell ? .12f : .20f); rund({ x0, m - 2, 10 + (b0 - 20) * w, 4 }, 2, F::gelb); const float kx = x0 + 10 + (b0 - 20) * w; rt_->FillEllipse({ { kx, m + 1 }, 8.5f, 8.5f }, p(0x000000, .20f)); rt_->FillEllipse({ { kx, m }, 8, 8 }, p(0xFFFFFF));
        const R4 g{ x0 - 4, y + 2, b0 + 8, 28 }; regler_.push_back({ 640, g, x0 + 10, b0 - 20, [this, n](float v) { filmAb_ = 0; filmNr_ = (int)std::lround(v * (n - 1)); neuMalen(); }, {}, folge_++, g, w });
        wchar_t t[24]; swprintf_s(t, L"%+.1f s", (f.f[filmNr_].t - f.fertig) / 1000.); for (auto& c : t) if (c == L'.') c = L','; text(t, { x + b - 56, y, 56, 32 }, 12, F::matt, R_); return y + 42;
    }
    void bildRund(ID2D1Bitmap* f, const R4& a, float rd) { ComPtr<ID2D1BitmapBrush> b; rt_->CreateBitmapBrush(f, &b); if (!b) return; auto g = f->GetSize(); b->SetTransform(D2D1::Matrix3x2F(a.w / g.width, 0, 0, a.h / g.height, a.x, a.y)); b->SetInterpolationMode(D2D1_BITMAP_INTERPOLATION_MODE_LINEAR); rt_->FillRoundedRectangle({ r(a), rd, rd }, b.Get()); }

    // Was eine Suche ergeben hat: Name, Farbe, Symbol. Ueberall gleich.
    struct Erg1 { std::wstring n; UINT f, sy; };
    static Erg1 ergebnis(const Suche& s) { return s.erg == Erg::Fund ? Erg1{ s.item.empty() ? L"Fund ohne Namen" : s.item, F::akz, 0xE735 } : s.erg == Erg::Muell ? Erg1{ L"Nur Müll", F::muell, 0xE74D } : s.erg == Erg::Nichts ? Erg1{ L"Nichts", F::nichts, 0xE711 } : Erg1{ L"Ergebnis fehlt", F::rot, 0xE897 }; }
    static std::wstring woTxt(const Suche& s) { return s.ort + (s.zone.empty() || s.zone == L"?" ? L"" : L", " + s.zone); }
