// Papers of the director's office: the wall calendar of 1957 (picture, page and model) and the diploma in its frame.
#include "prints.hpp"
#include "lang.hpp"
#include "props.hpp"
#include "world.hpp"
using namespace ink;
using namespace pal;

// ---- Handwriting ----
// Capitals of someone in a hurry: a few strokes per letter, each a line through the points, in a box one unit tall.
struct Glyph { char ch; float w; std::vector<std::vector<vec2>> s; };
static const std::vector<Glyph>& scrawl() {
    static const std::vector<Glyph> G = {
        {'1', .30f, {{{.02f, .24f}, {.20f, .02f}, {.17f, 1.02f}}}}, {'7', .52f, {{{.02f, .06f}, {.26f, .03f}, {.50f, .05f}, {.34f, .46f}, {.22f, 1.03f}}, {{.14f, .52f}, {.46f, .47f}}}}, {':', .16f, {{{.06f, .36f}, {.09f, .40f}}, {{.06f, .82f}, {.09f, .86f}}}}, {'!', .20f, {{{.12f, -.08f}, {.07f, .70f}}, {{.05f, .94f}, {.08f, .98f}}}},
        {'I', .16f, {{{.10f, .02f}, {.06f, 1}}}}, {'N', .56f, {{{.04f, 1}, {.08f, .02f}}, {{.08f, .04f}, {.46f, .97f}}, {{.46f, .98f}, {.53f, -.04f}}}}, {'A', .56f, {{{.02f, 1.02f}, {.29f, .0f}}, {{.29f, .0f}, {.54f, 1}}, {{.12f, .64f}, {.48f, .60f}}}}, {'U', .54f, {{{.05f, .02f}, {.04f, .62f}, {.22f, .99f}, {.44f, .70f}, {.50f, .0f}}}},
        {'G', .56f, {{{.50f, .16f}, {.28f, .0f}, {.05f, .46f}, {.24f, .99f}, {.50f, .78f}, {.51f, .56f}}, {{.30f, .57f}, {.56f, .54f}}}}, {'R', .52f, {{{.08f, 1}, {.07f, .04f}}, {{.02f, .10f}, {.36f, .02f}, {.42f, .30f}, {.10f, .52f}}, {{.18f, .50f}, {.50f, 1.02f}}}}, {'C', .50f, {{{.47f, .14f}, {.26f, .0f}, {.04f, .48f}, {.22f, .99f}, {.48f, .84f}}}}, {'O', .56f, {{{.30f, .02f}, {.06f, .34f}, {.12f, .88f}, {.38f, .97f}, {.53f, .52f}, {.40f, .06f}, {.24f, .05f}}}}, {'T', .50f, {{{.0f, .07f}, {.50f, .02f}}, {{.26f, .06f}, {.23f, 1.02f}}}}};
    return G;
}
static const Glyph* glyphOf(uint32_t u) { const char c = u == 0xC7 ? 'C' : u == 0xC3 ? 'A' : (char)u; for (auto& g : scrawl()) if (g.ch == c) return &g; return nullptr; }
static void handWrite(Canvas& c, const char* pt, float x, float y, float h, float wd, vec3 k) {  // x: middle; y: top
    const char* s = tr(pt); float w = 0; for (const char* p = s; const uint32_t u = utf8next(p);) { const Glyph* g = glyphOf(u); w += (g ? g->w + .17f : .36f) * h; } if (logging()) logText(x, y, h, s); if (justText) return; float q = x - w / 2; int n = 0;
    for (const char* p = s; const uint32_t u = utf8next(p); n++) {
        const Glyph* g = glyphOf(u); if (!g) { q += .36f * h; continue; } const float dy = (hash21(n, 3) - .5f) * .12f * h - n * .006f * h, z = h * (.94f + .12f * hash21(n, 5)); const auto draw = [&](const std::vector<vec2>& l) { std::vector<vec2> v; for (auto& a : l) v.push_back({q + a.x * z + (1 - a.y) * .10f * z, y + dy + a.y * z}); const float a = .75f + .5f * hash21(n, (int)v.size()); stroke(c, v, wd * a, wd * (1.7f - a), k, .92f); };
        for (auto& l : g->s) draw(l); if (u == 0xC7) draw({{.24f, 1.0f}, {.30f, 1.12f}, {.16f, 1.24f}}); if (u == 0xC3) draw({{.12f, -.12f}, {.24f, -.22f}, {.34f, -.12f}, {.48f, -.22f}}); q += (g->w + .17f) * h;
    }
}
// Wax pencil: the pressure changes along the line, and the paper shows through where the wax did not catch.
static void crayon(Canvas& c, const std::vector<vec2>& p, float wd, vec3 k, int seed) {
    if (justText) return; const auto q = smoothLoop(p, false, 14); float run = 0; for (size_t i = 0; i + 1 < q.size(); i++) {
        const vec2 e = q[i + 1] - q[i]; const float l = std::max(std::hypot(e.x, e.y), 1e-4f); for (float t = 0; t < l; t += 1.4f, run += 1.4f) {
            const float u = run * .011f + seed, pr = .72f + .28f * std::sin(u * 2.1f) * std::sin(u * .73f + 1); const vec2 o = q[i] + e * (t / l), nn{-e.y / l, e.x / l}; const int m = (int)(run * 7) + seed * 91;
            for (int j = 0; j < 5; j++) { const float r1 = hash21(m, j) * 2 - 1, r2 = hash21(m, j + 9); if (r2 > .62f + .38f * pr) continue; const float off = r1 * wd * .5f * pr; c.circle(o.x + nn.x * off, o.y + nn.y * off, 1.2f + 1.9f * hash21(m, j + 17), k * (.86f + .28f * r2), .62f * pr + .16f); }
        }
    }
}

