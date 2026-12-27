// Das Menue im Spiel (ImGui): ein eigenes, durchsichtiges Fenster ueber GMod mit eigener Maus. Es haengt sich nirgends ein und schickt nichts ans Spiel.
#pragma once
#include "imgui/imgui.h"
#include "imgui/imgui_internal.h"
#include "imgui/imgui_impl_win32.h"
#include "imgui/imgui_impl_dx11.h"
#include "lesen.h"
#include <d3d11.h>
#include <dcomp.h>
#include <dxgi1_3.h>
#include <shellapi.h>
#include <functional>
#pragma comment(lib, "dcomp.lib")
extern IMGUI_IMPL_API LRESULT ImGui_ImplWin32_WndProcHandler(HWND, UINT, WPARAM, LPARAM);

namespace IG = ImGui;

class MenueFenster {
    template <class T> using P = Microsoft::WRL::ComPtr<T>;
public:
    std::function<void()> inhalt;       // baut ein Bild mit ImGui auf
    std::function<void()> gebaut;       // danach, ohne Sperre
    std::function<void(bool)> gewechselt; // auf oder zu
    bool probe = false; float schrift = 1, msMitte = 0;
    HWND h = nullptr;
    bool offen() const { return offen_; }
    bool fest() const { return offen_ && fest_; }
    bool vorne() const { return offen_ && !fest_ && (probe || GetForegroundWindow() == h); }
    // Fest = das Menue bleibt stehen, Maus und Tasten gehen durch es hindurch ans Spiel.
    void festMachen(bool an) {
        if (!offen_ || an == fest_) return; fest_ = an; const LONG_PTR s = GetWindowLongPtrW(h, GWL_EXSTYLE), d = WS_EX_LAYERED | WS_EX_TRANSPARENT; if (GetCapture() == h) ReleaseCapture();
        SetWindowLongPtrW(h, GWL_EXSTYLE, an ? s | d : s & ~d); if (an) SetLayeredWindowAttributes(h, 0, 255, LWA_ALPHA); auto& io = ImGui::GetIO(); io.ClearInputKeys(); io.ClearInputMouse(); if (an) io.AddMousePosEvent(-FLT_MAX, -FLT_MAX);
        if (!probe) SetForegroundWindow(an && IsWindow(spiel_) ? spiel_ : h);
    }
    void festPruefen(HWND spiel) { if (!fest() || probe) return; const HWND v = GetForegroundWindow(); if (!spiel || (v && v != spiel && v != h)) PostMessageW(h, WM_APP + 2, 0, 0); } // nicht ueber anderen Programmen stehen bleiben

    // Laeuft das Spiel im echten Vollbild, wuerde es sich beim Oeffnen wegklappen.
    static bool vollbild() { QUERY_USER_NOTIFICATION_STATE s; return SUCCEEDED(SHQueryUserNotificationState(&s)) && s == QUNS_RUNNING_D3D_FULL_SCREEN; }

