// Pictures with people: the oil portrait of Dr. Fairfax and the four photographs in the director's office.
// The figures are volumes (distance functions) lit right here, on the CPU. They then become brush strokes or photographic paper.
// Measured in "heads": the skull has radius 1. Each person looks towards +z, with the origin at the middle of the head.
#include "textures.hpp"
#include <atomic>
#include <thread>

namespace {
enum Mat_ { SKIN, HAIR, BROW, STACHE, EYE, GOLD, SUIT, LAPEL, SHIRT, TIE, BUTTON, MEDAL, SASH, STEEL, SHELL, BELT, VISOR, LAMP, BALL, CLOTH, HULL, FIN, STONE, WALL };
struct Hit { float d = 1e9f; int m = -1; vec3 l; void add(float e, int k, vec3 q) { if (e < d) d = e, m = k, l = q; } };

inline float smin(float a, float b, float k) { const float h = std::max(k - std::fabs(a - b), 0.f) / k; return std::min(a, b) - h * h * k * .25f; }
inline float smax(float a, float b, float k) { return -smin(-a, -b, k); }
inline float ell(vec3 p, vec3 r) { const vec3 a{p.x / r.x, p.y / r.y, p.z / r.z}, b{a.x / r.x, a.y / r.y, a.z / r.z}; const float k = length(a); return k * (k - 1) / std::max(length(b), 1e-4f); }
inline float cap(vec3 p, vec3 a, vec3 b, float ra, float rb) { const vec3 u = p - a, v = b - a; const float t = sat(dot(u, v) / std::max(dot(v, v), 1e-6f)); return length(u - v * t) - mixf(ra, rb, t); }
inline float box(vec3 p, vec3 b, float r) { const vec3 q{std::fabs(p.x) - b.x + r, std::fabs(p.y) - b.y + r, std::fabs(p.z) - b.z + r}; return length(vmax(q, {0, 0, 0})) + std::min(std::max(q.x, std::max(q.y, q.z)), 0.f) - r; }
inline float ringZ(vec3 p, float R, float r) { return length(vec2{std::hypot(p.x, p.y) - R, p.z}) - r; }
inline float ringY(vec3 p, float R, float r) { return length(vec2{std::hypot(p.x, p.z) - R, p.y}) - r; }
inline float tubeY(vec3 p, float R, float h, float r) { const vec2 q{std::hypot(p.x, p.z) - R + r, std::fabs(p.y) - h + r}; return length(vec2{std::max(q.x, 0.f), std::max(q.y, 0.f)}) + std::min(std::max(q.x, q.y), 0.f) - r; }
inline vec3 turnY(vec3 p, float a) { const float c = std::cos(a), s = std::sin(a); return {c * p.x - s * p.z, p.y, s * p.x + c * p.z}; }  // from the world to someone turned by a (positive: towards +x)
inline vec3 turnX(vec3 p, float a) { const float c = std::cos(a), s = std::sin(a); return {p.x, c * p.y - s * p.z, s * p.y + c * p.z}; }
inline vec3 turnZ(vec3 p, float a) { const float c = std::cos(a), s = std::sin(a); return {c * p.x + s * p.y, -s * p.x + c * p.y, p.z}; }

const vec3 EYE_AT{.31f, -.06f, .72f}, NECK{0, -1.15f, -.2f};
enum Grip { OPEN, POINT, FIST };
struct Arm { vec3 to, pole, palm; int grip = OPEN; bool on = true; };  // to: wrist; pole: where the elbow points; palm: the palm's side. All in the person's space
struct Man { vec3 at; float yaw = 0, hy = 0, hp = 0, hr = 0; Arm a[2]; bool bow = false, medals = false; float smile = 0; };

// Head: skull, chin, cheekbones, nose, ears; then eyes, eyelids, hair, mustache and glasses.
void head(vec3 p, Hit& h, float smile) {
    if (const float far = length(p - vec3{0, -.15f, 0}) - 1.75f; far > .35f) { h.add(far, SKIN, p); return; }
    const vec3 q{std::fabs(p.x), p.y, p.z};
    float d = ell(p - vec3{0, .26f, -.12f}, {.80f, .86f, .98f}); d = smin(d, ell(p - vec3{0, -.42f, .12f}, {.64f, .80f, .70f}), .30f); d = smin(d, cap(q, {.10f, -1.05f, .56f}, {.46f, -.86f, .14f}, .20f, .17f), .22f);
    d = smin(d, length(q - vec3{.37f, -.36f, .50f}) - .235f, .22f); d = smin(d, length(q - vec3{.40f, -.84f, .28f}) - .22f, .22f);  // cheekbones and sagging cheeks
    d = smin(d, cap(q, {0, .15f, .80f}, {.46f, .15f, .60f}, .115f, .10f), .15f); d = smax(d, -(length(q - vec3{.31f, -.07f, 1.01f}) - .20f), .15f);
    d = smin(d, cap(p, {0, .06f, .86f}, {0, -.31f, 1.15f}, .075f, .135f), .10f); d = smin(d, length(p - vec3{0, -.35f, 1.16f}) - .145f, .06f); d = smin(d, length(q - vec3{.14f, -.39f, 1.01f}) - .095f, .06f);
    d = smax(d, -cap(q, {.21f, -.36f, 1.00f}, {.39f, -.74f, .80f}, .012f, .022f), .07f);  // crease from nose to mouth
    d = smax(d, -cap(q, {0, .42f, 1.02f}, {.40f, .43f, .86f}, .008f, .008f), .05f); d = smax(d, -cap(q, {0, .56f, .98f}, {.34f, .56f, .85f}, .006f, .006f), .05f);  // forehead wrinkles
    { const float u = smile * .07f; d = smin(d, ell(p - vec3{0, -.79f - u * .3f, .82f}, {.19f, .05f, .085f}), .05f); d = smax(d, -cap(q, {0, -.725f - u * .5f, .93f}, {.22f, -.735f + u, .80f}, .016f, .010f), .035f); }
    { vec3 e = q - vec3{.83f, -.10f, -.06f}; e = turnY(e, .35f); float k = ell(e, {.085f, .27f, .18f}); k = smax(k, -ell(e - vec3{.09f, .02f, .03f}, {.07f, .17f, .10f}), .05f); d = smin(d, k, .06f); }
    d = smin(d, cap(p, {0, -.90f, -.20f}, {0, -2.0f, -.28f}, .43f, .48f), .10f); h.add(d, SKIN, p);
    const vec3 e = q - EYE_AT; const float r = length(e), arc = e.x * e.x * 1.6f; h.add(r - .170f, EYE, p); h.add(smax(r - .196f, .050f - e.y - arc, .02f), SKIN, p); h.add(smax(r - .192f, .088f + e.y - arc * .6f, .02f), SKIN, p);
    h.add(cap(q, {.13f, .135f + smile * .05f, 1.005f}, {.54f, .235f - smile * .05f, .73f}, .068f, .034f), BROW, p);
    {   // hair combed back, with a receding hairline; the sideburns come down in front of the ear
        float c = ell(p - vec3{0, .28f, -.14f}, {.865f, .935f, 1.03f}); const float front = (p.y - .30f) * .42f + p.z * .92f - .56f + .34f * smooth(.10f, .42f, q.x) * smooth(.78f, .46f, q.x), low = -(p.y + .42f) * .92f + p.z * .35f; c = smax(c, front, .10f); c = smax(c, low, .08f); c = smax(c, -(ell(q - vec3{.86f, -.08f, -.02f}, {.24f, .30f, .20f})), .05f);
        h.add(c + .004f * std::sin(std::atan2(p.x, p.y + .2f) * 46), HAIR, p); h.add(cap(q, {.755f, .10f, .20f}, {.70f, -.34f, .26f}, .075f, .05f), HAIR, p); }
    { float m = cap(q, {.05f, -.535f, 1.02f}, {.24f, -.60f, .95f}, .095f, .085f); m = smin(m, cap(q, {.24f, -.60f, .95f}, {.42f, -.69f + smile * .04f, .78f}, .085f, .022f), .05f); h.add(m + .008f * std::sin(q.x * 60 + p.y * 12), STACHE, p); }
    { const vec3 g = turnY(q - vec3{.31f, -.05f, .985f}, .16f); h.add(ringZ(g, .235f, .021f), GOLD, p); h.add(cap(q, {0, .01f, 1.10f}, {.085f, .0f, 1.05f}, .018f, .018f), GOLD, p); h.add(cap(q, {.545f, -.01f, .93f}, {.86f, .03f, -.02f}, .017f, .017f), GOLD, p); }
}
void hand(vec3 p, vec3 w, vec3 dir, vec3 palm, int grip, float side, Hit& h) {
    const float far = length(p - w) - 1.15f; if (far > .3f) { h.add(far, SKIN, p); return; }
    const vec3 n = normalize(palm - dir * dot(palm, dir)), s = cross(dir, n) * side; const vec3 q = p - w, l{dot(q, s), dot(q, n), dot(q, dir)};  // l: thumb side, palm, length
    float d = box(l - vec3{0, 0, .34f}, {.24f, .10f, .30f}, .09f); d = smin(d, cap(l, {0, 0, -.1f}, {0, 0, .15f}, .19f, .18f), .10f);
    for (int k = 0; k < 4; k++) { const float x = .175f - k * .117f, len = k == 1 ? .44f : k == 2 ? .42f : k ? .33f : .39f, cu = grip == OPEN ? .28f + k * .06f : grip == POINT && k == 0 ? .04f : 1.45f; const vec3 a{x, 0, .60f}, b = a + vec3{0, std::sin(cu), std::cos(cu)} * (len * .55f), c = b + vec3{0, std::sin(cu * 1.9f), std::cos(cu * 1.9f)} * (len * .5f); d = smin(d, std::min(cap(l, a, b, .068f, .062f), cap(l, b, c, .062f, .048f)), .025f); }
    { const vec3 a{.20f, .04f, .16f}, b = grip == OPEN ? vec3{.42f, .10f, .40f} : vec3{.27f, .22f, .42f}, c = grip == OPEN ? vec3{.46f, .16f, .62f} : vec3{.08f, .28f, .56f}; d = smin(d, std::min(cap(l, a, b, .095f, .072f), cap(l, b, c, .072f, .052f)), .05f); }
    h.add(d, SKIN, {0, -.4f, 0});
}
void arm(vec3 p, const Arm& a, float side, Hit& h) {
    if (!a.on) return; const vec3 S{side * 1.68f, -3.02f, -.25f}; vec3 v = a.to - S; const float U = 2.55f, F = 2.35f, L = std::min(length(v), U + F - .02f); v = normalize(v); const float c = (U * U + L * L - F * F) / (2 * U * L); vec3 o = normalize(a.pole - v * dot(a.pole, v));
    const vec3 E = S + v * (U * c) + o * (U * std::sqrt(std::max(0.f, 1 - c * c))), W = S + v * L, f = normalize(W - E); const float bound = cap(p, S, E, .8f, .8f), bound2 = cap(p, E, W + f * .8f, .8f, .8f); if (std::min(bound, bound2) > .4f) { h.add(std::min(bound, bound2), SUIT, p); return; }
    const float t = dot(p - E, f), fold = .022f * std::sin(t * 9 + p.x * 3) * smooth(1.1f, .2f, std::fabs(t)); const bool low = dot(p - E, f - v) > 0; const vec3 ax = low ? f : normalize(E - S), a1 = normalize(cross(ax, vec3{.31f, .2f, .93f})), a2 = cross(ax, a1); h.add(smin(cap(p, S, E, .53f, .40f), cap(p, E, W - f * .08f, .41f, .30f), .15f) + fold, SUIT, {std::atan2(dot(p - E, a1), dot(p - E, a2)) * .43f, 0, 0}); h.add(cap(p, W - f * .1f, W + f * .05f, .245f, .245f), SHIRT, p); h.add(cap(p, W - f * .25f + vec3{0, -.3f, .1f}, W - f * .25f + vec3{0, -.3f, .1f}, .03f, .03f), BUTTON, p);
    hand(p, W + f * .12f, f, a.palm, a.grip, side, h);
}
void body(vec3 p, const Man& m, Hit& h) {
    const float far = cap(p, {0, -3.2f, 0}, {0, -9, 0}, 2.35f, 2.2f); if (far > .5f) { h.add(far, SUIT, p); return; }
    const vec3 q{std::fabs(p.x), p.y, p.z}; float d = cap(q, {0, -2.72f, -.25f}, {1.46f, -3.0f, -.25f}, .60f, .50f); d = smin(d, cap(q, {.2f, -1.85f, -.38f}, {1.32f, -2.68f, -.32f}, .40f, .34f), .3f); d = smin(d, ell(p - vec3{0, -4.0f, -.08f}, {1.72f, 1.9f, 1.14f}), .5f); d = smin(d, ell(p - vec3{0, -5.7f, .12f}, {1.66f, 1.8f, 1.28f}), .5f); d = smin(d, ell(p - vec3{0, -7.5f, .02f}, {1.74f, 1.9f, 1.18f}), .6f);
    int k = SUIT; if (p.z > 0) {  // chest: shirt and tie inside the V, lapels outside it
        const float v = (p.y + 4.75f) * .275f, lap = v + .46f * smooth(-4.75f, -3.3f, p.y) * (p.y > -2.75f ? sat((-1.75f - p.y) * 1.1f) : 1.f);
        if (q.x < v && p.y < -1.5f) { k = SHIRT; d += .075f; const float tw = p.y > -2.14f ? .14f + (p.y + 2.14f) * .20f : .095f + (-2.14f - p.y) * .085f; if (!m.bow && p.y < -1.72f && q.x < tw) { k = TIE; d -= .085f * std::sqrt(std::max(0.f, 1 - q.x * q.x / (tw * tw))) + (p.y > -2.14f ? .09f : 0); } else if (m.bow && std::fabs(p.x) < .035f && std::fabs(std::fmod(p.y + 20, .55f) - .27f) < .035f) { k = BUTTON; d -= .03f; } }
        else if (q.x < lap && p.y > -4.75f) { k = LAPEL; d -= .055f; if (std::fabs(p.y + 2.72f - (q.x - 1.0f) * .35f) < .030f && q.x > v + .17f) d += .05f; }
        else { if (p.y < -4.7f) { const float s = p.x - .10f; if (s > 0 && s < .05f) d += .05f * (1 - s / .05f); if (length(vec2{p.x + .16f, p.y + 5.15f}) < .085f || length(vec2{p.x + .16f, p.y + 6.15f}) < .085f) { k = BUTTON; d -= .04f; } } const vec2 pk{p.x - .98f, p.y + 3.55f}; if (std::fabs(pk.x) < .27f && std::fabs(pk.y - pk.x * .12f) < .045f) d -= .02f; if (std::fabs(pk.x) < .19f && pk.y > .02f && pk.y < .22f - std::fabs(std::fmod(pk.x + 1, .19f) - .095f) * 1.1f) { k = SHIRT; d -= .045f; } }
    }
    vec3 l = p; if (k == SUIT) l.x = std::atan2(p.x, p.z + .9f) * 1.75f; if (m.medals && p.z > 0) for (int i = 0; i < 3; i++) { const vec2 g{p.x - .84f - i * .36f, p.y + 3.62f}; if (std::fabs(g.x) < .115f && g.y > .12f && g.y < .50f) { k = SASH; d -= .035f; l = {g.x + i, g.y, 0}; } else if (std::hypot(g.x, g.y) < .135f + .035f * std::cos(std::atan2(g.x, g.y) * 5)) { k = MEDAL; d -= .06f; l = {g.x, g.y, 0}; } }
    d += .012f * std::sin(p.y * 5 + q.x * 6) * smooth(-4.2f, -5.6f, p.y); h.add(d, k, l); h.add(tubeY(p - vec3{0, -2.16f, -.18f}, .60f, .33f, .05f), SHIRT, p); if (!m.bow) h.add(smin(ell(p - vec3{0, -1.90f, .46f}, {.17f, .15f, .13f}), ell(p - vec3{0, -2.06f, .50f}, {.115f, .13f, .13f}), .05f), TIE, p); if (p.y < -7) h.add(cap(q, {.78f, -8, -.05f}, {.84f, -14, -.1f}, .82f, .62f), SUIT, p);
    { const vec3 c = p - vec3{0, -1.60f, -.20f}; const float R = .56f + (-c.y) * .22f, y = c.y + c.z * .16f; float w = std::max(std::fabs(std::hypot(c.x, c.z) - R) - .040f, std::fabs(y + .08f) - .27f); if (c.z > 0) w = std::max(w, (.02f + std::max(0.f, .12f - y) * .50f - q.x) * .8f); h.add(w * .8f, SHIRT, p); }
    if (m.bow) { const vec3 c = q - vec3{0, -1.98f, .60f}; h.add(std::max(ell(c - vec3{.22f, 0, 0}, {.26f, .06f + c.x * .55f, .10f}) * .6f, c.x - .42f), TIE, p); h.add(ell(c, {.085f, .10f, .13f}), TIE, p); }
}
void man(vec3 w, const Man& m, Hit& h) {
    const vec3 p = turnY(w - m.at, m.yaw); if (const float far = cap(p, {0, 0, 0}, {0, -9, 0}, 5.6f, 5.6f); far > .5f) { h.add(far, SUIT, p); return; }
    head(turnZ(turnX(turnY(p - NECK, m.hy), m.hp), m.hr) + NECK, h, m.smile); body(p, m, h); arm(p, m.a[0], 1, h); arm(p, m.a[1], -1, h);
}

// V.A.L.D.I.R., with the proportions of the game model.
void valdir(vec3 w, vec3 at, float yaw, float hy, float hp, Hit& h) {
    const vec3 p = turnY(w - at, yaw); const float far = cap(p, {0, 0, 0}, {0, -9, 0}, 3.9f, 3.9f); if (far > .5f) { h.add(far, SHELL, p); return; }
    { const vec3 q = turnX(turnY(p - vec3{0, -1.6f, 0}, hy), hp) - vec3{0, 1.6f, 0}, s{std::fabs(q.x), q.y, q.z}; float d = tubeY(q - vec3{0, -.45f, 0}, 1.80f, 1.05f, .50f); d = smin(d, ell(q - vec3{0, .42f, 0}, {1.72f, 1.15f, 1.72f}), .3f); h.add(d, SHELL, q); h.add(ringY(q - vec3{0, .42f, 0}, 1.80f, .07f), BELT, q);
      const float a = std::atan2(q.x, q.z), vz = std::max(std::max(std::fabs(std::hypot(q.x, q.z) - 1.80f) - .16f, std::fabs(q.y + .35f) - .52f), (std::fabs(a) - .82f) * 1.6f); h.add(vz * .8f, VISOR, q); h.add(ell(s - vec3{.62f, -.35f, 1.78f}, {.36f, .36f, .22f}), LAMP, s - vec3{.62f, -.35f, 1.78f});
      h.add(std::max(std::hypot(q.y + .35f, q.z) - .52f, std::fabs(s.x - 1.92f) - .16f), BELT, q); h.add(cap(q, {0, 1.5f, 0}, {0, 2.55f, 0}, .055f, .045f), STEEL, q); h.add(length(q - vec3{0, 2.65f, 0}) - .22f, BALL, q); }
    h.add(tubeY(p - vec3{0, -1.75f, 0}, 1.15f + .06f * std::sin(p.y * 22), .35f, .1f), VISOR, p); float b = tubeY(p - vec3{0, -4.9f, 0}, 2.45f, 2.75f, .95f); h.add(b, SHELL, p); for (float y : {-3.0f, -6.8f}) h.add(ringY(p - vec3{0, y, 0}, 2.42f, .10f), BELT, p); h.add(box(turnY(p, 0) - vec3{0, -4.7f, 2.32f}, {1.02f, 1.0f, .22f}, .12f), BELT, p); for (int k = 0; k < 4; k++) h.add(length(p - vec3{(k % 2 ? .42f : -.42f), -4.35f - (k / 2) * .75f, 2.50f}) - .24f, k == 3 ? LAMP : VISOR, p - vec3{(k % 2 ? .42f : -.42f), -4.35f - (k / 2) * .75f, 2.50f});
    for (int k = -1; k <= 1; k += 2) { const vec3 S{k * 2.55f, -3.3f, 0}, E = k > 0 ? vec3{3.3f, -5.4f, .5f} : vec3{-3.5f, -4.6f, .9f}, W = k > 0 ? vec3{3.1f, -7.3f, 1.2f} : vec3{-3.6f, -2.4f, 1.9f}; h.add(length(p - S) - .52f, SHELL, p); const vec3 f = normalize(W - E); h.add(std::min(cap(p, S, E, .30f, .28f), cap(p, E, W, .28f, .26f)) + .035f * std::sin(p.y * 24), VISOR, p); for (int j = -1; j <= 1; j += 2) { const vec3 o{j * .30f, 0, 0}; h.add(std::min(cap(p, W, W + f * .35f + o, .15f, .13f), cap(p, W + f * .35f + o, W + f * .85f + o * .4f, .13f, .09f)), BELT, p); } }
    h.add(tubeY(p - vec3{0, -8.1f, 0}, 1.9f, .5f, .2f), VISOR, p);
}
void rocket(vec3 w, vec3 at, Hit& h) {
    const vec3 p = w - at; const float far = cap(p, {0, 0, 0}, {0, 9.5f, 0}, 3, 1.4f); if (far > .5f) { h.add(far, HULL, p); return; }
    const float y = clampf(p.y, 0, 9.4f), t = y / 9.4f, R = 1.32f * std::pow(std::max(0.f, std::sin(PI * (.17f + .83f * t))), .75f) + .02f, d = (std::hypot(p.x, p.z) - R) * .72f; h.add(std::max(d, std::max(-p.y, p.y - 9.4f)), HULL, p); h.add(cap(p, {0, 9.2f, 0}, {0, 10.6f, 0}, .07f, .03f), STEEL, p); h.add(ringZ(p - vec3{0, 5.6f, 1.12f}, .44f, .10f), GOLD, p); h.add(length(p - vec3{0, 5.6f, .95f}) - .42f, VISOR, p);
    for (int k = 0; k < 3; k++) { const vec3 q = turnY(p, k * 2 * PI / 3 + .55f); const float in = std::max(q.x - (2.75f - (q.y + 1.5f) * .46f), std::max(-q.x + .3f, std::max(q.y - 3.0f + q.x * .3f, -q.y - 1.7f + (2.6f - q.x) * .55f))); h.add(std::max(in, std::fabs(q.z) - .11f) * .85f, FIN, p); }
}

struct Cam { vec3 at, to; float half; };  // half: half the height of the picture, in heads, at the distance of to
struct Img { int w, h; std::vector<vec3> c; vec3& at(int x, int y) { return c[y * w + x]; } vec3 get(float x, float y) const { x = clampf(x, 0, w - 1.001f); y = clampf(y, 0, h - 1.001f); const int i = (int)x, j = (int)y; const float u = x - i, v = y - j; return mix(mix(c[j * w + i], c[j * w + i + 1], u), mix(c[(j + 1) * w + i], c[(j + 1) * w + i + 1], u), v); } };
struct Lamp { vec3 dir, col; bool shadow; };

float hairLines(vec3 l, int m) { return m == HAIR ? vnoise(std::atan2(l.x, l.y + .25f) * 26 + 40, l.z * 2.2f + 9) * .6f + vnoise(std::atan2(l.x, l.y + .25f) * 60 + 90, l.z * 3 + 5) * .4f : vnoise(std::fabs(l.x) * 34 + l.y * 9 + 20, l.y * 7 + 30); }
vec3 albedo(const Hit& h, float& gloss, float& spec, vec3& glow, vec3 gaze) {
    const vec3 l = h.l; gloss = 12; spec = .05f; glow = {0, 0, 0}; auto near = [&](vec3 c, float r) { const vec3 q{std::fabs(l.x), l.y, l.z}; return smooth(r, 0, length(q - c)); };
    switch (h.m) {
    case SKIN: { gloss = 26; spec = .13f; vec3 c{.66f, .40f, .27f}; c = mix(c, {.68f, .25f, .17f}, .60f * near({0, -.33f, 1.12f}, .34f) + .45f * near({.42f, -.34f, .66f}, .36f) + .45f * near({.88f, -.1f, -.05f}, .34f)); c = mix(c, {.50f, .36f, .28f}, .42f * smooth(-.50f, -.75f, l.y) * smooth(-1.35f, -1.1f, l.y)); c = mix(c, {.60f, .20f, .16f}, .75f * near({.06f, -.79f, .88f}, .17f)); return c * (.93f + .14f * vnoise(l.x * 9 + 7, l.y * 9 + l.z * 5 + 3)); }
    case HAIR: { gloss = 22; spec = .12f; return mix(vec3{.20f, .19f, .18f}, vec3{.62f, .61f, .59f}, hairLines(l, HAIR) * .9f + .25f * smooth(.6f, -.2f, l.y)); }
    case STACHE: gloss = 18; return mix(vec3{.26f, .24f, .22f}, vec3{.70f, .68f, .64f}, hairLines(l, STACHE)); case BROW: return mix(vec3{.10f, .09f, .08f}, vec3{.36f, .34f, .32f}, hairLines(l, BROW));
    case EYE: { const vec3 v = normalize(vec3{std::fabs(l.x), l.y, l.z} - EYE_AT); vec3 g = gaze; if (l.x < 0) g.x = -g.x; const float c = dot(v, normalize(g)); gloss = 160; spec = .55f; vec3 k = mix(vec3{.62f, .58f, .52f}, vec3{.60f, .34f, .28f}, smooth(.72f, .2f, c)); if (c > .875f) k = mix(vec3{.16f, .085f, .035f}, vec3{.03f, .02f, .015f}, smooth(.915f, .875f, c)); if (c > .968f) k = {.006f, .006f, .006f}; return k; }
    case GOLD: case MEDAL: gloss = 60; spec = .9f; return {.62f, .40f, .10f}; case SUIT: gloss = 8; spec = .025f; return vec3{.030f, .034f, .048f} * (std::fabs(std::fmod(l.x + 20, .17f) - .085f) < .008f ? 2.1f : 1.f); case LAPEL: gloss = 14; spec = .05f; return {.026f, .029f, .040f}; case SHIRT: return {.78f, .75f, .68f};
    case TIE: { gloss = 26; spec = .10f; const float s = std::fmod(l.x * .9f + l.y + 40, .34f); return s < .06f ? vec3{.62f, .42f, .12f} : vec3{.36f, .035f, .030f}; } case BUTTON: gloss = 40; spec = .3f; return {.05f, .045f, .04f}; case SASH: { const float x = std::fmod(l.x + .5f, 1.f) - .5f; const int i = (int)std::floor(l.x + .5f); return std::fabs(x) < .035f ? vec3{.80f, .75f, .60f} : i == 0 ? vec3{.05f, .22f, .09f} : i == 1 ? vec3{.50f, .05f, .04f} : vec3{.05f, .10f, .34f}; }
    case STEEL: gloss = 60; spec = .8f; return {.42f, .43f, .44f}; case SHELL: gloss = 36; spec = .22f; return {.20f, .36f, .35f}; case BELT: gloss = 30; spec = .15f; return {.72f, .68f, .58f}; case VISOR: gloss = 60; spec = .35f; return {.025f, .026f, .028f}; case LAMP: glow = vec3{1.5f, 1.35f, 1.0f} * smooth(.40f, .05f, length(vec2{l.x, l.y})); return {.75f, .70f, .58f};
    case BALL: spec = .4f; gloss = 50; return {.50f, .05f, .03f}; case CLOTH: gloss = 20; spec = .16f; return {.60f, .10f, .07f}; case HULL: gloss = 34; spec = .30f; return vec3{.74f, .71f, .62f}; case FIN: gloss = 30; spec = .2f; return {.42f, .06f, .04f}; case STONE: return vec3{.44f, .42f, .37f} * (.85f + .3f * vnoise(l.x * 3 + 20, l.y * 3 + l.z * 2 + 30)); case WALL: return {.40f, .33f, .24f}; default: return {.5f, .5f, .5f};
    }
}
// One ray per point (four at the edges of the figure), two or three lights, soft shadow and occlusion. bg paints what lies behind.
template <class Map, class Bg> Img shoot(int W, int H, float aspect, Cam cam, const std::vector<Lamp>& L, vec3 amb, vec3 gaze, Map map, Bg bg) {
    Img o{W, H, std::vector<vec3>(W * H)}; const vec3 f = normalize(cam.to - cam.at), r = normalize(cross(f, {0, 1, 0})), u = cross(r, f); const float dist = length(cam.to - cam.at), tn = cam.half / dist;
    auto at = [&](vec3 p) { Hit h; map(p, h); return h; };
    // First, one coarse ray per 8 x 8 block of points: it tells from where it is worth looking for the figure, or that there is only background there
    const int B = 8, BW = (W + B - 1) / B, BH = (H + B - 1) / B; std::vector<float> start(BW * BH, 1e9f); const float cone = B * 1.4143f * tn / H * 1.35f;
    auto rows = [&](int n, auto fn) { std::vector<std::thread> th; std::atomic<int> nx{0}; const int k = std::clamp((int)std::thread::hardware_concurrency() / 2, 1, 6); for (int i = 0; i < k; i++) th.emplace_back([&] { for (int y; (y = nx++) < n;) fn(y); }); for (auto& t : th) t.join(); };
    rows(BH, [&](int y) { for (int x = 0; x < BW; x++) { const vec3 d = normalize(f + r * (((x + .5f) * B / W * 2 - 1) * tn * aspect) + u * ((1 - (y + .5f) * B / H * 2) * tn)); float t = dist - 7.5f; for (int i = 0; i < 90 && t < dist + 14; i++) { const float g = at(cam.at + d * t).d - t * cone; if (g < .02f) { start[y * BW + x] = t; break; } t += g * .85f; } } });
    auto ray = [&](float px, float py) -> vec3 {
        const float sx = (px / W * 2 - 1) * tn * aspect, sy = (1 - py / H * 2) * tn; const vec3 d = normalize(f + r * sx + u * sy); float t = start[std::min(BH - 1, (int)py / B) * BW + std::min(BW - 1, (int)px / B)]; Hit h; bool ok = false; for (int i = 0; i < 90 && t < dist + 14; i++) { h = at(cam.at + d * t); if (h.d < .0035f) { ok = true; break; } t += h.d * .92f; } if (!ok) return bg(px / W, py / H, d);
        const vec3 p = cam.at + d * t; const float e = .010f; const vec3 k1{1, -1, -1}, k2{-1, -1, 1}, k3{-1, 1, -1}, k4{1, 1, 1}; const vec3 n = normalize(k1 * at(p + k1 * e).d + k2 * at(p + k2 * e).d + k3 * at(p + k3 * e).d + k4 * at(p + k4 * e).d);
        float gl, sp; vec3 glow; const vec3 a = albedo(h, gl, sp, glow, gaze); float ao = 0; for (float q : {.08f, .22f, .5f}) ao += std::max(0.f, q - at(p + n * q).d) / q; ao = std::pow(sat(1 - ao * .30f), 1.4f); const bool skin = h.m == SKIN; vec3 c = a * amb * (ao * (.65f + .35f * n.y)) + glow;
        for (const Lamp& l : L) { const float nl = dot(n, l.dir), wrap = skin ? .22f : h.m == HAIR || h.m == STACHE ? .30f : .05f; float s = 1; if (l.shadow && nl > -wrap) { float q = .05f; for (int i = 0; i < 26 && q < 6; i++) { const float g = at(p + n * .02f + l.dir * q).d; s = std::min(s, 9 * g / q); if (g < .004f) break; q += clampf(g, .04f, .6f); } s = sat(s); s = s * s * (3 - 2 * s); }
            const float dl = sat((nl + wrap) / (1 + wrap)); vec3 k = l.col * (dl * mixf(s, 1, skin ? .06f : 0)); if (skin) k = k * mix(vec3{1, .72f, .60f}, vec3{1, 1, 1}, smooth(.0f, .55f, dl * s)); c += a * k; const vec3 hv = normalize(l.dir - d); c += l.col * (sp * std::pow(sat(dot(n, hv)), gl) * s * sat(nl * 4)) * (h.m == GOLD || h.m == MEDAL ? a * 1.6f : vec3{1, 1, 1}); }
        const float fr = std::pow(1 - sat(-dot(n, d)), 4.f); c += amb * (fr * (h.m == SUIT || h.m == LAPEL ? .10f : .16f)); return c; };
    rows(H, [&](int y) { for (int x = 0; x < W; x++) o.at(x, y) = ray(x + .5f, y + .5f); });
    Img s = o; rows(H, [&](int y) { if (y > 0 && y < H - 1) for (int x = 1; x < W - 1; x++) { const vec3 c = o.at(x, y); float e = 0; for (auto q : {o.at(x - 1, y), o.at(x + 1, y), o.at(x, y - 1), o.at(x, y + 1)}) { const vec3 k = q - c; e = std::max(e, dot(k, k) / (.02f + dot(c, c))); } if (e > .12f) s.at(x, y) = (c + ray(x + .2f, y + .75f) + ray(x + .8f, y + .25f) + ray(x + .05f, y + .1f)) * .25f; } });
    return s;
}
vec3 tone(vec3 c) { auto f = [](float x) { x = std::max(0.f, x); x = x * (2.51f * x + .03f) / (x * (2.43f * x + .59f) + .14f); return std::pow(sat(x), 1 / 2.2f); }; return {f(c.x), f(c.y), f(c.z)}; }
float lum(vec3 c) { return dot(c, {.3f, .59f, .11f}); }
Img blur(const Img& a, int r) { if (r < 1) return a; Img b = a, o = a; for (int p = 0; p < 2; p++) { const Img& s = p ? b : a; Img& d = p ? o : b; for (int y = 0; y < a.h; y++) for (int x = 0; x < a.w; x++) { vec3 k{0, 0, 0}; float w = 0; for (int i = -r; i <= r; i++) { const int X = p ? x : std::clamp(x + i, 0, a.w - 1), Y = p ? std::clamp(y + i, 0, a.h - 1) : y; const float g = std::exp(-2.f * i * i / (r * r)); k += s.c[Y * a.w + X] * g; w += g; } d.c[y * a.w + x] = k / w; } } return o; }
}  // namespace

