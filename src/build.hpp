// Builder of an era: the rooms in world.cpp, the furniture and clutter in rooms.cpp.
#pragma once
#include <set>
#include "aurora.hpp"
#include "props.hpp"
#include "story.hpp"
#include "world.hpp"
using namespace pal;

struct Open { float a0, a1, y0, y1; bool raw = false; };
struct Style { Mat low, high, trim; float dado; };

struct Build : Props {
    uint32_t archGone = 0;  // greenhouse arches that fell
    EraWorld& o; Era e; const State& s; bool n57, n77, n89, n40, fim, ruin, nice; float dmg;
    Build(EraWorld& O, Era E, const State& S) : o(O), e(E), s(S), n57(E == E57), n77(E == E77), n89(E == E89), n40(E == E40), fim(E == EFIM), ruin(E == E89 || E == E40), nice(E == E57 || E == EFIM), dmg(E == E89 ? .34f : E == E40 ? .42f : 0) { g = Rng(100 + E); if (ruin) fill = n89 ? .07f : .24f; }

    void col(vec3 a, vec3 b) { AABB x; x.grow(a); x.grow(b); o.col.push_back(x); }
    void colC(vec3 c, vec3 sz) { col(c - sz * .5f, c + sz * .5f); }
    // Round object, with its base at c: the disc stops the player, and three boxes that fit inside it serve the aim and the flashlight.
    void colR(vec3 c, float r, float h) { o.rounds.push_back({{c.x, c.z}, r, c.y, c.y + h}); for (vec2 k : {vec2{.68f, .68f}, vec2{.41f, .87f}, vec2{.87f, .41f}}) colC(c + vec3{0, h / 2, 0}, {k.x * r * 2, h, k.y * r * 2}); }
    // What stands on the floor stops the player: the model and its collision always go together, wherever it is put. `body` measures the triangles drawn since the index n.
    void body(size_t n); template <class F> void placed(F draw) { const size_t n = i.size(); draw(); body(n); }
    int wear() const { return n40 ? 3 : n89 ? 2 : 0; }
    // Furniture in the ruins: `draw` makes it whole, and here it leans over a broken foot (one end of the width w goes down by `lean`, more in 2240) and fades
    template <class F> void slump(vec3 p, float yaw, float w, float lean, F draw) {
        if (!ruin) { draw(); return; } const size_t n = v.size(); const float a = (n40 ? 1.8f : 1.f) * lean / w, k = hash21((int)(p.x * 7), (int)(p.z * 7)) < .5f ? 1.f : -1.f;
        push(translate(p) * rotY(yaw) * translate({-k * w / 2, 0, 0}) * rotZ(-k * a) * rotX(a * .4f) * translate({k * w / 2, 0, 0}) * rotY(-yaw) * translate(p * -1.f)); draw(); pop(); fade(n, wear());
    }
    void sofa(vec3 p, float yaw, float w, vec3 c) { if (ruin) sofaRuin(p, yaw, w, c, wear()); else Props::sofa(p, yaw, w, c); }
    void bench(vec3 p, float yaw, vec3 c) { if (ruin) benchRuin(p, yaw, c, wear()); else Props::bench(p, yaw, c); }
    void sideboard(vec3 p, float yaw, float w, bool bar) { if (ruin) sideboardRuin(p, yaw, w, wear()); else Props::sideboard(p, yaw, w, bar); }
    void shelf(vec3 p, float yaw, float w, float h, bool messy, int kind) { slump(p, yaw, w, 0, [&] { Props::shelf(p, yaw, w, h, messy, kind); }); }
    void loungeTable(vec3 p, float yaw, int mags) { slump(p, yaw, 1.0f, .07f, [&] { Props::loungeTable(p, yaw, mags); }); }
    void seatRow(vec3 p, float yaw, int n, vec3 c) { slump(p, yaw, 1.6f, .10f, [&] { Props::seatRow(p, yaw, n, c); }); }
    void floorLamp(vec3 p, vec3 c, float em) { slump(p, .6f, .32f, .05f, [&] { Props::floorLamp(p, c, em); }); }
    void coatRack(vec3 p, float yaw, int style, bool doctor) { slump(p, yaw, .5f, .04f, [&] { Props::coatRack(p, yaw, style, doctor); }); }
    void waterCooler(vec3 p, float yaw, bool dry) { slump(p, yaw, .36f, .015f, [&] { Props::waterCooler(p, yaw, dry); }); }
    void vending(vec3 p, float yaw, float em) { slump(p, yaw, .9f, .035f, [&] { Props::vending(p, yaw, em); }); }
    void filing(vec3 p, float yaw, int n, vec3 c, int open = -1) { slump(p, yaw, .46f, .008f, [&] { Props::filing(p, yaw, n, c, open); }); }
    void cart(vec3 p, float yaw, int kind) { slump(p, yaw, .7f, .025f, [&] { Props::cart(p, yaw, kind); }); }
    void stool(vec3 p, vec3 c) { placed([&] { if (ruin) stoolRuin(p, c, wear()); else Props::stool(p, c); }); }
    void chair(vec3 p, float yaw, vec3 c, bool fallen = false) { placed([&] { Props::chair(p, yaw, c, fallen); }); }
    void trashCan(vec3 p, vec3 c, bool lying) { placed([&] { Props::trashCan(p, c, lying); }); }
    void mopBucket(vec3 p, float yaw) { placed([&] { Props::mopBucket(p, yaw); }); }
    void suitcase(vec3 p, float yaw, vec3 c) { placed([&] { Props::suitcase(p, yaw, c); }); }
    void plantPot(vec3 p, float k, int leaf, vec3 c, bool dead) { placed([&] { Props::plantPot(p, k, leaf, c, dead, wear()); }); }
    void potStack(vec3 p, int n) { placed([&] { if (ruin) potStackRuin(p, n, wear()); else Props::potStack(p, n); }); }
    void wateringCan(vec3 p, float yaw, vec3 c) { placed([&] { const size_t n = v.size(); if (ruin) push(translate(p + vec3{0, .105f, 0}) * rotY(yaw + .8f) * rotX(1.45f) * rotY(-yaw) * translate(p * -1.f)); Props::wateringCan(p, yaw, c); if (ruin) { pop(); fade(n, wear()); } }); }
    void toolbox(vec3 p, float yaw, vec3 c, bool open) { placed([&] { Props::toolbox(p, yaw, c, open); }); }
    void boxes(vec3 p, float yaw, int n, uint32_t seed) { placed([&] { Props::boxes(p, yaw, n, seed); }); }
    void paintCans(vec3 p, int n) { placed([&] { Props::paintCans(p, n); }); }
    void skeleton(const mat4& pose) { placed([&] { Props::skeleton(pose); }); }
    void rubble(vec3 c, vec3 e, int n, float s0, float s1, vec3 k);  // the edge of the heap can be climbed, its middle cannot
    void act(Act a, int arg, vec3 c, vec3 sz, const std::string& l) { AABB x; x.grow(c - sz * .5f); x.grow(c + sz * .5f); o.acts.push_back({a, arg, x, l}); }
    void look(int id, vec3 c, vec3 sz, const std::string& l = "Examinar") { act(A_LOOK, id, c, sz, l); }
    void light(vec3 p, float r, vec3 c, int anim, vec3 lo, vec3 hi, bool shadow = true) { Light l; l.pos = p; l.radius = r; l.color = c; l.anim = anim; l.lo = lo; l.hi = hi; l.shadow = shadow; o.lights.push_back(l); }
    void emit(EmitType t, vec3 p, vec3 ext, float rate, vec3 c = {1, 1, 1}) { o.emits.push_back({t, p, ext, rate, c}); }
    void station(int id, vec3 c, vec3 n, vec3 up, float w, float h, float dist = 0) { o.stations.push_back({id, c, normalize(n), up, w, h, dist > 0 ? dist : h * 1.35f}); }

