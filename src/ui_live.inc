    // Live verbunden: was die anderen gerade machen, und was man selbst schickt. Wird in die Klasse App eingebunden.
    struct Kollege {
        std::wstring name, karte, zone, beruf; bool da = false, spielt = false, nimmtAuf = false; std::optional<Ort3> pos, zeigt; Leben lebt = Leben::Wach; double nlr = 0, suche = 0, stand = -100; Weg spur; std::vector<Weg> wege; // zeigt = gleitet pos hinterher
        bool braucht = false; std::wstring gesendet; // die Gegenrichtung: braucht noch alles, Karte der zuletzt ganz gesendeten Stellen
    };
    netz::Live live; std::map<std::wstring, Kollege> kollegen; std::wstring folgeWem, liveText; bool liveGut = true, liveWeg = false; std::atomic<bool> liveNeu = true, wegeNeu = true, schrankLive = false; std::vector<Ort3> stellenNeu_; std::wstring stellenKarte_; double liveT_ = -100, wegT_ = -100, stelleT_ = -100, hierT = -100;
    static std::wstring idText(uint64_t i) { wchar_t b[20]; swprintf_s(b, L"%016llx", i); return b; }
    static uint64_t idZahl(const std::wstring& s) { return wcstoull(s.c_str(), nullptr, 16); }
    static constexpr bool liveAn() { return false; } // abgeschaltet, siehe netz_aus.h
    int liveDa() const { int n = 0; for (auto& [i, k] : kollegen) n += k.da; return n; }
    std::filesystem::path ordnerVon(const std::wstring& id) const { return teilen.ab() / id; }
    std::wstring nameVon(const std::wstring& id) const { if (auto i = kollegen.find(id); i != kollegen.end() && !i->second.name.empty()) return i->second.name; for (auto& p : teilen.personen) if (p.id == id) return p.name; return L"Kollege"; }
    bool zaehlt(const std::wstring& id) const { for (auto& p : teilen.personen) if (p.id == id) return p.an; return !teilen.ohne.count(id); } // ausgeschaltet heisst: auch keine Wege und Bereiche
    static UINT personFarbe(size_t n) { static const UINT f[] = { 0x2F7DF6, 0x9B59D0, 0x34A853, 0xF08A24, 0xE0528A, 0x1AA3B0, 0x5B5BD6 }; return f[n % std::size(f)]; }
    UINT farbeVon(const std::wstring& id) const { for (size_t i = 0; i < teilen.personen.size(); i++) if (teilen.personen[i].id == id) return personFarbe(i); return 0x2F7DF6; }

    // Welche Karte ist zu sehen? Die eigene, sonst die des Kollegen, sonst die groesste.
    const Karte* karteHier() const {
        if (auto* k = karten.jetzt()) return k; for (int r = 0; r < 2; r++) for (auto& [i, k] : kollegen) if (k.da && !k.karte.empty() && (r || i == folgeWem)) if (auto* q = karten.nach(k.karte)) return q; return karten.gezeigt();
    }
    // Wem folgt die Kamera? Einem angeklickten Kollegen, oder von selbst, wenn man gerade nicht im Spiel ist.
    Kollege* gefolgt(const Karte& k, bool da, std::wstring* wer = nullptr) {
        for (int r = 0; r < 2; r++) { if (r && da) break; for (auto& [i, q] : kollegen) if (q.da && q.zeigt && q.karte == k.name && (r || i == folgeWem)) { if (wer) *wer = i; return &q; } } return nullptr;
    }

    // ---- Verbinden. Alles hier ohne Sperre aufrufen: stopp() wartet auf den Verbindungsfaden, und der braucht sie. ----
    void starteLive() {}

    // ---- Senden: laeuft im Verbindungsfaden ----
    void liveTakt() {
        std::vector<std::pair<uint64_t, std::pair<char, netz::Roh>>> raus; std::optional<Person> ich; std::vector<uint64_t> anWen; netz::Roh stand1;
        {
            std::lock_guard l(sperre); const double t = uhr(); auto* k = karten.jetzt(); const bool da = hier && k && (demo ? t - hierT < 3600 : leser.status().position), zeig = opt.livepos;
            if (stellenKarte_ != (k ? k->name : L"") && k) { stellenKarte_ = k->name; stellenNeu_.clear(); }
            { // Stand: klein, bis zu vier Mal in der Sekunde
                auto f = [](double d) { char b[24]; sprintf_s(b, "%.0f", d); return std::string(b); }; std::string s = "{\"n\":" + jsonText(teilen.name.empty() ? L"Kollege" : teilen.name); if (gmodDa_()) s += ",\"g\":1"; if (zeig && k) s += ",\"k\":" + jsonText(k->name);
                if (zeig && da) { s += ",\"p\":[" + f(hier->x) + "," + f(hier->y) + "," + f(hier->z) + "]"; if (auto z1 = k->zone(*hier, buch.lehren); !z1.empty()) s += ",\"z\":" + jsonText(z1); }
                if (lebt != Leben::Wach) s += ",\"l\":" + std::to_string((int)lebt); if (nlru.bis > Buch::jetzt()) s += ",\"r\":" + std::to_string((nlru.bis - Buch::jetzt()) / 1000); if (!beruf.empty()) s += ",\"b\":" + jsonText(beruf.substr(0, 40)); if (zeig && nimmtAuf) s += ",\"a\":1"; stand1 = s + "}";
            }
            for (auto& [i, q] : kollegen) if (q.da) anWen.push_back(idZahl(i)); if (anWen.empty()) { stellenNeu_.clear(); } else {
                bool alle1 = false; for (auto& [i, q] : kollegen) alle1 |= q.da && q.braucht;
                if (alle1 || liveNeu || (schrankLive && t - liveT_ > 30)) { ich = teilen.ich(buch, schraenke); liveNeu = schrankLive = false; liveT_ = t; }
                const bool wn = zeig && (alle1 || wegeNeu), lauf = zeig && nimmtAuf && t - wegT_ > 5; // der laufende Weg geht alle paar Sekunden neu hinaus
                if (wn) { std::string s; const size_t ab = wege.size() > 40 ? wege.size() - 40 : 0; for (size_t i = ab; i < wege.size(); i++) s += std::to_string(wege[i].start) + "\n"; for (auto& [i, q] : kollegen) if (q.da) { raus.push_back({ idZahl(i), { 'L', s } }); if (q.braucht || wegeNeu) for (size_t j = ab; j < wege.size(); j++) if (q.braucht || j + 1 == wege.size()) if (!wege[j].karte.empty()) raus.push_back({ idZahl(i), { 'W', wegText(wege[j]) } }); } wegeNeu = false; }
                else if (lauf) { wegT_ = t; if (auto& w = wege.back(); !w.karte.empty() && w.p.size() > 1) raus.push_back({ 0, { 'W', wegText(w) } }); }
                const std::wstring kn = k ? k->name : gesehen.karte; if (zeig && !kn.empty()) {
                    netz::Roh ganz; for (auto& [i, q] : kollegen) if (q.da && q.gesendet != kn) { if (ganz.empty()) ganz = "V;" + utf8(kn) + "\n" + stellenText(alleStellen(kn)); q.gesendet = kn; raus.push_back({ idZahl(i), { 'F', ganz } }); }
                    if (ganz.empty() && !stellenNeu_.empty() && t - stelleT_ > 1.5) { stelleT_ = t; raus.push_back({ 0, { 'F', "N;" + utf8(kn) + "\n" + stellenText(stellenNeu_) } }); stellenNeu_.clear(); } else if (!ganz.empty()) stellenNeu_.clear();
                }
                for (auto& [i, q] : kollegen) q.braucht = false;
            }
        }
        live.kurz(stand1); if (ich) live.sende(0, 'P', Teilen::alsText({ *ich })); for (auto& [an, r1] : raus) live.sende(an, r1.first, r1.second);
    }
    bool gmodDa_() { return demo || leser.status().gmodDa; }
    static netz::Roh stellenText(const std::vector<Ort3>& v) { netz::Roh s; for (auto& p : v) { char b[90]; sprintf_s(b, "%.0f;%.0f;%.0f\n", p.x, p.y, p.z); s += b; } return s; }
    static netz::Roh wegText(const Weg& w) { netz::Roh s = std::to_string(w.start) + ";" + std::to_string(w.ende) + ";" + utf8(w.karte) + "\n"; for (auto& q : w.p) s += Weg::zeile(q); return s; }
    std::vector<Ort3> alleStellen(const std::wstring& karte) { // alles, was fuer die eigene Karte als gesehen gilt
        Zeit seit = 0; auto v = Gesehen::stellenAus(Gesehen::datei(buch.ordner, karte), seit); for (auto& s : buch.liste) if (s.pos && s.karte == karte && s.id > seit) v.push_back(*s.pos); for (auto& w : wege) if (w.karte == karte && w.start > seit) for (auto& q : w.p) if (q.l != Leben::Tot) v.push_back(q.p); return v;
    }

    // ---- Empfangen. Alles kommt von einem anderen PC und wird geprueft. ----
    void liveWechsel(const std::wstring& id, bool da) {
        { std::lock_guard l(sperre); if (id == teilen.id) return; auto& k = kollegen[id]; k.da = da; k.braucht = da; k.gesendet.clear(); if (!da) { k.pos.reset(); k.zeigt.reset(); k.spur = {}; k.nimmtAuf = false; } if (da) { liveText.clear(); liveGut = true; if (k.name.empty()) k.name = nameVon(id); } } neuMalen();
    }
    void liveNachricht(const std::wstring& id, char art, const netz::Roh& s) {
        using namespace winrt::Windows::Data::Json; const auto gutOrt = [](const Ort3& p) { return std::isfinite(p.x) && std::isfinite(p.y) && std::isfinite(p.z) && std::abs(p.x) < 40000 && std::abs(p.y) < 40000 && std::abs(p.z) < 40000; };
        if (art == 'S') {
            JsonObject o{ nullptr }; if (!JsonObject::TryParse(winrt::to_hstring(s), o)) return; auto str = [&](const wchar_t* n, size_t l1) { auto w = o.TryLookup(n); return w && w.ValueType() == JsonValueType::String ? Teilen::rein(std::wstring(w.GetString()), l1) : std::wstring(); }; auto num = [&](const wchar_t* n) { auto w = o.TryLookup(n); const double d = w && w.ValueType() == JsonValueType::Number ? w.GetNumber() : 0; return std::isfinite(d) ? d : 0; };
            std::optional<Ort3> p; if (auto w = o.TryLookup(L"p"); w && w.ValueType() == JsonValueType::Array && w.GetArray().Size() == 3) { double d[3]; bool ok = true; for (int i = 0; i < 3; i++) { auto e = w.GetArray().GetAt(i); ok &= e.ValueType() == JsonValueType::Number; d[i] = ok ? e.GetNumber() : 0; } if (Ort3 q{ d[0], d[1], d[2] }; ok && gutOrt(q)) p = q; }
            std::lock_guard l(sperre); auto i = kollegen.find(id); if (i == kollegen.end() || !i->second.da) return; auto& k = i->second; if (auto n = str(L"n", 24); !n.empty()) k.name = n; k.karte = str(L"k", 60); k.zone = str(L"z", 40); k.beruf = str(L"b", 40); k.spielt = num(L"g") > 0; k.nimmtAuf = num(L"a") > 0; k.lebt = (Leben)std::clamp((int)num(L"l"), 0, 4); const double r1 = std::clamp(num(L"r"), 0., 7200.); k.nlr = r1 > 0 ? uhr() + r1 : 0; k.stand = uhr();
            k.pos = p; if (!p) { k.zeigt.reset(); k.spur = {}; } else { if (!k.zeigt || weg(*k.zeigt, *p) > 1200) k.zeigt = p; if (k.spur.karte != k.karte) { k.spur = {}; k.spur.karte = k.karte; } const Zeit t = Buch::jetzt(); k.spur.dazu(t, *p, k.lebt); auto& v = k.spur.p; size_t a = 0; while (a < v.size() && t - v[a].t > 120000) a++; if (a) v.erase(v.begin(), v.begin() + a); }
            neuMalen(); return;
        }
        if (art == 'P') { auto v = Teilen::ausText(s); if (!v) return; std::erase_if(*v, [&](auto& p) { return p.id != id; }); { std::lock_guard l(sperre); if (teilen.ohne.count(id)) return; nimmPersonen(std::move(*v)); } neuMalen(); return; } // jeder darf nur fuer sich selbst sprechen
        std::vector<netz::Roh> zeilen; { size_t a = 0; while (a < s.size() && zeilen.size() < 300000) { auto e = s.find('\n', a); if (e == s.npos) e = s.size(); auto z1 = s.substr(a, e - a); while (!z1.empty() && z1.back() == '\r') z1.pop_back(); zeilen.push_back(std::move(z1)); a = e + 1; } }
        if (art == 'F' && !zeilen.empty() && zeilen[0].size() > 2) {
            const auto kn = Teilen::rein(weit(zeilen[0].substr(2)), 60); if (kn.empty()) return; const bool ganz = zeilen[0][0] == 'V'; std::vector<Ort3> v; for (size_t i = 1; i < zeilen.size() && v.size() < 200000; i++) { Ort3 p; if (sscanf_s(zeilen[i].c_str(), "%lf;%lf;%lf", &p.x, &p.y, &p.z) == 3 && gutOrt(p)) v.push_back(p); }
            std::lock_guard l(sperre); if (teilen.ohne.count(id)) return; const auto d = Gesehen::datei(ordnerVon(id), kn); std::error_code e; if (!ganz && std::filesystem::file_size(d, e) > 8000000 && !e) return; if (ganz) Teilen::schreibe(d, stellenText(v)); else { std::filesystem::create_directories(d.parent_path(), e); std::ofstream f(d, std::ios::binary | std::ios::app); f << stellenText(v); }
            if (gesehen.karte == kn && zaehlt(id)) if (auto* k = karten.nach(kn)) for (auto& p : v) gesehen.steh(*k, p, false, true); neuMalen(); return;
        }
        if (art == 'L') { std::set<Zeit> da; for (auto& z1 : zeilen) da.insert(atoll(z1.c_str())); std::lock_guard l(sperre); auto& k = kollegen[id]; for (auto& w : k.wege) if (!da.count(w.start)) { std::error_code e; std::filesystem::remove(Weg::datei(ordnerVon(id), w.start), e); if (wegWahl == w.start) wegWahl = 0; } std::erase_if(k.wege, [&](auto& w) { return !da.count(w.start); }); return; }
        if (art == 'W' && zeilen.size() > 1) {
            Weg w; long long a = 0, b = 0; int n = 0; if (sscanf_s(zeilen[0].c_str(), "%lld;%lld;%n", &a, &b, &n) < 2 || n <= 0) return; const Zeit bald = Buch::jetzt() + 2 * 86400000LL; w.start = a; w.ende = b; w.karte = Teilen::rein(weit(zeilen[0].substr(n)), 60); if (a < 1000000000000LL || a > bald || b < a || b > bald || w.karte.empty()) return;
            for (size_t i = 1; i < zeilen.size() && w.p.size() < 100000; i++) { WegPunkt q; long long t; int lb; if (sscanf_s(zeilen[i].c_str(), "%lld;%lf;%lf;%lf;%d", &t, &q.p.x, &q.p.y, &q.p.z, &lb) == 5 && gutOrt(q.p) && lb >= 0 && lb < 5 && t >= a - 60000 && t <= bald) { q.t = t; q.l = (Leben)lb; w.p.push_back(q); } } if (w.p.empty()) return;
            netz::Roh d = "Weg;" + utf8(w.karte) + "\r\n"; for (auto& q : w.p) d += Weg::zeile(q); d += "Ende;" + std::to_string(w.ende) + "\r\n"; std::lock_guard l(sperre); if (teilen.ohne.count(id)) return; auto& k = kollegen[id]; for (auto& e : wege) if (e.start == w.start) return; Teilen::schreibe(Weg::datei(ordnerVon(id), w.start), d);
            for (auto& e : k.wege) if (e.start == w.start) { e = std::move(w); neuMalen(); return; } if (k.wege.size() < 200) k.wege.push_back(std::move(w)); std::sort(k.wege.begin(), k.wege.end(), [](auto& x, auto& y) { return x.start < y.start; }); neuMalen();
        }
    }
    // Neue Funde der anderen ins Buch der anderen. Braucht die Sperre. true = es gab etwas Neues.
    bool nimmPersonen(std::vector<Person> v) {
        auto g = teilen.hole(std::move(v), true); if (g.wer.empty()) return false; teilen.gleicheAn(buch); if (g.fund.id && Buch::jetzt() - g.fund.id < 15 * 60000LL) ruf = { g.von + L": " + (g.fund.item.empty() ? std::wstring(L"Fund") : g.fund.item), g.fund.ort + (g.fund.zone.empty() ? L"" : L", " + g.fund.zone), uhr(), g.fund.id };
        else if (ruf.id && uhr() - ruf.t < 10) for (auto& p : teilen.personen) for (auto i = p.suchen.rbegin(); i != p.suchen.rend(); ++i) if (i->id == ruf.id && !i->item.empty()) { ruf.titel = p.name + L": " + i->item; break; } return true; // der Name kommt oft erst eine Sekunde nach dem Fund
    }
    void ladeKollegen() { kollegen.clear(); std::error_code e; for (auto& p : teilen.personen) { auto w = Weg::alle(ordnerVon(p.id)); if (!w.empty()) { auto& k = kollegen[p.id]; k.name = p.name; k.wege = std::move(w); } } }
    void vergissKollegen(const std::wstring& id) { if (!Teilen::gueltigeId(id)) return; std::error_code e; std::filesystem::remove_all(ordnerVon(id) / L"wege", e); std::filesystem::remove_all(ordnerVon(id) / L"gesehen", e); std::filesystem::remove(ordnerVon(id), e); if (auto i = kollegen.find(id); i != kollegen.end()) { for (auto& w : i->second.wege) if (w.start == wegWahl) wegWahl = 0; i->second.wege.clear(); if (!i->second.da) kollegen.erase(i); } if (folgeWem == id) folgeWem.clear(); gesehen.karte.clear(); }

    // Die letzten Suchen von allen, die mitzaehlen. wer leer = selbst
    struct Letzte { const Suche* s; std::wstring wer; };
    std::vector<Letzte> letzteSuchen(size_t n) const {
        std::vector<Letzte> v; auto dazu = [&](const std::vector<Suche>& l, const std::wstring& w) { size_t k = 0; for (auto i = l.rbegin(); i != l.rend() && k < n; ++i, k++) v.push_back({ &*i, w }); };
        dazu(buch.liste, L""); for (auto& p : teilen.personen) if (p.an) dazu(p.suchen, p.name); std::stable_sort(v.begin(), v.end(), [](auto& a, auto& b) { return a.s->id > b.s->id; }); if (v.size() > n) v.resize(n); return v;
    }

    // ---- Auf der Karte ----
    std::wstring kollegeTut(const Kollege& k) const {
        if (!k.da) return L"Nicht verbunden"; std::wstring t = k.lebt == Leben::Tot ? L"Tot" : k.lebt == Leben::Sterbend ? L"Liegt im Sterben" : k.lebt == Leben::Bewusstlos ? L"Bewusstlos" : L""; if (const double r1 = k.nlr - uhr(); r1 > 0) t += (t.empty() ? L"NLR " : L", NLR ") + dauer((long long)r1);
        if (k.pos && karten.geladen && !karten.nach(k.karte)) return L"Diese Karte fehlt auf deinem PC"; if (t.empty()) t = !k.zone.empty() ? k.zone : k.pos ? L"Auf der Karte" : k.spielt ? L"Position unbekannt" : L"Nicht im Spiel"; if (k.nimmtAuf) t += L", zeichnet auf"; return t;
    }
    float kollegenLeiste(float x, float y) { // eine Tafel je Kollege unter der eigenen Zone. Klick: Kamera folgt
        for (auto& [id, k] : kollegen) {
            if (!k.da) continue; const UINT f = farbeVon(id); const auto tut = kollegeTut(k); const bool folgt1 = folgeWem == id, geht = k.zeigt.has_value(); const float w = std::clamp(std::max(breite(k.name, 14, true), breite(tut, 12)) + 72.f, 170.f, 320.f); const R4 q{ x, y, w, 48 };
            glas(q); if (drauf(q) && geht) rund(q, S::tafel, F::ueber, .05f); if (folgt1) ring(q, S::tafel, f, 1, 2); rund({ x + 9, y + 9, 30, 30 }, 15, f, F::hell ? .18f : .22f); text(gross1(k.name.substr(0, 1)), { x + 9, y + 9, 30, 30 }, 14, f, M_, true); text(k.name, { x + 50, y + 6, w - 60, 20 }, 14, F::text, L_, true); text(tut, { x + 50, y + 25, w - 60, 17 }, 12, k.lebt > Leben::Schlaf ? F::rot : F::matt);
            knopf(q, [this, id = id, geht] { if (!geht) return; folgeWem = folgeWem == id ? L"" : id; hand = gang = false; ebeneHand.reset(); kx = ky = 0; }); y += 54;
        }
        return y;
    }
    template <class G> void maleKollegen(G& P, const Karte& k, float fuss) {
        for (auto& [id, q] : kollegen) {
            if (!q.da || !q.zeigt || q.karte != k.name) continue; const UINT f = farbeVon(id); if (q.pos && weg(*q.zeigt, *q.pos) > 1) { const double g = still ? 1 : .18; auto& a = *q.zeigt; a.x += (q.pos->x - a.x) * g; a.y += (q.pos->y - a.y) * g; a.z += (q.pos->z - a.z) * g; faehrt = true; }
            if (opt.linie) maleSpur(P, k, fuss, q.nimmtAuf && !q.wege.empty() && q.wege.back().karte == k.name ? q.wege.back() : q.spur, f, false); if (gang && weg(*q.zeigt, { gx, gy, gz }) > 3000) continue;
            auto w = P({ q.zeigt->x, q.zeigt->y, k.bodenUnter(*q.zeigt) }); if (w.x < -900) continue; const float x = w.x, y0 = w.y, y = drei || gang ? y0 - 26 : y0; if (drei || gang) strich(x, y0, x, y, f, 2);
            rt_->FillEllipse({ { x, y }, 9, 9 }, p(F::grund)); rt_->FillEllipse({ { x, y }, 6.5f, 6.5f }, p(q.lebt > Leben::Schlaf ? F::rot : f)); rt_->DrawEllipse({ { x, y }, 11, 11 }, p(f), 1.5f); const float b = breite(q.name, 12, true) + 16; const R4 s{ x - b / 2, y - 36, b, 21 }; rund(s, 10.5f, F::flaeche, .95f); ring(s, 10.5f, f, .8f); text(q.name, s, 12, F::text, M_, true);
        }
    }