    bool auf(HWND spiel) {
        if (offen_) return true; spiel_ = spiel; RECT r{ 0, 0, 1360, 850 };
        if (!probe) { MONITORINFO m{ sizeof m }; GetMonitorInfoW(MonitorFromWindow(spiel, MONITOR_DEFAULTTOPRIMARY), &m); r = m.rcMonitor; }
        const int b = r.right - r.left, ho = r.bottom - r.top;
        if (!h) {
            WNDCLASSW wc{}; wc.lpfnWndProc = proc; wc.hInstance = GetModuleHandleW(nullptr); wc.lpszClassName = probe ? L"FundbuchMenueProbe" : L"FundbuchMenue"; RegisterClassW(&wc);
            h = CreateWindowExW(WS_EX_TOPMOST | WS_EX_TOOLWINDOW | WS_EX_NOREDIRECTIONBITMAP | (probe ? WS_EX_NOACTIVATE : 0), wc.lpszClassName, L"SCP-RP-Tool Menü", WS_POPUP, probe ? -30000 : r.left, r.top, b, ho, nullptr, nullptr, wc.hInstance, this); if (!h) return false;
            menueFenster = h; eigeneFenster[7] = h;
        } else SetWindowPos(h, HWND_TOPMOST, probe ? -30000 : r.left, r.top, b, ho, SWP_NOACTIVATE);
        if (!start(b, ho)) { freigeben(); return false; }
        if (const DWORD s = schutz(); s != schutz_) { SetWindowDisplayAffinity(h, s); schutz_ = s; }
        offen_ = true; erstes_ = true; ImGui::GetIO().ClearInputKeys(); ImGui::GetIO().ClearInputMouse(); bild(); // erst malen, dann zeigen
        ShowWindow(h, probe ? SW_SHOWNOACTIVATE : SW_SHOW); if (!probe) SetForegroundWindow(h); if (gewechselt) gewechselt(true); return true;
    }
    void zu(bool zurueck = true) { // zurueck = GMod bekommt Maus und Tasten wieder
        if (!offen_) return; festWeg(); offen_ = false; if (GetCapture() == h) ReleaseCapture(); const bool war = GetForegroundWindow() == h; if (!probe && zurueck && war && IsWindow(spiel_) && !IsHungAppWindow(spiel_)) SetForegroundWindow(spiel_); ShowWindow(h, SW_HIDE); if (gewechselt) gewechselt(false);
    }
    void bild() {
        if (!offen_ || !kette_) return; const ULONGLONG t0 = GetTickCount64(); LARGE_INTEGER q0, q1, fr; QueryPerformanceCounter(&q0); if (const DWORD s = schutz(); s != schutz_) { SetWindowDisplayAffinity(h, s); schutz_ = s; }
        male(sicht_.Get()); QueryPerformanceCounter(&q1); QueryPerformanceFrequency(&fr); const float ms = (q1.QuadPart - q0.QuadPart) * 1000.f / fr.QuadPart; msMitte = msMitte * .95f + ms * .05f; const HRESULT hr = kette_->Present(1, 0);
        if (hr == DXGI_ERROR_DEVICE_REMOVED || hr == DXGI_ERROR_DEVICE_RESET) { RECT r; GetClientRect(h, &r); freigeben(); if (!start(r.right, r.bottom)) { zu(); return; } }
        if (hr != S_OK || GetTickCount64() - t0 < 4) Sleep(10); // verdeckt wartet Present nicht
        if (fest_) Sleep(20); // das Spiel geht vor
        if (schliessen_) { schliessen_ = false; zu(); }
    }
    void schliesse() { schliessen_ = true; } // aus dem Bild heraus
    void ende() { offen_ = false; freigeben(); menueFenster = nullptr; eigeneFenster[7] = nullptr; if (h) DestroyWindow(h); h = nullptr; }

