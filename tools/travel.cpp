// The sound the Crono-Lata makes when it travels in the game (Game::travel plays S_CHANNEL at 1 and S_WARP at .3): the same formulas as src/audio.cpp, raw 32 kHz mono to stdout.
#include <algorithm>
#include <cmath>
#include <cstdint>
#include <cstdio>
#include <vector>
const float PI = 3.14159265f, SRf = 32000;
float sat(float x) { return x < 0 ? 0 : x > 1 ? 1 : x; }
float nrnd(uint32_t& s) { s ^= s << 13; s ^= s >> 17; s ^= s << 5; return (int32_t)s / 2147483648.f; }
struct LP { float z = 0; float operator()(float x, float hz) { float a = 1 - std::exp(-2 * PI * hz / SRf); z += a * (x - z); return z; } };
struct BP { float a = 0, b = 0; float operator()(float x, float hz, float q) { float f = 2 * std::sin(PI * std::min(hz, SRf / 6.5f) / SRf); float h = x - b - q * a; a += f * h; b += f * a; return a; } };  // state filter
float env(float t, float a, float d) { return t < 0 ? 0 : t < a ? t / a : std::exp(-(t - a) / d); }
std::vector<float> channel(float dur, uint32_t s) { using std::sin; BP b, c; LP l; auto g = [=](float t, float, uint32_t& s) mutable { float r = nrnd(s); float g = t < .34f ? 1.f : std::exp(-(t - .34f) * 11); float hum = std::sin(2 * PI * 60 * t) + .5f * std::sin(2 * PI * 120 * t); return b(r, 1200, .4f) * env(t, .001f, .012f) * 3 + (r * .32f + c(r, 4200, .6f) * .4f) * g * (.75f + .25f * std::sin(2 * PI * 31 * t)) + hum * .12f * g + std::tanh(3 * std::sin(2 * PI * 60 * t)) * std::sin(2 * PI * (9 - 7 * t) * t) * sat((t - .34f) * 12) * std::exp(-std::max(0.f, t - .34f) * 5) * .10f + b(r, 900, .4f) * env(t - .35f, .001f, .02f) * 2.4f; }; std::vector<float> o((size_t)(dur * SRf)); for (size_t i = 0; i < o.size(); i++) o[i] = g(i / SRf, 0, s); float p = 0; for (float x : o) p = std::max(p, std::fabs(x)); for (float& x : o) x /= p; return o; }
std::vector<float> warp(float dur, uint32_t s) { using std::sin; BP a, b; LP l; auto g = [=](float t, float, uint32_t& s) mutable { float r = nrnd(s), e = std::exp(-t * 1.9f) * sat(t * 30); float sw = 1800 * std::exp(-t * 2.6f) + 90; return a(r, sw, .22f) * e * 1.6f + std::sin(2 * PI * (42 + 130 * std::exp(-t * 5)) * t) * std::exp(-t * 2.4f) * 1.3f + l(b(r, 5200 * std::exp(-t * 1.1f), .15f), 6000) * e * .5f + std::sin(2 * PI * 523 * t) * env(t - .45f, .3f, .4f) * .10f + std::sin(2 * PI * 784 * t) * env(t - .5f, .3f, .4f) * .08f; }; std::vector<float> o((size_t)(dur * SRf)); for (size_t i = 0; i < o.size(); i++) o[i] = g(i / SRf, 0, s); float p = 0; for (float x : o) p = std::max(p, std::fabs(x)); for (float& x : o) x /= p; return o; }
int main() { auto a = channel(.95f, 293), b = warp(2.f, 310); std::vector<float> o(b.size()); for (size_t i = 0; i < o.size(); i++) o[i] = (i < a.size() ? .6f * a[i] : 0) + .3f * .85f * b[i]; for (float x : o) { int16_t v = (int16_t)(std::clamp(x, -1.f, 1.f) * 32000); fwrite(&v, 2, 1, stdout); } }
