// Window, main loop and arguments.
#include <SDL3/SDL_main.h>
#include <algorithm>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <fstream>
#include "bot.hpp"
#include "discord.hpp"
#include "game.hpp"
#include "gpu.hpp"
#include "app_icon.hpp"
#include "lang.hpp"
#include "audio.hpp"
#include "pace.hpp"

#ifdef _WIN32
// On laptops with two graphics cards, ask the drivers for the fast one
extern "C" { __declspec(dllexport) unsigned long NvOptimusEnablement = 1; __declspec(dllexport) int AmdPowerXpressRequestHighPerformance = 1; }
constexpr bool OFFSCREEN = false;  // the test runs in a hidden window: SDL has no OpenGL without a window there
#else
constexpr bool OFFSCREEN = true;
#endif

// Sizes the monitor under the window offers, in pixels, largest first; the interface needs room, so the tiny ones stay out.
static int pixels(int v, const SDL_DisplayMode& m) { return (int)std::lround(v * (m.pixel_density > 0 ? m.pixel_density : 1)); }
static void readSizes(Game& g, SDL_Window* w) {
    const SDL_DisplayID d = SDL_GetDisplayForWindow(w); const SDL_DisplayMode* k = SDL_GetDesktopDisplayMode(d); if (!k) return; const std::pair<int, int> own{pixels(k->w, *k), pixels(k->h, *k)}; std::vector<std::pair<int, int>> l{own}; int n = 0; SDL_DisplayMode** m = SDL_GetFullscreenDisplayModes(d, &n);
    for (int i = 0; i < n; i++) { const std::pair<int, int> s{pixels(m[i]->w, *m[i]), pixels(m[i]->h, *m[i])}; if (s.first >= 1024 && s.second >= 576 && s.first * 4 >= s.second * 5 && std::find(l.begin(), l.end(), s) == l.end()) l.push_back(s); } SDL_free(m);
    std::sort(l.rbegin(), l.rend()); const int at = (int)(std::find(l.begin(), l.end(), own) - l.begin()); g.setSizes(std::move(l), at);
}
// Full screen takes over the monitor, in the chosen size; borderless is a window that covers the desktop as it is; in a window, the picture follows the window.
static void applyVideo(Game& g, SDL_Window* w) {
    if (g.cfg.full) { const auto want = g.sizes.empty() ? std::pair(0, 0) : g.sizes[g.sizeAt()]; SDL_DisplayMode pick; bool has = false; int n = 0; SDL_DisplayMode** m = g.cfg.full == 1 ? SDL_GetFullscreenDisplayModes(SDL_GetDisplayForWindow(w), &n) : nullptr; for (int i = 0; i < n && !has; i++) if (pixels(m[i]->w, *m[i]) == want.first && pixels(m[i]->h, *m[i]) == want.second) pick = *m[i], has = true; SDL_free(m); SDL_SetWindowFullscreenMode(w, has ? &pick : nullptr); }
    SDL_SetWindowFullscreen(w, g.cfg.full); SDL_GL_SetSwapInterval(g.cfg.vsync ? 1 : 0);
}

