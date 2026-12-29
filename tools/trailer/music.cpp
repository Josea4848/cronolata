// The sound of the trailer: a score on the theme of the game, with the instruments, the effects, the ambience and the recorded voices of the game itself.
// It is built apart from the game: see tools/trailer/make.py. Usage: music FILE.wav
#include <condition_variable>
#include <functional>
#include <mutex>
#include <thread>
#include <SDL3/SDL.h>
#define private public
#include "../../src/audio.cpp"
#undef private

enum { E57, E77, E89, E40 };  // the ambiences, in the order of the eras in src/world.hpp
static const float B = 60 / 104.f;                      // one beat; the cuts of make.py are counted in beats too
static float sw(float b) { const float f = b - std::floor(b); return (std::floor(b) + (std::fabs(f - .5f) < .01f ? .64f : f)) * B; }  // swing: the second half of a beat comes late

// The places of the five parts, in beats
enum { RUIN = 0, FIFTIES = 16, ALARM = 32, FOREST = 48, RUSH = 60, TITLE = 76, END = 91 };

static void walk(Studio& s, int bar, const Ch& c, const Ch& next, float v) { const float w[4] = {c.root - 12.f, c.root - 12.f + (bar % 2 ? 4 : 7), c.root - 12.f + (bar % 2 ? 7 : 9), next.root - 13.f}; for (int k = 0; k < 4; k++) s.bass(sw(bar * 4 + k), w[k], v, B * 1.05f); }

