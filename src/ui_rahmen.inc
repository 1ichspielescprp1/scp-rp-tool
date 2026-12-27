    // Seitenleiste links: Name, Menue, unten der Stand. Wird in die Klasse App eingebunden.
    std::pair<std::wstring, UINT> zustand() const { // nur, wenn etwas nicht stimmt oder gerade passiert. Vor dem ersten Punkt steht das Wichtige
        if (!fehler_.empty()) return { fehler_, F::rot }; if (demo && !leser.ruht && !leser.pause) return {}; if (!st.ocr) return { L"Windows-Texterkennung fehlt", F::rot };
        if (leser.pause) return { L"Pause. Es wird nichts gelesen. Hier klicken zum Weitermachen.", F::warn }; if (!st.gmodDa && !demo) return { L"Wartet auf Garry's Mod", F::matt };
        if (fremd) return { L"Anderer Server. " + (fremdName().empty() ? std::wstring(L"Hier wird nichts gelesen.") : L"Auf „" + fremdName() + L"“ wird nichts gelesen.") + L" Auf dem SCP-RP-Server geht es von selbst weiter.", F::warn };
        if (leser.ruht) return { L"Zählt gerade nicht mit. Dein Beruf ist " + beruf + L". Als D-Klasse geht es von selbst weiter.", F::warn }; if (st.sucht) return { L"Suche läuft", F::gelb };
        if (!st.position) return { kopiert_ ? L"Kopiert. In der GMod-Konsole mit Strg+V einfügen und Enter drücken." : opt.position && startStand == spielstart::Stand::Gut ? L"Position aus. Ab dem nächsten GMod-Start ist sie von selbst an. Für jetzt hier klicken und in die GMod-Konsole einfügen." : L"Position aus. In der GMod-Konsole cl_showpos 1 eingeben. Hier klicken zum Kopieren.", F::warn };
        if (!karten.karten.empty() && !karten.jetzt()) return { L"Karte unbekannt. Diese Karte kennt das SCP-RP-Tool nicht.", F::matt }; return {};
    }
    std::wstring nlrZeile() const { std::wstring t = lebt == Leben::Tot ? L"Du bist tot" : lebt == Leben::Sterbend ? L"Du liegst im Sterben" : lebt == Leben::Bewusstlos ? L"Du bist bewusstlos" : L""; if (nlrLaeuft()) t += (t.empty() ? L"" : L", ") + std::wstring(L"NLR noch ") + nlrRest(); return t; }
    bool kopiert_ = false;
    std::wstring nlrKurz() const { std::wstring t = lebt == Leben::Tot ? L"Tot" : lebt == Leben::Sterbend ? L"Im Sterben" : lebt == Leben::Bewusstlos ? L"Bewusstlos" : L""; if (nlrLaeuft()) t += (t.empty() ? L"NLR " : L", NLR ") + nlrRest(); return t; }
    bool kopiere(const std::wstring& s) { if (stumm) { kopiert_ = true; return true; } bool gut = false; if (!OpenClipboard(hwnd)) return false; EmptyClipboard(); if (HGLOBAL g = GlobalAlloc(GMEM_MOVEABLE, (s.size() + 1) * 2)) { auto* ziel1 = GlobalLock(g); if (!ziel1) { GlobalFree(g); CloseClipboard(); return false; } memcpy(ziel1, s.c_str(), (s.size() + 1) * 2); GlobalUnlock(g); if (SetClipboardData(CF_UNICODETEXT, g)) kopiert_ = gut = true; else GlobalFree(g); } CloseClipboard(); return gut; }
    int offene() const { int n = 0; for (auto& s : buch.liste) n += s.offen(); return n; }
    void geheZu(Ansicht a) { if (ansicht == a) return; ansicht = a; rollItems = rollOrte = rollLog = 0; suchArt = 0; for (int i : { 8, 9, 10 }) eingabe[i].clear(); lupe_ = 0; fokus = 0; zonenAuf = wartetTaste = imWartet_ = imFalsch_ = sicherFrage = imWartet_ = imFalsch_ = false; personWeg.clear(); wegWeg = ortWeg = ortUm = 0; menue_ = {}; neuP.reset(); if (a == Ansicht::Navi) ortText.clear(); if (gang && a != Ansicht::Karte) verlasse(); if (a == Ansicht::Suchen && !wahl) naechsterOffener(); }
    // Die Bereiche der Seitenleiste. Hinter manchen stecken mehrere Seiten.
    enum Bereich { B_Karte, B_Navi, B_Chancen, B_Verlauf, B_Timer, B_Wege, B_Mitlesen, B_Teilen, B_Einst, B_Waffen, B_Leist, B_Spick, B_Geld, Bereiche };
    static Bereich bereichVon(int werk) { return werk == 12 ? B_Leist : werk == 10 ? B_Navi : werk == 11 ? B_Chancen : werk == 1 ? B_Wege : werk == 3 || werk == 5 || werk == 7 ? B_Mitlesen : B_Timer; }
    Bereich abschnitt() const { switch (ansicht) { case Ansicht::Karte: return B_Karte; case Ansicht::Navi: return B_Navi; case Ansicht::Items: case Ansicht::Zonen: return B_Chancen; case Ansicht::Suchen: return B_Verlauf; case Ansicht::Teilen: return B_Teilen; case Ansicht::Einst: return B_Einst; case Ansicht::Waffen: return B_Waffen; case Ansicht::Spick: return B_Spick; case Ansicht::Geld: return B_Geld; case Ansicht::Vergleich: return B_Chancen; default: return bereichVon(werkzeug); } }
    int werkIn_[Bereiche] = { 0, 0, 0, 0, 0, 1, 5, 0, 0, 0, 12 }; // was in Timer, Wege und Mitlesen zuletzt offen war
    void zuWerkzeug(int i) { if (i == 4) { einstTeil = 1; geheZu(Ansicht::Einst); return; } if (ansicht == Ansicht::Werkzeug && werkzeug == i) return; if (ansicht != Ansicht::Werkzeug) geheZu(Ansicht::Werkzeug); werkzeug = i; werkIn_[bereichVon(i)] = i; menue_ = {}; rollItems = 0; wegWeg = 0; listeWeg_ = false; }
    void zuBereich(Bereich b) { static const Ansicht a[] = { Ansicht::Karte, Ansicht::Navi, Ansicht::Items, Ansicht::Suchen, Ansicht::Werkzeug, Ansicht::Werkzeug, Ansicht::Werkzeug, Ansicht::Teilen, Ansicht::Einst, Ansicht::Waffen, Ansicht::Werkzeug, Ansicht::Spick, Ansicht::Geld }; if (abschnitt() == b) return; if (a[b] == Ansicht::Werkzeug) zuWerkzeug(werkIn_[b]); else geheZu(a[b]); }
    void zeigeSuche(Zeit id) { geheZu(Ansicht::Suchen); waehle(id); }
    // Das Symbol der App, in der Groesse, die auf diesem Bildschirm am schaerfsten ist
    void zeichen(const R4& q) {
        float dx = 96, dy = 96; rt_->GetDpi(&dx, &dy); const float soll = q.w * dx / 96; int n = 256; for (int k : { 40, 48, 64, 96, 128 }) if (k >= soll - 1) { n = k; break; }
        if (!zeichen_ || zeichenRt_ != rt_ || zeichenN_ != n) {
            zeichen_.Reset(); zeichenRt_ = rt_; zeichenN_ = n; std::vector<uint32_t> px((size_t)n * n); BITMAPINFO bi{}; bi.bmiHeader = { sizeof bi.bmiHeader, n, -n, 1, 32, BI_RGB }; void* roh = nullptr;
            HDC dc = CreateCompatibleDC(nullptr); HBITMAP b = CreateDIBSection(dc, &bi, DIB_RGB_COLORS, &roh, nullptr, 0); HICON i = (HICON)LoadImageW(GetModuleHandleW(nullptr), MAKEINTRESOURCEW(101), IMAGE_ICON, n, n, 0);
            if (b && i) { auto alt = SelectObject(dc, b); memset(roh, 0, px.size() * 4); DrawIconEx(dc, 0, 0, i, n, n, 0, nullptr, DI_NORMAL); GdiFlush(); memcpy(px.data(), roh, px.size() * 4); SelectObject(dc, alt); rt_->CreateBitmap(D2D1::SizeU(n, n), px.data(), n * 4, D2D1::BitmapProperties({ DXGI_FORMAT_B8G8R8A8_UNORM, D2D1_ALPHA_MODE_PREMULTIPLIED }), &zeichen_); }
            if (i) DestroyIcon(i); if (b) DeleteObject(b); DeleteDC(dc);
        }
        if (zeichen_) rt_->DrawBitmap(zeichen_.Get(), D2D1::RectF(q.x, q.y, q.x + q.w, q.y + q.h)); 
    }
    void standUnten(float y) { // Stand unten links
        auto [t, f] = zustand(); const auto nl = nlrKurz(); std::wstring rest; if (auto i = t.find(L". "); i != t.npos) { rest = t.substr(i + 2); t.resize(i); } if (t.empty()) { t = L"Liest mit"; f = F::gut; rest = beruf.empty() ? L"Alles läuft." : beruf; } const float b = seiteB - 55; if (breite(t, 12, true) > b) { rest = t + L"." + (rest.empty() ? L"" : L" " + rest); t = f == F::rot ? L"Hier fehlt etwas" : L"Hinweis"; } const float rh = rest.empty() ? 0 : hoehe(rest, 12, b), h = 30 + rh + (rh ? 4 : 0) + (nl.empty() ? 0 : 22); const R4 q{ 10, H - 12 - h, seiteB - 21, h };
        if (q.y < y + 4 && rh) stand({ { 10, H - 42, seiteB - 21, 30 }, t, f, L"", 0, L"", b }); else stand({ q, t, f, rest, rh, nl, b }); if (st.position) kopiert_ = false;
    }
    struct Stand1 { R4 q; std::wstring t; UINT f; std::wstring rest; float rh; std::wstring nl; float b; };
    void stand(const Stand1& s) {
        auto& q = s.q; const bool geht = leser.pause || (!leser.ruht && !fremd && st.ocr && st.gmodDa && !st.position && !st.sucht && !demo && fehler_.empty()); if (geht) rund(q, S::knopf, F::ueber, drauf(q) ? .10f : .05f); rt_->FillEllipse({ { q.x + 14, q.y + 15 }, 4, 4 }, p(s.f)); text(s.t, { q.x + 26, q.y + 5, s.b, 20 }, 12, F::text, L_, true); float y = q.y + 25; if (s.rh) { umbruch(s.rest, q.x + 26, y, s.b, 12, F::matt); y += s.rh + 4; } if (!s.nl.empty()) text(s.nl, { q.x + 26, y, s.b, 20 }, 12, F::rot, L_, true);
        if (leser.pause) knopf(q, [this] { leser.pause = false; }); else if (geht) knopf(q, [this] { kopiere(L"cl_showpos 1"); });
    }
