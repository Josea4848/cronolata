// The player's body: stride, pose, clothes and the silhouette that casts the shadow.
// The feet stay planted in the world and only move by taking a step, so they never slide. Hips, knees and arms
// follow from the feet and the gaze. Each piece of clothing is a single mesh, rebuilt every frame over those bones.
#include <array>
#include "game.hpp"
#include "hands.hpp"
#include "props.hpp"
using namespace pal;

static const float THIGH = .410f, SHIN = .405f, LEG = THIGH + SHIN, BOOT = 1.22f, ANKLE = .095f * BOOT, BALL = .135f, HEEL = .072f, HIP = .925f;
static vec3 fwd(float y) { return {std::sin(y), 0, -std::cos(y)}; }
static vec3 lft(float y) { return {-std::cos(y), 0, -std::sin(y)}; }
static const vec3 UP{0, 1, 0};

// ---------------------------------------------------------------- Rigid part: the foot of the boot (the hands are in hands.cpp)
static float shoeW(float t) { float w = .036f + .013f * smooth(.35f, .70f, t); if (t > .70f) { float q = (t - .70f) / .30f; w *= std::sqrt(std::max(0.f, 1 - q * q)); } if (t < .14f) { float q = 1 - t / .14f; w *= std::sqrt(std::max(0.f, 1 - q * q * .96f)); } return w; }
static float shoeH(float t) { float h = mixf(.112f, .050f, smooth(.26f, .72f, t)); if (t > .74f) { float q = (t - .74f) / .26f; h *= std::pow(std::max(0.f, 1 - q * q), .42f); } if (t < .10f) h *= std::sqrt(std::max(.02f, 1 - (1 - t / .10f) * (1 - t / .10f))); return h; }
static float shoeZ(float t) { return -.080f + .272f * t; }
static void boot(Props& b) {  // origin at the ankle, sole at y = -.095
    const vec3 lt{.36f, .19f, .10f}; const float y0 = -.072f, A = .095f;
    b.mat(lt, M_SKIN, .42f, 0, 0, .45f); b.skin(44, 26, [&](float t, float w) { float a = PI * w, s = std::sin(a); return vec3{shoeW(t) * std::cos(a), y0 + shoeH(t) * std::pow(s, .72f), shoeZ(t)}; }, true);
    b.mat(lt * .74f, M_SKIN, .34f, 0, 0, .4f); b.skin(16, 24, [&](float u, float w) { float t = .775f + .222f * u, a = PI * w; return vec3{(shoeW(t) + .0018f) * std::cos(a), y0 + (shoeH(t) + .0020f) * std::pow(std::sin(a), .72f), shoeZ(t) + .0015f}; }, true);  // toe cap
    b.skin(10, 24, [&](float u, float w) { float t = .005f + .17f * u, a = PI * w; return vec3{(shoeW(t) + .0018f) * std::cos(a), y0 + (shoeH(t) * .62f + .0018f) * std::pow(std::sin(a), .5f), shoeZ(t) - .0015f}; }, true);  // heel counter
    b.skin(5, 24, [&](float u, float w) { const float t = .005f, a = PI * w; return vec3{(shoeW(t) + .0018f) * std::cos(a) * u, y0 + (shoeH(t) * .62f + .0018f) * std::pow(std::sin(a), .5f) * u, shoeZ(t) - .0015f - .0040f * (1 - u * u)}; }, true);  // the round end that closes it behind
    b.mat({.72f, .60f, .40f}, M_PAINT, .8f, 0, 0, .3f); b.skin(2, 48, [&](float u, float w) { float a = 2 * PI * w, t = .5f + .5f * std::sin(a), c = std::cos(a); float x = (shoeW(t) + .0075f) * (c < 0 ? -1.f : 1.f); if (std::fabs(c) < .04f) x *= std::fabs(c) / .04f; return vec3{x, y0 - .003f + u * .0065f, shoeZ(t) + (t - .5f) * .012f}; }, false);  // stitched welt
    b.mat({.085f, .065f, .05f}, M_PAINT, .85f, 0, 0, .3f); b.skin(4, 48, [&](float u, float w) { float a = 2 * PI * w, t = .5f + .5f * std::sin(a), k = u < .5f ? 1.f : mixf(1, .82f, (u - .5f) * 2); float x = (shoeW(t) + .0062f) * (std::cos(a) < 0 ? -1.f : 1.f) * k; if (std::fabs(std::cos(a)) < .04f) x *= std::fabs(std::cos(a)) / .04f; float lift = t > .30f && t < .55f ? .010f * std::sin(PI * (t - .30f) / .25f) : 0; return vec3{x, u < .5f ? mixf(-A + lift, y0 + .003f, u * 2) : y0 + .003f, shoeZ(t) + (t - .5f) * .010f * k}; }, false);  // sole
    b.skin(30, 6, [&](float t, float w) { const float lift = t > .30f && t < .55f ? .010f * std::sin(PI * (t - .30f) / .25f) : 0; return vec3{(shoeW(t) + .0060f) * (1 - 2 * w), -A + lift, shoeZ(t) + (t - .5f) * .010f}; }, true);  // underside, with its tread
    b.mat({.055f, .042f, .033f}, M_PAINT, .9f, 0, 0, .3f); for (float t : {.08f, .15f, .22f, .60f, .67f, .74f, .81f, .88f}) b.box({0, -A - .0008f, shoeZ(t)}, {1.75f * shoeW(t), .0040f, .0075f}, .001f);
    auto top = [&](float t, float x) { float w = shoeW(t), c = clampf(x / w, -1, 1); return vec3{x, y0 + shoeH(t) * std::pow(std::sqrt(1 - c * c), .72f) + .0026f, shoeZ(t)}; };
    b.mat(lt * .55f, M_SKIN, .6f, 0, 0, .3f); b.skin(14, 6, [&](float u, float w) { return top(mixf(.30f, .62f, u), mixf(-.013f, .013f, w)) - vec3{0, .0012f, 0}; }, true);  // tongue
    for (int i = 0; i < 5; i++) { float t = .34f + i * .058f; b.mat({.90f, .84f, .68f}, M_FABRIC, .9f, 0, 0, .3f); for (int s = -1; s <= 1; s += 2) b.tube({top(t, s * .019f), top(t + .02f, 0) + vec3{0, .0018f, 0}, top(t + .045f, -s * .019f)}, .0027f, 6); b.mat(brass, M_BRASS, .3f, 1, 0, .3f); for (int s = -1; s <= 1; s += 2) b.sphere(top(t, s * .0205f), {.0036f, .0024f, .0036f}, 8); }
}
void buildBoot(Props& b) { boot(b); }