// ---- The page of May ----
static constexpr int CW = 1120, CH = 1024, TW = 1120, TH = 640;
static void page(Canvas& c) {
    const vec3 P{.945f, .915f, .825f}, K{.115f, .10f, .095f}, R{.70f, .115f, .085f}, G{.56f, .51f, .43f}; c.fill(P);
    const std::string t = tr("MAIO 1957"); const size_t sp = t.find(' '); if (logging()) logText(CW / 2.f, 36, 150, t);
    letters(c, {fontSwash(), 178, 1, 0, 0, .01f, 0, 0}, 52, 170, t.substr(0, sp).c_str(), {{R, R, .006f}}, false); letters(c, {fontRoman(), 126, 1, 0, 0, 0, 0, 2}, CW - 54, 166, t.substr(sp + 1).c_str(), {{K, K, .01f}}, false);
    c.rect(44, 200, CW - 44, 207, K); c.rect(44, 212, CW - 44, 214, K); const float X0 = 44, W = (CW - 88) / 7.f, Y0 = 272, H = 122; const char* wd = tr("DSTQQSS");
    for (int i = 0; i < 7; i++) { const char s[2] = {wd[i], 0}; letters(c, {fontSlab(), 40}, X0 + (i + .5f) * W, 256, s, {{i ? K : R, i ? K : R}}); if (i) c.rect(X0 + i * W - 1, Y0, X0 + i * W + 1, Y0 + 5 * H, G, .55f); } for (int j = 0; j <= 5; j++) c.rect(X0, Y0 + j * H - (j ? 1 : 2), CW - X0, Y0 + j * H + (j ? 1 : 2), j ? G : K, j ? .55f : 1);
    const auto at = [&](int d) { const int k = d + 2; return vec2{X0 + (k % 7 + .5f) * W, Y0 + (k / 7) * H}; }; for (int d = 1; d <= 31; d++) { const vec2 q = at(d); const vec3 k = (d + 2) % 7 ? K : R; letters(c, {fontSlab(), 92, .96f}, q.x, q.y + 92, std::to_string(d).c_str(), {{k, k}}); }
    // The director's own mark: around the day twice, in a hurry, and the pencil ran away at the end
    const vec3 WAX{.80f, .10f, .07f}; const vec2 q = at(SAFE_CODE[0]) + vec2{0, 60}; std::vector<vec2> l; for (int i = 0; i <= 26; i++) { const float a = -2.5f + i * .50f, r = 1 + .10f * std::sin(i * 1.7f) + (i > 23 ? (i - 23) * .12f : 0) - (i < 13 ? .06f : 0); l.push_back({q.x + 4 + std::cos(a) * 76 * r, q.y + std::sin(a) * 60 * r}); } crayon(c, l, 11, WAX, 3);
    handWrite(c, "17: INAUGURAÇÃO!!", CW / 2.f - 20, 922, 68, 9, WAX); crayon(c, {{250, 1006}, {520, 1000}, {830, 1010}}, 8, WAX, 11); paper(c, 57, .06f, false);
}
// The picture above it, with the name of the shop that gave the calendar away.
static void picture(Canvas& c) {
    const vec3 CRM{.95f, .90f, .76f}, INK{.12f, .10f, .09f}; const float B = 540; c.fill(CRM);
    if (!justText) {
        sky(c, 0, B, {{0, {.16f, .42f, .52f}}, {.45f, {.55f, .72f, .66f}}, {.75f, {.97f, .82f, .50f}}, {1, {.98f, .66f, .34f}}}); c.rays(700, 372, 18, 900, {1, .93f, .70f}, .17f, .2f); ball(c, 700, 366, 62, {1, .86f, .42f}, .2f);
        const auto ridge = [&](float y, float a, float f, float ph, vec3 k0, vec3 k1) { std::vector<vec2> p{{-10, B}}; for (int i = 0; i <= 80; i++) { const float x = i * 14.f; p.push_back({x, y - a * (.55f * std::sin(x * f + ph) + .30f * std::sin(x * f * 2.3f + ph * 2) + .15f * std::sin(x * f * 5.1f + ph * 3))}); } p.push_back({CW + 10.f, B}); blob(c, p, k0); within(c, p, [&](Canvas& t) { over(t, 0, y - a, CW, B, [&](float, float yy) { return v4(k1, smooth(y - a, B, yy)); }); }); };
        ridge(330, 74, .0060f, .6f, {.36f, .52f, .58f}, {.62f, .66f, .58f}); ridge(396, 60, .0078f, 2.4f, {.20f, .40f, .40f}, {.40f, .54f, .42f}); ridge(462, 38, .0052f, 4.2f, {.13f, .30f, .20f}, {.24f, .42f, .20f});
        { const std::vector<vec2> road{{520, B}, {560, 508}, {505, 486}, {545, 470}, {556, 470}, {528, 487}, {640, 512}, {700, B}}; blob(c, road, {.90f, .78f, .58f}); }  // the road up to the station
        for (int i = 0; i < 30; i++) { const float x = i < 15 ? -10 + i * 31.f + 16 * hash21(i, 3) : 740 + (i - 15) * 27.f + 14 * hash21(i, 4), h = 74 + 58 * hash21(i, 5), y = B - 4 + 10 * hash21(i, 6); const vec3 k = vec3{.07f, .19f, .13f} * (1 + .7f * hash21(i, 7)); for (int j = 0; j < 4; j++) { const float w = h * (.13f + .065f * j), yy = y - h * (1 - .22f * j); c.poly({{x, yy - h * .10f}, {x + w, yy + h * .26f}, {x - w, yy + h * .26f}}, k * (1 + .10f * j)); } c.rect(x - 3, y - h * .10f, x + 3, y + 6, {.20f, .12f, .07f}); }
        { const float x = 588, y = 494; c.rect(x - 30, y - 17, x + 26, y, {.74f, .17f, .11f}, 1, 6); c.rect(x - 20, y - 30, x + 14, y - 14, {.74f, .17f, .11f}, 1, 7); c.rect(x - 15, y - 26, x - 4, y - 16, {.80f, .90f, .88f}, 1, 2); c.rect(x, y - 26, x + 10, y - 16, {.80f, .90f, .88f}, 1, 2); c.circle(x - 17, y, 7, INK); c.circle(x + 14, y, 7, INK); c.circle(x - 17, y, 3, CRM); c.circle(x + 14, y, 3, CRM); }
    }
    c.rect(0, B, CW, B + 5, INK); letters(c, {fontSlab(), 56, .92f, 0, 0, .04f, 0, 1, 1040}, CW / 2.f, B + 56, "ARMAZÉM DA SERRA", {{{.66f, .12f, .09f}, {.66f, .12f, .09f}}}); letters(c, {fontRoman(), 29}, CW / 2.f, B + 88, "ferragens · sementes · gasolina", {{INK, INK}}); paper(c, 91, .06f, false);
}
// ---- The diploma: engraved border, swash capitals and two signatures. The seal and the ribbon are modelled on top of it ----
static constexpr int DW = 1280, DH = 960;
static void diploma(Canvas& c) {
    const vec3 P{.935f, .895f, .775f}, K{.13f, .11f, .12f}, B{.12f, .22f, .34f}, G{.62f, .44f, .14f}; c.fill(P);
    if (!justText) {  // engraving: bundles of waves between two rules, crossing at the corners in rosettes
        const auto wave = [&](float x0, float y0, float x1, float y1) { const vec2 d{x1 - x0, y1 - y0}; const float L = std::hypot(d.x, d.y); const vec2 u{d.x / L, d.y / L}, n{-u.y, u.x}; const float turns = std::round(L / 58); for (int k = 0; k < 10; k++) { vec2 o{}; for (float t = 0; t <= L; t += 3) { const float a = t / L * turns * 2 * PI, w = 17 * std::sin(a + k * PI / 5) * (.62f + .38f * std::cos(a * 2)); const vec2 q{x0 + u.x * t + n.x * w, y0 + u.y * t + n.y * w}; if (t > 0) c.line(o.x, o.y, q.x, q.y, 1.5f, k % 2 ? B : G, .62f); o = q; } } };
        const float A = 58, X = DW - A, Y = DH - A; wave(A + 44, A, X - 44, A); wave(A + 44, Y, X - 44, Y); wave(A, A + 44, A, Y - 44); wave(X, A + 44, X, Y - 44);
        for (float x : {A, X}) for (float y : {A, Y}) { for (int k = 0; k < 18; k++) { const float a = k * PI / 9; vec2 o{}; for (int i = 0; i <= 40; i++) { const float t = i * PI / 20; const vec2 e{22 + 20 * std::cos(t), 11 * std::sin(t)}, q{x + e.x * std::cos(a) - e.y * std::sin(a), y + e.x * std::sin(a) + e.y * std::cos(a)}; if (i) c.line(o.x, o.y, q.x, q.y, 1.4f, k % 2 ? B : G, .75f); o = q; } } c.circle(x, y, 7, G); }
        c.frame(26, 26, DW - 26, DH - 26, 4, B); c.frame(92, 92, DW - 92, DH - 92, 3, B); c.frame(101, 101, DW - 101, DH - 101, 1.5f, G);
        for (int k = 0; k < 24; k++) { const float a = k * PI / 12; c.line(DW / 2 + std::cos(a) * 44, 520 + std::sin(a) * 44, DW / 2 + std::cos(a) * 250, 520 + std::sin(a) * 250, 2, G, .10f); } for (int k = 0; k < 3; k++) { const float a = k * PI / 3; vec2 o{}; for (int i = 0; i <= 80; i++) { const float t = i * PI / 40; const vec2 e{230 * std::cos(t), 78 * std::sin(t)}, q{DW / 2 + e.x * std::cos(a) - e.y * std::sin(a), 520 + e.x * std::sin(a) + e.y * std::cos(a)}; if (i) c.line(o.x, o.y, q.x, q.y, 6, B, .085f); o = q; } }  // watermark: the atom
    }
    const float M = DW / 2.f; letters(c, {fontSwash(), 122, 1, 0, 0, .01f, 0, 1, 980}, M, 226, "Universidade Whitcombe", {{B, B, .004f}}); letters(c, {fontRoman(), 34}, M, 292, "por recomendação do corpo docente, confere a", {{K, K}}); letters(c, {fontSwash(), 112, 1, 0, 0, 0, 0, 1, 940}, M, 414, "Ambrose Fairfax", {{K, K, .004f}});
    if (!justText) { c.line(250, 448, DW - 250, 448, 2.5f, G); c.poly({{M - 12, 448}, {M, 439}, {M + 12, 448}, {M, 457}}, G); }
    letters(c, {fontRoman(), 34}, M, 502, "o grau de", {{K, K}}); letters(c, {fontRoman(), 70, 1, 0, 0, .04f, 0, 1, 960}, M, 580, "DOUTOR", {{B, B, .008f}}); letters(c, {fontRoman(), 46}, M, 642, "em física aplicada", {{K, K, .004f}}); letters(c, {fontRoman(), 34}, M, 706, "com distinção e um discurso de duas horas", {{K, K}}); for (int k = -1; k <= 1; k += 2) letters(c, {fontRoman(), 62}, M + k * 104, 812, k < 0 ? "19" : "49", {{K, K}}, false);  // the seal goes between the two halves of the year
    if (!justText) for (int s = 0; s < 2; s++) { const float x = s ? 860 : 200, w = 230; c.line(x, 838, x + w, 838, 2, K, .8f); std::vector<vec2> v; for (int i = 0; i < 22; i++) v.push_back({x + 12 + i * 9.6f + 7 * hash21(i, 41 + s), 822 - 30 * hash21(i, 43 + s) * (i % 2 ? 1.f : .15f) * (1 - i * .028f)}); stroke(c, smoothLoop(v, false, 8), 3.4f, 1.6f, s ? K : B, .9f); }
    paper(c, 49, .05f, false);
}
bool isOfficePaper(int id) { return id == T_CALENDAR || id == T_CALTOP || id == T_DIPLOMA; }
void paintOfficePaper(Canvas& out, int id) {
    const float W = id == T_DIPLOMA ? DW : CW, H = id == T_DIPLOMA ? DH : id == T_CALENDAR ? CH : TH; Canvas c(justText ? 1 : (int)W, justText ? 1 : (int)H); std::vector<Spot> v; { TextLog log; if (id == T_CALENDAR) page(c); else if (id == T_DIPLOMA) diploma(c); else picture(c); v = log.v; } for (auto& s : v) logText(s.x / W * 512, s.y / H * 512, s.size / H * 512, s.s); reduce(c, out);
}

