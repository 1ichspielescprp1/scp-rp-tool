    // Timer, Wege und Mitlesen: links die Liste mit Schaltern, rechts die Einstellungen dazu. Dazu Codes (unter Chancen) und Wegweiser (unter Navi). Wird in die Klasse App eingebunden.
    Zeit hintergrund_ = 0; size_t hintergrundN_ = (size_t)-1;
    ID2D1Bitmap* spielBild() { // der letzte eigene Screenshot, damit man den Timer vor dem echten Spiel sieht
        if (hintergrundN_ != buch.liste.size()) { hintergrundN_ = buch.liste.size(); hintergrund_ = 0; std::error_code e; for (auto i = buch.liste.rbegin(); i != buch.liste.rend(); ++i) if (std::filesystem::exists(buch.bild(i->id), e)) { hintergrund_ = i->id; break; } }
        return hintergrund_ ? foto(hintergrund_) : nullptr;
    }
    // Beide malen Zeilen in die Tafel, die gerade offen ist. Auch die Einstellungen benutzen sie.
    float meldeTeil(float x, float y, float b) {
        y = schalterZ(x, y, b, L"Ton bei einem Fund", L"", opt.klang, [this](bool w) { opt.klang = w; if (w) ton(opt.laut); merkeOptionen(); });
        if (opt.klang) y = schieberZ(x, y, b, 7, L"Lautstärke", z(opt.laut) + L" %", opt.laut / 100.f, [this](float w) { opt.laut = (int)std::lround(w * 20) * 5; });
        return schalterZ(x, y, b, L"Raum leuchtet bei einem Fund", L"", opt.licht, [this](bool w) { opt.licht = w; merkeOptionen(); });
    }
    float klebeTeil(float x, float y, float b) {
        auto ecke = [this](int o) { return [this, o](int i) { opt.ecke = o + i; merkeOptionen(); vorneHalten(); }; };
        y += zeile(x, y, b, L"Ecke über GMod"); y = reihe(x + E1, y, b - 2 * E1, { L"Oben links", L"Oben rechts" }, opt.ecke, ecke(0)) + 6; y = reihe(x + E1, y, b - 2 * E1, { L"Unten links", L"Unten rechts" }, opt.ecke - 2, ecke(2)) + 12;
        return schieberZ(x, y, b, 6, L"Größe über GMod", z(opt.kleb) + L" %", (opt.kleb - 20) / 25.f, [this](float w) { opt.kleb = 20 + (int)std::lround(w * 25); });
    }
    // Grosse Anzeige oben auf einer Seite: kleine Zeile mit Punkt, grosser Wert, Erklaerung. teil 0 bis 1 = Balken darunter
    float held(float x, float y, float b, UINT f, const std::wstring& oben1, const std::wstring& wert, const std::wstring& unter, int g = 28, float teil = -1) {
        const float tb = b - 40, uh = hoehe(unter, 14, tb), wh = g > 33 ? 52.f : 42.f, h = 44 + wh + uh + 18 + (teil >= 0 ? 16 : 0); tafel({ x, y, b, h }); rt_->FillEllipse({ { x + 24, y + 27 }, 4, 4 }, p(f));
        text(oben1, { x + 36, y + 17, tb - 16, 20 }, 14, F::matt); int g1 = g; while (g1 > 17 && breite(wert, g1, true) > tb) g1 -= 2; text(wert, { x + 20, y + 40, tb, wh }, g1, F::text, L_, true); umbruch(unter, x + 20, y + 42 + wh, tb, 14, F::matt); if (teil >= 0) balkenLeer({ x + 20, y + h - 20, tb, 6 }, teil, f); return y + h + S::abstand;
    }
    std::wstring ruhtText() const { return L"Ruht, weil dein Beruf gerade " + beruf + L" ist."; }
    void segmente(const R4& a, const std::vector<std::wstring>& n, int an, std::function<void(int)> f) { const float w = reiheB(n); reihe(a.x + a.w - randS - w, 32, w, n, an, std::move(f), 4711 + n.size()); }
    void chancenKopf(const R4& a, int an) { seitenkopf(a, L"Chancen", L"", 420); segmente(a, { L"Items", L"Zonen", L"Codes", L"Vergleich" }, an, [this](int i) { if (i == 2) zuWerkzeug(11); else if (i == 3) geheZu(Ansicht::Vergleich); else geheZu(i ? Ansicht::Zonen : Ansicht::Items); }); }
    void naviKopf(const R4& a, int an) { seitenkopf(a, L"Navi", L"", 360); segmente(a, { L"Meine Orte", L"Nächster Behälter" }, an, [this](int i) { if (i) zuWerkzeug(10); else geheZu(Ansicht::Navi); }); }
    void werkzeugSeite(const R4& a) {
        if (werkzeug == 12) { leistSeite(a); return; }
        struct W { const wchar_t* n; std::wstring st; bool an; std::function<void()> um; }; const TimerInhalt ti = timerInhalt(); const Zeit jz = Buch::jetzt(); const bool ru = ruht(); const bool eng = a.w < 900;
        static const wchar_t* ecken[] = { L"oben links", L"oben rechts", L"unten links", L"unten rechts" };
        const W ws[] = {
            { L"Such-Timer", !opt.timer ? L"Aus" : ru ? L"Ruht, keine D-Klasse" : !letzteSuche() ? L"Noch keine Suche" : L"Zuletzt vor " + (jz - letzteSuche() < 6 * 3600000LL ? dauer((jz - letzteSuche()) / 1000) : L"über 6 Stunden"), (bool)opt.timer, [this] { opt.timer = !opt.timer; if (tasten2) tasten2(); merkeOptionen(); } },
            { L"Weg aufzeichnen", nimmtAuf ? L"Läuft seit " + dauer((jz - wege.back().start) / 1000) : ru ? L"Ruht, keine D-Klasse" : wege.empty() ? L"Noch nichts" : z((int)wege.size()) + (wege.size() == 1 ? L" Aufzeichnung" : L" Aufzeichnungen"), nimmtAuf, [this] { aufnahme(!nimmtAuf); } },
            { L"NLR-Timer", !opt.nlr ? L"Aus" : lebt == Leben::Tot ? L"Du bist tot" : lebt == Leben::Sterbend ? L"Du liegst im Sterben" : lebt == Leben::Bewusstlos ? L"Du bist bewusstlos" : nlrLaeuft() ? L"Noch " + nlrRest() : L"Keine Sperre", (bool)opt.nlr, [this] { opt.nlr = !opt.nlr; merkeOptionen(); } },
            { L"Position immer an", !opt.position ? L"Aus" : st.position ? L"Ist gerade an" : L"Ab dem nächsten Start", (bool)opt.position, [this] { opt.position = !opt.position; merkeOptionen(); schreibeStart(); } },
            { L"Karte über GMod", klebt() ? L"Klebt " + std::wstring(ecken[opt.ecke]) : L"Aus", klebt(), [this] { opt.vorne = klebt() ? 0 : 2; merkeOptionen(); vorneHalten(); } },
            { L"Fund-Meldung", opt.klang && opt.licht ? L"Ton und Leuchten" : opt.klang ? L"Nur Ton" : opt.licht ? L"Nur Leuchten" : L"Aus", opt.klang || opt.licht, [this] { const bool an1 = opt.klang || opt.licht; opt.klang = opt.licht = !an1; merkeOptionen(); } },
            { L"", L"", false, {} }, // frei
            { L"Nur als D-Klasse", !opt.beruf ? L"Aus" : beruf.empty() ? L"Noch nicht gelesen" : beruf + (eng ? L"" : ru ? L", ruht" : L", zählt mit"), (bool)opt.beruf, [this] { opt.beruf = !opt.beruf; merkeOptionen(); pruefeBeruf(); } },
            { L"Breach-Timer", breachStand(), (bool)opt.breach, [this] { opt.breach = !opt.breach; merkeOptionen(); } },
            { L"Andere SCPs", andereStand(), (bool)opt.andere, [this] { opt.andere = !opt.andere; merkeOptionen(); } },
            { L"Wegweiser", wegweiserStand(), (bool)opt.wegweiser, [this] { opt.wegweiser = !opt.wegweiser; wegweiserSelbst(); merkeOptionen(); } },
            { L"Statistik", statistikStand(), false, {} }, { L"", L"", false, {} },
            { L"Code-Uhr", !opt.cuhr ? L"Aus" : codeDa() ? std::wstring(codeName(codes.jetzt.c)) + L" " + codeSeit() : L"Noch kein Code gelesen", (bool)opt.cuhr, [this] { opt.cuhr = !opt.cuhr; merkeOptionen(); } } }; // ohne um: nur zum Ansehen, kein Schalter
        constexpr int wn = (int)std::size(ws); werkzeug = std::clamp(werkzeug, 0, wn - 1); /* 12 = FPS und Ping, steht oben */ if (werkzeug == 4) werkzeug = 0; const Bereich be = abschnitt(); const float x0 = a.x + randS, W1 = a.w - 2 * randS;
        if (be == B_Chancen || be == B_Navi) { // eine Seite ohne Liste
            const float b = std::min(W1, be == B_Navi ? 720.f : S::inhalt); const Roll q = rollAuf({ x0 - 4, kopfS, W1 + 24, a.h - kopfS }, rollItems); float y = kopfS - rollItems + 2; y = be == B_Navi ? naechsterSeite(x0, y, W1, ws[10].um) : statistikSeite(x0, y, b); rollZu(q, y); blende(1, 200 + werkzeug, { a.x, kopfS, a.w, a.h }); if (be == B_Navi) naviKopf(a, 1); else chancenKopf(a, 2); return;
        }
        static const std::vector<int> listen[] = { { 0, 2, 13, 8, 9 }, { 1 }, { 5, 7, 3 } }; auto& li = listen[be == B_Timer ? 0 : be == B_Wege ? 1 : 2]; seitenkopf(a, be == B_Timer ? L"Timer" : be == B_Wege ? L"Wege" : L"Mitlesen");
        const float lb = eng ? 228.f : 256.f, zh = 56; float y = kopfS;
        for (int i : li) {
            auto& w = ws[i]; const R4 q{ x0 - 12, y, lb, zh }; y += zh + 4; listenGrund(q, werkzeug == i); const float tb = q.w - 76; const bool rot1 = (i == 1 && nimmtAuf) || (i == 2 && opt.nlr && (nlrLaeuft() || lebt > Leben::Schlaf)), ruht1 = ru && opt.beruf && (i == 7 || i == 1 || (i == 0 && opt.timer));
            text(w.n, { q.x + 12, q.y + 8, tb, 20 }, 14, F::text, L_, werkzeug == i); text(w.st, { q.x + 12, q.y + 29, tb, 18 }, 12, rot1 ? F::rot : ruht1 ? F::warn : F::matt); knopf(q, [this, i] { zuWerkzeug(i); });
            wippe(q.x + q.w - 12, q.y + zh / 2 - 12, w.an, 900 + i); knopf({ q.x + q.w - 60, q.y, 60, zh }, [this, i, f = w.um] { zuWerkzeug(i); f(); });
        }
        const float x = x0 + lb + S::abstand, ganz = a.x + a.w - randS - x; float b = std::min(ganz, 640.f);
        const int art1 = werkzeug == 0 ? 0 : werkzeug == 8 ? 1 : werkzeug == 9 ? 2 : werkzeug == 13 ? 4 : -1; const TimerInhalt bi = art1 == 4 ? codeInhalt(true) : art1 == 1 ? breachInhalt(true) : art1 == 2 ? andereInhalt(true) : ti; const bool neben = art1 >= 0 && ganz >= 700; if (neben) { b = std::min(440.f, ganz - 324); timerVorschau(x + b + S::abstand, kopfS, ganz - b - S::abstand, bi, art1); }
        const Roll q = rollAuf({ x - 4, kopfS, b + (neben ? 16.f : 22.f), a.h - kopfS }, rollItems); y = kopfS - rollItems + 1;
        switch (werkzeug) {
        case 0: if (!neben) y = timerVorschau(x, y, b, bi, 0); y = timerSeite(x, y, b); break;
        case 13: if (!neben) y = timerVorschau(x, y, b, bi, 4); y = codeUhrSeite(x, y, b); break;
        case 1: y = wegSeite(x, y, b); break;
        case 2: y = nlrSeite(x, y, b); break;
        case 3: y = positionSeite(x, y, b); break;
        case 5: { float y1 = auf(450, x, y, b, L"Wenn du etwas findest"); y = zu(450, meldeTeil(x, y1, b)); break; }

        case 8: if (!neben) y = timerVorschau(x, y, b, bi, 1); y = breachSeite(x, y, b); break;
        case 9: y = andereSeite(x, y, b); if (!neben) y = timerVorschau(x, y, b, bi, 2); break;
        default: y = berufSeite(x, y, b); }
        rollZu(q, y); blende(1, 200 + werkzeug, { x - 4, kopfS - 4, a.x + a.w - x + 4, a.h });
    }
    bool listeWeg_ = false; // "Liste leeren" schon einmal gedrueckt
    float timerSeite(float x, float y, float b) {
        auto an = [this](int& v) { return [this, &v](bool w) { v = w; merkeOptionen(); }; };
        float y1 = auf(400, x, y, b, L"Zeit"); if (ruht()) y1 = textZ(x, y1, b, ruhtText(), F::warn); y1 = textZ(x, y1, b, L"Zeigt über GMod, wie lange deine letzte Suche her ist. GMod muss dafür randlos oder im Fenster laufen.");
        y1 = wahlZ(x, y1, b, L"Art", L"", { L"Stoppuhr", L"Countdown" }, opt.tart, [this](int i) { opt.tart = i; if (i && !opt.tziel) opt.tziel = 5; merkeOptionen(); });
        const int mi = opt.tart; y1 = schieberZ(x, y1, b, 10, opt.tart ? L"Zeit" : L"Farbe wechselt nach", !opt.tziel ? L"nie" : z(opt.tziel) + (opt.tziel == 1 ? L" Minute" : L" Minuten"), (opt.tziel - mi) / float(60 - mi), [this, mi](float w) { opt.tziel = mi + (int)std::lround(w * (60 - mi)); });
        if (opt.tziel) y1 = schalterZ(x, y1, b, L"Ton, wenn die Zeit um ist", L"", opt.tton, [this](bool w) { opt.tton = w; if (w) ton(opt.laut); merkeOptionen(); });
        y1 = knopfZ(x, y1, b, L"Von Hand", timerTasteGeht ? L"Im Spiel: Strg+Alt+T" : L"Strg+Alt+T ist schon von einem anderen Programm belegt.", L"Neu starten", [this] { timerHand = Buch::jetzt(); }); y = zu(400, y1);
        y1 = auf(401, x, y, b, L"Das steht drin"); y1 = schalterZ(x, y1, b, L"Name vom Behälter", L"", opt.tname, an(opt.tname)); y1 = schalterZ(x, y1, b, L"Diese Stelle zuletzt", L"Wann du hier zuletzt durchsucht hast.", opt.tstelle, an(opt.tstelle));
        y1 = schalterZ(x, y1, b, L"Heute", L"Suchen und Funde von heute.", opt.theute, an(opt.theute)); y1 = schalterZ(x, y1, b, L"Uhrzeit", L"", opt.tuhr, an(opt.tuhr));
        y1 = wahlZ(x, y1, b, L"Andere Stellen", L"", { L"Keine", L"1", L"3", L"5" }, opt.tliste >= 5 ? 3 : opt.tliste >= 3 ? 2 : opt.tliste ? 1 : 0, [this](int i) { static const int n[] = { 0, 1, 3, 5 }; opt.tliste = n[i]; merkeOptionen(); }); y = zu(401, y1);
        y1 = auf(402, x, y, b, L"Aussehen"); y1 = schieberZ(x, y1, b, 11, L"Größe", z(opt.tgroesse) + L" %", (opt.tgroesse - 60) / 190.f, [this](float w) { opt.tgroesse = 60 + (int)std::lround(w * 19) * 10; });
        y1 = schieberZ(x, y1, b, 12, L"Hintergrund", !opt.tgrund ? L"unsichtbar" : z(opt.tgrund) + L" %", opt.tgrund / 100.f, [this](float w) { opt.tgrund = (int)std::lround(w * 20) * 5; });
        y1 = wahlZ(x, y1, b, L"Farbe der Zeit", L"", { L"Normal", L"Akzent", L"Eigene" }, opt.tfarbe, [this](int i) { opt.tfarbe = i; merkeOptionen(); });
        if (opt.tfarbe == 2) y1 = schieberZ(x, y1, b, 13, L"Eigene Farbe", L"", opt.tfton / 359.f, [this](float w) { opt.tfton = (int)std::lround(w * 359); }, true);
        y1 = schalterZ(x, y1, b, L"Nur, wenn GMod vorne ist", L"", opt.tnur, an(opt.tnur)); return zu(402, y1);
    }
    // Dein Bildschirm in klein. Der Timer laesst sich darin mit der Maus an seinen Platz ziehen.
    float timerVorschau(float x, float y, float b, const TimerInhalt& i, int art) { // art: 0 = Such-Timer, 1 = Breach-Timer, 2 = andere SCPs, 3 = FPS und Ping
        int &ox = art == 5 ? opt.gx : art == 4 ? opt.cx : art == 3 ? opt.lx : art == 2 ? opt.ax : art ? opt.bx : opt.tx, &oy = art == 5 ? opt.gy : art == 4 ? opt.cy : art == 3 ? opt.ly : art == 2 ? opt.ay : art ? opt.by : opt.ty; const int gr = art == 5 ? opt.ggroesse : art == 4 ? opt.cgroesse : art == 3 ? opt.lgroesse : art == 2 ? opt.agroesse : art ? opt.bgroesse : opt.tgroesse; const bool an1 = art == 5 ? opt.geldan : art == 4 ? opt.cuhr : art == 3 ? opt.leist && opt.lwas : art == 2 ? opt.andere : art ? opt.breach : opt.timer;
        MONITORINFO mi{ sizeof mi }; HMONITOR sm = spielSchirm(); float sw = 1920, sh = 1080, dp = 1; if (sm && GetMonitorInfoW(sm, &mi)) { sw = float(mi.rcMonitor.right - mi.rcMonitor.left); sh = float(mi.rcMonitor.bottom - mi.rcMonitor.top); UINT dx = 96, dy; GetDpiForMonitor(sm, MDT_EFFECTIVE_DPI, &dx, &dy); dp = dx / 96.f; }
        float y1 = auf(409, x, y, b, L"Vorschau") + 12; const float qb = b - 2 * E1; const R4 q{ x + E1, y1, qb, qb * sh / sw };
        if (auto* f = spielBild()) { auto g = f->GetSize(); float w = g.width, h = g.height, v = q.w / q.h; if (w / h > v) w = h * v; else h = w / v; const auto aus = D2D1::RectF((g.width - w) / 2, (g.height - h) / 2, (g.width + w) / 2, (g.height + h) / 2); imRund(q, 8, [&] { rt_->DrawBitmap(f, r(q), 1, D2D1_BITMAP_INTERPOLATION_MODE_LINEAR, aus); }); } else rund(q, 8, F::hell ? 0xC7C7CC : 0x1C1C1E);
        ring(q, 8, F::linie); y1 = q.y + q.h; D2D1_MATRIX_3X2_F alt; rt_->GetTransform(&alt); auto mal = [&](float k, float px, float py) { return D2D1::Matrix3x2F(k, 0, 0, k, px, py) * *D2D1::Matrix3x2F::ReinterpretBaseType(&alt); };
        if (!an1) { rund(q, 8, 0x000000, .55f); text(art == 4 ? L"Die Uhr ist aus" : art == 5 ? L"Die Anzeige ist aus" : art == 3 ? opt.leist ? L"Nichts ausgewählt" : L"Die Anzeige ist aus" : art == 2 ? L"Die Liste ist aus" : L"Der Timer ist aus", q, 15, 0xFFFFFF, M_, true); return zu(409, y1 + 12); }
        const auto lw = art == 3 ? leistZeig(true) : LeistWerte{}; const auto lb = art == 3 ? leistBild(lw) : LBild{}; const auto m0 = art == 3 ? D2D1::SizeF(lb.w, lb.h) : art == 4 ? codeMass(i) : timerMass(i); auto malT = [&] { if (art == 3) maleLeist(lw, lb); else if (art == 4) maleCode(i, m0); else maleTimer(i, m0); }; const auto m = m0; const float k = q.w / sw * dp * gr / 100, w = m.width * k, h = m.height * k, fx = std::max(1.f, q.w - w), fy = std::max(1.f, q.h - h); const R4 t{ q.x + fx * ox / 1000, q.y + fy * oy / 1000, w, h };
        rt_->PushAxisAlignedClip(r(q), D2D1_ANTIALIAS_MODE_ALIASED); rt_->SetTransform(mal(k, t.x, t.y)); malT(); rt_->SetTransform(alt); ring({ t.x - 3, t.y - 3, t.w + 6, t.h + 6 }, std::min(12.f, 20 * k + 3), drauf(q) || reglerNr_ == 14 ? F::gelb : 0xFFFFFF, drauf(q) || reglerNr_ == 14 ? 1.f : .35f, 1.5f); rt_->PopAxisAlignedClip();
        regler_.push_back({ 14, q, 0, 1, {}, [this, q, w, h, fx, fy, &ox, &oy](float px, float py) { auto fang = [](float v) { int n = (int)std::lround(std::clamp(v, 0.f, 1.f) * 1000); for (int c : { 0, 500, 1000 }) if (std::abs(n - c) < 18) n = c; return n; }; ox = fang((px - q.x - w / 2) / fx); oy = fang((py - q.y - h / 2) / fy); }, folge_++, q, 0, &ox, &oy });
        const std::wstring zieh = art == 4 ? L"Zieh die Uhr an ihren Platz." : art == 3 || art == 5 ? L"Zieh die Anzeige an ihren Platz." : art == 2 ? L"Zieh die Liste an ihren Platz." : L"Zieh den Timer an seinen Platz.", auch = art >= 2 ? L" Sie steht" : L" Er steht";
        y1 = textZ(x, y1, b, zieh + (art == 4 && !codeDa() ? L" Das hier ist ein Beispiel." : art == 2 && andereListe().empty() ? L" Das hier sind Beispiele." : L"") + (st.gmodDa && !demo ? auch + L" gerade auch auf dem GMod-Bildschirm, wenn das SCP-RP-Tool auf einem anderen Bildschirm ist." : L""));
        // darunter in echter Groesse, damit man Schrift und Farben beurteilen kann
        const float k1 = std::min(gr / 100.f, (q.w - 24) / m.width), eh = m.height * k1 + 24; const R4 e{ q.x, y1 + 4, q.w, eh }; if (e.y + e.h > H - 24 && rollItems == 0 && b < 420) return zu(409, y1);
        imRund(e, 8, [&] { voll({ e.x, e.y, e.w / 2, e.h }, 0x5E6467); voll({ e.x + e.w / 2, e.y, e.w / 2, e.h }, 0x24282B); }); // heller und dunkler Grund, wie im Spiel
        rt_->SetTransform(mal(k1, e.x + (e.w - m.width * k1) / 2, e.y + 12)); malT(); rt_->SetTransform(alt); return zu(409, e.y + e.h + 12);
    }
    float fremdeWege(float x, float y, float b) { // Aufzeichnungen, die live von anderen gekommen sind, die neuesten zuerst
        for (auto& [id, k] : kollegen) {
            if (k.wege.empty() || !zaehlt(id)) continue; const int nr = 430 + (int)(idZahl(id) % 60); float y1 = auf(nr, x, y, b, L"Aufzeichnungen von " + k.name); int n = 0;
            for (auto i = k.wege.rbegin(); i != k.wege.rend() && n < 12; ++i, n++) { const bool an1 = wegWahl == i->start; y1 = knopfZ(x, y1, b, Buch::zeitText(i->start, false), dauer((i->ende - i->start) / 1000) + L" min, " + z((int)i->meter()) + L" m" + (k.da && k.nimmtAuf && !n ? L", läuft gerade" : L""), an1 ? L"Gewählt" : L"Auf der Karte", [this, s1 = i->start] { wegWahl = s1; geheZu(Ansicht::Karte); zeigeWeg(); }); }
            y = zu(nr, y1);
        }
        return y;
    }
    float wegSeite(float x, float y, float b) {
        float y1 = auf(410, x, y, b, L"Aufzeichnen"); y1 = textZ(x, y1, b, L"Zeichnet auf, wo du langläufst, und merkt sich, wo du bewusstlos wirst oder stirbst. Dafür muss die Position an sein.");
        const std::wstring taste1 = wegTasteGeht ? L"Im Spiel: Strg+Alt+R" : L"Strg+Alt+R ist schon von einem anderen Programm belegt.";
        if (ruht() && !nimmtAuf) y1 += zeile(x, y1, b, L"Aufzeichnen ruht", ruhtText() + (aufnahmeSpaeter ? L" Als D-Klasse geht die Aufzeichnung von selbst weiter." : L" Als D-Klasse geht es wieder."), 0, F::warn);
        else y1 = knopfZ(x, y1, b, nimmtAuf ? L"Läuft seit " + dauer((Buch::jetzt() - wege.back().start) / 1000) : L"Neue Aufzeichnung", taste1, nimmtAuf ? L"Stopp" : L"Aufzeichnen", [this] { aufnahme(!nimmtAuf); }, !nimmtAuf);
        if (!wegFehler.empty()) y1 = textZ(x, y1, b, wegFehler, F::rot); else if (nimmtAuf && wege.back().p.empty()) y1 = textZ(x, y1, b, L"Wartet auf deine Position.");
        y1 = schalterZ(x, y1, b, L"Linie auf der Karte zeigen", L"", opt.linie, [this](bool w) { opt.linie = w; merkeOptionen(); }); y = zu(410, y1); y = fremdeWege(x, y, b); if (wege.empty() || (wege.size() == 1 && nimmtAuf)) return y;
        y1 = auf(411, x, y, b, L"Deine Aufzeichnungen"); const bool breit = b > 560; const float w1 = breit ? 108.f : 62.f, w2 = 82, tb = b - 2 * E1 - w1 - w2 - 24;
        for (auto i = wege.rbegin(); i != wege.rend(); ++i) {
            auto& w = *i; if (nimmtAuf && w.start == wege.back().start) continue; int tot = 0, ohn = 0; for (auto& e : w.ereignisse()) (e.l == Leben::Tot ? tot : ohn)++; const std::wstring er = (ohn ? z(ohn) + L" mal bewusstlos" : L"") + (tot && ohn ? L", " : L"") + (tot ? z(tot) + L" mal gestorben" : L"");
            int fu = 0, su = 0; for (auto& s1 : buch.liste) if (s1.id >= w.start && s1.id <= w.ende) { su++; fu += s1.erg == Erg::Fund; }
            const std::wstring t = dauer((w.ende - w.start) / 1000) + L" min, " + z((int)w.meter()) + L" m, " + z(su) + (su == 1 ? L" Suche, " : L" Suchen, ") + z(fu) + (fu == 1 ? L" Fund" : L" Funde"); const float th = hoehe(t, 12, tb), h = 38 + th + (er.empty() ? 0 : hoehe(er, 12, tb)); const R4 q{ x + 6, y1, b - 12, h }; const bool an1 = wegWahl == w.start;
            if (q.y < H && q.y + h > 0) {
                if (!erste_) voll({ x + E1, y1, b - 2 * E1, 1 }, F::linie); listenGrund({ q.x, q.y + 3, q.w, q.h - 5 }, an1);
                text(Buch::zeitText(w.start, false), { x + E1, y1 + 9, tb, 20 }, 14, F::text, L_, true); umbruch(t, x + E1, y1 + 29, tb, 12, F::matt); if (!er.empty()) umbruch(er, x + E1, y1 + 29 + th, tb, 12, F::rot);
                knopf(q, [this, id = w.start] { wegWahl = id; geheZu(Ansicht::Karte); zeigeWeg(); }); const bool sicher1 = wegWeg == w.start; const float ky1 = y1 + h / 2 - 16, kx3 = x + b - E1 - w2;
                taster({ kx3 - 8 - w1, ky1, w1, 32 }, breit ? L"Auf der Karte" : L"Karte", F::hoch, F::text, [this, id = w.start] { wegWahl = id; geheZu(Ansicht::Karte); zeigeWeg(); }); taster({ kx3, ky1, w2, 32 }, sicher1 ? L"Wirklich?" : L"Löschen", F::hoch, sicher1 ? F::rot : F::text, [this, id = w.start, sicher1] { if (sicher1) loescheWeg(id); else wegWeg = id; });
            }
            erste_ = false; y1 += h;
        }
        return zu(411, y1);
    }
    float nlrSeite(float x, float y, float b) {
        const bool la = nlrLaeuft(); if (opt.nlr) y = held(x, y, b, la || lebt > Leben::Schlaf ? F::rot : F::gut, lebt == Leben::Tot ? L"Du bist gerade tot" : lebt == Leben::Sterbend ? L"Du liegst gerade im Sterben" : lebt == Leben::Bewusstlos ? L"Du bist gerade bewusstlos" : la ? L"Sperre läuft noch" : L"Dein Stand", la ? dauer((nlru.bis - Buch::jetzt() + 999) / 1000) : lebt > Leben::Schlaf ? L"Keine Sperre" : L"Frei",
            !la ? L"Gerade läuft keine Sperre." : nlru.sicher ? L"Vom Bildschirm abgelesen." : L"Ab deinem Tod gerechnet. Sobald der NLR-Kasten im Spiel zu sehen ist, stimmt die Zeit genau.", 38, la ? nlru.teil(Buch::jetzt()) : -1.f);
        float y1 = auf(420, x, y, b, L"New Life Rule"); y1 = textZ(x, y1, b, L"Nach dem Tod gilt die New Life Rule: So lange darfst du nicht ausbrechen und nichts durchsuchen. Das SCP-RP-Tool liest die Restzeit von deinem Bildschirm ab.");
        if (opt.nlr) {
            if (la) y1 = knopfZ(x, y1, b, L"Schon frei?", L"", L"Sperre ist vorbei", [this] { nlru.frei(); merkeNlr(); });
            y1 = schalterZ(x, y1, b, L"Ton, wenn du wieder darfst", L"", opt.nlrton, [this](bool w) { opt.nlrton = w; if (w) ton(opt.laut); merkeOptionen(); });
            y1 = schalterZ(x, y1, b, L"Im Overlay zeigen", L"Im Spiel siehst du ihn schon.", opt.nlrover, [this](bool w) { opt.nlrover = w; merkeOptionen(); });
            y1 = schieberZ(x, y1, b, 15, L"Dauer, wenn nichts zu lesen ist", z(opt.nlrmin) + (opt.nlrmin == 1 ? L" Minute" : L" Minuten"), (opt.nlrmin - 1) / 59.f, [this](float w) { opt.nlrmin = 1 + (int)std::lround(w * 59); });
        }
        return zu(420, y1);
    }
    std::wstring breachStand() const {
        if (!opt.breach) return L"Aus"; if (!breach.an()) return beruf.empty() ? L"Wartet auf deinen Beruf" : L"Nur als SCP"; const Zeit j = Buch::jetzt(); if (scpBreacht(breach.nr) == 0) return L"SCP-" + breach.nr + L" kann nicht breachen";
        if (breach.frei(j)) return L"Du darfst breachen"; if (breach.rot()) return L"Pausiert, Code Red"; const long long r1 = (breachZiel() - breach.aktiv + 999) / 1000; return r1 > 0 ? L"Noch " + dauer(r1) : L"Erlaubnis kann kommen";
    }
    float breachSeite(float x, float y, float b) {
        const bool da = breach.an(); float y1 = auf(480, x, y, b, L"Zeit"); y1 = textZ(x, y1, b, L"Zählt als SCP, wie lange du schon im Job bist. Die Breacherlaubnis kommt irgendwann zwischen 45 Minuten und 3 Stunden, bei Code Red steht diese Zeit still. SCP-1048 wartet 2,5-mal so lange. Breaches gibt es erst ab 40 Spielern und 5 Wissenschaftlern. Kommt die Erlaubnis im Chat, siehst du die 5 Minuten rückwärts laufen.");
        const bool sicher1 = da && scpBreacht(breach.nr) == 0; if (sicher1) y1 = textZ(x, y1, b, L"SCP-" + breach.nr + L" kann nicht breachen. Darum ist der Timer gerade nicht zu sehen.", F::warn);
        y1 = wahlZ(x, y1, b, L"Große Zahl", L"", { L"Noch bis Breach", L"Schon gezählt" }, opt.bart, [this](int i) { opt.bart = i; merkeOptionen(); });
        y1 = schieberZ(x, y1, b, 21, L"Wartezeit", z(opt.bmin) + (opt.bmin == 1 ? L" Minute" : L" Minuten"), (opt.bmin - 1) / 119.f, [this](float w) { opt.bmin = 1 + (int)std::lround(w * 119); });
        if (const Zeit m = erlaubnis.mitte()) y1 += zeile(x, y1, b, L"Bisher kam sie nach " + minuten(m), mitteText());
        y1 = schalterZ(x, y1, b, L"Ton, wenn es so weit ist", L"Nach der Wartezeit und bei der Nachricht im Chat.", opt.bton, [this](bool w) { opt.bton = w; if (w) ton(opt.laut); merkeOptionen(); }); y = zu(480, y1);
        if (!sicher1) { y1 = auf(481, x, y, b, L"Stimmt die Zeit nicht?");
        if (!da) y1 = textZ(x, y1, b, L"Sobald du ein SCP bist, kannst du die Zeit hier verstellen.");
        else {
            y1 = textZ(x, y1, b, L"Das SCP-RP-Tool zählt ab dem Moment, in dem es deinen Beruf liest. Warst du vorher schon SCP, stell die Zeit nach.");
            y1 = reihe(x + E1, y1, b - 2 * E1, { L"−5 min", L"−1 min", L"+1 min", L"+5 min" }, -1, [this](int i) { static const int n[] = { -5, -1, 1, 5 }; breach.stelle(n[i] * 60000LL, Buch::jetzt()); merkeBreach(); }) + 10;
            y1 = knopfZ(x, y1, b, L"Von vorn", L"", L"Neu starten", [this] { breach.neu(Buch::jetzt()); merkeBreach(); });
        }
        y = zu(481, y1); }
        y1 = auf(482, x, y, b, L"Aussehen"); y1 = schieberZ(x, y1, b, 22, L"Größe", z(opt.bgroesse) + L" %", (opt.bgroesse - 60) / 190.f, [this](float w) { opt.bgroesse = 60 + (int)std::lround(w * 19) * 10; });
        y1 = textZ(x, y1, b, L"Hintergrund und Farbe stellst du beim Such-Timer ein, sie gelten auch hier."); return zu(482, y1);
    }
    // ---- Andere SCPs ----
    static std::wstring minuten(Zeit ms) { const int m = (int)std::lround(ms / 60000.); return z(m) + (m == 1 ? L" Minute" : L" Minuten"); }
    std::wstring mitteText() const { const int n = erlaubnis.genaue(); return n == 1 ? L"Gemessen bei einer Erlaubnis. Code Red zählt nicht mit." : L"Mittlerer Wert aus " + z(n) + L" Erlaubnissen. Code Red zählt nicht mit."; }
    std::wstring andereStand() const {
        if (!opt.andere) return L"Aus"; const auto v = andereListe(); if (v.empty()) return L"Noch keins gesehen"; const auto n = std::count_if(v.begin(), v.end(), [&](auto* a) { return a->aktiv >= breachZiel(a->nr); });
        return z((int)v.size()) + L" im Job" + (n ? L", " + z((int)n) + L" bereit" : L"");
    }
    float andereSeite(float x, float y, float b) {
        const auto v = andereListe(); const bool rot1 = codeJetzt() == Code::Rot; const Zeit j = Buch::jetzt(); float y1 = auf(490, x, y, b, L"Gerade im Job");
        if (!opt.andere) y1 = textZ(x, y1, b, L"Gerade ausgeschaltet. Das SCP-RP-Tool liest das Scoreboard dann nicht mit.");
        else if (v.empty()) { leer({ x, y1 + 6, b, 160 }, 0xE716, L"Noch kein SCP gesehen", L"Öffne im Spiel das Scoreboard. Danach steht hier, wer gerade SCP ist und wie lange schon."); y1 += 178; }
        else {
            if (rot1) { y1 = textZ(x, y1, b, L"Code Red: Die Zeiten stehen gerade still.", F::rot) - 4; }
            Zeit gelesen = andere.ganzZeit; for (auto* a : v) {
                gelesen = std::max(gelesen, a->gesehen); const Zeit rest = breachZiel(a->nr) - a->aktiv; const bool reif = rest <= 0; const std::wstring t = wieLange(*a), s = reif ? L"bereit" : (a->wie == Anfang::Genau ? L"bereit in " : a->wie == Anfang::Etwa ? L"bereit in etwa " : L"bereit in höchstens ") + dauer((rest + 999) / 1000);
                const float rb = std::max(breite(t, 18, true), breite(s, 12, reif)) + 4, h = 56, tb = b - 2 * E1 - rb - 8, ty = y1 + (a->name.empty() ? 18 : 9); if (!erste_) voll({ x + E1, y1, b - 2 * E1, 1 }, F::linie); erste_ = false;
                text(L"SCP-" + a->nr, { x + E1, ty, tb, 20 }, 14, F::text, L_, true); text(a->name, { x + E1, ty + 20, tb, 18 }, 12, F::matt);
                text(t, { x + b - E1 - rb, y1 + 6, rb, 24 }, 18, rot1 ? F::matt : F::text, R_, true); text(s, { x + b - E1 - rb, y1 + 30, rb, 18 }, 12, reif && !rot1 ? F::akz : F::matt, R_, reif); y1 += h;
            }
            y1 = knopfZ(x, y1, b, L"Liste leeren", listeWeg_ ? L"Alle Zeiten fangen dann neu an." : j - gelesen < 60000 ? L"Scoreboard gerade eben gelesen." : L"Scoreboard zuletzt vor " + dauer((j - gelesen) / 1000) + L" gelesen.", listeWeg_ ? L"Wirklich?" : L"Leeren", [this] { if (!listeWeg_) { listeWeg_ = true; return; } listeWeg_ = false; andere.leere(); merkeAndere(); }, listeWeg_);
        }
        y = zu(490, y1); y1 = auf(491, x, y, b, L"So funktioniert es"); y1 = textZ(x, y1, b, L"Öffnest du im Spiel das Scoreboard, liest das SCP-RP-Tool mit, wer gerade ein SCP ist, das breachen kann. Danach zählt es die Zeit weiter, außer bei Code Red. Schau ab und zu rein, dann fehlt kein Wechsel.");
        y1 = textZ(x, y1 - 8, b, L"Bereit heißt: Die Wartezeit von " + z(opt.bmin) + (opt.bmin == 1 ? L" Minute" : L" Minuten") + L" ist um, die Erlaubnis kann ab jetzt kommen. Die Wartezeit stellst du beim Breach-Timer ein.") + 2;
        const std::pair<const wchar_t*, const wchar_t*> w[] = { { L"über 20:00", L"War beim ersten Blick schon im Job, vielleicht viel länger." }, { L"etwa 20:00", L"Kam zwischen zwei Blicken dazu." }, { L"20:00", L"Der Wechsel war genau zu sehen." } };
        for (auto& [n, t] : w) { text(n, { x + E1, y1, 84, 18 }, 13, F::text, L_, true); y1 += std::max(18.f, umbruch(t, x + 106, y1, b - 124, 13, F::matt)) + 6; }
        y = zu(491, y1 + 4); y1 = auf(492, x, y, b, L"Aussehen"); y1 = schieberZ(x, y1, b, 30, L"Größe", z(opt.agroesse) + L" %", (opt.agroesse - 60) / 190.f, [this](float w1) { opt.agroesse = 60 + (int)std::lround(w1 * 19) * 10; });
        y1 = textZ(x, y1, b, L"Hintergrund und Farbe stellst du beim Such-Timer ein, sie gelten auch hier."); return zu(492, y1);
    }
    // ---- Wegweiser ----
    std::wstring wegweiserStand() const { return !opt.wegweiser ? L"Aus" : ziel1 ? zielText() : breach.an() ? L"Ruht als SCP" : ruht() ? L"Ruht, keine D-Klasse" : nlrLaeuft() ? L"Ruht bis NLR vorbei" : L"Gerade kein Ziel"; }
    std::wstring keinZiel() { // warum es gerade kein Ziel gibt
        if (!opt.wegweiser) return L"Ausgeschaltet."; if (breach.an()) return L"Ruht, solange du ein SCP bist."; if (ruht()) return ruhtText(); if (nlrLaeuft()) return L"Ruht, bis deine NLR-Sperre vorbei ist. Noch " + nlrRest() + L".";
        if (lebt == Leben::Tot) return L"Ruht, solange du tot bist."; if (lebt != Leben::Wach) return L"Ruht, bis du wieder wach bist."; if (!st.gmodDa && !demo) return L"Wartet auf GMod.";
        if (!hier || (!st.position && !demo)) return L"Deine Position ist gerade aus. Unter „Mitlesen“ bei „Position immer an“ steht, wie du sie einschaltest."; auto* k = karten.jetzt(); if (!k) return karten.geladen ? L"Deine Position passt zu keiner Karte, die das SCP-RP-Tool kennt." : L"Die Karte wird geladen.";
        int n = 0; for (auto& c : schraenkeAlle().liste) n += c.karte == k->name; if (!n) return L"Hier kennt das SCP-RP-Tool noch keinen Behälter. Schau im Spiel einen an, dann merkt es sich die Stelle."; if (!ziel1T) return L"Sucht gerade.";
        if (!ziel1Offen) return L"Alle bekannten Behälter sind gerade noch gesperrt."; const Zeit j = Buch::jetzt(); if (std::any_of(nichtHin.begin(), nichtHin.end(), [&](auto& e) { return e.second > j; })) return L"Kein anderer Behälter ist gerade offen und erreichbar. Übersprungene kommen nach 10 Minuten wieder.";
        return L"Zu keinem offenen Behälter ist gerade ein Weg bekannt.";
    }
    float wegweiserSeite(float x, float y, float b, std::function<void()> um, bool eng1 = false) { // eng1: die Liste "Bald wieder frei" steht mit darin
        if (wunschHeld(x, y, b)) {} else if (ziel1 && opt.wegweiser) { auto& c = ziel1->ziel; y = held(x, y, b, F::gut, L"Nächster Behälter", c.ort, (c.zone.empty() || c.zone == L"?" ? L"" : c.zone + L", ") + z((int)std::lround(ziel1->meter())) + L" m. " + (c.suchen ? prozent(c.chance) + L" Chance auf einen Fund, " + z(c.suchen) + (c.suchen == 1 ? L" Suche" : L" Suchen") + L" in dieser Zone." : L"Geschätzt " + prozent(c.chance) + L" Chance auf einen Fund, in dieser Zone fehlt noch eine Suche.")); }
        else y = held(x, y, b, opt.wegweiser && ruht() ? F::warn : K::grau, L"Nächster Behälter", L"Gerade kein Ziel", keinZiel()); y = wunschTafel(x, y, b); if (eng1) y = baldTafel(x, y, b);
        float y1 = auf(493, x, y, b, L"Wegweiser"); y1 = schalterZ(x, y1, b, L"Weg zum nächsten Behälter zeigen", wegweiserStand(), (bool)opt.wegweiser, [um](bool) { um(); }); y1 = textZ(x, y1, b, L"Zeigt dir den Weg zu dem Behälter, der sich gerade am meisten lohnt: gute Chance und kurzer Weg. Er kennt nur Behälter, die du schon angeschaut hast, und lässt die aus, die noch gesperrt sind.");
        y1 = textZ(x, y1 - 8, b, L"Ob eine Tür zu ist, weiß er nicht. Kommst du nicht hin, nimm „Überspringen“.");
        if (ziel1 && opt.wegweiser && !zielOrt) y1 = knopfZ(x, y1, b, L"Anderes Ziel", L"Dieses kommt nach 10 Minuten wieder dran.", L"Überspringen", [this] { ueberspringe(); });
        y1 = schalterZ(x, y1, b, L"Im Such-Timer zeigen", L"Eine Zeile mit Behälter und Entfernung.", opt.wtimer, [this](bool w) { opt.wtimer = w; merkeOptionen(); }); y = zu(493, y1);
        y1 = auf(497, x, y, b, L"Im Spiel"); y1 = wahlZ(x, y1, b, L"Weg über GMod zeigen", opt.wfaden == 2 ? L"Runder Kartenausschnitt mit Wänden, Schränken und dem Weg. Dreht sich mit dir." : opt.wfaden ? L"Eine Linie, die dir zeigt, wo du langlaufen musst. Dreht sich mit dir." : L"Der Weg steht nur auf der Karte im SCP-RP-Tool.", { L"Nur Karte", L"Faden", L"Minimap" }, opt.wfaden, [this](int i) { opt.wfaden = i; merkeOptionen(); });
        if (opt.wfaden) { int& gr = opt.wfaden == 2 ? opt.wmgroesse : opt.wfgroesse; y1 = schieberZ(x, y1, b, 31, L"Größe", z(gr) + L" %", (gr - 60) / 140.f, [&gr](float w) { gr = 60 + (int)std::lround(w * 14) * 10; });
            y1 = wahlZ(x, y1, b, L"Farbe vom Weg", L"", { L"Akzent", L"Eigene" }, opt.wfeigen, [this](int i) { opt.wfeigen = i; merkeOptionen(); }); if (opt.wfeigen) y1 = schieberZ(x, y1, b, 32, L"Eigene Farbe", L"", opt.wfton / 359.f, [this](float w) { opt.wfton = (int)std::lround(w * 359); }, true); }
        y = zu(497, y1); return opt.wfaden ? fadenVorschau(x, y, b) : y;
    }
    fadenkern::Maler fadenMaler_;
    float fadenVorschau(float x, float y, float b) { // Bild vom Spiel, darauf der Faden oder die Minimap zum Hinziehen
        const bool mini = opt.wfaden == 2; int &ox = mini ? opt.wmx : opt.wfx, &oy = mini ? opt.wmy : opt.wfy; const int gr = mini ? opt.wmgroesse : opt.wfgroesse; auto& S = fadenkern::sicht(opt.wfaden);
        MONITORINFO mi{ sizeof mi }; HMONITOR sm = spielSchirm(); float sw = 1920, sh = 1080; if (sm && GetMonitorInfoW(sm, &mi)) { sw = float(mi.rcMonitor.right - mi.rcMonitor.left); sh = float(mi.rcMonitor.bottom - mi.rcMonitor.top); }
        float y1 = auf(498, x, y, b, L"Vorschau") + 12; const float qb = b - 2 * E1; const R4 q{ x + E1, y1, qb, qb * sh / sw };
        if (auto* f = spielBild()) { auto g = f->GetSize(); float w = g.width, h = g.height, v = q.w / q.h; if (w / h > v) w = h * v; else h = w / v; const auto aus = D2D1::RectF((g.width - w) / 2, (g.height - h) / 2, (g.width + w) / 2, (g.height + h) / 2); imRund(q, 8, [&] { rt_->DrawBitmap(f, r(q), 1, D2D1_BITMAP_INTERPOLATION_MODE_LINEAR, aus); }); } else rund(q, 8, F::hell ? 0xC7C7CC : 0x1C1C1E);
        ring(q, 8, F::linie); y1 = q.y + q.h; FadenDaten d; d.art = opt.wfaden; d.ort = L"Kleiderschrank"; d.farbe = opt.wfeigen ? ausTon(opt.wfton) : F::gelb; const Ort3 ich{ 0, 0, 0 }; d.p = { ich, { 230, 20, 0 }, { 300, -240, 0 }, { 620, -270, 0 } }; // ein fester Beispielraum
        if (mini) { using P = std::pair<float, float>; d.boden = std::make_shared<std::vector<std::vector<P>>>(std::vector<std::vector<P>>{ { P{ -300.f, -160.f }, P{ 360.f, -160.f }, P{ 360.f, 420.f }, P{ -300.f, 420.f } }, { P{ 240.f, -420.f }, P{ 360.f, -420.f }, P{ 360.f, -160.f }, P{ 240.f, -160.f } }, { P{ 360.f, -420.f }, P{ 760.f, -420.f }, P{ 760.f, -120.f }, P{ 420.f, -120.f }, P{ 420.f, -230.f }, P{ 360.f, -230.f } }, { P{ -300.f, -900.f }, P{ 180.f, -900.f }, P{ 180.f, -220.f }, P{ -300.f, -220.f } } }); d.schraenke = { { -240.f, 360.f }, { 700.f, -160.f }, { 640.f, -290.f } }; }
        D2D1_MATRIX_3X2_F alt; rt_->GetTransform(&alt); auto mal = [&](float k, float px, float py) { return D2D1::Matrix3x2F(k, 0, 0, k, px, py) * *D2D1::Matrix3x2F::ReinterpretBaseType(&alt); };
        const float k = q.w / sw * std::max(.6f, sh / 1080) * gr / 100, w = S.b * k, h = S.h * k, fx = std::max(1.f, q.w - w), fy = std::max(1.f, q.h - h); const R4 t{ q.x + fx * ox / 1000, q.y + fy * oy / 1000, w, h };
        const auto aa = rt_->GetTextAntialiasMode(); auto bild = [&](float k1, float px, float py) { rt_->SetTransform(mal(k1, px, py)); fadenMaler_.male(rt_, dw_.Get(), d, ich, 0); rt_->SetTransform(alt); rt_->SetTextAntialiasMode(aa); };
        rt_->PushAxisAlignedClip(r(q), D2D1_ANTIALIAS_MODE_ALIASED); bild(k, t.x, t.y); ring({ t.x - 2, t.y - 2, t.w + 4, t.h + 4 }, 8, drauf(q) || reglerNr_ == 33 ? F::gelb : 0xFFFFFF, drauf(q) || reglerNr_ == 33 ? 1.f : .35f, 1.5f); rt_->PopAxisAlignedClip();
        regler_.push_back({ 33, q, 0, 1, {}, [this, q, w, h, fx, fy, &ox, &oy](float px, float py) { auto fang = [](float v) { int n = (int)std::lround(std::clamp(v, 0.f, 1.f) * 1000); for (int c : { 0, 500, 1000 }) if (std::abs(n - c) < 18) n = c; return n; }; ox = fang((px - q.x - w / 2) / fx); oy = fang((py - q.y - h / 2) / fy); }, folge_++, q, 0, &ox, &oy });
        y1 = textZ(x, y1, b, mini ? L"Zieh die Minimap an ihren Platz. Der Weg hier ist ein Beispiel." : L"Zieh den Faden an seinen Platz. Der Weg hier ist ein Beispiel."); const float k1 = std::min(1.4f, gr / 100.f), eh = S.h * k1 + 24; const R4 e{ q.x, y1 + 4, q.w, eh };
        imRund(e, 8, [&] { voll({ e.x, e.y, e.w / 2, e.h }, 0x5E6467); voll({ e.x + e.w / 2, e.y, e.w / 2, e.h }, 0x24282B); }); bild(k1, e.x + (e.w - S.b * k1) / 2, e.y + 12); return zu(498, e.y + e.h + 12);
    }
    // ---- Code-Uhr ----
    float codeUhrSeite(float x, float y, float b) {
        float y1 = auf(499, x, y, b, L"Code-Uhr"); y1 = textZ(x, y1, b, L"Zeigt über GMod, wie lange der Code schon gilt. Nach 10 Minuten Code Red wird sie ganz rot."); y1 = textZ(x, y1 - 8, b, L"Steht „über“ davor, lief der Code schon, bevor das SCP-RP-Tool ihn gesehen hat.");
        y1 = schieberZ(x, y1, b, 34, L"Größe", z(opt.cgroesse) + L" %", (opt.cgroesse - 60) / 190.f, [this](float w) { opt.cgroesse = 60 + (int)std::lround(w * 19) * 10; });
        y1 = textZ(x, y1, b, L"Den Hintergrund stellst du beim Such-Timer ein, er gilt auch hier."); y1 = knopfZ(x, y1, b, L"Alle Codes", L"Wie oft und wie lange.", L"Ansehen", [this] { zuWerkzeug(11); }); return zu(499, y1);
    }
    // ---- Statistik: Codes und Breach-Erlaubnis ----
    static const wchar_t* codeName(Code c) { return c == Code::Gruen ? L"Code Green" : c == Code::Gelb ? L"Code Yellow" : c == Code::Rot ? L"Code Red" : L"Unbekannt"; }
    static UINT codeFarbe(Code c) { return c == Code::Gruen ? F::gut : c == Code::Gelb ? K::gelb : c == Code::Rot ? F::rot : K::grau; }
    std::wstring codeSeit() const { auto& c = codes.jetzt; return (c.anfang ? L"seit " : L"seit über ") + dauer((Buch::jetzt() - c.von) / 1000); }
    std::wstring statistikStand() const { const Code c = codeJetzt(); return c != Code::Unbekannt ? std::wstring(codeName(c)) + L" " + codeSeit() : codes.alt.empty() ? L"Noch nichts gesehen" : L"Code gerade unbekannt"; }
    static Zeit heuteAb() { SYSTEMTIME l; GetLocalTime(&l); return Buch::jetzt() - ((l.wHour * 60LL + l.wMinute) * 60 + l.wSecond) * 1000 - l.wMilliseconds; } // Mitternacht hier
    static std::wstring codeWann(Zeit t) { const auto s = Buch::zeitText(t, false); return t >= heuteAb() && s.size() > 5 ? L"Heute, " + s.substr(s.size() - 5) : s; }
    float statistikSeite(float x, float y, float b) {
        const Zeit j = Buch::jetzt(), ab = opt.codeab ? heuteAb() : 0; const Code c = codeJetzt(); const bool was = c != Code::Unbekannt || !codes.alt.empty();
        if (c != Code::Unbekannt) { auto s = codeSeit(); s[0] = L'S'; const Zeit her = j - codes.jetzt.bis; y = held(x, y, b, codeFarbe(c), L"Gerade", codeName(c), her > 60000 ? L"Zuletzt vor " + dauer(her / 1000) + L" gesehen." : codes.jetzt.anfang ? s + L"." : s + L". Den Anfang hat das SCP-RP-Tool nicht gesehen."); }
        float y1 = auf(494, x, y, b, L"Codes");
        if (!was) { leer({ x, y1 + 6, b, 170 }, 0xE7C1, L"Noch kein Code gesehen", L"Das SCP-RP-Tool liest unten auf deinem Bildschirm mit, welcher Code gerade gilt. Spiel eine Runde, dann steht hier mehr."); y = zu(494, y1 + 188); }
        else {
            y1 = reihe(x + E1, y1 + 12, b - 2 * E1, { L"Alles", L"Nur heute" }, opt.codeab, [this](int i) { opt.codeab = i; merkeOptionen(); }) + 16;
            static const Code alle3[] = { Code::Gruen, Code::Gelb, Code::Rot }; CodeZahlen q[3]; Zeit ganz = 0; int mal = 0; for (int i = 0; i < 3; i++) { q[i] = codes.zahlen(alle3[i], ab); ganz += q[i].zeit; mal += q[i].mal; }
            if (!mal) y1 = textZ(x, y1 - 8, b, L"Heute noch nichts gesehen.");
            else {
                float bx = x + E1; const float bb = b - 2 * E1; int teile = 0; for (auto& e : q) teile += e.zeit > 0; // Anteile an der Zeit, mit kleinen Luecken dazwischen
                if (!ganz) rund({ bx, y1, bb, 12 }, 6, F::hover); else for (int i = 0; i < 3; i++) if (q[i].zeit > 0) { const float w = std::max(4.f, (bb - 3 * (teile - 1)) * float((double)q[i].zeit / ganz)); rund({ bx, y1, std::min(w, x + E1 + bb - bx), 12 }, std::min(4.f, w / 2), codeFarbe(alle3[i])); bx += w + 3; }
                y1 += 24; const float n1 = 112, sp = (bb - n1) / 5; static const wchar_t* kopf[] = { L"Anteil", L"Wie oft", L"Zusammen", L"Im Schnitt", L"Längste" }; const bool klein1 = sp < 70; const int g = klein1 ? 12 : 13; for (int i = 0; i < 5; i++) text(kopf[i], { x + E1 + n1 + i * sp, y1, sp, 18 }, klein1 ? 11 : 12, F::matt, R_); y1 += 22;
                for (int i = 0; i < 3; i++) {
                    auto& e = q[i]; voll({ x + E1, y1, bb, 1 }, F::linie); rt_->FillEllipse({ { x + 21, y1 + 19 }, 5, 5 }, p(codeFarbe(alle3[i]))); text(codeName(alle3[i]), { x + 36, y1, n1 - 18, 38 }, g + 1, F::text, L_, true);
                    const std::wstring w[] = { ganz ? prozent((double)e.zeit / ganz) : L"–", z(e.mal), e.mal ? dauer(e.zeit / 1000) : L"–", e.ganze ? dauer(e.schnitt() / 1000) : L"–", e.ganze ? dauer(e.laengste / 1000) : L"–" };
                    for (int k = 0; k < 5; k++) text(w[k], { x + E1 + n1 + k * sp, y1, sp, 38 }, g, k ? F::text : F::matt, R_, k == 2); y1 += 38;
                }
                y1 = textZ(x, y1, b, L"Zählt nur, solange GMod vorne ist. Schnitt und längste Dauer kommen nur von Codes, die du von Anfang bis Ende gesehen hast.", 0xFF000000, 12);
            }
            y = zu(494, y1); int n = 0; for (auto i = codes.alt.rbegin(); i != codes.alt.rend() && n < 8; ++i) if (i->bis >= ab) n++;
            if (n) {
                y1 = auf(495, x, y, b, L"Letzte Codes") + 2; for (auto i = codes.alt.rbegin(); n && i != codes.alt.rend(); ++i) {
                    if (i->bis < ab) continue; n--; if (!erste_) voll({ x + E1, y1, b - 2 * E1, 1 }, F::linie); erste_ = false; rt_->FillEllipse({ { x + 21, y1 + 17 }, 5, 5 }, p(codeFarbe(i->c))); text(codeName(i->c), { x + 36, y1, 110, 34 }, 14, F::text, L_, true);
                    text(codeWann(i->von), { x + 150, y1, b - 280, 34 }, 13, F::matt); text((i->anfang && i->ende ? L"" : L"über ") + dauer((i->bis - i->von) / 1000), { x + b - 128, y1, 110, 34 }, 13, F::text, R_, true); y1 += 34;
                }
                y = zu(495, y1 + 2);
            }
        }
        y1 = auf(496, x, y, b, L"Breacherlaubnis"); auto& v = erlaubnis.v; if (v.empty()) { y1 = textZ(x, y1, b, L"Noch keine gesehen. Bekommst du als SCP eine Erlaubnis im Chat, steht hier, wie lange es gedauert hat."); return zu(496, y1); }
        if (const Zeit m = erlaubnis.mitte()) y1 += zeile(x, y1, b, L"Im Mittel nach " + minuten(m), mitteText()); else y1 += zeile(x, y1, b, L"Noch kein mittlerer Wert", L"Dafür muss das SCP-RP-Tool sehen, wie du zum SCP wirst.");
        int n = 0; for (auto i = v.rbegin(); i != v.rend() && n < 8; ++i, n++) {
            voll({ x + E1, y1, b - 2 * E1, 1 }, F::linie); const float h = i->genau ? 36.f : 50.f; text(L"SCP-" + i->nr, { x + E1, y1, 90, h }, 14, F::text, L_, true); text(codeWann(i->t), { x + 112, y1, b - 290, h }, 13, F::matt);
            const std::wstring t = (i->genau ? L"" : L"über ") + minuten(i->aktiv); text(t, { x + b - 178, y1 + (i->genau ? 0 : 7), 160, i->genau ? h : 20 }, 13, F::text, R_, true); if (!i->genau) text(L"Anfang nicht gesehen", { x + b - 178, y1 + 26, 160, 16 }, 12, F::matt, R_); y1 += h;
        }
        return zu(496, y1);
    }
    float positionSeite(float x, float y, float b) {
        const bool gut = startStand == spielstart::Stand::Gut; float y1 = auf(430, x, y, b, L"Position"); y1 = textZ(x, y1, b, L"Das SCP-RP-Tool braucht deine Position für die Karte. Ist das hier an, schaltet GMod sie bei jedem Start selbst ein. Du musst cl_showpos 1 dann nie mehr eintippen.");
        const std::wstring s = startStand == spielstart::Stand::KeinSpiel ? L"Garry's Mod wurde auf diesem PC nicht gefunden." : !gut ? L"Die Datei autoexec.cfg lässt sich nicht schreiben. Ist sie schreibgeschützt?" : opt.position ? L"Eingetragen in autoexec.cfg im GMod-Ordner. Was sonst in der Datei steht, bleibt unverändert." : L"Der Eintrag in autoexec.cfg ist wieder entfernt.";
        if (startStand == spielstart::Stand::Fehler) y1 = knopfZ(x, y1, b, L"Eintrag", s, L"Noch einmal", [this] { schreibeStart(); }); else y1 += zeile(x, y1, b, L"Eintrag", s);
        if (st.position) y1 += zeile(x, y1, b, L"Gerade an", L"Die Position ist gerade an.");
        else if (st.gmodDa) y1 = knopfZ(x, y1, b, L"Gerade aus", L"GMod läuft schon. Für diese Runde musst du den Befehl noch einmal selbst eingeben.", kopiert_ ? L"Kopiert" : L"Befehl kopieren", [this] { kopiere(L"cl_showpos 1"); }, true);
        return zu(430, y1);
    }
    float berufSeite(float x, float y, float b) {
        const bool ru = ruht(), da = !beruf.empty(); y = held(x, y, b, !opt.beruf || !da ? K::grau : ru ? F::warn : F::gut, L"Dein Beruf", da ? beruf : L"Noch nicht gelesen", !opt.beruf ? L"Ausgeschaltet. Es zählt immer alles mit, egal welcher Beruf." : !da ? L"Bis der Beruf gelesen ist, zählt alles mit." : ru ? L"Ruht. Sobald du wieder D-Klasse bist, geht es von selbst weiter." : L"Zählt mit.");
        float y1 = auf(470, x, y, b, L"So funktioniert es"); y1 = textZ(x, y1, b, L"Das SCP-RP-Tool liest links unten auf deinem Bildschirm, was hinter „Beruf:“ steht. Steht D-Klasse im Namen, zählt alles normal, zum Beispiel auch bei Senior, Light, Tüftler, Heavy oder Schläger."); y1 = textZ(x, y1 - 8, b, L"Bei jedem anderen Beruf ruht das hier und kommt danach von selbst zurück:");
        auto t = [&](const wchar_t* an1) { return opt.beruf ? ru ? std::wstring(L"Ruht gerade.") : std::wstring(an1) : std::wstring(L"Läuft immer."); }; const UINT f = ru && opt.beruf ? F::warn : F::matt; erste_ = false;
        y1 += zeile(x, y1, b, L"Suchen zählen", t(L"Nur als D-Klasse."), 0, f); y1 += zeile(x, y1, b, L"Such-Timer über GMod", t(L"Nur als D-Klasse."), 0, f); y1 += zeile(x, y1, b, L"Weg aufzeichnen", t(L"Nur als D-Klasse."), 0, f);
        return zu(470, y1);
    }
