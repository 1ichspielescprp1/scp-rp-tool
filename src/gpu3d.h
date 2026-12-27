// Zeichnet das 3D-Modell mit der Grafikkarte in ein Bild. Laeuft mit niedriger Prioritaet, GMod hat Vorrang.
#pragma once
#include "modell.h"
#include "raum3d.h"
#include <d3d11.h>
#include <d3dcompiler.h>
#include <dxgi.h>

class Gpu3D {
    template <class T> using C = Microsoft::WRL::ComPtr<T>;
public:
    struct Wunsch { Kamera kam; bool flach = false; float fuss = 0, schnitt = 1e9f; float zonen = 0, hell = 1; uint32_t grund = 0; float glut = 0, glutX = 0, glutY = 0, glutWeit = 0; uint32_t glutFarbe = 0; float tuer = 0; float kiste = 0; float dunkel = 0; int gesehen = 0; bool operator==(const Wunsch&) const = default; };
    std::string fehler; int zuletztDinge = 0, zuletztRufe = 0; size_t zuletztDreiecke = 0; bool software = false;

    bool start() {
        D3D_FEATURE_LEVEL l[]{ D3D_FEATURE_LEVEL_11_0 };
        for (auto t : { D3D_DRIVER_TYPE_HARDWARE, D3D_DRIVER_TYPE_WARP }) if (SUCCEEDED(D3D11CreateDevice(nullptr, t, nullptr, D3D11_CREATE_DEVICE_BGRA_SUPPORT, l, 1, D3D11_SDK_VERSION, &g_, nullptr, &k_))) { software = t == D3D_DRIVER_TYPE_WARP; break; }
        if (!g_) { fehler = "keine Grafikkarte"; return false; }
        C<IDXGIDevice> dx; if (SUCCEEDED(g_.As(&dx))) dx->SetGPUThreadPriority(-4);
        auto baue = [&](const char* ein, const char* ziel) { C<ID3DBlob> b, f; if (FAILED(D3DCompile(quelle(), strlen(quelle()), nullptr, nullptr, nullptr, ein, ziel, D3DCOMPILE_OPTIMIZATION_LEVEL3, 0, &b, &f))) { fehler = f ? std::string((char*)f->GetBufferPointer(), f->GetBufferSize()) : "Shader"; b.Reset(); } return b; };
        auto a = baue("vsWelt", "vs_5_0"), b = baue("vsDing", "vs_5_0"), p = baue("ps", "ps_5_0"); if (!a || !b || !p) return false;
        g_->CreateVertexShader(a->GetBufferPointer(), a->GetBufferSize(), nullptr, &vsW_); g_->CreateVertexShader(b->GetBufferPointer(), b->GetBufferSize(), nullptr, &vsD_); g_->CreatePixelShader(p->GetBufferPointer(), p->GetBufferSize(), nullptr, &ps_);
        auto V = D3D11_INPUT_PER_VERTEX_DATA; auto I = D3D11_INPUT_PER_INSTANCE_DATA;
        D3D11_INPUT_ELEMENT_DESC w[]{ { "P", 0, DXGI_FORMAT_R32G32B32_FLOAT, 0, 0, V, 0 }, { "N", 0, DXGI_FORMAT_R8G8B8A8_SNORM, 0, 12, V, 0 }, { "U", 0, DXGI_FORMAT_R32G32_FLOAT, 0, 16, V, 0 }, { "L", 0, DXGI_FORMAT_R16G16_UNORM, 0, 24, V, 0 }, { "I", 0, DXGI_FORMAT_R32_UINT, 0, 28, V, 0 } };
        D3D11_INPUT_ELEMENT_DESC d[]{ { "P", 0, DXGI_FORMAT_R32G32B32_FLOAT, 0, 0, V, 0 }, { "N", 0, DXGI_FORMAT_R8G8B8A8_SNORM, 0, 12, V, 0 }, { "U", 0, DXGI_FORMAT_R16G16_FLOAT, 0, 16, V, 0 }, { "M", 0, DXGI_FORMAT_R32G32B32A32_FLOAT, 1, 0, I, 1 }, { "M", 1, DXGI_FORMAT_R32G32B32A32_FLOAT, 1, 16, I, 1 }, { "M", 2, DXGI_FORMAT_R32G32B32A32_FLOAT, 1, 32, I, 1 }, { "A", 0, DXGI_FORMAT_R8G8B8A8_UNORM, 1, 48, I, 1 }, { "I", 0, DXGI_FORMAT_R32_UINT, 1, 52, I, 1 }, { "I", 1, DXGI_FORMAT_R32_UINT, 1, 56, I, 1 } };
        g_->CreateInputLayout(w, 5, a->GetBufferPointer(), a->GetBufferSize(), &ilW_); g_->CreateInputLayout(d, 9, b->GetBufferPointer(), b->GetBufferSize(), &ilD_);
        cb_ = puffer(nullptr, sizeof(Fest), D3D11_BIND_CONSTANT_BUFFER); cs_ = puffer(nullptr, 32, D3D11_BIND_CONSTANT_BUFFER);
        D3D11_SAMPLER_DESC s{}; s.Filter = D3D11_FILTER_ANISOTROPIC; s.MaxAnisotropy = 8; s.AddressU = s.AddressV = s.AddressW = D3D11_TEXTURE_ADDRESS_WRAP; s.MaxLOD = 100; g_->CreateSamplerState(&s, &sm_); s.Filter = D3D11_FILTER_MIN_MAG_MIP_LINEAR; s.AddressU = s.AddressV = s.AddressW = D3D11_TEXTURE_ADDRESS_CLAMP; g_->CreateSamplerState(&s, &smL_);
        D3D11_RASTERIZER_DESC r{}; r.FillMode = D3D11_FILL_SOLID; r.CullMode = D3D11_CULL_NONE; r.DepthClipEnable = TRUE; r.MultisampleEnable = TRUE; g_->CreateRasterizerState(&r, &rs_);
        D3D11_DEPTH_STENCIL_DESC t{}; t.DepthEnable = TRUE; t.DepthFunc = D3D11_COMPARISON_GREATER_EQUAL; t.DepthWriteMask = D3D11_DEPTH_WRITE_MASK_ALL; g_->CreateDepthStencilState(&t, &dsA_); t.DepthWriteMask = D3D11_DEPTH_WRITE_MASK_ZERO; g_->CreateDepthStencilState(&t, &dsL_);
        D3D11_BLEND_DESC bl{}; auto& q = bl.RenderTarget[0]; q.BlendEnable = TRUE; q.SrcBlend = D3D11_BLEND_SRC_ALPHA; q.DestBlend = D3D11_BLEND_INV_SRC_ALPHA; q.BlendOp = q.BlendOpAlpha = D3D11_BLEND_OP_ADD; q.SrcBlendAlpha = D3D11_BLEND_ZERO; q.DestBlendAlpha = D3D11_BLEND_ONE; q.RenderTargetWriteMask = 15; g_->CreateBlendState(&bl, &blG_); q.DestBlend = D3D11_BLEND_ONE; g_->CreateBlendState(&bl, &blL_);
        return vsW_ && vsD_ && ps_ && ilW_ && ilD_ && cb_ && sm_ && rs_ && dsA_;
    }
    // Darf im Hintergrund laufen. Danach braucht es die grossen Listen nicht mehr.
    bool lade(Modell& m) {
        vbW_ = puffer(m.ecken.data(), m.ecken.size() * sizeof(m.ecken[0]), D3D11_BIND_VERTEX_BUFFER); ibW_ = puffer(m.folge.data(), m.folge.size() * 4, D3D11_BIND_INDEX_BUFFER);
        if (!m.eckenM.empty()) { vbD_ = puffer(m.eckenM.data(), m.eckenM.size() * sizeof(m.eckenM[0]), D3D11_BIND_VERTEX_BUFFER); ibD_ = puffer(m.folgeM.data(), m.folgeM.size() * 4, D3D11_BIND_INDEX_BUFFER); }
        auto bild = [&](int w, int h, int st, int form, const uint8_t* d) { C<ID3D11ShaderResourceView> r; D3D11_TEXTURE2D_DESC t{}; t.Width = w; t.Height = h; t.MipLevels = st; t.ArraySize = 1; t.Format = (DXGI_FORMAT)form; t.SampleDesc.Count = 1; t.Usage = D3D11_USAGE_IMMUTABLE; t.BindFlags = D3D11_BIND_SHADER_RESOURCE;
            std::vector<D3D11_SUBRESOURCE_DATA> s(st); int bl = form == 71 ? 8 : form == 28 ? 0 : 16; for (int i = 0; i < st; i++) { int x = std::max(1, w >> i), y = std::max(1, h >> i); s[i].pSysMem = d; s[i].SysMemPitch = bl ? (x + 3) / 4 * bl : x * 4; d += (size_t)s[i].SysMemPitch * (bl ? (y + 3) / 4 : y); }
            C<ID3D11Texture2D> x; if (SUCCEEDED(g_->CreateTexture2D(&t, s.data(), &x))) g_->CreateShaderResourceView(x.Get(), nullptr, &r); return r; };
        for (auto& b : m.bilder) bilder_.push_back(bild(b.w, b.h, b.stufen, b.form, &m.daten[b.start])); uint32_t w = 0xFFFFFFFF; weiss_ = bild(1, 1, 1, 28, (uint8_t*)&w); licht_ = bild(m.lichtW, m.lichtH, 1, 28, (uint8_t*)m.licht.data());
        feste_ = (uint32_t)m.info.size(); m.info.resize(m.info.size() + MEHR); behaelter = std::move(m.behaelter); eigene_ = m.plaetze.size(); plaetze_ = std::move(m.plaetze); dinge_ = std::move(m.dinge); teile_ = std::move(m.teileM); welt_ = std::move(m.welt); stoffe_ = std::move(m.stoffe); info = std::move(m.info); zMin_ = 1e9f; for (auto& e : m.ecken) zMin_ = std::min(zMin_, e.p[2]);
        rang(welt_); farben.assign(info.size(), 0xFF808080); farbenNeu = true; m = {}; return vbW_ && ibW_ && licht_;
    }
    // Durchsuchbare Sachen: ihre Plaetze kommen vom Mitlesen und koennen sich aendern.
    static constexpr uint32_t MEHR = 2048; std::vector<Modell::Behaelter> behaelter;
    struct Steht { int nr; float x, y, z, gier; uint32_t farbe; bool operator==(const Steht&) const = default; }; // z = Boden, farbe mit Bit 26
    void stelle(const std::vector<Steht>& v) {
        plaetze_.resize(eigene_); if (farben.size() < feste_ + MEHR) farben.resize(feste_ + MEHR);
        for (size_t i = 0; i < v.size() && i < MEHR; i++) { auto& s = v[i]; if (s.nr < 0 || s.nr >= (int)behaelter.size()) continue; auto& b = behaelter[s.nr]; Modell::Platz p{}; p.ding = b.ding; const float c = std::cos(s.gier), t = std::sin(s.gier), mx = (b.a[0] + b.b[0]) / 2, my = (b.a[1] + b.b[1]) / 2;
            const float q[12]{ c, -t, 0, s.x - c * mx + t * my, t, c, 0, s.y - t * mx - c * my, 0, 0, 1, s.z - b.a[2] }; memcpy(p.m, q, 48); p.zu = s.z; p.zo = s.z + b.b[2] - b.a[2]; p.licht = 0xFF909090; p.id = feste_ + (uint32_t)i; farben[p.id] = s.farbe; plaetze_.push_back(p); }
        farbenNeu = true;
    }
    uint32_t feste() const { return feste_; }
    // Weisse Flecken: ein grobes Raumbild, 0 = noch nie gesehen. Nach dem ersten Mal werden nur die geaenderten Zeilen geschickt.
    bool sicht(const uint8_t* d, int nx, int ny, int nz, const float (&o)[3], float g, float zh, int von, int bis) {
        if (nx < 1 || ny < 1 || nz < 1) return false; const float wo[8]{ o[0], o[1], o[2], g, zh, (float)nx, (float)ny, (float)nz };
        if (!sicht_ || memcmp(wo, sichtWo_, sizeof wo)) {
            sicht_.Reset(); sichtBild_.Reset(); memcpy(sichtWo_, wo, sizeof wo); D3D11_TEXTURE3D_DESC t{}; t.Width = nx; t.Height = ny; t.Depth = nz; t.MipLevels = 1; t.Format = DXGI_FORMAT_R8_UNORM; t.Usage = D3D11_USAGE_DEFAULT; t.BindFlags = D3D11_BIND_SHADER_RESOURCE; D3D11_SUBRESOURCE_DATA s{ d, (UINT)nx, (UINT)(nx * ny) };
            if (SUCCEEDED(g_->CreateTexture3D(&t, &s, &sichtBild_))) g_->CreateShaderResourceView(sichtBild_.Get(), nullptr, &sicht_);
        } else if (bis > von) { D3D11_BOX b{ 0, (UINT)von, 0, (UINT)nx, (UINT)bis, (UINT)nz }; k_->UpdateSubresource(sichtBild_.Get(), 0, &b, d + (size_t)von * nx, nx, nx * ny); }
        return sicht_ != nullptr;
    }
    std::vector<Modell::Info> info; std::vector<uint32_t> farben; bool farbenNeu = false; // je Flaeche: Zonenfarbe, Bit 24 = Raum leuchtet, Bit 25 = Tuer