static std::vector<short> score() {
    Studio s(END * B + 3);
    // 2089: a guitar alone in the wind, over a low chord, and the first notes of the theme far away
    for (int b = 0; b < 4; b++) { const Ch& c = DARK[b]; const float t = b * 4 * B; const int ar[6] = {0, 2, 3, 1, 2, 3}; s.pluck(t, c.root - 12.f + (c.root < 41 ? 12 : 0), .38f, -.1f, .997f, 1500, .4f, 4); for (int k = 0; k < 6; k++) s.pluck(t + (.5f + k * .5f) * B + (k % 2) * .02f, c.n[ar[k]], .19f, k % 2 ? .35f : -.35f, .995f, 2400, .45f, 3); for (int q = 0; q < 3; q++) s.pad(t - .2f, c.n[q] - 12.f, .05f + .012f * b, 4.6f * B, 500 + 160 * b); }
    for (auto [m, t] : {std::pair{76.f, 4.f}, {79.f, 5.5f}, {81.f, 6.f}, {76.f, 8.f}, {77.f, 9.5f}, {81.f, 10.f}}) s.vibes(t * B, m, .13f, .3f, .8f, 3);
    for (int k = 0; k < 6; k++) s.brush((12.5f + k * .5f) * B, .03f + k * .02f, .5f, 2600 + k * 500, 0);  // it grows until the jump
    // 1957: the ballroom
    for (int b = 0; b < 4; b++) { const Ch& c = JAZZ[b]; const int bar = FIFTIES / 4 + b; const float o = bar * 4; walk(s, bar, c, JAZZ[b + 1], .55f); for (float cp : {0.f, 1.5f, 3.f}) for (int q = 0; q < 4; q++) s.pluck(sw(o + cp) + q * .012f, c.n[q], .11f, -.35f, .985f, 2600, .25f, 1.6f); s.kick(sw(o), .3f); s.kick(sw(o + 2), .25f);
        for (int k = 0; k < 4; k++) { s.brush(sw(o + k), .12f, .22f, 5200); if (k % 2) s.brush(sw(o + k), .16f, .10f, 2400), s.brush(sw(o + k + .5f), .08f, .12f, 5600); } }
    for (auto& x : THEME) if (x.t < 16) s.vibes(sw(FIFTIES + x.t), x.m, .28f, .25f, .4f, std::max(1.4f, x.d * B * 1.6f)), s.horn(sw(FIFTIES + x.t), x.m - 12, .11f, -.2f, x.d * B * .95f);
    // 1977: the same tune gone wrong
    for (int b = 0; b < 4; b++) { const Ch& c = DARK[b]; const float t = (ALARM + b * 4) * B; for (int k = 0; k < 8; k++) s.pluck(t + k * B / 2, c.root - 12.f + (c.root < 40 ? 12 : 0) + (k == 6 ? 1 : 0), k % 2 ? .30f : .48f, 0, .97f, 900, .05f, .6f), s.brush(t + k * B / 2, .06f, .08f, 6800, k % 2 ? .4f : -.4f);
        for (float k : {0.f, 1.5f, 2.f, 3.5f}) s.kick(t + k * B, k ? .55f : .85f); s.brush(t + B, .20f, .16f, 1800); s.brush(t + 3 * B, .24f, .2f, 1700); for (int q = 0; q < 4; q++) s.pad(t - .1f, c.n[q] - 12.f, .05f, 4.4f * B, 900); }
    for (auto [m, t, d] : {std::tuple{76.f, 0.f, 1.5f}, {79.f, 1.5f, .5f}, {81.f, 2.f, 1.5f}, {79.f, 3.5f, .5f}, {77.f, 4.f, 2.f}, {76.f, 6.f, .5f}, {72.f, 6.5f, 1.5f}, {74.f, 8.f, 1.5f}, {77.f, 9.5f, .5f}, {81.f, 10.f, 1.5f}, {84.f, 11.5f, .5f}, {83.f, 12.f, 3.f}, {80.f, 15.f, 1.f}}) s.horn((ALARM + t) * B, m - 12, .17f, .2f, d * B * .95f), s.horn((ALARM + t) * B, m - 24, .10f, -.3f, d * B * .95f);
    // 2240: voices, and room to breathe
    for (int b = 0; b < 3; b++) { const Ch& c = JAZZ[4 + b]; const float t = (FOREST + b * 4) * B; for (int q = 0; q < 4; q++) s.choir(t - .25f, c.n[q], .075f, 4.9f * B, q % 2 ? .5f : -.5f), s.pad(t - .1f, c.n[q] - 12.f, .028f, 4.6f * B, 700, .8f); s.choir(t - .1f, c.root - 12.f, .12f, 4.6f * B, 0); }
    for (auto& x : THEME) if (x.t >= 16 && x.t < 28) s.vibes((FOREST + x.t - 16) * B, x.m, .20f, .15f, .8f, 3);
    for (int k = 0; k < 8; k++) s.brush((FOREST + 10 + k * .25f) * B, .02f + k * .012f, .3f, 3000 + k * 450, 0);
    // All of them together: the whole band, louder at each bar
    for (int b = 0; b < 4; b++) { const Ch& c = JAZZ[b]; const int bar = RUSH / 4 + b; const float o = bar * 4, g = 1 + b * .08f; walk(s, bar, c, JAZZ[b + 1], .6f); for (int q = 0; q < 4; q++) s.pad(o * B - .05f, c.n[q], .035f * g, 4.3f * B, 1300);
        for (int k = 0; k < 4; k++) { s.kick(sw(o + k), k % 2 ? .45f : .7f); s.brush(sw(o + k), .13f, .2f, 5600, -.3f); s.brush(sw(o + k + .5f), .10f, .12f, 6200, .3f); if (k % 2) s.brush(sw(o + k), .24f, .14f, 2100); for (int q = 0; q < 4; q++) s.pluck(sw(o + k + (k % 2 ? .5f : 0)) + q * .01f, c.n[q], .10f * g, -.35f, .985f, 2900, .25f, 1.2f); } }
    for (auto& x : THEME) if (x.t < 14.5f) s.vibes(sw(RUSH + x.t), x.m, .26f, .25f, .4f, 1.6f), s.vibes(sw(RUSH + x.t), x.m + 12, .10f, .4f, .5f, 1.6f), s.horn(sw(RUSH + x.t), x.m - 12, .18f, -.2f, std::min(x.d, 2.f) * B * .95f), s.horn(sw(RUSH + x.t), x.m, .07f, .3f, std::min(x.d, 2.f) * B * .95f);
    for (int k = 0; k < 8; k++) s.vibes((RUSH + 14 + k * .25f) * B, 79 + (float[]){0, 2, 4, 5, 7, 9, 11, 12}[k], .12f + k * .02f, -.4f + k * .1f, .5f, .8f);
    // The name of the game: the chord of the opening
    const float hit = TITLE * B; s.kick(hit, .8f); s.bass(hit, 36, .65f, 3.4f); s.bass(hit, 48, .26f, 3); for (float m : {60.f, 64.f, 67.f, 69.f, 74.f}) s.pad(hit - .08f, m, .05f, 6.2f, 1200), s.pluck(hit + (m - 60) * .004f, m, .15f, (m - 67) * .05f, .992f, 2800, .3f, 3);
    s.vibes(hit, 84, .40f, .1f, .5f, 4); s.vibes(hit, 88, .20f, -.1f, .5f, 4); s.horn(hit, 67, .14f, -.25f, 2.6f); s.horn(hit + .02f, 72, .12f, .25f, 2.6f); s.horn(hit, 60, .10f, 0, 2.6f);
    for (auto [m, t] : {std::pair{76.f, 4.f}, {79.f, 5.5f}, {81.f, 6.f}, {79.f, 7.5f}, {76.f, 8.f}, {72.f, 10.f}}) s.vibes((TITLE + t) * B, m, .20f, .1f, .7f, 3.4f);
    for (float m : {48.f, 64.f, 67.f, 74.f}) s.pad((TITLE + 7) * B, m, .035f, 4.4f, 900);
    s.reverb(.6f, 1.05f, .35f); return s.done(.8f);
}

