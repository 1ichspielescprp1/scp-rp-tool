    // Wunsch-Item und "Bald wieder frei": auf der Seite Navi (Naechster Behaelter) und im Menue im Spiel. Gerechnet wird in wunsch.h. Wird in die Klasse App eingebunden.
    wunsch::Merker wuensche; std::vector<wunsch::Name> wNamen_; size_t wNamenN_ = (size_t)-1; Zeit wNamenT_ = 0; std::wstring wGesucht_; // wGesucht_ = was gerade im Suchfeld steht
    static constexpr int SCHRANK_ZIEL = -7, WUNSCH_FELD = 11; EigenerOrt schrankZiel_; int schrankNr_ = 0; // ein Behaelter als Ziel vom Navi. Eigene Orte fangen bei 1 an
    void ladeWunsch() { wuensche.lade(buch.ordner / L"wunsch.txt"); }
    // Braucht die Sperre. leer = kein Wunsch. Ein Wunsch schaltet den Wegweiser an, ohne Wunsch steht er wieder wie vorher.
    void nimmWunsch(const std::wstring& name) {
        const auto n = wunsch::Merker::rein(name); if (n == wuensche.item) return; const bool war = wuensche.an(); if (!war) wuensche.vorher = opt.wegweiser != 0; wuensche.item = n; const int soll = wuensche.an() ? 1 : war && !wuensche.vorher ? 0 : opt.wegweiser;
        if (soll != opt.wegweiser) { opt.wegweiser = soll; merkeOptionen(); } if (!wuensche.speichere(buch.ordner / L"wunsch.txt")) fehler_ = L"Speichern hat nicht geklappt"; baldT_ = 0; if (!zielOrt) { ziel1.reset(); ziel1T = 0; rechneWeg(); } neuMalen();
    }
    void wegweiserSelbst() { wuensche.vorher = opt.wegweiser != 0; if (wuensche.an()) wuensche.speichere(buch.ordner / L"wunsch.txt"); } // von Hand umgeschaltet: das gilt dann auch ohne Wunsch
    const std::vector<wunsch::Name>& wunschNamen() { // hoechstens alle fuenf Sekunden neu
        const auto q = alle(); const Zeit j = Buch::jetzt(); if (wNamenN_ != q.zahl() || j - wNamenT_ > 5000 || j < wNamenT_) { wNamenN_ = q.zahl(); wNamenT_ = j; wNamen_ = wunsch::namen(q, serverItems()); } return wNamen_;
    }
    std::vector<std::wstring> wunschTreffer(const std::wstring& frage, size_t viele) { std::vector<std::wstring> v; for (auto& n : wunschNamen()) if (v.size() < viele && wunsch::passt(n.name, frage)) v.push_back(n.name); return v; }
    std::vector<std::wstring> wunschSchnell(size_t viele) { std::vector<std::wstring> v; if (wuensche.an()) { bool vorn = false; size_t i = 0; for (auto& n : wunschNamen()) { if (i++ >= viele || !n.k) break; vorn |= n.name == wuensche.item; } if (!vorn) v.push_back(wuensche.item); } for (auto& n : wunschNamen()) if (n.k && v.size() < viele && n.name != wuensche.item) v.push_back(n.name); else if (n.name == wuensche.item && v.size() < viele && std::find(v.begin(), v.end(), n.name) == v.end()) v.push_back(n.name); return v; } // was man am oeftesten findet, der Wunsch ist immer dabei
    static std::wstring wunschChance(double p) { return p < .01 ? std::wstring(L"unter 1 %") : z((int)std::lround(p * 100)) + L" %"; }
    std::wstring wunschSatz(int k, int n, double p) const { return !n ? L"Diese Art hast du noch nie durchsucht, geschätzt " + wunschChance(p) + L"." : !k ? L"Noch nie " + wuensche.item + L" in " + z(n) + (n == 1 ? L" Suche" : L" Suchen") + L", geschätzt " + wunschChance(p) + L"." : wuensche.item + L" bei " + z(k) + L" von " + z(n) + (n == 1 ? L" Suche" : L" Suchen") + L", vorsichtig gerechnet " + wunschChance(p) + L"."; }

    // ---- Bald wieder frei ----
    wunsch::Liste bald_; Zeit baldT_ = 0, fernT_ = 0; std::wstring fernKarte_; Ort3 fernVon_{}; int fernF_ = -1; std::map<int, NaviFern> fern_; bool fernDa_ = false;
    const wunsch::Liste& baldFrei() { // braucht die Sperre. Einmal je Sekunde neu, die Wege alle drei
        const Zeit j = Buch::jetzt(); if (j - baldT_ < 1000 && j >= baldT_) return bald_; baldT_ = j; bald_ = {}; const bool pos = hier && karten.jetzt() && (st.position || demo); auto* k = pos ? karten.jetzt() : karteHier(); if (!k) return bald_; auto& sk = schraenkeAlle(); std::vector<wunsch::Bald> v; const wunsch::Zaehlung zl(alle(), wuensche.item);
        for (auto& c : sk.liste) { if (c.karte != k->name || !zl.echt(c.ort, sperren)) continue; const int nr = naviNr(c); const auto s = sperren.bis.find(c.id); const Zeit bis = c.id > 0 && s != sperren.bis.end() && s->second > j ? s->second : 0; if (!bis) if (auto i = nichtHin.find(nr); i != nichtHin.end() && i->second > j && zielOrt != SCHRANK_ZIEL) continue; wunsch::Bald b; b.nr = nr; b.ort = c.ort; b.p = c.p; b.bis = bis; v.push_back(std::move(b)); }
        if (pos) {
            if (fernKarte_ != k->name || fernF_ != sk.fassung) { fern_.clear(); fernDa_ = false; fernT_ = 0; } if (!fernDa_ || j - fernT_ > 10000 || (j - fernT_ > 3000 && weg(fernVon_, *hier) > 40)) { auto& g = gesehenAuf(*k); if (naviDa(*k, g)) { navi.begangen(g); std::vector<NaviZiel> zi; for (auto& b : v) { NaviZiel q; q.id = b.nr; q.p = b.p; zi.push_back(q); } std::vector<NaviFern> f; navi.suche(*k, g, *hier, zi, 0, &f); fern_.clear(); for (auto& q : f) fern_[q.id] = q; fernDa_ = true; fernT_ = j; fernVon_ = *hier; fernKarte_ = k->name; fernF_ = sk.fassung; } }
            for (auto& b : v) if (auto i = fern_.find(b.nr); i != fern_.end()) { b.kosten = i->second.kosten; b.meter = i->second.lang * .01905; } else { const double l = weg({ hier->x, hier->y, hier->z - 64 }, b.p); b.luft = true; b.kosten = l * 2 + (fern_.empty() ? 0 : 3000); b.meter = l * .01905; } // kein Weg bekannt: steht mit Luftlinie weiter hinten
        }
        if (wuensche.an()) { for (auto& b : v) { const auto e = zl.fuer(b.ort); b.k = e.k; b.n = e.n; b.chance = e.p; } } bald_ = wunsch::ordne(std::move(v), j, 5, wuensche.an());
        for (auto* l : { &bald_.zu, &bald_.frei }) for (auto& b : *l) { b.zone = k->zone({ b.p.x, b.p.y, b.p.z + 40 }, buch.lehren); if (b.zone == L"?") b.zone.clear(); if (ziel1 && (ziel1->ziel.id == b.nr || baldLaeuft(b))) { b.meter = ziel1->meter(); b.luft = false; } } return bald_;
    }
    std::wstring baldZeit(const wunsch::Bald& b) const { return b.bis ? dauer((b.bis - Buch::jetzt() + 999) / 1000) : L"Frei"; }
    static std::wstring baldWeit(const wunsch::Bald& b) { return b.meter < 0 ? std::wstring() : z((int)std::lround(b.meter)) + (b.luft ? L" m Luftlinie" : L" m"); }
    bool baldLaeuft(const wunsch::Bald& b) const { return zielOrt == SCHRANK_ZIEL && schrankNr_ == b.nr; }
    void naviZuSchrank(const wunsch::Bald& b) { auto* k = karten.jetzt(); if (!k) k = karteHier(); if (!k) return; schrankZiel_ = { SCHRANK_ZIEL, b.ort, k->name, b.p }; schrankNr_ = b.nr; starteNavi(SCHRANK_ZIEL); }

    void vorschauWunsch(const Ort3& p, const std::wstring& name) { // nur fuer Bilder ohne Fenster: man steht bei p, vier Behaelter in der Naehe sind gesperrt
        hier = p; karten.sieh(p); ansicht = Ansicht::Werkzeug; werkzeug = 10; auto* k = karten.jetzt(); if (!k) return; std::vector<std::pair<double, const Schrank*>> v; for (auto& c : schraenkeAlle().liste) if (c.id > 0 && c.karte == k->name && !sperren.bis.count(c.id)) v.push_back({ weg(c.p, p), &c }); std::sort(v.begin(), v.end(), [](auto& a, auto& b) { return a.first < b.first; }); const int sek[]{ 134, 21, 372, 58 }; for (size_t i = 0; i < std::min(std::size(sek), v.size() / 2); i++) sperren.bis[v[i * 2].second->id] = Buch::jetzt() + sek[i] * 1000LL;
        ladeWunsch(); if (!name.empty()) nimmWunsch(name); ziel1T = 0; rechneWeg();
    }

    void vorschauLos(int n) { const auto l = baldFrei(); const auto& v = n < 0 ? l.zu : l.frei; const size_t i = n < 0 ? -1 - n : n; if (i < v.size()) naviZuSchrank(v[i]); ansicht = Ansicht::Werkzeug; werkzeug = 10; baldT_ = 0; } // n < 0: aus den gesperrten

    // ---- Seite im grossen Fenster: links Ziel, Wunsch und Wegweiser, rechts die Liste. Ist es eng, steht alles untereinander.
    float naechsterSeite(float x, float y, float W1, std::function<void()> um) {
        if (W1 < 860) return wegweiserSeite(x, y, std::min(W1, 720.f), std::move(um), true); const float rechts = std::min(420.f, W1 * .39f), links = std::min(740.f, W1 - rechts - S::abstand); const float a1 = wegweiserSeite(x, y, links, std::move(um)), b1 = baldTafel(x + links + S::abstand, y, rechts); return std::max(a1, b1);
    }
    // true = hat die Anzeige oben schon gemalt (Wunsch oder ein festes Ziel), sonst gilt die alte
    bool wunschHeld(float x, float& y, float b) {
        if (auto* o = ziel()) { const auto s = naviStand(*o); const float tb = breite(L"Beenden", 14, true) + 28, y0 = y; y = held(x, y, b, ziel1 ? F::gut : F::warn, L"Dein Ziel", o->name, s.empty() && ziel1 ? wegText(*ziel1) : s, 28); taster({ x + b - 20 - tb, y0 + 20, tb, S::hoch }, L"Beenden", F::hoch, F::text, [this] { beendeNavi(); }); return true; }
        if (!wuensche.an() || !ziel1 || !opt.wegweiser) return false; auto& c = ziel1->ziel; y = held(x, y, b, F::gut, L"Nächster Behälter für " + wuensche.item, c.ort, (c.zone.empty() || c.zone == L"?" ? L"" : c.zone + L", ") + z((int)std::lround(ziel1->meter())) + L" m. " + wunschSatz(c.treffer, c.suchen, c.chance)); return true;
    }
    float wunschTafel(float x, float y, float b) {
        float y1 = auf(4930, x, y, b, L"Wunsch-Item"); const float x0 = x + E1, b0 = b - 2 * E1; const bool an = wuensche.an(); erste_ = true;
        if (!an) y1 = textZ(x, y1, b, L"Such dir ein Item aus. Der Weg führt dann zum Behälter mit der besten Chance darauf.");
        else { const wunsch::Zaehlung zl(alle(), wuensche.item); const auto v = zl.beste(3); if (v.empty()) y1 = textZ(x, y1, b, wuensche.item + L" war noch in keiner Suche. Der Weg führt zu Behältern, die du selten durchsucht hast.");
            else { text(L"Da lag " + wuensche.item + L" bisher", { x0, y1 + 8, b0, 20 }, 14, F::matt); y1 += 32; const float cb = 60, nb = 90; for (auto& [o, e] : v) { text(o, { x0, y1, b0 - cb - nb - 12, 26 }, 14, F::text); text(z(e.k) + L" von " + z(e.n), { x0 + b0 - cb - nb, y1, nb, 26 }, 14, F::text, R_); text(wunschChance(e.p), { x0 + b0 - cb, y1, cb, 26 }, 14, F::matt, R_); y1 += 26; } text(L"Wenig Suchen zählen weniger: 1 von 1 heißt nicht 100 %.", { x0, y1 + 4, b0, 18 }, 12, F::matt); y1 += 30; } }
        y1 += 8; float cx = x0; auto marke = [&](const std::wstring& t, bool ja, UINT voll1, UINT schrift1, std::function<void()> f) { const float w = std::min(b0, breite(t, 14, true) + 24); if (cx > x0 && cx + w > x0 + b0) { cx = x0; y1 += S::hoch + 8; } const R4 q{ cx, y1, w, S::hoch }; rund(q, S::knopf, ja ? voll1 : F::ueber, ja ? 1.f : F::hell ? .055f : .11f); if (drauf(q)) rund(q, S::knopf, F::ueber, .06f); if (ja && voll1 == F::wahl && F::hell) ring(q, S::knopf, F::ueber, .16f); text(t, { q.x + 6, q.y, q.w - 12, q.h }, 14, ja ? schrift1 : F::text, M_, ja); knopf(q, std::move(f)); cx += w + 8; };
        marke(L"Kein Wunsch", !an, F::wahl, F::text, [this] { nimmWunsch(L""); }); for (auto& n : wunschSchnell(9)) marke(n, an && n == wuensche.item, F::gelb, F::dunkel, [this, n] { nimmWunsch(n); }); y1 += S::hoch + 12;
        feld({ x0, y1, b0, 36 }, WUNSCH_FELD, L"Anderes Item suchen, zum Beispiel Schutzmaske"); y1 += 36 + 8; const auto frage = trim(eingabe[WUNSCH_FELD]); if (!frage.empty()) { const auto v = wunschTreffer(frage, 6); if (v.empty()) { text(L"Nichts gefunden.", { x0, y1, b0, 30 }, 14, F::matt); y1 += 34; } for (auto& n : v) { const R4 q{ x0 - 8, y1, b0 + 16, 32 }; listenGrund(q, n == wuensche.item); text(n, { x0 + 2, y1, b0, 32 }, 14, F::text, L_, n == wuensche.item); knopf(q, [this, n] { eingabe[WUNSCH_FELD].clear(); fokus = 0; nimmWunsch(n); }); y1 += 32; } }
        return zu(4930, y1 + 4);
    }
    void wunschEnter() { const auto v = wunschTreffer(trim(eingabe[WUNSCH_FELD]), 1); if (!v.empty()) { eingabe[WUNSCH_FELD].clear(); nimmWunsch(v[0]); } } // Enter im Suchfeld nimmt den ersten Treffer
    float baldTafel(float x, float y, float b) {
        const auto& l = baldFrei(); float y1 = auf(4931, x, y, b, L"Bald wieder frei"); const bool leer1 = l.zu.empty() && l.frei.empty();
        if (leer1) { auto* k = karteHier(); return zu(4931, textZ(x, y1, b, k ? L"Hier kennt das SCP-RP-Tool noch keinen Behälter. Schau im Spiel einen an, dann merkt es sich die Stelle." : L"Dafür muss GMod laufen und deine Position an sein.")); }
        auto teil = [&](const std::wstring& t, const std::vector<wunsch::Bald>& v, const std::wstring& nichts) { if (!erste_) voll({ x + E1, y1, b - 2 * E1, 1 }, F::linie); erste_ = true; text(t, { x + E1, y1 + 9, b - 2 * E1, 18 }, 12, F::matt, L_, true); y1 += 30; if (v.empty()) { text(nichts, { x + E1, y1, b - 2 * E1, 26 }, 14, F::matt); y1 += 34; } for (auto& e : v) y1 = baldZeile(x, y1, b, e); erste_ = false; };
        teil(L"Noch gesperrt", l.zu, L"Gerade ist nichts gesperrt."); teil(L"Schon frei", l.frei, L"Gerade ist keiner frei."); y1 = textZ(x, y1, b, L"Sperren von anderen Spielern kennt das Tool erst, wenn du den Behälter angeschaut hast.", F::matt, 12); return zu(4931, y1 - 4);
    }
    float baldZeile(float x, float y, float b, const wunsch::Bald& e) {
        if (!erste_) voll({ x + E1, y, b - 2 * E1, 1 }, F::linie); erste_ = false; const bool an = baldLaeuft(e); const float h = 52, xr = x + b - E1, kb = an ? 84.f : 56.f, zb = 56, tb = xr - kb - zb - 20 - x - E1; taster({ xr - kb, y + 10, kb, S::hoch }, an ? L"Beenden" : L"Los", F::hoch, an ? F::text : F::akz, [this, e, an] { if (an) beendeNavi(); else naviZuSchrank(e); });
        text(baldZeit(e), { xr - kb - 12 - zb, y, zb, h }, 14, e.bis ? F::text : F::gut, R_, true); std::wstring u = e.zone; auto dazu = [&](const std::wstring& t) { if (!t.empty()) u += (u.empty() ? L"" : L", ") + t; }; dazu(baldWeit(e)); if (e.k >= 0) dazu(e.n ? z(e.k) + L" von " + z(e.n) : L"noch nie durchsucht"); text(e.ort, { x + E1, y + 7, tb, 20 }, 14, F::text, L_, an); text(u, { x + E1, y + 28, tb, 18 }, 12, F::matt); return y + h;
    }

    // ---- Menue im Spiel ----
    std::array<char, 200> imWunsch_{};
    void imWunschTeil() {
        const auto vorn = wuensche.an() ? wuensche.item : L"Kein Wunsch"; IG::SetNextItemWidth(imBreit()); IG::SetNextWindowSizeConstraints({ 0, 0 }, { FLT_MAX, 420 * IG::GetStyle().FontScaleDpi }); const bool offen = IG::BeginCombo(E("Wunsch-Item"), Et(u8(vorn).c_str()), ImGuiComboFlags_HeightLargest); imMerk("Wunsch-Item"); std::optional<std::wstring> neu;
        if (offen) { if (IG::IsWindowAppearing()) { imWunsch_.fill(0); IG::SetKeyboardFocusHere(); } IG::SetNextItemWidth(-1); const bool ein = IG::InputTextWithHint(E("##wunschsuche"), Et("Item suchen"), imWunsch_.data(), imWunsch_.size(), ImGuiInputTextFlags_EnterReturnsTrue); imMerk("Wunschsuche"); const auto frage = trim(weit(imWunsch_.data())); const auto v = frage.empty() ? wunschSchnell(12) : wunschTreffer(frage, 12);
            if (frage.empty()) { if (IG::Selectable(E("Kein Wunsch"), !wuensche.an())) neu = L""; imMerk("Kein Wunsch"); IG::Separator(); } if (v.empty()) IG::TextDisabled("%s", Et("Nichts gefunden.")); for (auto& n : v) { if (IG::Selectable(E(u8(n).c_str()), n == wuensche.item)) neu = n; imMerk(u8(n).c_str()); } if (ein && !frage.empty() && !v.empty()) { neu = v[0]; IG::CloseCurrentPopup(); } IG::EndCombo(); }
        if (wuensche.an()) { IG::SameLine(); if (imKnopf("Kein Wunsch##weg")) neu = L""; if (ziel1 && opt.wegweiser && !zielOrt) { auto& c = ziel1->ziel; imGrau(wunschSatz(c.treffer, c.suchen, c.chance)); } } if (neu) nimmWunsch(*neu);
    }
    void imBaldTeil() {
        if (!IG::CollapsingHeader(E("Bald wieder frei"), ImGuiTreeNodeFlags_DefaultOpen)) return; const auto l = baldFrei(); const float k = IG::GetStyle().FontScaleDpi; if (l.zu.empty() && l.frei.empty()) { imGrau(karteHier() ? L"Hier kennt das Tool noch keinen Behälter. Schau im Spiel einen an." : L"Dafür muss GMod laufen und deine Position an sein."); return; }
        const bool w = wuensche.an(); if (!imTabelle("bald", w ? 6 : 5)) return; IG::TableSetupColumn(E("Behälter")); IG::TableSetupColumn(E("Zone"), ImGuiTableColumnFlags_WidthFixed, 92 * k); IG::TableSetupColumn(E("Frei in"), ImGuiTableColumnFlags_WidthFixed, 62 * k); IG::TableSetupColumn(E("Entfernung"), ImGuiTableColumnFlags_WidthFixed, 84 * k); if (w) IG::TableSetupColumn(E("Wunsch"), ImGuiTableColumnFlags_WidthFixed, 84 * k); IG::TableSetupColumn(E("##los"), ImGuiTableColumnFlags_WidthFixed, 72 * k); IG::TableHeadersRow(); int nr = 0; const wunsch::Bald* los = nullptr; bool aus = false;
        for (auto* t : { &l.zu, &l.frei }) for (size_t i = 0; i < std::min<size_t>(4, t->size()); i++) { auto& e = (*t)[i]; IG::PushID(nr); IG::TableNextRow(); imZelle(e.ort); imZelle(e.zone.empty() ? L"-" : e.zone); IG::TableNextColumn(); if (!e.bis) IG::PushStyleColor(ImGuiCol_Text, IM_COL32(95, 208, 104, 255)); imText(baldZeit(e)); if (!e.bis) IG::PopStyleColor(); imZelle(e.meter < 0 ? L"-" : (e.luft ? L"~" : L"") + z((int)std::lround(e.meter)) + L" m", true); if (w) imZelle(e.n ? z(e.k) + L" von " + z(e.n) : L"noch nie", !e.k); IG::TableNextColumn(); const bool an = baldLaeuft(e); if (IG::SmallButton(E(an ? "Beenden" : "Los"))) { if (an) aus = true; else los = &e; } if (nr < 3) imMerk(("Los " + std::to_string(nr)).c_str()); nr++; IG::PopID(); }
        IG::EndTable(); if (aus) beendeNavi(); else if (los) naviZuSchrank(*los);
    }