    bool male(const Wunsch& q, int w, int h, std::vector<uint32_t>& aus) {
        if (!vbW_ || w < 8 || h < 8 || !ziel(w, h)) return false;
        if (farbenNeu || !fa_) { farbenNeu = false; D3D11_BUFFER_DESC d{}; d.ByteWidth = UINT(farben.size() * 4); d.BindFlags = D3D11_BIND_SHADER_RESOURCE; d.MiscFlags = D3D11_RESOURCE_MISC_BUFFER_STRUCTURED; d.StructureByteStride = 4; D3D11_SUBRESOURCE_DATA s{ farben.data() }; C<ID3D11Buffer> b; g_->CreateBuffer(&d, &s, &b); fa_.Reset(); if (b) g_->CreateShaderResourceView(b.Get(), nullptr, &fa_); }
        Render3D::Blick b(q.kam, w, h); Fest f{}; const float weitB = 2 * (float)b.brenn / w, hochB = 2 * (float)b.brenn / h; const float zs = 1 / std::max(1.f, q.schnitt - zMin_ + 200);
        // Naehe hat grosse Tiefenwerte. So bleibt auch weit weg alles sauber getrennt.
        for (int i = 0; i < 3; i++) if (q.flach) { f.vp[0][i] = i == 0 ? float(2 * q.kam.zoom / w) : 0; f.vp[1][i] = i == 1 ? float(2 * q.kam.zoom / h) : 0; f.vp[2][i] = i == 2 ? zs : 0; } else { f.vp[0][i] = float(b.r[i]) * weitB; f.vp[1][i] = float(b.u[i]) * hochB; f.vp[3][i] = float(b.f[i]); }
        const float nah = q.kam.frei ? 4.f : (float)std::clamp(b.weit * .02, 4., 60.);
        if (q.flach) { f.vp[0][3] = float(-q.kam.x * 2 * q.kam.zoom / w); f.vp[1][3] = float(-q.kam.y * 2 * q.kam.zoom / h); f.vp[2][3] = -(zMin_ - 100) * zs; f.vp[3][3] = 1; }
        else { for (int i = 0; i < 3; i++) { f.vp[0][3] -= float(b.r[i] * b.c[i]) * weitB; f.vp[1][3] -= float(b.u[i] * b.c[i]) * hochB; f.vp[3][3] -= float(b.f[i] * b.c[i]); } f.vp[2][3] = nah; }
        for (int i = 0; i < 3; i++) f.auge[i] = q.flach ? (i == 0 ? (float)q.kam.x : i == 1 ? (float)q.kam.y : 1e6f) : (float)b.c[i]; f.schnitt = q.schnitt; f.fuss = q.fuss; f.glut = q.glut; f.zonen = q.zonen; f.kiste = q.kiste; f.hell = q.hell; f.glutX = q.glutX; f.glutY = q.glutY; f.weit = q.glutWeit; f.tuer = q.tuer; if (sicht_) { for (int i = 0; i < 3; i++) { f.nebel[i] = sichtWo_[i]; f.nebelG[i] = 1 / (sichtWo_[5 + i] * (i < 2 ? sichtWo_[3] : sichtWo_[4])); } f.nebel[3] = q.dunkel; } f.flach = q.flach ? 1.f : 0.f;
        auto lin = [](uint32_t c, float* o) { for (int i = 0; i < 3; i++) o[i] = std::pow(((c >> (16 - i * 8)) & 255) / 255.f, 2.2f); }; lin(q.glutFarbe, f.glutF);
        k_->UpdateSubresource(cb_.Get(), 0, nullptr, &f, 0, 0);

        // Welche Gegenstaende sind zu sehen, und wie genau muessen sie sein?
        for (auto& l : dran_) l.clear(); dran_.resize(dinge_.size() * 4); const bool auf = q.schnitt < 1e8f; const float rx = std::hypot(1.f, .5f * w / (float)b.brenn), ry = std::hypot(1.f, .5f * h / (float)b.brenn);
        for (uint32_t i = 0; i < plaetze_.size(); i++) {
            auto& p = plaetze_[i]; if (p.zu > q.schnitt || (auf && p.zo < q.fuss - 1100)) continue; auto& d = dinge_[p.ding]; float o[3], mi[3]; for (int c = 0; c < 3; c++) mi[c] = p.m[c * 4] * d.mitte[0] + p.m[c * 4 + 1] * d.mitte[1] + p.m[c * 4 + 2] * d.mitte[2] + p.m[c * 4 + 3]; float r = (p.zo - p.zu) / 2, px;
            if (q.flach) { px = r * (float)q.kam.zoom; if (std::abs(mi[0] - q.kam.x) * q.kam.zoom > w / 2. + px || std::abs(mi[1] - q.kam.y) * q.kam.zoom > h / 2. + px) continue; }
            else { b.lokal(mi, o); if (o[2] < -r || std::abs(o[0]) > o[2] * .5f * w / b.brenn + r * rx || std::abs(o[1]) > o[2] * .5f * h / b.brenn + r * ry) continue; px = r * (float)b.brenn / std::max(o[2], nah); }
            if (px < 1.f) continue; int s = std::min(d.stufen - 1, px > 110 ? 0 : px > 45 ? 1 : px > 18 ? 2 : 3); dran_[(size_t)p.ding * 4 + s].push_back(i);
        }
        std::vector<Inst> in; std::vector<Ruf> rufe; for (size_t x = 0; x < dran_.size(); x++) if (auto& l = dran_[x]; !l.empty()) { uint32_t a = (uint32_t)in.size(); for (uint32_t i : l) { auto& p = plaetze_[i]; Inst n; memcpy(n.m, p.m, 48); n.licht = p.licht; n.id = p.id; n.offen = auf && p.zo > q.schnitt; in.push_back(n); } auto& s = dinge_[x / 4].st[x % 4]; for (uint32_t t = 0; t < s.teile; t++) rufe.push_back({ teile_[s.teil0 + t], a, (uint32_t)l.size() }); }
        zuletztDinge = (int)in.size(); zuletztRufe = 0; zuletztDreiecke = 0; std::sort(rufe.begin(), rufe.end(), [&](const Ruf& x, const Ruf& y) { return x.t.stoff < y.t.stoff; });
        if (in.size() > platzI_) { platzI_ = in.size() * 3 / 2 + 64; D3D11_BUFFER_DESC d{ UINT(platzI_ * sizeof(Inst)), D3D11_USAGE_DYNAMIC, D3D11_BIND_VERTEX_BUFFER, D3D11_CPU_ACCESS_WRITE }; vbI_.Reset(); g_->CreateBuffer(&d, nullptr, &vbI_); }
        if (!in.empty() && vbI_) { D3D11_MAPPED_SUBRESOURCE s; if (SUCCEEDED(k_->Map(vbI_.Get(), 0, D3D11_MAP_WRITE_DISCARD, 0, &s))) { memcpy(s.pData, in.data(), in.size() * sizeof(Inst)); k_->Unmap(vbI_.Get(), 0); } }

        float g[4]{ ((q.grund >> 16) & 255) / 255.f, ((q.grund >> 8) & 255) / 255.f, (q.grund & 255) / 255.f, 1 }; k_->ClearRenderTargetView(rtv_.Get(), g); k_->ClearDepthStencilView(dsv_.Get(), D3D11_CLEAR_DEPTH, 0, 0);
        D3D11_VIEWPORT vp{ 0, 0, (float)w, (float)h, 0, 1 }; k_->RSSetViewports(1, &vp); k_->RSSetState(rs_.Get()); k_->OMSetRenderTargets(1, rtv_.GetAddressOf(), dsv_.Get()); k_->IASetPrimitiveTopology(D3D11_PRIMITIVE_TOPOLOGY_TRIANGLELIST);
        ID3D11Buffer* c[]{ cb_.Get(), cs_.Get() }; k_->VSSetConstantBuffers(0, 2, c); k_->PSSetConstantBuffers(0, 2, c); ID3D11SamplerState* sm[]{ sm_.Get(), smL_.Get() }; k_->PSSetSamplers(0, 2, sm); k_->PSSetShader(ps_.Get(), nullptr, 0); ID3D11ShaderResourceView* sr[]{ licht_.Get(), fa_.Get(), sicht_.Get() }; k_->PSSetShaderResources(1, 3, sr);
        for (int runde = 0; runde < 2; runde++) { // erst alles Dichte, dann Glas und Leuchtendes
            k_->OMSetDepthStencilState(runde ? dsL_.Get() : dsA_.Get(), 0);
            for (int was = 0; was < 2; was++) { if (was && (!vbD_ || !vbI_ || in.empty())) continue; stoffAn_ = -1; ID3D11Buffer* v[]{ was ? vbD_.Get() : vbW_.Get(), vbI_.Get() }; UINT sd[]{ was ? (UINT)sizeof(Modell::EckeM) : (UINT)sizeof(Modell::Ecke), sizeof(Inst) }, of[]{ 0, 0 }; k_->IASetVertexBuffers(0, was ? 2 : 1, v, sd, of); k_->IASetIndexBuffer(was ? ibD_.Get() : ibW_.Get(), DXGI_FORMAT_R32_UINT, 0); k_->IASetInputLayout(was ? ilD_.Get() : ilW_.Get()); k_->VSSetShader(was ? vsD_.Get() : vsW_.Get(), nullptr, 0);
                if (!was) { for (auto& t : welt_) if ((stoffe_[t.stoff].art >= 2) == (runde == 1)) { setze(t.stoff, false); k_->DrawIndexed(t.zahl, t.start, 0); zuletztRufe++; zuletztDreiecke += t.zahl / 3; } }
                else for (auto& r : rufe) if ((stoffe_[r.t.stoff].art >= 2) == (runde == 1)) { setze(r.t.stoff, true); k_->DrawIndexedInstanced(r.t.zahl, r.n, r.t.start, 0, r.a); zuletztRufe++; zuletztDreiecke += (size_t)r.t.zahl / 3 * r.n; } }
        }
        k_->ResolveSubresource(glatt_.Get(), 0, farbe_.Get(), 0, DXGI_FORMAT_B8G8R8A8_UNORM); k_->CopyResource(hol_.Get(), glatt_.Get());
        D3D11_MAPPED_SUBRESOURCE s; if (FAILED(k_->Map(hol_.Get(), 0, D3D11_MAP_READ, 0, &s))) return false; aus.resize((size_t)w * h); for (int y = 0; y < h; y++) memcpy(&aus[(size_t)y * w], (uint8_t*)s.pData + (size_t)y * s.RowPitch, (size_t)w * 4); k_->Unmap(hol_.Get(), 0); return true;
    }
private:
    struct Fest { float vp[4][4]; float auge[3], schnitt; float fuss, glut, zonen, hell; float glutX, glutY, weit, tuer; float glutF[3], flach; float kiste, frei[3]; float nebel[4], nebelG[4]; };
    struct Inst { float m[12]; uint32_t licht, id, offen, leer = 0; }; struct Ruf { Modell::Teil t; uint32_t a, n; };
    C<ID3D11Device> g_; C<ID3D11DeviceContext> k_; C<ID3D11VertexShader> vsW_, vsD_; C<ID3D11PixelShader> ps_; C<ID3D11InputLayout> ilW_, ilD_; C<ID3D11Buffer> cb_, cs_, vbW_, ibW_, vbD_, ibD_, vbI_; size_t platzI_ = 0;
    C<ID3D11SamplerState> sm_, smL_; C<ID3D11RasterizerState> rs_; C<ID3D11DepthStencilState> dsA_, dsL_; C<ID3D11BlendState> blG_, blL_; C<ID3D11ShaderResourceView> weiss_, licht_, fa_, sicht_; C<ID3D11Texture3D> sichtBild_; float sichtWo_[8]{}; std::vector<C<ID3D11ShaderResourceView>> bilder_;
    C<ID3D11Texture2D> farbe_, tiefe_, glatt_, hol_; C<ID3D11RenderTargetView> rtv_; C<ID3D11DepthStencilView> dsv_; int w_ = 0, h_ = 0, stoffAn_ = -1; float zMin_ = 0;
    uint32_t feste_ = 0; size_t eigene_ = 0; std::vector<Modell::Platz> plaetze_; std::vector<Modell::Ding> dinge_; std::vector<Modell::Teil> teile_, welt_; std::vector<Modell::Stoff> stoffe_; std::vector<std::vector<uint32_t>> dran_;