    // Ein Bild ohne Fenster: fuer die Vorschau und den Test.
    std::optional<Bild> foto(int b, int ho, const Bild* grund = nullptr, int runden = 3) {
        if (!geraet(true) || !kontext(nullptr)) return {}; D3D11_TEXTURE2D_DESC d{ (UINT)b, (UINT)ho, 1, 1, DXGI_FORMAT_B8G8R8A8_UNORM, { 1, 0 }, D3D11_USAGE_DEFAULT, D3D11_BIND_RENDER_TARGET }; P<ID3D11Texture2D> t, l; P<ID3D11RenderTargetView> v;
        if (FAILED(d3_->CreateTexture2D(&d, nullptr, &t)) || FAILED(d3_->CreateRenderTargetView(t.Get(), nullptr, &v))) return {}; fotoB_ = b; fotoH_ = ho; for (int i = 0; i < runden; i++) male(v.Get());
        d.Usage = D3D11_USAGE_STAGING; d.BindFlags = 0; d.CPUAccessFlags = D3D11_CPU_ACCESS_READ; if (FAILED(d3_->CreateTexture2D(&d, nullptr, &l))) return {}; ctx_->CopyResource(l.Get(), t.Get()); D3D11_MAPPED_SUBRESOURCE m; if (FAILED(ctx_->Map(l.Get(), 0, D3D11_MAP_READ, 0, &m))) return {};
        Bild r; r.w = b; r.h = ho; r.px.resize((size_t)b * ho * 4); for (int y = 0; y < ho; y++) memcpy(&r.px[(size_t)y * b * 4], (char*)m.pData + (size_t)y * m.RowPitch, (size_t)b * 4); ctx_->Unmap(l.Get(), 0);
        for (int y = 0; y < ho; y++) for (int x = 0; x < b; x++) { auto* q = (unsigned char*)&r.px[((size_t)y * b + x) * 4]; const int a = q[3]; for (int c = 0; c < 3; c++) { int g = 90; if (grund && grund->w && grund->h) g = (unsigned char)grund->px[((size_t)(y * grund->h / ho) * grund->w + x * grund->w / b) * 4 + c]; q[c] = (unsigned char)std::min(255, q[c] + g * (255 - a) / 255); } q[3] = 255; }
        return r;
    }
    // Ein Foto als Textur. Es liegt immer nur eins im Speicher.
    ImTextureID textur(long long nr, const std::function<std::optional<Bild>()>& hole, float& b, float& ho) {
        if (nr != texNr_) { texNr_ = nr; tex_.Reset(); texB_ = texH_ = 0; if (auto q = nr ? hole() : std::nullopt; q && q->w && q->h) { D3D11_TEXTURE2D_DESC d{ (UINT)q->w, (UINT)q->h, 1, 1, DXGI_FORMAT_B8G8R8X8_UNORM, { 1, 0 }, D3D11_USAGE_IMMUTABLE, D3D11_BIND_SHADER_RESOURCE }; D3D11_SUBRESOURCE_DATA s{ q->px.data(), (UINT)q->w * 4 }; P<ID3D11Texture2D> t; if (SUCCEEDED(d3_->CreateTexture2D(&d, &s, &t)) && SUCCEEDED(d3_->CreateShaderResourceView(t.Get(), nullptr, &tex_))) { texB_ = (float)q->w; texH_ = (float)q->h; } } }
        b = texB_; ho = texH_; return (ImTextureID)tex_.Get();
    }
    // Die Karotte bleibt liegen, sie hat Durchsichtiges.
    ImTextureID karotte(const std::function<std::optional<Bild>()>& hole, float& b, float& ho) {
        if (!kar_) if (auto q = hole(); q && q->w && q->h) { D3D11_TEXTURE2D_DESC d{ (UINT)q->w, (UINT)q->h, 1, 1, DXGI_FORMAT_B8G8R8A8_UNORM, { 1, 0 }, D3D11_USAGE_IMMUTABLE, D3D11_BIND_SHADER_RESOURCE }; D3D11_SUBRESOURCE_DATA s{ q->px.data(), (UINT)q->w * 4 }; P<ID3D11Texture2D> t; if (SUCCEEDED(d3_->CreateTexture2D(&d, &s, &t)) && SUCCEEDED(d3_->CreateShaderResourceView(t.Get(), nullptr, &kar_))) { karB_ = (float)q->w; karH_ = (float)q->h; } }
        b = karB_; ho = karH_; return (ImTextureID)kar_.Get();
    }
private:
    P<ID3D11ShaderResourceView> kar_; float karB_ = 0, karH_ = 0;
    P<ID3D11Device> d3_; P<ID3D11DeviceContext> ctx_; P<IDXGISwapChain1> kette_; P<ID3D11RenderTargetView> sicht_; P<IDCompositionDevice> comp_; P<IDCompositionTarget> ziel_; P<IDCompositionVisual> bild_; P<ID3D11ShaderResourceView> tex_;
    long long texNr_ = 0; float texB_ = 0, texH_ = 0; int b_ = 0, ho_ = 0, fotoB_ = 0, fotoH_ = 0; bool offen_ = false, schliessen_ = false, erstes_ = false, im_ = false, fest_ = false; DWORD schutz_ = 1; HWND spiel_ = nullptr; float skala_ = 0;

