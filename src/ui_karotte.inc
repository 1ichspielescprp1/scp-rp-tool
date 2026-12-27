    // ---- Karotte fuer die KI ----
    ComPtr<ID2D1Bitmap> karB_[2]; ID2D1RenderTarget* karRt_ = nullptr;
    ID2D1Bitmap* karBild(int i) { if (karRt_ != rt_) { karRt_ = rt_; karB_[0].Reset(); karB_[1].Reset(); } if (!karB_[i]) if (auto b = bildAusExe(103 + i, true)) rt_->CreateBitmap(D2D1::SizeU(b->w, b->h), b->px.data(), b->w * 4, D2D1::BitmapProperties({ DXGI_FORMAT_B8G8R8A8_UNORM, D2D1_ALPHA_MODE_PREMULTIPLIED }), &karB_[i]); return karB_[i].Get(); }
    static std::wstring karottenText(int n) { return n == 1 ? L"Die erste Karotte" : z(n) + L" Karotten bisher"; }
    // Die Karotte faellt herein, schwingt kurz ueber und liegt dann still.
    float karottenTafel(float x, float y, float b, const Suche& s) {
        const float h = 112; rund({ x, y, b, h }, S::knopf, F::grund); const double t = opt.licht ? std::clamp((uhr() - karotten.seit) / .55, 0., 1.) : 1; if (t < 1) neuMalen();
        const float u = (float)t - 1, g = 1 + 2.2f * u * u * u + 1.2f * u * u; // etwas ueber 1 hinaus und zurueck
        if (auto* k = karBild(0)) { const auto q = k->GetSize(); const float w = std::min(176.f, b * .5f), kh = w * q.height / q.width, mx1 = x + 10 + w / 2, my1 = y + h / 2; D2D1_MATRIX_3X2_F alt; rt_->GetTransform(&alt); rt_->SetTransform(D2D1::Matrix3x2F::Scale(g, g, { mx1, my1 }) * D2D1::Matrix3x2F::Rotation((1 - (float)t) * -28, { mx1, my1 }) * alt); rt_->DrawBitmap(k, D2D1::RectF(mx1 - w / 2, my1 - kh / 2, mx1 + w / 2, my1 + kh / 2), 1, D2D1_BITMAP_INTERPOLATION_MODE_LINEAR); rt_->SetTransform(alt); }
        const float tx = x + std::min(176.f, b * .5f) + 22, tb = x + b - 10 - tx; text(L"Karotte für die KI", { tx, y + 26, tb, 22 }, 14, F::text, L_, true); text(s.item, { tx, y + 48, tb, 18 }, 12, F::matt); text(karottenText(karotten.zahl()), { tx, y + 66, tb, 18 }, 12, F::matt); return y + h + 14;
    }
    void kiFalsch() { setze(Erg::Fund, L"", false); fokus = 1; }
    float karottenFrage(float x, float y, float b, const Suche& s) {
        const float w1 = breite(L"Stimmt", 14, true) + 26, w2 = breite(L"Falsch", 14, true) + 26, kb = breite(L"KI:", 14) + 6; text(L"KI:", { x, y, kb, 32 }, 14, F::matt); text(s.item, { x + kb, y, b - kb - w1 - w2 - 16, 32 }, 14, F::text, L_, true);
        taster({ x + b - w1 - w2 - 6, y, w1, 32 }, L"Stimmt", F::gelb, F::dunkel, [this, n = s.item] { setze(Erg::Fund, n, false); }); taster({ x + b - w2, y, w2, 32 }, L"Falsch", F::hoch, F::text, [this] { kiFalsch(); }); return y + 46;
    }
    // In der Liste: bunt = verdient, blass = du hast noch nicht gesagt, ob der Name stimmt.
    void karottenZeichen(const Suche& s, const R4& q) { const bool g = karotten.gut(s.id, s.item); if (!g && !karotten.offen(s.id, s.item)) return; if (auto* k = karBild(1)) { const auto m = k->GetSize(); const float w = q.h * m.width / m.height; rt_->DrawBitmap(k, D2D1::RectF(q.x + q.w - w, q.y, q.x + q.w, q.y + q.h), g ? 1.f : .42f, D2D1_BITMAP_INTERPOLATION_MODE_LINEAR); } }
