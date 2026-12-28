// Plants of the garden and the landscape.
#include "props.hpp"
using namespace pal;

void Props::leafCard(vec3 o, vec3 ex, vec3 ey, int layer, vec3 sn) {
    float L = layer * 2.f; uint32_t a = vert(o, sn, {L, 1}), b = vert(o + ex, sn, {L + 1, 1}), c = vert(o + ex + ey, sn, {L + 1, 0}), d = vert(o + ey, sn, {L, 0}); quadv(a, b, c, d);
}
void Props::blade(vec3 p, vec3 d, float len, float w, float droop, vec3 c0, vec3 c1, float fold) {
    static const float W[4] = {.62f, 1, .74f, .03f}; vec3 s = std::fabs(d.y) > .98f ? vec3{1, 0, 0} : normalize(cross(d, vec3{0, 1, 0})); uint32_t pr = 0;
    for (int i = 0; i < 4; i++) {
        float t = i / 3.f, k = w * W[i]; vec3 n = normalize(cross(s, d)); mat(mix(c0, c1, t), M_PAINT, .55f, 0, 0, .4f); uint32_t a = vert(p - s * k, normalize(n - s * .5f), {0, t}); vert(p - n * (k * fold), n, {.5f, t}); vert(p + s * k, normalize(n + s * .5f), {1, t});
        if (i) { quadv(pr, pr + 1, a + 1, a); quadv(pr + 1, pr + 2, a + 2, a + 1); } pr = a; p += d * (len / 3); d = normalize(d - vec3{0, droop, 0});
    }
}
void Props::rosette(vec3 p, float s, int n, vec3 c0, vec3 c1, vec3 heart, float wide) {
    for (int k = 0; k < n; k++) { float a = k * 2.39996f, t = (float)k / n, el = mixf(1.25f, .28f, t); vec3 d{std::cos(a) * std::cos(el), std::sin(el), std::sin(a) * std::cos(el)}; float q = g.r(.88f, 1.1f); blade(p + vec3{d.x, 0, d.z} * (s * .05f), d, s * mixf(.62f, 1, t) * q, s * .062f * wide, wide > 1.3f ? .08f : .30f, c0 * q, c1 * q, .35f); }
    for (int k = 0; k < 5; k++) { float a = k * 1.2566f; blade(p + vec3{0, s * .10f, 0}, normalize(vec3{std::cos(a) * .5f, 1, std::sin(a) * .5f}), s * .34f, s * .04f, .05f, heart, heart); }
}
void Props::heliconia(vec3 p, float h, int n, vec3 c, bool flower) {
    for (int k = 0; k < n; k++) { float a = k * 2.39996f + p.x, t = (float)k / n; vec3 o{std::cos(a), 0, std::sin(a)}, b = p + o * (.05f + .16f * t), d = normalize(o * (.18f + .4f * t) + vec3{0, 1, 0}); float L = h * g.r(.8f, 1.05f); mat(c * .75f, M_PAINT, .6f, 0, 0, .3f); vec3 e = b + d * (L * .42f); cyl(b, e, .018f, .011f, 5, false); vec3 cc = c * g.r(.72f, 1.02f); blade(e, d, L * .72f, h * .085f, .22f, cc * .8f, cc * vec3{1.1f, 1.08f, .9f}, .22f); }
    if (flower) for (int k = 0; k < 2; k++) { float a = p.z + k * 2.4f; vec3 d = normalize(vec3{std::cos(a) * .4f, 1, std::sin(a) * .4f}), q = p; mat(c * .7f, M_PAINT, .6f, 0, 0, .3f); cyl(q, q + d * (h * .66f), .012f, .009f, 5, false); q = q + d * (h * .52f); vec3 s = normalize(cross(d, vec3{0, 0, 1})); for (int j = 0; j < 6; j++) blade(q + d * (j * .05f), normalize(d * .55f + s * (j % 2 ? 1.f : -1.f)), .17f - j * .015f, .026f, -.25f, {.88f, .16f, .10f}, {.96f, .74f, .18f}, .5f); }
}
void Props::bloom(vec3 p, vec3 n, float r, vec3 petal, vec3 core) {
    vec3 x = normalize(cross(n, std::fabs(n.x) < .8f ? vec3{1, 0, 0} : vec3{0, 0, 1})), y = cross(n, x); vec3 pc = petal * g.r(.84f, 1.08f); float a0 = g.f() * 2; for (int k = 0; k < 6; k++) { float a = a0 + k * 1.0472f; auto at = [&](float b, float q, float h) { return p + (x * std::cos(b) + y * std::sin(b)) * (r * q) + n * (r * h); }; mat(pc * .72f, M_PAINT, .7f, 0, 0, .2f); uint32_t i0 = vert(p, n, {0, 0}); mat(pc, M_PAINT, .7f, 0, 0, .2f); uint32_t i1 = vert(at(a - .42f, .72f, .16f), n, {0, 0}), i2 = vert(at(a, 1, .24f), n, {0, 0}), i3 = vert(at(a + .42f, .72f, .16f), n, {0, 0}); quadv(i0, i1, i2, i3); }
    mat(core, M_PAINT, .7f, 0, 0, .2f); uint32_t c = vert(p + n * (r * .3f), n, {0, 0}); uint32_t f = 0; for (int k = 0; k < 5; k++) { float a = k * 1.2566f; uint32_t i = vert(p + (x * std::cos(a) + y * std::sin(a)) * (r * .28f) + n * (r * .14f), n, {0, 0}); if (!k) f = i; } for (int k = 0; k < 5; k++) tri(c, f + k, f + (k + 1) % 5);
}
void Props::palm(vec3 p, float h, float r, uint32_t seed, vec3 leaf, int state) {
    Rng q(seed); vec3 bark = state == 2 ? vec3{.40f, .34f, .27f} : vec3{.62f, .58f, .50f}; mat(bark, M_BARK, .9f, 0, 0, state ? 1.f : .4f); lathe(p, {{r * 1.75f, -.05f}, {r * 1.35f, .25f}, {r * 1.08f, h * .22f}, {r * 1.16f, h * .5f}, {r * .9f, h * .84f}, {r * .8f, h}, {0, h + .02f}}, 14); mat(bark * .72f, M_BARK, .95f); for (int k = 1; k < 9; k++) torus(p + vec3{0, h * k / 9.f, 0}, {0, 1, 0}, r * (k < 7 ? 1.12f : .9f), .010f, 14, 4);
    vec3 t = p + vec3{0, h, 0}; if (state == 2) { for (int k = 0; k < 3; k++) { float a = q.r(0, 6.28f); vec3 d{std::cos(a), 0, std::sin(a)}; mat({.46f, .35f, .20f}, M_LEAF, .8f, 0, 0, 0); vec3 ex = normalize(d * .28f - vec3{0, 1, 0}) * 1.9f; leafCard(t - ex * .06f, ex, normalize(cross(cross(ex, d), ex)) * 1.4f, T_PALM, normalize(d + vec3{0, .4f, 0})); } return; }
    mat(leaf * vec3{.95f, 1.0f, .8f}, M_PAINT, .45f, 0, 0, .3f); lathe(t, {{r * .84f, 0}, {r * .95f, .15f}, {r * .62f, .85f}, {r * .25f, 1.15f}, {0, 1.2f}}, 14); t.y += .98f; int n = state ? 12 : 18; float S = 3.0f + r * 2; for (int k = 0; k < n; k++) { float a = k * 2.39996f, u = (float)k / n, el = mixf(.72f, state ? -1.25f : -.95f, std::pow(u, .8f)) + q.r(-.08f, .08f); vec3 d{std::cos(a), 0, std::sin(a)}, up{0, 1, 0}, sd = cross(d, up), ex = d * std::cos(el) + up * std::sin(el), ey = up * std::cos(el) - d * std::sin(el); vec3 c = (state && u > .6f ? vec3{.62f, .48f, .24f} : leaf) * q.r(.76f, 1.06f); float s = S * q.r(.88f, 1.06f); for (int j = -1; j <= 1; j += 2) { vec3 e2 = ey * .72f + sd * (.70f * j); mat(c, M_LEAF, .7f, 0, 0, 0); leafCard(t - (ex + e2) * (s * .06f), ex * s, e2 * s, T_PALM, normalize(up + d * .35f + sd * (.3f * j))); } }
}
void Props::araucaria(vec3 p, float h, uint32_t seed, vec3 leaf, bool dead) {  // the mountain pine: straight trunk and cup-shaped crown
    Rng q(seed); mat({.30f, .23f, .18f}, M_BARK, .95f); cyl(p, p + vec3{0, h, 0}, h * .024f, h * .012f, 9, false); int tiers = 5; for (int j = 0; j < tiers; j++) { float t = (float)j / (tiers - 1), y = h * mixf(.62f, .985f, t), L = h * mixf(.20f, .26f, std::sin(t * 2.4f)) * (dead ? .7f : 1); int n = dead ? 4 : 8; for (int k = 0; k < n; k++) { float a = (k + (j % 2) * .5f) * 2 * PI / n + q.r(-.15f, .15f); vec3 d{std::cos(a), 0, std::sin(a)}, b = p + vec3{0, y, 0}, m1 = b + d * (L * .7f) + vec3{0, -L * .06f, 0}, e = b + d * L + vec3{0, L * .20f, 0}; mat({.28f, .22f, .17f}, M_BARK, .95f); cyl(b, m1, h * .0055f, h * .004f, 4, false); cyl(m1, e, h * .004f, h * .002f, 4, false); if (dead) continue; vec3 c = leaf * q.r(.72f, 1.08f); for (int i = 0; i < 3; i++) { vec3 o = i ? q.dir() * (h * .022f) : vec3{0, 0, 0}; mat(c, M_LEAF, .8f, 0, 0, 0); leafQuad(e + o + vec3{0, h * .012f, 0}, normalize(vec3{q.r(-.5f, .5f), 1, q.r(-.5f, .5f)}), h * q.r(.10f, .14f), q.r(0, 6), T_LEAF, normalize(d * .5f + vec3{0, 1, 0})); } } }
}
void Props::farTree(vec3 p, float h, vec3 leaf, int n, Rng& q) {
    mat({.26f, .20f, .15f}, M_BARK, .95f); cyl(p, p + vec3{0, h * .5f, 0}, h * .022f, h * .012f, 4, false); vec3 c = p + vec3{0, h * .56f, 0}; for (int k = 0; k < n; k++) { vec3 d = q.dir(); d.y = std::fabs(d.y) * .8f - .1f; vec3 o = d * vec3{h * .27f, h * .32f, h * .27f}; mat(leaf * (.74f + .34f * sat(d.y + .3f)) * q.r(.85f, 1.1f), M_LEAF, .8f, 0, 0, 0); leafQuad(c + o, normalize(d + vec3{q.r(-.5f, .5f), q.r(-.1f, .6f), q.r(-.5f, .5f)}), h * q.r(.36f, .52f), q.r(0, 6), T_LEAF, normalize(d + vec3{0, .55f, 0})); }
}
void Props::snag(vec3 p, float h, Rng& q, float lean) {
    mat({.24f, .18f, .13f}, M_BARK, .95f); vec3 d = normalize(vec3{q.r(-lean, lean), 1, q.r(-lean, lean)}); cyl(p, p + d * h, h * .032f, h * .008f, 5, false); for (int k = 0; k < 4; k++) { float t = q.r(.35f, .85f); vec3 b = p + d * (h * t), e = b + normalize(q.dir() + vec3{0, .5f, 0}) * (h * .3f * (1.1f - t)); cyl(b, e, h * .011f, h * .003f, 4, false); }
}
void Props::hedge(vec3 a, vec3 b, float w, float h, vec3 leaf, float wild, bool dead) {
    vec3 d = b - a; float L = length(d); d = d / L; vec3 s = cross(d, {0, 1, 0}); if (dead) { int n = (int)(L * 5); for (int k = 0; k < n; k++) { vec3 p = a + d * (g.f() * L) + s * g.r(-w / 2, w / 2), u = normalize(vec3{g.r(-.5f, .5f), 1, g.r(-.5f, .5f)}); mat({.32f, .24f, .16f}, M_BARK, .95f); cyl(p, p + u * g.r(.2f, h), .010f, .003f, 4, false); } return; }
    if (wild < .9f) { push(translate((a + b) * .5f) * rotY(std::atan2(-d.z, d.x))); mat(leaf * .34f, M_SOIL, .95f); box({0, h * .46f, 0}, {L, h * .90f, w * .86f}, .05f); pop(); }
    float area = L * (2 * h + w); int n = (int)(area * (wild > .9f ? 15 : 27)); for (int k = 0; k < n; k++) { float x = g.f() * L, u = g.f() * (2 * h + w), bulge = 1 + wild * (vnoise(x * .9f + a.x, a.z) - .4f) * .9f; vec3 nr, o; if (u < h) { nr = s; o = s * (w / 2 * bulge) + vec3{0, u * bulge, 0}; } else if (u < h + w) { nr = {0, 1, 0}; o = s * (w / 2 - (u - h)) + vec3{0, h * bulge, 0}; } else { nr = s * -1.f; o = s * (-w / 2 * bulge) + vec3{0, (u - h - w) * bulge, 0}; } mat(leaf * g.r(.66f, 1.12f) * (.72f + .35f * o.y / h), M_LEAF, .75f, 0, 0, 0); leafQuad(a + d * x + o, normalize(nr + g.dir() * (.35f + wild * .5f)), g.r(.24f, .36f) * (1 + wild * .7f), g.r(0, 6), T_LEAF, normalize(nr + vec3{0, .35f, 0})); }
}
void Props::topiary(vec3 p, float r, int balls, vec3 leaf, bool dead) {
    mat({.84f, .82f, .75f}, M_CONCRETE, .7f); lathe(p, {{.0f, .0f}, {.15f, 0}, {.17f, .04f}, {.12f, .08f}, {.24f, .36f}, {.27f, .37f}, {.27f, .42f}, {.22f, .42f}, {.20f, .36f}, {0, .36f}}, 20, false); mat({.23f, .15f, .10f}, M_SOIL, .95f); disc(p + vec3{0, .37f, 0}, {0, 1, 0}, .21f, 16); mat({.34f, .25f, .17f}, M_BARK, .9f); float top = .42f + r + (balls > 1 ? r * 2.1f : 0); cyl(p + vec3{0, .36f, 0}, p + vec3{0, top, 0}, .024f, .018f, 7, false);
    if (dead) { for (int k = 0; k < 9; k++) cyl(p + vec3{0, top * .8f, 0}, p + vec3{0, top * .8f, 0} + normalize(g.dir() + vec3{0, .6f, 0}) * r, .008f, .002f, 4, false); return; } for (int j = 0; j < balls; j++) { float R = j ? r * .66f : r; vec3 c = p + vec3{0, .46f + r + (j ? r + R * 1.05f : 0), 0}; mat(leaf * .34f, M_SOIL, .95f); sphere(c, vec3{1, 1, 1} * (R * .88f), 14); int n = (int)(R * R * 1300); for (int k = 0; k < n; k++) { vec3 d = g.dir(); mat(leaf * g.r(.68f, 1.12f) * (.80f + .25f * d.y), M_LEAF, .75f, 0, 0, 0); leafQuad(c + d * R, normalize(d + g.dir() * .3f), g.r(.13f, .19f), g.r(0, 6), T_LEAF, d); } }
}
void Props::lilyPad(vec3 p, float r, vec3 c) { float a0 = g.f() * 6; mat(c * g.r(.8f, 1.1f), M_PAINT, .35f, 0, 0, .2f); const float h = .026f;  /* flat, and then the rim curls up in a quarter circle */ skin(40, 9, [&](float u, float w) { const float a = a0 + u * 6.0f, t = std::max(0.f, w * 9 - 2) / 7 * PI / 2, k = w * 9 < 2 ? (r - h) * w * 4.5f : r - h + h * std::sin(t), y = h * (1 - std::cos(t)); return p + vec3{std::cos(a) * k, y, std::sin(a) * k}; }, false); }
void Props::sundial(vec3 p) {
    push(translate(p)); mat({.76f, .73f, .66f}, M_CONCRETE, .75f); lathe({0, 0, 0}, {{.24f, 0}, {.24f, .07f}, {.13f, .12f}, {.10f, .40f}, {.13f, .68f}, {.25f, .74f}, {.25f, .80f}, {0, .80f}}, 24, false); mat(brass, M_BRASS, .35f, 1); cyl({0, .80f, 0}, {0, .812f, 0}, .21f, .21f, 28); for (int k = 0; k < 12; k++) { float a = k * PI / 6; push(rotY(a)); box({0, .815f, .175f}, {k % 3 ? .008f : .016f, .006f, .045f}, 0); pop(); } quad({-.004f, .812f, .10f}, {-.004f, .812f, -.13f}, {-.004f, .99f, -.13f}, {-.004f, .812f, .10f}); quad({.004f, .812f, -.13f}, {.004f, .812f, .10f}, {.004f, .812f, .10f}, {.004f, .99f, -.13f}); pop();
}
void Props::powerPole(vec3 p, float yaw, float lean) {
    push(translate(p) * rotY(yaw) * rotX(lean)); mat({.36f, .27f, .20f}, M_WOOD, .85f); cyl({0, -.3f, 0}, {0, 7.9f, 0}, .15f, .10f, 10); box({0, 7.35f, 0}, {.11f, .13f, 2.1f}, .01f); box({0, 6.6f, 0}, {.10f, .11f, 1.2f}, .01f); steel(); for (int k = -1; k <= 1; k += 2) cyl({.05f, 6.85f, 0}, {.05f, 7.32f, k * .6f}, .014f, .014f, 5, false); mat({.62f, .74f, .72f}, M_PAINT, .15f); for (int k = -1; k <= 1; k++) lathe({0, 7.42f, k * .8f}, {{.02f, 0}, {.06f, .04f}, {.05f, .10f}, {.065f, .13f}, {.03f, .20f}, {0, .20f}}, 10, false); mat({.45f, .47f, .46f}, M_PAINTMETAL, .5f); if (std::fabs(std::fmod(p.x, 46.f)) < 12) { cyl({.28f, 5.4f, 0}, {.28f, 6.2f, 0}, .22f, .22f, 14); } pop();
}