// Oil portrait: the lit scene is repainted with smaller and smaller brush strokes, following the shapes.
void paintPortrait(Canvas& c) {
    const int N = c.w; Man m; m.yaw = -.42f; m.hy = .30f; m.hp = -.03f; m.medals = true; m.a[0] = {{1.9f, -8, .2f}, {.4f, 0, -1}, {-1, 0, 0}}; m.a[1] = {{-1.9f, -8, .2f}, {-.4f, 0, -1}, {1, 0, 0}};
    auto map = [&](vec3 p, Hit& h) { man(p, m, h); };
    auto bg = [&](float u, float v, vec3) { const float g = std::exp(-((u - .60f) * (u - .60f) * 5 + (v - .36f) * (v - .36f) * 4)); vec3 k = mix(vec3{.030f, .022f, .014f}, vec3{.17f, .115f, .055f}, g) * (.8f + .4f * vnoise(u * 7, v * 7)); const float ed = .235f + .05f * std::sin(v * 3.4f + .4f) + .02f * std::sin(v * 11); if (u < ed) { const float w = u * 46 + 2.2f * std::sin(v * 2.6f) + v * 5, f = .5f + .5f * std::sin(w); k = mix(vec3{.045f, .006f, .005f}, vec3{.20f, .020f, .014f}, std::pow(f, 1.6f)) * (.50f + .5f * sat(1.1f - v)); if (u > ed - .014f) k = vec3{.30f, .18f, .05f} * (.5f + .5f * std::sin(v * 260)); } return k; };
    const Img a = shoot(360, 400, 1.25f / 1.40f, {{0, -1.35f, 22}, {0, -1.50f, 0}, 3.55f}, {{normalize(vec3{-.62f, .58f, .72f}), vec3{1.72f, 1.46f, 1.10f}, true}, {normalize(vec3{.85f, .25f, -.55f}), vec3{.60f, .46f, .30f}, false}}, vec3{.20f, .18f, .17f}, {-.02f, .02f, 1}, map, bg);
    Img t{N, N, std::vector<vec3>(N * N)}; for (int y = 0; y < N; y++) for (int x = 0; x < N; x++) t.at(x, y) = tone(a.get((x + .5f) * a.w / N - .5f, (y + .5f) * a.h / N - .5f) * .86f); for (int y = 0; y < N; y++) for (int x = 0; x < N; x++) c.put(x, y, t.at(x, y) * .8f, 1);
    Rng g(1957); for (float r : {13.f, 7.f, 3.6f, 2.0f}) {
        const Img b = blur(t, (int)(r * .45f)), s = blur(t, (int)(r * .8f) + 2); const int n = (int)(N * N / (r * r) * (r > 5 ? 2.2f : 1.7f)); for (int i = 0; i < n; i++) {
            const float x = g.r(0, N), y = g.r(0, N); const vec3 k = b.get(x, y); const int X = std::clamp((int)x, 0, N - 1), Y = std::clamp((int)y, 0, N - 1); const unsigned char* q = &c.px[(Y * N + X) * 4]; const float diff = length(k - vec3{q[0] / 255.f, q[1] / 255.f, q[2] / 255.f}); if (r < 10 && diff < (r > 5 ? .045f : .030f)) continue;
            const float gx = lum(s.get(x + 2, y)) - lum(s.get(x - 2, y)), gy = lum(s.get(x, y + 2)) - lum(s.get(x, y - 2)), q2 = std::hypot(gx, gy); float an = q2 > .012f ? std::atan2(gx, -gy) : vnoise(x * .012f + 5, y * .012f) * 6.3f; an += g.r(-.22f, .22f); const float L = r * g.r(1.0f, 2.1f), cs = std::cos(an), sn = std::sin(an), br = g.r(-.030f, .030f);
            for (int j = -1; j <= 1; j++) { const float o = j * r * .30f; c.line(x - cs * L * .5f - sn * o, y - sn * L * .5f + cs * o, x + cs * L * .5f - sn * o, y + sn * L * .5f + cs * o, r * .42f, vmin(vmax(k + vec3{1, 1, 1} * (br + j * .010f + g.r(-.012f, .012f)), {0, 0, 0}), {1, 1, 1}), r < 5 ? .80f : .88f); } } }
    c.text(fontUi(), 470, 462, 20, "A. Fairfax", {.62f, .42f, .14f}, 2, .9f, .8f);
}