// ---- The model: cardboard on a nail, the picture, and the block of months under a metal strip ----
void Props::wallCalendar(vec3 p, vec3 n) {
    push(onWall(p, n) * rotZ(-.012f) * scale({1.12f, 1.12f, 1.12f})); mat({.66f, .55f, .38f}, M_PAINT, .9f, 0, 0, .3f); box({0, 0, .004f}, {.500f, .800f, .006f}, .001f); mat({1, 1, 1}, M_DECAL, .55f, 0, 0, .12f); decal({0, .236f, .0078f}, {0, 0, 1}, {0, 1, 0}, .478f, .273f, T_CALTOP);
    const float X = .230f, Y1 = .072f, Y0 = -.350f; for (int i = 0; i < 7; i++) { mat(vec3{.93f, .90f, .80f} * (.86f + .10f * hash21(i, 2)), M_PAINT, .9f, 0, 0, .1f); const float s = 6 - i; push(translate({.0030f * (hash21(i, 4) - .5f), (Y0 + Y1) / 2 - .0011f * s, .0082f + i * .0017f}) * rotZ(.006f * (hash21(i, 6) - .5f))); box({0, 0, 0}, {2 * X + .001f * s, Y1 - Y0, .0011f}, 0); pop(); }  // June to December, still waiting
    // The page of May: it curls away from the block at the bottom, more on the right, where people grab it
    mat({1, 1, 1}, M_DECAL, .75f, 0, 0, .10f); const int N = 14; const float L = T_CALENDAR * 2.f; const auto P = [&](int i, int j) { const float u = (float)i / N, v = (float)j / N, k = std::max(0.f, u * .55f + v - 1.02f), b = v * v * v; return vec3{mixf(-X, X, u) - k * k * .05f, mixf(Y1, Y0, v) + k * k * .075f, .0208f + b * .0045f + k * k * .150f}; };
    for (int i = 0; i < N; i++) for (int j = 0; j < N; j++) quad(P(i, j + 1), P(i + 1, j + 1), P(i + 1, j), P(i, j), {L + (float)i / N, (float)j / N}, {L + (i + 1.f) / N, (j + 1.f) / N});
    signs.push_back({xpoint(T, {0, (Y0 + Y1) / 2, .024f}), normalize(xdir(T, {0, 0, 1})), xdir(T, {X, 0, 0}), xdir(T, {0, (Y1 - Y0) / 2, 0}), T_CALENDAR, {0, 0}, {1, 1}});
    mat({.90f, .86f, .76f}, M_PAINT, .95f); for (int i = 0; i < 46; i++) { const float x = mixf(-X + .004f, X - .004f, i / 45.f), h = .004f + .013f * hash21(i, 8) * hash21(i / 3, 9); box({x, Y1 - .004f - h / 2, .0222f + .0010f * hash21(i, 10)}, {.0105f, h, .0016f}, 0); }  // what is left of January to April
    steel(); box({0, Y1 + .006f, .0245f}, {2 * X + .012f, .021f, .0050f}, .0015f); for (int k = -1; k <= 1; k += 2) sphere({k * .17f, Y1 + .006f, .0270f}, {.0055f, .0055f, .0030f}, 8);
    mat(brass, M_BRASS, .35f, 1); torus({0, .384f, .0078f}, {0, 0, 1}, .0085f, .0022f, 16, 6); steel(); cyl({0, .387f, -.01f}, {0, .387f, .020f}, .0028f, .0028f, 8); cyl({0, .387f, .020f}, {0, .387f, .0235f}, .0068f, .0068f, 12); pop();
}
// ---- The diploma in its frame: a mitred walnut moulding with a gilt lip, a bevelled mat, the wax seal over the ribbon, and a brass lamp above. glow: the lamp is lit ----
void Props::framedDiploma(vec3 p, vec3 n, float tilt, float glow, float wear) {
    push(onWall(p, n) * rotZ(tilt)); const float W = .74f, H = .575f, w = .600f, h = .450f;
    const auto ring = [&](float w0, float h0, std::initializer_list<vec2> pr) { const vec2* a = pr.begin(); for (size_t i = 0; i + 1 < pr.size(); i++) for (int k = 0; k < 4; k++) { const auto C = [&](int q, vec2 o) { q &= 3; return vec3{(q == 1 || q == 2 ? 1 : -1) * (w0 / 2 + o.x), (q < 2 ? 1 : -1) * (h0 / 2 + o.x), o.y}; }; quad(C(k, a[i]), C(k + 1, a[i]), C(k + 1, a[i + 1]), C(k, a[i + 1])); } };  // x: outwards from the opening; y: away from the wall
    mat(darkwood * .8f, M_WOOD, .7f, 0, 0, wear); box({0, 0, .010f}, {W + .06f, H + .06f, .016f}, 0);
    mat(brass, M_BRASS, .30f, 1, 0, wear); ring(W, H, {{0, .020f}, {0, .036f}, {.002f, .0385f}, {.005f, .0395f}, {.008f, .0385f}, {.010f, .036f}, {.010f, .030f}});
    mat(darkwood, M_WOOD, .30f, 0, 0, wear); ring(W, H, {{.010f, .030f}, {.014f, .0285f}, {.020f, .0300f}, {.026f, .0355f}, {.031f, .0430f}, {.037f, .0485f}, {.044f, .0505f}, {.051f, .0490f}, {.056f, .0440f}, {.058f, .0370f}, {.058f, .0f}});
    mat({.20f, .31f, .27f}, M_PAINT, .92f, 0, 0, wear); ring(w + .016f, h + .016f, {{0, .0225f}, {.0621f, .0225f}}); mat({.93f, .90f, .80f}, M_PAINT, .85f); ring(w, h, {{0, .0190f}, {.008f, .0225f}}); mat(brass, M_BRASS, .35f, 1); ring(w + .036f, h + .036f, {{0, .0228f}, {.0016f, .0228f}});
    mat({1, 1, 1}, M_DECAL, .32f, 0, 0, wear * .5f); decal({0, 0, .0192f}, {0, 0, 1}, {0, 1, 0}, w, h, T_DIPLOMA);
    // The seal, on the engraved border, between the two signatures
    const vec3 S{0, -.144f, .0195f}; mat({.52f, .07f, .06f}, M_FABRIC, .75f, 0, 0, wear); for (int k = -1; k <= 1; k += 2) { push(translate(S + vec3{k * .010f, -.026f, .0006f + .0004f * k}) * rotZ(k * .26f)); box({0, 0, 0}, {.017f, .052f, .0010f}, 0); pop(); }
    mat({.60f, .08f, .06f}, M_PAINT, .28f, 0, 0, 0); for (int i = 0; i < 14; i++) { const float a = i * PI / 7; sphere(S + vec3{std::cos(a) * .0215f, std::sin(a) * .0215f, .0016f}, {.0058f, .0055f, .0022f}, 8); } cyl(S, S + vec3{0, 0, .0036f}, .0225f, .0205f, 28); torus(S + vec3{0, 0, .0036f}, {0, 0, 1}, .0150f, .0010f, 28, 6);
    for (int k = 0; k < 5; k++) { const float a = PI / 2 + k * 2 * PI / 5; cyl(S + vec3{0, 0, .0036f}, S + vec3{std::cos(a) * .0115f, std::sin(a) * .0115f, .0036f}, .0022f, .0007f, 8); }
    // Picture lamp: an arm behind the frame and half a tube of brass, open below
    mat(brass, M_BRASS, .26f, 1, 0, wear); const float y = H / 2 + .058f; for (int k = -1; k <= 1; k += 2) { tube({{k * .05f, y - .02f, .004f}, {k * .05f, y + .045f, .020f}, {k * .05f, y + .078f, .062f}, {k * .05f, y + .070f, .112f}}, .0042f, 8); }
    const vec3 L{0, y + .056f, .118f}; const float R0 = .024f, X = .150f; for (int q = 0; q < 2; q++) skin(12, 1, [&](float u, float v) { const float a = -.15f * PI + u * 1.15f * PI, r = q ? R0 - .0016f : R0; return vec3{(v - .5f) * 2 * X, L.y + std::sin(a) * r, L.z + std::cos(a) * r}; }, q == 1);
    for (int k = -1; k <= 1; k += 2) { sphere(L + vec3{k * X, .003f, 0}, {.0035f, R0, R0}, 14); } mat({1, .86f, .62f}, M_PAINT, .3f, 0, glow, 0); cyl(L + vec3{-X * .86f, .004f, 0}, L + vec3{X * .86f, .004f, 0}, .0085f, .0085f, 12); pop();
}