// ---------------------------------------------------------------- Stride
float Game::stride(float v) const { float fc = sat(dot(goDir, fwd(s.yaw))); return mixf(.84f, 1, fc) * (v < 1.4f ? mixf(.50f, .72f, v / 1.4f) : v < 3.1f ? mixf(.72f, 1.06f, (v - 1.4f) / 1.7f) : mixf(1.06f, 1.55f, sat((v - 3.1f) / 2.3f))); }
static float duty(float v) { return v < 1.4f ? .60f : v < 3.1f ? mixf(.60f, .36f, (v - 1.4f) / 1.7f) : mixf(.36f, .27f, sat((v - 3.1f) / 2.3f)); }  // part of the cycle in which the foot is on the ground
// The body sits behind the eyes, like a real one; with a wider field of view it moves further back, so the neck stays out of frame.
float Game::bodyBack() const { return -.25f - .06f * sat((cfg.fov - 75) / 30.f); }
vec3 ankleOf(const Foot& f) {  // the heel rises by turning on the ball of the foot; the toe rises by turning on the heel
    float c = std::cos(f.pitch), s = std::sin(f.pitch), z = f.pitch > 0 ? BALL - BALL * c + ANKLE * s : -HEEL + HEEL * c + ANKLE * s, y = f.pitch > 0 ? ANKLE * c + BALL * s : ANKLE * c - HEEL * s; return f.p + fwd(f.yaw) * z + UP * y;
}
void Game::stepBody() {
    const float sp = length(vec2{vel.x, vel.z}); const bool mv = sp > .35f && ground; const vec3 at = pos(), base = at + fwd(s.yaw) * bodyBack();
    airT = ground ? 0 : airT + dt; const bool air = airT > .07f || (!ground && vel.y > 1); airK = damp(airK, air ? 1.f : 0.f, air ? 10 : 18, dt); gait = damp(gait, mv ? 1.f : 0.f, 9, dt); spd = damp(spd, sp, 10, dt);
    if (sp > .2f) { vec3 v{vel.x / sp, 0, vel.z / sp}; goDir = dot(goDir, v) < -.6f ? v : normalize(mix(goDir, v, 1 - std::exp(-12 * dt))); }
    float want = s.yaw; if (mv) { vec3 v{vel.x, 0, vel.z}; float a = std::atan2(-dot(v, lft(s.yaw)), dot(v, fwd(s.yaw))); if (a > PI / 2 + .2f) a -= PI; else if (a < -PI / 2 - .2f) a += PI; want = s.yaw + clampf(a, -.70f, .70f); turning = true; }  // sideways, the hips turn a little towards where the player is going
    float df = wrapPi(want - hipYaw); if (std::fabs(df) > .50f) turning = true; if (turning) { hipYaw += df * (1 - std::exp(-9 * dt)); if (!mv && std::fabs(df) < .04f) turning = false; } hipYaw = wrapPi(s.yaw + clampf(wrapPi(hipYaw - s.yaw), -.80f, .80f));
    const vec3 L = lft(hipYaw), F = fwd(hipYaw); auto side = [](int k) { return k ? -1.f : 1.f; }; auto rest = [&](int k) { return base + L * (side(k) * .100f) + F * (.025f + side(k) * .022f); }; auto restYaw = [&](int k) { return hipYaw - side(k) * .12f; };
    auto far = [&](int k) { vec3 d = foot[k].p - base; return length(vec2{d.x, d.z}) > 1.3f || std::fabs(d.y) > 1.2f; }; if (!bodyOk || far(0) || far(1)) { for (int k = 0; k < 2; k++) { foot[k] = Foot(); foot[k].p = rest(k); foot[k].yaw = restYaw(k); } bodyOk = true; hipY = HIP; }
    auto lift = [](Foot& f, int n, float T) { f.f = f.p; f.fy = f.yaw; f.lp = f.pitch; f.t = 0; f.n = n; f.T = T; };
    const bool braking = wish < sp * .5f;  // key released: the body only travels a little further, and the foot already lands under it
    const float jog = sat((spd - 1.4f) / 1.7f), run = sat((spd - 3.1f) / 2.3f), stl = stride(spd), du = duty(spd), sw = 2 * (1 - du), front = std::min(.31f, .37f * du * 2 * stl), land = mixf(.26f, .12f, jog) * (1 - run); auto along = [&](const Foot& f) { return dot(goDir, fwd(f.yaw)); };  // 1: forwards; -1: backwards
    if (air) { for (int k = 0; k < 2; k++) { vec3 q = base + L * (side(k) * .10f) + F * (k ? -.14f : .10f); q.y = at.y + (k ? .17f : .05f); float a = 1 - std::exp(-12 * dt); foot[k].p += (q - foot[k].p) * a; foot[k].yaw += wrapPi(restYaw(k) - foot[k].yaw) * a; foot[k].pitch += ((k ? .80f : .30f) - foot[k].pitch) * a; foot[k].t = 1; foot[k].n = -1; } wasAir = true; }
    else {
        if (wasAir) { wasAir = false; for (int k = 0; k < 2; k++) { Foot& f = foot[k]; lift(f, -1, mv ? .05f : .09f); f.to = mv ? base + L * (side(k) * .06f) + goDir * front : f.p; f.to.y = at.y; f.ty = f.yaw; f.h = 0; }
            if (mv) { float n = std::ceil(stepPh); if ((long)n & 1) n += 1; stepPh = n + .02f; lift(foot[1], (int)n + 1, 0); foot[1].span = .98f; } }  // landing while running: the left foot takes the weight and the right one continues the stride
        if (mv && !wasMv && foot[0].t >= 1 && foot[1].t >= 1) stepPh = std::floor(stepPh) + .2f; wasMv = mv;
        for (int k = 0; k < 2; k++) { Foot& f = foot[k]; float n = std::floor(stepPh) + 1; if (((long)n & 1) != k) n += 1; const float rem = n - stepPh;
            if (mv) {
                const vec3 gap = base - f.p; if (f.t >= 1 && (rem < sw || (dot(gap, goDir) > 0 ? mixf(.47f, .60f, sat(along(f) * 1.3f)) : .62f) < length(vec2{gap.x, gap.z}))) { lift(f, (int)n, 0); f.span = std::max(rem, .3f); } else if (f.t < 1 && f.n < 0) { f.t = std::min(1.f, f.t + dt / f.T); if (f.t >= 1) f.p = f.to; }
                if (f.t < 1 && f.n >= 0) { if (f.n != (int)n) { f.p = f.to; f.yaw = f.ty; f.pitch = along(f) > 0 ? -land * along(f) : -.30f * along(f); f.t = 1; f.fr = front; }
                    else { f.t = sat(1 - rem / f.span); vec3 perp = L - goDir * dot(L, goDir); perp = length(perp) > .15f ? normalize(perp) : L; f.to = base + goDir * (braking ? std::min(rem * stl, sp / 12) + .06f : rem * stl + front) + perp * (side(k) * mixf(.085f, .060f, run)); f.to.y = at.y; f.ty = hipYaw - side(k) * .07f; f.h = mixf(mixf(.045f, .090f, jog), .20f, run); } }
            } else { if (f.t < 1) { if (f.n >= 0) lift(f, -1, .24f); if (f.h > 0 || f.T > .1f) { f.to = rest(k); f.ty = restYaw(k); f.h = std::min(f.h, .05f); } f.t = std::min(1.f, f.t + dt / f.T); if (f.t >= 1) { f.p = f.to; f.yaw = f.ty; } } }
            if (f.t < 1) { float t = f.t, e = .35f * t + .65f * t * t * (3 - 2 * t), fc = along(f), kick = f.n < 0 ? .18f : mixf(mixf(.70f, 1.0f, jog), 1.35f, run) * std::max(.20f, fc), end = f.n < 0 ? 0 : fc > 0 ? -land * fc : -.30f * fc; f.p = mix(f.f, f.to, e) + UP * (f.h * std::sin(PI * t)); f.yaw = f.fy + wrapPi(f.ty - f.fy) * e; f.pitch = mixf(mixf(f.lp, std::max(kick, f.lp), smooth(0, .32f, t)), end, smooth(.34f, .96f, t)); }
            else { float b = dot(base - f.p, goDir), fc = along(f), q = !mv ? 0 : b > 0 ? (fc > 0 ? .95f : .36f) * fc * smooth(.10f, .46f, b) : (fc > 0 ? -land : -.30f) * fc * smooth(.08f, f.fr + .01f, -b); f.pitch = mv ? mixf(f.pitch, q, 1 - std::exp(-40 * dt)) : damp(f.pitch, 0, 14, dt); } }
        if (!mv) { int w = -1; float bad = 1; for (int k = 0; k < 2; k++) { if (foot[k].t < 1) continue; vec3 d = foot[k].p - rest(k); float e = std::max(length(vec2{d.x, d.z}) / .10f, std::fabs(wrapPi(foot[k].yaw - restYaw(k))) / .38f); if (e > bad) bad = e, w = k; } if (w >= 0 && (foot[1 - w].t >= 1 || (bad > 2.5f && foot[1 - w].t > .45f))) { lift(foot[w], -1, .30f); foot[w].to = rest(w); foot[w].ty = restYaw(w); foot[w].h = .05f; } }
    }
    // Hips: they stay high, with the supporting leg almost straight, and only drop enough for the foot to reach the ground instead of sliding.
    // The incoming foot already counts: the body lowers before contact, with no jolt.
    const float st = std::cos(stepPh * PI); hipA = hipYaw + .13f * gait * st; const vec3 A = lft(hipA); pel = base - A * (.014f * gait * std::sin(stepPh * PI) * (1 - run));
    float hy = HIP - gait * mixf(mixf(.004f, .012f, jog), .050f, run) - gait * mixf(.004f, .016f, jog) * (.5f + .5f * std::cos((stepPh - .15f) * 2 * PI)) - landT * .11f, hard = 9; legErr = 0; const float m = LEG * .9975f;
    for (int k = 0; k < 2; k++) { Foot& f = foot[k]; f.ank = ankleOf(f); if (air) continue; vec3 h = pel + A * (side(k) * .092f); if (f.t >= 1) { vec3 q = h - f.ank; hard = std::min(hard, f.ank.y - at.y + std::sqrt(std::max(0.f, m * m - q.x * q.x - q.z * q.z))); } else if (mv && f.n >= 0) hy = mixf(hy, std::min(hy, .112f + std::sqrt(m * m - front * front)), smooth(.40f, 1, f.t) * (braking ? 0.f : 1.f)); }
    hipY = std::max(std::min(damp(hipY, std::min(hy, hard), 26, dt), hard), .70f); pel.y = at.y + hipY;
    if (!air) for (int k = 0; k < 2; k++) if (foot[k].t >= 1) legErr = std::max(legErr, length(pel + A * (side(k) * .092f) - foot[k].ank) - LEG * .9985f);
}

