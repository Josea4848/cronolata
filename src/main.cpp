// Janela, laço principal e argumentos.
#include <SDL3/SDL_main.h>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <fstream>
#include "bot.hpp"
#include "game.hpp"
#include "lang.hpp"
#include "audio.hpp"
#include "pace.hpp"

int main(int argc, char** argv) {
    bool window = false, dbg = false, joy = false; int idiom = -1; std::string script, out = "."; int W = 1920, H = 1080; for (int i = 1; i < argc; i++) { std::string a = argv[i]; if (a == "--passos") { static Audio au; return au.tileSamples(i + 1 < argc ? argv[i + 1] : ".") ? 0 : 1; } if (a == "--som") { static Audio au; return au.report(i + 1 < argc ? argv[i + 1] : "som.wav") ? 0 : 1; } if (a == "--janela") window = true; else if (a == "--teste" && i + 1 < argc) script = argv[++i]; else if (a == "--saida" && i + 1 < argc) out = argv[++i]; else if (a == "--tamanho" && i + 2 < argc) { W = atoi(argv[++i]); H = atoi(argv[++i]); } else if (a == "--depurar") dbg = true; else if (a == "--controle") joy = true; else if (a == "--idioma" && i + 1 < argc) idiom = std::string(argv[++i]) == "en" ? LG_EN : LG_PT; else { printf("CRONOLATA\n  --janela            abre em janela\n  --tamanho L A       tamanho da janela\n  --teste ROTEIRO     joga sozinho, sem janela, e confere cada passo\n  --controle          no teste, joga com um controle virtual\n  --idioma pt|en      abre no idioma pedido\n  --saida PASTA       onde o teste grava as imagens\n  --passos PASTA      grava as quatro opções de passo no azulejo\n"); return a == "--ajuda" ? 0 : 1; } }
    bool bot = !script.empty(); if (bot) SDL_SetHint(SDL_HINT_VIDEO_DRIVER, "offscreen"); SDL_SetAppMetadata("Cronolata", "1.0", "cronolata"); if (!SDL_Init(SDL_INIT_VIDEO)) { fprintf(stderr, "SDL: %s\n", SDL_GetError()); return 1; }
    SDL_GL_SetAttribute(SDL_GL_CONTEXT_MAJOR_VERSION, 4); SDL_GL_SetAttribute(SDL_GL_CONTEXT_MINOR_VERSION, 5); SDL_GL_SetAttribute(SDL_GL_CONTEXT_PROFILE_MASK, SDL_GL_CONTEXT_PROFILE_CORE); SDL_GL_SetAttribute(SDL_GL_DOUBLEBUFFER, 1); SDL_GL_SetAttribute(SDL_GL_DEPTH_SIZE, 0); if (dbg || bot) SDL_GL_SetAttribute(SDL_GL_CONTEXT_FLAGS, SDL_GL_CONTEXT_DEBUG_FLAG);
    static Game g; g.headless = bot; if (bot) g.pref = out + "/"; else if (char* p = SDL_GetPrefPath("", "cronolata")) { g.pref = p; SDL_free(p); } { Config c; if (!bot) {  // na primeira vez, o idioma do sistema; depois, o que foi escolhido
            if (std::ifstream(g.pref + "config.txt").good()) c.load(g.pref + "config.txt"); else if (int n = 0; SDL_Locale** l = SDL_GetPreferredLocales(&n)) { c.lang = n && std::string(l[0]->language) != "pt" ? LG_EN : LG_PT; SDL_free(l); } } if (idiom >= 0) c.lang = idiom; lang = c.lang; if (window) c.full = 0; g.cfg = c; if (bot) { remove((g.pref + "save.txt").c_str()); remove((g.pref + "config.txt").c_str()); remove((g.pref + "notas.txt").c_str()); } }
    SDL_Window* w = SDL_CreateWindow("Cronolata", W, H, SDL_WINDOW_OPENGL | (bot ? 0 : SDL_WINDOW_RESIZABLE | SDL_WINDOW_HIGH_PIXEL_DENSITY | (g.cfg.full ? SDL_WINDOW_FULLSCREEN : 0))); SDL_GLContext c = w ? SDL_GL_CreateContext(w) : nullptr; if (!c || !loadGL()) { std::string e = std::string(tr("Preciso de OpenGL 4.5. ")) + SDL_GetError(); fprintf(stderr, "%s\n", e.c_str()); if (!bot) SDL_ShowSimpleMessageBox(SDL_MESSAGEBOX_ERROR, "Cronolata", e.c_str(), w); return 1; }
    int full = window ? 0 : g.cfg.full; int pw = W, ph = H; if (!bot) SDL_GetWindowSizeInPixels(w, &pw, &ph); if (!g.init(pw, ph)) { fprintf(stderr, "Falha ao preparar os gráficos.\n"); return 1; } if (window) g.cfg.full = 0; g.cfg.full = full;
    if (bot) { int r = runBot(g, script, out, joy); g.shutdown(); return r; }
    SDL_GL_SetSwapInterval(g.cfg.vsync ? 1 : 0); uint64_t last = SDL_GetTicksNS(), due = 0; Pace pace; bool rel = false, txt = false, hid = false; if (!SDL_InitSubSystem(SDL_INIT_GAMEPAD)) SDL_Log("Sem suporte a controle: %s", SDL_GetError()); int tw = 0, th = 0;
    while (!g.quit) {
        SDL_Event e; while (SDL_PollEvent(&e)) switch (e.type) {
            case SDL_EVENT_QUIT: if (g.mode != G_MENU && g.mode != G_LOADING) g.save(); g.quit = true; break; case SDL_EVENT_KEY_DOWN: g.device(false); g.key(e.key.scancode, true, e.key.repeat); break; case SDL_EVENT_KEY_UP: g.key(e.key.scancode, false, false); break; case SDL_EVENT_TEXT_INPUT: g.text(e.text.text); break; case SDL_EVENT_MOUSE_MOTION: { if (std::abs(e.motion.xrel) + std::abs(e.motion.yrel) > 2) g.device(false); float d = SDL_GetWindowPixelDensity(w); g.mouseMove(e.motion.xrel, e.motion.yrel, e.motion.x * d, e.motion.y * d); break; } case SDL_EVENT_MOUSE_BUTTON_DOWN: g.device(false); g.mouseButton(e.button.button, true); break; case SDL_EVENT_MOUSE_BUTTON_UP: g.mouseButton(e.button.button, false); break; case SDL_EVENT_MOUSE_WHEEL: g.wheel(e.wheel.y); break; case SDL_EVENT_WINDOW_FOCUS_LOST: if (g.mode == G_PLAY && g.endT < 0) g.setMode(G_PAUSE); break; default: g.joyEvent(e); break; }
        SDL_GetWindowSizeInPixels(w, &pw, &ph); if (pw != tw || ph != th) { tw = pw; th = ph; g.resize(pw, ph); } if (g.applyWindow) { g.applyWindow = false; SDL_SetWindowFullscreen(w, g.cfg.full); SDL_GL_SetSwapInterval(g.cfg.vsync ? 1 : 0); }
        if (hid != g.joyOn) { hid = g.joyOn; if (hid) SDL_HideCursor(); else SDL_ShowCursor(); }
        if (rel != !g.mouseFree) { rel = !g.mouseFree; SDL_SetWindowRelativeMouseMode(w, rel); } if (txt != (g.mode == G_PAD)) { txt = g.mode == G_PAD; if (txt) SDL_StartTextInput(w); else SDL_StopTextInput(w); }
        uint64_t now = SDL_GetTicksNS(); if (g.cfg.fpsMax > 0) { uint64_t want = 1000000000ull / g.cfg.fpsMax; if (now < due) SDL_DelayPrecise(due - now); now = SDL_GetTicksNS(); due = std::max(due + want, now + want / 2); } float dt = pace.next((now - last) / 1e9f); last = now; if (SDL_GetWindowFlags(w) & SDL_WINDOW_MINIMIZED) { SDL_Delay(50); continue; } g.update(dt); g.render(); SDL_GL_SwapWindow(w); g.R.pace();
    }
    g.shutdown(); SDL_GL_DestroyContext(c); SDL_DestroyWindow(w); SDL_Quit(); return 0;
}