// The four photos: 0 the ribbon, 1 the handshake, 2 the robot's class, 3 the rocket.
void paintPhoto(Canvas& c, int k) {
    const int N = c.w, R = 380, Q = 300; const vec3 CHALK{.86f, .86f, .82f};
    auto place = [](const Man& m, vec3 w) { return turnY(w - m.at, m.yaw); }; auto side = [](const Man& m, vec3 d) { return turnY(d, m.yaw); };
    const Arm restL{{2.05f, -7.5f, .35f}, {.6f, 0, -1}, {-1, 0, 0}};
    Canvas b(Q, Q); int soft = 0; Man m[2]; int n = 1; Cam cam{{0, -2.6f, 26}, {0, -3.2f, 0}, 5.6f}; vec3 tip{0, 0, 0}, grip{0, 0, 0};
    if (k == 0) {  // the façade on opening day, with bunting and people in hats
        b.fill({.52f, .50f, .46f}); b.rect(0, 0, Q, 44, {.70f, .68f, .63f}, 1, 0); for (int i = 0; i < 6; i++) { const float x = 18 + i * 56.f; b.rect(x, 44, x + 20, Q, {.74f, .72f, .67f}, 1, 0); b.rect(x + 15, 44, x + 20, Q, {.40f, .38f, .35f}, .7f, 0); } b.rect(128, 78, 224, Q, {.13f, .13f, .12f}, 1, 0); b.rect(172, 78, 178, Q, {.55f, .53f, .49f}, 1, 0);
        for (int s = 0; s < 2; s++) for (int i = 0; i < 15; i++) { const float x = i * 21.f, y = 20 + s * 30 + 18 * std::sin(x / Q * PI); b.poly({{x, y}, {x + 17, y + 1}, {x + 8, y + 22}}, (i + s) % 3 == 0 ? vec3{.86f, .84f, .78f} : (i + s) % 3 == 1 ? vec3{.24f, .23f, .22f} : vec3{.46f, .44f, .41f}, 1); }
        for (int i = 0; i < 9; i++) { const float x = 12 + i * 35.f, y = 190 + (i * 37 % 23); b.ellipse(x, y + 90, 26, 70, 0, 0, {.17f, .17f, .16f}, 1); b.ellipse(x, y, 12, 15, 0, 0, {.62f, .58f, .52f}, 1); b.ellipse(x, y - 9, 19, 4, 0, 0, {.22f, .21f, .20f}, 1); b.rect(x - 11, y - 22, x + 11, y - 8, {.24f, .23f, .22f}, 1, 3); } soft = 3;
        m[0].at = {-1.5f, 0, 0}; m[0].yaw = .30f; m[0].hy = -.16f; m[0].smile = 1; m[0].medals = true; grip = {-1.75f, -4.85f, 3.75f}; m[0].a[1] = {place(m[0], grip), {-1, -.7f, -.2f}, side(m[0], {0, -.3f, -1}), FIST}; m[0].a[0] = {place(m[0], {2.5f, -4.65f, 2.7f}), {1, -.8f, -.2f}, side(m[0], {0, 1, .2f}), FIST};
    } else if (k == 1) {  // the man himself, doubled
        b.fill({.36f, .34f, .31f}); for (int x = 0; x < Q; x++) { const float f = .5f + .5f * std::sin(x * .16f + 2 * std::sin(x * .021f)); b.rect(x, 0, x + 1.f, Q, vec3{1, .97f, .92f} * (.20f + .26f * f), 1, 0); } b.rect(0, 238, Q, 246, {.62f, .60f, .55f}, 1, 0); b.rect(0, 246, Q, Q, {.24f, .22f, .20f}, 1, 0); soft = 2;
        n = 2; m[0].at = {-3.05f, 0, 0}; m[0].yaw = .92f; m[0].hy = -.52f; m[0].smile = 1; m[0].medals = true; m[1].at = {3.05f, -.05f, -.1f}; m[1].yaw = -.92f; m[1].hy = .50f; m[1].smile = 1; m[1].bow = true; m[1].hr = -.05f;
        m[0].a[1] = {place(m[0], {-.52f, -4.95f, 1.22f}), {-.3f, -1, -.6f}, side(m[0], {0, .1f, -1})}; m[0].a[0] = restL; m[1].a[1] = {place(m[1], {.52f, -4.95f, 1.0f}), {-.3f, -1, -.6f}, side(m[1], {0, .1f, 1})}; m[1].a[0] = restL;
    } else if (k == 2) {  // the blackboard: how to make coffee
        b.fill({.50f, .48f, .44f}); b.rect(22, 18, 278, 176, {.30f, .23f, .17f}, 1, 3); b.rect(30, 26, 270, 168, {.075f, .080f, .075f}, 1, 1); const float X = 146, Y = -16; b.text(fontDisp(), X, 27, 31, "CAFÉ", CHALK, 1); b.poly({{X - 26, 100 + Y}, {X + 26, 100 + Y}, {X + 19, 142 + Y}, {X - 19, 142 + Y}}, CHALK * .8f, .30f); b.line(X - 26, 100 + Y, X + 26, 100 + Y, 2.6f, CHALK); b.line(X - 26, 100 + Y, X - 19, 142 + Y, 2.6f, CHALK); b.line(X + 26, 100 + Y, X + 19, 142 + Y, 2.6f, CHALK); b.line(X - 19, 142 + Y, X + 19, 142 + Y, 2.6f, CHALK); b.ring(X + 31, 117 + Y, 10, 2.6f, CHALK); b.line(X - 36, 149 + Y, X + 36, 149 + Y, 2.6f, CHALK);
        for (int i = 0; i < 3; i++) for (int j = 0; j < 6; j++) { const float y = 94 + Y - j * 2.4f, x = X - 13 + i * 13.f; b.line(x + 2.5f * std::sin(j * .9f), y, x + 2.5f * std::sin(j * .9f + .9f), y - 2.4f, 2, CHALK, .9f); } b.rect(0, 226, Q, 232, {.30f, .28f, .25f}, 1, 0); soft = 1;
        m[0].at = {-3.35f, 0, .6f}; m[0].yaw = .42f; m[0].hy = .10f; m[0].smile = .4f; grip = {-.75f, -3.35f, 2.0f}; tip = {.15f, -.1f, -1.2f}; m[0].a[0] = {place(m[0], grip), {.8f, -1, .1f}, side(m[0], {-.2f, -.2f, 1}), FIST}; m[0].a[1] = {place(m[0], {-4.2f, -5.2f, 2.4f}), {-1, -.5f, -.4f}, side(m[0], {1, .2f, .2f})};
    } else {  // the flight plan
        b.fill({.42f, .40f, .36f}); b.rect(12, 14, 288, 210, {.78f, .75f, .68f}, 1, 2); b.rect(16, 18, 284, 206, {.17f, .17f, .165f}, 1, 1); Rng g(57); for (int i = 0; i < 60; i++) b.circle(g.r(20, 280), g.r(22, 202), g.r(.5f, 1.5f), {.9f, .9f, .85f}, 1); b.circle(36, 196, 44, {.60f, .58f, .53f}, 1); b.circle(247, 54, 19, {.84f, .82f, .76f}, 1); b.circle(255, 49, 16, {.17f, .17f, .165f}, 1); for (int i = 0; i < 16; i++) { const float t = i / 15.f; b.circle(mixf(76, 226, t), mixf(166, 62, t) - 36 * std::sin(t * PI), 1.9f, {.9f, .9f, .85f}, 1); } b.rect(0, 206, Q, Q, {.36f, .34f, .31f}, 1, 0); soft = 1;
        m[0].at = {-2.55f, 0, 0}; m[0].yaw = .34f; m[0].hy = -.10f; m[0].hp = -.04f; m[0].smile = .8f; m[0].medals = true; m[0].a[0] = {place(m[0], {1.55f, -2.05f, 1.5f}), {.1f, -1, -.4f}, side(m[0], {0, -1, .4f}), POINT}; m[0].a[1] = {place(m[0], {-3.9f, -5.0f, 2.4f}), {-1, -.6f, -.4f}, side(m[0], {.6f, 1, .3f})};
    }
    Img back{Q, Q, std::vector<vec3>(Q * Q)}; for (int i = 0; i < Q * Q; i++) { auto f = [&](int j) { return std::pow(b.px[i * 4 + j] / 255.f, 2.2f); }; back.c[i] = {f(0), f(1), f(2)}; } back = blur(back, soft);
    auto map = [&](vec3 p, Hit& h) {
        for (int i = 0; i < n; i++) man(p, m[i], h);
        if (k == 0) { const float x = p.x, y0 = -4.62f - .55f * smooth(1.0f, 9.f, std::fabs(x - .8f)); vec3 q = p - vec3{0, y0, 3.45f + .12f * std::sin(x * 1.3f)}; h.add(std::max(std::fabs(q.z) - .02f, std::fabs(q.y) - .27f) * .8f, CLOTH, q);  // the ribbon and the ceremonial scissors
            for (int s = -1; s <= 1; s += 2) { const vec3 P{.35f, -4.62f, 3.75f}; vec3 g = turnZ(p - P, s * .20f); h.add(std::max(box(g - vec3{1.25f, .07f * s, .03f * s}, {1.35f, .14f, .035f}, .02f), (std::fabs(g.y) + g.x * .075f - .24f) * .9f), STEEL, p); h.add(cap(g, {0, 0, 0}, {-.95f, -.04f * s, 0}, .085f, .07f), STEEL, p); h.add(ringZ(g - vec3{-1.32f, -.12f * s, 0}, .33f, .075f), STEEL, p); } h.add(length(p - vec3{.35f, -4.62f, 3.82f}) - .11f, GOLD, p); }
        if (k == 2) { valdir(p, {3.75f, -1.55f, .4f}, -.55f, -.35f, -.16f, h); const vec3 d = normalize(tip - grip), o = grip + vec3{.30f, .42f, .10f}; h.add(cap(p, o - d * .7f, o + d * 2.7f, .055f, .03f), FIN, p); }
        if (k == 3) { rocket(p, {4.05f, -7.4f, -1.2f}, h); h.add(box(p - vec3{4.05f, -9.65f, -1.2f}, {2.9f, .55f, 1.9f}, .08f), LAPEL, p); }
    };
    auto bg = [&](float u, float v, vec3) { return back.get(u * Q - .5f, v * Q - .5f) * .62f; };
    const Img a = shoot(R, R, 1, cam, {{normalize(vec3{-.50f, .62f, .75f}), vec3{1.75f, 1.75f, 1.75f}, true}, {normalize(vec3{.9f, .3f, -.4f}), vec3{.55f, .55f, .55f}, false}}, vec3{.24f, .24f, .24f}, {0, .03f, 1}, map, bg);
    Rng g(300 + k); const int M = 26; c.fill({.90f, .85f, .73f}); for (int y = M; y < N - M; y++) for (int x = M; x < N - M; x++) {  // photographic paper: sepia, grain, dark corners
        const float u = (x - M + .5f) / (N - 2 * M), v = (y - M + .5f) / (N - 2 * M); float l = dot(tone(a.get(u * R - .5f, v * R - .5f)), {.12f, .53f, .35f}); const float e = std::hypot(u - .5f, v - .5f); l = sat((l - .5f) * 1.12f + .56f); l *= 1 - .42f * smooth(.38f, .74f, e); l += g.r(-.035f, .035f) + .03f * (vnoise(x * .5f, y * .5f) - .5f); l = mixf(.08f, .97f, std::pow(sat(l), .80f)); c.put(x, y, mix(mix(vec3{.10f, .055f, .030f}, vec3{.60f, .42f, .26f}, sat(l * 2)), vec3{.97f, .90f, .74f}, sat(l * 2 - 1)), 1); }
    c.frame(M - 2, M - 2, N - M + 2, N - M + 2, 2, {.55f, .46f, .33f}, .8f); for (int i = 0; i < 7; i++) { const float x = g.r(30, N - 30), y = g.r(30, N - 30); c.line(x, y, x + g.r(-14, 14), y + g.r(10, 60), .8f, {.95f, .88f, .72f}, .35f); } c.grunge(90 + k, .07f);
}