// ---------------------------------------------------------------- Clothes rebuilt every frame
struct Curve { std::vector<vec4> k; vec3 at(float x) const { size_t i = 0; while (i + 2 < k.size() && x > k[i + 1].x) i++; float t = sat((x - k[i].x) / (k[i + 1].x - k[i].x)); auto q = [&](float a, float b, float c, float d) { return b + .5f * t * (c - a + t * (2 * a - 5 * b + 4 * c - d + t * (3 * (b - c) + d - a))); }; const vec4 &b = k[i], &c = k[i + 1], &a = i ? k[i - 1] : b, &d = i + 2 < k.size() ? k[i + 2] : c; return {q(a.y, b.y, c.y, d.y), q(a.z, b.z, c.z, d.z), q(a.w, b.w, c.w, d.w)}; } };
static float spow(float v, float e) { return std::copysign(std::pow(std::fabs(v), e), v); }
struct Sew {  // sewing: writes grids of points into the mesh, always in the same order, and finds the normals from the neighbors
    Cloth& c; vec3 o; float sc; vec3 about; bool first; float seed = 0; vec3 axis{}; float squash = 1;  // squash: the same flattening that viewBasis applies to the hand when the field of view changes
    std::vector<vec3> g, n;
    Sew(Cloth& c, vec3 o, float sc, vec3 about) : c(c), o(o), sc(sc), about(about), first(c.d.i.empty()) { c.n = 0; }
    // What does not change between frames (creases, noise, sine and cosine of each point) is computed once and stored in the order it is requested.
    size_t mi = 0; using Keep = std::array<float, 8>; template <class F> const Keep& keep(F f) { if (mi == c.memo.size()) c.memo.push_back(f()); return c.memo[mi++]; }
    template <class F> void sheet(int nu, int nv, vec3 col, MatId id, float rough, F f, bool closed = true, vec3 out = {}) {  // f(u, v, shade, uv) returns the point
        const int w = nv + 1; g.resize((nu + 1) * w); n.resize(g.size()); const size_t b = c.n; if (c.d.v.size() < b + g.size()) c.d.v.resize(b + g.size());
        for (int i = 0; i <= nu; i++) for (int j = 0; j <= nv; j++) { float sh = 1, metal = id == M_BRASS ? 1.f : 0.f; vec2 uv{}; vec3 P = f((float)i / nu, (float)j / nv, sh, uv); if (squash != 1) P += axis * (dot(P - about, axis) * (squash - 1)); g[i * w + j] = P; Vtx& q = c.d.v[b + i * w + j]; auto b8 = [](float x) { return (uint8_t)(sat(x) * 255 + .5f); }; if (first) { q.m[0] = id; q.m[1] = b8(rough); q.m[2] = b8(metal); q.m[3] = b8(.35f); q.uv = {uv.x + seed, uv.y + seed * 1.7f}; q.c[3] = 0; } q.c[0] = b8(col.x * sh); q.c[1] = b8(col.y * sh); q.c[2] = b8(col.z * sh); }
        vec3 mid{}; for (auto& p : g) mid += p; mid = mid / (float)g.size(); float sg = 0;
        for (int i = 0; i <= nu; i++) for (int j = 0; j <= nv; j++) { vec3 du = g[std::min(nu, i + 1) * w + j] - g[std::max(0, i - 1) * w + j], dv = closed ? g[i * w + (j + 1) % nv] - g[i * w + (j + nv - 1) % nv] : g[i * w + std::min(nv, j + 1)] - g[i * w + std::max(0, j - 1)]; vec3 m = cross(du, dv); n[i * w + j] = m; vec3 r{}; if (closed) { for (int q = 0; q < 4; q++) r += g[i * w + q * nv / 4]; r = g[i * w + j] - r / 4; } else r = dot(out, out) > 0 ? out : g[i * w + j] - mid; sg += dot(m, r); }
        for (size_t k = 0; k < g.size(); k++) { vec3 m = n[k] * (sg < 0 ? -1.f : 1.f); if (length(m) < 1e-10f) { size_t z = k + w < g.size() ? k + w : k - w; m = n[z] * (sg < 0 ? -1.f : 1.f); } c.d.v[b + k].n = normalize(m); c.d.v[b + k].p = about + (g[k] - about) * sc - o; }
        if (first) for (int i = 0; i < nu; i++) for (int j = 0; j < nv; j++) { uint32_t a = (uint32_t)b + i * w + j, d = a + w; if (sg < 0) for (uint32_t x : {a, a + 1, d + 1, a, d + 1, d}) c.d.i.push_back(x); else for (uint32_t x : {a, d, d + 1, a, d + 1, a + 1}) c.d.i.push_back(x); }
        c.n += g.size(); seed += .37f;
    }
    void tube(const std::vector<vec3>& p, float r, vec3 col, MatId id, float rough) { const int m = (int)p.size() - 1; sheet(m * 3, 6, col, id, rough, [&](float u, float v, float&, vec2& uv) { float x = u * m; int i = std::min(m - 1, (int)x); float t = x - i; vec3 a = p[std::max(0, i - 1)], b = p[i], c = p[i + 1], d = p[std::min(m, i + 2)], q = b + (c - a) * (.5f * t) + (a * 2 - b * 5 + c * 4 - d) * (.5f * t * t) + ((b - c) * 3 + d - a) * (.5f * t * t * t), T = normalize(mix(c - a, d - b, t)), X = normalize(cross(T, std::fabs(T.y) < .9f ? UP : vec3{1, 0, 0})), Y = cross(T, X); float an = 2 * PI * v; uv = {v * r * 6, u * .1f}; return q + (X * std::cos(an) + Y * std::sin(an)) * r; }); }
    void knob(vec3 p, vec3 nn, float r, vec3 col, MatId id, float rough) { vec3 X = normalize(cross(nn, std::fabs(nn.y) < .9f ? UP : vec3{1, 0, 0})), Y = cross(nn, X); sheet(4, 10, col, id, rough, [&](float u, float v, float&, vec2&) { float a = 2 * PI * v, q = u * PI / 2; return p + (X * std::cos(a) + Y * std::sin(a)) * (r * std::cos(q)) + nn * (r * .55f * std::sin(q)); }); }
};
static void sendCloth(Cloth& c) { c.g.stream(c.d); }

