    // Wo Menue, Karte und Seite im Fenster stehen. Wird in die Klasse App eingebunden.
    // Jede Seite malt bei 0, 0 in ihrer eigenen Groesse. inhalt() setzt sie an ihren Platz und rueckt danach alles Anklickbare mit.
    struct Eintrag { Bereich b; UINT sy; const wchar_t *n, *ueber; int gruppe; };
    static const std::array<Eintrag, 13>& eintraege() {
        static const std::array<Eintrag, 13> m{ { { B_Karte, 0xE707, L"Karte", nullptr, 0 }, { B_Navi, 0xE8F0, L"Navi", nullptr, 0 }, { B_Chancen, 0xE9D2, L"Chancen", L"Auswertung", 1 }, { B_Verlauf, 0xE81C, L"Verlauf", nullptr, 1 }, { B_Geld, 0xE8C7, L"Geld", nullptr, 1 }, { B_Waffen, ZIELSYM, L"Waffen", nullptr, 1 }, { B_Spick, 0xE82D, L"Spickzettel", L"Beim Spielen", 2 }, { B_Timer, 0xE916, L"Timer", nullptr, 2 }, { B_Wege, 0xE805, L"Wege", nullptr, 2 }, { B_Leist, 0xEC4A, L"FPS und Ping", nullptr, 2 }, { B_Mitlesen, 0xE890, L"Mitlesen", nullptr, 2 }, { B_Teilen, 0xE716, L"Teilen", L"", 3 }, { B_Einst, 0xE713, L"Einstellungen", nullptr, 4 } } }; return m;
    }
    static constexpr const wchar_t* designN[] = { L"Design 1", L"Design 2" };
    R4 kf_{ 0, 0, 0, 0 }, platz_{ 0, 0, 0, 0 }; // wo Karte und Seite im Fenster liegen
    float vx_ = 0, vy_ = 0; // um so viel ist die Karte gerade verschoben
    template <class G> void inhalt(const R4& a, bool maus, G g) {
        const size_t k0 = knopf_.size(), g0 = regler_.size(), f0 = rollFeld_.size(), w0 = worte_.size(); const float b0 = B, h0 = H, x0 = mx, y0 = my; const bool glas0 = glasDa_; const R4 kf0 = kartenFeld; const bool neu0 = menueNeu_; kartenFeld = { 0, 0, 0, 0 }; glasDa_ = menueNeu_ = false;
        D2D1_MATRIX_3X2_F alt; rt_->GetTransform(&alt); rt_->PushAxisAlignedClip(r(a), D2D1_ANTIALIAS_MODE_ALIASED); rt_->SetTransform(D2D1::Matrix3x2F::Translation(a.x, a.y) * *D2D1::Matrix3x2F::ReinterpretBaseType(&alt));
        B = a.w; H = a.h; if (maus && a.in(x0, y0)) { mx = x0 - a.x; my = y0 - a.y; } else mx = my = -9999;
        g(R4{ 0, 0, a.w, a.h });
        rt_->SetTransform(alt); rt_->PopAxisAlignedClip(); B = b0; H = h0; mx = x0; my = y0; auto hin = [&](R4& q) { q.x += a.x; q.y += a.y; };
        for (size_t i = k0; i < knopf_.size(); i++) { hin(knopf_[i].r); hin(knopf_[i].ganz); hin(knopf_[i].sicht); } for (size_t i = g0; i < regler_.size(); i++) { auto& e = regler_[i]; hin(e.r); hin(e.ganz); hin(e.sicht); e.vx += a.x; e.vy += a.y; }
        for (size_t i = f0; i < rollFeld_.size(); i++) hin(rollFeld_[i].first); for (size_t i = w0; i < worte_.size(); i++) hin(worte_[i].r); if (menueNeu_) hin(menue_.an); menueNeu_ |= neu0;
        if (kartenFeld.w > 0) { hin(kartenFeld); kf_ = kartenFeld; vx_ = a.x; vy_ = a.y; } else kartenFeld = kf0; if (glasDa_) hin(glasFeld_); else glasDa_ = glas0;
    }
    void leistenKnopf(const R4& q, std::function<void()> f) { knopf(q, std::move(f)); knopf_.back().leiste = true; }
    void seiteMalen(const R4& a, bool blenden = true) {
        switch (ansicht) { case Ansicht::Karte: karteSeite(a); break; case Ansicht::Werkzeug: werkzeugSeite(a); break; case Ansicht::Teilen: teilenSeite(a); break; case Ansicht::Suchen: suchenSeite(a); break; case Ansicht::Einst: einstSeite(a); break; case Ansicht::Navi: naviSeite(a); break; case Ansicht::Waffen: waffenSeite(a); break; case Ansicht::Spick: spickSeite(a); break; case Ansicht::Geld: geldSeite(a); break; case Ansicht::Vergleich: vergleichSeite(a); break; default: datenSeite(a); }
        if (imKlein_) return; if (blenden) blende(0, ansicht == Ansicht::Karte ? 0 : (size_t)abschnitt() + 1, a); maleRuf(0); maleKorr();
    }
    void rahmen() { // das ganze Fenster im gewaehlten Design
        if (fragtSprache()) return sprachWahl(); if (fragtDesign()) return designWahl(); if (fragtMenue()) return menueWahl();
        const bool karte = ansicht == Ansicht::Karte; auto mal = [&](const R4& a) { platz_ = a; inhalt(a, true, [&](const R4& q) { seiteMalen(q); }); };
        const bool mass = abschnitt() == B_Chancen || abschnitt() == B_Waffen || abschnitt() == B_Geld || (ansicht == Ansicht::Spick && spTeil_); // Seiten mit Tabellen: im breiten Fenster stehen die Knoepfe oben sonst weit neben der Tafel
        if (opt.layout == L_D2) { mal({ S::leiste, 0, mass ? std::min(B - S::leiste, S::seite) : B - S::leiste, H }); d2Leiste(); return; }
        const float b = karte ? B : std::min(B, S::seite); mal(karte || (ansicht == Ansicht::Spick && !spTeil_) ? R4{ 0, d1H, B, H - d1H } : R4{ std::floor((B - b) / 2), d1H, b, H - d1H }); d1Leiste();
    }
    // ---- Stand: Punkt und kurzer Text, der ganze Satz steht in einer Blase, sobald die Maus darueber ist
    struct Stand2 { std::wstring kurz, lang; UINT f; bool geht; };
    Stand2 standKurz() {
        auto [t, f] = zustand(); Stand2 s{ t, t, f, false }; s.geht = leser.pause || (!leser.ruht && !fremd && st.ocr && st.gmodDa && !st.position && !st.sucht && !demo && fehler_.empty()); if (t.empty()) { s.kurz = L"Liest mit"; s.lang = beruf.empty() ? L"Alles läuft." : beruf; s.f = F::gut; } else if (auto i = t.find(L". "); i != t.npos) s.kurz = t.substr(0, i);
        if (const auto n = nlrKurz(); !n.empty()) { s.kurz = n; s.lang = n + L". " + s.lang; s.f = F::rot; } if (st.position) kopiert_ = false; return s;
    }
    void standFeld(const R4& q, bool nurPunkt, int blase) { // blase: 0 darunter, 1 darueber, 2 rechts daneben
        const auto s = standKurz(); if (drauf(q)) rund(q, S::knopf, F::ueber, .08f); const float py = q.y + q.h / 2; rt_->FillEllipse({ { nurPunkt ? q.x + q.w / 2 : q.x + 14, py }, 5, 5 }, p(s.f)); if (!nurPunkt) text(s.kurz, { q.x + 26, q.y, q.w - 32, q.h }, 12, F::text, L_, true);
        if (s.geht) leistenKnopf(q, [this] { if (leser.pause) leser.pause = false; else kopiere(L"cl_showpos 1"); }); if (!drauf(q)) return; const float b = std::min(300.f, breite(s.lang, 12) + 2), h = hoehe(s.lang, 12, b) + 20, w = b + 28;
        R4 k{ blase == 2 ? q.x + q.w + 10 : std::clamp(q.x + q.w / 2 - w / 2, 8.f, B - w - 8), blase == 2 ? std::clamp(py - h / 2, 8.f, H - h - 8) : blase ? q.y - h - 14 : q.y + q.h + 10, w, h }; schatten(k, 10); rund(k, 10, F::hell ? 0xFFFFFF : 0x323235); ring(k, 10, F::ueber, .12f); umbruch(s.lang, k.x + 14, k.y + 10, b, 12, F::text);
    }
    void standRechts(float xr, float y, float max) { const float w = std::min(max, breite(standKurz().kurz, 12, true) + 40); standFeld({ xr - w, y, w, 34 }, false, 0); }
    void ecken(const R4& a, float rd) { // runde Ecken ueber einem eckigen Bild
        ComPtr<ID2D1RectangleGeometry> g1; ComPtr<ID2D1RoundedRectangleGeometry> g2; d2_->CreateRectangleGeometry(r({ a.x - 1, a.y - 1, a.w + 2, a.h + 2 }), &g1); d2_->CreateRoundedRectangleGeometry({ r(a), rd, rd }, &g2); ID2D1Geometry* v[] = { g1.Get(), g2.Get() }; ComPtr<ID2D1GeometryGroup> g; if (g1 && g2) d2_->CreateGeometryGroup(D2D1_FILL_MODE_ALTERNATE, v, 2, &g); if (g) rt_->FillGeometry(g.Get(), p(F::grund));
    }