// ---------------------------------------------------------------- Jasper's seedlings
void Props::fern(vec3 p, float len, int n, vec3 c, bool dead) {  // arching fronds, with leaflets on both sides
    for (int k = 0; k < n; k++) {
        const float a = k * 2.39996f + g.r(-.2f, .2f), t = (k + .5f) / n, L = len * g.r(.78f, 1.08f) * mixf(.75f, 1, t); vec3 o{std::cos(a), 0, std::sin(a)}, d = normalize(o * mixf(.25f, .95f, t) + vec3{0, 1, 0}), q = p + o * (len * .03f); const vec3 cc = c * g.r(.72f, 1.1f); const int N = 9;
        for (int i = 0; i < N; i++) {
            const float u = (i + .5f) / N, st = L / N; vec3 e = q + d * st, s = normalize(cross(d, vec3{0, 1, 0} + o * .01f)), up = normalize(cross(s, d)); mat(cc * .55f, M_PAINT, .7f, 0, 0, .3f); cyl(q, e, .0035f * (1.3f - u) * (len / .5f + .4f), .003f * (1.2f - u) * (len / .5f + .4f), 4, false);
            const float w = L * (dead ? .10f : .26f) * std::sin(PI * std::pow(1 - u * .94f, .75f)); for (int sd = -1; sd <= 1; sd += 2) for (int h = 0; h < 2; h++) blade(mix(q, e, h * .5f), normalize(s * (float)sd + d * .35f - up * (dead ? .7f : .12f)), w, st * .30f, dead ? .35f : .12f, cc * .8f, cc * vec3{1.12f, 1.1f, .9f}, .2f);
            q = e; d = normalize(d - vec3{0, (dead ? .30f : .17f) * (.5f + u), 0}); }
    }
}
void Props::manaca(vec3 p, float h, int leaves, int flowers, bool dead) {  // manacá-da-serra: white, pink and purple flowers on the same branch
    const Mat bark = mk({.34f, .26f, .20f}, M_BARK, .95f); std::vector<vec3> tips; m = bark; const vec3 fork = p + vec3{.02f, .30f, .01f} * h; tube({p, p + vec3{-.01f, .15f, .01f} * h, fork}, .018f * h + .004f, 8);
    for (int k = 0; k < 7; k++) { const float a = k * 2.39996f; const vec3 o{std::cos(a), 0, std::sin(a)}, e = fork + (o * g.r(.20f, .34f) + vec3{0, g.r(.34f, .64f), 0}) * h; m = bark; tube({fork, mix(fork, e, .5f) + vec3{0, .05f * h, 0}, e}, .008f * h + .002f, 6); tips.push_back(e); tips.push_back(mix(fork, e, .62f) + g.dir() * (.05f * h)); }
    if (dead) { for (auto& e : tips) { m = bark; cyl(e, e + g.dir() * (.12f * h), .004f * h + .001f, .001f, 4, false); } return; }
    for (int i = 0; i < leaves; i++) { const vec3 d = g.dir(), q = tips[i % tips.size()] + d * (h * g.r(.03f, .17f)); const vec3 c = vec3{.33f, .56f, .22f} * g.r(.7f, 1.25f); blade(q, normalize(d + vec3{0, .15f, 0}), h * g.r(.07f, .11f) + .02f, h * .017f + .005f, .12f, c * .8f, c, .25f); }
    static const vec3 PET[3] = {{.95f, .92f, .95f}, {.93f, .45f, .72f}, {.50f, .18f, .62f}}; for (int i = 0; i < flowers; i++) { vec3 d = g.dir(); d.y = std::fabs(d.y) * .8f + .1f; d = normalize(d); bloom(tips[(i * 5) % tips.size()] + d * (h * g.r(.15f, .22f)), d, h * .032f + .012f, PET[i % 3], {.95f, .85f, .55f}); }
}
void Props::dumbcane(vec3 p, float h, int n, float leaf) {  // dumb cane: thick stem, broad leaf with a pale center
    const vec3 stem{.38f, .55f, .24f}, edge{.22f, .50f, .18f}, core{.90f, .94f, .62f}; mat(stem, M_PAINT, .6f, 0, 0, .3f); const vec3 top = p + vec3{.03f, .72f, .02f} * h; tube({p, p + vec3{-.02f, .36f, .01f} * h, top}, .016f * h + .006f, 10); for (int i = 1; i < 7; i++) torus(mix(p, top, i / 7.5f), {0, 1, 0}, .016f * h + .0065f, .0016f + .001f * h, 12, 5);
    for (int k = 0; k < n; k++) { const float t = (k + .5f) / n, a = k * 2.39996f; const vec3 o{std::cos(a), 0, std::sin(a)}, b = mix(p, top, mixf(.35f, 1, t)); vec3 d = normalize(o * mixf(1, .35f, t) + vec3{0, mixf(.45f, 1.1f, t), 0}), e = b + d * (leaf * .42f); mat(stem * 1.1f, M_PAINT, .6f, 0, 0, .3f); cyl(b, e, .005f + .006f * h, .004f + .003f * h, 6, false); const float L = leaf * g.r(.85f, 1.1f), q = g.r(.85f, 1.12f); d = normalize(d - vec3{0, .15f, 0}); const vec3 s = normalize(cross(d, vec3{0, 1, 0})), up = normalize(cross(s, d));
        blade(e, d, L, L * .235f, .20f, edge * q, edge * (q * 1.25f), .22f); blade(e + up * (L * .010f) + d * (L * .05f), d, L * .86f, L * .115f, .20f, core * q, core * q, .22f); }
}
void Props::ipe(vec3 p, float h, int flowers, bool dead) {  // yellow ipê: when it blooms it loses its leaves and only the yellow is left
    const Mat bark = dead ? mk({.22f, .17f, .13f}, M_BARK, .95f) : mk({.40f, .32f, .25f}, M_BARK, .9f); std::vector<vec3> tips; m = bark; const vec3 fork = p + vec3{.02f, .42f, .01f} * h; tube({p - vec3{0, .02f, 0}, p + vec3{-.02f, .20f, .01f} * h, fork}, .020f * h + .005f, 8);
    for (int k = 0; k < 7; k++) { const float a = k * 2.39996f; const vec3 o{std::cos(a), 0, std::sin(a)}, e = fork + (o * g.r(.14f, .30f) + vec3{0, g.r(.22f, .52f), 0}) * h; m = bark; tube({fork, mix(fork, e, .5f) + vec3{0, .04f * h, 0}, e}, .009f * h + .002f, 6); tips.push_back(e); tips.push_back(mix(fork, e, .66f) + g.dir() * (.05f * h)); }
    if (dead) { for (auto& e : tips) { m = bark; cyl(e, e + g.dir() * (.10f * h), .005f * h + .001f, .001f, 4, false); } return; }
    for (int i = 0; i < flowers; i++) { mat(vec3{1, 1, 1} * g.r(.85f, 1.1f), M_LEAF, .7f, 0, 0, 0); const vec3 d = g.dir(); leafQuad(tips[i % tips.size()] + d * (h * g.r(.02f, .12f)), normalize(d + vec3{0, .3f, 0}), h * .12f + .05f, g.r(0, 6), T_IPE, normalize(d + vec3{0, .6f, 0})); }
}
void Props::potted(int kind, int stage) {
    const vec3 o{0, 0, 0}; const bool dead = stage == 1, old = stage == 2;
    if (kind == MU_FERN) { if (dead) fern(o, .42f, 14, {.34f, .24f, .12f}, true); else fern(o, old ? .85f : .50f, old ? 24 : 20, {.40f, .72f, .28f}); return; }
    if (kind == MU_MANACA) { manaca(o, old ? 1.25f : .80f, old ? 420 : 190, old ? 80 : 40, dead); return; }
    if (kind == MU_DUMB) { dumbcane(o, old ? 1.10f : dead ? .55f : .70f, old ? 14 : dead ? 6 : 10, old ? .46f : dead ? .26f : .34f); return; }  // the only one that doesn't care about the Flash
    ipe(o, old ? 1.55f : .85f, old ? 150 : 70, dead); if (!old) return;
    // 2240: the root burst the pot and went down the bench (here the pot is part of the piece; the soil is at y = 0 and the bench at -.185)
    for (int k = 0; k < 7; k++) { const float a = k * .9f + .2f, L = g.r(.20f, .42f); const vec3 d{std::cos(a), 0, std::sin(a)}, s{-d.z, 0, d.x}; mat({.38f, .30f, .23f}, M_BARK, .9f); tube({{0, .03f, 0}, d * .07f + vec3{0, -.05f, 0}, d * .13f + vec3{0, -.165f, 0}, d * (L * .7f) + s * g.r(-.06f, .06f) + vec3{0, -.172f, 0}, d * L + s * g.r(-.1f, .1f) + vec3{0, -.180f, 0}}, .015f, 6); }
    mat({.24f, .15f, .09f}, M_SOIL, .95f); sphere({0, -.13f, 0}, {.105f, .125f, .105f}, 16);
    for (int k = 0; k < 6; k++) { const float a = k * 1.05f + .6f, r = g.r(.15f, .27f); mat(vec3{.62f, .30f, .18f} * g.r(.85f, 1.05f), M_ROCK, .8f, 0, 0, .5f); push(translate({std::cos(a) * r, -.176f, std::sin(a) * r}) * rotY(g.r(0, 6)) * rotX(g.r(-.2f, .2f))); box(o, {g.r(.05f, .10f), .014f, g.r(.04f, .08f)}, .003f); pop(); }  // shards
}
void Props::seedling(int kind) {
    if (kind == MU_FERN) { fern({0, 0, 0}, .34f, 13, {.34f, .62f, .24f}); return; } if (kind == MU_MANACA) { manaca({0, 0, 0}, .52f, 60, 9); return; } if (kind == MU_DUMB) { dumbcane({0, 0, 0}, .42f, 7, .25f); return; }
    mat({.36f, .26f, .18f}, M_BARK, .9f); tube({{0, -.02f, 0}, {.02f, .20f, .01f}, {-.01f, .44f, 0}}, .010f, 6); for (int i = 0; i < 14; i++) { mat(vec3{.36f, .66f, .24f} * g.r(.8f, 1.1f), M_LEAF, .7f, 0, 0, 0); vec3 d = g.dir(); leafQuad(vec3{0, .36f, 0} + d * vec3{.12f, .15f, .12f}, d, .20f, g.r(0, 6), T_LEAF, normalize(d + vec3{0, .6f, 0})); }
    for (vec3 q : {vec3{0, .52f, .02f}, vec3{.07f, .45f, .06f}, vec3{-.08f, .44f, .05f}}) { mat({1, 1, 1}, M_LEAF, .7f, 0, 0, 0); for (int k = 0; k < 2; k++) leafQuad(q, normalize(q - vec3{0, .36f, 0}), .10f, g.r(0, 6), T_IPE, {0, 1, 0}); }  // the first bloom, to tell that this is the yellow one
}
