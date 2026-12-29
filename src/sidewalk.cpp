// The sidewalk in front of the station, from past the garden to past the garage, between the fence and the road. Nobody walks on it during play:
// it is seen over the fence, through the gate, in the arrival and in the last scene. The slabs are the same in every era, and so are the ones that crack, sink and go missing.
#include <cmath>
#include "build.hpp"
#include "sidewalk.hpp"

static constexpr float ZI = 33.42f, ZK = 35.05f, ZR = 35.20f, TOP = .10f, LOW = .016f;  // inner edge, kerb, road; height, and height where it is lowered
static constexpr int X0 = -18, X1 = 30, LID = -8, DRAIN = 8;
static const vec2 DIPS[] = {{-2, 2}, {19, 27}};  // lowered to let people in at the gate and cars at the garage, with a slab of ramp on each side

bool paved(float x, float z, float m) { return x > X0 - m && x < X1 + m && z > ZI - m && z < ZR + m; }
static float topAt(float x) { float k = 1; for (const vec2& d : DIPS) k = std::min(k, std::max(std::max(d.x - x, x - d.y), 0.f)); return mixf(LOW, TOP, k); }

void Build::sidewalk() {
    const Rng was = g; g = Rng(4100 + e); const auto dice = [](int k, int n) { return hash21(k * 13 + n * 101, n * 7 + 3); };
    const vec3 stone = n89 ? vec3{.52f, .45f, .36f} : n40 ? vec3{.40f, .43f, .36f} : n77 ? vec3{.52f, .50f, .46f} : fim ? vec3{.80f, .77f, .69f} : vec3{.66f, .63f, .57f}, granite = n89 ? vec3{.50f, .44f, .37f} : n40 ? vec3{.38f, .40f, .35f} : n77 ? vec3{.50f, .49f, .47f} : vec3{.72f, .71f, .68f};
    // One piece of slab: a convex outline seen from above (counterclockwise, x to the right and z down the page), with its edges broken
    const auto piece = [&](const std::vector<vec2>& p, float h) {
        const int n = (int)p.size(); vec2 c; for (auto& q : p) c = c + q * (1.f / n); std::vector<vec3> in, out, foot; for (auto& q : p) { const vec2 d = c - q; const float L = std::max(length(d), .01f), b = std::min(.010f, L * .2f); in.push_back({q.x + d.x / L * b, 0, q.y + d.y / L * b}); out.push_back({q.x, -.007f, q.y}); foot.push_back({q.x, -h, q.y}); }
        const uint32_t a = vert(in[0], {0, 1, 0}); for (int k = 1; k < n; k++) vert(in[k], {0, 1, 0}); for (int k = 1; k + 1 < n; k++) tri(a, a + k, a + k + 1); for (int k = 0; k < n; k++) { const int j = (k + 1) % n; quad(out[k], out[j], in[j], in[k]); quad(foot[k], foot[j], out[j], out[k]); } };
    const auto cut = [](const std::vector<vec2>& p, vec2 o, float a, float gap) {  // the part of p to one side of the line through o
        const vec2 d{std::cos(a), std::sin(a)}; const auto at = [&](vec2 q) { return (q.x - o.x) * d.x + (q.y - o.y) * d.y - gap; }; std::vector<vec2> r; for (size_t k = 0; k < p.size(); k++) { const vec2 A = p[k], B = p[(k + 1) % p.size()]; const float u = at(A), v = at(B); if (u >= 0) r.push_back(A); if ((u >= 0) != (v >= 0)) r.push_back(A + (B - A) * (u / (u - v))); } return r; };
    const int rows = fim ? 1 : 2; const float deep = (ZK - ZI) / rows, H = .18f; const auto frame = [&](float x, float z) { const float a = topAt(x - .5f), b = topAt(x + .5f); return translate({x, (a + b) / 2, z}) * rotZ(std::atan(b - a)); };
    for (int k = X0; k < X1; k++) for (int r = 0; r < rows; r++) {
        const int id = (k - X0) * 2 + r; const float x = k + .5f, z = ZI + deep * (r + .5f), hx = .496f, hz = deep / 2 - .006f; const bool lid = (k == LID && !r) || (k >= -1 && k <= 2) /* whole and level: the slab that holds the iron cover, and those the boots of the arrival walk on */, gone = ruin && !lid && dice(id, 1) < (n40 ? .10f : .13f), broken = !gone && !lid && (n77 ? dice(id, 2) < .16f : ruin && dice(id, 2) < .58f), sunk = !nice && !lid && dice(id, 3) < (n77 ? .20f : .75f);
        if (gone) { mat(n89 ? vec3{.40f, .30f, .20f} : vec3{.20f, .19f, .11f}, M_SOIL, .95f); push(frame(x, z)); box({0, -.10f, 0}, {1.02f, .10f, deep + .02f}, 0); for (int j = 0; j < 5; j++) { mat(stone * g.r(.75f, 1), M_CONCRETE, .9f); rock({g.r(-.4f, .4f), -.045f, g.r(-.32f, .32f)}, vec3{1.3f, .6f, 1} * g.r(.03f, .08f), id * 9 + j, 1); } pop(); continue; }
        const float tint = fim ? g.r(.97f, 1.03f) : n57 ? g.r(.93f, 1.05f) : g.r(.80f, 1.06f), k0 = n77 ? .3f : 1; mat(stone * tint, M_CONCRETE, fim ? .55f : .85f);
        push(frame(x, z)); if (sunk) push(translate({0, -(n77 ? .004f : .012f) * dice(id, 4), 0}) * rotZ((dice(id, 5) - .5f) * .055f * k0) * rotX((dice(id, 6) - .5f) * .060f * k0));
        const std::vector<vec2> whole{{-hx, hz}, {hx, hz}, {hx, -hz}, {-hx, -hz}}; std::vector<std::vector<vec2>> bits{whole}; if (broken) for (int c = 0; c < (n77 ? 1 : 2); c++) { const vec2 o{(dice(id, 7 + c) - .5f) * .55f, (dice(id, 9 + c) - .5f) * .4f}; const float a = dice(id, 11 + c) * PI, gap = n77 ? .0025f : .008f; std::vector<std::vector<vec2>> next; for (auto& p : bits) for (int s1 = 0; s1 < 2; s1++) if (auto q = cut(p, o, a + s1 * PI, gap); q.size() > 2) next.push_back(q); bits = next; }
        for (auto& p : bits) { const bool loose = broken && ruin; if (loose) push(translate({0, g.r(-.022f, .006f), 0}) * rotZ(g.r(-.035f, .035f)) * rotX(g.r(-.035f, .035f))); piece(p, H); if (loose) pop(); }
        if (sunk) pop(); pop(); }
    // Kerb, in blocks of a meter; the one with the drain is hollow
    for (int k = X0; k < X1; k++) {
        const int id = 500 + k - X0; const float x = k + .5f, z = (ZK + ZR) / 2, w = ZR - ZK - .004f; if (ruin && k != DRAIN && (k < -1 || k > 3) && dice(id, 1) < .09f) continue; const bool moved = ruin && k != DRAIN && (k < -1 || k > 3) && dice(id, 2) < .40f; mat(granite * g.r(n57 || fim ? .95f : .82f, 1.05f), M_CONCRETE, .75f);
        push(frame(x, z)); if (moved) push(translate({0, -.014f * dice(id, 3), .035f * dice(id, 4)}) * rotX(.13f * dice(id, 5)) * rotY((dice(id, 6) - .5f) * .05f));
        if (k == DRAIN) { box({0, -.0225f, 0}, {.992f, .045f, w}, .012f); for (int s1 = -1; s1 <= 1; s1 += 2) box({s1 * .42f, -.13f, 0}, {.152f, .172f, w}, .006f); mat({.015f, .015f, .015f}, M_PAINT, .95f); box({0, -.12f, -w / 2 + .004f}, {.70f, .16f, .008f}, 0); } else box({0, -.11f, 0}, {.992f, .22f, w}, .014f);
        if (fim && topAt(x - .5f) == TOP && topAt(x + .5f) == TOP && k != DRAIN) { mat({1, .80f, .50f}, M_PAINT, .3f, 0, 2.2f, 0); box({0, -.040f, w / 2}, {.90f, .012f, .006f}, 0); }  // a line of light for whoever walks along the road at night
        if (moved) pop(); pop(); }
    // Gutter, with the grate of the drain
    for (int k = X0; k < X1; k++) { if (ruin && dice(900 + k - X0, 1) < .22f) continue; mat(stone * g.r(.74f, .86f), M_CONCRETE, .9f); push(translate({k + .5f, -.0245f, ZR + .15f}) * rotX(-.030f)); if (k == DRAIN) { box({-.395f, 0, 0}, {.202f, .03f, .296f}, .003f); box({.395f, 0, 0}, {.202f, .03f, .296f}, .003f); } else box({0, 0, 0}, {.992f, .03f, .296f}, .003f); pop(); }
    { push(translate({DRAIN + .5f, -.014f, ZR + .15f})); mat({.015f, .015f, .015f}, M_PAINT, .95f); box({0, -.012f, 0}, {.60f, .012f, .30f}, 0); mat(ruin ? vec3{.34f, .17f, .09f} : vec3{.16f, .16f, .16f}, M_METAL, ruin ? .9f : .5f, .7f); for (int s1 = -1; s1 <= 1; s1 += 2) { box({0, .003f, s1 * .136f}, {.59f, .018f, .024f}, .002f); box({s1 * .283f, .003f, 0}, {.024f, .018f, .27f}, .002f); } for (int j = 0; j < 9; j++) if (!ruin || j % 4 != 2) box({-.224f + j * .056f, .002f, 0}, {.020f, .016f, .27f}, .002f); pop(); }
    // Iron cover of the water main, let into a slab
    { const float x = LID + .5f, z = ZI + (fim ? .5f : .25f) * (ZK - ZI); push(translate({x, TOP + .001f, z}) * rotY(.4f)); const vec3 iron = ruin ? vec3{.36f, .19f, .10f} : vec3{.19f, .19f, .19f}; mat(iron * .5f, M_METAL, .7f, .6f); cyl({0, -.02f, 0}, {0, .001f, 0}, .292f, .292f, 40); mat(iron, M_METAL, ruin ? .9f : .45f, .7f); torus({0, .001f, 0}, {0, 1, 0}, .285f, .007f, 40, 6); cyl({0, -.02f, 0}, {0, .003f, 0}, .262f, .262f, 40); for (int a = 0; a < 3; a++) torus({0, .003f, 0}, {0, 1, 0}, .07f + a * .068f, .0045f, 32, 5); for (int a = 0; a < 12; a++) { push(rotY(a * PI / 6)); box({.165f, .0035f, 0}, {.15f, .006f, .010f}, 0); pop(); } pop(); }
    if (fim) { g = was; return; }
    // Sand blown against the slabs, and what grows in the joints
    if (n89) for (int k = 0; k < 15; k++) { const float x = g.r(X0 + .5f, X1 - .5f), z = g.f() < .6f ? g.r(ZI - .1f, ZI + .5f) : g.r(ZR - .1f, ZR + .3f), rx = g.r(.6f, 1.7f), rz = g.r(.22f, .50f), h = g.r(.03f, .07f), y = z > ZK ? -.03f : topAt(x) - .012f; if ((x > -2.6f && x < 4.4f) || (z < ZK && topAt(x) != topAt(x + rx)) || (z < ZK && topAt(x) != topAt(x - rx))) continue; mat(vec3{.52f, .39f, .26f} * g.r(.92f, 1.06f), M_SOIL, .95f); skin(28, 6, [&](float u, float s1) { const float a = u * 2 * PI, q = 1 - s1, n = 1 + .14f * std::sin(a * 3 + k); return vec3{x + std::cos(a) * rx * q * n, y + h * (1 - q * q) * (1 - q * q * .3f) - .012f * q, z + std::sin(a) * rz * q * n}; }, true); }
    if (n77 || n40) for (int k = 0; k < (n77 ? 120 : 420); k++) { const bool along = g.f() < .45f; const float x = along ? g.r(X0 + .1f, X1 - .1f) : X0 + 1 + std::floor(g.r(0, X1 - X0 - 1.f)) + g.r(-.01f, .01f), z = along ? (g.f() < .5f ? ZK : g.f() < .5f ? ZI + (ZK - ZI) / 2 : ZI) + g.r(-.01f, .01f) : g.r(ZI, ZK), h = n77 ? g.r(.04f, .12f) : g.r(.10f, .42f); if (n77 && x > -2 && x < 4) continue; grass({x, topAt(x) - .02f, z}, h, n77 ? vec3{.46f, .52f, .26f} : vec3{.46f, .76f, .32f}, n40 && g.f() < .30f ? T_FERN : T_GRASS); }
    g = was;
}
