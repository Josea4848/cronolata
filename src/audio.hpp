// 100% synthesized sound: effects, one ambience per era and a score with a single theme in five arrangements.
#pragma once
#include <SDL3/SDL.h>
#include <atomic>
#include <initializer_list>
#include <thread>
#include <vector>

enum Sfx {
    S_STEP_LINO, S_STEP_TILE, S_STEP_WOOD, S_STEP_CARPET, S_STEP_METAL, S_STEP_CONCRETE, S_STEP_STONE, S_STEP_DIRT, S_STEP_GRASS, S_STEP_RUBBLE, S_LAND, S_UI, S_OK, S_ERR, S_KEY, S_RAISE, S_LOWER, S_CHANNEL, S_WARP, S_DENY,
    S_PICK, S_DOOR, S_HEAVY, S_LEVER, S_CHIME, S_BOOM, S_PAGE, S_PENCIL, S_GEIGER, S_ROTATE, S_DIAL, S_WIN, S_SPARK, S_PLANT, S_STATIC, S_RING, S_THUNDER, S_SLIDE, S_CART,
    S_BELL, S_WHOOSH, S_STAMP, S_TYPE, S_RATCHET, S_DRAWER, S_CLINK, S_CLICK, S_BUBBLE, S_BUZZ, S_HISS, S_HUM, S_WATER, S_FLAME, S_SCREECH, S_BRUSH, S_MOTOR, S_STEP_WET, S_N,
    S_VOICE  // not an effect: the recorded speech, for Audio::hush
};
enum Track { M_NONE_, M_MENU, M_57, M_77, M_89, M_40, M_END, M_COUNT };

struct Audio {
    float master = 0.8f, music = 0.6f, sfx = 0.9f;
    bool init();        // false if there is no sound output (the game goes on, silent)
    void quit();
    void play(Sfx id, float vol = 1, float pitch = 1, float pan = 0);
    void step(Sfx base, float vol, Sfx over = S_N, float overVol = 0);  // step with variation; over: what covers the floor (sand, moss)
    float speak(const std::vector<int>& clips, float from = 0);  // recorded speech, one clip after the other (src/speech.hpp), starting at from seconds; returns how many seconds all of it lasts
    void hush(std::initializer_list<Sfx> what = {S_VOICE});  // silences, in a few milliseconds, whatever is still playing or queued
    void scene(int era, float inside, int track, float dt, float radio, float core, float duck);  // call every frame
    void rain(float open, float roof, float glass, float clear);  // the rain of 1977: around the listener, drumming on a roof, tapping on panes; clear: how much of the treble of the first one arrives
    void place(float gain, float pan, float clear);  // where the recorded speech and its hiss come from: strength, side (-1 to 1) and how much of the treble arrives; 1, 0, 1 = right here
    bool sting();     // the short tune of the opening; false: not ready yet, ask again (with no sound output there is nothing to wait for)
    void stingOff();  // lets it fade away
    void reel(int kind);                            // what a recording has under the voice, without a break between lines: 0 nothing, 1 tape, 2 film, 3 video
    bool tileSamples(const char* dir);              // the options for the step on tile, one per WAV file
    bool report(const char* wav);                   // without playing anything: measures everything and writes a demo to a WAV file
    bool ready() const { return tracksReady; }

  private:
    struct Buf { std::vector<short> d; int ch = 1; };
    struct Voice { const Buf* b = nullptr; double pos = 0; float rate = 1, l = 0, r = 0; float delay = 0; float g = 1, out = 0, low = 0; };  // out: how much g drops per sample once silenced; low: memory of the muffling
    struct Loop { const Buf* b = nullptr; double pos = 0; float vol = 0, target = 0, lp = 1, zl = 0, zr = 0; };
    static constexpr int SR = 32000, VAR = 4; Buf tune;  // the opening's
    Buf fx[S_N][VAR], amb[5], wet[3], reels[3], tr[M_COUNT], hum, said[3]; int saidNow = 0;  /* said: the last lines spoken, unpacked */ bool talking() const; Voice v[40]; Loop la[5], lw[3], lr[3], lm[M_COUNT], lh; float insideNow = 0; struct Spot { float l = 1, r = 1, clear = 1; } spot, spotNow; SDL_AudioStream* st = nullptr; bool on = false; std::thread th; std::atomic<bool> tracksReady{false}, fxReady{false}, tuneReady{false}, stop{false};
    static void SDLCALL cb(void* u, SDL_AudioStream* s, int need, int total); void mix(float* out, int n); void makeSting(); void makeFx(); void makeAmb(); void makeTracks();
};
