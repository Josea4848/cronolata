// Som 100% sintetizado: efeitos, ambientes por época e trilha com um mesmo tema em cinco arranjos.
#pragma once
#include <SDL3/SDL.h>
#include <atomic>
#include <initializer_list>
#include <thread>
#include <vector>

enum Sfx {
    S_STEP_LINO, S_STEP_TILE, S_STEP_WOOD, S_STEP_CARPET, S_STEP_METAL, S_STEP_CONCRETE, S_STEP_STONE, S_STEP_DIRT, S_STEP_GRASS, S_STEP_RUBBLE, S_LAND, S_UI, S_OK, S_ERR, S_KEY, S_RAISE, S_LOWER, S_CHANNEL, S_WARP, S_DENY,
    S_PICK, S_DOOR, S_HEAVY, S_LEVER, S_CHIME, S_BOOM, S_PAGE, S_PENCIL, S_VOICE, S_GEIGER, S_ROTATE, S_DIAL, S_WIN, S_SPARK, S_PLANT, S_STATIC, S_RING, S_THUNDER, S_SLIDE, S_CART,
    S_BELL, S_WHOOSH, S_STAMP, S_TYPE, S_RATCHET, S_DRAWER, S_CLINK, S_CLICK, S_BUBBLE, S_BUZZ, S_HISS, S_HUM, S_WATER, S_FLAME, S_SCREECH, S_BRUSH, S_N
};
enum Track { M_NONE_, M_MENU, M_57, M_77, M_89, M_40, M_END, M_COUNT };

struct Audio {
    float master = 0.8f, music = 0.6f, sfx = 0.9f;
    bool init();        // falso se não houver saída de som (o jogo segue mudo)
    void quit();
    void play(Sfx id, float vol = 1, float pitch = 1, float pan = 0);
    void step(Sfx base, float vol, Sfx over = S_N, float overVol = 0);  // passo com variação; over: o que cobre o piso (areia, musgo)
    float voice(int syllables, float pitch);        // fala em sílabas; devolve quantos segundos ela dura
    void hush(std::initializer_list<Sfx> what = {S_VOICE});  // cala em poucos milésimos o que ainda estiver soando ou na fila
    void scene(int era, float inside, int track, float dt, float radio, float core, float duck);  // chama a cada quadro
    bool tileSamples(const char* dir);              // as opções de passo na cerâmica, uma por arquivo WAV
    bool report(const char* wav);                   // sem tocar nada: mede tudo e grava uma demonstração em WAV
    bool ready() const { return tracksReady; }

  private:
    struct Buf { std::vector<short> d; int ch = 1; };
    struct Voice { const Buf* b = nullptr; double pos = 0; float rate = 1, l = 0, r = 0; float delay = 0; float g = 1, out = 0; };  // out: quanto g cai por amostra ao ser calado
    struct Loop { const Buf* b = nullptr; double pos = 0; float vol = 0, target = 0, lp = 1, zl = 0, zr = 0; };
    static constexpr int SR = 32000, VAR = 4;
    Buf fx[S_N][VAR], amb[5], tr[M_COUNT], hum; Voice v[40]; Loop la[5], lm[M_COUNT], lh; float insideNow = 0; SDL_AudioStream* st = nullptr; bool on = false; std::thread th; std::atomic<bool> tracksReady{false}, stop{false};
    static void SDLCALL cb(void* u, SDL_AudioStream* s, int need, int total); void mix(float* out, int n); void makeFx(); void makeAmb(); void makeTracks();
};