    void festWeg() { if (!fest_) return; fest_ = false; SetWindowLongPtrW(h, GWL_EXSTYLE, GetWindowLongPtrW(h, GWL_EXSTYLE) & ~(LONG_PTR)(WS_EX_LAYERED | WS_EX_TRANSPARENT)); }
    bool geraet(bool auchWarp) {
        if (d3_) return true; const D3D_FEATURE_LEVEL f[] = { D3D_FEATURE_LEVEL_11_0, D3D_FEATURE_LEVEL_10_0 };
        for (auto a : { D3D_DRIVER_TYPE_HARDWARE, D3D_DRIVER_TYPE_WARP }) if (SUCCEEDED(D3D11CreateDevice(nullptr, a, nullptr, D3D11_CREATE_DEVICE_BGRA_SUPPORT, f, 2, D3D11_SDK_VERSION, &d3_, nullptr, &ctx_))) return true;
        return auchWarp && d3_;
    }
    bool kontext(HWND f) {
        if (im_) return true; IMGUI_CHECKVERSION(); ImGui::CreateContext(); auto& io = ImGui::GetIO(); io.IniFilename = nullptr; io.ConfigFlags |= ImGuiConfigFlags_NavEnableKeyboard; io.ConfigWindowsMoveFromTitleBarOnly = true;
        wchar_t w[MAX_PATH]{}; GetWindowsDirectoryW(w, MAX_PATH); const auto s = std::filesystem::path(w) / L"Fonts" / L"consola.ttf"; std::error_code e; if (!std::filesystem::exists(s, e) || !io.Fonts->AddFontFromFileTTF(utf8(s.wstring()).c_str(), 15)) io.Fonts->AddFontDefault();
        if (f) ImGui_ImplWin32_Init(f); if (!ImGui_ImplDX11_Init(d3_.Get(), ctx_.Get())) return false; im_ = true; mitFenster_ = f != nullptr; return true;
    }
    bool mitFenster_ = false;
    bool start(int b, int ho) {
        if (!geraet(true) || !kontext(h)) return false; if (kette_ && b == b_ && ho == ho_) return true;
        if (kette_) { sicht_.Reset(); ctx_->ClearState(); if (FAILED(kette_->ResizeBuffers(0, b, ho, DXGI_FORMAT_UNKNOWN, 0))) return false; }
        else {
            P<IDXGIDevice> gd; P<IDXGIAdapter> ga; P<IDXGIFactory2> gf; if (FAILED(d3_.As(&gd)) || FAILED(gd->GetAdapter(&ga)) || FAILED(ga->GetParent(IID_PPV_ARGS(&gf)))) return false;
            DXGI_SWAP_CHAIN_DESC1 d{}; d.Width = b; d.Height = ho; d.Format = DXGI_FORMAT_B8G8R8A8_UNORM; d.SampleDesc.Count = 1; d.BufferUsage = DXGI_USAGE_RENDER_TARGET_OUTPUT; d.BufferCount = 2; d.SwapEffect = DXGI_SWAP_EFFECT_FLIP_SEQUENTIAL; d.AlphaMode = DXGI_ALPHA_MODE_PREMULTIPLIED;
            if (FAILED(gf->CreateSwapChainForComposition(d3_.Get(), &d, nullptr, &kette_)) || FAILED(DCompositionCreateDevice(gd.Get(), IID_PPV_ARGS(&comp_))) || FAILED(comp_->CreateTargetForHwnd(h, TRUE, &ziel_)) || FAILED(comp_->CreateVisual(&bild_)) || FAILED(bild_->SetContent(kette_.Get())) || FAILED(ziel_->SetRoot(bild_.Get())) || FAILED(comp_->Commit())) return false;
        }
        b_ = b; ho_ = ho; P<ID3D11Texture2D> t; return SUCCEEDED(kette_->GetBuffer(0, IID_PPV_ARGS(&t))) && SUCCEEDED(d3_->CreateRenderTargetView(t.Get(), nullptr, &sicht_));
    }
    void freigeben() {
        if (im_) { ImGui_ImplDX11_Shutdown(); if (mitFenster_) ImGui_ImplWin32_Shutdown(); ImGui::DestroyContext(); im_ = false; skala_ = 0; } kar_.Reset(); tex_.Reset(); texNr_ = 0; sicht_.Reset(); bild_.Reset(); ziel_.Reset(); comp_.Reset(); kette_.Reset(); ctx_.Reset(); d3_.Reset(); b_ = ho_ = 0;
    }
    // Das Aussehen von Dear ImGui, Balken in Gelb wie die Funde.
    void stil(float k) {
        if (k == skala_) return; skala_ = k; ImGuiStyle s; ImGui::StyleColorsDark(&s); s.WindowPadding = { 8, 8 }; s.FramePadding = { 7, 4 }; s.ItemSpacing = { 8, 5 }; s.TabRounding = 4; s.WindowBorderSize = 1; s.CellPadding = { 6, 3 }; s.Colors[ImGuiCol_PlotHistogram] = ImVec4(.90f, .70f, .20f, 1); s.ScaleAllSizes(k); s.FontScaleDpi = k; ImGui::GetStyle() = s;
    }
    void male(ID3D11RenderTargetView* v) {
        float dp = 1; if (h && !probe) dp = GetDpiForWindow(h) / 96.f; stil(dp * schrift); ImGui_ImplDX11_NewFrame(); auto& io = ImGui::GetIO();
        if (mitFenster_ && !probe) ImGui_ImplWin32_NewFrame(); else { io.DisplaySize = probe && kette_ ? ImVec2((float)b_, (float)ho_) : ImVec2((float)fotoB_, (float)fotoH_); io.DeltaTime = 1 / 60.f; }
        ImGui::NewFrame(); if (inhalt) inhalt(); ImGui::Render(); if (h) { POINT o{}; ClientToScreen(h, &o); std::vector<RECT> k; for (auto* w : ImGui::GetCurrentContext()->Windows) if (w->WasActive && !w->Hidden && !(w->Flags & ImGuiWindowFlags_ChildWindow)) k.push_back({ o.x + (LONG)w->Pos.x, o.y + (LONG)w->Pos.y, o.x + (LONG)(w->Pos.x + w->Size.x) + 1, o.y + (LONG)(w->Pos.y + w->Size.y) + 1 }); std::lock_guard l(menueKastenM); menueKasten.swap(k); } if (gebaut) gebaut();
        const float leer[4]{}; ctx_->OMSetRenderTargets(1, &v, nullptr); ctx_->ClearRenderTargetView(v, leer); ImGui_ImplDX11_RenderDrawData(ImGui::GetDrawData());
    }
    static LRESULT CALLBACK proc(HWND f, UINT m, WPARAM w, LPARAM l) {
        if (m == WM_NCCREATE) SetWindowLongPtrW(f, GWLP_USERDATA, (LONG_PTR)((CREATESTRUCTW*)l)->lpCreateParams); auto* q = (MenueFenster*)GetWindowLongPtrW(f, GWLP_USERDATA); if (!q) return DefWindowProcW(f, m, w, l);
        if (m == WM_ACTIVATE && LOWORD(w) == WA_INACTIVE && q->offen_ && !q->fest_ && !q->probe) { PostMessageW(f, WM_APP + 1, 0, 0); return 0; } // woanders hingeklickt oder Alt+Tab
        if (m == WM_APP + 1) { if (!q->fest_ && GetForegroundWindow() != f) q->zu(false); return 0; }
        if (m == WM_APP + 2) { if (q->fest_) q->zu(false); return 0; }
        if (m == WM_KEYDOWN && w == VK_ESCAPE && q->im_ && !ImGui::GetIO().WantTextInput && !ImGui::IsPopupOpen("", ImGuiPopupFlags_AnyPopupId | ImGuiPopupFlags_AnyPopupLevel)) { q->zu(); return 0; }
        if (m == WM_ERASEBKGND) return 1; if (m == WM_CLOSE) { q->zu(); return 0; }
        if (q->im_ && q->probe) { auto& io = ImGui::GetIO(); if (m == WM_MOUSEMOVE) io.AddMousePosEvent((float)(short)LOWORD(l), (float)(short)HIWORD(l)); else if (m == WM_LBUTTONDOWN || m == WM_LBUTTONUP) io.AddMouseButtonEvent(0, m == WM_LBUTTONDOWN); else if (m == WM_MOUSEWHEEL) io.AddMouseWheelEvent(0, (short)HIWORD(w) / 120.f); else if (m == WM_CHAR) io.AddInputCharacterUTF16((ImWchar16)w); else return DefWindowProcW(f, m, w, l); return 0; }
        if (q->im_ && ImGui_ImplWin32_WndProcHandler(f, m, w, l)) return TRUE; return DefWindowProcW(f, m, w, l);
    }
};
