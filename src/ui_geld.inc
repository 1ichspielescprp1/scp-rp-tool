    // Seite "Geld": was gerade am meisten bringt. Dazu der Gelddrucker-Rechner (ui_drucker.inc) und die kleine Anzeige ueber GMod. Wird in die Klasse App eingebunden.
public:
    static constexpr int gSteh[] = { 10, 30, 60 }; Zeit gBel = 0, gLeer = 0; bool gSteht = false; int gGefahr_ = -1; Code gCode_ = Code::Unbekannt; float rollGeld = 0;
    void ladeGeld() { std::ifstream f(buch.ordner / L"geld.txt", std::ios::binary); int s = 0; if (f >> gBel >> gLeer >> s) gSteht = s == 1; else gBel = gLeer = 0; const Zeit j = Buch::jetzt(); if (gBel > j) gBel = 0; if (gLeer > j || j - gLeer > 6 * 3600000LL) gSteht = false; }
    void merkeGeld() { std::error_code e; std::filesystem::create_directories(buch.ordner, e); std::ofstream(buch.ordner / L"geld.txt", std::ios::binary | std::ios::trunc) << gBel << ' ' << gLeer << ' ' << (int)gSteht << "\n"; neuMalen(); }
    geld::Beruf gBeruf() const { const auto n = norm(beruf); return n.empty() || istDKlasse(beruf) ? geld::Beruf::DKlasse : n.find(norm(L"Zivilist")) != n.npos ? geld::Beruf::Zivilist : geld::Beruf::Anderer; }
    bool gGefahr() { const Code c = codeJetzt(); if (c != gCode_) { gCode_ = c; gGefahr_ = -1; } return gGefahr_ >= 0 ? gGefahr_ == 1 : c == Code::Gelb || c == Code::Rot; } // Code Yellow kann eine Razzia sein
    drucker::Lage gLage(bool pass, int dauer1) const { auto l = dLage(); l.pass = pass; l.dauer = dauer1; return l; }
    struct { drucker::Lage l; int b = -1; std::array<geld::Plan, 13> eins, zwei; } gErg_; // alle 5 Minuten bis 1 Stunde. eins = als D-Klasse, zwei = als Zivilist
    const auto& gRechne() {
        auto& e = gErg_; const auto l = gLage(true, 3600); const int b = (int)gBeruf(); if (e.b == b && e.l == l) return e; e.l = l; e.b = b;
        for (int i = 0; i <= 12; i++) { e.eins[i] = geld::plan(gLage(false, i * 300), false); e.zwei[i] = geld::plan(gLage(true, i * 300), gBeruf() != geld::Beruf::Zivilist); } return e;
    }
    geld::Eingabe gEingabe() { geld::Eingabe e; e.b = gBeruf(); e.gefahr = gGefahr(); e.mitDrucker = opt.gdruck == 1; e.steht = gSteht; e.jetzt = Buch::jetzt(); e.belohnung = gBel; e.geleert = gLeer; e.spieler = opt.gspieler; e.l = gLage(e.b == geld::Beruf::Zivilist, gSteh[opt.gsteht] * 60); auto& r1 = gRechne(); e.module = (e.b == geld::Beruf::Zivilist ? r1.zwei : r1.eins)[gSteh[opt.gsteht] / 5].m; return e; }
    bool gFaelschen() { auto& q = gRechne(); const int i = gSteh[opt.gsteht] / 5; return gBeruf() == geld::Beruf::DKlasse && q.zwei[i].netto > q.eins[i].netto; }
    std::wstring gTitel(geld::Art a) { using enum geld::Art; switch (a) { case Retten: return L"Geld aus dem Drucker nehmen"; case Leeren: return L"Drucker leeren"; case Ausbrechen: return L"Ausbrechen und die Belohnung holen"; case Aufstellen: return gFaelschen() ? L"Ausweis fälschen, Drucker aufstellen" : L"Drucker aufstellen"; case Muell: return L"Müll zur Presse bringen"; case Garten: return L"Garten"; default: return L"Geh nicht zurück in die Foundation"; } }
    std::wstring gInfo(geld::Art a) { using enum geld::Art; switch (a) { case Retten: return L"Danach den Drucker abschalten und wegtragen. Sonst ist beides weg."; case Leeren: return L"Sonst ist er voll und druckt nicht weiter."; case Ausbrechen: return L"Geschätzt bei " + z(opt.gspieler) + L" Spielern. Geht einmal pro Stunde."; case Aufstellen: return L"In " + z(gSteh[opt.gsteht]) + L" Minuten, Ausweis und Module schon abgezogen."; case Muell: return L"So viel gibt es pro Stück."; case Garten: return L"Zahlt als Zivilist auch 100 statt 40 %."; default: return L"Als D-Klasse druckt der Drucker nur noch 40 %."; } }
    static std::wstring gWann(Zeit in) { return in == 0 ? std::wstring(L"auch jetzt") : in == -1 ? std::wstring(L"nebenbei") : in < 0 ? std::wstring(L"wenn es ruhig ist") : z((in + 59999) / 60000) + L" min"; }
    // Knoepfe zum obersten Schritt
    struct GKnopf { const wchar_t* n; std::function<void()> f; };
    const EigenerOrt* gTor() { auto* k = karten.jetzt(); if (!k) k = karteHier(); if (k) for (auto& o : festeOrte(k->name)) if (o.name.rfind(L"Gate", 0) == 0) return &o; return nullptr; }
    void gStell(bool an) { gSteht = an; gLeer = Buch::jetzt(); merkeGeld(); }
    std::vector<GKnopf> gKnoepfe(const geld::Schritt& s) {
        using enum geld::Art; std::vector<GKnopf> v; switch (s.a) {
        case Retten: v = { { L"Hab ich weggeräumt", [this] { gStell(false); } }, { L"Er steht sicher", [this] { gGefahr_ = 0; neuMalen(); } } }; break;
        case Leeren: v = { { L"Hab ich geleert", [this] { gStell(true); } }, { L"Drucker ist weg", [this] { gStell(false); } } }; break;
        case Ausbrechen: if (!s.in) v = { { L"Hab ich geholt", [this] { gBel = Buch::jetzt(); merkeGeld(); } } }; else v = { { L"Doch nicht geholt", [this] { gBel = 0; merkeGeld(); } } }; if (auto* o = gTor()) v.push_back({ L"Weg zu den Gates", [this, id = o->id] { starteNavi(id); neuMalen(); } }); break;
        case Aufstellen: v = { { L"Steht jetzt", [this] { gStell(true); } }, { L"Ich habe keinen", [this] { opt.gdruck = 0; merkeOptionen(); } } }; break; default: break; } return v;
    }
    std::wstring gAb() { auto& q = gRechne(); if (gBeruf() == geld::Beruf::Zivilist) return L"Du bist schon Zivilist und sparst dir den Ausweis."; for (int i = 1; i <= 12; i++) if (q.zwei[i].netto >= q.eins[i].netto) return L"Der Ausweis lohnt sich ab etwa " + z(i * 5) + L" Minuten."; return L"In 1 Stunde lohnt sich der Ausweis noch nicht."; }
    static constexpr const wchar_t* gFremd = L"Gerechnet wird für D-Klasse und Zivilist. Mit deinem Beruf jetzt bekommst du vor allem Gehalt.";
    static std::wstring gVor(double v) { return (v >= 0 ? L"+" : L"−") + dGeld(std::abs(v)); }
    // ---- die Seite
    void geldSeite(const R4& a) {
        segmentKopf(a); const R4 sicht{ a.x, kopfS, a.w, a.h - kopfS }; auto ro = rollAuf(sicht, rollGeld); const float x = a.x + randS, W = std::min(S::inhalt, a.w - 2 * randS); float y0 = kopfS - rollGeld + 1;
        if (opt.wdruck) { druckerSeite(a, x, y0, W, 0); rollZu(ro, dUnten_ + 12); return; }
        const float l = std::floor((W - 48) * .5f), x2 = x + l + 48, r1 = W - l - 48; float y = y0; const auto e = gEingabe(); const auto v = geld::schritte(e);
        if (v.empty()) { y += umbruch(L"Als D-Klasse gibt es hier mehr", x, y, l, 28, F::text, true) + 10; y += umbruch(gFremd, x, y, l, 14, F::matt) + 24; }
        else {
            const auto& s = v[0]; const bool rot1 = s.a == geld::Art::Retten; text(s.in > 0 ? L"Als Nächstes in " + dauer((s.in + 999) / 1000) : std::wstring(L"Jetzt machen"), { x, y, l, 22 }, 14, F::matt); y += 24; y += umbruch(gTitel(s.a), x, y, l, 28, F::text, true) + 2;
            if (s.wert >= 0) { ziffern(dGeld(s.wert), x - 3, y, 72, rot1 ? F::rot : opt.layout == L_D2 || !F::hell ? F::gelb : F::text); y += 92; } y += umbruch(gInfo(s.a), x, y, l, 14, F::matt) + 16; float kx = x; bool erst = true;
            for (auto& k : gKnoepfe(s)) { const float w = breite(k.n, 14, true) + 32; if (kx > x && kx + w > x + l) { kx = x; y += S::hoch + 8; } taster({ kx, y, w, S::hoch }, k.n, erst ? F::gelb : F::hoch, erst ? F::dunkel : F::text, k.f); kx += w + 10; erst = false; } if (!erst) y += S::hoch + 28;
            if (v.size() > 1) { text(L"Danach", { x, y, l, 24 }, 17, F::text, L_, true); y += 28; }
            for (size_t i = 1; i < v.size(); i++) { const auto& q = v[i]; const std::wstring t = gTitel(q.a), in = gInfo(q.a), w = q.wert >= 0 ? dGeld(q.wert) : L""; const float vb = 84, rb = q.wert >= 0 ? 84.f : 0.f, tb = l - vb - rb - 10, h1 = hoehe(t, 14, tb, true), h2 = hoehe(in, 12, tb), h = h1 + h2 + 24;
                umbruch(gWann(q.in), x, y + 12, vb - 10, 12, F::matt); umbruch(t, x + vb, y + 11, tb, 14, F::text, true); umbruch(in, x + vb, y + 12 + h1, tb, 12, F::matt); if (!w.empty()) text(w, { x + l - rb, y + 10, rb, 24 }, 17, F::text, R_, true); y += h; voll({ x, y, l, 1 }, F::linie); }
            y += 28;
        }
        y = auf(840, x, y, l, L"Womit gerechnet wird"); { const float h = zeile(x, y, l, L"Beruf", L"Vom Bildschirm gelesen.", 180); text(beruf.empty() ? std::wstring(L"Noch nicht gelesen") : beruf, { x + l - E1 - 170, y, 170, h }, 14, F::matt, R_); y += h; }
        y = wahlZ(x, y, l, L"Lage", L"Kommt vom Code. Bei einer Razzia stell auf Gefahr.", { L"Ruhig", L"Gefahr" }, e.gefahr, [this](int i) { gGefahr_ = i; neuMalen(); });
        y = schieberZ(x, y, l, 840, L"Spieler online", z(opt.gspieler), (opt.gspieler - 10) / 110.f, [this](float w) { opt.gspieler = 10 + (int)std::lround(w * 22) * 5; });
        y = schalterZ(x, y, l, L"Mit Drucker rechnen", L"Aus, wenn du keinen hast.", opt.gdruck == 1, [this](bool an) { opt.gdruck = an; merkeOptionen(); }); y = zu(840, y); const float unten = y;
        // rechts: Drucker
        y = y0; const auto& g = gRechne(); const int k = gSteh[opt.gsteht] / 5; const bool ziv = gBeruf() == geld::Beruf::Zivilist; y += umbruch(L"Drucker: Als Zivilist gibt es 2,5-mal so viel", x2, y, r1, 17, F::text, true) + 12;
        text(L"Wie lange bleibt er wohl stehen?", { x2, y, r1, 20 }, 14, F::matt); y += 26; y = reihe(x2, y, r1, { L"10 min", L"30 min", L"60 min" }, opt.gsteht, [this](int i) { opt.gsteht = i; merkeOptionen(); }, key1(L"gsteht")) + 14;
        struct O { std::wstring t; const geld::Plan* p; bool ziv; }; O o[2] = { { ziv ? L"Als Zivilist drucken" : L"Erst Ausweis fälschen, dann drucken", &g.zwei[k], true }, { L"Als D-Klasse drucken", &g.eins[k], false } }; if (o[1].p->netto > o[0].p->netto) std::swap(o[0], o[1]);
        for (int i = 0; i < 2; i++) { const std::wstring w = gVor(o[i].p->netto), was = o[i].ziv && !ziv ? L"100 % vom Geld, der Ausweis kostet 1000 $" : o[i].ziv ? L"100 % vom Geld" : L"40 % vom Geld", mo = L"Module: " + dNamen(o[i].p->m); const int gr = i ? 22 : 38; const float wb = breite(w, gr, true) + 8, tb = r1 - wb - 12, h1 = hoehe(o[i].t, i ? 14 : 17, tb, true), h2 = hoehe(was, 12, tb), h3 = hoehe(mo, 12, tb), h = h1 + h2 + h3 + 26;
            voll({ x2, y, r1, 1 }, F::linie); umbruch(o[i].t, x2, y + 11, tb, i ? 14 : 17, i ? F::matt : F::text, true); umbruch(was, x2, y + 13 + h1, tb, 12, F::matt); umbruch(mo, x2, y + 13 + h1 + h2, tb, 12, F::matt); text(w, { x2 + r1 - wb, y, wb, h }, gr, i ? F::matt : opt.layout == L_D2 || !F::hell ? F::gelb : F::text, R_, true); y += h; }
        voll({ x2, y, r1, 1 }, F::linie); y += 16; y = gKurve(x2, y, r1, 190, k) + 10; y += umbruch(gAb(), x2, y, r1, 14, F::text) + 4; y += umbruch(L"Alles, was du kaufst, ist abgezogen. Nur der Preis vom Drucker fehlt, den kennt das Tool nicht.", x2, y, r1, 12, F::matt) + 24;
        y = auf(841, x2, y, r1, L"Über GMod"); y = schalterZ(x2, y, r1, L"Nächsten Schritt zeigen", L"Erscheint, sobald dein Drucker steht oder du die Belohnung geholt hast.", opt.geldan == 1, [this](bool an) { opt.geldan = an; merkeOptionen(); }); y = schieberZ(x2, y, r1, 841, L"Größe", z(opt.ggroesse) + L" %", (opt.ggroesse - 60) / 190.f, [this](float w) { opt.ggroesse = 60 + (int)std::lround(w * 19) * 10; }); y = zu(841, y); y = timerVorschau(x2, y, r1, geldInhalt(true), 5);
        rollZu(ro, std::max(y, unten) + 12);
    }
    void segmentKopf(const R4& a) { seitenkopf(a, L"Geld", opt.wdruck ? L"Welche Module sich im Gelddrucker lohnen" : L"Was gerade am meisten bringt", 300); segmente(a, { L"Jetzt", L"Gelddrucker" }, opt.wdruck, [this](int i) { opt.wdruck = i; rollGeld = 0; merkeOptionen(); }); }
    float gKurve(float x, float y, float b, float h, int k) {
        const auto& g = gRechne(); double u = 0, o = 1000; for (int i = 0; i <= 12; i++) for (auto* p1 : { &g.eins[i], &g.zwei[i] }) { u = std::min(u, p1->netto); o = std::max(o, p1->netto); } const double st = o - u > 12000 ? 5000 : o - u > 5000 ? 2000 : 1000; u = std::floor(u / st) * st; o = std::ceil(o / st) * st;
        const float l = 62, r2 = 66, hb = h - 22, bb = b - l - r2; auto X = [&](int i) { return x + l + bb * i / 12; }; auto Y = [&](double v) { return y + 6 + (hb - 6) * float((o - v) / (o - u)); };
        for (double v = u; v <= o + 1; v += st) { voll({ x + l, Y(v), bb, 1 }, v == 0 ? F::matt : F::linie, v == 0 ? .6f : 1.f); text(v < 0 ? L"−" + dGeld(-v) : dGeld(v), { x, Y(v) - 9, l - 8, 18 }, 11, F::matt, R_); } for (int m : { 0, 15, 30, 45, 60 }) text(z(m) + L" min", { X(m / 5) - 30, y + hb + 4, 60, 18 }, 11, F::matt, M_);
        voll({ X(k) - .5f, y, 1, hb }, F::text, .5f); const UINT akz = opt.layout == L_D2 || !F::hell ? F::gelb : F::text; for (int n = 0; n < 2; n++) { auto& v = n ? g.zwei : g.eins; const UINT f = n ? akz : K::grau; for (int i = 0; i < 12; i++) rt_->DrawLine({ X(i), Y(v[i].netto) }, { X(i + 1), Y(v[i + 1].netto) }, p(f), n ? 2.5f : 2.f); rt_->FillEllipse({ { X(k), Y(v[k].netto) }, 5, 5 }, p(f)); text(n ? L"Zivilist" : L"D-Klasse", { X(12) + 10, Y(v[12].netto) - 10, r2 - 10, 20 }, 12, n ? F::text : F::matt); } return y + h;
    }
    // ---- die kleine Anzeige ueber GMod
    bool geldDa() { return gBeruf() != geld::Beruf::Anderer && (gSteht || (gBel && Buch::jetzt() - gBel < geld::stunde)); }
    TimerInhalt geldInhalt(bool beispiel = false) { // braucht die Sperre
        auto e = gEingabe(); if (beispiel && !geldDa()) { e.b = geld::Beruf::DKlasse; e.gefahr = false; e.steht = true; e.geleert = e.jetzt - 100000; e.belohnung = e.jetzt - 2150000; } const auto v = geld::schritte(e); TimerInhalt t; t.sy = 0xE8C7; if (v.empty()) return t; const auto& s = v[0]; t.rot = s.a == geld::Art::Retten; t.name = s.a == geld::Art::Ausbrechen ? L"Belohnung holen" : gTitel(s.a);
        t.zahl = s.in > 0 ? dauer((s.in + 999) / 1000) : dGeld(std::max(0, s.wert)); if (e.steht) { const Zeit in = geld::leerenIn(e); if (s.a != geld::Art::Leeren && !t.rot) t.z.push_back({ L"Drucker leeren in", dauer((in + 999) / 1000) }); if (s.in > 0) t.z.push_back({ L"Im Drucker", dGeld(geld::drin(e.l, e.module, e.jetzt - e.geleert)) }); const double ganz = std::max<double>(1, double(in + e.jetzt - e.geleert)); if (s.a == geld::Art::Leeren) t.teil = (int)std::clamp(100. * double(e.jetzt - e.geleert) / ganz, 0., 100.); }
        if (const Zeit in = geld::belohnungIn(e); in && s.a != geld::Art::Ausbrechen && e.b == geld::Beruf::DKlasse) t.z.push_back({ L"Belohnung frei in", dauer((in + 999) / 1000) }); return t;
    }
    // ---- im Menue im Spiel
    void imGeld() {
        const auto e = gEingabe(); const auto v = geld::schritte(e); if (v.empty()) imGrau(gFremd); else {
            const auto& s = v[0]; IG::SeparatorText(Et(s.in > 0 ? "Als Nächstes" : "Jetzt machen")); imText(gTitel(s.a)); if (s.wert >= 0) imRechts(dGeld(s.wert)); if (s.in > 0) { imGrau(L"Noch"); imRechts(dauer((s.in + 999) / 1000)); } imGrau(gInfo(s.a)); bool erst = true; for (auto& k : gKnoepfe(s)) { if (!erst) IG::SameLine(); erst = false; if (imKnopf(u8(k.n).c_str())) k.f(); }
            if (v.size() > 1 && imTabelle("gdanach", 3)) { IG::TableSetupColumn(E("Danach"), ImGuiTableColumnFlags_WidthStretch, 3); IG::TableSetupColumn(E("Wann"), ImGuiTableColumnFlags_WidthStretch, 1.3f); IG::TableSetupColumn(E("Bringt"), ImGuiTableColumnFlags_WidthStretch, .8f); IG::TableHeadersRow(); for (size_t i = 1; i < v.size(); i++) { IG::TableNextRow(); imZelle(gTitel(v[i].a)); imZelle(gWann(v[i].in), true); imZelle(v[i].wert >= 0 ? dGeld(v[i].wert) : L""); } IG::EndTable(); }
        }
        int ge = e.gefahr; if (imListe("Lage", ge, { L"Ruhig", L"Gefahr" })) gGefahr_ = ge; if (IG::IsItemHovered()) IG::SetTooltip("%s", u8(T(L"Kommt vom Code. Bei einer Razzia stell auf Gefahr.")).c_str()); imRegler("Spieler online", opt.gspieler, 10, 120, "%d"); imSchalter("Mit Drucker rechnen", opt.gdruck);
        IG::SeparatorText(Et("Drucker aufstellen")); imListeOpt("Bleibt stehen", opt.gsteht, { L"10 min", L"30 min", L"60 min" }); const auto& g = gRechne(); const int k = gSteh[opt.gsteht] / 5; const bool ziv = gBeruf() == geld::Beruf::Zivilist; for (int i = 0; i < 2; i++) { const auto& q = i ? g.eins[k] : g.zwei[k]; imText(i ? L"Als D-Klasse drucken" : ziv ? L"Als Zivilist drucken" : L"Erst Ausweis fälschen, dann drucken"); imRechts(gVor(q.netto)); imGrau(L"Module: " + dNamen(q.m)); } imGrau(gAb());
        IG::Spacing(); const bool auf1 = IG::CollapsingHeader(E("Gelddrucker genau")); imMerk("Gelddrucker genau"); if (auf1) imDrucker();
    }
