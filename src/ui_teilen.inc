    // Seite "Teilen". Wird in die Klasse App eingebunden.
    void teilenSeite(const R4& a) {
        seitenkopf(a, L"Teilen", L"Sammelt zusammen. Deine eigenen Funde ändern sich nie, doppelt zählt nichts.");
        const R4 sicht{ a.x, kopfS, a.w, a.h - kopfS }; auto q = rollAuf(sicht, rollItems); const float x = a.x + randS, b = (a.w - 2 * randS - S::abstand) / 2, x2 = x + b + S::abstand, y0 = kopfS - rollItems + 1; float y = y0;
        // Zwei gleich breite Knoepfe nebeneinander, wie unten in den Tafeln
        auto zwei = [&](float y1, const std::wstring& l, std::function<void()> lf, const std::wstring& r1, std::function<void()> rf, bool haupt = false) { const float k = (b - 2 * E1 - 8) / 2; taster({ x + E1, y1, k, S::hoch }, l, haupt ? F::gelb : F::hoch, haupt ? F::dunkel : F::text, std::move(lf)); taster({ x + E1 + 8 + k, y1, k, S::hoch }, r1, F::hoch, F::text, std::move(rf)); return y1 + S::hoch; };

        y = auf(500, x, y, b, L"Dein Name"); y += zeile(x, y, b, L"Name für die anderen", L"So heißt du auf dem anderen PC."); feld({ x + E1, y, b - 2 * E1, 36 }, 4, L"Zum Beispiel dein Name im Spiel"); y = zu(500, y + 48);

        y = auf(501, x, y, b, L"Über einen Cloud-Ordner"); const bool ohne1 = teilen.gemeinsam.empty();
        if (ohne1) {
            y += zeile(x, y, b, L"Gemeinsamer Ordner", L"Nehmt beide denselben Ordner, zum Beispiel einen geteilten in OneDrive, Google Drive oder Dropbox. Dann kommen Funde auch an, wenn ihr nie gleichzeitig online seid.");
            taster({ x + E1, y + 2, b - 2 * E1, 36 }, L"Gemeinsamen Ordner wählen", F::gelb, F::dunkel, [this] { PostMessageW(hwnd, WM_TEILEN, 3, 0); }); y += 50;
        } else {
            y += zeile(x, y, b, teilen.gemeinsam.filename().empty() ? teilen.gemeinsam.wstring() : teilen.gemeinsam.filename().wstring(), L"Gemeinsamer Ordner"); const bool gut1 = netz == Netz::Gut || netz == Netz::Offen; const UINT pf = netz == Netz::Gut ? F::gut : netz == Netz::Offen ? F::warn : F::rot;
            rt_->FillEllipse({ { x + E1 + 4, y + 14 }, 4, 4 }, p(pf)); text(netz == Netz::Offen ? L"Wird abgeglichen" : netz == Netz::Weg ? L"Ordner nicht da" : netz == Netz::Zu ? L"Kein Zugriff" : L"Läuft", { x + E1 + 16, y + 4, b - 52, 20 }, 14, gut1 ? F::text : F::rot, L_, true); y += 24;
            y += umbruch(netz == Netz::Offen ? L"Das dauert nur ein paar Sekunden." : netz == Netz::Weg ? L"Sobald er wieder da ist, geht es von selbst weiter." : netz == Netz::Zu ? L"In den Ordner lässt sich nicht schreiben. Nimm einen anderen." : L"Neue Funde sind in wenigen Sekunden im Ordner. Wie schnell sie beim anderen sind, hängt von eurem Cloud-Dienst ab.", x + E1, y + 2, b - 2 * E1, 12, F::matt) + 14;
            y = zwei(y, L"Anderer Ordner", [this] { PostMessageW(hwnd, WM_TEILEN, 3, 0); }, L"Ausschalten", [this] { PostMessageW(hwnd, WM_TEILEN, 4, 0); }) + 12;
        }
        y = zu(501, y);

        y = auf(502, x, y, b, L"Von Hand"); y += zeile(x, y, b, L"Als Datei schicken", L"Exportieren, die Datei verschicken, und der andere importiert sie. Du kannst Dateien auch einfach ins Fenster ziehen.");
        y = zwei(y, L"Exportieren", [this] { PostMessageW(hwnd, WM_TEILEN, 0, 0); }, L"Importieren", [this] { PostMessageW(hwnd, WM_TEILEN, 1, 0); }) + 12;
        if (!teilenText.empty()) {
            voll({ x + E1, y, b - 2 * E1, 1 }, F::linie); y += 10; y += umbruch(teilenText, x + E1, y, b - 2 * E1, 14, teilenGut ? F::text : F::rot) + 10;
            if (!teilenDatei.empty()) { y = zwei(y, kopiertDatei ? L"Kopiert" : L"Datei kopieren", [this] { PostMessageW(hwnd, WM_TEILEN, 2, 0); }, L"Im Ordner zeigen", [this] { oeffne(L"explorer.exe", L"/select,\"" + teilenDatei.wstring() + L"\""); }) + 8; y += umbruch(L"Nach dem Kopieren kannst du sie in Discord mit Strg+V einfügen.", x + E1, y, b - 2 * E1, 12, F::matt) + 10; }
        }
        if (!teilen.personen.empty() && ohne1) y = schalterZ(x, y, b, L"Funde der anderen mitschicken", L"", opt.tmit, [this](bool w) { opt.tmit = w; merkeOptionen(); });
        y = zu(502, y);

        y = auf(503, x, y, b, L"Was geteilt wird"); y += zeile(x, y, b, L"Wird geteilt", std::wstring(L"Suchen mit Zeit, Zone und Position, die Waffen-Liste und die Schränke auf der Karte.")); y += zeile(x, y, b, L"Bleibt bei dir", L"Screenshots, aufgezeichnete Wege und deine eigenen Orte."); y = zu(503, y); float unten = y;

        // rechts: wer mitzaehlt
        y = y0; const auto w = werteAus(alle(), L"", L"", waffenAlle()); const R4 h{ x2, y, b, 140 }; tafel(h);
        text(L"Zusammen", { x2 + 20, y + 17, b - 40, 20 }, 14, F::matt); text(z(w.n) + (w.n == 1 ? L" Suche" : L" Suchen"), { x2 + 20, y + 38, b - 40, 42 }, 28, F::text, L_, true);
        text(!w.n ? std::wstring(L"Noch nichts durchsucht") : z(w.fund) + (w.fund == 1 ? L" Fund, also " : L" Funde, also ") + prozent((double)w.fund / w.n), { x2 + 20, y + 82, b - 40, 20 }, 14, F::matt); balkenLeer({ x2 + 20, y + 114, b - 40, 6 }, w.n ? (float)w.fund / w.n : 0.f, F::gelb); y += 140 + S::abstand;

        const float zh = 64;
        auto person = [&](const std::wstring& n, UINT f, int su, int fu, const std::wstring& stand1, float rechts) { // Kreis mit Anfangsbuchstabe, Name, Zahlen
            if (!erste_) voll({ x2 + 67, y, b - 83, 1 }, F::linie); erste_ = false; rund({ x2 + E1, y + 14, 36, 36 }, 18, f, F::hell ? .16f : .18f); text(gross1(n.substr(0, 1)), { x2 + E1, y + 14, 36, 36 }, 14, f, M_, true); const float tb = b - 83 - rechts;
            text(n, { x2 + 67, y + (stand1.empty() ? 13.f : 6.f), tb, 20 }, 14, F::text); text(z(su) + (su == 1 ? L" Suche, " : L" Suchen, ") + z(fu) + (fu == 1 ? L" Fund" : L" Funde"), { x2 + 67, y + (stand1.empty() ? 33.f : 25.f), tb, 17 }, 12, F::matt); if (!stand1.empty()) text(stand1, { x2 + 67, y + 41, tb, 17 }, 12, F::matt); };
        y = auf(504, x2, y, b, L"Wer mitzählt"); int es = 0, ef = 0; for (auto& s : buch.liste) if (s.erg != Erg::Unklar) { es++; ef += s.erg == Erg::Fund; } person(L"Du", F::akz, es, ef, L"", 0); y += zh; size_t nr = 0;
        for (auto& p1 : teilen.personen) {
            const bool sicher1 = personWeg == p1.id; const std::wstring et = sicher1 ? L"Wirklich?" : L"Entfernen"; const float eb = 92; person(p1.name, p1.an ? personFarbe(nr) : F::matt, (int)p1.suchen.size(), p1.funde(), kollegen.count(p1.id) && kollegen[p1.id].da ? std::wstring(L"Live verbunden") : L"Stand " + Buch::zeitText(p1.stand, false), eb + 66); nr++;
            taster({ x2 + b - 72 - eb, y + 16, eb, 32 }, et, F::hoch, sicher1 ? F::rot : F::text, [this, id = p1.id, sicher1] { if (sicher1) { teilen.entferne(id); vergissKollegen(id); if (!teilen.gemeinsam.empty() || liveAn()) { teilen.ohne.insert(id); teilen.merkeMich(); } personWeg.clear(); } else personWeg = id; });
            wippe(x2 + b - E1, y + 20, p1.an, key1(p1.id)); knopf({ x2 + b - 66, y + 6, 58, 52 }, [this, id = p1.id] { for (auto& q1 : teilen.personen) if (q1.id == id) { q1.an = !q1.an; teilen.fassung++; gesehen.karte.clear(); if (!teilen.sichere(q1)) { teilenText = L"Das lässt sich gerade nicht speichern."; teilenGut = false; } } }); y += zh;
        }
        if (teilen.personen.empty()) { voll({ x2 + 67, y, b - 83, 1 }, F::linie); y = textZ(x2, y, b, L"Noch niemand dabei. Sobald Funde von jemandem ankommen, steht die Person hier. Du kannst sie jederzeit ausschalten oder wieder entfernen, deine eigenen Funde bleiben dabei unberührt.", F::matt, 12); }
        y = zu(504, y); rollZu(q, std::max(unten, y) + 8);
    }