int main(int argc, char** argv) {
    bool window = false, dbg = false, joy = false, early = false, system = false; int idiom = -1; std::string script, out = "."; int W = 1920, H = 1080; for (int i = 1; i < argc; i++) { std::string a = argv[i]; if (a == "--passos") { static Audio au; return au.tileSamples(i + 1 < argc ? argv[i + 1] : ".") ? 0 : 1; } if (a == "--som") { static Audio au; return au.report(i + 1 < argc ? argv[i + 1] : "som.wav") ? 0 : 1; } if (a == "--janela") window = true; else if (a == "--teste" && i + 1 < argc) script = argv[++i]; else if (a == "--saida" && i + 1 < argc) out = argv[++i]; else if (a == "--tamanho" && i + 2 < argc) { W = atoi(argv[++i]); H = atoi(argv[++i]); } else if (a == "--depurar") dbg = true; else if (a == "--controle") joy = true; else if (a == "--rapido") early = true; else if (a == "--placa-do-sistema") system = true; else if (a == "--idioma" && i + 1 < argc) idiom = std::string(argv[++i]) == "en" ? LG_EN : LG_PT; else { printf("CRONOLATA\n  --janela            abre em janela\n  --tamanho L A       tamanho da janela\n  --placa-do-sistema  em notebooks com duas placas de vídeo, usa a que o sistema escolher\n  --teste ROTEIRO     joga sozinho, sem janela, e confere cada passo\n  --controle          no teste, joga com um controle virtual\n  --rapido            no teste, abre o menu com uma época iluminada, como no jogo\n  --idioma pt|en      abre no idioma pedido\n  --saida PASTA       onde o teste grava as imagens\n  --passos PASTA      grava as quatro opções de passo no azulejo\n"); return a == "--ajuda" ? 0 : 1; } }
    bool bot = !script.empty(); if (bot && OFFSCREEN) SDL_SetHint(SDL_HINT_VIDEO_DRIVER, "offscreen"); SDL_SetHint(SDL_HINT_VIDEO_WAYLAND_MODE_SCALING, "aspect"); SDL_SetAppMetadata("Cronolata", CRONOLATA_VERSION, "cronolata"); std::string pref; if (bot) pref = out + "/"; else if (char* p = SDL_GetPrefPath("", "cronolata")) { pref = p; SDL_free(p); } if (!bot) gpu::begin(pref, system); if (!SDL_Init(SDL_INIT_VIDEO)) { gpu::next(argv); fprintf(stderr, "SDL: %s\n", SDL_GetError()); return 1; }
    SDL_GL_SetAttribute(SDL_GL_CONTEXT_MAJOR_VERSION, 4); SDL_GL_SetAttribute(SDL_GL_CONTEXT_MINOR_VERSION, 5); SDL_GL_SetAttribute(SDL_GL_CONTEXT_PROFILE_MASK, SDL_GL_CONTEXT_PROFILE_CORE); SDL_GL_SetAttribute(SDL_GL_DOUBLEBUFFER, 1); SDL_GL_SetAttribute(SDL_GL_DEPTH_SIZE, 0); if (dbg || bot) SDL_GL_SetAttribute(SDL_GL_CONTEXT_FLAGS, SDL_GL_CONTEXT_DEBUG_FLAG);
    static Game g; g.headless = bot; g.pref = pref; { Config c; if (!bot) {  // the first time, the system language; after that, whatever was chosen
            if (std::ifstream(g.pref + "config.txt").good()) c.load(g.pref + "config.txt"); else if (int n = 0; SDL_Locale** l = SDL_GetPreferredLocales(&n)) { c.lang = n && std::string(l[0]->language) != "pt" ? LG_EN : LG_PT; SDL_free(l); } } if (idiom >= 0) c.lang = idiom; lang = c.lang; if (window) c.full = 0; g.cfg = c; if (bot) { remove((g.pref + "save.txt").c_str()); remove((g.pref + "config.txt").c_str()); remove((g.pref + "notas.txt").c_str()); } }
    SDL_Window* w = SDL_CreateWindow("Cronolata", W, H, SDL_WINDOW_OPENGL | (bot ? (OFFSCREEN ? 0 : SDL_WINDOW_HIDDEN) : SDL_WINDOW_RESIZABLE | SDL_WINDOW_HIGH_PIXEL_DENSITY | (g.cfg.full ? SDL_WINDOW_FULLSCREEN : 0))); SDL_GLContext c = w ? SDL_GL_CreateContext(w) : nullptr; const bool gl = c && loadGL(); std::string e = gl ? "" : std::string(tr("O jogo requer OpenGL 4.5. ")) + SDL_GetError(); if (!gl || !gpu::right()) gpu::next(argv); if (!gl) { fprintf(stderr, "%s\n", e.c_str()); if (!bot) SDL_ShowSimpleMessageBox(SDL_MESSAGEBOX_ERROR, "Cronolata", e.c_str(), w); return 1; }
#ifndef _WIN32  // Windows takes the icon from the executable, in every size
    if (!bot) if (SDL_Surface* s = SDL_LoadPNG_IO(SDL_IOFromConstMem(APP_ICON, sizeof APP_ICON), true)) { SDL_SetWindowIcon(w, s); SDL_DestroySurface(s); }
#endif
    g.card = gpu::name(); if (!bot) printf("Placa de vídeo: %s\n", g.card.c_str()), fflush(stdout); int full = window ? 0 : g.cfg.full; int pw = W, ph = H; if (!bot) SDL_GetWindowSizeInPixels(w, &pw, &ph); if (!g.init(pw, ph)) { fprintf(stderr, "Falha ao preparar os gráficos.\n"); return 1; } if (window) g.cfg.full = 0; g.cfg.full = full;
    if (bot) { int r = runBot(g, script, out, joy, early); g.shutdown(); return r; }
    g.introStart(); readSizes(g, w); applyVideo(g, w); uint64_t last = SDL_GetTicksNS(), due = 0, tell = 0; Pace pace; Discord dc; dc.start(DISCORD_APP); bool rel = false, txt = false, hid = false; if (!SDL_InitSubSystem(SDL_INIT_GAMEPAD)) SDL_Log("Sem suporte a controle: %s", SDL_GetError()); int tw = 0, th = 0;
    while (!g.quit) {
        SDL_Event e; while (SDL_PollEvent(&e)) switch (e.type) {
            case SDL_EVENT_QUIT: if (g.mode != G_MENU && g.mode != G_LOADING) g.save(); g.quit = true; break; case SDL_EVENT_KEY_DOWN: g.device(false); g.key(e.key.scancode, true, e.key.repeat); break; case SDL_EVENT_KEY_UP: g.key(e.key.scancode, false, false); break; case SDL_EVENT_TEXT_INPUT: g.text(e.text.text); break; case SDL_EVENT_MOUSE_MOTION: { if (std::abs(e.motion.xrel) + std::abs(e.motion.yrel) > 2) g.device(false); float d = SDL_GetWindowPixelDensity(w); g.mouseMove(e.motion.xrel, e.motion.yrel, e.motion.x * d, e.motion.y * d); break; } case SDL_EVENT_MOUSE_BUTTON_DOWN: g.device(false); g.mouseButton(e.button.button, true); break; case SDL_EVENT_MOUSE_BUTTON_UP: g.mouseButton(e.button.button, false); break; case SDL_EVENT_MOUSE_WHEEL: g.wheel(e.wheel.y); break; case SDL_EVENT_WINDOW_DISPLAY_CHANGED: readSizes(g, w); break; case SDL_EVENT_WINDOW_FOCUS_LOST: if (g.mode == G_PLAY && g.endT < 0) g.setMode(G_PAUSE); break; default: g.joyEvent(e); break; }
        SDL_GetWindowSizeInPixels(w, &pw, &ph); if (pw != tw || ph != th) { tw = pw; th = ph; g.resize(pw, ph); } if (g.applyWindow) { g.applyWindow = false; applyVideo(g, w); SDL_SyncWindow(w); tw = 0; }
        if (const bool h = g.joyOn || g.introOn(); hid != h) { hid = h; if (hid) SDL_HideCursor(); else SDL_ShowCursor(); }
        if (rel != !g.mouseFree) { rel = !g.mouseFree; SDL_SetWindowRelativeMouseMode(w, rel); } if (txt != (g.mode == G_PAD)) { txt = g.mode == G_PAD; if (txt) SDL_StartTextInput(w); else SDL_StopTextInput(w); }
        uint64_t now = SDL_GetTicksNS(); if (g.cfg.fpsMax > 0) { uint64_t want = 1000000000ull / g.cfg.fpsMax; if (now < due) SDL_DelayPrecise(due - now); now = SDL_GetTicksNS(); due = std::max(due + want, now + want / 2); } if (now >= tell) { tell = now + 500000000; dc.show(g.presence()); } const float real = (now - last) / 1e9f; float dt = pace.next(real); last = now; g.clock(real); g.adapt(real); if (SDL_GetWindowFlags(w) & SDL_WINDOW_MINIMIZED) { SDL_Delay(50); continue; } if (g.resWait >= 0 && (g.resWait -= dt) < 0) g.applyWindow = true; for (int n = g.mode == G_LOADING ? 1 : std::max(1, (int)std::ceil(dt / Pace::STEP - .01f)), i = 0; i < n; i++) g.update(dt / n); g.render(); SDL_GL_SwapWindow(w); g.R.pace();
    }
    dc.stop(); g.shutdown(); SDL_GL_DestroyContext(c); SDL_DestroyWindow(w); SDL_Quit(); return 0;
}
