#include "aurora.hpp"
#include <cmath>
#include "font.hpp"
#include "lang.hpp"

namespace {
Stroke arc(float cx, float cy, float rx, float ry, float d0, float d1, int n = 0) { Stroke s; if (!n) n = std::max(4, (int)(std::fabs(d1 - d0) / 15)); for (int i = 0; i <= n; i++) { float a = (d0 + (d1 - d0) * i / n) * PI / 180; s.push_back({cx + rx * std::cos(a), cy + ry * std::sin(a)}); } return s; }
Stroke operator+(Stroke a, const Stroke& b) { a.insert(a.end(), b.begin(), b.end()); return a; }
struct Glyph { std::vector<Stroke> s; float w; };
Glyph glyph(uint32_t u, bool atoms) {
    switch (u) {
        case 'A': return {{{{0, 0}, {.42f, 1}, {.84f, 0}}, {{-.10f, .26f}, {.72f, .26f}}}, .84f};  // travessão baixo que avança para a esquerda
        case 'B': return {{Stroke{{0, 0}, {0, 1}, {.30f, 1}} + arc(.30f, .77f, .24f, .23f, 90, -90) + Stroke{{0, .54f}}, Stroke{{.30f, .54f}} + arc(.34f, .27f, .28f, .27f, 90, -90) + Stroke{{0, 0}}}, .62f};
        case 'C': case 0xC7: { Glyph g{{arc(.5f, .5f, .5f, .5f, 48, 312)}, .86f}; if (u == 0xC7) g.s.push_back({{.52f, 0}, {.58f, -.12f}, {.44f, -.24f}}); return g; }
        case 'D': return {{Stroke{{0, 0}, {0, 1}, {.30f, 1}} + arc(.30f, .5f, .48f, .5f, 90, -90) + Stroke{{0, 0}}}, .78f};
        case 'E': return {{Stroke{{.62f, 1}} + arc(.34f, .66f, .34f, .34f, 90, 180) + arc(.34f, .34f, .34f, .34f, 180, 270) + Stroke{{.62f, 0}}, {{0, .52f}, {.54f, .52f}}}, .62f};  // costas redondas
        case 'F': return {{Stroke{{.62f, 1}} + arc(.34f, .66f, .34f, .34f, 90, 180) + Stroke{{0, 0}}, {{0, .52f}, {.50f, .52f}}}, .58f};
        case 'G': return {{arc(.5f, .5f, .5f, .5f, 48, 360) + Stroke{{.56f, .5f}}}, 1};
        case 'H': return {{{{0, 0}, {0, 1}}, {{.72f, 0}, {.72f, 1}}, {{0, .42f}, {.72f, .42f}}}, .72f};
        case 'I': return {{{{0, 0}, {0, 1}}}, 0};
        case 'J': return {{Stroke{{.46f, 1}, {.46f, .28f}} + arc(.20f, .28f, .26f, .28f, 0, -160)}, .46f};
        case 'K': return {{{{0, 0}, {0, 1}}, {{.62f, 1}, {.05f, .42f}}, {{.22f, .58f}, {.68f, 0}}}, .66f};
        case 'L': return {{Stroke{{0, 1}} + arc(.30f, .30f, .30f, .30f, 180, 270) + Stroke{{.58f, 0}}}, .56f};
        case 'M': return {{{{0, 0}, {.14f, 1}, {.50f, .22f}, {.86f, 1}, {1, 0}}}, 1};
        case 'N': return {{{{0, 0}, {0, 1}, {.72f, 0}, {.72f, 1}}}, .72f};
        case 'O': { Glyph g{{arc(.5f, .5f, .5f, .5f, 0, 360)}, 1}; if (atoms) { for (int k = -1; k <= 1; k += 2) { Stroke e = arc(0, 0, .80f, .25f, 0, 360, 36); for (auto& p : e) { float a = k * .62f, x = p.x * std::cos(a) - p.y * std::sin(a), y = p.x * std::sin(a) + p.y * std::cos(a); p = {.5f + x, .5f + y}; } g.s.push_back(e); } g.s.push_back({{.5f, .5f}, {.501f, .5f}}); } return g; }
        case 'P': return {{Stroke{{0, 0}, {0, 1}, {.34f, 1}} + arc(.34f, .71f, .28f, .29f, 90, -90) + Stroke{{0, .42f}}}, .62f};
        case 'Q': return {{arc(.5f, .5f, .5f, .5f, 0, 360), {{.58f, .30f}, {1.02f, -.08f}}}, 1};
        case 'R': return {{Stroke{{0, 0}, {0, 1}, {.34f, 1}} + arc(.34f, .71f, .28f, .29f, 90, -90) + Stroke{{0, .42f}}, {{.22f, .42f}, {.74f, 0}}}, .72f};
        case 'S': return {{arc(.32f, .74f, .30f, .26f, 40, 270) + arc(.32f, .25f, .31f, .25f, 84, -140)}, .64f};
        case 'T': return {{{{0, 1}, {.80f, 1}}, {{.40f, 1}, {.40f, 0}}}, .80f};
        case 'U': return {{Stroke{{0, 1}} + arc(.37f, .37f, .37f, .37f, 180, 360) + Stroke{{.74f, 1}}}, .74f};
        case 'V': return {{{{0, 1}, {.40f, 0}, {.80f, 1}}}, .80f};
        case 'W': return {{{{0, 1}, {.22f, 0}, {.52f, .80f}, {.82f, 0}, {1.04f, 1}}}, 1.04f};
        case 'X': return {{{{0, 0}, {.72f, 1}}, {{0, 1}, {.72f, 0}}}, .72f};
        case 'Y': return {{{{0, 1}, {.38f, .46f}, {.76f, 1}}, {{.38f, .46f}, {.38f, 0}}}, .76f};
        case 'Z': return {{{{0, 1}, {.70f, 1}, {0, 0}, {.72f, 0}}}, .72f};
        case '0': return {{arc(.35f, .5f, .35f, .5f, 0, 360)}, .70f};
        case '1': return {{{{0, .74f}, {.24f, 1}, {.24f, 0}}}, .26f};
        case '2': return {{arc(.30f, .70f, .30f, .30f, 160, -35) + Stroke{{0, 0}, {.62f, 0}}}, .62f};
        case '3': return {{arc(.28f, .76f, .26f, .24f, 140, -90) + arc(.28f, .27f, .31f, .27f, 85, -145)}, .60f};
        case '4': return {{{{.50f, 0}, {.50f, 1}, {0, .28f}, {.68f, .28f}}}, .68f};
        case '5': return {{Stroke{{.56f, 1}, {.08f, 1}, {.04f, .55f}} + arc(.27f, .32f, .32f, .32f, 125, -140)}, .60f};
        case '6': return {{Stroke{{.50f, 1}, {.12f, .52f}} + arc(.32f, .31f, .31f, .31f, 150, -210)}, .64f};
        case '7': return {{{{0, 1}, {.62f, 1}, {.20f, 0}}}, .60f};
        case '8': return {{arc(.31f, .76f, .25f, .24f, 0, 360), arc(.31f, .27f, .31f, .27f, 0, 360)}, .62f};
        case '9': return {{Stroke{{.14f, 0}, {.52f, .48f}} + arc(.32f, .69f, .31f, .31f, -30, 330)}, .64f};
        case '-': return {{{{0, .45f}, {.34f, .45f}}}, .34f};
        case '.': return {{{{0, 0}, {.001f, 0}}}, 0};
        case 0xB7: return {{{{.1f, .45f}, {.101f, .45f}}}, .2f};
        case ',': return {{{{.04f, 0}, {-.04f, -.16f}}}, .06f};
        default: return {{}, .34f};
    }
}
uint32_t base(uint32_t u, int& acc) {  // acc: 1 agudo, 2 circunflexo, 3 til, 4 grave
    switch (u) { case 0xC1: acc = 1; return 'A'; case 0xC2: acc = 2; return 'A'; case 0xC3: acc = 3; return 'A'; case 0xC0: acc = 4; return 'A'; case 0xC9: acc = 1; return 'E'; case 0xCA: acc = 2; return 'E'; case 0xCD: acc = 1; return 'I'; case 0xD3: acc = 1; return 'O'; case 0xD4: acc = 2; return 'O'; case 0xD5: acc = 3; return 'O'; case 0xDA: acc = 1; return 'U'; default: return u; }
}
}
AuroraText auroraText(const std::string& t, float track, bool atoms) {
    AuroraText o; float x = 0; const char* s = t.c_str(); bool first = true;
    while (uint32_t u = utf8next(s)) {
        int acc = 0; u = base(u, acc); Glyph g = glyph(u, atoms); if (!first) x += track; first = false; if (u == 'I') { x += .02f; } for (auto& k : g.s) { for (auto& p : k) p.x += x; o.s.push_back(std::move(k)); }
        float m = x + g.w / 2, y = 1.20f; if (acc == 1) o.s.push_back({{m - .05f, y - .02f}, {m + .13f, y + .16f}}); else if (acc == 4) o.s.push_back({{m - .13f, y + .16f}, {m + .05f, y - .02f}}); else if (acc == 2) o.s.push_back({{m - .18f, y - .02f}, {m, y + .15f}, {m + .18f, y - .02f}}); else if (acc == 3) o.s.push_back({{m - .24f, y}, {m - .15f, y + .09f}, {m - .05f, y + .08f}, {m + .05f, y + .01f}, {m + .15f, y}, {m + .24f, y + .09f}});
        o.cx.push_back(m); o.g.resize(o.s.size(), (int)o.cx.size() - 1); x += g.w;
    }
    o.w = x; return o;
}
float auroraDraw(Canvas& c, float x, float y, float h, const std::string& t, vec3 col, float wt, int align, float track, float fit) {
    const std::string say = tr(t); AuroraText q = auroraText(say, track); float k = fit > 0 ? std::min(1.f, fit / (q.w * h)) * h : h; x -= q.w * k * (align == 1 ? .5f : align == 2 ? 1.f : 0.f); logText(x + q.w * k / 2, y - h, h, say);
    for (auto& s : q.s) for (size_t i = 0; i + 1 < s.size(); i++) c.line(x + s[i].x * k, y - s[i].y * h, x + s[i + 1].x * k, y - s[i + 1].y * h, wt * h * (s.size() == 2 && s[1].x - s[0].x < .002f && s[1].x > s[0].x ? 1.7f : 1.f), col); return q.w * k;
}
void auroraRing(Canvas& c, float x, float y, float r, float h, const std::string& t, vec3 col, float wt, float a0, float a1) {
    const std::string say = tr(t); AuroraText q = auroraText(say, .30f); logText(x, y - r - h, h, say); float k = (a1 - a0) / q.w; for (auto& s : q.s) for (size_t i = 0; i + 1 < s.size(); i++) { auto P = [&](vec2 p) { float a = a0 + p.x * k, R = r + (p.y - .5f) * (k > 0 ? h : -h); return vec2{x + std::cos(a) * R, y + std::sin(a) * R}; }; int n = std::max(1, (int)(std::fabs(s[i + 1].x - s[i].x) * 5)); for (int j = 0; j < n; j++) { vec2 u = P(mix(s[i], s[i + 1], (float)j / n)), v = P(mix(s[i], s[i + 1], (float)(j + 1) / n)); c.line(u.x, u.y, v.x, v.y, wt * h, col); } }
}
