// Karotten fuer die KI: Hat sie einen Fund selbst benannt, fragt der Verlauf, ob das stimmt. Bei "Stimmt" bekommt sie eine Karotte.
// Das Modell selbst wird davon nicht schlauer. Es zaehlt mit, wie oft sie richtig lag, und ein falscher Name kommt fuer denselben Fund nicht noch einmal.
#pragma once
#include "lokal.h"
class Karotten {
public:
    enum Urteil { Offen, Gut, Falsch };
    struct Zeile { std::wstring name; int urteil = Offen; };
    std::map<Zeit, Zeile> v; Zeit frisch = 0; double seit = 0; // frisch = gerade vergeben, seit = wann, fuer die Bewegung
    void lade(const std::filesystem::path& p) { pfad_ = p; v.clear(); frisch = 0; std::ifstream f(p); std::string s; while (std::getline(f, s)) { if (!s.empty() && s.back() == '\r') s.pop_back(); const auto a = s.find('\t'), b = a == s.npos ? a : s.find('\t', a + 1); if (b == s.npos) continue; const Zeit id = _strtoi64(s.c_str(), nullptr, 10); const int u = atoi(s.c_str() + a + 1); if (id && u >= Offen && u <= Falsch && b + 1 < s.size()) v[id] = { weit(s.substr(b + 1)), u }; } }
    // Die KI hat diesen Fund benannt. Ein Urteil ueber denselben Namen bleibt stehen.
    void genannt(Zeit id, const std::wstring& n) { if (!id || n.empty()) return; auto& z = v[id]; if (z.name == n) return; z = { n, Offen }; merke(); }
    bool offen(Zeit id, const std::wstring& jetzt) const { auto i = v.find(id); return i != v.end() && i->second.urteil == Offen && i->second.name == jetzt; }
    bool gut(Zeit id, const std::wstring& jetzt) const { auto i = v.find(id); return i != v.end() && i->second.urteil == Gut && i->second.name == jetzt; }
    bool falsch(Zeit id, const std::wstring& n) const { auto i = v.find(id); return i != v.end() && i->second.urteil == Falsch && norm(i->second.name) == norm(n); }
    // Der Spieler hat den Eintrag angefasst: Bleibt der Name, stimmte er. Sonst lag die KI daneben. Gibt es eine neue Karotte, kommt true zurueck.
    bool eingetragen(Zeit id, const std::wstring& n, double jetzt) { auto i = v.find(id); if (i == v.end()) return false; auto& z = i->second; const int u = norm(z.name) == norm(n) ? Gut : Falsch; if (z.urteil == u) return false; z.urteil = u; if (u == Gut) { z.name = n; frisch = id; seit = jetzt; } else if (frisch == id) frisch = 0; merke(); return u == Gut; }
    int zahl() const { return (int)std::count_if(v.begin(), v.end(), [](auto& q) { return q.second.urteil == Gut; }); }
    int beurteilt() const { return (int)std::count_if(v.begin(), v.end(), [](auto& q) { return q.second.urteil != Offen; }); }
private:
    std::filesystem::path pfad_;
    void merke() const { if (pfad_.empty()) return; const auto neu = std::filesystem::path(pfad_) += L".neu"; { std::ofstream f(neu); for (auto& [id, z] : v) f << id << '\t' << z.urteil << '\t' << utf8(z.name) << '\n'; if (!f.flush()) return; } MoveFileExW(neu.c_str(), pfad_.c_str(), MOVEFILE_REPLACE_EXISTING); }
};
// PNG aus der Exe. voll = Farben schon mit der Deckkraft malgenommen (Direct2D), sonst getrennt (ImGui).
inline std::optional<Bild> bildAusExe(int nr, bool voll) {
    HMODULE m = nullptr; HRSRC r = FindResourceW(m, MAKEINTRESOURCEW(nr), MAKEINTRESOURCEW(10)); HGLOBAL g = r ? LoadResource(m, r) : nullptr; if (!g) return {}; auto f = wic(); ComPtr<IWICStream> s; ComPtr<IWICBitmapDecoder> d; ComPtr<IWICBitmapFrameDecode> fr; ComPtr<IWICFormatConverter> c;
    if (!f || FAILED(f->CreateStream(&s)) || FAILED(s->InitializeFromMemory((BYTE*)LockResource(g), SizeofResource(m, r))) || FAILED(f->CreateDecoderFromStream(s.Get(), nullptr, WICDecodeMetadataCacheOnDemand, &d)) || FAILED(d->GetFrame(0, &fr)) || FAILED(f->CreateFormatConverter(&c))) return {};
    if (FAILED(c->Initialize(fr.Get(), voll ? GUID_WICPixelFormat32bppPBGRA : GUID_WICPixelFormat32bppBGRA, WICBitmapDitherTypeNone, nullptr, 0, WICBitmapPaletteTypeCustom))) return {}; UINT w, h; c->GetSize(&w, &h); Bild b; b.w = w; b.h = h; b.px.resize((size_t)w * h * 4); if (FAILED(c->CopyPixels(nullptr, w * 4, (UINT)b.px.size(), b.px.data()))) return {}; return b;
}
