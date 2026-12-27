    // Eigene Orte und das Navi dorthin: Seite "Navi", Marken auf der Karte und die Autokorrektur. Wird in die Klasse App eingebunden.
    static constexpr UINT NADEL = 0xE707, LIFT = 0xE8CB; int ortUm = 0, ortWeg = 0; std::optional<Ort3> neuP; std::wstring neuKarte; D2D1_POINT_2F neuS_{ 0, 0 }; bool ortTasteGeht = true; std::wstring ortText; bool ortGut = true;
    const EigenerOrt* ziel() const { return zielOrt ? ortNr(zielOrt) : nullptr; }
    const EigenerOrt* ortNr(int id) const { if (id == SCHRANK_ZIEL) return &schrankZiel_; if (id < FEST_AB) return eigeneOrte.finde(id); for (auto& k : karten.karten) for (auto& o : festeOrte(k.name)) if (o.id == id) return &o; return nullptr; }
    void sichereOrte() { if (!eigeneOrte.speichere(buch.ordner / L"orte.csv")) { ortText = L"Das lässt sich gerade nicht speichern. Ist orte.csv in Excel offen?"; ortGut = false; } }
    int merkeOrt(const std::wstring& name, const std::wstring& karte, const Ort3& boden) { // braucht die Sperre
        const int id = eigeneOrte.dazu(name, karte, boden); if (!id) { ortText = L"Mehr als " + z((int)Orte::MAX) + L" Orte gehen nicht."; ortGut = false; return 0; } ortText = L"„" + eigeneOrte.finde(id)->name + L"“ ist gemerkt."; ortGut = true; sichereOrte(); return id;
    }
    // Wo man gerade steht. Aus dem Spiel mit Strg+Alt+O, dann heisst der Ort erst einmal "Ort 1".
    int hierMerken(const std::wstring& name) { auto* k = karten.jetzt(); if (!k || !hier || !(st.position || demo)) { ortText = L"Dafür muss GMod laufen und deine Position an sein."; ortGut = false; return 0; } return merkeOrt(name, k->name, { hier->x, hier->y, k->bodenUnter(*hier) }); }
    void ortTaste() { bool gut; { std::lock_guard l(sperre); gut = hierMerken(L"") != 0; } if (gut) ton(opt.laut); neuMalen(); }
    // Orte anderer Karten bleiben gespeichert, stehen aber nicht in der Liste. Ist gar keine Karte bekannt, stehen alle da.
    std::vector<const EigenerOrt*> orteHier() { auto* k = karteHier(); if (!k) k = karten.gezeigt(); std::vector<const EigenerOrt*> v; for (auto& o : eigeneOrte.v) if (!k || o.karte == k->name) v.push_back(&o); return v; }
    void starteNavi(int id) { auto* o = ortNr(id); if (!o) return; dcMelde(discord::Navi, L"Navi: " + o->name, L"", 0x64D2FF); zielOrt = id; keinWeg = false; ziel1.reset(); ziel1T = 0; ortWeg = 0; rechneWeg(); if (ansicht != Ansicht::Karte) geheZu(Ansicht::Karte); if (karten.jetzt() && hier) zuMir(); }
    void beendeNavi() { if (zielOrt) dcMelde(discord::Navi, L"Navi beendet", L"", 0x64D2FF); zielOrt = 0; keinWeg = false; ziel1.reset(); ziel1T = 0; rechneWeg(); }
    void loescheOrt(int id) { if (zielOrt == id) beendeNavi(); eigeneOrte.weg1(id); ortWeg = ortUm = 0; ortText.clear(); sichereOrte(); }
    std::wstring ortZone(const EigenerOrt& o) const { auto* k = karten.nach(o.karte); return k && k->name == o.karte ? k->zone({ o.p.x, o.p.y, o.p.z + 40 }, buch.lehren) : std::wstring(); }
    std::wstring naviStand(const EigenerOrt& o) const { // warum gerade kein Weg da ist
        if (ziel1) return {}; if (!hier || !(st.position || demo)) return L"Wartet auf deine Position"; auto* k = karten.jetzt(); if (!k || k->name != o.karte) return L"Liegt auf einer anderen Karte"; if (lebt != Leben::Wach) return L"Geht weiter, sobald du wieder stehst";
        if (keinWeg) return L"Kein Weg gefunden, Luftlinie " + z((int)std::lround(weg({ hier->x, hier->y, hier->z - 64 }, o.p) * .01905)) + L" m"; return L"Weg wird gesucht";
    }
    std::wstring wegText(const NaviWeg& w) const { const int s = w.dauer(); return z((int)std::lround(w.meter())) + L" m, etwa " + (s < 90 ? z(std::max(5, (s + 4) / 5 * 5)) + L" s" : z((s + 30) / 60) + L" min") + (w.lift.empty() ? L"" : w.lift.size() == 1 ? L", mit Fahrstuhl" : L", mit " + z((int)w.lift.size()) + L" Fahrstühlen") + hoeher(w); }
    std::wstring weitWeg(const Ort3& p, bool lang) const { // "45 m Luftlinie, 8 m tiefer". Nur aufrufen, wenn hier da ist
        const int m = (int)std::lround((p.z - (hier->z - 64)) * .01905); return z((int)std::lround(weg({ hier->x, hier->y, hier->z - 64 }, p) * .01905)) + (lang ? L" m Luftlinie" : L" m") + (std::abs(m) < 3 ? std::wstring() : L", " + z(std::abs(m)) + (m > 0 ? L" m höher" : L" m tiefer")); }
    int ersterOrt_ = 0; // erster Treffer vom Suchfeld, Enter startet das Navi dorthin
    bool ortPasst(const std::wstring& such, const EigenerOrt& o) const { return such.empty() || norm(o.name).find(such) != std::wstring::npos || norm(ortZone(o)).find(such) != std::wstring::npos; }
    std::wstring hoeher(const NaviWeg& w) const { if (!hier || w.p.empty()) return {}; const int m = (int)std::lround((w.p.back().z - hier->z) * .01905); return std::abs(m) < 2 ? std::wstring() : L", " + z(std::abs(m)) + (m > 0 ? L" m höher" : L" m tiefer"); } // liegt das Ziel ueber oder unter mir?
    // Tafel oben auf der Karte, solange ein eigenes Ziel laeuft
    void naviTafel(const R4& q, const EigenerOrt& o) {
        glas(q); decke(q); const std::wstring t = L"Beenden"; const float tb = breite(t, 14, true) + 28, x = q.x + 52, b = q.w - 52 - tb - 28; const auto s = naviStand(o); symbol(NADEL, { q.x + 14, q.y, 28, q.h }, 22, F::akz);
        text(o.name, { x, q.y + 12, b, 24 }, passend1(o.name, 17, 14, b), F::text, L_, true); const auto u = s.empty() ? wegText(*ziel1) : s; text(u, { x, q.y + 38, b, 20 }, breite(u, 14) > b ? 12 : 14, keinWeg && !ziel1 ? F::warn : F::matt);
        taster({ q.x + q.w - tb - 14, q.y + q.h / 2 - 16, tb, S::hoch }, t, F::hoch, F::text, [this] { beendeNavi(); });
    }
    template <class G> void maleOrte(G& P, const Karte& k, float fuss, const R4& a) {
        for (auto& o : eigeneOrte.v) {
            if (o.karte != k.name || (o.id == zielOrt && zielDa())) continue; if (gang && weg(o.p, { gx, gy, gz }) > 1300) continue; const auto c = P(o.p); if (c.x < a.x - 14 || c.x > a.x + a.w + 14 || c.y < a.y - 14 || c.y > a.y + a.h + 30) continue;
            const bool hoch = drei || gang, nah = std::abs(o.p.z - fuss) <= 110; const float al = nah || gang ? 1.f : .4f; const D2D1_POINT_2F m{ c.x, hoch ? c.y - 24 : c.y }; if (hoch) { strich(c.x, c.y, m.x, m.y, F::grund, 4); strich(c.x, c.y, m.x, m.y, F::text, 1.5f); }
            rt_->FillEllipse({ m, 11, 11 }, p(F::grund, al)); rt_->FillEllipse({ m, 9.5f, 9.5f }, p(F::text, al)); symbol(NADEL, { m.x - 9, m.y - 9, 18, 18 }, 11, F::grund); const bool maus1 = aufKarte(a) && std::hypot(mx - m.x, my - m.y) < 14;
            if (klein()) continue; knopf({ m.x - 12, m.y - 12, 24, 24 }, [this, id = o.id] { starteNavi(id); }); knopf_.back().punkt = true;
            if (!maus1 && (!nah || (zoom < .05f && !gang))) continue; const std::wstring n = maus1 ? o.name + L"  Klick: Weg dorthin" : o.name; const float b = breite(n, 12, true) + 20; const R4 q{ std::clamp(m.x + 15, a.x + 6, std::max(a.x + 6, a.x + a.w - b - 6)), m.y - 12, b, 24 };
            if (!maus1 && (trifft(q, zoneR_) || trifft(q, zielR_) || trifft(q, zuletztR_))) continue; rund(q, 12, F::flaeche, .94f); ring(q, 12, F::ueber, .12f); text(n, q, 12, F::text, M_, true);
        }
    }
    // Rechtsklick auf die Karte: hier einen Ort anlegen
    void rechtsklick(float x, float y) {
        std::lock_guard l(sperre); auto* k = karteHier(); if (!k || gang || klein() || !kartenFeld.in(x, y)) return; auto o = amBoden(x, y); if (!o) return;
        if (k->raum({ o->x, o->y, o->z + 40 }) <= 0) { const Karte::Boden* best = nullptr; double bd = 400; for (auto& b : k->boden) if (std::abs(b.z - o->z) < 200 && b.flaeche > 900) { const double d = std::hypot(b.m.x - o->x, b.m.y - o->y); if (d < bd) { bd = d; best = &b; } } if (!best) return; o = Ort3{ best->m.x, best->m.y, best->z }; } // neben den Boden getippt
        neuP = Ort3{ o->x, o->y, k->bodenUnter({ o->x, o->y, o->z + 70 }) }; neuKarte = k->name; eingabe[5].clear(); fokus = 5; zonenAuf = false; neuMalen();
    }
    void neuTafel(const R4& a) { // schwebt neben der Stelle
        if (!neuP) return; auto* k = karteHier(); if (!k || k->name != neuKarte || gang) { neuP.reset(); if (fokus == 5) fokus = 0; return; } rt_->FillEllipse({ neuS_, 7, 7 }, p(F::grund)); rt_->FillEllipse({ neuS_, 5, 5 }, p(F::gelb));
        const float b = 300, h = 142; const R4 q{ std::clamp(neuS_.x + 18, a.x + 12, std::max(a.x + 12, a.x + a.w - b - 76)), std::clamp(neuS_.y - 40, 12.f, H - h - 12), b, h }; glas(q); decke(q);
        text(L"Ort hier merken", { q.x + 16, q.y + 11, b - 32, 24 }, 14, F::text, L_, true); feld({ q.x + 16, q.y + 42, b - 32, 36 }, 5, L"Zum Beispiel Zelle SCP-049"); const float w = (b - 38) / 2;
        taster({ q.x + 16, q.y + 92, w, 32 }, L"Merken", F::gelb, F::dunkel, [this] { nimmNeuen(); }); taster({ q.x + 22 + w, q.y + 92, w, 32 }, L"Abbrechen", F::hoch, F::text, [this] { neuP.reset(); eingabe[5].clear(); });
    }
    // ---- Seite ----
    void iconKnopf(const R4& q, UINT sy, UINT f, std::function<void()> g) { if (drauf(q)) rund(q, S::knopf, F::ueber, .07f); symbol(sy, q, 16, f); knopf(q, std::move(g)); }
    void naviSeite(const R4& a) {
        const R4 sicht{ a.x, kopfS, a.w, a.h - kopfS }; auto q = rollAuf(sicht, rollItems); const float x = a.x + randS, links = std::min(340.f, (a.w - 2 * randS - S::abstand) * .42f), x2 = x + links + S::abstand, b2 = a.w - 2 * randS - links - S::abstand, y0 = kopfS - rollItems + 1; float y = y0;
        const bool pos = hier && karten.jetzt() && (st.position || demo); y = auf(800, x, y, links, L"Neuer Ort"); y += zeile(x, y, links, L"Da, wo du stehst", pos ? [&] { auto kz = kartenZone(); return kz && !kz->empty() ? L"Du bist gerade hier: " + *kz : std::wstring(L"Deine Position ist da."); }() : std::wstring(L"Dafür muss GMod laufen und deine Position an sein."), 0, pos ? 0xFF000000 : F::warn);
        feld({ x + E1, y + 2, links - 2 * E1, 36 }, 5, L"Zum Beispiel Zelle SCP-049"); y += 46; taster({ x + E1, y, links - 2 * E1, S::hoch }, L"Hier merken", pos && !ziel() ? F::gelb : F::hoch, pos && !ziel() ? F::dunkel : pos ? F::text : F::matt, [this] { neuP.reset(); nimmNeuen(); }); y += S::hoch + 10; if (!ortText.empty()) y += umbruch(ortText, x + E1, y, links - 2 * E1, 14, ortGut ? F::text : F::rot) + 8; y = zu(800, y);
        y = auf(801, x, y, links, L"Schneller"); y += zeile(x, y, links, L"Beim Spielen", ortTasteGeht ? L"Strg+Alt+O merkt die Stelle, an der du stehst. Den Namen gibst du später hier ein." : L"Strg+Alt+O ist schon von einem anderen Programm belegt.", 0, ortTasteGeht ? 0xFF000000 : F::warn); y += zeile(x, y, links, L"Auf der Karte", L"Rechtsklick auf eine Stelle legt dort einen Ort an. Ein Klick auf einen Ort startet das Navi."); y = zu(801, y);
        y = auf(802, x, y, links, L"Im Spiel"); y = wahlZ(x, y, links, L"Weg über GMod", L"Als Faden, als Minimap oder nur hier auf der Karte.", { L"Aus", L"Faden", L"Minimap" }, opt.wfaden, [this](int i) { opt.wfaden = i; merkeOptionen(); }); y += zeile(x, y, links, L"Treppen und Fahrstühle", L"Sind eingerechnet. Geschlossene Türen kennt das Navi nicht."); y = zu(802, y); const float unten = y;

        y = y0; if (auto* o = ziel()) { const auto s1 = naviStand(*o); const R4 h{ x2, y, b2, 110 }; tafel(h); const float tb = breite(L"Beenden", 14, true) + 28, tk = breite(L"Auf der Karte", 14, true) + 28, nb = b2 - 56 - tb - tk; text(L"Dein Ziel", { x2 + 20, y + 15, nb, 20 }, 14, F::matt); text(o->name, { x2 + 20, y + 36, nb, 32 }, passend1(o->name, 22, 14, nb), F::text, L_, true); text(s1.empty() ? wegText(*ziel1) : s1, { x2 + 20, y + 72, b2 - 40, 20 }, 14, F::matt);
            taster({ x2 + b2 - 28 - tb - tk, y + 24, tk, S::hoch }, L"Auf der Karte", F::gelb, F::dunkel, [this] { geheZu(Ansicht::Karte); if (karten.jetzt() && hier) zuMir(); }); taster({ x2 + b2 - 20 - tb, y + 24, tb, S::hoch }, L"Beenden", F::hoch, F::text, [this] { beendeNavi(); }); y += 110 + S::abstand; }
        const auto hv = orteHier(); const int fern = (int)(eigeneOrte.v.size() - hv.size()); const auto such = norm(trim(eingabe[9])); auto* kj = karteHier(); auto v = hv; std::vector<const EigenerOrt*> fo; if (kj) for (auto& o : festeOrte(kj->name)) if (ortPasst(such, o)) fo.push_back(&o); if (!such.empty()) std::erase_if(v, [&](auto* o) { return !ortPasst(such, *o) && ortUm != o->id; });
        const bool eigene = such.empty() || !v.empty() || fo.empty(); if (eigene) y = auf(803, x2, y, b2, L"Deine Orte"); if (!such.empty() && v.empty() && fo.empty()) y = textZ(x2, y, b2, L"Nichts gefunden"); if (hv.empty() && such.empty()) y = textZ(x2, y, b2, L"Noch keine. Stell dich im Spiel an eine Stelle, die du öfter suchst, gib links einen Namen ein und klick auf „Hier merken“. Zum Beispiel den Eingang vom D-Trakt oder die MTF-Schleuse.");
        auto da = [&](const EigenerOrt* o) { return kj && o->karte == kj->name; }; std::stable_sort(v.begin(), v.end(), [&](auto* l, auto* r1) { return da(l) != da(r1) ? da(l) : CompareStringEx(L"de-DE", LINGUISTIC_IGNORECASE | SORT_DIGITSASNUMBERS, l->name.c_str(), -1, r1->name.c_str(), -1, nullptr, nullptr, 0) == CSTR_LESS_THAN; });
        ersterOrt_ = !v.empty() ? v[0]->id : !fo.empty() ? fo[0]->id : 0;
        for (auto* o : v) {
            if (!erste_) voll({ x2 + 48, y, b2 - 66, 1 }, F::linie); erste_ = false; const bool an = o->id == zielOrt; const float h = 58, xr = x2 + b2 - 18; symbol(NADEL, { x2 + 14, y + 14, 24, 30 }, 16, an ? F::akz : F::matt);
            if (ortUm == o->id) { feld({ x2 + 48, y + 11, b2 - 66 - 86, 36 }, 6, L"Name"); taster({ xr - 78, y + 13, 78, 32 }, L"Fertig", F::hoch, F::text, [] {}); y += h; continue; } // der Klick selbst uebernimmt den Namen
            const bool weg2 = ortWeg == o->id; const float wb = weg2 ? 84.f : 34.f, hb = an ? 84.f : 60.f; taster({ xr - wb - 40 - 6 - hb, y + 13, hb, 32 }, an ? L"Beenden" : L"Los", F::hoch, an ? F::text : F::akz, [this, id = o->id, an] { if (an) beendeNavi(); else starteNavi(id); });
            iconKnopf({ xr - wb - 40, y + 12, 34, 34 }, 0xE70F, F::text, [this, id = o->id, n = o->name] { ortUm = id; ortWeg = 0; eingabe[6] = n; fokus = 6; }); if (weg2) taster({ xr - wb, y + 13, wb, 32 }, L"Wirklich?", F::hoch, F::rot, [this, id = o->id] { loescheOrt(id); }); else iconKnopf({ xr - wb, y + 12, 34, 34 }, 0xE74D, F::matt, [this, id = o->id] { ortWeg = id; });
            const auto zo = ortZone(*o); std::wstring u = !da(o) ? L"Andere Karte: " + o->karte : zo.empty() ? std::wstring(L"Zone unbekannt") : zo; if (da(o) && pos && karten.jetzt() == kj) u += L", " + weitWeg(o->p, true); const float tb = b2 - 66 - wb - 46 - hb - 12; text(o->name, { x2 + 48, y + 9, tb, 21 }, 14, F::text, L_, an); text(u, { x2 + 48, y + 30, tb, 18 }, 12, F::matt); y += h;
        }
        if (fern && such.empty()) { if (!erste_) voll({ x2 + 48, y, b2 - 66, 1 }, F::linie); y = textZ(x2, y, b2, fern == 1 ? L"1 Ort von einer anderen Karte ist ausgeblendet." : z(fern) + L" Orte von anderen Karten sind ausgeblendet.", F::matt, 12); }
        if (eigene) y = zu(803, y);
        if (!fo.empty()) { // schon eingetragen, ein Klick startet das Navi
            y = auf(804, x2, y, b2, L"Eingänge"); const float sb = (b2 - 28) / 2, h = 38; for (size_t i = 0; i < fo.size(); i++) { auto& o = *fo[i]; const R4 r{ x2 + 14 + (i % 2) * sb, y + (i / 2) * h, sb - 6, h - 4 }; const bool an = o.id == zielOrt; if (drauf(r) || an) rund(r, S::knopf, an ? F::akz : F::ueber, an ? .16f : .07f);
                auto m = pos && karten.jetzt() == kj ? weitWeg(o.p, false) : std::wstring(); if (r.w < 280 && m.find(L',') != m.npos) m = (m.back() == L'r' && m.find(L"höher") != m.npos ? L"\u2191 " : L"\u2193 ") + m.substr(0, m.find(L',')); /* schmal: nur ein Pfeil */ const float mb = m.empty() ? 0 : breite(m, 12) + 10; symbol(NADEL, { r.x + 8, r.y, 20, r.h }, 13, an ? F::akz : F::matt); text(o.name, { r.x + 34, r.y, r.w - 44 - mb, r.h }, 14, F::text, L_, an); if (mb) text(m, { r.x + r.w - mb - 2, r.y, mb, r.h }, 12, F::matt); knopf(r, [this, id = o.id, an] { if (an) beendeNavi(); else starteNavi(id); }); }
            y += (fo.size() + 1) / 2 * h; y = zu(804, y); }
        rollZu(q, std::max(unten, y)); naviKopf(a, 0); const float sb = reiheB({ L"Meine Orte", L"Nächster Behälter" }), fb = std::min(260.f, a.w - 2 * randS - sb - 12 - 90); if (!hv.empty() || !fo.empty() || !such.empty()) feld({ a.x + a.w - randS - sb - 12 - fb, 32, fb, S::hoch }, 9, L"Ort suchen"); blende(1, 199, sicht);
    }

    // ---- Autokorrektur ----
    struct Korr { int f = 0; std::wstring vor, nach, feldVor, feldNach; double t = -100; std::function<void()> zurueck; } korr; std::set<std::wstring> nieKorr;
    bool korrDa() const { return uhr() - korr.t < 12; }
    std::vector<std::wstring> kenntNamen(int f) const { // ganze Namen, die in dieses Feld gehoeren
        std::vector<std::wstring> v; if (f == 3) return buch.zonen(); std::map<std::wstring, int> n; for (auto& s : buch.liste) if (auto& t = f == 1 ? s.item : s.ort; !t.empty()) n[t]++; if (f == 2) for (auto& a : schrankArten()) if (*a.wort) n[a.wort]++; std::vector<std::pair<int, std::wstring>> o; for (auto& [t, c] : n) o.push_back({ -c, t }); std::sort(o.begin(), o.end()); for (auto& q : o) v.push_back(q.second); return f == 1 ? korrektur::mitServer(std::move(v), serverItems()) : v;
    }
    static const std::vector<std::wstring>& serverItems() { static const auto v = [] { std::vector<std::wstring> r(buchNamen().begin(), buchNamen().end()); for (auto& n : serverNamen()) r.push_back(imSpiel(n)); for (auto& a : dklasse::bauen()) for (auto& b : a.v) if (wcsncmp(b.name, L"Zuf", 3)) r.push_back(b.name); return r; }(); return v; }
    std::vector<std::wstring> kenntWoerter(int f) const { std::vector<std::wstring> v; auto dazu = [&](const std::wstring& s) { for (auto& t : korrektur::teile(s)) if (t.size() > 3) v.push_back(t); }; if (f < 5) { for (auto& s : kenntNamen(f)) dazu(s); return v; } v = korrektur::ortsWoerter(); for (auto& o : eigeneOrte.v) if (o.id != ortUm) dazu(o.name); for (auto& s : buch.zonen()) dazu(s); return v; }
    void merkeKorr(int f, const std::wstring& vor, const std::wstring& nach, std::function<void()> zurueck = {}) { korr = { f, vor, nach, L"", L"", uhr(), std::move(zurueck) }; }
    static bool nurGross(const std::wstring& a, const std::wstring& b) { return korrektur::falte(a) == korrektur::falte(b); }
    std::wstring korrigiere(int f, const std::wstring& s) { // braucht die Sperre
        if (!opt.korrektur || s.empty()) return s; if (f < 5 && !nieKorr.count(korrektur::falte(s))) if (auto n = korrektur::passt(s, kenntNamen(f)); !n.empty()) return n; return korrektur::satz(s, kenntWoerter(f), nieKorr);
    }
    void nieWieder(const std::wstring& s) { nieKorr.insert(korrektur::falte(s)); for (auto& t : korrektur::teile(s)) { nieKorr.insert(korrektur::falte(t)); std::wstring w; for (wchar_t c : t + L"-") if (c == L'-') { if (!w.empty()) nieKorr.insert(korrektur::falte(w)); w.clear(); } else w += c; } }
    void korrZurueck() { auto k = std::move(korr); korr = {}; nieWieder(k.vor); if (k.zurueck) k.zurueck(); neuMalen(); }
    // Beim Leerzeichen wird das letzte Wort geprueft, wie am Handy. Die Ruecktaste direkt danach nimmt es zurueck.
    void nachWort() {
        auto& e = eingabe[fokus]; if (!opt.korrektur || fokus < 5 || fokus > 6 || e.empty()) return; const size_t i = e.rfind(L' '); const size_t a = i == e.npos ? 0 : i + 1; const auto w = e.substr(a); if (w.empty()) return; const auto n = korrektur::wort(w, kenntWoerter(fokus), nieKorr); if (n == w || e.size() - w.size() + n.size() > Orte::NAME) return; const auto vor = e; e = e.substr(0, a) + n; if (nurGross(w, n)) return;
        merkeKorr(fokus, w, n, [this, f = fokus, vor, nach = e] { auto& q = eingabe[f]; if (q.rfind(nach, 0) == 0) { q = vor + q.substr(nach.size()); fokus = f; } }); korr.feldVor = vor + L" "; korr.feldNach = e + L" ";
    }
    void nimmItem(bool weiter = true) { const auto s = trim(eingabe[1]); if (s.empty()) return; const Zeit id = wahl; const auto n = korrigiere(1, s); setze(Erg::Fund, n, weiter); if (!nurGross(s, n)) merkeKorr(1, s, n, [this, id, s] { const Zeit w = wahl; waehle(id); setze(Erg::Fund, s, false); if (w != id) waehle(w); }); }
    void nimmOrt() { const auto s = trim(eingabe[2]); if (s.empty()) return; const Zeit id = wahl; const auto n = korrigiere(2, s); eingabe[2] = n; setzeOrt(); if (!nurGross(s, n)) merkeKorr(2, s, n, [this, id, s] { const Zeit w = wahl; waehle(id); eingabe[2] = s; setzeOrt(); if (w != id) waehle(w); }); }
    void nimmZone() { const auto s = trim(eingabe[3]); if (s.empty()) return; const Zeit id = wahl; const auto n = korrigiere(3, s); setzeZone(n); if (!nurGross(s, n)) merkeKorr(3, s, n, [this, id, s] { const Zeit w = wahl; waehle(id); setzeZone(s); if (w != id) waehle(w); }); }
    // Im Menue im Spiel: dieselbe Korrektur, dieselbe Moeglichkeit zum Zuruecknehmen
    void imKorr() { if (!korrDa()) return; imGrau(L"„" + korr.vor + L"“ ist jetzt „" + korr.nach + L"“"); IG::SameLine(); if (imKnopf("Rückgängig##korr")) korrZurueck(); }
    void nimmNeuen() { // der Name steht in eingabe[5]
        const auto s = Orte::rein(eingabe[5]), n = Orte::rein(korrigiere(5, s)); const int id = neuP ? merkeOrt(n, neuKarte, *neuP) : hierMerken(n); if (!id) return; neuP.reset(); eingabe[5].clear(); fokus = 0; if (!nurGross(s, n)) merkeKorr(5, s, n, [this, id, s] { eigeneOrte.nenne(id, s); ortText.clear(); sichereOrte(); });
    }
    void nimmNamen() { if (!ortUm) return; const int id = ortUm; const auto s = Orte::rein(eingabe[6]), n = Orte::rein(korrigiere(6, s)); ortUm = 0; if (n.empty()) return; if (auto* o = eigeneOrte.finde(id); !o || o->name == s) return; eigeneOrte.nenne(id, n); ortText.clear(); sichereOrte(); if (!nurGross(s, n)) merkeKorr(6, s, n, [this, id, s] { eigeneOrte.nenne(id, s); sichereOrte(); }); }
    void maleKorr() { // unten in der Mitte, zwoelf Sekunden lang
        if (!korrDa()) return; const std::wstring t = L"„" + korr.vor + L"“ ist jetzt „" + korr.nach + L"“", k = L"Rückgängig"; const float kb = breite(k, 14, true) + 28, max = B - 40, b = std::min(max, breite(t, 14) + kb + 62); const R4 q{ (B - b) / 2, H - 66, b, 48 }; schatten(q, S::tafel, 1.6f); rund(q, S::tafel, F::hell ? 0xFFFFFF : 0x323235); ring(q, S::tafel, F::ueber, .12f); decke(q); symbol(0xE8D2, { q.x + 14, q.y, 20, 48 }, 15, F::akz); text(t, { q.x + 42, q.y, b - kb - 58, 48 }, 14, F::text); taster({ q.x + b - kb - 8, q.y + 8, kb, 32 }, k, F::hoch, F::text, [this] { korrZurueck(); });
    }
