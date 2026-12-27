    // Overlay ueber GMod und Meldungen, ruhig und dunkel wie eine Mitteilung von macOS. Immer dunkel, auch im hellen Aussehen. Wird in die Klasse App eingebunden.
    static constexpr UINT oGrund = 0x1C1C1E, oText = 0xF5F5F7, oMatt = 0xC7C7CC, oRot = 0xFF5A50;
    static UINT aufDunkel(UINT f) { while (leuchte(f) < .22) { auto k = [&](int s) { const UINT v = f >> s & 255; return (v + (255 - v) / 12 + 1) << s; }; f = k(16) | k(8) | k(0); } return f; }
    // Dunkle Tafel, Symbol links, Fortschritt unten. al = Deckkraft, teil 0 bis 1 oder kleiner 0 = kein Balken. Masse wie immer, damit eingestellte Plaetze bleiben.
    void popup(const R4& q, UINT sy, float al, float teil) {
        rund(q, 16, oGrund, al); if (teil >= 0) imRund(q, 16, [&] { voll({ q.x, q.y + q.h - 3, q.w, 3 }, 0xFFFFFF, .14f * al); if (teil > 0) voll({ q.x, q.y + q.h - 3, q.w * std::min(1.f, teil), 3 }, F::gelb, al); });
        ring(q, 16, 0xFFFFFF, .12f * al); const R4 k{ q.x + 14, q.y + 14, 56, 56 }; rund(k, 14, 0xFFFFFF, .09f * al); symbol(sy, k, 26, aufDunkel(F::gelb), al);
    }
    // Ein Fund von jemand anderem: kurz unten in der Mitte, auf jeder Seite. links = linker Rand des Bereichs.
    void maleRuf(float links) {
        const double t = uhr() - ruf.t; if (t > 10 || still) return; const float a1 = (float)std::clamp(std::min(t * 5, (10 - t) * 2), 0., 1.);
        std::wstring wer = L"Neuer Fund", was = ruf.titel; if (auto i = was.find(L": "); i != was.npos) { wer = was.substr(0, i) + L" hat gefunden"; was = was.substr(i + 2); }
        const float platz1 = B - links - 32, w = std::min(platz1, std::max(260.f, 84 + max3(breite(wer, 12, true), breite(was, 17, true), breite(ruf.wo, 14)) + 24)); const R4 q{ links + (B - links - w) / 2, H - 84 - (klein() ? 12.f : 24.f), w, 84 };
        popup(q, 0xE735, a1, float(1 - t / 10)); knopf(q, [this] { ruf.t = -100; }); if (a1 < .6f) return; const float x = q.x + 84, b = w - 100;
        text(wer, { x, q.y + 11, b, 17 }, 12, aufDunkel(F::gelb), L_, true); text(was, { x, q.y + 27, b, 26 }, 17, oText, L_, true); text(ruf.wo, { x, q.y + 53, b, 19 }, 14, oMatt);
    }

    // ---- Such-Timer ----
    static std::wstring fest(std::wstring s) { for (auto& c : s) if (iswdigit(c)) c = L'0'; const size_t i = s.find(L"0:00"); return i != s.npos && s.size() == i + 4 && (!i || s[i - 1] == L' ') ? s.insert(i, 1, L'0') : s; } // breiteste Zeit dieser Art, damit das Feld beim Zaehlen nicht wackelt
    float timerX() const { return opt.tgrund ? 84.f : 6.f; } // ohne Grund bleibt nur die Schrift
    D2D1_SIZE_F timerMass(const TimerInhalt& i) {
        const bool grund = opt.tgrund > 0; float b = timerX() + breite(fest(i.zahl), 38, true, true); if (!i.name.empty()) b = std::max(b, timerX() + std::min(260.f, breite(i.name, 12, true)));
        for (auto& [l, w] : i.z) b = std::max(b, (grund ? 16.f : 6.f) + breite(l, 14, true) + 22 + breite(fest(w), 14, true));
        return { std::ceil(std::max(grund ? 196.f : 0.f, b + (grund ? 22 : 8))), (i.z.empty() ? 84.f : 82 + i.z.size() * 21.f + 12) };
    }
    void maleTimer(const TimerInhalt& i, D2D1_SIZE_F m) { // bei 0, 0
        const bool grund = opt.tgrund > 0; const float al = opt.tgrund / 100.f, x = timerX(), b = m.width - x - (grund ? 16 : 4); const UINT ak = aufDunkel(F::gelb);
        if (grund) popup({ 0, 0, m.width, m.height }, i.sy, al, i.teil < 0 ? -1.f : i.teil / 100.f);
        auto t = [&](const std::wstring& s, const R4& a, int g, UINT f, Aus aus, bool schmal = false) { if (opt.tgrund < 75) for (auto [dx, dy] : { std::pair{ -1.f, 0.f }, { 1.f, 0.f }, { 0.f, -1.f }, { 0.f, 1.f }, { 1.f, 1.f } }) text(s, { a.x + dx, a.y + dy, a.w, a.h }, g, oGrund, aus, true, schmal); text(s, a, g, f, aus, true, schmal); };
        const UINT f = opt.tfarbe == 1 ? ak : opt.tfarbe == 2 ? ausTon(opt.tfton) : oText; const float y = i.name.empty() ? 17.f : 25.f;
        if (!i.name.empty()) t(i.name, { x, 12, b, 17 }, 12, i.rot ? oRot : opt.tgrund < 75 ? oText : ak, L_); t(i.zahl, { x - 1, y, b + 6, 50 }, 38, i.rot ? oRot : i.um ? (opt.tfarbe == 1 ? oRot : ak) : f, L_, true);
        const float x2 = grund ? 16.f : x, b2 = m.width - x2 - (grund ? 16 : 4); float y2 = 82;
        for (auto& [l, w] : i.z) { const bool nlr1 = l == L"NLR" || (i.rot && l == L"Code Red seit"); t(l, { x2, y2, b2, 21 }, 14, nlr1 ? oRot : opt.tgrund < 75 ? oText : oMatt, L_); t(w, { x2, y2, b2, 21 }, 14, nlr1 ? oRot : oText, R_); y2 += 21; }
    }
    // Zeichnet den Timer allein, fuer das Fenster ueber GMod.
    void timerBild(ID2D1RenderTarget* rt, const TimerInhalt& i, D2D1_SIZE_F m, bool code = false) { rt_ = rt; rt->CreateSolidColorBrush(D2D1::ColorF(0), pinsel_.ReleaseAndGetAddressOf()); rt->Clear(D2D1::ColorF(0, 0)); rt->SetTextAntialiasMode(D2D1_TEXT_ANTIALIAS_MODE_GRAYSCALE); if (code) maleCode(i, m); else maleTimer(i, m); pinsel_.Reset(); rt_ = nullptr; }
    // ---- Code-Uhr: eine Zeile, Punkt in der Farbe vom Code, Name und Zeit. Nach 10 Minuten Code Red wird sie ganz rot. ----
    D2D1_SIZE_F codeMass(const TimerInhalt& i) { return { std::ceil(34 + breite(i.name, 14, true) + 12 + breite(fest(i.zahl), 17, true, true) + 18), 38 }; }
    void maleCode(const TimerInhalt& i, D2D1_SIZE_F m) { // bei 0, 0
        const float al = opt.tgrund / 100.f; const R4 q{ 0, 0, m.width, m.height }; const bool leer1 = opt.tgrund < 75 && !i.um;
        if (al > 0 || i.um) { rund(q, 19, i.um ? 0xB3231B : oGrund, i.um ? std::max(al, .85f) : al); ring(q, 19, 0xFFFFFF, .12f * std::max(al, i.um ? .85f : 0.f)); } rt_->FillEllipse({ { 20, 19 }, 5, 5 }, p(i.um ? 0xFFFFFF : i.sy));
        auto t = [&](const std::wstring& s, const R4& a, int g, Aus aus, bool schmal) { if (leer1) for (auto [dx, dy] : { std::pair{ -1.f, 0.f }, { 1.f, 0.f }, { 0.f, -1.f }, { 0.f, 1.f }, { 1.f, 1.f } }) text(s, { a.x + dx, a.y + dy, a.w, a.h }, g, oGrund, aus, true, schmal); text(s, a, g, i.um ? 0xFFFFFF : oText, aus, true, schmal); };
        t(i.name, { 34, 0, m.width - 50, 38 }, 14, L_, false); t(i.zahl, { 34, 0, m.width - 50, 37 }, 17, R_, true);
    }