    Style sHall() { return {mk(teal, M_CONCRETE, fim ? .30f : .45f), mk(fim ? vec3{.93f, .92f, .87f} : cream, M_CONCRETE, .6f), mk({.75f, .73f, .68f}, M_METAL, .3f, 1), 1.25f}; }
    Style sLab() { return {mk({.86f, .92f, .88f}, M_TILE, .25f), mk(mint, M_CONCRETE, .6f), mk({.75f, .73f, .68f}, M_METAL, .3f, 1), 1.7f}; }
    Style sDir() { return {mk(wood, M_WOOD, .35f), mk({.42f, .47f, .32f}, M_CONCRETE, .7f), mk(darkwood, M_WOOD, .4f), 1.15f}; }
    Style sOfi() { return {mk({.78f, .45f, .16f}, M_CONCRETE, .6f), mk({.62f, .62f, .57f}, M_CONCRETE, .8f), mk(dark, M_PAINT, .5f), 1.0f}; }
    Style sCore() { return {mk({.40f, .44f, .44f}, M_CONCRETE, .7f), mk({.58f, .59f, .56f}, M_CONCRETE, .8f), mk(mustard, M_PAINTMETAL, .5f), 1.4f}; }
    Style sExt() { return {mk({.30f, .52f, .50f}, M_CONCRETE, .7f), mk({.88f, .84f, .72f}, M_CONCRETE, .75f), mk({.70f, .24f, .16f}, M_CONCRETE, .7f), .9f}; }