static vec3 bend2(vec3 a, vec3 b, float l1, float l2, vec3 pole, float* err = nullptr) {  // finds the elbow or the knee
    vec3 d = b - a; float L = length(d), m = l1 + l2; if (L > m * .999f) { if (err) *err = std::max(*err, L - m); return a + d * (l1 / m); } d = d / L; float x = (l1 * l1 - l2 * l2 + L * L) / (2 * L); vec3 q = pole - d * dot(pole, d); return a + d * x + normalize(q) * std::sqrt(std::max(0.f, l1 * l1 - x * x)); }
struct Limb {  // double bone with a rounded bend; s is the distance from the root
    vec3 a, k, b, side; float l1, l2, r; vec3 d1, d2;
    Limb(vec3 a, vec3 k, vec3 b, vec3 pole, float r) : a(a), k(k), b(b), l1(length(k - a)), l2(length(b - k)), r(r) { d1 = (k - a) / l1; d2 = (b - k) / l2; vec3 d = normalize(b - a); side = normalize(cross(pole - d * dot(pole, d), d)); }
    vec3 at(float s, vec3& T) const { float q = s - l1; if (q < -r) { T = d1; return a + d1 * s; } if (q > r) { T = d2; return k + d2 * q; } float t = (q + r) / (2 * r); T = normalize(mix(d1, d2, t)); vec3 p = k - d1 * r, e = k + d2 * r; return p * ((1 - t) * (1 - t)) + k * (2 * t * (1 - t)) + e * (t * t); }
    mutable float ls = -99; mutable vec3 lc, lf;  // the current ring: its points share the same center
    vec3 pt(float s, float sn, float cs, float rx, float rz) const { if (s != ls) { vec3 T; lc = at(s, T); lf = normalize(cross(T, side)); ls = s; } return lc + side * (sn * rx) + lf * (cs * rz); }
    float flex() const { return 1 - sat(dot(d1, d2)); }
};

// From shoulder to hand in a single curve. Its end follows the wrist, so the sleeve never comes apart from the glove, wherever the player looks.
// x measures the arm at rest: 0 at the shoulder, UA at the elbow and ARM_L at the wrist. If the hand is further away, the curve stretches.
static const float UA = .285f, FA = .262f, ARM_L = UA + FA;
struct Arm {
    static constexpr int N = 60; static constexpr float X0 = -.066f, X1 = .580f; std::array<vec3, N + 1> p, u, w; float flex; mutable float lx = -99; mutable vec3 lp, lu, lw;
    Arm(vec3 sh, vec3 el, vec3 wr, vec3 hy, vec3 hx) {  // hy: from the wrist to the fingers; hx: the width of the hand
        const float ST = .078f; const vec3 we = wr - hy * ST;  // the stretch inside the cuff is straight, along the axis of the hand
        const vec3 d1 = normalize(el - sh), d2 = normalize(we - el); const float l1 = length(el - sh), l2 = length(we - el), R = .055f, L = l2 - R; flex = 1 - sat(dot(d1, d2));
        for (int i = 0; i <= N; i++) { float x = X0 + (X1 - X0) * i / N; if (x > ARM_L - ST) { p[i] = wr + hy * (x - ARM_L); continue; } float s = x < UA ? x / UA * l1 : l1 + (x - UA) / (FA - ST) * l2, q = s - l1; if (q < -R) { p[i] = sh + d1 * s; continue; } vec3 e = el + d2 * R; if (q < R) { float t = (q + R) / (2 * R); vec3 a = el - d1 * R; p[i] = a * ((1 - t) * (1 - t)) + el * (2 * t * (1 - t)) + e * (t * t); continue; }
            float t = (q - R) / L, t2 = t * t, t3 = t2 * t; p[i] = e * (2 * t3 - 3 * t2 + 1) + d2 * (L * (t3 - 2 * t2 + t)) + we * (3 * t2 - 2 * t3) + hy * (L * .9f * (t3 - t2)); }
        vec3 S = cross(d1, d2); if (length(S) < .02f) S = cross(d1, std::fabs(d1.y) < .9f ? UP : vec3{1, 0, 0}); S = normalize(S); auto T = [&](int i) { return normalize(p[std::min(N, i + 1)] - p[std::max(0, i - 1)]); };
        for (int i = 0; i <= N; i++) { vec3 t = T(i); S = normalize(S - t * dot(S, t)); u[i] = S; } const int iw = (int)((ARM_L - X0) / (X1 - X0) * N); const vec3 tw = T(iw); float a = std::atan2(dot(cross(u[iw], hx), tw), dot(u[iw], hx)); if (a > PI / 2) a -= PI; if (a < -PI / 2) a += PI;
        for (int i = 0; i <= N; i++) { vec3 t = T(i), v = cross(t, u[i]); float b = a * smooth(UA - .02f, ARM_L - .05f, X0 + (X1 - X0) * i / N); u[i] = u[i] * std::cos(b) + v * std::sin(b); w[i] = cross(t, u[i]); }
    }
    vec3 pt(float x, float sn, float cs, float rx, float rz) const { if (x != lx) { lx = x; float f = clampf((x - X0) / (X1 - X0), 0, .9999f) * N; int i = (int)f; f -= i; lp = mix(p[i], p[i + 1], f); lu = mix(u[i], u[i + 1], f); lw = mix(w[i], w[i + 1], f); } return lp + lu * (sn * rx) + lw * (cs * rz); }
};

