#pragma once
// Laesst Steam haengen ("Keine Rueckmeldung"), ohne es zu beenden, und taut es wieder auf. Haelt nur Programme an, die auf diesem PC laufen, liest und aendert nichts darin.
#include <windows.h>
#include <tlhelp32.h>
#include <string>
#include <vector>
namespace frost {
inline std::vector<DWORD> finde(const std::vector<std::wstring>& namen) {
    std::vector<DWORD> v; HANDLE s = CreateToolhelp32Snapshot(TH32CS_SNAPPROCESS, 0); if (s == INVALID_HANDLE_VALUE) return v; PROCESSENTRY32W e{ sizeof e }; for (BOOL da = Process32FirstW(s, &e); da; da = Process32NextW(s, &e)) for (auto& n : namen) if (!_wcsicmp(e.szExeFile, n.c_str())) v.push_back(e.th32ProcessID); CloseHandle(s); return v;
}
class Frost {
    std::vector<HANDLE> h_; // offen gehalten, damit beim Auftauen sicher dasselbe Programm gemeint ist
    static LONG ruf(const char* n, HANDLE h) { using F = LONG(NTAPI*)(HANDLE); auto f = (F)GetProcAddress(GetModuleHandleW(L"ntdll.dll"), n); return f ? f(h) : -1; }
public:
    bool an() const { return !h_.empty(); }
    int halte(const std::vector<std::wstring>& namen) { // Rueckgabe: wie viele Programme jetzt haengen
        if (an()) return (int)h_.size(); for (DWORD id : finde(namen)) if (HANDLE h = id == GetCurrentProcessId() ? nullptr : OpenProcess(PROCESS_SUSPEND_RESUME | SYNCHRONIZE, FALSE, id)) { if (ruf("NtSuspendProcess", h) >= 0) h_.push_back(h); else CloseHandle(h); } return (int)h_.size();
    }
    void taue() { for (auto i = h_.rbegin(); i != h_.rend(); ++i) { ruf("NtResumeProcess", *i); CloseHandle(*i); } h_.clear(); }
    void pruefe() { for (HANDLE h : h_) if (WaitForSingleObject(h, 0) != WAIT_OBJECT_0) return; for (HANDLE h : h_) CloseHandle(h); h_.clear(); } // alle inzwischen beendet, zum Beispiel ueber den Task-Manager
    ~Frost() { taue(); }
};
}
