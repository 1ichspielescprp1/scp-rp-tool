    // Seite "Einstellungen". Wird in die Klasse App eingebunden.
    std::function<void(bool)> stellt(int& v) { return [this, &v](bool w) { v = w; merkeOptionen(); }; }
    static constexpr const wchar_t* einstN[] = { L"Aussehen", L"Fenster", L"Karte", L"Anzeigen", L"Speicher", L"Items erkennen", L"Discord", L"Erweitert", L"Farben", L"Menü im Spiel", L"Tasten", L"Updates", L"Steam" }; // die Nummern bleiben, die Reihenfolge steht in einstF
    static constexpr int einstF[] = { 0, 8, 1, 2, 3, 9, 10, 5, 6, 4, 11, 12, 7 };
    void einstSeite(const R4& a) {
        seitenkopf(a, L"Einstellungen"); constexpr int n = (int)std::size(einstN); einstTeil = std::clamp(einstTeil, 0, n - 1); const float x0 = a.x + randS, lb = a.w < 900 ? 180.f : 204.f, st0 = std::clamp((a.h - kopfS - 10) / n, 26.f, 40.f); float y = kopfS;
        for (int i : einstF) { const R4 q{ x0 - 12, y, lb, st0 - 4 }; y += st0; listenGrund(q, einstTeil == i); text(einstN[i], { q.x + 12, q.y, q.w - 24, q.h }, 14, F::text, L_, einstTeil == i); knopf(q, [this, i] { if (einstTeil == i) return; einstTeil = i; rollItems = 0; sicherFrage = frostFrage_ = lernWeg = false; wartetTaste = imWartet_ = imFalsch_ = false; }); }
        const float x = x0 + lb + S::abstand, ganz = a.x + a.w - randS - x, b = std::min(ganz, 640.f); auto q = rollAuf({ x - 4, kopfS, b + 22, a.h - kopfS }, rollItems); y = kopfS - rollItems + 1;
        switch (einstTeil) { case 0: y = aussehenT(x, y, b); break; case 1: y = fensterT(x, y, b); break; case 2: y = kartenT(x, y, b); break; case 3: y = spielT(x, y, b); break; case 4: y = speicherT(x, y, b); break; case 5: y = lokalT(x, y, b); break; case 6: y = discordT(x, y, b); break; case 8: y = farbenT(x, y, b); break; case 9: y = menueT(x, y, b); break; case 10: y = tastenT(x, y, b); break; case 11: y = updateT(x, y, b); break; case 12: y = frostT(x, y, b); break; default: y = erweitertT(x, y, b); }
        rollZu(q, y); blende(1, 300 + einstTeil, { x - 4, kopfS - 4, a.x + a.w - x + 4, a.h });
    }
    // Kleines Fensterbild in den Farben hell oder dunkel, fuer die Auswahl. Nur Flaechen, keine Schrift.
    void fensterBild(const R4& q, bool h1) { const UINT g = h1 ? 0xF5F5F7 : 0x1C1C1E, l = h1 ? 0xE3E4E8 : 0x2C2C2E, t = h1 ? 0xFFFFFF : 0x3A3A3C, s = h1 ? 0xC7C7CC : 0x6E6E73; voll(q, g); const float w = q.w * .3f; voll({ q.x, q.y, w, q.h }, l); rund({ q.x + 7, q.y + 11, w - 14, 7 }, 3.5f, F::gelb); for (int i = 1; i < 4; i++) rund({ q.x + 7, q.y + 11 + i * 12.f, w - 18, 5 }, 2.5f, s); rund({ q.x + w + 9, q.y + 11, q.w * .3f, 7 }, 3.5f, s); rund({ q.x + w + 9, q.y + 26, q.w - w - 18, q.h - 36 }, 4, t); }
    float aussehenT(float x, float y, float b) {
        y = auf(597, x, y, b, L"Sprache / Language"); y = wahlZ(x, y, b, L"Sprache der App", L"Items, Ränge und /me-Texte bleiben deutsch, so wie auf dem Server.", { L"Deutsch", L"English" }, sprache::englisch ? 1 : 0, [this](int i) { opt.sprache = i + 1; merkeOptionen(); }); y = zu(597, y);
        { y = auf(598, x, y, b, L"Design") + 14; const float w = (b - 2 * E1 - 20) / 2, h = std::floor(w * .625f); for (int i = 0; i < 2; i++) { const R4 q{ x + E1 + i * (w + 20), y, w, h }; const bool an = opt.layout == L_D1 + i; designKarte(q, L_D1 + i, an); text(designN[i], { q.x, y + h + 9, w, 20 }, 14, F::text, M_, an); knopf({ q.x, y, w, h + 30 }, [this, i] { nimmDesign(L_D1 + i); }); } y = zu(598, y + h + 40); }
        return hellT(x, y, b);
    }
    float hellT(float x, float y, float b) {
        y = auf(600, x, y, b, L"Aussehen") + 12; static const wchar_t* n[] = { L"Hell", L"Dunkel", L"Automatisch" }; static const int wert[] = { 1, 0, 2 }; const float k = std::min(168.f, (b - 2 * E1 - 32) / 3), bh = k * .62f;
        for (int i = 0; i < 3; i++) { const R4 q{ x + E1 + 4 + i * (k + 12), y + 4, k, bh }; const bool an = opt.hell == wert[i]; imRund(q, 8, [&] { if (i < 2) fensterBild(q, !i); else { fensterBild(q, true); rt_->PushAxisAlignedClip(r({ q.x + q.w / 2, q.y, q.w / 2, q.h }), D2D1_ANTIALIAS_MODE_ALIASED); fensterBild(q, false); rt_->PopAxisAlignedClip(); } }); const R4 g{ q.x - 3.5f, q.y - 3.5f, q.w + 7, q.h + 7 }; if (an) ring(g, 11, F::gelb, 1, 2.5f); else ring(q, 8, F::ueber, drauf({ q.x, q.y, q.w, q.h + 30 }) ? .35f : .14f); text(n[i], { q.x, q.y + bh + 8, k, 20 }, 14, F::text, M_, an); knopf({ q.x - 3, q.y - 3, k + 6, bh + 34 }, [this, w = wert[i]] { opt.hell = w; merkeOptionen(); }); }
        y += bh + 44; erste_ = false; if (opt.hell == 2) y = textZ(x, y - 10, b, L"Wechselt zusammen mit Windows zwischen hell und dunkel.", F::matt, 12);
        const int gr = groesseNeu ? groesseNeu : opt.groesse; y = schieberZ(x, y, b, 1, L"Schriftgröße", gr < 90 ? L"Klein" : gr < 97 ? L"Etwas kleiner" : gr <= 103 ? L"Normal" : gr <= 111 ? L"Etwas größer" : L"Groß", (gr - 80) / 40.f, [this](float w) { groesseNeu = 80 + (int)std::lround(w * 8) * 5; });
        y = schalterZ(x, y, b, L"Bewegung reduzieren", winBewegt_ ? L"Seiten und Schalter wechseln sofort, ohne zu gleiten." : L"In Windows sind Animationen aus, darum bewegt sich hier auch nichts.", opt.ruhe || !winBewegt_, stellt(opt.ruhe)); return zu(600, y);
    }
    float farbenT(float x, float y, float b) {
        { y = auf(606, x, y, b, L"Farbe und Schrift"); const float zy = y; const float zh = zeile(x, y, b, L"Akzentfarbe", opt.ton < 0 ? akzente[opt.look].name : L"Eigene Farbe", 280); const int n = (int)std::size(akzente); const float k = 33;
        for (int i = 0; i < n; i++) { const float mx1 = x + b - E1 - k * (n - i - .5f), my1 = zy + zh / 2; const bool an = opt.ton < 0 && opt.look == i; const R4 q{ mx1 - k / 2, my1 - k / 2, k, k }; rt_->FillEllipse({ { mx1, my1 }, 10, 10 }, p(akzente[i].f)); if (an) rt_->DrawEllipse({ { mx1, my1 }, 13.5f, 13.5f }, p(F::text), 2); else if (drauf(q)) rt_->DrawEllipse({ { mx1, my1 }, 13, 13 }, p(F::matt), 1.5f); knopf(q, [this, i] { opt.look = i; opt.ton = -1; merkeOptionen(); }); } y += zh;
        y = schieberZ(x, y, b, 4, L"Eigene Farbe", opt.ton < 0 ? L"aus" : L"an", opt.ton < 0 ? -1.f : opt.ton / 359.f, [this](float w) { opt.ton = (int)std::lround(w * 359); }, true);
        if (opt.ton >= 0) y = knopfZ(x, y, b, L"Eigene Farbe ist an", L"", L"Zurück zur normalen Farbe", [this] { opt.ton = -1; merkeOptionen(); });
        y = wahlZ(x, y, b, L"Schrift", L"", { L"Modern", L"Schild", L"Terminal" }, opt.schrift, [this](int i) { opt.schrift = i; merkeOptionen(); }); return zu(606, y); }
    }
    float erweitertT(float x, float y, float b) {
        y = auf(607, x, y, b, L"Stand"); auto* ka = karten.jetzt(); auto z1 = [&](const wchar_t* t, const std::wstring& w) { const float h = zeile(x, y, b, t, L"", 300); text(w, { x + b - E1 - 300, y, 300, h }, 14, F::matt, R_); y += h; };
        z1(L"Position", st.position ? L"An" : L"Aus"); z1(L"Karte", ka ? ka->name : L"Keine"); z1(L"Konsolen-Datei", st.konsole ? L"An" : L"Aus"); if (!modellFehler.empty()) y += zeile(x, y, b, L"3D-Modell", modellFehler, 0, F::rot); y = zu(607, y);
        y = auf(608, x, y, b, L"Zurücksetzen"); y = knopfZ(x, y, b, L"Alle Einstellungen", sicherFrage ? L"Alles steht dann wieder wie am Anfang. Deine Funde bleiben." : L"Deine Funde bleiben.", sicherFrage ? L"Wirklich?" : L"Alles zurücksetzen", [this] { if (sicherFrage) zuruecksetzen(); sicherFrage = !sicherFrage; }); return zu(608, y);
    }
    float kartenT(float x, float y, float b) {
        y = auf(601, x, y, b, L"Karte");
        y = schalterZ(x, y, b, L"In 3D starten", L"", opt.drei, [this](bool w) { opt.drei = drei = w; merkeOptionen(); });
        y = schalterZ(x, y, b, L"Kamera folgt mir", L"Auch in der Höhe, wenn du die Ebene wechselst.", opt.folgen, [this](bool w) { opt.folgen = w; if (w) zuMir(); else { kx = (float)cx; ky = (float)cy; } merkeOptionen(); });
        y = schalterZ(x, y, b, L"Türen hervorheben", L"", opt.tueren, stellt(opt.tueren)); y = schalterZ(x, y, b, L"Zonen einfärben", L"", opt.zonen, stellt(opt.zonen)); y = schalterZ(x, y, b, L"Namen der Zonen", L"", opt.schilder, stellt(opt.schilder)); y = schalterZ(x, y, b, L"Müll-Punkte zeigen", L"", opt.muell, stellt(opt.muell));
        y = schieberZ(x, y, b, 3, L"Größe der Punkte", opt.punkt < 85 ? L"Klein" : opt.punkt <= 120 ? L"Mittel" : L"Groß", (opt.punkt - 50) / 125.f, [this](float w) { opt.punkt = 50 + (int)std::lround(w * 125); });
        y = schieberZ(x, y, b, 5, L"Höhe der Wände", opt.wand < 120 ? L"Niedrig" : opt.wand <= 220 ? L"Normal" : L"Hoch", (opt.wand - 60) / 340.f, [this](float w) { opt.wand = 60 + (int)std::lround(w * 34) * 10; }); y = schalterZ(x, y, b, L"Map erkennen", L"Fragt beim Start und beim Spielen den Server, welche Map läuft. Läuft eine neue, wechselt die Karte von selbst.", opt.mapan, [this](bool w) { opt.mapan = w; merkeOptionen(); leistung.mapAn(w); if (w) leistung.fragMap(); }); return zu(601, y);
    }
    float fensterT(float x, float y, float b) {
        y = auf(602, x, y, b, L"Fenster");
        y = wahlZ(x, y, b, L"Wo es bleibt", klebt() ? L"Klebt klein in einer Ecke über GMod, sobald du auf „Karte“ gehst. GMod muss dafür randlos oder im Fenster laufen." : L"", { L"Normal", L"Immer vorne", L"Festkleben" }, opt.vorne, [this](int i) { opt.vorne = i; merkeOptionen(); vorneHalten(); });
        if (klebt()) { y = klebeTeil(x, y, b); y = knopfZ(x, y, b, L"Ansicht", L"Klein wird es, sobald du auf der Karte bist.", L"Jetzt klein machen", [this] { geheZu(Ansicht::Karte); }); }
        y = schieberZ(x, y, b, 2, L"Durchsichtig", z(100 - opt.deck) + L" %", (100 - opt.deck) / 60.f, [this](float w) { opt.deck = 100 - (int)std::lround(w * 60); });
        { static const int nach[] = { 2, 0, 1 }; const int j = opt.start == 2 ? 0 : opt.start + 1; y = wahlZ(x, y, b, L"Startet mit", L"", { L"Karte", L"Items", L"Zonen" }, j, [this](int i) { opt.start = nach[i]; merkeOptionen(); }); }
        y = schalterZ(x, y, b, L"Nach dem Schließen weiterlaufen", opt.tray ? L"Bleibt unten rechts neben der Uhr. Dort kannst du es auch beenden." : L"", opt.tray, [this](bool w) { opt.tray = w; merkeOptionen(); vorneHalten(); });
        if (!mitWindows) mitWindows = startetMit(); static const bool paket = imPaket();
        if (!paket || *mitWindows) y = schalterZ(x, y, b, L"Mit Windows starten", L"", *mitWindows, [this](bool w) { setzeStart(w); mitWindows.reset(); }); else y += zeile(x, y, b, L"Mit Windows starten", L"Gibt es, wenn du das SCP-RP-Tool selbst im Explorer öffnest."); return zu(602, y);
    }
    float spielT(float x, float y, float b) {
        y = auf(603, x, y, b, L"Anzeigen über GMod"); y = schalterZ(x, y, b, L"Anzeigen nur auf dem Server", L"Verlässt du den Server, gehen alle Anzeigen über GMod aus. Beim Verbinden kommen sie wieder.", opt.nurserver, stellt(opt.nurserver)); y = schalterZ(x, y, b, L"In Discord und Aufnahmen zeigen", opt.stream ? L"Andere sehen die Felder über GMod, wenn du den ganzen Bildschirm teilst. Leg sie so, dass sie keine Meldung vom Spiel verdecken." : L"Die Felder über GMod siehst nur du, in Aufnahmen fehlen sie.", opt.stream, stellt(opt.stream)); y = zu(603, y);
        y = auf(616, x, y, b, L"Mitlesen"); y = schalterZ(x, y, b, L"Mitlesen", leser.pause ? L"Pause, es wird nichts gelesen." : L"", !leser.pause, [this](bool w) { leser.pause = !w; }); y = zu(616, y); return hellerT(x, y, b);
    }
    float hellerT(float x, float y, float b) {
        y = auf(623, x, y, b, L"Dunkle Stellen"); y = schalterZ(x, y, b, L"Dunkles heller machen", !heller.geht ? L"Dein Bildschirm lässt das nicht zu. Vielleicht ist HDR an." : L"Dreht deinen Bildschirm heller, solange GMod vorne ist. Das Spiel selbst wird nicht verändert.", opt.heller, [this](bool w) { opt.heller = w; heller.geht = true; merkeOptionen(); });
        if (opt.heller) y = schieberZ(x, y, b, 40, L"Wie viel heller", z(opt.hellwie) + L" %", (opt.hellwie - 10) / 90.f, [this](float w) { opt.hellwie = 10 + (int)std::lround(w * 90); }); return zu(623, y);
    }
    float menueT(float x, float y, float b) {
        y = auf(620, x, y, b, L"Menü im Spiel");
        y = schalterZ(x, y, b, L"Menü benutzen", imVoll ? L"GMod läuft im Vollbild. Stell es in den Videooptionen auf randloses Fenster." : L"Die Taste öffnet es über GMod, mit Maus. Noch einmal drücken, und du spielst weiter. GMod muss randlos oder im Fenster laufen.", opt.im, stellt(opt.im));
        if (opt.im) y = schalterZ(x, y, b, L"Menü offen lassen beim Spielen", L"Die Taste wechselt dann zwischen Menü und Spiel. Zu geht es mit Esc oder X im Menü.", opt.imfest, stellt(opt.imfest));
        if (opt.im) { // 26 Tasten passen nicht nebeneinander: anklicken und die Taste einfach druecken, wie bei der Taste fuer die Zone
            const std::wstring t = imWartet_ ? L"Taste drücken" : imTastenNamen()[imTasteNr(opt.imtaste)]; const float w = std::max(96.f, breite(t, 14, true) + 30), h = zeile(x, y, b, L"Taste fürs Menü", imFalsch_ ? L"Die geht nicht. Nimm zum Beispiel Bild hoch, Einfg, F7 oder eine Taste vom Nummernblock." : imWartet_ ? L"Esc bricht ab." : imTasteGeht ? L"Gilt nur, solange GMod vorne ist." : L"Diese Taste ist schon von einem anderen Programm belegt.", w + 12, imFalsch_ || (!imWartet_ && !imTasteGeht) ? F::warn : 0xFF000000);
            taster({ x + b - E1 - w, y + h / 2 - 16, w, 32 }, t, imWartet_ ? F::gelb : F::hoch, imWartet_ ? F::dunkel : F::text, [this] { imWartet_ = !imWartet_; imFalsch_ = false; }); y += h; }
        return zu(620, y);
    }
    float tastenT(float x, float y, float b) {
        y = auf(617, x, y, b, L"Tasten");
        const bool fe = !tasteFehler.empty(); const std::wstring t = wartetTaste ? L"Taste drücken" : L"Strg+Alt+" + tastenName(opt.taste); const float w = std::max(96.f, breite(t, 14, true) + 30), h = zeile(x, y, b, L"Taste für die Zone", fe ? tasteFehler : wartetTaste ? L"Buchstabe, Zahl oder F-Taste. Strg+Alt kommt davor, Esc bricht ab." : L"Schaltet im Spiel zur nächsten Zone.", w + 12, fe ? F::rot : 0xFF000000);
        taster({ x + b - E1 - w, y + h / 2 - 16, w, 32 }, t, wartetTaste ? F::gelb : F::hoch, wartetTaste ? F::dunkel : F::text, [this] { wartetTaste = !wartetTaste; tasteFehler.clear(); }); y = zu(617, y + h);
        y = auf(618, x, y, b, L"Fest eingestellt"); y += zeile(x, y, b, L"Strg+Alt+O", L"Merkt dir die Stelle fürs Navi."); y += zeile(x, y, b, L"Strg+Alt+T", L"Such-Timer an und aus."); y += zeile(x, y, b, L"Strg+Alt+R", L"Weg aufzeichnen an und aus."); y = zu(618, y);
        y = auf(619, x, y, b, L"Tippen"); y = schalterZ(x, y, b, L"Autokorrektur", L"Verbessert Tippfehler bei Items, Orten und Zonen. Lässt sich jedes Mal zurücknehmen.", opt.korrektur, stellt(opt.korrektur)); return zu(619, y);
    }
    // ---- Updates ----
    float updateT(float x, float y, float b) {
        y = auf(621, x, y, b, L"Updates");
        y = schalterZ(x, y, b, L"Auto-Update", opt.updates ? L"Sucht bei jedem Öffnen nach einer neuen Version und lädt sie." : L"Aus. Neue Versionen kommen nur, wenn du selbst suchst.", opt.updates, stellt(opt.updates));
        y = knopfZ(x, y, b, L"Version " + weit(VERSION_TEXT), L"Zum Suchen startet das Tool kurz neu.", L"Jetzt suchen", [this] { sucheUpdate(); });
        return zu(621, y);
    }
    void sucheUpdate() { if (stumm) return; std::wstring c = L"\"" + eigeneExe.wstring() + L"\" --suchen"; STARTUPINFOW s{ sizeof s }; PROCESS_INFORMATION p{}; if (CreateProcessW(eigeneExe.c_str(), c.data(), nullptr, nullptr, FALSE, 0, nullptr, eigeneExe.parent_path().c_str(), &s, &p)) { CloseHandle(p.hThread); CloseHandle(p.hProcess); PostMessageW(hwnd, WM_ENDE, 0, 0); } }
    // ---- Steam haengen lassen. Es wird nichts beendet: Steam und GMod stehen still, bis man auf "Auftauen" klickt oder das SCP-RP-Tool schliesst.
    frost::Frost frost_; bool frostFrage_ = false, frostPause_ = false; std::wstring frostText_; bool frostZu_ = false;
    static std::vector<std::wstring> frostZiele() { if (stumm) return { L"FrostProbe.exe" }; return { L"steam.exe", L"steamwebhelper.exe", L"gmod.exe", L"hl2.exe" }; } // bei Pruefungen nie das echte Steam
    void friere() { frostText_.clear(); frostPause_ = leser.pause; leser.pause = true; if (!frost_.halte(frostZiele())) { leser.pause = frostPause_; frostText_ = frost::finde(frostZiele()).empty() ? L"Steam läuft gerade nicht." : L"Windows lässt das nicht zu. Läuft Steam als Administrator?"; } }
    void taueAuf() { frost_.taue(); leser.pause = frostPause_; }
    bool frostAn() { if (frost_.an()) { frost_.pruefe(); if (!frost_.an()) leser.pause = frostPause_; } return frost_.an(); }
    float frostT(float x, float y, float b) {
        y = auf(609, x, y, b, L"Steam"); const bool an = frostAn();
        y = knopfZ(x, y, b, an ? L"Steam hängt" : L"Steam einfrieren", an ? L"Steam und GMod stehen still. Bleibt es lange so, trennt dich der Server." : frostFrage_ ? L"GMod bleibt dann auch stehen, und der Server trennt dich nach kurzer Zeit." : L"Steam und GMod reagieren nicht mehr, werden aber nicht beendet. Damit kann man Offline-Flucht begehen, aber für die Admins steht im Log, dass dein GMod gecrasht ist.", an ? L"Auftauen" : frostFrage_ ? L"Wirklich?" : L"Einfrieren", [this, an] { if (an) taueAuf(); else if (frostFrage_) { frostFrage_ = false; friere(); } else { frostFrage_ = true; frostText_.clear(); } }, an);
        if (!frostText_.empty()) y = textZ(x, y - 8, b, frostText_, F::rot); return zu(609, y);
    }
    float speicherT(float x, float y, float b) {
        y = auf(604, x, y, b, L"Speicher"); y += zeile(x, y, b, L"Funde und Screenshots", std::filesystem::path(buch.ordner).make_preferred().wstring()); const float k = (b - 2 * E1 - 8) / 2;
        taster({ x + E1, y, k, 32 }, L"Ordner öffnen", F::hoch, F::text, [this] { oeffne(buch.ordner.c_str()); }); taster({ x + E1 + 8 + k, y, k, 32 }, L"Ordner ändern", F::hoch, F::text, [this] { PostMessageW(hwnd, WM_ORT, 0, 0); }); y += 40;
        if (!standard.empty() && umzug::glatt(buch.ordner) != umzug::glatt(standard)) { taster({ x + E1, y, b - 2 * E1, 32 }, L"Zurück neben das Programm", F::hoch, F::text, [this] { PostMessageW(hwnd, WM_ORT, 1, 0); }); y += 40; } if (!ortFehler.empty()) y += umbruch(ortFehler, x + E1, y, b - 2 * E1, 12, F::rot) + 8; y += 4;
        if (fotoZahl < 0) zaehleFotos(); wchar_t mb[32]; swprintf_s(mb, L"%.1f MB", fotoMb); for (auto& c : mb) if (c == L'.') c = L','; std::wstring s = z(fotoZahl) + (fotoZahl == 1 ? L" Screenshot, " : L" Screenshots, ") + mb + L"."; if (opt.fotos == 0) s += L" Neue kommen nicht dazu."; else if (opt.fotos < 3) s += L" Ältere löscht das SCP-RP-Tool beim nächsten Start, offene Fragen behalten ihr Bild.";
        y = wahlZ(x, y, b, L"Screenshots aufheben", s, { L"Nie", L"7 Tage", L"30 Tage", L"Immer" }, opt.fotos, [this](int i) { opt.fotos = i; merkeOptionen(); }); if (opt.fotos == 1 || opt.fotos == 2) y = schalterZ(x, y, b, L"Fotos von Funden behalten", L"Sie bleiben, auch wenn sie älter sind.", opt.album, [this](bool an) { opt.album = an; merkeOptionen(); });
        y = wahlZ(x, y, b, L"Clips aufheben", opt.clips ? L"Zu jedem Fund ein paar Sekunden zum Nachsehen, im „Verlauf“. Danach löscht das SCP-RP-Tool sie selbst. Solange ein Name fehlt, bleiben sie bis zu 7 Tage." : L"Das SCP-RP-Tool sucht trotzdem das beste Bild aus, behält den Clip aber nicht.", { L"Nie", L"1 Tag", L"7 Tage" }, opt.clips, [this](int i) { opt.clips = i; merkeOptionen(); });
        if (!buch.sicherung.empty()) { const bool gut = buch.gesichert || buch.liste.empty(); y = knopfZ(x, y, b, L"Sicherung", gut ? L"Jede Suche wird sofort gespeichert und zusätzlich in „Dokumente“ gesichert, für jeden Tag eine Kopie." : L"Die Kopie hat nicht geklappt. Deine Funde sind trotzdem normal gespeichert.", L"Öffnen", [this] { std::error_code e; std::filesystem::create_directories(buch.sicherung, e); oeffne(buch.sicherung.c_str()); }); } return zu(604, y);
    }
    // ---- Kostenlose KI auf diesem PC ----
    std::wstring lokalStand() { if (lokalKi.stand() == lokal::Stand::Packt) return L"Wird entpackt"; wchar_t t[60]; const double d = (double)lokalKi.geladen.load(), g = (double)lokal::ganz(); swprintf_s(t, L"Lädt, %.0f %%", std::floor(d * 100 / g)); return t; }
    float lokalT(float x, float y, float b) {
        using lokal::Stand; const Stand s1 = lokalKi.stand(); y = auf(605, x, y, b, L"Items erkennen"); const auto f1 = lokalKi.fehler();
        if (s1 == Stand::Da) {
            y = schalterZ(x, y, b, L"KI hilft beim Erkennen", L"Findet das Tool selbst keinen klaren Namen, sieht sich die KI den Clip an und trägt das Item ein.", opt.lokal, stellt(opt.lokal)); const int w = lokalKi.wartet(), n = lokalKi.fragen, t = lokalKi.treffer; std::wstring s = !f1.empty() ? f1 : w ? z(w) + (w == 1 ? L" Fund wird gerade angesehen." : L" Funde werden gerade angesehen.") : n ? L"Seit dem Start " + z(n) + (n == 1 ? L" Fund" : L" Funde") + L" angesehen, " + z(t) + L" erkannt." : L"Bereit. Alles bleibt auf deinem PC, und es kostet nichts.";
            y = knopfZ(x, y, b, L"KI-Dateien", s, lokalWeg ? L"Wirklich?" : L"Löschen", [this] { if (lokalWeg) lokalKi.entferne(); lokalWeg = !lokalWeg; });
        } else if (s1 == Stand::Laedt || s1 == Stand::Packt) {
            const float h = zeile(x, y, b, lokalStand(), L"Du kannst weiterspielen. Brichst du ab, geht es beim nächsten Mal an dieser Stelle weiter.", 120); taster({ x + b - E1 - 104, y + h / 2 - 16, 104, 32 }, L"Abbrechen", F::hoch, F::text, [this] { lokalKi.halt(); }); y += h; const R4 q{ x + E1, y + 2, b - 2 * E1, 6 }; rund(q, 3, F::ueber, .14f); rund({ q.x, q.y, std::max(6.f, q.w * (float)((double)lokalKi.geladen / lokal::ganz())), q.h }, 3, F::gelb); y += 20;
        } else {
            y = knopfZ(x, y, b, L"Items automatisch erkennen", L"Eine kostenlose KI, die auf deinem PC läuft. Sie erkennt Items, die das Tool allein nicht lesen kann. Einmal 1,6 GB laden, danach ohne Internet.", s1 == Stand::Fehler ? L"Noch einmal" : L"Laden", [this] { lokalKi.lade(); }, true); if (!f1.empty()) y = textZ(x, y - 8, b, f1, F::rot);
        }
        y = textZ(x, y - 4, b, L"Modell: Qwen3-VL-2B von Hugging Face, gestartet mit llama.cpp von GitHub.", F::matt, 12); y = zu(605, y);
        { y = auf(622, x, y, b, L"Von dir gelernt"); const int n1 = (int)gelernt.namen().size(), f2 = gelernt.fehler(); if (!n1) y += zeile(x, y, b, L"Noch nichts", L"Trag ein Item selbst ein, dann kennt das Tool den Namen beim nächsten Mal."); else y = knopfZ(x, y, b, z(n1) + (n1 == 1 ? L" Item, " : L" Items, ") + z(f2) + L" Lesefehler", L"Trägst du ein Item selbst ein, kennt das Tool den Namen beim nächsten Mal. Hat es sich verlesen, merkt es sich auch das.", lernWeg ? L"Wirklich?" : L"Vergessen", [this] { if (lernWeg) { gelernt.vergiss(); namenN_ = (size_t)-1; } lernWeg = !lernWeg; }); if (const int bn = karotten.beurteilt()) y += zeile(x, y, b, karotten.zahl() == 1 ? std::wstring(L"1 Karotte für die KI") : z(karotten.zahl()) + L" Karotten für die KI", z(karotten.zahl()) + L" von " + z(bn) + L" Namen haben gestimmt."); y = zu(622, y); }
        return y;
    }
    // ---- Discord ----
    float dcSchalter(float x, float y, float b, const wchar_t* t, const wchar_t* info, discord::Art a) { return schalterZ(x, y, b, t, info, opt.dc >> a & 1, [this, a](bool w) { opt.dc = w ? opt.dc | 1 << a : opt.dc & ~(1 << a); merkeOptionen(); }); }
    float discordT(float x, float y, float b) {
        using namespace discord; auto [lage, fehler] = bote.lage(); y = auf(610, x, y, b, L"Discord");
        if (lage == Bote::Lage::Aus) {
            y = knopfZ(x, y, b, L"In einen Channel mitschreiben", L"In Discord: Channel bearbeiten, Integrationen, Webhooks, neuer Webhook, Link kopieren. Dann hier einfügen. Name und Bild setzt das Tool selbst.", L"Link einfügen", [this] { dcLink(); }, true); if (!dcHinweis.empty()) y = textZ(x, y - 8, b, dcHinweis, F::rot); return zu(610, y);
        }
        y = knopfZ(x, y, b, lage == Bote::Lage::Fehler ? L"Problem" : lage == Bote::Lage::Prueft ? L"Wird eingerichtet" : L"Verbunden als scp-logs", !fehler.empty() ? fehler : L"Behalte den Link für dich. Wer ihn hat, kann in deinen Channel schreiben.", L"Trennen", [this] { dcTrenne(); });
        y = knopfZ(x, y, b, L"Neuer Link", dcHinweis, L"Einfügen", [this] { dcLink(); }); y = knopfZ(x, y, b, L"Test", L"", L"Meldung schicken", [this] { discord::Meldung m; m.titel = L"Test"; m.text = L"Das SCP-RP-Tool ist verbunden."; m.farbe = 0x0A84FF; bote.sende(std::move(m)); }); y = zu(610, y);
        y = auf(615, x, y, b, L"Wann"); y = wahlZ(x, y, b, L"Meldungen schicken", opt.dcwann == 1 ? L"Eine einzige Meldung, wenn du GMod schließt: Funde, Tode, Codes und Clips." : opt.dcwann ? L"Alles sofort und am Ende noch der Bericht." : L"Jede Meldung sofort.", { L"Sofort", L"Nach der Runde", L"Beides" }, opt.dcwann, [this](int i) { opt.dcwann = i; merkeOptionen(); }); y = zu(615, y); if (opt.dcwann == 1) return y;
        y = auf(611, x, y, b, L"Durchsuchen"); y = dcSchalter(x, y, b, L"Funde", L"Item, Behälter und Zone.", Fund); y = dcSchalter(x, y, b, L"Screenshot vom Fund mitschicken", L"Darauf können Namen und Chat von anderen stehen.", FundBild); y = dcSchalter(x, y, b, L"Nur Müll", L"", Muell); y = dcSchalter(x, y, b, L"Nichts gefunden", L"", Nichts); y = zu(611, y);
        y = auf(612, x, y, b, L"Spiel und Tool"); y = dcSchalter(x, y, b, L"Garry's Mod an und aus", L"", Spiel); y = dcSchalter(x, y, b, L"Server und Map", L"Verbunden, getrennt und wenn eine neue Map läuft.", discord::Server); y = dcSchalter(x, y, b, L"SCP-RP-Tool an und aus", L"", Tool); y = dcSchalter(x, y, b, L"Beruf gewechselt", L"", Beruf); y = dcSchalter(x, y, b, L"Bewusstlos, gestorben, wieder wach", L"", Leben_); y = zu(612, y);
        y = auf(613, x, y, b, L"Timer und Codes"); y = dcSchalter(x, y, b, L"Such-Timer abgelaufen", L"", SuchTimer); y = dcSchalter(x, y, b, L"Breach", L"Wenn die Erlaubnis kommen kann und wenn sie da ist.", BreachT); y = dcSchalter(x, y, b, L"New Life Rule", L"Anfang und Ende.", Nlr); y = dcSchalter(x, y, b, L"Code Green, Yellow und Red", L"", CodeT); y = zu(613, y);
        y = auf(614, x, y, b, L"Karte"); y = dcSchalter(x, y, b, L"Navi", L"Wohin du dich führen lässt.", discord::Navi); y = dcSchalter(x, y, b, L"Wege aufzeichnen", L"Anfang und Ende.", Wege); return zu(614, y);
    }
