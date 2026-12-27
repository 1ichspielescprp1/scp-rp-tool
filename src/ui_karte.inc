    // Seite "Karte" und das kleine Fenster ueber GMod. Wird in die Klasse App eingebunden.
    // Die Karte fuellt den ganzen Bereich, alles andere schwebt als runde Tafel darueber.
    R4 zoneR_{ 0, 0, 0, 0 }, zuletztR_{ 0, 0, 0, 0 }, zielR_{ 0, 0, 0, 0 }; struct { R4 q{ 0, 0, 0, 0 }; std::wstring t1, t2; } tip_;
    static bool trifft(const R4& a, const R4& b) { return a.x < b.x + b.w && b.x < a.x + a.w && a.y < b.y + b.h && b.y < a.y + a.h; }
    bool aufKarte(const R4& a) const { return a.in(mx, my) && !zoneR_.in(mx, my) && !zuletztR_.in(mx, my) && !zielR_.in(mx, my) && !zonenFeld_.in(mx, my); }
    float pille(float x, float y, const std::wstring& s, UINT f, UINT sy = 0, bool rechts = false) { const float w = breite(s, 12, true) + (sy ? 44 : 24); const R4 q{ rechts ? x - w : x, y, w, 28 }; glas(q, 14); if (sy) symbol(sy, { q.x + 12, y, 16, 28 }, 12, f); text(s, { q.x + (sy ? 33 : 12), y, w, 28 }, 12, f, L_, true); return w; }
    static std::wstring suchenTxt(const Auswertung& w) { return !w.n ? std::wstring(L"Noch keine Suche") : z(w.n) + (w.n == 1 ? L" Suche, " : L" Suchen, ") + prozent((double)w.fund / w.n) + L" Fund"; }
    void karteSeite(const R4& a) {
        const float zb = std::min(360.f, a.w - 40), xl = a.x + 20; zoneR_ = { xl, 20, zb, 102 }; const auto letzte1 = letzteSuchen(3); const int zeilen = (int)letzte1.size(); const float zh = zeilen ? 40 + zeilen * 46 + 8.f : 94; zuletztR_ = { xl, H - 20 - zh, std::min(320.f, a.w - 40), zh };
        if (!zonenAuf) zonenFeld_ = { 0, 0, 0, 0 }; karteBild(a);
        const auto kz = kartenZone(); std::wstring wer; auto* kk = karteHier(); auto* ko = kk && !gang ? gefolgt(*kk, hier && karten.jetzt() && (st.position || demo), &wer) : nullptr; zoneTafel(zoneR_, kz, ko); float y = zoneR_.y + zoneR_.h + 10;
        if (int st1 = modellStand; st1 >= 0) { pille(xl, y, L"3D-Modell wird gebaut, " + z(st1) + L" %. Das passiert nur einmal.", F::text, 0xE777); y += 34; }
        if (!mapText.empty()) { pille(xl, y, mapText, F::akz, 0xE707); y += 34; }
        if (auto t = nlrZeile(); !t.empty()) pille(xl, y, t, F::rot, 0xE95E);
        y = kollegenLeiste(xl, y); zielR_ = { 0, 0, 0, 0 }; if (auto* zo1 = ziel(); zo1 && !zonenAuf && y + 74 + 10 <= zuletztR_.y) { zielR_ = { xl, y, zoneR_.w, 74 }; naviTafel(zielR_, *zo1); } else if (!zo1 && zielDa() && !zonenAuf && y + 74 + 10 <= zuletztR_.y) { zielR_ = { xl, y, zoneR_.w, 74 }; zielTafel(zielR_); } const float xr = a.x + a.w - 20; if (!leser.ruht) { const std::wstring ct = nimmtAuf ? L"Stopp  " + dauer((Buch::jetzt() - wege.back().start) / 1000) : L"Aufzeichnen"; if (nimmtAuf) chip(xr, 20, 0xE71A, L"Stopp  " + dauer((Buch::jetzt() - wege.back().start) / 1000), [this] { aufnahme(false); }, F::rot, false, true); else chip(xr, 20, 0xE7C8, L"Aufzeichnen", [this] { aufnahme(true); }, F::rot, false, true); }
        if (!wegFehler.empty()) pille(xr, leser.ruht ? 20.f : 64.f, wegFehler, F::rot, 0xE7BA, true);
        if (ortText.rfind(L"Angekommen", 0) == 0 && !zielOrt) pille(a.x + a.w / 2 - breite(ortText, 12, true) / 2, 24, ortText, F::akz, 0xE73E); zuletzt(zuletztR_, letzte1); neuTafel(a); if (zonenAuf) zonenWahl({ zoneR_.x, zoneR_.y + zoneR_.h + 8 }, kz);
        if (!tip_.t1.empty()) { schatten(tip_.q, 10); rund(tip_.q, 10, F::hell ? 0xFFFFFF : 0x323235, .97f); ring(tip_.q, 10, F::ueber, .12f); text(tip_.t1, { tip_.q.x + 14, tip_.q.y + 5, tip_.q.w - 20, 20 }, 14, F::text, L_, true); text(tip_.t2, { tip_.q.x + 14, tip_.q.y + 26, tip_.q.w - 20, 18 }, 12, F::matt); }
    }
    // ---- Wegweiser: der Schrank, der sich gerade am meisten lohnt ----
    bool zielDa() const { return (opt.wegweiser || zielOrt) && ziel1 && hier && (st.position || demo); }
    void zielTafel(const R4& q) {
        auto& w = *ziel1; glas(q); decke(q); symbol(0xE707, { q.x + 14, q.y, 28, q.h }, 22, F::akz);
        const std::wstring t = L"Überspringen"; const float tb = breite(t, 14, true) + 28, x = q.x + 52, b = q.w - 52 - tb - 26; text(w.ziel.ort, { x, q.y + 12, b, 24 }, passend1(w.ziel.ort, 17, 14, b), F::text, L_, true);
        std::wstring u = (w.ziel.zone.empty() ? L"" : w.ziel.zone + L", ") + z((int)std::lround(w.meter())) + L" m", u2 = u + L", " + (w.ziel.treffer >= 0 && w.ziel.suchen ? wuensche.item + L" " + z(w.ziel.treffer) + L" von " + z(w.ziel.suchen) : w.ziel.suchen ? prozent(w.ziel.chance) + L" Chance" : L"noch nie durchsucht"); if (breite(u2, 12) <= b) u = u2; text(u, { x, q.y + 38, b, 20 }, 12, F::matt);
        taster({ q.x + q.w - tb - 14, q.y + q.h / 2 - 16, tb, S::hoch }, t, F::hoch, F::text, [this] { ueberspringe(); });
    }
    template <class G> void maleZiel(G& P, const Karte& k, float fuss) { // Linie im Akzent mit kleinen Pfeilen, dahinter dunkel, damit sie auf jedem Boden zu sehen ist
        if (!zielDa() || ziel1->p.size() < 2 || karten.jetzt() != &k) return; std::vector<Ort3> v = ziel1->p; std::vector<char> lf(v.size()); for (size_t i = 0; i < v.size(); i++) lf[i] = ziel1->faehrt(i); const Ort3 auge{ gx, gy, gz };
        { size_t n = 0; double bd = 1e18, bis = 0; for (size_t i = 1; i < v.size() && bis < 900 && !lf[i]; i++) { auto &a = v[i - 1], &b = v[i]; const double x = b.x - a.x, y = b.y - a.y, l2 = x * x + y * y, t = l2 > 0 ? std::clamp(((hier->x - a.x) * x + (hier->y - a.y) * y) / l2, 0., 1.) : 0, d = std::hypot(a.x + x * t - hier->x, a.y + y * t - hier->y) + std::abs(a.z + (b.z - a.z) * t - hier->z); if (d < bd) { bd = d; n = i; } bis += std::sqrt(l2); } if (n > 0 && bd < 250) { v.erase(v.begin(), v.begin() + n); v.insert(v.begin(), *hier); lf.erase(lf.begin(), lf.begin() + n); lf.insert(lf.begin(), 0); } } // was man schon gelaufen ist, verschwindet
        auto o = [&](const Ort3& q) { return P({ q.x, q.y, q.z - 60 }); }; auto gut = [](D2D1_POINT_2F q) { return q.x > -900 && q.x < 9000 && q.y > -900 && q.y < 9000; }; auto nah = [&](const Ort3& q) { return gang || std::abs(q.z - 64 - fuss) <= 130; };
        ComPtr<ID2D1PathGeometry> g[2]; ComPtr<ID2D1GeometrySink> si[2]; for (int i = 0; i < 2; i++) { d2_->CreatePathGeometry(&g[i]); if (!g[i] || FAILED(g[i]->Open(&si[i]))) return; } struct Pfeil { D2D1_POINT_2F m; float x, y, al; }; std::vector<Pfeil> pf; int offen = -1; auto zu = [&] { if (offen >= 0) si[offen]->EndFigure(D2D1_FIGURE_END_OPEN); offen = -1; }; float rest = 46;
        for (size_t i = 1; i < v.size(); i++) { // lange Stuecke teilen, sonst fehlt beim Hineingehen alles, was hinter einem anfaengt
            if (lf[i]) { zu(); rest = 46; continue; }
            const auto a = v[i - 1], b = v[i]; const int n = gang ? std::max(1, (int)(weg(a, b) / 60)) : 1; for (int j = 0; j < n; j++) { auto m = [&](double t) { return Ort3{ a.x + (b.x - a.x) * t, a.y + (b.y - a.y) * t, a.z + (b.z - a.z) * t }; }; const Ort3 u = m((double)j / n), w = m((j + 1.) / n); const auto p1 = o(u), p2 = o(w);
                if ((gang && weg(w, auge) > 1600) || !gut(p1) || !gut(p2)) { zu(); continue; } const int art = nah(w) ? 0 : 1; if (art != offen) { zu(); si[art]->BeginFigure(p1, D2D1_FIGURE_BEGIN_HOLLOW); offen = art; } si[art]->AddLine(p2);
                const float x = p2.x - p1.x, y = p2.y - p1.y, l = std::hypot(x, y); if (l < .01f) continue; while (rest < l) { pf.push_back({ { p1.x + x * rest / l, p1.y + y * rest / l }, x / l, y / l, art ? .4f : 1 }); rest += 64; } rest -= l; } }
        zu(); for (auto& q : si) q->Close(); ComPtr<ID2D1StrokeStyle> rd; d2_->CreateStrokeStyle(D2D1::StrokeStyleProperties(D2D1_CAP_STYLE_ROUND, D2D1_CAP_STYLE_ROUND, D2D1_CAP_STYLE_ROUND, D2D1_LINE_JOIN_ROUND), nullptr, 0, &rd);
        for (int i : { 1, 0 }) { const float al = i ? .4f : 1; rt_->DrawGeometry(g[i].Get(), p(F::grund, al * .8f), 9, rd.Get()); rt_->DrawGeometry(g[i].Get(), p(F::gelb, al), 5, rd.Get()); }
        for (auto& q : pf) for (float s : { -1.f, 1.f }) rt_->DrawLine({ q.m.x + q.x * 2, q.m.y + q.y * 2 }, { q.m.x - q.x * 2 - q.y * 4 * s, q.m.y - q.y * 2 + q.x * 4 * s }, p(F::dunkel, q.al), 1.6f, rd.Get());
        for (size_t i = 1; i < v.size(); i++) if (lf[i]) for (auto* q : { &v[i - 1], &v[i] }) { if (gang && weg(*q, auge) > 1600) continue; const auto m = o(*q); if (!gut(m)) continue; const float al = nah(*q) ? 1 : .6f; rt_->FillEllipse({ m, 12, 12 }, p(F::grund, al)); rt_->FillEllipse({ m, 10, 10 }, p(F::text, al)); symbol(LIFT, { m.x - 10, m.y - 10, 20, 20 }, 12, F::grund); } // hier faehrt man
    }
    template <class G> void maleZielMarke(G& P, const Karte& k, float fuss, const R4& a) { // liegt ueber allen anderen Punkten
        if (!zielDa() || karten.jetzt() != &k) return; const Ort3 e = ziel1->p.back(); if (gang && weg(e, { gx, gy, gz }) > 1600) return; const auto c = P({ e.x, e.y, e.z - 60 }); if (c.x < a.x - 14 || c.x > a.x + a.w + 14 || c.y < a.y - 14 || c.y > a.y + a.h + 14) return;
        const float al = gang || std::abs(e.z - 64 - fuss) <= 130 ? 1 : .6f; const bool hoch = drei || gang; const D2D1_POINT_2F m{ c.x, hoch ? c.y - 26 : c.y }; if (hoch) { strich(c.x, c.y, m.x, m.y, F::grund, 5); strich(c.x, c.y, m.x, m.y, F::gelb, 2.5f); }
        rt_->FillEllipse({ m, 13, 13 }, p(F::grund, al)); rt_->FillEllipse({ m, 11, 11 }, p(F::gelb, al)); rt_->FillEllipse({ m, 4.5f, 4.5f }, p(F::dunkel, al)); if (klein()) return;
        const auto t = zielText(); const float b = breite(t, 14, true) + 24; R4 q{ std::clamp(m.x - b / 2, a.x + 8, std::max(a.x + 8, a.x + a.w - b - 8)), m.y - 48, b, 28 }; const float unten = (hoch ? c.y : m.y) + 20; const auto vor = P({ ziel1->p[ziel1->p.size() - 2].x, ziel1->p[ziel1->p.size() - 2].y, ziel1->p[ziel1->p.size() - 2].z - 60 }); if (vor.x > -900 && vor.y < c.y - 6) q.y = unten; if (q.y < a.y + 8 || trifft(q, zoneR_) || trifft(q, zielR_)) q.y = unten; else if (q.y + 28 > a.y + a.h - 8 || trifft(q, zuletztR_)) q.y = m.y - 48; for (auto* t1 : { &zoneR_, &zielR_, &zuletztR_ }) if (trifft(q, *t1)) q.x = t1->x + t1->w + 8; rund(q, 14, F::flaeche, .97f); ring(q, 14, F::gelb, 1, 1.5f); text(t, q, 14, F::text, M_, true);
    }
    void zoneTafel(const R4& q, const std::optional<std::wstring>& kz0, const Kollege* ko = nullptr) { // ko: die Kamera ist gerade bei ihm
        const std::optional<std::wstring> kz = ko ? std::nullopt : kz0; const bool weiss = ko ? !ko->zone.empty() : kz ? !kz->empty() : !buch.zoneJetzt.empty(); const std::wstring zo = ko ? ko->zone : kz ? *kz : buch.zoneJetzt, titel = weiss ? zo : ko ? L"Zone unbekannt" : kz ? L"Welche Zone?" : L"Alle Zonen", oben1 = ko ? ko->name + L" ist hier" : kz ? weiss ? L"Du bist hier" : L"Neuer Raum" : weiss ? L"Von Hand gewählt" : L"Insgesamt";
        glas(q); if (drauf(q) || zonenAuf) rund(q, S::tafel, F::ueber, .03f); knopf(q, [this, f = !ko] { if (f) zonenAuf = !zonenAuf; }); const float x = q.x + 18, b = q.w - 36;
        text(oben1, { x, q.y + 12, b, 18 }, 12, F::matt, L_, true); const int g = passend1(titel, 28, 17, b - 28); text(titel, { x, q.y + 28, b - 24, 38 }, g, F::text, L_, true); if (!ko) symbol(zonenAuf ? 0xE70E : 0xE70D, { x + b - 18, q.y + 30, 18, 34 }, 12, F::matt);
        std::wstring u = suchenTxt(werteAus(alle(), filter, weiss ? zo : L"", waffenAlle()));
        text(u, { x, q.y + 67, b, 20 }, 12, F::matt);
        if (!filter.empty()) { const float w = std::min(150.f, breite(filter, 12, true) + 34); const R4 c{ q.x + q.w - 12 - w, q.y + 9, w, 24 }; rund(c, 12, F::ueber, drauf(c) ? .14f : .08f); text(filter, { c.x + 11, c.y, w - 30, 24 }, 12, F::text, L_, true); symbol(0xE711, { c.x + w - 22, c.y, 14, 24 }, 9, F::text); knopf(c, [this] { filter.clear(); }); }
    }
    int passend1(const std::wstring& s, int g, int min, float b, bool fett = true) { while (g > min && breite(s, g, fett) > b) g--; return g; }
    void zonenWahl(D2D1_POINT_2F o, const std::optional<std::wstring>& kz) {
        auto zn = buch.zonen(); if (!kz) zn.insert(zn.begin(), L""); const float b = 340, zb = (b - 44) / 2; const int zr = ((int)zn.size() + 1) / 2; const std::wstring hin = kz ? L"Gilt für den Raum, in dem du stehst, auch für frühere Suchen dort." : L"Bleibt so, bis du sie änderst."; const float hh = hoehe(hin, 12, b - 36);
        const R4 a{ o.x, o.y, b, 46 + zr * 38.f + 8 + hh + 14 }; zonenFeld_ = a; glas(a); decke(a);
        text(kz ? L"Du bist hier" : L"Zone gerade", { a.x + 18, a.y + 12, 160, 22 }, 14, F::text, L_, true); text(L"Strg+Alt+" + tastenName(opt.taste), { a.x + 18, a.y + 12, b - 36, 22 }, 12, F::matt, R_);
        for (size_t i = 0; i < zn.size(); i++) {
            const bool an = (kz ? *kz : buch.zoneJetzt) == zn[i];
            taster({ a.x + 18 + (i % 2) * (zb + 8), a.y + 44 + (i / 2) * 38, zb, 32 }, zn[i].empty() ? L"Automatisch" : zn[i], an ? F::gelb : F::hoch, an ? F::dunkel : F::text, [this, z = zn[i], k = kz.has_value()] { if (k) hierIst(z); else { buch.zoneJetzt = z; sichern(); } zonenAuf = false; });
        }
        umbruch(hin, a.x + 18, a.y + 46 + zr * 38 + 6, b - 36, 12, F::matt);
    }
    static std::wstring wann(Zeit id) { auto t = Buch::zeitText(id, false), h = Buch::zeitText(Buch::jetzt(), false); const auto i = t.rfind(L' '), j = h.rfind(L' '); return i != t.npos && j != h.npos && t.substr(0, i) == h.substr(0, j) ? t.substr(i + 1) : i != t.npos ? t.substr(0, t.find_last_not_of(L", ", i) + 1) : t; } // heute die Uhrzeit, sonst das Datum
    void zuletzt(const R4& q, const std::vector<Letzte>& v) { // die letzten drei Suchen, die neueste oben
        glas(q); decke(q); text(L"Zuletzt", { q.x + 18, q.y + 11, 200, 22 }, 14, F::text, L_, true);
        if (v.empty()) { umbruch(L"Durchsuch im Spiel etwas, bis der Balken voll ist. Dann steht es hier.", q.x + 18, q.y + 38, q.w - 36, 14, F::matt); return; }
        float y = q.y + 38; for (auto& e1 : v) {
            const Suche* i = e1.s; const R4 z1{ q.x + 8, y, q.w - 16, 44 }; y += 46; if (drauf(z1)) rund(z1, S::knopf, F::ueber, .06f); auto e = ergebnis(*i); const auto w = wann(i->id); const float wb = breite(w, 12) + 6, tx = z1.x + 28, tb = z1.w - 38 - wb; rt_->FillEllipse({ { z1.x + 14, z1.y + 14 }, 4, 4 }, p(i->erg == Erg::Fund ? F::gelb : e.f));
            text(e.n, { tx, z1.y + 4, tb, 20 }, 14, F::text, L_, i->erg == Erg::Fund); text((e1.wer.empty() ? L"" : e1.wer + L": ") + woTxt(*i), { tx, z1.y + 23, z1.w - 40, 18 }, 12, F::matt); text(w, { z1.x + z1.w - 10 - wb, z1.y + 4, wb, 20 }, 12, F::matt, R_); if (e1.wer.empty()) knopf(z1, [this, id = i->id] { zeigeSuche(id); });
        }
    }
    // Das kleine Fenster ueber GMod: oben die Zone, unten der letzte Fund. Knoepfe nur, wenn die Maus darin ist.
    void kopfKlein() {
        auto kz = kartenZone(); const bool weiss = kz ? !kz->empty() : !buch.zoneJetzt.empty(); const std::wstring zo = weiss ? (kz ? *kz : buch.zoneJetzt) : kz ? L"Neue Zone" : L"SCP-RP-Tool"; const bool maus = mx >= 0;
        auto [t, f] = zustand(); const auto u = t.empty() ? suchenTxt(werteAus(alle(), filter, weiss ? zo : L"", waffenAlle())) : t; const float max = B - 20 - (maus ? 104 : 0), tb = max - 28; const int g = passend1(zo, 20, 14, tb); const float ub = breite(u, 12), uh = t.empty() || ub <= tb ? 17 : std::min(48.f, hoehe(u, 12, tb)), bw = std::min(max, std::max(breite(zo, g, true), ub) + 32);
        const R4 o{ 10, 10, bw, 36 + uh + 9 }; glas(o); text(zo, { o.x + 14, o.y + 7, bw - 20, 28 }, g, F::text, L_, true); if (uh <= 17) text(u, { o.x + 14, o.y + 35, bw - 20, 17 }, 12, t.empty() ? F::matt : f); else text(u, { o.x + 14, o.y + 35, tb, uh }, 12, f, L_, false, false, true);
        if (leser.pause) knopf(o, [this] { leser.pause = false; }); else if (!leser.ruht && !fremd && st.ocr && st.gmodDa && !st.position && !st.sucht && !demo && fehler_.empty()) knopf(o, [this] { kopiere(L"cl_showpos 1"); });
        float px = 10; const float py = o.y + o.h + 6; if (nimmtAuf) px += pille(px, py, dauer((Buch::jetzt() - wege.back().start) / 1000), F::rot, 0xE7C8) + 6; if (auto n = nlrZeile(); !n.empty()) pille(px, py, n, F::rot, 0xE95E); else if (zielDa()) pille(px, py, zielText(), F::akz, 0xE707);
        if (!buch.liste.empty()) {
            auto& s = buch.liste.back(); auto e = ergebnis(s); const bool frisch = moment.id == s.id && momentKraft() > 0; const float h = frisch ? 80.f : 66.f, k = h - 24; const R4 q{ 10, H - 10 - h, B - 20, h }; glas(q); symbol(e.sy, { q.x + 12, q.y + 12, k, k }, frisch ? 28 : 22, s.erg == Erg::Fund ? F::akz : F::matt);
            const float x = q.x + k + 24, b = q.w - k - 38; const auto w = wann(s.id); text(frisch ? L"Gerade gefunden" : L"Zuletzt", { x, q.y + (frisch ? 9.f : 6.f), b, 16 }, 12, frisch ? F::akz : F::matt, L_, true); text(w, { x, q.y + (frisch ? 9.f : 6.f), b, 16 }, 12, F::matt, R_); const int g1 = passend1(e.n, frisch ? 22 : 17, 14, b); text(e.n, { x, q.y + (frisch ? 25.f : 21.f), b, frisch ? 30.f : 24.f }, g1, F::text, L_, true); text(woTxt(s), { x, q.y + h - (frisch ? 24.f : 22.f), b, 17 }, 12, F::matt);
        }
        const R4 q{ B - 48, 10, 38, 38 }, w{ B - 90, 10, 38, 38 }; knopf(q, [this] { geheZu(Ansicht::Einst); }); knopf(w, [this] { opt.vorne = 0; merkeOptionen(); vorneHalten(); }); if (!maus) return;
        for (auto& c : { q, w }) { glas(c, 19); if (drauf(c)) rund(c, 19, F::ueber, .08f); } symbol(0xE713, q, 15, F::text); symbol(0xE8A7, w, 14, F::text);
        if (drauf(q) || drauf(w)) pille(B - 10, 52, drauf(q) ? L"Einstellungen" : L"Lösen", F::text, 0, true);
    }
    // ---- Karte ----
    struct Flaeche { std::wstring zone; bool nah; ComPtr<ID2D1PathGeometry> g; double sx = 0, sy = 0, sf = 0; Ort3 schild; };
    std::vector<Flaeche> flaechen_; std::wstring flSchluessel_;
    void baueFlaechen(const Karte& k, float fuss) {
        std::wstring s = k.name + z((int)std::lround(fuss / 48)); for (auto& l : buch.lehren) s += l.zone + z((int)l.pos.x) + z((int)l.pos.y) + z((int)l.pos.z);
        if (s == flSchluessel_) return;
        flSchluessel_ = s; flaechen_.clear(); std::map<std::pair<bool, std::wstring>, std::vector<const Karte::Boden*>> g;
        for (auto& b : k.boden) if (b.z - fuss <= 110 && fuss - b.z < 900) { // hoehere Etagen bleiben weg, sonst decken sie die eigene zu
            auto zo = k.zone({ b.m.x, b.m.y, b.m.z + 40 }, buch.lehren); if (zo.empty()) zo = k.zone({ b.m.x, b.m.y, b.m.z + 8 }, buch.lehren); // niedrige Schaechte
            g[{ std::abs(b.z - fuss) <= 110, zo }].push_back(&b);
        }
        for (auto& [w, v] : g) { // ferne Etagen zuerst (false < true)
            Flaeche f; f.nah = w.first; f.zone = w.second; ComPtr<ID2D1GeometrySink> q;
            d2_->CreatePathGeometry(&f.g); if (!f.g || FAILED(f.g->Open(&q))) continue;
            q->SetFillMode(D2D1_FILL_MODE_WINDING);
            for (auto* b : v) {
                q->BeginFigure({ b->e[0].first, -b->e[0].second }, D2D1_FIGURE_BEGIN_FILLED);
                for (size_t i = 1; i < b->e.size(); i++) q->AddLine({ b->e[i].first, -b->e[i].second });
                q->EndFigure(D2D1_FIGURE_END_CLOSED); f.sx += b->m.x * b->flaeche; f.sy += b->m.y * b->flaeche; f.sf += b->flaeche;
            }
            q->Close();
            Ort3 m{ f.sx / std::max(1., f.sf), f.sy / std::max(1., f.sf), 0 }; double bd = 1e18; // Schild auf echten Boden nahe der Mitte
            for (auto* b : v) { double d = std::hypot(b->m.x - m.x, b->m.y - m.y) - std::sqrt(b->flaeche); if (d < bd) { bd = d; f.schild = b->m; } }
            flaechen_.push_back(f);
        }
    }
    // 3D: Zonenfarbe, dazu etwas von der echten Farbe des Materials, damit Waende nicht wie Plastik aussehen.
    Render3D r3_; Render3D::Glut glut_; ComPtr<ID2D1Bitmap> r3Glut_; Zeit glutId_ = 0, r3GlutId_ = 0; float r3Fuss_ = 0; std::wstring r3Schluessel_; Kamera r3Kam_; float r3w_ = 0, r3h_ = 0; int r3Fein_ = 0; ComPtr<ID2D1Bitmap> r3Bild_; ID2D1RenderTarget* r3Rt_ = nullptr; std::vector<uint32_t> r3Px_;
