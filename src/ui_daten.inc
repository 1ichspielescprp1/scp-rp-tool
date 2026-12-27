    // Seiten "Items", "Zonen" und "Suchen". Wird in die Klasse App eingebunden.
    decltype(Suche::id) eintragVor_{};
    // Ort und Zone waehlen, als Menue zum Aufklappen. Rueckgabe: y darunter.
    float filterReihe(float x, float y) {
        std::map<std::wstring, std::pair<int, int>> m; int n = 0, fu = 0;
        alle().jede([&](const Suche& s) { if (!filterZone.empty() && s.zone != filterZone) return; auto& e = m[s.ort]; if (s.erg != Erg::Unklar) { e.second++; n++; if (s.erg == Erg::Fund) { e.first++; fu++; } } });
        std::vector<std::pair<std::wstring, std::pair<int, int>>> v(m.begin(), m.end()); std::stable_sort(v.begin(), v.end(), [](auto& x, auto& y) { return x.second.second > y.second.second; });
        v.insert(v.begin(), { L"", { fu, n } }); if (!filter.empty() && !m.count(filter)) v.push_back({ filter, { 0, 0 } }); std::vector<Punkt1> o; std::vector<std::wstring> on; int ow = 0;
        for (auto& [name, e] : v) { if (name == filter) ow = (int)o.size(); on.push_back(name); o.push_back({ name.empty() ? L"Alle Orte" : name, z(e.second) + (e.second == 1 ? L" Suche" : L" Suchen") + (e.second ? L", " + prozent((double)e.first / e.second) + L" Fund" : L"") }); }
        x += wahlknopf(x, y, L"ort", L"Ort", std::move(o), ow, [this, on](int i) { filter = on[i]; rollItems = 0; }) + 8;
        auto zn = zonenAlle(); zn.insert(zn.begin(), L""); if (!filterZone.empty() && std::find(zn.begin(), zn.end(), filterZone) == zn.end()) zn.push_back(filterZone); std::vector<Punkt1> zo; int zw = 0; for (auto& q : zn) { if (q == filterZone) zw = (int)zo.size(); zo.push_back({ q.empty() ? L"Alle Zonen" : q, L"" }); }
        x += wahlknopf(x, y, L"zone", L"Zone", std::move(zo), zw, [this, zn](int i) { filterZone = zn[i]; rollItems = 0; }) + 8;
        if (!filter.empty() || !filterZone.empty()) { const std::wstring t = L"Zurücksetzen"; const R4 q{ x, y, breite(t, 14) + 24, S::hoch }; if (drauf(q)) rund(q, S::knopf, F::ueber, .05f); text(t, q, 14, F::akz, M_); knopf(q, [this] { filter.clear(); filterZone.clear(); rollItems = 0; }); }
        return y + S::hoch;
    }

    struct Balken { std::wstring name, unter; int k, n; std::wstring rechts; };
    // Waagerechte Balken mit 95-%-Strich. Gibt zurueck, wo es darunter weitergeht.
    float balken(float x, float y, float b, float unten, const std::vector<Balken>& v) {
        const float sName = std::max(130.f, b * .25f), sZahl = 62, sR = 92, zh = 40; double hoch = .05; for (auto& i : v) hoch = std::max(hoch, chance(i.k, i.n).hi);
        const double takt = hoch <= .1 ? .02 : hoch <= .25 ? .05 : hoch <= .5 ? .1 : .25; hoch = std::min(1.0, std::ceil(hoch / takt - 1e-9) * takt);
        const float gx = x + sName, gb = b - sName - sZahl - sR - 10; const R4 sicht{ x - 8, y, b + 21, std::max(zh, std::min(unten - y - 22, v.size() * zh)) }; const bool eng = gb * takt / hoch < 40; int nr = 0; // wenig Platz: nur jede zweite Zahl
        for (double t = 0; t <= hoch + 1e-9; t += takt) { const float tx = gx + (float)(t / hoch) * gb; strich(tx, sicht.y, tx, sicht.y + sicht.h, F::linie, 1); if (!eng || nr++ % 2 == 0) text(z((int)std::lround(t * 100)) + L" %", { tx - 30, sicht.y + sicht.h + 2, 60, 18 }, 12, F::matt, M_); }
        auto ro = rollAuf(sicht, rollItems); float iy = sicht.y - rollItems;
        for (auto& i : v) {
            const R4 q{ sicht.x, iy, b + 14, zh }; iy += zh; if (q.y > sicht.y + sicht.h || q.y + zh < sicht.y) continue; const bool da = drauf(q) && drauf(sicht); if (da) rund(q, S::knopf, F::ueber, .04f);
            if (i.unter.empty()) text(i.name, { x, q.y, sName - 12, zh }, 14, F::text); else { text(i.name, { x, q.y + 2, sName - 12, 19 }, 14, F::text); text(i.unter, { x, q.y + 20, sName - 12, 17 }, 12, F::matt); }
            const auto c = chance(i.k, i.n); const float w1 = (float)(c.p / hoch) * gb, lo = gx + (float)(c.lo / hoch) * gb, hi = gx + (float)(c.hi / hoch) * gb, m = q.y + zh / 2, ende = gx + w1;
            if (w1 > .5f) { rund({ gx, m - 5, w1, 10 }, std::min(4.f, w1 / 2), F::gelb); voll({ gx, m - 5, std::min(4.f, w1 / 2), 10 }, F::gelb); } // links gerade, rechts rund
            strich(lo, m, ende, m, F::dunkel, 1.5f); if (c.lo > 0) strich(lo, m - 4, lo, m + 4, F::dunkel, 1.5f); strich(ende, m, hi, m, F::matt, 1.5f); strich(hi, m - 4, hi, m + 4, F::matt, 1.5f); // auf dem Balken in dessen Schriftfarbe, daneben in der normalen
            text(prozent(c.p), { x + b - sR - sZahl, q.y, sZahl, zh }, 14, F::text, R_, true); text(da ? z(i.k) + L" von " + z(i.n) : i.rechts, { x + b - sR, q.y, sR, zh }, 12, F::matt, R_);
        }
        rollZu(ro, iy); return sicht.y + sicht.h + 22;
    }
    // Die Tafel oben: Chance auf einen Fund, geteilter Balken, die drei Ergebnisse. Rueckgabe: y darunter.
    float ueberblick(float x, float y, float b, const Auswertung& w) {
        const R4 q{ x, y, b, 156 }; tafel(q); const float ix = x + 20, ib = b - 40; const std::wstring pr = w.n ? prozent((double)w.fund / w.n) : L"–"; const float pb = breite(pr, 38, true) + 6;
        text(pr, { ix, y + 14, pb, 50 }, 38, F::text, L_, true); text(L"Chance auf einen Fund", { ix + pb + 8, y + 18, ib - pb - 8, 22 }, 14, F::text, L_, true); text(z(w.n) + (w.n == 1 ? L" Suche gezählt" : L" Suchen gezählt") + (w.unklar ? L", " + z(w.unklar) + L" ohne Ergebnis" : L"") + mitWem(), { ix + pb + 8, y + 39, ib - pb - 8, 20 }, 14, F::matt); y += 78;
        struct T { const wchar_t* n; int k; UINT f; } teile[] = { { L"Fund", w.fund, F::gelb }, { L"Nur Müll", w.muell, F::muell }, { L"Nichts", w.nichts, F::nichts } };
        if (w.n) imRund({ ix, y, ib, 8 }, 4, [&] { float px = ix; int da = 0; for (auto& t : teile) da += t.k > 0; const float platz = ib - 2.f * (da - 1); for (auto& t : teile) if (t.k) { const float bw = platz * t.k / w.n; voll({ px, y, bw, 8 }, t.f); px += bw + 2; } }); else rund({ ix, y, ib, 8 }, 4, F::hoch);
        y += 22;
        for (int i = 0; i < 3; i++) {
            auto& t = teile[i]; const float c = ix + i * ib / 3, cb = ib / 3 - 6; const auto s = chance(t.k, w.n); rt_->FillEllipse({ { c + 5, y + 9 }, 4, 4 }, p(t.f)); text(t.n, { c + 16, y, cb - 16, 18 }, 12, F::matt);
            const std::wstring pz = w.n ? prozent(s.p) : L"–"; const float zb = breite(pz, 17, true); text(pz, { c + 16, y + 18, zb + 4, 24 }, 17, F::text, L_, true); text(z(t.k) + L" von " + z(w.n), { c + 16 + zb + 8, y + 20, std::max(1.f, cb - 24 - zb), 22 }, 12, F::matt);
        }
        return q.y + q.h + S::abstand;
    }
    void datenSeite(const R4& a) {
        const bool zonen = ansicht == Ansicht::Zonen; chancenKopf(a, zonen ? 1 : 0); const float x0 = a.x + randS, W = std::min(S::inhalt, a.w - 2 * randS), unten = H - 24;
        if (alle().leer()) { leer({ x0, kopfS, a.w - 2 * randS, unten - kopfS }, 0xE9D2, L"Noch keine Suche im Buch", L"Lass das SCP-RP-Tool offen und durchsuch im Spiel einen Mülleimer, bis der Balken voll ist. Schau danach noch kurz auf den Mülleimer. Die Suche erscheint dann von selbst hier."); return; }
        const auto w = werteAus(alle(), filter, filterZone, waffenAlle()); float y = filterReihe(x0, kopfS) + 16; y = ueberblick(x0, y, W, w); R4 t{ x0, y, W, unten - y }; const float x = x0 + 20, b = W - 40; y += 12;
        std::vector<Balken> v; auto fuss = [&](const std::wstring& s, float inhalt) { const float h = hoehe(s, 12, b); t.h = std::min(t.h, inhalt + 8 + h + 14); tafel(t); const float fy = t.y + t.h - 14 - h; umbruch(s, x, fy, b, 12, F::matt); return fy - 8; };
        if (!zonen) {
            auto dazu = [&](std::wstring n, std::wstring u, int k) { v.push_back({ n, u, k, w.n, z(suchenBis90((double)k / w.n)) + L" Suchen" }); }; const auto wa = waffenAlle();
            if (w.waffen) dazu(L"Irgendeine Waffe", L"alle Waffen zusammen", w.waffen); for (auto& i : w.items) dazu(i.name, wa.count(i.name) ? L"Waffe" : L"", i.k);
            const auto such = norm(trim(eingabe[10])); const size_t alle1 = v.size(); if (such != suchVor2_) { suchVor2_ = such; rollItems = 0; } if (!such.empty()) std::erase_if(v, [&](auto& i) { return norm(i.name).find(such) == std::wstring::npos && norm(T(i.name)).find(such) == std::wstring::npos; });
            const auto titel = [&] { text(L"Gefundene Items", { x, y, b - 130, 32 }, 17, F::text, L_, true); if (alle1 > 10 || !such.empty()) feld({ x + b - 130 - 12 - 220, y, 220, S::hoch }, 10, L"Item suchen"); if (!v.empty()) text(L"Fast sicher nach", { x + b - 130, y, 130, 32 }, 12, F::matt, R_); y += 38; };
            if (v.empty() && alle1) { tafel(t); titel(); leer({ t.x, y, t.w, t.y + t.h - y - 10 }, 0xE721, L"Nichts gefunden", L""); return; }
            if (v.empty()) { t.h = std::min(t.h, 260.f); tafel(t); titel(); leer({ t.x, y, t.w, t.y + t.h - y - 10 }, 0xE7B8, w.unbenannt ? L"Noch ohne Namen" : L"Noch kein Item", w.unbenannt ? L"Die Funde haben noch keinen Namen. Unter „Verlauf“ kannst du sie eintragen." : L"Hier hast du noch kein Item gefunden."); return; }
            std::wstring h = w.unbenannt ? z(w.unbenannt) + (w.unbenannt == 1 ? L" Fund hat noch keinen Namen. " : L" Funde haben noch keinen Namen. ") : L""; if (w.n < 50) h += L"Erst " + z(w.n) + (w.n == 1 ? L" Suche" : L" Suchen") + L", die Werte können noch stark springen. ";
            const float u1 = fuss(h + L"Dünner Strich: So weit kann die Chance noch danebenliegen. Mehr Suchen machen ihn kürzer.", 12 + 38 + alle1 * 40.f + 26); titel(); balken(x, y, b, u1, v); return;
        }
        int ohne = 0; alle().jede([&](const Suche& s) { ohne += (filter.empty() || s.ort == filter) && (s.zone.empty() || s.ohneZone()); }); const auto quellen = alle(); const auto wa = waffenAlle();
        for (auto& zo : zonenAlle()) { auto q = werteAus(quellen, filter, zo, wa); if (q.n) v.push_back({ zo, zo == L"Schießstand" ? L"Raum in der LCZ" : zo == L"Red Room" ? L"Raum beim D-Trakt" : L"", nurWaffen ? q.waffen : q.fund, q.n, z(q.n) + (q.n == 1 ? L" Suche" : L" Suchen") }); }
        std::stable_sort(v.begin(), v.end(), [](auto& p, auto& q) { return (double)p.k / p.n > (double)q.k / q.n; });
        std::wstring u, was = nurWaffen ? L"eine Waffe" : L"etwas"; if (v.size() < 2) u = L"Für den Vergleich brauchst du Suchen in mindestens zwei Zonen."; else if (!v[0].k) u = L"Bisher hast du in keiner Zone " + was + L" gefunden.";
        else if (sicherHoeher(v[0].k, v[0].n, v[1].k, v[1].n)) u = v[0].name + L" ist sehr wahrscheinlich besser als " + v[1].name + L". So ein Unterschied ist selten nur Zufall."; else u = v[0].name + L" liegt vorne, das kann aber noch Zufall sein. Am wenigsten Daten hast du bei: " + (v[0].n < v[1].n ? v[0].name : v[1].name) + L".";
        const float uh = hoehe(u, 14, b), fy = fuss((ohne ? z(ohne) + (ohne == 1 ? L" Suche hat keine Zone und fehlt hier. " : L" Suchen haben keine Zone und fehlen hier. ") : L"") + std::wstring(filter.empty() ? L"Wähle oben einen Ort, um nur diesen zu vergleichen." : L"Verglichen wird nur: " + filter + L"."), 12 + 44 + (v.empty() ? 0 : v.size() * 40.f + 30) + uh + 14);
        text(L"Zonen im Vergleich", { x, y, b - 184, 32 }, 17, F::text, L_, true); reihe(x + b - 176, y, 176, { L"Fund", L"Waffe" }, nurWaffen, [this](int i) { nurWaffen = i == 1; rollItems = 0; }); y += 44;
        if (!v.empty()) y = balken(x, y, b, fy - uh - 12, v) + 8; umbruch(u, x, y, b, 14, F::text);
    }

    // ---- Verlauf: links die offene Frage oder der gewaehlte Eintrag, rechts alle Suchen ----
    float eintrag(float x, float y, float b, Suche* s, int offen) {
        const bool frage = s->offen(), nurZone = frage && !s->ohneErgebnis(); const std::wstring of = offen > 1 ? z(offen) + L" offen" : L""; const float ob = of.empty() ? 0 : breite(of, 12, true) + 20;
        text(nurZone ? L"Welche Zone ist das?" : s->erg == Erg::Fund && frage ? L"Was lag da?" : frage ? L"Was kam raus?" : L"Eintrag ändern", { x, y, b - ob, 26 }, 17, F::text, L_, true); if (ob) text(of, { x + b - ob, y + 2, ob, 22 }, 12, F::akz, R_, true); y += 27;
        text(s->ort + (s->zone.empty() || s->ohneZone() ? L"" : L" in " + s->zone) + L", " + Buch::zeitText(s->id, false), { x, y, b, 18 }, 12, F::matt); y += 28;
        if (auto* c = film(s->id)) { const R4 q{ x, y, b, b * 9 / 16 }; y = clipFeld(x, y, b, s->id, *c); std::error_code e; if (std::filesystem::exists(buch.bild(s->id), e)) { knopf(q, [this, id = s->id] { oeffneLupe(id); }); lupenZeichen(q); } } else if (auto* f = s->erg == Erg::Fund || frage ? foto(s->id) : nullptr) { const R4 q{ x, y, b, b * 9 / 16 }; bildRund(f, q, 8); ring(q, 8, F::linie); knopf(q, [this, id = s->id] { oeffneLupe(id); }); lupenZeichen(q); y += q.h + 14; }
        if (s->erg == Erg::Fund && karotten.frisch == s->id && karotten.gut(s->id, s->item)) y = karottenTafel(x, y, b, *s); else if (s->erg == Erg::Fund && karotten.offen(s->id, s->item)) y = karottenFrage(x, y, b, *s);
        if (frage && s->ohneErgebnis() && lokalFragt.count(s->id)) y += umbruch(s->erg == Erg::Fund ? L"Die KI sieht sich den Fund gerade an." : L"Die KI sieht sich das Video gerade an.", x, y, b, 12, F::matt) + 10;
        else if (frage && s->ohneErgebnis() && lokalKi.da() && nochmalZahl(s->id)) { // die KI hat es nicht erkannt: noch einmal schauen lassen
            const auto no = nochmal_.find(s->id); const bool war = no != nochmal_.end(), geht = nochmalGeht(s->id);
            if (war && !no->second.liest.empty()) { const auto n = no->second.liest; const float wb = breite(L"Stimmt", 14, true) + 28; text(L"Die KI liest: " + n, { x, y, b - wb - 8, 32 }, 14, F::text); taster({ x + b - wb, y, wb, 32 }, L"Stimmt", F::gelb, F::dunkel, [this, n] { karotten.genannt(wahl, gross(trim(n))); setze(Erg::Fund, n, false); }); y += 40; }
            else if (const auto f = lokalKi.fehler(); !f.empty()) y += umbruch(f, x, y, b, 12, F::matt) + 8;
            else if (war) y += umbruch(geht ? L"Die KI hat nichts Sicheres erkannt. Es gibt noch mehr Bilder im Video." : L"Die KI hat alle Bilder gesehen und nichts Sicheres erkannt. Trag es unten ein.", x, y, b, 12, F::matt) + 8;
            if (geht) { taster({ x, y, b, 32 }, war ? L"Weitere Bilder ansehen lassen" : L"KI noch mal schauen lassen", F::hoch, F::text, [this, id = s->id] { lokalNochmal(id); }); y += 44; }
        }
        else if (frage && s->erg == Erg::Fund && opt.lokal && !lokalKi.da()) { const auto st1 = lokalKi.stand(); const bool l1 = st1 == lokal::Stand::Laedt || st1 == lokal::Stand::Packt; taster({ x, y, b, 32 }, l1 ? lokalStand() : L"Automatisch erkennen lassen", F::hoch, F::text, [this, l1] { if (!l1) { einstTeil = 5; geheZu(Ansicht::Einst); } }); y += 44; }
        if (!nurZone) y = reihe(x, y, b, { L"Fund", L"Nur Müll", L"Nichts" }, s->erg == Erg::Fund ? 0 : s->erg == Erg::Muell ? 1 : s->erg == Erg::Nichts ? 2 : -1, [this](int i) { if (!i) { if (trim(eingabe[1]).empty()) setze(Erg::Fund, L"", false); else nimmItem(false); fokus = 1; } else setze(i == 1 ? Erg::Muell : Erg::Nichts, L"", true); }) + 14;
        if (!nurZone && s->erg == Erg::Fund) { // haeufige Items als Schnellwahl, zuerst die von diesem Ort
            y = gruppe(x - 2, y, b, L"Item"); std::map<std::wstring, int> h; alle().jede([&](const Suche& q) { if (!q.item.empty()) h[q.item] += q.ort == s->ort ? 1000 : 1; }); std::vector<std::pair<int, std::wstring>> v; for (auto& [n, c] : h) v.push_back({ -c, n }); std::sort(v.begin(), v.end());
            float cx = x; int zeile1 = 0; const int max = frage ? 3 : 2;
            for (auto& [c, n] : v) { const float bw = std::min(b, breite(n, 14, true) + 24); if (cx > x && cx + bw > x + b) { cx = x; y += 38; if (++zeile1 == max) break; } const bool an = n == s->item; taster({ cx, y, bw, 32 }, n, an ? F::gelb : F::hoch, an ? F::dunkel : F::text, [this, n = n] { setze(Erg::Fund, n, true); }); cx += bw + 6; }
            if (!v.empty() && zeile1 < max) y += 38; y += 4; feld({ x, y, b - 90, 36 }, 1, L"Anderes Item"); taster({ x + b - 82, y, 82, 36 }, L"Merken", F::hoch, F::text, [this] { nimmItem(); }); y += 46;
            if (!s->item.empty()) { const bool an = buch.waffen.count(s->item) > 0; const R4 q{ x, y, b, 34 }; text(s->item + (an ? L" zählt als Waffe" : L" als Waffe zählen"), { x, y, b - 52, 34 }, 14, F::text); wippe(x + b, y + 5, an, key1(L"waffe")); knopf(q, [this, n = s->item, an] { if (an) buch.waffen.erase(n); else buch.waffen.insert(n); sichern(); }); y += 44; }
        }
        if (nurZone || !frage) {
            if (!nurZone) y = gruppe(x - 2, y, b, L"Zone"); auto v = buch.zonen(); const float k = (b - 12) / 3; const size_t n = std::min<size_t>(v.size(), 9);
            for (size_t i = 0; i < n; i++) { const bool an = s->zone == v[i]; taster({ x + (i % 3) * (k + 6), y + (i / 3) * 38.f, k, 32 }, v[i], an ? F::gelb : F::hoch, an ? F::dunkel : F::text, [this, zo = v[i]] { setzeZone(zo); }, breite(v[i], 13, true) > k - 16 ? 11 : 13); }
            y += (n + 2) / 3 * 38.f + 2; feld({ x, y, b - 90, 36 }, 3, L"Anderer Raum"); taster({ x + b - 82, y, 82, 36 }, L"Merken", F::hoch, F::text, [this] { nimmZone(); }); y += 46;
            if (nurZone) y += umbruch(s->pos ? L"Das SCP-RP-Tool merkt sich diesen Bereich und fragt hier nicht noch einmal." : L"Ohne Positionsanzeige kann es sich die Stelle nicht merken. Stell die Zone dann auf der Karte oben links ein.", x, y, b, 12, F::matt) + 12;
        }
        if (!frage) { y = gruppe(x - 2, y, b, L"Ort"); feld({ x, y, b - 90, 36 }, 2, L"Ort"); taster({ x + b - 82, y, 82, 36 }, L"Ändern", F::hoch, F::text, [this] { nimmOrt(); }); y += 50; }
        voll({ x, y, b, 1 }, F::linie); y += 12; taster({ x, y, 90, 32 }, L"Löschen", F::hoch, F::rot, [this] { loesche(); });
        if (nurZone && !s->pos) taster({ x + b - 130, y, 130, 32 }, L"Weiß ich nicht", F::hoch, F::text, [this] { if (auto* q = buch.finde(wahl)) { q->zone.clear(); sichern(); naechsterOffener(); } }); if (!frage) taster({ x + b - 100, y, 100, 32 }, L"Schließen", F::hoch, F::text, [this] { naechsterOffener(); });
        return y + 32;
    }
    void suchenSeite(const R4& a) {
        float xr = chip(a.x + a.w - randS, 32, 0xE710, L"Von Hand eintragen", [this] { suchArt = 0; eingabe[8].clear(); vonHand(); }, 0xFF000000, true); if (geloescht) xr = chip(xr, 32, 0xE7A7, L"Rückgängig", [this] { zurueck(); });
        const int offen = offene(); seitenkopf(a, L"Verlauf", !offen ? L"Alles, was du durchsucht hast" : offen == 1 ? L"Eine Frage ist noch offen" : z(offen) + L" Fragen sind noch offen", a.x + a.w - randS - xr); const float x = a.x + randS, W = a.w - 2 * randS, unten = H - 24; float y = kopfS;
        if (!fehler_.empty()) { const float h = hoehe(fehler_, 13, W - 62) + 24; const R4 q{ x, y, W, h }; rund(q, S::tafel, F::rot, .12f); symbol(0xE7BA, { x + 12, y, 24, h }, 15, F::rot); umbruch(fehler_, x + 46, y + 12, W - 62, 13, F::text); y += h + 14; }
        Suche* s = buch.finde(wahl); if (!s && offen && !wahl) { naechsterOffener(); s = buch.finde(wahl); }
        if (wahl != eintragVor_) { eintragVor_ = wahl; rollOrte = 0; } // neuer Eintrag beginnt oben
        // links
        const float lw = std::min(400.f, W * .48f), platz = unten - y;
        if (s) {
            auto& h = tafelH_[620]; if (h < 60) h = platz; const R4 q{ x, y, lw, std::min(platz, h) }; tafel(q); const R4 si{ q.x + 1, q.y + 10, q.w - 2, q.h - 20 }; auto ro = rollAuf(si, rollOrte); const float y1 = eintrag(x + 18, q.y + 18 - rollOrte, lw - 36, s, offen) + rollOrte + 18 - q.y; if (std::abs(h - y1) > .5f) { h = y1; neuMalen(); } rollZu(ro, q.y + y1 - 10 - rollOrte);
        } else { const R4 q{ x, y, lw, std::min(platz, 250.f) }; tafel(q); leer(q, 0xE8FB, L"Nichts offen", buch.liste.empty() ? L"Fehlt bei einer Suche der Item-Name oder die Zone, fragt das SCP-RP-Tool hier nach." : L"Fehlt bei einer Suche der Item-Name oder die Zone, fragt das SCP-RP-Tool hier nach. Zum Ändern klickst du rechts auf eine Suche."); }
        // rechts
        const R4 t{ x + lw + S::abstand, y, W - lw - S::abstand, platz }; tafel(t); if (buch.liste.empty()) { leer(t, 0xE81C, L"Noch keine Suche", L"Durchsuch im Spiel etwas, bis der Balken voll ist. Dann steht es hier."); return; }
        // Suchfeld und Alle, Funde, Offen: sonst sucht man einen Fund zwischen hunderten Mal Müll
        const auto such = norm(trim(eingabe[8])); if (const auto g = such + std::to_wstring(suchArt); g != suchVor_) { suchVor_ = g; rollLog = 0; }
        auto passt = [&](const Suche& i) { if (suchArt == 1 ? i.erg != Erg::Fund : suchArt == 2 && !i.offen()) return false; if (such.empty()) return true; const auto n = ergebnis(i).n; for (const auto& w : { norm(n), norm(T(n)), norm(woTxt(i)), norm(Buch::zeitText(i.id, false)) }) if (w.find(such) != w.npos) return true; return false; };
        std::vector<const Suche*> v; v.reserve(buch.liste.size()); for (auto i = buch.liste.rbegin(); i != buch.liste.rend(); ++i) if (passt(*i)) v.push_back(&*i); const int alle1 = (int)buch.liste.size(), da = (int)v.size();
        text(L"Alle Suchen", { t.x + 20, t.y + 12, 160, 22 }, 14, F::text, L_, true); text(da == alle1 ? z(alle1) : z(da) + L" von " + z(alle1), { t.x + 20, t.y + 12, t.w - 40, 22 }, 14, F::matt, R_);
        const std::vector<std::wstring> arten{ L"Alle", L"Funde", L"Offen" }; float fy = t.y + 42, rb = reiheB(arten), fb = t.w - 40 - rb - 12; if (const bool eng = fb < 180; eng) { feld({ t.x + 20, fy, t.w - 40, S::hoch }, 8, L"Item, Ort oder Zone suchen"); fy += S::hoch + 8; rb = t.w - 40; } else feld({ t.x + 20, fy, fb, S::hoch }, 8, L"Item, Ort oder Zone suchen");
        reihe(t.x + t.w - 20 - rb, fy, rb, arten, suchArt, [this](int i) { suchArt = i; }); fy += S::hoch + 10;
        const R4 si{ t.x + 1, fy, t.w - 2, t.y + t.h - 10 - fy }; if (v.empty()) { const bool gut = suchArt == 2 && such.empty(); leer(si, gut ? 0xE8FB : 0xE721, gut ? L"Nichts offen" : L"Nichts gefunden", L""); return; }
        const float zh = 48; auto ro = rollAuf(si, rollLog); float ly = si.y - rollLog; const float ende = ly + v.size() * zh;
        for (const Suche* i : v) {
            const R4 q{ t.x + 8, ly, t.w - 16, zh - 2 }; ly += zh; if (q.y + zh < si.y) continue; if (q.y > si.y + si.h) break; const bool an = i->id == wahl; if (an || drauf(si)) listenGrund(q, an);
            const auto e = ergebnis(*i); rt_->FillEllipse({ { q.x + 16, q.y + 15 }, 4, 4 }, p(i->erg == Erg::Fund ? F::gelb : e.f)); const std::wstring zt = Buch::zeitText(i->id, false); const float tb = breite(zt, 12) + 4; text(e.n, { q.x + 30, q.y + 4, q.w - 44 - (i->offen() ? 14 : 0), 20 }, 14, F::text, L_, i->erg == Erg::Fund); if (i->offen()) symbol(0xE897, { q.x + q.w - 26, q.y + 5, 16, 18 }, 12, F::akz); else if (i->erg == Erg::Fund) karottenZeichen(*i, { q.x + q.w - 40, q.y + 3, 26, 20 });
            text(woTxt(*i), { q.x + 30, q.y + 24, q.w - 46 - tb - 8, 17 }, 12, F::matt); text(zt, { q.x + q.w - 12 - tb, q.y + 24, tb, 17 }, 12, F::matt, R_); knopf(q, [this, id = i->id] { waehle(id); rollOrte = 0; });
        }
        rollZu(ro, ende);
    }