int main(int n, char** a) {
    if (n < 2) return 2;
    Audio A; std::thread f([&] { A.makeFx(); }), e([&] { A.makeAmb(); }); const std::vector<short> m = score(); f.join(); e.join();
    std::vector<float> o(m.size()); const size_t N = o.size() / 2; const auto at = [&](float b) { return b * B; };
    // Speech first: everything else steps back while someone talks
    std::vector<float> duck(N, 1); const auto talk = [&](float t, const char* line, float v) { const int k = speech::find(line); if (k < 0) { fprintf(stderr, "no recording: %s\n", line); exit(1); } std::vector<short> d; speech::decode(k, d); const float len = d.size() / (float)speech::RATE;
        for (size_t i = (size_t)(t * SRf); i < N && i / SRf < t + len; i++) { const float p = (i / SRf - t) * speech::RATE; const size_t j = (size_t)p; if (j + 1 >= d.size()) break; const float x = mixf(d[j], d[j + 1], p - j) / 32768.f * v; o[i * 2] += x; o[i * 2 + 1] += x; }
        for (size_t i = 0; i < N; i++) { const float s = i / SRf; duck[i] = std::min(duck[i], 1 - .52f * smooth(t - .35f, t, s) * (1 - smooth(t + len - .5f, t + len + .2f, s))); } };
    talk(3.45f, "Switching on. ... Hang on... where's it gone?", 1.25f); talk(at(ALARM) + 1.4f, "...evacuate... I repeat, evacuate... and someone bring me the speech...", 1.15f);
    const auto fx = [&](float t, Sfx id, float v, float pitch = 1, float pan = 0, float cut = 99) { const auto& b = A.fx[id][0]; const size_t len = b.d.size() / b.ch; for (size_t i = (size_t)(t * SRf); i < N; i++) { const float p = (i - (size_t)(t * SRf)) * pitch, x = i / SRf - t; if (p + 1 >= len || x > cut) break; const size_t j = (size_t)p; const float g = v * sat((cut - x) * 5); for (int c = 0; c < 2; c++) { const int k = std::min(c, b.ch - 1); o[i * 2 + c] += mixf(b.d[j * b.ch + k], b.d[(j + 1) * b.ch + k], p - j) / 32768.f * g * std::sqrt(.5f * (1 + (c ? pan : -pan))) * 1.3f; } } };
    const auto bed = [&](const Audio::Buf& b, float t0, float t1, float v, float in, float out) { const size_t len = b.d.size() / b.ch; for (size_t i = (size_t)(t0 * SRf); i < std::min(N, (size_t)(t1 * SRf)); i++) { const float x = i / SRf, g = v * sat((x - t0) / in) * sat((t1 - x) / out); const size_t j = (i * 1) % len; for (int c = 0; c < 2; c++) o[i * 2 + c] += b.d[j * b.ch + std::min(c, b.ch - 1)] / 32768.f * g * (.35f + .65f * duck[i]); } };
    bed(A.amb[E89], 0, at(16), .75f, 1.5f, .1f); bed(A.amb[E57], at(16), at(32), .35f, .1f, .2f); bed(A.amb[E77], at(32), at(48), .34f, .1f, .2f); bed(A.wet[0], at(32), at(36), .55f, .05f, .3f); bed(A.wet[1], at(36), at(48), .30f, .2f, .2f); bed(A.amb[E40], at(48), at(60), .6f, .1f, .4f); bed(A.amb[E89], at(76), END * B + 1, .40f, 2, 3);
    fx(at(12) - .1f, S_RAISE, .8f); fx(at(13.4f), S_CHANNEL, .5f); fx(at(14.4f), S_CHANNEL, .5f, 1.1f); fx(at(15.4f), S_WARP, .85f, 1, 0, 1.5f); fx(at(32) - .05f, S_WARP, .45f, 1.25f, 0, .5f); fx(at(32), S_THUNDER, .9f); fx(at(40), S_THUNDER, .5f, .85f, .4f); fx(at(48) - .05f, S_WARP, .40f, 1.25f, 0, .5f); for (int k = 0; k < 8; k++) fx(at(60 + k), S_CHANNEL, .28f, 1 + .03f * k); fx(at(76), S_BOOM, .5f);
    for (size_t i = 0; i < N; i++) { const float t = i / SRf, end = END * B + 1.2f, g = sat((end - t) / 2.5f); for (int c = 0; c < 2; c++) o[i * 2 + c] = std::tanh((o[i * 2 + c] + m[i * 2 + c] / 32768.f * .95f * duck[i]) * 1.05f) * g; }
    o.resize((size_t)((END * B + 1.2f) * SRf) * 2); return saveWav(a[1], toS(o, .92f)) ? 0 : 1;
}
