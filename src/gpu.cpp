#include "gpu.hpp"
#include <cstring>
#include "gl.hpp"

namespace gpu {
std::string name() { const char* p = (const char*)glGetString(GL_RENDERER); std::string s = p ? p : ""; if (const size_t k = std::min(s.find(" ("), s.find('/')); k != std::string::npos) s.resize(k); return s; }
bool weak(const std::string& n) {
    const auto has = [&](const char* t) { return n.find(t) != std::string::npos; };  // "UHD Graphics 620", "Iris(R) Xe Graphics"; the recent Arc ones manage. On the AMD side the old ones have no number, or are a Vega with few units ("Vega 8 Graphics")
    return (has("Intel") && !has("Arc")) || has("Radeon Graphics") || has("Radeon(TM) Graphics") || (has("Vega") && has(" Graphics")) || has("llvmpipe");
}
}

#ifndef __linux__
void gpu::begin(const std::string&, bool) {}
bool gpu::right() { return true; }
void gpu::next(char**) {}
#else
#include <SDL3/SDL.h>
#include <unistd.h>
#include <cstdlib>
#include <filesystem>
#include <fstream>
#include <vector>
namespace fs = std::filesystem;

// The ways to the other card, in the order they are tried. Each one starts in a process of its own, because the libraries of OpenGL choose the driver once and keep it.
//   x11      NVIDIA's own driver, through X11 (or XWayland): the way its manual describes
//   wayland  the same driver, straight on Wayland: works on recent versions, and there are reports of others that hang
//   mesa     any other card, all of them drawn by Mesa
//   off      whatever the system gives
namespace {
struct Card { std::string at, driver; long vendor = 0; bool boot = false; double vram = 0; };
std::vector<std::string> ways; std::string way = "off", note, key;

std::string read(const fs::path& p) { std::ifstream f(p); std::string s; std::getline(f, s); return s; }
std::vector<Card> cards(const fs::path& root) {
    std::vector<Card> v; std::error_code no; for (auto& d : fs::directory_iterator(root, no)) {
        if (read(d.path() / "class").rfind("0x03", 0) != 0) continue; Card c; c.at = d.path().filename(); c.vendor = std::strtol(read(d.path() / "vendor").c_str(), nullptr, 16); c.boot = read(d.path() / "boot_vga") == "1"; c.vram = std::atof(read(d.path() / "mem_info_vram_total").c_str());
        if (const fs::path l = fs::read_symlink(d.path() / "driver", no); !no) c.driver = l.filename(); no.clear(); if (!c.driver.empty() && c.driver != "vfio-pci") v.push_back(c);
    } return v;
}
// The card to ask for: none if the screen already hangs from it, or if there is nothing to choose.
const Card* better(const std::vector<Card>& v) {
    const Card* now = nullptr; for (auto& c : v) if (c.boot) now = &c; if (!now || now->vendor == 0x10de) return nullptr;
    for (auto& c : v) if (c.driver == "nvidia") return &c;
    const bool intel = now->vendor == 0x8086 && now->at.find(":00:") != std::string::npos; for (auto& c : v) if (&c != now && (c.vram > now->vram || (intel && c.at.find(":00:") == std::string::npos))) return &c;
    return nullptr;
}
void write(const char* what) { if (std::ofstream f(note); f) f << key << '|' << what << '|' << way << '\n'; }
}  // namespace

void gpu::begin(const std::string& folder, bool system) {
    const char *fake = std::getenv("CRONOLATA_PCI"), *off = std::getenv("__NV_PRIME_RENDER_OFFLOAD"), *again = std::getenv("CRONOLATA_GPU"); if (system || (!again && off && !std::strcmp(off, "0"))) return;
    if (!fake && !again) for (const char* e : {"SDL_VIDEO_DRIVER", "SDL_VIDEODRIVER", "DRI_PRIME"}) if (std::getenv(e)) return;  // someone has already chosen
    const auto v = cards(fake ? fake : "/sys/bus/pci/devices"); const Card* c = better(v); if (!c) return; note = folder + "gpu.txt"; key = c->at + ' ' + c->driver + ' ' + (c->driver == "nvidia" ? read("/sys/module/nvidia/version") : "");
    if (c->driver != "nvidia") ways = {"mesa", "off"}; else { if (std::getenv("DISPLAY")) ways.push_back("x11"); if (std::getenv("WAYLAND_DISPLAY")) ways.push_back("wayland"); ways.push_back("off"); }
    const auto find = [](const std::string& w) { for (size_t i = 0; i < ways.size(); i++) if (ways[i] == w) return i; return size_t(0); }; size_t k = 0;
    if (again) k = find(again); else if (const std::string l = read(note); l.rfind(key + '|', 0) == 0) { const std::string r = l.substr(key.size() + 1); k = find(r.substr(r.find('|') + 1)); if (r.rfind("try", 0) == 0) k = std::min(k + 1, ways.size() - 1); }  // "try" still there: that way took the game down
    way = ways[k]; if (way == "off") { write("use"); return; } write("try");
    if (way == "mesa") { std::string at = "pci-" + c->at; for (char& x : at) if (x == ':' || x == '.') x = '_'; setenv("DRI_PRIME", at.c_str(), 1); return; }
    setenv("__NV_PRIME_RENDER_OFFLOAD", "1", 1); setenv("__GLX_VENDOR_LIBRARY_NAME", "nvidia", 1); SDL_SetHint(SDL_HINT_VIDEO_DRIVER, way.c_str());
}
bool gpu::right() {
    if (way == "off") return true; const char* p = (const char*)glGetString(GL_VENDOR); if (way != "mesa" && !(p && std::strstr(p, "NVIDIA"))) return false; write("use"); return true;
}
void gpu::next(char** argv) {
    if (way == "off") return; size_t k = 0; while (ways[k] != way) k++; for (const char* e : {"__NV_PRIME_RENDER_OFFLOAD", "__GLX_VENDOR_LIBRARY_NAME", "DRI_PRIME"}) unsetenv(e);
    setenv("CRONOLATA_GPU", ways[k + 1].c_str(), 1); fprintf(stderr, "Placa de vídeo: \"%s\" não serviu, tentando \"%s\"\n", way.c_str(), ways[k + 1].c_str()); SDL_Quit(); execv("/proc/self/exe", argv);
}
#endif
