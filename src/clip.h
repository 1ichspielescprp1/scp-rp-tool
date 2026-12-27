// Kurze Clips statt einzelner Screenshots. Waehrend einer Suche laeuft eine kleine Aufnahme mit (etwa acht Bilder je Sekunde, nur im
// Arbeitsspeicher). Danach werden alle Bilder in Ruhe ausgewertet: Was steht auf den Schildern, und welches Bild zeigt den Fund am besten?
// Wird aus lesen.h eingebunden, nach Leser, liesItem und liesKaesten.
#pragma once
#include <shlwapi.h>
#include <condition_variable>

using JpegB = std::vector<uint8_t>;
inline JpegB packeJpeg(IWICImagingFactory* f, const Bild& b, float guete) {
    ComPtr<IStream> s; ComPtr<IWICBitmapEncoder> en; ComPtr<IWICBitmapFrameEncode> fr; ComPtr<IPropertyBag2> pb; ComPtr<IWICBitmap> bm; JpegB r; if (!f || !b.w || FAILED(CreateStreamOnHGlobal(nullptr, TRUE, &s))) return r;
    if (FAILED(f->CreateEncoder(GUID_ContainerFormatJpeg, nullptr, &en)) || FAILED(en->Initialize(s.Get(), WICBitmapEncoderNoCache)) || FAILED(en->CreateNewFrame(&fr, &pb))) return r;
    PROPBAG2 o{}; wchar_t n[] = L"ImageQuality"; o.pstrName = n; VARIANT v; VariantInit(&v); v.vt = VT_R4; v.fltVal = guete; pb->Write(1, &o, &v); if (FAILED(fr->Initialize(pb.Get()))) return r; fr->SetSize(b.w, b.h);
    f->CreateBitmapFromMemory(b.w, b.h, GUID_WICPixelFormat32bppBGR, b.w * 4, (UINT)b.px.size(), (BYTE*)b.px.data(), &bm); if (!bm || FAILED(fr->WriteSource(bm.Get(), nullptr)) || FAILED(fr->Commit()) || FAILED(en->Commit())) return r;
    STATSTG st{}; s->Stat(&st, STATFLAG_NONAME); r.resize((size_t)st.cbSize.QuadPart); LARGE_INTEGER null{}; s->Seek(null, STREAM_SEEK_SET, nullptr); ULONG da = 0; s->Read(r.data(), (ULONG)r.size(), &da); r.resize(da); return r;
}
// w = gewuenschte Groesse, 0 = wie gespeichert
inline std::optional<Bild> entpackeJpeg(IWICImagingFactory* f, const JpegB& j, int w = 0, int h = 0) {
    if (!f || j.empty()) return {}; ComPtr<IWICStream> s; ComPtr<IWICBitmapDecoder> d; ComPtr<IWICBitmapFrameDecode> fr; ComPtr<IWICFormatConverter> c; ComPtr<IWICBitmapScaler> sk;
    if (FAILED(f->CreateStream(&s)) || FAILED(s->InitializeFromMemory((BYTE*)j.data(), (DWORD)j.size())) || FAILED(f->CreateDecoderFromStream(s.Get(), nullptr, WICDecodeMetadataCacheOnDemand, &d)) || FAILED(d->GetFrame(0, &fr))) return {};
    IWICBitmapSource* q = fr.Get(); if (w) { if (FAILED(f->CreateBitmapScaler(&sk)) || FAILED(sk->Initialize(fr.Get(), w, h, WICBitmapInterpolationModeFant))) return {}; q = sk.Get(); }
    if (FAILED(f->CreateFormatConverter(&c)) || FAILED(c->Initialize(q, GUID_WICPixelFormat32bppBGR, WICBitmapDitherTypeNone, nullptr, 0, WICBitmapPaletteTypeCustom))) return {};
    UINT b1, h1; c->GetSize(&b1, &h1); if (!b1 || !h1 || b1 > 8192 || h1 > 8192) return {}; Bild b; b.w = b1; b.h = h1; b.px.resize((size_t)b1 * h1 * 4); if (FAILED(c->CopyPixels(nullptr, b1 * 4, (UINT)b.px.size(), b.px.data()))) return {}; return b;
}