    void rang(std::vector<Modell::Teil>& v) { std::stable_sort(v.begin(), v.end(), [&](auto& a, auto& b) { return stoffe_[a.stoff].art < stoffe_[b.stoff].art; }); }
    C<ID3D11Buffer> puffer(const void* d, size_t n, UINT art) { C<ID3D11Buffer> b; D3D11_BUFFER_DESC q{}; q.ByteWidth = (UINT)((n + 15) / 16 * 16); q.BindFlags = art; q.Usage = D3D11_USAGE_DEFAULT; std::vector<uint8_t> t; D3D11_SUBRESOURCE_DATA s{ d }; if (d && n % 16) { t.assign((const uint8_t*)d, (const uint8_t*)d + n); t.resize(q.ByteWidth); s.pSysMem = t.data(); } g_->CreateBuffer(&q, d ? &s : nullptr, &b); return b; }
    void setze(int nr, bool ding) {
        if (nr == stoffAn_) return; stoffAn_ = nr; auto& s = stoffe_[nr]; struct { float f[4]; int art, beid, ding, x; } c{ { s.farbe[0], s.farbe[1], s.farbe[2], s.farbe[3] }, s.art, s.beidseitig, ding, 0 }; k_->UpdateSubresource(cs_.Get(), 0, nullptr, &c, 0, 0);
        ID3D11ShaderResourceView* v = s.bild >= 0 && s.bild < (int)bilder_.size() && bilder_[s.bild] ? bilder_[s.bild].Get() : weiss_.Get(); k_->PSSetShaderResources(0, 1, &v); k_->OMSetBlendState(s.art == Modell::Glas ? blG_.Get() : s.art == Modell::Leucht ? blL_.Get() : nullptr, nullptr, ~0u);
    }
    bool ziel(int w, int h) {
        if (w == w_ && h == h_ && rtv_) return true; w_ = w; h_ = h; rtv_.Reset(); dsv_.Reset(); farbe_.Reset(); tiefe_.Reset(); glatt_.Reset(); hol_.Reset();
        D3D11_TEXTURE2D_DESC d{}; d.Width = w; d.Height = h; d.MipLevels = d.ArraySize = 1; d.Format = DXGI_FORMAT_B8G8R8A8_UNORM; d.SampleDesc.Count = 4; d.BindFlags = D3D11_BIND_RENDER_TARGET; g_->CreateTexture2D(&d, nullptr, &farbe_); auto t = d; t.Format = DXGI_FORMAT_D32_FLOAT; t.BindFlags = D3D11_BIND_DEPTH_STENCIL; g_->CreateTexture2D(&t, nullptr, &tiefe_);
        d.SampleDesc.Count = 1; g_->CreateTexture2D(&d, nullptr, &glatt_); d.BindFlags = 0; d.Usage = D3D11_USAGE_STAGING; d.CPUAccessFlags = D3D11_CPU_ACCESS_READ; g_->CreateTexture2D(&d, nullptr, &hol_); if (!farbe_ || !tiefe_ || !glatt_ || !hol_) return false;
        g_->CreateRenderTargetView(farbe_.Get(), nullptr, &rtv_); g_->CreateDepthStencilView(tiefe_.Get(), nullptr, &dsv_); return rtv_ && dsv_;
    }
    static const char* quelle() { return R"(
cbuffer A : register(b0) { row_major float4x4 vp; float3 auge; float schnitt; float fuss, glut, zonen, hell; float2 glutP; float weit, tuer; float3 glutF; float flach; float kiste; float3 frei; float4 nebel; float4 nebelG; };
cbuffer S : register(b1) { float4 farbe; int art, beid, ding, x; };
Texture2D bild : register(t0); Texture2D licht : register(t1); StructuredBuffer<uint> info : register(t2); Texture3D<float> gesehen : register(t3); SamplerState sm : register(s0); SamplerState smL : register(s1);
struct Aus { float4 p : SV_Position; float3 w : W; float3 n : N; float2 u : U; float2 l : L; float3 a : A; nointerpolation uint id : I; nointerpolation uint offen : O; };
Aus vsWelt(float3 p : P, float4 n : N, float2 u : U, float2 l : L, uint id : I) { Aus o; o.p = mul(vp, float4(p, 1)); o.w = p; o.n = n.xyz; o.u = u; o.l = l; o.a = 0; o.id = id; o.offen = 0; return o; }
Aus vsDing(float3 p : P, float4 n : N, float2 u : U, float4 a : M0, float4 b : M1, float4 c : M2, float4 li : A, uint id : I0, uint offen : I1) {
  Aus o; float4 q = float4(p, 1); o.w = float3(dot(a, q), dot(b, q), dot(c, q)); o.p = mul(vp, float4(o.w, 1)); o.n = float3(dot(a.xyz, n.xyz), dot(b.xyz, n.xyz), dot(c.xyz, n.xyz)); o.u = u; o.l = 0; o.a = li.rgb; o.id = id; o.offen = offen; return o; }
float4 ps(Aus e, bool vorn : SV_IsFrontFace) : SV_Target {
  clip(schnitt - e.w.z);
  float3 n = normalize(e.n), g = cross(ddx(e.w), ddy(e.w)); float3 zu = flach > .5 ? float3(0, 0, 1) : auge - e.w; float d = dot(n, zu); bool hinten;
  if (ding) { g *= sign(dot(g, zu) + 1e-12); hinten = dot(g, n) < 0; } else hinten = d <= 0;
  uint f = info[e.id]; bool istTuer = (f >> 25) & 1; float3 zf = pow(float3((f >> 16) & 255, (f >> 8) & 255, f & 255) / 255., 2.2);
  bool kappe = false; if (hinten && !beid) { if ((ding && e.offen) || (!ding && istTuer && 0)) kappe = true; else discard; }
  float4 t = bild.Sample(sm, e.u); if (art == 1) { clip(t.a - .45); }
  float3 al = pow(max(t.rgb * farbe.rgb, 0), 2.2); float a = art >= 2 ? t.a * farbe.a : 1;
  float3 L = ding ? e.a : licht.Sample(smL, e.l).rgb; L = L * L * 4;
  float3 nn = hinten ? -n : n; float form = .80 + .20 * nn.z + .09 * nn.x - .07 * nn.y;
  float lu = dot(L, float3(.3, .6, .1)); L = lerp(L, lu.xxx, .25); L = L * 1.5 / (1 + .55 * lu);
  float3 c = al * (.42 + L) * form * hell;
  if (kappe) c = float3(.012, .012, .011);
  float gr = dot(c, float3(.3, .6, .1));
  c = lerp(c, zf * (.12 + 1.5 * sqrt(max(gr, 0))), zonen);
  if (istTuer && tuer > 0 && !kappe) c = lerp(c, float3(.10, .52, .62) * (.45 + 1.1 * sqrt(max(gr, 0))), tuer);
  if (((f >> 26) & 1) && kiste > 0 && !kappe) c = lerp(c, zf * (.1 + .8 * sqrt(saturate(gr))), kiste);
  if (schnitt < 1e8 && !flach && abs(n.z) < .3 && !ding) c += float3(.30, .29, .26) * saturate((e.w.z - schnitt + 7) / 3); // heller Rand oben an den Waenden
  if (schnitt < 1e8) { float tief = saturate((fuss - 60 - e.w.z) / 420); c *= lerp(1, .30, tief); }
  if (nebel.w > 0) { // noch nie gesehen: nur ein grauer Umriss
    float s = smoothstep(.12, .8, gesehen.SampleLevel(smL, (e.w + nn * 28 - nebel.xyz) * nebelG.xyz, 0)); float g2 = dot(c, float3(.3, .6, .1));
    c = lerp(lerp(min(c, .5), min(g2, .6) * float3(.055, .058, .062) + .0035, nebel.w), c, s); }
  if (glut > 0 && ((f >> 24) & 1) && n.z > .7) { float k = weit > 0 ? saturate((weit - distance(e.w.xy, glutP)) / (weit * .4)) : 1; c = lerp(c, glutF * (.45 + 1.2 * sqrt(max(gr, 0))), glut * k); }
  if (art == 3) return float4(c * 1.5, saturate(max(t.r, max(t.g, t.b))) * farbe.a);
  return float4(pow(saturate(c), 1 / 2.2), a);
})"; }
};
