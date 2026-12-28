// Printed matter: posters and magazine covers. Each piece is drawn large, with letters and shapes of its own time, and then reduced to its texture.
#pragma once
#include "textures.hpp"
#include <algorithm>
#include <cmath>
#include <initializer_list>
#include <string>

extern thread_local bool justText;  // only the words matter now (Read): nothing is drawn

namespace ink {
struct Type { const Font& f; float size, squeeze = 1, slant = 0, turn = 0, track = 0, arc = 0; int align = 1; float fit = 0; };  // slant: how much the top leans right; turn: angle; track: extra space; arc: radius of the baseline (positive: the middle rises); fit: widest it can be, narrowing the letters
struct Coat { vec3 a, b; float grow = 0; vec2 off{0, 0}; int deep = 0; float alpha = 1, hollow = 0; };  // one layer of the letters: a on top, b at the bottom; grow: thicker, in letter heights; off, deep: shifted, or a solid side with that many steps; hollow: only the outline, this thick
void letters(Canvas& c, Type t, float x, float y, const char* s, std::initializer_list<Coat> coats, bool log = true);  // y: baseline
float width(const Type& t, const char* s);

template <class Fn> void over(Canvas& c, float x0, float y0, float x1, float y1, Fn f) {  // f(x, y): color and opacity
    for (int y = std::max(0, (int)y0); y < std::min(c.h, (int)std::ceil(y1)); y++) for (int x = std::max(0, (int)x0); x < std::min(c.w, (int)std::ceil(x1)); x++) { const vec4 q = f(x + .5f, y + .5f); if (q.w > 0) c.put(x, y, {q.x, q.y, q.z}, q.w); }
}
inline vec4 v4(vec3 c, float a = 1) { return {c.x, c.y, c.z, a}; }
std::vector<vec2> smoothLoop(const std::vector<vec2>& p, bool closed = true, int n = 10);  // a curve through the points
void blob(Canvas& c, const std::vector<vec2>& p, vec3 k, float a = 1);
void stroke(Canvas& c, const std::vector<vec2>& p, float w0, float w1, vec3 k, float a = 1);  // a curve that gets thinner or thicker
void ball(Canvas& c, float x, float y, float r, vec3 k, float shine = .8f, vec2 light = {-.45f, -.55f}, float a = 1);  // airbrushed sphere
template <class Fn> void within(Canvas& c, const std::vector<vec2>& shape, Fn draw) {  // what draw(canvas) paints only shows inside the shape
    if (justText) return; Canvas top = c, m(c.w, c.h); float x0 = 1e9f, y0 = 1e9f, x1 = 0, y1 = 0; for (auto& p : shape) x0 = std::min(x0, p.x), y0 = std::min(y0, p.y), x1 = std::max(x1, p.x), y1 = std::max(y1, p.y); const int a = std::max(0, (int)x0 - 1), b = std::max(0, (int)y0 - 1), e = std::min(c.w, (int)x1 + 2), f = std::min(c.h, (int)y1 + 2);
    for (int y = b; y < f; y++) for (int x = a; x < e; x++) m.put(x, y, {0, 0, 0}, 1); m.poly(shape, {1, 1, 1}); draw(top); for (int y = b; y < f; y++) for (int x = a; x < e; x++) if (const int i = (y * c.w + x) * 4, k = m.px[i]; k) for (int q = 0; q < 3; q++) c.px[i + q] = (unsigned char)((c.px[i + q] * (255 - k) + top.px[i + q] * k + 127) / 255);
}
void sky(Canvas& c, float y0, float y1, const std::vector<std::pair<float, vec3>>& stops);
void leaf(Canvas& c, float x, float y, float len, float wd, float ang, float bend, vec3 a, vec3 b);
void paper(Canvas& c, uint32_t seed, float grain, bool folds, vec3 tint = {1, .985f, .94f});
void reduce(const Canvas& big, Canvas& out, int ox = 0, int oy = 0, int w = 0, int h = 0);
}  // namespace ink

bool isPoster(int id); bool isOfficePaper(int id); void paintOfficePaper(Canvas& c, int id);  // calendar.cpp
void paintPoster(Canvas& c, int id);
void paintCovers(Canvas& c, int sheet);  // four covers per texture