namespace clip {
struct Frame { Zeit t = 0; std::shared_ptr<const JpegB> j; };
struct Film { std::vector<Frame> f; Zeit fertig = 0; int best = -1; }; // was im Verlauf liegt
// ---------- Datei ----------
// "SCPCLIP1", Zeit des Fundes, Nummer des besten Bildes, Anzahl, dann je Bild Zeit, Laenge und JPEG
inline std::filesystem::path datei(const std::filesystem::path& ordner, Zeit id) { return ordner / L"clips" / (std::to_wstring(id) + L".clip"); }
inline bool speichere(const Film& k, const std::filesystem::path& p) {
    std::error_code e; std::filesystem::create_directories(p.parent_path(), e); auto neu = p; neu += L".neu";
    { std::ofstream o(neu, std::ios::binary | std::ios::trunc); auto w = [&](auto v) { o.write((const char*)&v, sizeof v); }; o.write("SCPCLIP1", 8); w((int64_t)k.fertig); w((int32_t)k.best); w((uint32_t)k.f.size()); for (auto& f : k.f) { w((int64_t)f.t); w((uint32_t)f.j->size()); o.write((const char*)f.j->data(), f.j->size()); } if (!o.flush()) { o.close(); std::filesystem::remove(neu, e); return false; } }
    std::filesystem::rename(neu, p, e); if (e) std::filesystem::remove(neu, e); return std::filesystem::exists(p, e);
}
inline std::optional<Film> lade(const std::filesystem::path& p) {
    std::ifstream i(p, std::ios::binary); char k[8]; if (!i.read(k, 8) || memcmp(k, "SCPCLIP1", 8)) return {}; Film r; int64_t t; int32_t b; uint32_t n, l; auto w = [&](auto& v) { return (bool)i.read((char*)&v, sizeof v); };
    if (!w(t) || !w(b) || !w(n) || n > 200) return {}; r.fertig = t; for (uint32_t q = 0; q < n; q++) { if (!w(t) || !w(l) || !l || l > 4'000'000) return {}; auto j = std::make_shared<JpegB>(l); if (!i.read((char*)j->data(), l)) return {}; r.f.push_back({ t, std::move(j) }); } if (r.f.empty()) return {}; r.best = std::clamp(b, 0, (int)n - 1); return r;
}

// ---------- Auswerten ----------
struct Stimme { std::wstring roh; bool waffe = false, kasten = false; int bild = 0; float guete = 0; };
struct Urteil { std::wstring name; bool waffe = false, kasten = false; int stimmen = 0, bild = -1; bool sicher() const { return stimmen >= 3; } };
inline RECT in(const RECT& a, const RECT& f) { return { std::max(0L, a.left - f.left), std::max(0L, a.top - f.top), a.right - f.left, std::min(a.bottom, f.bottom) - f.top }; }

// Sammelt, was auf den Bildern steht. Kommt Bild fuer Bild dran, das Urteil gibt es jederzeit.
class Auswertung {
public:
    std::function<std::wstring(const std::wstring&)> kennt; // richtiger Name zu etwas Verlesenem, leer = unbekannt
    std::wstring ort; int w = 0, h = 0; Zeit balken = 0, fertig = 0;
    struct Blatt { Zeit t; bool balken = false; int still = 0; }; std::vector<Blatt> blatt; std::vector<Stimme> stimmen; std::vector<std::wstring> alt;
    void sieh(Leser& l, const Bild& b, Zeit t) {
        const int nr = (int)blatt.size(); const RECT f = bereichFoto(w, h); Blatt q{ t }; const bool vorher = t <= balken; // da lief der Balken sicher noch
        const auto fp = abdruck(b); const bool gleich = nr && anders(fp, vor_) < 2.2; q.still = gleich ? blatt.back().still + 1 : 0; vor_ = fp;
        if (gleich && q.still % 4) { q.balken = blatt.back().balken; blatt.push_back(q); if (!vorher) for (size_t i = 0, n = stimmen.size(); i < n; i++) if (stimmen[i].bild == nr - 1) { auto s = stimmen[i]; s.bild = nr; stimmen.push_back(s); } return; } // steht still, dasselbe noch einmal zu lesen bringt nichts
        const auto item = b.ausschnitt(in(bereichItem(w, h), f)); const auto sb = waffenSchild(item); auto i = liesItem(l, item, q.still || nr % 3 == 0);
        auto kaest = liesKaesten(l, b.ausschnitt(in(bereichAufheben(w, h), f))); if (vorher) { if (!i.name.empty()) alt.push_back(i.name); for (auto& k : kaest) kastenAlt_.push_back(k); q.balken = true; blatt.push_back(q); return; }
        q.balken = deuteMitte(l.lies(b.ausschnitt(in(bereichMitte(w, h), f)))).lage == Lage::Sucht;
        if (!i.name.empty() && !gleicherName(i.name, ort) && !drin(alt, i.name)) { float g = 15; if (i.waffe && sb) { const float sw = float(sb->right - sb->left), sh = float(sb->bottom - sb->top); g = std::min(sh, 40.f) - (float)std::hypot((sb->left + sb->right) / 2. - item.w / 2., (sb->top + sb->bottom) / 2. - item.h * .4) * .03f; if (sb->left < 4 || sb->top < 4 || sb->right > item.w - 4 || sw < 30) g -= 30; } stimmen.push_back({ i.name, i.waffe, false, nr, g }); }
        for (auto& k : kaest) if (!drin(kastenAlt_, k)) stimmen.push_back({ k, false, true, nr, 0 });
        blatt.push_back(q);
    }
    Urteil urteil() const {
        auto kennt = [this](const std::wstring& n) { auto i = gemerkt_.find(n); if (i == gemerkt_.end()) i = gemerkt_.emplace(n, this->kennt ? this->kennt(n) : std::wstring()).first; return i->second; };
        struct Gruppe { std::map<std::wstring, float> form; float n = 0; int zahl = 0; bool waffe = false, kasten = false, bekannt = false; std::wstring kern; }; std::vector<Gruppe> g; std::vector<int> zu(stimmen.size(), -1);
        for (size_t i = 0; i < stimmen.size(); i++) { auto& s = stimmen[i]; const auto k = kennt(s.roh); const auto n = k.empty() ? s.roh : k; auto q = std::find_if(g.begin(), g.end(), [&](auto& x) { return x.kern == n || gleicherName(x.kern, n) || teil(x.kern, n) || teil(n, x.kern); }); if (q == g.end()) { g.push_back({}); q = g.end() - 1; q->kern = n; } else if (!k.empty() && !q->bekannt) q->kern = n;
            const float wert = (s.kasten ? 1.5f : s.guete < -10 ? .4f : 1.f) + (k.empty() ? 0 : .5f); q->form[n] += wert; q->n += wert; q->zahl++; q->waffe |= s.waffe; q->kasten |= s.kasten; q->bekannt |= !k.empty(); zu[i] = int(q - g.begin()); }
        Urteil r; int best = -1; for (int i = 0; i < (int)g.size(); i++) if (best < 0 || g[i].n > g[best].n + .01f) best = i; // bei Gleichstand gilt, was zuerst da war
        if (best >= 0 && (g[best].zahl >= 2 || g[best].bekannt)) { auto& q = g[best]; auto f = std::max_element(q.form.begin(), q.form.end(), [&](auto& a, auto& b) { const bool ka = !kennt(a.first).empty(), kb = !kennt(b.first).empty(); return ka != kb ? kb : a.second != b.second ? a.second < b.second : a.first.size() < b.first.size(); }); r.name = f->first; r.waffe = q.waffe; r.kasten = q.kasten; r.stimmen = q.zahl; } else best = -1;
        // Bestes Bild: am liebsten mit gut lesbarem Schild, sonst mit dem Kasten vom Aufheben, sonst kurz nach dem Ende. Nie mit Balken.
        std::vector<float> p(blatt.size(), 0); for (size_t i = 0; i < blatt.size(); i++) p[i] = blatt[i].balken ? -1e6f : 30 - std::min(60.f, std::abs(float(blatt[i].t - fertig - 350)) / 60) + std::min(blatt[i].still, 3) * 2.f;
        for (size_t i = 0; i < stimmen.size(); i++) if (best >= 0 && zu[i] == best && !blatt[stimmen[i].bild].balken) { auto& s = stimmen[i]; p[s.bild] = std::max(p[s.bild], (s.kasten ? 60 : 110 + s.guete) + std::min(blatt[s.bild].still, 3) * 2.f); }
        for (size_t i = 0; i < p.size(); i++) if (p[i] > -1e5f && (r.bild < 0 || p[i] > p[r.bild])) r.bild = (int)i; return r;
    }
    bool wieVorher(size_t i) const { return i < blatt.size() && blatt[i].still > 0; }
private:
    mutable std::map<std::wstring, std::wstring> gemerkt_; std::vector<std::wstring> kastenAlt_; std::array<uint8_t, 576> vor_{};
    static bool drin(const std::vector<std::wstring>& v, const std::wstring& n) { for (auto& q : v) if (gleicherName(q, n)) return true; return false; }
    static bool teil(const std::wstring& k, const std::wstring& g) { const auto a = norm(k), b = norm(g); return a.size() >= 5 && b.size() > a.size() && b.size() - a.size() <= 3 && (b.starts_with(a) || b.ends_with(a)); } // am Rand abgeschnitten
    static std::array<uint8_t, 576> abdruck(const Bild& b) { std::array<uint8_t, 576> r{}; for (int y = 0; y < 18; y++) for (int x = 0; x < 32; x++) { int s = 0; for (int k = 0; k < 9; k++) { const uint8_t* p = &b.px[((size_t)((y * 3 + k / 3) * 2 + 1) * b.h / 108 * b.w + (size_t)((x * 3 + k % 3) * 2 + 1) * b.w / 192) * 4]; s += p[0] + p[1] * 2 + p[2]; } r[y * 32 + x] = uint8_t(s / 36); } return r; }
    static double anders(const std::array<uint8_t, 576>& a, const std::array<uint8_t, 576>& b) { int s = 0; for (int i = 0; i < 576; i++) s += std::abs(a[i] - b[i]); return s / 576.; }
};

// ---------- Aufnehmen ----------
// Zwei Faeden: einer nimmt auf, einer liest. Beide laufen mit niedriger Prioritaet und schlafen, wenn keine Suche laeuft.
class Kamera {
public:
    std::function<std::optional<RECT>(bool&)> fenster; std::function<Bild(RECT, int, int)> kamera; std::function<std::wstring(const std::wstring&)> kennt;
    std::function<void(Zeit, const std::wstring&, bool waffe, bool kasten, int stimmen)> name; std::function<void(Zeit, const Bild&)> foto; std::function<void(Zeit, const Film&)> film; // film leer = keinen behalten
    std::function<void(Zeit, const std::wstring& ort, std::vector<Bild>, bool schild)> unklar; // kein klarer Name: die besten Bilder in 1280 x 720 fuer die KI
    std::atomic<int> dauer = 10000, bilder = 0; std::atomic<double> msAufnahme = 0;
    void start() { if (th1_.joinable()) return; ende_ = false; th1_ = std::thread([this] { nimm(); }); th2_ = std::thread([this] { lies(); }); }
    void stopp() { { std::lock_guard l(m_); ende_ = true; } cv_.notify_all(); if (th1_.joinable()) th1_.join(); if (th2_.joinable()) th2_.join(); }
    ~Kamera() { stopp(); }
    void balken(Zeit t) { { std::lock_guard l(m_); if (jetzt_ && jetzt_->fertig) { jetzt_->ende = t; jetzt_->zu = true; jetzt_.reset(); } if (!jetzt_) jetzt_ = std::make_shared<Akt>(); jetzt_->balken = t; } cv_.notify_all(); }
    void fertig(Zeit id, const std::wstring& ort, Zeit t) { { std::lock_guard l(m_); if (!jetzt_ || jetzt_->fertig) { if (jetzt_) { jetzt_->ende = t; jetzt_->zu = true; } jetzt_ = std::make_shared<Akt>(); } jetzt_->id = id; jetzt_->ort = ort; jetzt_->fertig = t; if (!jetzt_->balken) jetzt_->balken = t - 1500; reihe_.push_back(jetzt_); } cv_.notify_all(); }
    void verwirf() { std::lock_guard l(m_); if (jetzt_ && !jetzt_->fertig) jetzt_.reset(); }
    void schluss(Zeit t) { std::lock_guard l(m_); if (jetzt_ && jetzt_->fertig) { jetzt_->ende = t; jetzt_->zu = true; jetzt_.reset(); } }
    bool laeuft() { std::lock_guard l(m_); return jetzt_ || !reihe_.empty(); }
private:
    struct Akt { Zeit id = 0, balken = 0, fertig = 0, ende = 0; bool zu = false; std::wstring ort; int w = 0, h = 0; std::vector<Frame> f; };
    std::thread th1_, th2_; std::mutex m_; std::condition_variable cv_; bool ende_ = false; std::shared_ptr<Akt> jetzt_; std::deque<std::shared_ptr<Akt>> reihe_;
    static Zeit uhr() { return Buch::jetzt(); }
    void nimm() {
        winrt::init_apartment(winrt::apartment_type::multi_threaded); SetThreadPriority(GetCurrentThread(), THREAD_PRIORITY_BELOW_NORMAL);
        { auto f = wic(); while (true) {
            std::shared_ptr<Akt> a; { std::unique_lock l(m_); cv_.wait(l, [&] { return ende_ || jetzt_; }); if (ende_) break; a = jetzt_; }
            const Zeit t = uhr(); bool da = false; auto r = fenster(da); int w = 0, h = 0; Frame q; if (r) { w = r->right - r->left; h = r->bottom - r->top; }
            if (w >= 640 && h >= 480) { q.t = t; auto b = kamera(versetzt(bereichFoto(w, h), *r), 0, 0); q.j = std::make_shared<JpegB>(packeJpeg(f.Get(), b, .9f)); }
            const Zeit kostet = uhr() - t; msAufnahme = msAufnahme * .9 + kostet * .1;
            { std::lock_guard l(m_); if (q.j && !q.j->empty() && !a->zu && (!a->w || (a->w == w && a->h == h))) { a->w = w; a->h = h; a->f.push_back(std::move(q)); bilder++; }
              if (!a->fertig) std::erase_if(a->f, [&](auto& x) { return x.t < t - 2500; }); // vom Balken reicht das Ende
              else if (!a->zu && (t > a->fertig + dauer || a->f.size() > 140)) { a->ende = t; a->zu = true; if (jetzt_ == a) jetzt_.reset(); } }
            Sleep((DWORD)std::clamp<Zeit>(120 - kostet, 25 + kostet, 200)); } }
        winrt::uninit_apartment();
    }
    void lies() {
        winrt::init_apartment(winrt::apartment_type::multi_threaded); SetThreadPriority(GetCurrentThread(), THREAD_PRIORITY_LOWEST);
        { Leser leser; auto f = wic(); while (true) {
            std::shared_ptr<Akt> a; { std::unique_lock l(m_); cv_.wait(l, [&] { return ende_ || !reihe_.empty(); }); if (ende_) break; a = reihe_.front(); }
            Auswertung w; std::vector<Frame> da; std::wstring gesagt; int gesagtN = 0, gezeigt = -1; Zeit ersterFoto = 0; { std::lock_guard l(m_); w.kennt = kennt; w.ort = a->ort; w.balken = a->balken; w.fertig = a->fertig; }
            auto melde = [&](bool schluss) {
                const auto u = w.urteil(); if (!u.name.empty() && (u.sicher() || schluss) && (u.name != gesagt || (schluss && u.stimmen > gesagtN))) { gesagt = u.name; gesagtN = u.stimmen; if (name) name(a->id, u.name, u.waffe, u.kasten, u.stimmen); }
                if (u.bild >= 0 && u.bild != gezeigt && (schluss || !ersterFoto || uhr() - ersterFoto > 2500)) { gezeigt = u.bild; ersterFoto = uhr(); if (foto) if (auto b = entpackeJpeg(f.Get(), *da[u.bild].j, 1280, 720)) foto(a->id, *b); }
                return u; };
            while (true) {
                std::vector<Frame> neu; bool zu; { std::lock_guard l(m_); if (ende_) break; w.w = a->w; w.h = a->h; for (size_t i = da.size(); i < a->f.size() && neu.size() < 4; i++) neu.push_back(a->f[i]); zu = a->zu; }
                for (auto& q : neu) { da.push_back(q); if (a->ende && q.t > a->ende) { w.blatt.push_back({ q.t, true }); continue; } if (auto b = entpackeJpeg(f.Get(), *q.j)) w.sieh(leser, *b, q.t); else w.blatt.push_back({ q.t, true }); }
                if (neu.empty() && zu) break; if (neu.empty()) { Sleep(100); continue; } const auto u = melde(false);
                // Ist der Name klar und das Bild gut, braucht es keine zehn Sekunden.
                if (u.stimmen >= 6 && uhr() > a->fertig + 3000) { std::lock_guard l(m_); if (!a->zu) { a->zu = true; if (jetzt_ == a) jetzt_.reset(); } }
            }
            { std::lock_guard l(m_); if (ende_) break; }
            if (!da.empty()) { const auto u = melde(true); if (unklar && (u.name.empty() || !kennt || kennt(u.name).empty())) {
                std::vector<int> n; auto dazu = [&](int i) { if (n.size() < 5 && i >= 0 && !w.blatt[i].balken && std::find(n.begin(), n.end(), i) == n.end()) n.push_back(i); }; dazu(u.bild); bool sch = false; // zuerst, wo schon Schrift zu sehen war, dann gleichmaessig verteilt
                for (auto& s : w.stimmen) { sch |= s.waffe; if (n.size() < 3) dazu(s.bild); } std::vector<int> f1; for (int i = 0; i < (int)da.size() && i < (int)w.blatt.size(); i++) if (!w.blatt[i].balken && !w.blatt[i].still && da[i].t > a->fertig - 900) f1.push_back(i); for (int k = 0; k < 4 && !f1.empty(); k++) dazu(f1[f1.size() * k / 4]);
                std::vector<Bild> v; for (int i : n) if (auto b = entpackeJpeg(f.Get(), *da[i].j, 1280, 720)) v.push_back(std::move(*b)); if (!v.empty()) unklar(a->id, a->ort, std::move(v), sch); }
              if (film) film(a->id, schneide(f.Get(), da, w, u.bild, a->fertig)); }
            std::lock_guard l(m_); reihe_.pop_front();
        } }
        winrt::uninit_apartment();
    }
    // Fuer den Verlauf reicht es kleiner und seltener: hoechstens 24 Bilder, keine doppelten.
    static Film schneide(IWICImagingFactory* f, const std::vector<Frame>& v, const Auswertung& w, int best, Zeit fertig) {
        Film r; r.fertig = fertig; std::vector<int> n; Zeit vor = 0; for (int i = 0; i < (int)v.size(); i++) if (i == best || (v[i].t > fertig - 700 && v[i].t - vor >= 330 && !(w.wieVorher(i) && v[i].t - vor < 1500))) { n.push_back(i); vor = v[i].t; }
        while (n.size() > 24) { size_t k = 1; for (size_t i = 1; i + 1 < n.size(); i++) if (n[i] != best && (n[k] == best || v[n[i + 1]].t - v[n[i - 1]].t < v[n[k + 1]].t - v[n[k - 1]].t)) k = i; n.erase(n.begin() + k); }
        for (int i : n) if (auto b = entpackeJpeg(f, *v[i].j, 960, 540)) { if (i == best) r.best = (int)r.f.size(); r.f.push_back({ v[i].t, std::make_shared<JpegB>(packeJpeg(f, *b, .8f)) }); } return r;
    }
};
}