public:
    double r3ms = 0; size_t r3Teile() const { return r3_.teile.size(); }
private:
    bool imRaum(const Karte& k, const Ort3& m, int rz, const Ort3& p) const { return rz <= 0 ? weg(m, p) < 500 : k.raum(p) == rz && k.zone(p, buch.lehren) == k.zone(m, buch.lehren); }
    std::vector<uint32_t> gpuPx_; ComPtr<ID2D1Bitmap> gpuBild_; ID2D1RenderTarget* gpuRt_ = nullptr; Gpu3D::Wunsch gpuAlt_; std::wstring gpuSchluessel_; Zeit gpuGlut_ = 0; const Gpu3D* gpuVon_ = nullptr;
    bool gpuDa(const Karte& k) const { return gpu && gpuKarte == k.name; }
    // Das volle Modell. Neu gerechnet wird nur, wenn sich etwas geaendert hat.
    std::vector<Gpu3D::Steht> steht_;
    void modellBild(const R4& q, const Karte& k, float fuss, const Kamera& kam, const std::vector<Gpu3D::Steht>& steht) {
        std::wstring s = k.name; for (auto& l : buch.lehren) s += l.zone + z((int)l.pos.x) + z((int)l.pos.y) + z((int)l.pos.z);
        const bool neu = gpuVon_ != gpu.get(); if (neu || s != gpuSchluessel_) { gpuVon_ = gpu.get(); gpuSchluessel_ = s; gpuGlut_ = 0; for (size_t i = 0; i < gpu->info.size(); i++) { auto& f = gpu->info[i]; gpu->farben[i] = (zonenFarbe(k.zone({ f.p[0], f.p[1], f.p[2] }, buch.lehren)) & 0xFFFFFF) | (f.art == 2 ? 1u << 25 : 0); } gpu->farbenNeu = true; gpuBild_.Reset(); }
        if (neu || steht != steht_ || (!steht.empty() && gpuBild_ == nullptr)) { steht_ = steht; gpu->stelle(steht); gpuBild_.Reset(); }
        const float kr = moment.pos ? momentKraft() : 0; Gpu3D::Wunsch w; w.kam = kam; w.flach = !drei && !gang; w.fuss = fuss; w.schnitt = gang ? 1e9f : fuss + opt.wand; w.zonen = opt.zonen ? .62f : 0; w.hell = gang ? 1.2f : 1.75f; w.grund = F::karte; w.tuer = opt.tueren && !gang ? .8f : 0; w.kiste = gang ? 0 : .62f;
        if (kr > 0) {
            const Ort3 m = *moment.pos; const int rz = k.raum(m); w.glut = kr * .92f; w.glutX = (float)m.x; w.glutY = (float)m.y; w.glutWeit = rz <= 0 ? 350.f : k.grosserRaum(rz) ? 1100.f : 0.f; w.glutFarbe = F::gelb;
            if (gpuGlut_ != moment.id) { gpuGlut_ = moment.id; const float bo = k.bodenUnter(m); for (size_t i = 0; i < gpu->info.size(); i++) { auto& f = gpu->info[i]; gpu->farben[i] &= ~(1u << 24); if (f.art == 1 && std::abs(f.p[2] - 46 - bo) < 260 && imRaum(k, m, rz, { f.p[0], f.p[1], f.p[2] })) gpu->farben[i] |= 1u << 24; } gpu->farbenNeu = true; }
        }
        float dx, dy; rt_->GetDpi(&dx, &dy); const float sk = dx / 96; const int pw = std::max(8, (int)std::lround(q.w * sk)), ph = std::max(8, (int)std::lround(q.h * sk)); w.kam.zoom *= sk;
        auto g = gpuBild_ ? gpuBild_->GetPixelSize() : D2D1::SizeU(0, 0);
        if (!gpuBild_ || !(w == gpuAlt_) || (int)g.width != pw || (int)g.height != ph || gpuRt_ != rt_) {
            double t0 = uhr(); if (!gpu->male(w, pw, ph, gpuPx_)) { modellFehler = L"Die Grafikkarte hat abgebrochen. Ein Neustart des SCP-RP-Tools hilft."; gpu.reset(); return; } r3ms = (uhr() - t0) * 1000; gpuAlt_ = w; baueGlas(gpuPx_.data(), pw, ph, q);
            if (gpuBild_ && gpuRt_ == rt_ && (int)g.width == pw && (int)g.height == ph) gpuBild_->CopyFromMemory(nullptr, gpuPx_.data(), pw * 4);
            else { gpuRt_ = rt_; gpuBild_.Reset(); rt_->CreateBitmap(D2D1::SizeU(pw, ph), gpuPx_.data(), pw * 4, D2D1::BitmapProperties({ DXGI_FORMAT_B8G8R8A8_UNORM, D2D1_ALPHA_MODE_IGNORE }), &gpuBild_); }
        }
        if (gpuBild_) { rt_->DrawBitmap(gpuBild_.Get(), r(q), 1, D2D1_BITMAP_INTERPOLATION_MODE_LINEAR); glasDa_ = true; }
    }
    void raum3d(const R4& q, const Karte& k, float fuss, const Kamera& kam) {
        std::wstring s = k.name; for (auto& l : buch.lehren) s += l.zone + z((int)l.pos.x) + z((int)l.pos.y) + z((int)l.pos.z);
        bool neu = r3Schluessel_ != s;
        if (neu) {
            r3Schluessel_ = s; r3_.teile.clear(); glutId_ = 0;
            for (auto& f : k.flaechen) {
                Ort3 p{ f.m.x + f.n[0] * 16., f.m.y + f.n[1] * 16., std::min(f.m.z, f.unten + 40.) + f.n[2] * 30 }; auto zo = k.zone(p, buch.lehren); if (zo.empty()) zo = k.zone({ f.m.x + f.n[0] * 6., f.m.y + f.n[1] * 6., f.m.z + f.n[2] * 6. }, buch.lehren);
                UINT c = zonenFarbe(zo); float hell = f.f[0] * .3f + f.f[1] * .6f + f.f[2] * .1f, m = std::min(1.22f, .82f + .95f * std::sqrt(std::clamp(hell, 0.f, .5f)));
                auto kanal = [&](int s, float echt) { return (((c >> s) & 255) * .85f + 255 * std::pow(std::clamp(echt, 0.f, 1.f), .45f) * .15f) * m; };
                r3_.teile.push_back({ &f, kanal(16, f.f[0]), kanal(8, f.f[1]), kanal(0, f.f[2]) });
            }
        }
        const bool leuchtet = momentKraft() > 0 && moment.pos;
        if (leuchtet && glutId_ != moment.id) { // Bodenflaechen des Raums markieren
            glutId_ = moment.id; const Ort3 m = *moment.pos; const int rz = k.raum(m); const float bo = k.bodenUnter(m);
            glut_.x = m.x; glut_.y = m.y; glut_.weit = rz <= 0 ? 350.f : k.grosserRaum(rz) ? 1100.f : 0.f;
            for (auto& t : r3_.teile) t.glut = t.f->n[2] > .7f && std::abs(t.f->m.z - bo) < 260 && imRaum(k, m, rz, { t.f->m.x, t.f->m.y, t.f->m.z + 40 });
        }
        const int fein = dreht || faehrt ? 1 : 2; // im Stehen doppelt so gross rechnen, das glaettet die Kanten
        if (neu || (leuchtet && r3GlutId_ != moment.id) || std::abs(fuss - r3Fuss_) > .5f || fein != r3Fein_ || !(kam == r3Kam_) || r3w_ != q.w || r3h_ != q.h || r3Rt_ != rt_ || !r3Bild_) {
            r3Kam_ = kam; r3w_ = q.w; r3h_ = q.h; r3Rt_ = rt_; r3Fein_ = fein;
            int w = (int)q.w * fein, h = (int)q.h * fein; Kamera gr = kam; gr.zoom *= fein;
            LARGE_INTEGER t0, t1, fr; QueryPerformanceCounter(&t0); glut_.farbe = F::gelb; r3_.male(gr, w, h, fuss, r3Px_, leuchtet ? &glut_ : nullptr); r3Fuss_ = fuss; QueryPerformanceCounter(&t1); QueryPerformanceFrequency(&fr); r3ms = (t1.QuadPart - t0.QuadPart) * 1000. / fr.QuadPart; baueGlas(r3Px_.data(), w, h, q);
            r3Bild_.Reset(); rt_->CreateBitmap(D2D1::SizeU(w, h), r3Px_.data(), w * 4, D2D1::BitmapProperties({ DXGI_FORMAT_B8G8R8A8_UNORM, D2D1_ALPHA_MODE_IGNORE }), &r3Bild_);
            r3Glut_.Reset(); r3GlutId_ = 0; if (leuchtet) { r3GlutId_ = moment.id; rt_->CreateBitmap(D2D1::SizeU(w, h), glut_.aus.data(), w * 4, D2D1::BitmapProperties({ DXGI_FORMAT_B8G8R8A8_UNORM, D2D1_ALPHA_MODE_PREMULTIPLIED }), &r3Glut_); }
        }
        if (r3Bild_) { rt_->DrawBitmap(r3Bild_.Get(), r({ q.x, q.y, std::floor(q.w), std::floor(q.h) }), 1, D2D1_BITMAP_INTERPOLATION_MODE_LINEAR); glasDa_ = true; }
        if (leuchtet && r3Glut_ && r3GlutId_ == moment.id) rt_->DrawBitmap(r3Glut_.Get(), r({ q.x, q.y, std::floor(q.w), std::floor(q.h) }), momentKraft() * .96f, D2D1_BITMAP_INTERPOLATION_MODE_LINEAR);
    }
    struct Punkt { Ort3 p; std::wstring ort, zone; int n = 0, fund = 0; Zeit id = 0; double boden = 0; int schrank = 0; };
    void karteBild(const R4& a) {
        auto* k = karteHier();
        const R4 q = a; voll(q, F::karte); faehrt = false; tip_.t1.clear();
        if (!k) {
            const std::wstring t = karten.geladen ? !karten.server().empty() ? L"Die Map " + karten.server() + L" fehlt noch" : L"Keine Karte gefunden" : L"Die Karte wird geladen", i = karten.geladen ? L"Das SCP-RP-Tool sucht sie in den Workshop-Dateien von Garry's Mod. Geh einmal auf den Server, dann lädt das Spiel sie herunter." : L"Das dauert nur einen Moment.";
            if (klein()) text(t, { 16, H / 2 - 20, B - 32, 24 }, 14, F::matt, M_, true); else leer({ a.x, 150, a.w, H - 380 }, 0xE707, t, i); return;
        }
        kartenFeld = a;
        bool da = hier && karten.jetzt() && (st.position || demo);
        // Suchen am selben Schrank zusammenfassen. Die Position ist deine, darum etwas Spielraum.
        std::vector<Punkt> pk; std::optional<Ort3> zuletzt; auto& sk = schraenkeAlle();
        for (auto& c : sk.liste) if (c.karte == k->name && (filter.empty() || c.ort == filter)) { Punkt t{ { c.p.x, c.p.y, c.p.z + schrankArt(c.ort).hoch + 64 }, c.ort, k->zone({ c.p.x, c.p.y, c.p.z + 40 }, buch.lehren) }; t.boden = c.p.z; t.schrank = c.id; pk.push_back(t); }
        for (auto& s : buch.liste) if (s.pos && (s.karte.empty() || s.karte == k->name) && s.erg != Erg::Unklar && (filter.empty() || s.ort == filter)) {
            Punkt* t = nullptr; zuletzt = s.pos; if (auto* c = sk.zu(s, k->name)) for (auto& o : pk) if (o.schrank == c->id) { t = &o; break; }
            if (!t) for (auto& o : pk) if (!o.schrank && o.ort == s.ort && weg(o.p, *s.pos) < 130) { t = &o; break; }
            if (!t) { pk.push_back({ *s.pos, s.ort }); t = &pk.back(); t->boden = s.pos->z - 64; }
            t->n++; t->fund += s.erg == Erg::Fund; t->id = s.id; t->zone = s.zone;
        }
        for (auto& g : fremde(k->name)) if (filter.empty() || g.ort == filter) {
            Punkt* t = nullptr; for (auto& o : pk) if (g.schrank ? o.schrank == g.schrank : !o.schrank && o.ort == g.ort && weg(o.p, g.p) < 130) { t = &o; break; } if (!t) { pk.push_back({ g.p, g.ort }); t = &pk.back(); t->boden = g.p.z - 64; }
            t->n += g.n; t->fund += g.fund; if (t->zone.empty()) t->zone = g.zone;
        }
        // Hoehe: immer der Boden, auf dem man gerade steht. Eine von Hand gewaehlte Ebene gilt nur, bis man selbst die Hoehe wechselt.
        auto* ko = gefolgt(*k, da); const float eigen = ko ? k->bodenUnter(*ko->zeigt) : da ? k->bodenUnter(*hier) : zuletzt ? k->bodenUnter(*zuletzt) : k->haupt;
        if (ebeneHand && std::abs(eigen - ebeneBei) > 100) ebeneHand.reset();
        const float ziel1 = ebeneHand.value_or(eigen); eigenHoehe_ = eigen; const bool voll3 = gpuDa(*k); if (!voll3) gang = false;
        // Man spielt weiter und laeuft los: dann folgt die Kamera wieder von selbst.
        if (hand && opt.folgen && !gang && da && tasten.empty() && (st.vorne || demo) && !still && uhr() - handZeit > 20 && handOrt && weg(*hier, *handOrt) > 400) zuMir();
        laufe(*k);
        if (folgt() || (!kx && !ky) || (ko && !hand)) { if (ko) { kx = (float)ko->zeigt->x; ky = (float)ko->zeigt->y; } else if (da) { kx = (float)hier->x; ky = (float)hier->y; } else if (zuletzt) { kx = (float)zuletzt->x; ky = (float)zuletzt->y; }
            else if (!kx && !ky) { double sx = 0, sy = 0, sf = 0; for (auto& b : k->boden) if (std::abs(b.z - k->haupt) < 110) { sx += b.m.x * b.flaeche; sy += b.m.y * b.flaeche; sf += b.flaeche; } if (sf) { kx = float(sx / sf); ky = float(sy / sf); } } }
        // Kamera gleitet hinterher, auch in der Hoehe. Bei grossen Spruengen (Teleport, neue Runde) springt sie mit.
        const double jetzt1 = uhr(), dt = std::clamp(jetzt1 - letzte, 0., .1), g1 = 1 - std::exp(-dt * 4); letzte = jetzt1; const double fern = std::hypot(kx - cx, ky - cy);
        if (!kameraDa || still || hand || fern > 3500) { cx = kx; cy = ky; if (!kameraDa || still || fern > 3500) cz = ziel1; kameraDa = true; }
        if (std::hypot(kx - cx, ky - cy) > 3) { cx += (kx - cx) * g1; cy += (ky - cy) * g1; faehrt = true; } else { cx = kx; cy = ky; }
        if (std::abs(ziel1 - cz) > 1.5) { cz += (ziel1 - cz) * g1; faehrt = true; } else cz = ziel1;
        const auto kz = kartenZone(); if (kz && !kz->empty() && *kz != letzteZone) { if (!letzteZone.empty() && folgt() && !still) schwenk = jetzt1; letzteZone = *kz; }
        double gier1 = gier; if (double u = (jetzt1 - schwenk) / 1.8; u >= 0 && u < 1) { double w = std::sin(u * 3.14159265); gier1 += .22 * w * w; faehrt = true; }
        const float fuss = ziel1; 
        baueFlaechen(*k, fuss);
        rt_->PushAxisAlignedClip(r(q), D2D1_ANTIALIAS_MODE_ALIASED);
        Kamera kam{ cx, cy, cz, gier1, neig, zoom }; if (gang) kam = { gx, gy, gz, gGier, gNeig, 1, true }; Render3D::Blick blick(kam, (int)q.w, (int)q.h);
        // Wo liegt ein Punkt der Karte auf dem Bildschirm?
        auto P = [&](const Ort3& o) -> D2D1_POINT_2F { if (!drei && !gang) return { q.x + q.w / 2 + float(o.x - cx) * zoom, q.y + q.h / 2 - float(o.y - cy) * zoom }; float x, y; return blick.punkt(o, x, y) ? D2D1_POINT_2F{ q.x + x, q.y + y } : D2D1_POINT_2F{ -999, -999 }; };
        if (voll3) {
            std::vector<Gpu3D::Steht> st1; for (auto& o : pk) if (auto* c = o.schrank ? sk.finde(o.schrank) : nullptr) { auto& ar = schrankArt(c->ort); int nr = -1; for (size_t i = 0; i < gpu->behaelter.size(); i++) if (!strcmp(gpu->behaelter[i].mdl, ar.mdl)) nr = (int)i;
                if (nr >= 0) st1.push_back({ nr, (float)c->p.x, (float)c->p.y, (float)c->p.z, c->gier - ar.vorn, (o.fund ? F::gelb : o.n ? F::muell : 0xB9C2C4u) | 1u << 26 }); }
            modellBild(q, *k, (float)cz, kam, st1);
        }
        else if (drei) raum3d(q, *k, (float)cz, kam);
        else {
            auto o = P({ 0, 0, 0 }); D2D1_MATRIX_3X2_F alt; rt_->GetTransform(&alt);
            rt_->SetTransform(D2D1::Matrix3x2F(zoom, 0, 0, zoom, o.x, o.y) * *D2D1::Matrix3x2F::ReinterpretBaseType(&alt));
            rt_->SetAntialiasMode(D2D1_ANTIALIAS_MODE_ALIASED); // sonst helle Naehte zwischen den Bodenplatten
            for (auto& f : flaechen_) rt_->FillGeometry(f.g.Get(), p(zonenFarbe(f.zone), f.nah ? 1 : .28f));
            if (float kr = momentKraft(); kr > 0 && moment.pos) {
                const Ort3 m = *moment.pos; const int rz = k->raum(m); const float bo = k->bodenUnter(m), weit = k->grosserRaum(rz) ? 1000.f : 1e9f;
                ComPtr<ID2D1PathGeometry> g; ComPtr<ID2D1GeometrySink> si; d2_->CreatePathGeometry(&g);
                if (g && SUCCEEDED(g->Open(&si))) {
                    si->SetFillMode(D2D1_FILL_MODE_WINDING);
                    for (auto& bo2 : k->boden) if (std::abs(bo2.z - bo) < 260 && weg(bo2.m, m) < weit && imRaum(*k, m, rz, { bo2.m.x, bo2.m.y, bo2.m.z + 40 })) { si->BeginFigure({ bo2.e[0].first, -bo2.e[0].second }, D2D1_FIGURE_BEGIN_FILLED); for (size_t i = 1; i < bo2.e.size(); i++) si->AddLine({ bo2.e[i].first, -bo2.e[i].second }); si->EndFigure(D2D1_FIGURE_END_CLOSED); }
                    si->Close(); rt_->FillGeometry(g.Get(), p(F::gelb, kr * .85f));
                }
            }
            rt_->SetAntialiasMode(D2D1_ANTIALIAS_MODE_PER_PRIMITIVE); rt_->SetTransform(alt);
        }
        if (opt.schilder && !gang && !klein()) for (auto& f : flaechen_) if (f.nah && !f.zone.empty() && !(kz && *kz == f.zone) && f.sf * zoom * zoom > 500) {
            const auto n = f.zone; auto o = P(f.schild); const float bw = breite(n, 12, true) + 20; const R4 c{ o.x - bw / 2, o.y - 12, bw, 24 }; if (trifft(c, zoneR_) || trifft(c, zuletztR_) || trifft(c, zielR_) || c.x < q.x + 6 || c.x + bw > q.x + q.w - 6 || (c.y < 64 && c.x + bw > q.x + q.w - 190)) continue;
            rund(c, 12, F::flaeche, .88f); ring(c, 12, F::ueber, .10f); text(n, c, 12, F::text, M_, true);
        }
        if (opt.linie) maleWeg(P, *k, fuss);
        if (da) maleZiel(P, *k, fuss);
        const Punkt* zeig = nullptr;
        for (auto& o : pk) {
            if (gang && weg(o.p, { gx, gy, gz }) > 1300) continue; auto w = P({ o.p.x, o.p.y, o.p.z - 64 }); if (drei || gang) w.y -= 20; float x = w.x, y = w.y, g = (o.n ? 5 + std::min(5.f, std::sqrt((float)o.n)) : 4) * opt.punkt / 100; if (!o.fund && o.n && !opt.muell) continue; if (!o.n && !gang && zoom < .06f) continue; bool nah = std::abs(o.boden - fuss) <= 110;
            if (x < q.x - 12 || x > q.x + q.w + 12 || y < q.y - 12 || y > q.y + q.h + 12) continue;
            if (drei || gang) strich(x, y + 20, x, y, F::text, 1.5f);
            rt_->FillEllipse({ { x, y }, g + 2, g + 2 }, p(F::grund, nah ? 1 : .5f)); if (o.n) rt_->FillEllipse({ { x, y }, g, g }, p(o.fund ? F::gelb : F::muell, nah ? 1 : .4f)); else rt_->DrawEllipse({ { x, y }, g, g }, p(F::text, nah ? .9f : .35f), 1.5f);
            if (aufKarte(q) && std::hypot(mx - x, my - y) < g + 4) zeig = &o;
            if (o.n && o.id && y > q.y && y < q.y + q.h) { knopf({ x - g - 3, y - g - 3, 2 * g + 6, 2 * g + 6 }, [this, id = o.id] { zeigeSuche(id); }); knopf_.back().punkt = true; }
        }
        if (da && !(gang && weg(*hier, { gx, gy, gz }) > 3000)) { auto w = P({ hier->x, hier->y, k->bodenUnter(*hier) }); if (drei) w.y -= 26; float x = w.x, y = w.y; if (drei) strich(x, y + 26, x, y, F::text, 2); rt_->FillEllipse({ { x, y }, 8, 8 }, p(F::grund)); rt_->FillEllipse({ { x, y }, 5.5f, 5.5f }, p(F::text)); rt_->DrawEllipse({ { x, y }, 11, 11 }, p(F::text), 1.5f); }
        maleOrte(P, *k, fuss, q); if (neuP) neuS_ = P(*neuP); maleKollegen(P, *k, fuss); if (da) maleZielMarke(P, *k, fuss, q);
        if (klein()) { rt_->PopAxisAlignedClip(); return; }
        if (!gang) fundSchild(P, *k, a);
        const bool maus = aufKarte(a); if (maus && voll3) {
            const std::wstring h = gang ? L"Ziehen: umsehen.  WASD: laufen.  Q und E: runter und hoch.  Esc: zurück" : drei ? L"Ziehen: bewegen.  Rechts ziehen: drehen.  Mausrad: Zoom.  Doppelklick: hineingehen.  Rechtsklick: Ort merken" : L"Ziehen: bewegen.  Mausrad: Zoom.  Doppelklick: hineingehen"; const float w = breite(h, 12) + 24; const R4 c{ a.x + a.w - 20 - w, H - 46, w, 26 };
            if (!trifft({ c.x - 12, c.y, c.w + 24, c.h }, zuletztR_) && !korrDa()) { glas(c, 13); text(h, c, 12, F::matt, M_); }
        }
        if (zeig) {
            auto c = chance(zeig->fund, zeig->n); std::wstring t1 = zeig->ort + (zeig->zone.empty() || zeig->zone == L"?" ? L"" : L", " + zeig->zone);
            std::wstring t2 = z(zeig->fund) + (zeig->fund == 1 ? L" Fund bei " : L" Funde bei ") + z(zeig->n) + (zeig->n == 1 ? L" Suche" : L" Suchen") + (zeig->n >= 5 ? L", also " + prozent(c.p) : L"");
            if (!zeig->n) t2 = L"noch nicht durchsucht";
            const float bw = 30 + std::max(breite(t1, 14, true), breite(t2, 12)); tip_ = { { std::clamp(mx + 14, q.x + 6, std::max(q.x + 6, q.x + q.w - bw - 6)), std::clamp(my + 14, q.y + 6, q.y + q.h - 56), bw, 50 }, t1, t2 };
        }
        rt_->PopAxisAlignedClip();
        // Knoepfe zur Karte: nur, wenn die Maus im Fenster ist. Beim Spielen bleibt das Bild frei.
        if (!maus) return;
        struct K { int art; const wchar_t* n; std::function<void()> f; }; std::vector<K> ks;
        if (gang) { ks.push_back({ 7, L"Zurück nach oben", [this] { verlasse(); } }); if (da) ks.push_back({ 5, L"Zu mir", [this] { zuMir(); } }); }
        else {
            ks.push_back({ 0, drei ? L"2D" : L"3D", [this] { drei = !drei; } });
            if (voll3) ks.push_back({ 6, L"Hineingehen", [this, da] { betrete(da && !hand && folgeWem.empty() ? Ort3{ hier->x, hier->y, eigenHoehe_ } : Ort3{ cx, cy, cz }); } });
            ks.push_back({ 1, L"Näher", [this] { zoom = std::min(2.5f, zoom * 1.3f); } }); ks.push_back({ 2, L"Weiter weg", [this] { zoom = std::max(.02f, zoom / 1.3f); } });
            auto e1 = k->ebene(cx, cy, fuss, 1), e2 = k->ebene(cx, cy, fuss, -1); auto nimm = [this, eigen](float z1) { return [this, eigen, z1] { ebeneHand = z1; ebeneBei = eigen; if (std::abs(z1 - eigen) < 60) ebeneHand.reset(); }; };
            std::function<void()> h1, h2; if (e1) h1 = nimm(*e1); if (e2) h2 = nimm(*e2); ks.push_back({ 3, L"Ebene hoch", h1 }); ks.push_back({ 4, L"Ebene runter", h2 }); // was gerade nicht geht, bleibt grau stehen, damit kein Knopf unter der Maus wegrutscht
            std::function<void()> h3; if (hand || ebeneHand || !folgeWem.empty()) h3 = [this] { zuMir(); }; ks.push_back({ 5, L"Zu mir", h3 });
        }
        const R4 lei{ a.x + a.w - 64, H / 2 - (ks.size() * 42 + 8) / 2.f, 44, ks.size() * 42 + 8.f }; glas(lei, 14); decke(lei); float ky1 = lei.y + 4; static const UINT sy[] = { 0, 0xE710, 0xE738, 0xE70E, 0xE70D, 0xE81D, 0xE805, 0xE72B };
        for (auto& e : ks) {
            const R4 c{ lei.x + 3, ky1 + 2, 38, 38 }; ky1 += 42; const bool d = e.f && drauf(c); if (d) rund(c, 10, F::ueber, .08f); if (e.art) symbol(sy[e.art], c, 16, e.f ? F::text : F::linie); else text(e.n, c, 14, F::text, M_, true);
            if (d) pille(lei.x - 8, c.y + 5, e.art ? e.n : drei ? L"Von oben zeigen" : L"In 3D zeigen", F::text, 0, true); if (e.f) knopf(c, e.f);
        }
    }
    template <class G> void maleWeg(G& P, const Karte& k, float fuss) {
        if (auto* w = weg1(wegWahl)) { UINT f = F::text; for (auto& [id, q] : kollegen) for (auto& v : q.wege) if (&v == w) { if (q.da && q.nimmtAuf && w == &q.wege.back()) return; f = farbeVon(id); } maleSpur(P, k, fuss, *w, f, true); }
    }
    template <class G> void maleSpur(G& P, const Karte& k, float fuss, const Weg& w0, UINT farbe, bool schilder) {
        const Weg* w = &w0; if (w->karte != k.name || w->p.empty()) return; const bool raeumlich = drei || gang; const Ort3 auge{ gx, gy, gz };
        auto o = [&](const Ort3& q) { return P({ q.x, q.y, q.z - 60 }); }; auto gut = [](D2D1_POINT_2F q) { return q.x > -900 && q.x < 9000 && q.y > -900 && q.y < 9000; };
        ComPtr<ID2D1PathGeometry> g[4]; ComPtr<ID2D1GeometrySink> si[4]; for (int i = 0; i < 4; i++) { d2_->CreatePathGeometry(&g[i]); if (!g[i] || FAILED(g[i]->Open(&si[i]))) return; }
        int offen = -1; auto zu = [&] { if (offen >= 0) si[offen]->EndFigure(D2D1_FIGURE_END_OPEN); offen = -1; };
        for (size_t i = 1; i < w->p.size(); i++) { // vier Arten: diese Ebene oder eine andere, wach oder nicht
            auto &a = w->p[i - 1], &b = w->p[i]; if (w->bruch(i) || b.l == Leben::Tot || (gang && weg(b.p, auge) > 1600)) { zu(); continue; } auto p1 = o(a.p), p2 = o(b.p); if (!gut(p1) || !gut(p2)) { zu(); continue; }
            const int art = (gang || std::abs(b.p.z - 64 - fuss) <= 130 ? 0 : 2) + (a.l != Leben::Wach && b.l != Leben::Wach); if (art != offen) { zu(); si[art]->BeginFigure(p1, D2D1_FIGURE_BEGIN_HOLLOW); offen = art; } si[art]->AddLine(p2);
        }
        zu(); for (auto& q : si) q->Close(); ComPtr<ID2D1StrokeStyle> rund, strich1; const float muster[] = { 1.2f, 1.6f };
        d2_->CreateStrokeStyle(D2D1::StrokeStyleProperties(D2D1_CAP_STYLE_ROUND, D2D1_CAP_STYLE_ROUND, D2D1_CAP_STYLE_ROUND, D2D1_LINE_JOIN_ROUND), nullptr, 0, &rund); d2_->CreateStrokeStyle(D2D1::StrokeStyleProperties(D2D1_CAP_STYLE_FLAT, D2D1_CAP_STYLE_FLAT, D2D1_CAP_STYLE_FLAT, D2D1_LINE_JOIN_ROUND, 10, D2D1_DASH_STYLE_CUSTOM), muster, 2, &strich1);
        for (int i : { 3, 2, 1, 0 }) { const float al = i > 1 ? .3f : 1; rt_->DrawGeometry(g[i].Get(), p(F::grund, al * .75f), 6, rund.Get()); rt_->DrawGeometry(g[i].Get(), p(i & 1 ? F::rot : farbe, al), 3, i & 1 ? strich1.Get() : rund.Get()); }
        if (!schilder) return; auto schild = [&](const Ort3& q, const std::wstring& t, UINT f) { if (gang && weg(q, auge) > 1600) return; auto c = o(q); if (!gut(c)) return; const bool nah = gang || std::abs(q.z - 64 - fuss) <= 130; const float al = nah ? 1 : .45f, b = breite(t, 12, true) + 18; const float y = c.y - (raeumlich ? 34 : 26);
            strich(c.x, c.y, c.x, y + 20, F::text, 1.5f); rt_->FillEllipse({ c, 5, 5 }, p(F::grund, al)); rt_->FillEllipse({ c, 3.5f, 3.5f }, p(f, al)); rt_->FillRoundedRectangle({ r({ c.x - b / 2, y, b, 21 }), 10.5f, 10.5f }, p(F::flaeche, al * .95f)); text(t, { c.x - b / 2 + 9, y, b, 21 }, 12, f == F::rot ? F::rot : F::text, L_, true); };
        schild(w->p[0].p, L"Start", F::text); const auto er = w->ereignisse(); const bool deckt = !er.empty() && Weg::fern(w->p[er.back().i].p, w->p.back().p) < 200; for (auto& e : er) schild(w->p[e.i].p, std::wstring(lebenText(e.l)) + (e.l == Leben::Tot || e.dauer < 1000 ? L"" : L" " + dauer(e.dauer / 1000)), F::rot); if (!(nimmtAuf && !wege.empty() && w->start == wege.back().start) && w->p.size() > 1 && !deckt) schild(w->p.back().p, L"Ende", F::text);
    }
    // Neuer Fund: eine Tafel neben dem leuchtenden Raum, mit einer Linie zur Fundstelle.
    template <class G> void fundSchild(G& P, const Karte& k, const R4& a) {
        const float kr = momentKraft(); auto* s = kr > 0 ? buch.finde(moment.id) : nullptr; if (!s || s->erg != Erg::Fund) return; const float li = a.x + 20, re = a.x + a.w - 74;
        const std::wstring n = s->item.empty() ? L"Fund" : s->item, u = gross(ausDem(s->ort)) + (s->zone.empty() || s->zone == L"?" ? L"" : L", " + s->zone), o1t = buch.waffen.count(s->item) ? L"Waffe gefunden" : L"Gefunden"; const int g = passend1(n, 28, 17, 330);
        const float h = 100, bw = 78 + max3(breite(n, g, true), breite(u, 14), breite(o1t, 12, true)) + 26, yo = std::max(175.f, zielR_.y + zielR_.h + 10), yu = std::max(yo + 1, H - 226 - h);
        D2D1_POINT_2F w{ a.x + a.w * .5f, H * .5f + 60 }; bool punkt = false; if (moment.pos) { auto o = P({ moment.pos->x, moment.pos->y, k.bodenUnter(*moment.pos) }); if (o.x > a.x + 20 && o.x < a.x + a.w - 20 && o.y > 20 && o.y < H - 20) { w = o; punkt = true; } }
        // neben dem Raum, nicht darauf: rechts daneben, sonst links, sonst darueber
        float y = std::clamp(w.y - h - 10, yo, yu), l1 = w.x, r1 = w.x, o1 = w.y, u1 = w.y;
        if (punkt) {
            const Ort3 m = *moment.pos; const int rz = k.raum(m); const float bo = k.bodenUnter(m), weit = k.grosserRaum(rz) ? 900.f : 1e9f;
            for (auto& f : k.boden) if (std::abs(f.z - bo) < 260 && weg(f.m, m) < weit && imRaum(k, m, rz, { f.m.x, f.m.y, f.m.z + 40 })) {
                float c0 = 1e9f, c = -1e9f, d = 1e9f, u2 = -1e9f; for (auto& q : f.e) { auto o = P({ q.first, q.second, f.z }); c0 = std::min(c0, o.x); c = std::max(c, o.x); d = std::min(d, o.y); u2 = std::max(u2, o.y); }
                if (c < a.x || c0 > a.x + a.w) continue; o1 = std::min(o1, d); u1 = std::max(u1, u2); if (d < y + h + 6 && u2 > y - 6) { l1 = std::min(l1, c0); r1 = std::max(r1, c); }
            }
        }
        float x; if (!punkt) { x = w.x - bw / 2; y = std::clamp(H * .5f - h, yo, yu); } else if (std::max(r1, w.x + 26) + 22 + bw <= re) x = std::max(r1, w.x + 26) + 22; else if (std::min(l1, w.x - 26) - 22 - bw >= li) x = std::min(l1, w.x - 26) - 22 - bw; else { x = std::clamp(w.x - bw / 2, li, std::max(li, re - bw)); y = o1 - h - 24 >= yo ? o1 - h - 24 : std::min(u1 + 24, yu); }
        const float t = (float)std::clamp((uhr() - moment.t) / .45, 0., 1.), t1 = std::min(1.f, t * 2.5f), t2 = 1 - (1 - t) * (1 - t), al = kr * t2; const R4 q{ x, y + (1 - t2) * 14, bw, h };
        if (punkt) {
            const bool drueber = w.x > x && w.x < x + bw; const float zy = drueber ? (w.y > y ? q.y + h : q.y) : std::clamp(w.y, q.y + 20, q.y + h - 20), zx = drueber ? w.x : w.x < x ? x : x + bw;
            rt_->DrawLine(w, { w.x, w.y + (zy - w.y) * t1 }, p(F::gelb, kr), 2); if (!drueber) rt_->DrawLine({ w.x, zy }, { w.x + (zx - w.x) * t2, zy }, p(F::gelb, kr), 2); rt_->FillEllipse({ w, 8, 8 }, p(F::grund, kr)); rt_->FillEllipse({ w, 5.5f, 5.5f }, p(F::gelb, kr));
        }
        glas(q, 14, al); symbol(0xE735, { q.x + 16, q.y, 44, h }, 28, F::akz, al);
        const float tx = q.x + 76, tb = bw - 84; schrift({ tx, q.y + 13, tb, 18 }, o1t, 12, F::akz, al, false); schrift({ tx, q.y + 30, tb, 40 }, n, g, F::text, al, false); rt_->DrawText(T(u).c_str(), (UINT32)T(u).size(), fmt(14, false, false), r({ tx, q.y + 70, tb, 20 }), p(F::matt, al));
    }
    void schrift(const R4& a, const std::wstring& s, int g, UINT f, float al, bool schmal) { const std::wstring& t = T(s); rt_->DrawText(t.c_str(), (UINT32)t.size(), fmt(g, true, schmal), r(a), p(f, al)); }
