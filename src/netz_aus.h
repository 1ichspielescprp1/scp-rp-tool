// Das SCP-RP-Tool verbindet sich nicht mit anderen PCs. Diese Huelse hat dieselbe Form wie die fruehere Live-Verbindung, tut aber nichts:
// kein Netzwerk-Code, keine fremden Server, keine IP-Adresse geht raus. Geteilt wird nur ueber Dateien oder einen eigenen Ordner.
#pragma once
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <atomic>
#include <condition_variable>
#include <cstdint>
#include <cstring>
#include <deque>
#include <functional>
#include <memory>
#include <mutex>
#include <optional>
#include <string>
#include <thread>
#include <vector>
#include <windows.h>
namespace netz {
using Roh = std::string;
class Live {
public:
    std::function<void()> takt; std::function<void(uint64_t, bool)> wechsel; std::function<void(uint64_t, char, Roh)> nachricht;
    void start(const Roh&, uint64_t) {} void stopp() {} void kurz(const Roh&) {} void sende(uint64_t, char, const Roh&) {}
};
}