// ---------------------------------------------------------------- Pose and drawing
void Game::poseBody(std::vector<DynItem>& o, const Camera& cam) {
    R.bodyN = 0; if (mode == G_MENU || mode == G_CREDITS || (mode == G_FILM && !arriving()) || endT >= 0 || (freeCam && !showBody) || !bodyOk) return; R.bodyK = 1 - sat(zoom * 2); if (R.bodyK <= 0) return;
    Camera c = cam; if (freeCam) { freeCam = false; c = camera(); freeCam = true; }
    const float jog = sat((spd - 1.4f) / 1.7f), run = sat((spd - 3.1f) / 2.3f), st = std::cos(stepPh * PI), hy = hipA, cy = s.yaw - .10f * gait * st + clampf(wrapPi(hipYaw - s.yaw), -.8f, .8f) * .18f;
    const vec3 at = pos(), base{pel.x, at.y, pel.z}, chest = pel + UP * (.465f - .012f * run * gait) + fwd(cy) * (gait * mixf(.010f, .075f, .45f * jog + .55f * run) * std::max(-.2f, dot(goDir, fwd(cy)))) + UP * (.0025f * std::sin(time * 1.7f));
    vec3 hip[2], knee[2], ank[2], toe[2]; for (int k = 0; k < 2; k++) { float sd = k ? -1.f : 1.f; const Foot& f = foot[k]; hip[k] = pel + lft(hy) * (sd * .092f); ank[k] = f.ank; vec3 pole = normalize(fwd(hy) + fwd(f.yaw) * .8f + lft(hy) * (sd * .10f) + UP * .25f), d = ank[k] - hip[k]; float L = length(d); if (L > LEG * .9985f) { ank[k] = hip[k] + d * (LEG * .9985f / L); } knee[k] = bend2(hip[k], ank[k], THIGH, SHIN, pole); toe[k] = ank[k] + fwd(f.yaw) * (std::cos(f.pitch) * .15f) + UP * (-.062f - std::sin(f.pitch) * .15f); }
    // Arms: the right one swings against the leg; the left one carries the Tin, on the same line of sight as the hand shown on screen
    float away = 1; const bool cell = cellA > 0; mat4 CP; cartPose(c, CP, away); const mat4 LM = lataPose(c); const bool ins = !cell && cartT >= 0 && away < 1, hold = !cell && !ins && holdA > 0, torch = !cell && !ins && !hold && torchA > 0, busy = cell || ins || hold || torch;
    // What is in the hands: item held, hand pose and where the forearm goes, in camera space
    const mat4 V = viewBasis(c), RM = cell ? cellPose(c) * translate({0, .279f, 0}) : ins ? CP : hold ? holdPlace(c) : torchPose(c); const HandPose RH = cell ? HAND_GRIP : ins ? HAND_PINCH : hold ? HandPose(holdPose()) : HAND_TORCH; const mat4 HM[2] = {LM * handAt(HAND_LATA), RM * handAt(RH)};
    vec3 sh[2], el[2], wr[2], hy2[2], hx2[2], ev[2]; const vec3 eyeP = c.pos; auto full = [&](vec3 p) { return eyeP + (p - eyeP) / .3f; };
    for (int k = 0; k < 2; k++) { float sd = k ? -1.f : 1.f, sw = gait * mixf(mixf(.30f, .42f, jog), .72f, run) * (k ? st : -st), fx = mixf(.22f, mixf(.22f, mixf(.95f, 1.45f, run), jog), gait) + .35f * std::max(0.f, sw) + .5f * airK; vec3 X = lft(cy) * sd, Z = fwd(cy); sh[k] = chest + X * .168f - UP * .014f - Z * .008f; float a = sw - .10f * jog * gait; vec3 u = normalize(UP * -std::cos(a) + Z * std::sin(a) + X * (.36f + .20f * airK)); el[k] = sh[k] + u * UA; float b = a + fx; wr[k] = el[k] + normalize(UP * -std::cos(b) + Z * std::sin(b) - X * (.05f + .30f * jog * gait)) * FA; ev[k] = el[k]; hy2[k] = normalize(wr[k] - el[k]); const vec3 f = (UP * std::sin(b) + Z * std::cos(b)) * sd; hx2[k] = normalize(f - hy2[k] * dot(f, hy2[k])); }  // the thumb turns with the elbow: forwards with the arm hanging, upwards with it bent
    // Busy hand: from the front, the forearm follows the camera along with the hand; looking down, it comes out of the actual shoulder
    auto carry = [&](int k, vec3 fore, float still) { const mat4& H = HM[k]; wr[k] = full(xpoint(H, {0, 0, 0})); hy2[k] = normalize(xdir(H, {0, 1, 0})); hx2[k] = normalize(xdir(H, {1, 0, 0})); const float sd = k ? -1.f : 1.f; float L = length(wr[k] - sh[k]), q = std::max(1.f, L / ARM_L * 1.01f); el[k] = bend2(sh[k], wr[k], UA * q, FA * q, UP * -1.f + lft(s.yaw) * (.55f * sd) - fwd(s.yaw) * .32f); vec3 d = mix(normalize(xdir(V, normalize(fore))), normalize(el[k] - wr[k]), smooth(-.30f, -.92f, c.dir.y) * (1 - still)); d = normalize(d);
        const vec3 ax = hy2[k] * -1.f; const float cs = dot(d, ax), M = .70f; if (cs < std::cos(M)) { vec3 sd2 = d - ax * cs; if (length(sd2) < 1e-3f) sd2 = lft(s.yaw) * sd; d = ax * std::cos(M) + normalize(sd2) * std::sin(M); }  // no wrist bends more than about 40 degrees
        ev[k] = wr[k] + d * (FA * 1.15f); };
    if (s.device) carry(0, mix(vec3{-.16f, -.62f, .74f}, vec3{-.34f, -.80f, .50f}, raise), raise); if (busy) carry(1, cell ? vec3{.42f, -.62f, .66f} : ins ? vec3{.60f, -.62f, .50f} : vec3{.34f, -.66f, .66f}, ins ? 1.f : 0.f);

    // Silhouette: legs first (the foot itself ignores those six), then torso, head, arms and the Tin
    auto cap = [&](vec3 a, vec3 b, float r) { if (R.bodyN < 20) { R.bodyA[R.bodyN] = {a.x, a.y, a.z, r}; R.bodyB[R.bodyN++] = {b.x, b.y, b.z, 0}; } };
    for (int k = 0; k < 2; k++) cap(hip[k], knee[k], .084f); for (int k = 0; k < 2; k++) cap(knee[k], ank[k], .064f); for (int k = 0; k < 2; k++) cap(ank[k] - fwd(foot[k].yaw) * .05f + UP * -.062f, toe[k], .050f);
    for (int k = -1; k <= 1; k += 2) cap(pel + lft(hy) * (k * .070f) - UP * .06f, chest + lft(cy) * (k * .072f) - UP * .09f, .108f); cap(sh[0] - lft(cy) * .02f - UP * .012f, sh[1] + lft(cy) * .02f - UP * .012f, .060f);
    cap(chest + UP * .02f, chest + UP * .18f + fwd(cy) * .02f, .050f); cap(chest + UP * .218f + fwd(cy) * .035f, chest + UP * .268f + fwd(cy) * .040f, .097f);
    for (int k = 0; k < 2; k++) { cap(sh[k], el[k], .050f); cap(el[k], wr[k], .042f); cap(wr[k], wr[k] + hy2[k] * .085f, .040f); }  // upper arm, forearm and hand
    if (s.device) for (float y : {-.046f, .046f}) cap(full(xpoint(LM, {-.080f, y, -.045f})), full(xpoint(LM, {.080f, y, -.045f})), .056f);  // the Tin, as a box
    if (cell) cap(full(xpoint(RM, {0, -.245f, 0})), full(xpoint(RM, {0, -.080f, 0})), .072f); else if (hold && holding(Item(holdK))) cap(full(xpoint(RM, {0, -.030f, 0})), full(xpoint(RM, {0, .050f, 0})), .040f); else if (torch) cap(full(xpoint(RM, {0, -.065f, 0})), full(xpoint(RM, {0, .060f, -.010f})), .021f);
    vec3 mid = base + UP * .90f + fwd(s.yaw) * .08f; R.bodyS = {mid.x, mid.y, mid.z, .60f};

    const vec3 pant{.55f, .46f, .33f}, coat{.36f, .37f, .26f}, hide{.36f, .19f, .10f}, strap{.27f, .16f, .09f}; const float ARM = freeCam ? 1.f : .3f, SQ = std::tan(rad(75) / 2) / std::tan(c.fov / 2);
    // ---- left arm: drawn close to the eye, at the scale of the hand holding the Tin, so it never goes through a wall
    auto sleeve = [&](Sew& w, int k) { auto un = [&](vec3 d) { return d + w.axis * (dot(d, w.axis) * (1 / w.squash - 1)); }; auto up = [&](vec3 p) { return eyeP + un(p - eyeP); }; const Arm l(up(sh[k]), up(ev[k]), up(wr[k]), normalize(un(hy2[k])), normalize(un(hx2[k]))); const float fl = l.flex; static const Curve rad{{{-.066f, .004f, .004f, 0}, {-.062f, .024f, .024f, 0}, {-.050f, .043f, .043f, 0}, {-.030f, .058f, .058f, 0}, {.0f, .067f, .070f, 0}, {.04f, .069f, .073f, 0}, {.10f, .064f, .068f, 0}, {.20f, .058f, .061f, 0}, {.285f, .055f, .058f, 0}, {.36f, .0535f, .0525f, 0}, {.43f, .0495f, .0445f, 0}, {.462f, .0425f, .0345f, 0}, {.482f, .0350f, .0255f, 0}}};
        auto pt = [&, fl](float x, float a, float out, float& shd) { const auto& m = w.keep([&]() -> Sew::Keep { vec3 r = rad.at(x); float g = std::exp(-(x - .285f) * (x - .285f) / .0045f), in = .5f + .5f * std::cos(a), n = vnoise(std::cos(a) * 1.4f + 7 * k + x * 9, std::sin(a) * 1.4f + 3) - .5f, cf = smooth(.36f, .45f, x) * smooth(.480f, .462f, x), sp = std::sin(x * 74 + 2 * a + 1.6f * std::sin(a * 2 + k)) * smooth(.30f, .36f, x) * smooth(.47f, .43f, x);
                return {std::sin(a), std::cos(a), r.x, r.y, .012f * n * smooth(-.02f, .08f, x) * smooth(.48f, .45f, x) + .0032f * std::sin(x * 62 + 2.2f * std::sin(a + k * 2) + 1.3f) * (.3f + .7f * vnoise(x * 14, k * 5.f + 2)) * smooth(.47f, .42f, x) + .0024f * sp + .0022f * cf * std::sin(a * 11 + 3 * n), .0085f * g * (1 - in) * std::sin((x - .285f) * 150 + 1.2f * std::sin(a))}; });
            float d = m[4] + fl * m[5]; shd = 1 + 16 * d; return l.pt(x, m[0], m[1], m[2] + d + out, m[3] + d + out); };
        w.sheet(58, 32, coat, M_CLOTH, .95f, [&](float u, float v, float& q, vec2& uv) { float x = -.066f + .548f * (u < .16f ? u * u * 2.8f + u * .20f : .10368f + (u - .16f) * 1.06705f), a = 2 * PI * v; uv = {v * .36f, x}; return pt(x, a, 0, q); });
        // cuff: a tight band, folded inwards until it touches the glove, leaving no gap
        static const Curve cuff{{{0, .468f, -.0040f, 1}, {.12f, .4695f, .0034f, .92f}, {.20f, .474f, .0042f, 1}, {.45f, .495f, .0044f, 1}, {.68f, .517f, .0042f, 1}, {.76f, .5215f, .0030f, .95f}, {.82f, .5220f, .0000f, .70f}, {.90f, .519f, -.0080f, .42f}, {1, .511f, -.0170f, .30f}}};
        auto band = [&](float u, float a, float out) { vec3 k3 = cuff.at(u); return l.pt(k3.x, std::sin(a), std::cos(a), .0348f + k3.y + out, .0252f + k3.y + out); };
        w.sheet(20, 36, coat * .90f, M_CLOTH, .95f, [&](float u, float v, float& q, vec2& uv) { float a = 2 * PI * v; vec3 k3 = cuff.at(u); uv = {v * .24f, u * .08f}; q = k3.z * (std::fabs(u - .27f) < .02f || std::fabs(u - .63f) < .02f ? .72f : 1.f); return band(u, a, 0); });
        w.sheet(8, 6, coat * .84f, M_CLOTH, .95f, [&](float u, float v, float& q, vec2& uv) { float e = std::min({u, 1 - u, v, 1 - v}), a = mixf(.30f, 1.55f, u); uv = {u * .05f, v * .03f}; q = e < .15f ? .78f : 1; return band(mixf(.34f, .60f, v), a, e < .05f ? -.001f : .0030f); }, false, l.pt(.495f, std::sin(.9f), std::cos(.9f), 1, 1) - l.pt(.495f, 0, 0, 0, 0));  // strap
        w.knob(band(.47f, 1.30f, .0030f), normalize(band(.47f, 1.30f, .02f) - band(.47f, 1.30f, 0)), .0062f, vec3{.24f, .17f, .11f}, M_PAINT, .35f); };
    const mat4 FULL = translate(eyeP) * scale({1 / .3f, 1 / .3f, 1 / .3f}) * translate(eyeP * -1.f); auto held = [&](Part p, const mat4& M) { o.push_back({&part[p], FULL * M, {.3f, 0, 0, 0}, 1, false, 2}); };  // only in photos taken from outside; in play viewModel draws it
    if (s.device && zoom < .5f) { Sew w(cloth[2], at, ARM, eyeP); w.axis = c.dir; w.squash = SQ; sleeve(w, 0); sendCloth(cloth[2]); o.push_back({&cloth[2].g, translate(at), {.3f, 0, 0, 0}, 1, false, 2}); if (freeCam) held(P_LATA, LM), held(P_HAND, HM[0]); }
    if (busy && zoom < .5f) { Sew w(cloth[6], at, ARM, eyeP); w.axis = c.dir; w.squash = SQ; sleeve(w, 1); sendCloth(cloth[6]); o.push_back({&cloth[6].g, translate(at), {.3f, 0, 0, 0}, 1, false, 2}); if (freeCam) { held(cell ? P_GRIP : ins ? P_HANDR : hold ? holdGlove() : P_TORCH0, HM[1]); if (hold) holdItem(RM, [&](Part p, const mat4& L, float, float) { held(p, L); }); if (cell) held(P_CELL, cellPose(c) * scale({.62f, .62f, .62f})); if (torch) held(P_TORCH, RM); } }
    if (!showBody && !arriving() && c.dir.y > -.10f && cloth[0].g.vao) return;  // looking ahead, the body does not show

    // ---- legs: trousers tucked in, boot shaft and laces
    static const Curve lr{{{-.07f, .098f, .104f, 0}, {0, .102f, .110f, 0}, {.12f, .098f, .104f, 0}, {.24f, .090f, .094f, 0}, {.35f, .082f, .086f, 0}, {.41f, .079f, .084f, 0}, {.48f, .078f, .083f, 0}, {.55f, .083f, .090f, 0}, {.595f, .089f, .095f, 0}, {.622f, .084f, .089f, 0}, {.640f, .062f, .066f, 0}}}; const float PE = .640f;
    std::vector<Limb> lg; for (int k = 0; k < 2; k++) { vec3 m = (hip[k] + ank[k]) * .5f, pole = knee[k] - m; if (length(pole) < .02f) pole = fwd(hy); lg.push_back(Limb(hip[k], knee[k], ank[k], pole, .075f)); }
    Sew w(cloth[0], at, 1, eyeP);
    auto leg = [&](int k, float s, float a, float out, float& shd) { const Limb& l = lg[k]; const float fl = l.flex(); const auto& m = w.keep([&]() -> Sew::Keep { vec3 r = lr.at(s); float q = s - THIGH, g = std::exp(-q * q / .0055f), fr = std::max(0.f, std::cos(a)), bk = .5f - .5f * std::cos(a), n = vnoise(std::cos(a) * 1.5f + 11 * k + s * 7, std::sin(a) * 1.5f + 4) - .5f, low = smooth(.42f, .60f, s);
            return {std::sin(a), std::cos(a), r.x, r.y, .016f * n * (.45f + .55f * low) + .0048f * g * fr * fr + (.0035f + .006f * low) * std::sin(s * 58 + 2.4f * std::sin(a + k * 2.1f) + 2 * n) * (.25f + .75f * vnoise(s * 11 + k * 4, a * .8f + 9)), .012f * g * fr * fr + .013f * g * bk * std::sin(q * 125 + 1.4f * std::sin(a)), .10f * bk * g}; });
        float d = m[4] + fl * m[5]; shd = 1 + 15 * d - fl * m[6]; return l.pt(s, m[0], m[1], m[2] + d + out, m[3] + d + out); };
    for (int k = 0; k < 2; k++) { const float sd = k ? -1.f : 1.f; w.sheet(60, 36, pant, M_CLOTH, .95f, [&](float u, float v, float& q, vec2& uv) { float s = -.07f + (PE + .07f) * u, a = 2 * PI * v; uv = {v * .56f, s}; return leg(k, s, a, 0, q); });
        float ao = lg[k].side.x * lft(hy).x + lg[k].side.z * lft(hy).z > 0 ? sd : -sd; auto patch = [&](float a0, float a1, float s0, float s1, float out, vec3 col) { w.sheet(10, 10, col, M_CLOTH, .95f, [&](float u, float v, float& q, vec2& uv) { float e = std::min({u, 1 - u, v, 1 - v}), a = mixf(a0, a1, v), s = mixf(s0, s1, u); uv = {v * .15f, s}; vec3 p = leg(k, s, a, e < .05f ? -.002f : out, q); q *= e < .15f ? .80f : 1; return p; }, false, lg[k].side * std::sin((a0 + a1) / 2) + fwd(hy) * std::cos((a0 + a1) / 2)); };
        patch(ao * PI / 2 - .62f, ao * PI / 2 + .62f, .255f, .395f, .011f, pant * .97f); patch(ao * PI / 2 - .66f, ao * PI / 2 + .66f, .238f, .292f, .017f, pant * .90f);  // side pocket, with a flap
        // shaft: the bottom follows the foot, the top follows the shin
        const Foot& f = foot[k]; vec3 fz = fwd(f.yaw), fx = lft(f.yaw), fu = UP * std::cos(f.pitch) + fz * std::sin(f.pitch); fz = cross(fx, fu); if (dot(fz, fwd(f.yaw)) < 0) fz = fz * -1.f; vec3 su = lg[k].d2 * -1.f, sz = normalize(fz - su * dot(fz, su)), sx = cross(su, sz); if (dot(sx, fx) < 0) sx = sx * -1.f;
        auto shaft = [&](float h, float a, float out) { float t = smooth(-.02f, .10f, h); vec3 ax = normalize(mix(fu, su, t)), z = normalize(mix(fz, sz, t)), x = normalize(mix(fx, sx, t)), p = ank[k] + (h < 0 ? fu * h : mix(fu, su, .5f * t + .5f) * h) - z * mixf(.010f, .004f, t); float rx = mixf(.052f, .066f, smooth(.02f, .19f, h)) + out, rz = mixf(.064f, .071f, smooth(.02f, .19f, h)) + out, cr = .0035f * lg[k].flex() * std::sin(h * 120) * smooth(.09f, .02f, h); (void)ax; return p + x * (std::sin(a) * (rx + cr)) + z * (std::cos(a) * (rz + cr)); };
        w.sheet(20, 32, hide, M_HIDE, .45f, [&](float u, float v, float& q, vec2& uv) { float h = -.030f + .225f * u, a = 2 * PI * v; uv = {v * .40f, h}; q = 1 - .18f * smooth(.03f, -.02f, h); return shaft(h, a, 0); });
        w.sheet(6, 32, hide * .72f, M_HIDE, .5f, [&](float u, float v, float&, vec2& uv) { float a = 2 * PI * v, q = u * PI; uv = {v * .42f, u * .03f}; return shaft(.190f + .010f * std::cos(q), a, .001f + .0075f * std::sin(q)); });  // padded collar
        w.sheet(12, 8, hide * .55f, M_HIDE, .6f, [&](float u, float v, float&, vec2& uv) { float h = .012f + .185f * u; uv = {v * .05f, h}; return shaft(h, mixf(-.26f, .26f, v), .0022f); }, false, sz);
        for (int i = 0; i < 6; i++) { float h = .022f + i * .029f; for (int e = -1; e <= 1; e += 2) w.tube({shaft(h, e * .36f, .003f), shaft(h + .013f, 0, .0072f), shaft(h + .027f, -e * .36f, .003f)}, .0030f, {.90f, .84f, .68f}, M_CLOTH, .9f); for (int e = -1; e <= 1; e += 2) w.knob(shaft(h, e * .40f, .001f), normalize(shaft(h, e * .40f, .02f) - shaft(h, e * .40f, 0)), .0050f, brass, M_BRASS, .3f); }
        o.push_back({&part[P_BOOT], translate(ank[k]) * basis(fx, UP, fwd(f.yaw), {0, 0, 0}) * rotX(f.pitch) * scale({BOOT, BOOT, BOOT}), {.35f, 0, 0, 0}, 1, false, 1}); }
    sendCloth(cloth[0]); o.push_back({&cloth[0].g, translate(at), {.35f, 0, 0, 0}, 1, false, 1});

    // ---- jacket: the hem moves away from the thighs, so they never go through it
    static const Curve tr{{{-.150f, .200f, .128f, .152f}, {-.06f, .194f, .124f, .146f}, {.05f, .176f, .114f, .126f}, {.115f, .160f, .104f, .110f}, {.175f, .168f, .112f, .114f}, {.30f, .186f, .130f, .120f}, {.395f, .190f, .130f, .118f}, {.455f, .184f, .112f, .112f}, {.500f, .150f, .090f, .100f}, {.535f, .098f, .074f, .084f}, {.560f, .074f, .066f, .072f}}};
    Sew j(cloth[1], at, 1, eyeP); float lh = -99; vec3 X, Z, O; struct { vec3 C; float rr; } th[2];
    auto torso = [&](float h, float a, float out, float& shd) {
        if (h != lh) { lh = h; float y = hy + wrapPi(cy - hy) * smooth(.0f, .36f, h); X = lft(y); Z = fwd(y); O = h < 0 ? pel + UP * h : pel + (chest - pel) * (h / .465f); if (h < .09f) for (int k = 0; k < 2; k++) { vec3 A = hip[k], B = knee[k]; float t = clampf((A.y - O.y) / std::max(.05f, A.y - B.y), 0, 1); vec3 C = mix(A, B, t) - O; C.y = 0; th[k] = {C, lr.at(t * THIGH).y / std::max(.55f, std::fabs(normalize(B - A).y)) + .016f}; } }
        const auto& m = j.keep([&]() -> Sew::Keep { vec3 r = tr.at(h); float sn = std::sin(a), cs = std::cos(a), up = smooth(.40f, .54f, h), ex = mixf(.80f, 1, up), hem = smooth(.08f, -.14f, h), n = vnoise(sn * 1.7f + 5 + h * 6, cs * 1.7f + 2) - .5f, x = r.x * spow(sn, ex), z = (cs > 0 ? r.y : r.z) * spow(cs, ex), R = std::sqrt(x * x + z * z);
            return {x / R, z / R, R, .012f * n * (1 - up) + .0045f * std::sin(h * 70 + 2 * std::sin(a * 2)) * std::exp(-(h - .115f) * (h - .115f) / .004f) + .0065f * hem * std::sin(a * 6 + 1) * (.5f + vnoise(a * 2, 3)), smooth(.09f, .02f, h)}; });
        const vec3 dir = X * m[0] + Z * m[1]; const float d = m[3]; float R0 = m[2] + d;
        if (h < .09f) { float best = 0; for (int k = 0; k < 2; k++) { float b = dot(dir, th[k].C), p2 = dot(th[k].C, th[k].C) - b * b, r2 = th[k].rr * th[k].rr; if (p2 < r2) best = std::max(best, b + std::sqrt(r2 - p2)); } R0 = std::min(R0 + m[4] * std::max(0.f, best - R0), .42f); }
        shd = 1 + 13 * d; return O + dir * (R0 + out); };
    const float H0 = -.150f, H1 = .560f;
    j.sheet(58, 56, coat, M_CLOTH, .95f, [&](float u, float v, float& q, vec2& uv) { float h = mixf(H0, H1, u), a = 2 * PI * v; uv = {v * 1.05f, h}; return torso(h, a, 0, q); });
    j.sheet(4, 56, coat * .86f, M_CLOTH, .95f, [&](float u, float v, float& q, vec2& uv) { float a = 2 * PI * v, x = u * PI * .9f; uv = {v * 1.05f, u * .03f}; vec3 p = torso(H0 + .020f - .024f * std::sin(x * .5f + .2f), a, .004f - .018f * smooth(.45f, 1, u), q); q = u > .7f ? .55f : 1; return p; });  // folded hem, with thickness
    auto on = [&](float a0, float a1, float h0, float h1, float out, vec3 col, int nu = 10, int nv = 10) { j.sheet(nu, nv, col, M_CLOTH, .95f, [&](float u, float v, float& q, vec2& uv) { float e = std::min({u, 1 - u, v, 1 - v}), h = mixf(h0, h1, u), a = mixf(a0, a1, v); uv = {v * .15f, h}; vec3 p = torso(h, a, e < .04f ? -.002f : out, q); q *= e < .14f ? .80f : 1; return p; }, false, lft(cy) * std::sin((a0 + a1) / 2) + fwd(cy) * std::cos((a0 + a1) / 2)); };
    on(-.145f, .145f, H0 + .004f, .505f, .006f, coat * .90f, 40, 8); for (int e = -1; e <= 1; e += 2) { on(e * .34f, e * 1.0f, .255f, .385f, .010f, coat * .96f); on(e * .31f, e * 1.03f, .345f, .400f, .017f, coat * .86f); on(e * .50f, e * 1.18f, -.115f, .025f, .010f, coat * .96f); on(e * .47f, e * 1.21f, -.010f, .042f, .017f, coat * .86f); }
    float z; j.sheet(4, 56, strap, M_HIDE, .5f, [&](float u, float v, float& q, vec2& uv) { float a = 2 * PI * v; uv = {v, u * .045f}; vec3 p = torso(.094f + .044f * u, a, u < .1f || u > .9f ? .004f : .0115f, q); q = 1; return p; });  // belt
    { auto B = [&](float h, float a, float ou) { return torso(h, a, ou, z); }; j.tube({B(.088f, -.15f, .0150f), B(.088f, .15f, .0150f), B(.116f, .165f, .0150f), B(.142f, .15f, .0150f), B(.142f, -.15f, .0150f), B(.116f, -.165f, .0150f), B(.088f, -.17f, .0150f)}, .0032f, brass, M_BRASS, .3f); j.tube({B(.116f, -.165f, .0150f), B(.116f, .10f, .018f)}, .0030f, brass, M_BRASS, .3f); for (float h : {-.095f, -.010f, .195f, .275f, .355f, .435f}) j.knob(B(h, 0, .0060f), normalize(B(h, 0, .03f) - B(h, 0, 0)), .0092f, vec3{.24f, .17f, .11f}, M_PAINT, .35f); for (int e = -1; e <= 1; e += 2) j.knob(B(.358f, e * .67f, .0165f), normalize(B(.358f, e * .67f, .04f) - B(.358f, e * .67f, 0)), .0078f, vec3{.24f, .17f, .11f}, M_PAINT, .35f); }
    // scarf and turned-down collar
    { const vec3 X = lft(cy), Z = fwd(cy), O = chest + UP * .092f; for (int i = 0; i < 2; i++) j.sheet(24, 10, vec3{.64f, .21f, .13f}, M_CLOTH, .95f, [&](float u, float v, float& q, vec2& uv) { float a = 2 * PI * u, b = 2 * PI * v, r = .015f + .004f * std::sin(a * 5 + i * 2 + 2 * std::sin(b)); uv = {u * .4f, v * .1f}; q = .82f + .25f * std::sin(b); return O + UP * (i * .018f - .010f + .010f * std::cos(a + i)) + (X * (std::sin(a) * .058f) + Z * (std::cos(a) * .056f)) * (1 + r / .058f * std::cos(b)) + UP * (r * std::sin(b)); });
        j.sheet(10, 40, coat * .93f, M_CLOTH, .95f, [&](float u, float v, float& q, vec2& uv) { float a = mixf(.30f, 2 * PI - .30f, v), k = u < .4f ? u / .4f : 1, m = u < .4f ? 0 : (u - .4f) / .6f, tip = std::exp(-std::min(v, 1 - v) * std::min(v, 1 - v) / .004f), r = .076f + .010f * k + m * (.036f + .022f * tip), h = -.004f + .036f * k - m * (.040f + .026f * tip) + .010f * std::sin(m * PI); uv = {v * .5f, u * .09f}; q = u < .4f ? .85f : 1; return O + X * (std::sin(a) * r * 1.02f) + Z * (std::cos(a) * r * .98f) + UP * h; }, false, UP); }
    auto put = [&](int c) { sendCloth(cloth[c]); o.push_back({&cloth[c].g, translate(at), {.35f, 0, 0, 0}, 1, false, 2}); };
    if (!busy) { Sew w(cloth[3], at, 1, eyeP); sleeve(w, 1); put(3); } if (!s.device) { Sew w(cloth[4], at, 1, eyeP); sleeve(w, 0); put(4); }
    if (freeCam) { Sew w(cloth[5], at, 1, eyeP); const vec3 O = chest + UP * .243f + fwd(cy) * .037f; w.sheet(18, 28, vec3{.70f, .50f, .38f}, M_HIDE, .6f, [&](float u, float v, float&, vec2& uv) { float a = 2 * PI * v, b = PI * u; uv = {v * .5f, u * .3f}; return O + (lft(cy) * (std::sin(a) * .080f) + fwd(cy) * (std::cos(a) * .098f)) * std::sin(b) + UP * (std::cos(b) * .125f); }); put(5); }
    sendCloth(cloth[1]); o.push_back({&cloth[1].g, translate(at), {.35f, 0, 0, 0}, 1, false, 2});
    auto hand = [&](int k) { o.push_back({&part[P_GLOVE], translate(wr[k]) * basis(hx2[k], hy2[k], cross(hx2[k], hy2[k]), {0, 0, 0}) * scale({k ? 1.f : -1.f, 1, 1}), {.3f, 0, 0, 0}, 1, false, 2}); }; if (!busy) hand(1); if (!s.device) hand(0);  // the left one mirrors the right one
}