    void slideTrack(vec3 p, float yaw); void rollBox(vec3 p, float yaw, float w);
    void wall(int ax, float c, float a0, float a1, float h, std::vector<Open> op, const Style& neg, const Style& pos, float amt = 1, bool collide = true) {
        std::set<float> cuts{a0, a1}; for (auto& q : op) { cuts.insert(q.a0); cuts.insert(q.a1); }
        std::vector<float> base(cuts.begin(), cuts.end()); float D = dmg * amt; if (D > 0) for (float a = a0 + .3f; a < a1; a += .3f) cuts.insert(a); std::vector<float> k(cuts.begin(), cuts.end());
        auto P = [&](float a, float y, float z) { return ax == 0 ? vec3{a, y, c + z} : vec3{c + z, y, a}; }; const float T = .15f;
        auto ranges = [&](float u, float v, float H) { std::vector<vec2> r{{0, H}}; float mid = (u + v) / 2; for (auto& q : op) if (mid > q.a0 && mid < q.a1) { std::vector<vec2> r2; for (auto t : r) { if (q.y0 > t.x + .01f) r2.push_back({t.x, std::min(q.y0, t.y)}); if (q.y1 < t.y - .01f) r2.push_back({std::max(q.y1, t.x), t.y}); } r = r2; } return r; };
        if (collide) for (size_t i = 0; i + 1 < base.size(); i++) for (auto r : ranges(base[i], base[i + 1], 12)) { col(P(base[i], r.x, -T), P(base[i + 1], r.y, T)); o.walls.push_back(o.col.back()); }
        for (size_t i = 0; i + 1 < k.size(); i++) {
            float u = k[i], v = k[i + 1], mid = (u + v) / 2, H = h; if (v - u < .001f) continue;
            if (D > 0) { float n = vnoise(mid * .45f + c * 1.7f, ax * 9.1f + 3) * .7f + vnoise(mid * 1.9f, c + ax * 5) * .3f; H = h * (1 - D * smooth(.42f, .78f, n)); if (H < h - .05f) H -= hash21((int)(mid * 10), (int)(c * 7)) * .22f; }
            for (auto r : ranges(u, v, H)) for (int sd = 0; sd < 2; sd++) {
                const Style& st = sd ? pos : neg; float z0 = sd ? 0 : -T, z1 = sd ? T : 0; float d = clampf(st.dado, r.x, r.y);
                if (d > r.x + .001f) { m = st.low; boxLH(P(u, r.x, z0), P(v, d, z1)); } if (r.y > d + .001f) { m = st.high; boxLH(P(u, d, z0), P(v, r.y, z1)); }
                if (st.dado > r.x && st.dado < r.y) { m = st.trim; float zt0 = sd ? T : -T - .018f, zt1 = sd ? T + .018f : -T; boxLH(P(u, st.dado - .03f, zt0), P(v, st.dado + .03f, zt1)); } if (r.x == 0) { m = st.trim; float zt0 = sd ? T : -T - .014f, zt1 = sd ? T + .014f : -T; boxLH(P(u, 0, zt0), P(v, .10f, zt1)); }
            }
            if (D > 0 && H < h - .3f && g.f() < .35f) rebar(P(mid, H, 0), 2, .7f);
        }
        for (auto& q : op) if (q.y0 == 0 && !q.raw) { mat({.55f, .56f, .53f}, M_PAINTMETAL, .45f); float w = .09f, t = T + .035f; boxLH(P(q.a0 - w, 0, -t), P(q.a0 + .015f, q.y1 + w, t)); boxLH(P(q.a1 - .015f, 0, -t), P(q.a1 + w, q.y1 + w, t)); boxLH(P(q.a0, q.y1 - .015f, -t), P(q.a1, q.y1 + w, t)); }
    }
    void window(int ax, float c, float a0, float a1, float y0, float y1, int nx, int ny) {
        auto P = [&](float a, float y, float z) { return ax == 0 ? vec3{a, y, c + z} : vec3{c + z, y, a}; }; Mat fr = mk({.80f, .80f, .74f}, M_PAINTMETAL, .4f); m = fr; float t = .05f;
        for (int i = 0; i <= nx; i++) { float a = mixf(a0, a1, (float)i / nx); boxLH(P(a - .03f, y0, -t), P(a + .03f, y1, t)); } for (int j = 0; j <= ny; j++) { float y = mixf(y0, y1, (float)j / ny); boxLH(P(a0, y - .03f, -t), P(a1, y + .03f, t)); }
        boxLH(P(a0 - .06f, y0 - .07f, -.22f), P(a1 + .06f, y0 - .02f, .22f)); for (int i = 0; i < nx; i++) for (int j = 0; j < ny; j++) { if (ruin && g.f() < .72f) { if (g.f() < .6f) { mat({.75f, .9f, .88f}, M_GLASS, .2f); float A0 = mixf(a0, a1, (float)i / nx) + .03f, A1 = mixf(a0, a1, (i + 1.f) / nx) - .03f, Y = mixf(y0, y1, (float)j / ny); vec3 q0 = P(A0, Y, 0), q1 = P(A1, Y, 0), q2 = P(mixf(A0, A1, g.f()), Y + g.r(.1f, .4f) * (y1 - y0) / ny, 0); quad(q0, q1, q2, q2); } continue; } mat({.78f, .92f, .90f}, M_GLASS, .10f); quad(P(mixf(a0, a1, (float)i / nx), mixf(y0, y1, (float)j / ny), 0), P(mixf(a0, a1, (i + 1.f) / nx), mixf(y0, y1, (float)j / ny), 0), P(mixf(a0, a1, (i + 1.f) / nx), mixf(y0, y1, (j + 1.f) / ny), 0), P(mixf(a0, a1, (float)i / nx), mixf(y0, y1, (j + 1.f) / ny), 0)); }
        if (a1 - a0 > 0) col(P(a0, y0, -.1f), P(a1, y1, .1f));
    }
    void shedWindow(int ax, float c, float a0, float a1, float y0, float y1);  // small panes in thin iron (src/shed.cpp)
    template <class F> void roof(float x0, float x1, float z0, float z1, float y, vec3 under, F hole) {
        for (float z = z0; z < z1 - .01f; z += .5f) { float run = x0; bool open = false; for (float x = x0; x <= x1 + .01f; x += .5f) { bool h = x >= x1 - .01f || hole(x + .25f, z + .25f); if (!h && !open) { run = x; open = true; } if (h && open) { open = false; mat(under, M_CONCRETE, .8f); boxLH({run, y, z}, {x, y + .09f, std::min(z + .5f, z1)}); mat({.42f, .38f, .34f}, M_ROCK, .9f); boxLH({run, y + .09f, z}, {x, y + .22f, std::min(z + .5f, z1)}); }
                if (ruin && !h && x > x0 + .5f && x < x1 - 1 && z > z0 + .5f && z < z1 - 1 && (hole(x + .75f, z + .25f) || hole(x - .25f, z + .25f)) && g.f() < .16f) { mat({.42f, .39f, .35f}, M_ROCK, .95f); slab({x + .25f, y + g.r(-.04f, .06f), z + .25f}, {g.r(.7f, 1.1f), .15f, g.r(.7f, 1.1f)}, rotX(g.r(-.4f, .4f)) * rotZ(g.r(-.4f, .4f)), g.next()); rebar({x + .25f, y - .35f, z + .25f}, 2, .6f); } } }
    }
    void floor(float x0, float x1, float z0, float z1, vec3 c, MatId id, float rough) { mat(c, id, rough); quad({x0, 0, z1}, {x1, 0, z1}, {x1, 0, z0}, {x0, 0, z0}); }
    void beam(vec3 a, vec3 b, float h = .22f) { mat(fim ? vec3{.84f, .82f, .75f} : vec3{.38f, .42f, .40f}, M_PAINTMETAL, .5f); vec3 c = (a + b) * .5f, d = b - a; bool X = std::fabs(d.x) > std::fabs(d.z); float L = length(d); box(c, X ? vec3{L, h, .03f} : vec3{.03f, h, L}, 0); box(c + vec3{0, h / 2, 0}, X ? vec3{L, .025f, .14f} : vec3{.14f, .025f, L}, 0); box(c - vec3{0, h / 2, 0}, X ? vec3{L, .025f, .14f} : vec3{.14f, .025f, L}, 0); }
    void poster(vec3 c, vec3 n, float w, int layer, float wearK = .8f, bool ask = true) {
        mat({1, 1, 1}, M_DECAL, .55f, 0, 0, nice ? wearK * .3f : wearK); decal(c + n * .012f, n, {0, 1, 0}, w, w * 1.18f, layer); if (!ask) return; bool X = std::fabs(n.z) > .5f;
        look(layer == T_P_ATOMO ? K_P_ATOMO : layer == T_P_AMANHA ? K_P_AMANHA : layer == T_P_SEGURA ? K_P_SEGURA : layer == T_P_HORA ? K_P_HORA : layer == T_P_AREIA ? K_P_AREIA : layer == T_P_FESTA ? K_P_FESTA : K_P_SODA, c + n * .04f, X ? vec3{w, w * 1.18f, .1f} : vec3{.1f, w * 1.18f, w}, "Examinar cartaz");
    }
    void signAt(vec3 c, vec3 n, float w, int layer);  // room sign, in the material of the place
    void letters(const std::string& t, float h, vec3 face, vec3 glow, float emis, uint32_t lost = 0, float track = .24f, bool atoms = false);  // boxed sign with neon, in the local xy plane, centered; lost: one bit per letter that fell
    void medal(vec3 c, vec3 n, float r, vec3 up = {0, 1, 0}) { vec3 x = normalize(cross(up, n)); mat({.13f, .30f, .30f}, M_PAINTMETAL, .5f); cyl(c, c + n * .05f, r * .985f, r * .985f, 40); mat(ruin ? vec3{.45f, .30f, .20f} : vec3{.85f, .68f, .32f}, M_BRASS, .3f, 1); torus(c + n * .045f, n, r, r * .035f, 44, 8); mat(vec3{1, 1, 1} * (ruin ? .72f : 1.f), M_DECAL, .4f, 0, 0, ruin ? 1.f : .5f); decal(c + n * .054f, n, up, r * 2, r * 2, T_EMBLEM); (void)x; }  // the lobby emblem, as a medallion
    void note(int id, vec3 p, vec3 n, vec3 up, const std::string& l) { mat(vec3{.42f, .28f, .16f}, M_WOOD, .6f, 0, 0, .4f); vec3 r = normalize(cross(up, n)); push(basis(r, cross(n, r), n, p)); box({0, 0, .006f}, {.25f, .33f, .012f}, .004f); chrome(); box({0, .15f, .018f}, {.10f, .035f, .02f}, .006f); pop(); mat({1, 1, 1}, M_DECAL, .8f, 0, 0, .25f); decal(p + n * .0145f - cross(n, r) * .012f, n, up, .21f, .27f, T_PAPER); vec3 q = p + n * .05f; act(A_NOTE, id, q, {.42f, .42f, .42f}, l); }
    // Finishing and clutter of the rooms (rooms.cpp).
    void archive();  // papers, tapes, films and puzzle devices (src/archive.cpp)
    void powerLine(); void redPipe(); bool keep(int id, float p = .6f) const; void solid(vec3 p, float yaw, vec3 sz); void gag(int id, vec3 c, vec3 sz, const std::string& l); void toy(int t, int dead, vec3 c, vec3 sz, const std::string& l); bool stands(int ax, float c, float a0, float a1, float y, float h, float amt) const; bool roofed(float x, float z) const; void warn(vec3 p, vec3 n, float w, int k);
    void board(float k = 1); void solidRing(vec3 c, float yaw, float len, float wid, float h); void grille2(vec3 a, vec3 b, float h, float step, float lost); void gatehouse(); void lobby(); void garage(); void carShow(); void dress(); void screenWall(vec3 a, vec3 b, int id); void screenGate(float x0, float x1, float z, int sign); void controlled(); void blinds(float x, float n, float z0, float z1, float y0, float y1, int id); void dressHall(); void dressLab(); void dressCore(); void dressOfi(); void dressEst(); void dressDir();
    void future(); void skyline(); void glowCounter(vec3 c, vec3 n, float k0, const std::string& t);
    void ground(); void sidewalk(); void garden(); void canopyRuin(); void exterior(); void furnish(); void hall(); void lab(); void core(); void diretoria(); void siren(vec3 l, vec3 mount, float r, vec3 c, vec3 lo, vec3 hi); void bedPlant(vec3 p); void breach(std::vector<Open>* cut); void wallpaper(int ax, float c, float n, float a0, float a1, float y0, float y1, float tile, const std::vector<Open>& op); void oficina(); void estufa();
};
