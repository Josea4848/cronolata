// Indirect light: traces rays on the CPU against the era's mesh and stores SH-L1 in a grid of probes.
#include <algorithm>
#include <atomic>
#include <condition_variable>
#include <mutex>
#include <thread>
#include "render.hpp"
#ifdef __linux__
#include <sys/resource.h>
#include <sys/syscall.h>
#include <unistd.h>
#else
#include <SDL3/SDL_thread.h>
#endif

static void lowPriority() {
#ifdef __linux__
    setpriority(PRIO_PROCESS, (id_t)syscall(SYS_gettid), 15);  // on Linux this applies to this thread only
#else
    SDL_SetCurrentThreadPriority(SDL_THREAD_PRIORITY_LOW);
#endif
}
namespace {
typedef float F4 __attribute__((vector_size(16))); typedef int I4 __attribute__((vector_size(16)));  // four at a time: SSE on x86-64, NEON on ARM
inline F4 all(float x) { const F4 r = {x, x, x, x}; return r; } inline F4 lower(F4 a, F4 b) { return a < b ? a : b; } inline F4 upper(F4 a, F4 b) { return a > b ? a : b; }
struct V3x4 { F4 x, y, z; };
inline F4 dot(const V3x4& a, const V3x4& b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline V3x4 cross(const V3x4& a, const V3x4& b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }

struct Tri { vec3 a, e1, e2; }; struct Found { vec3 n, alb, emi; };  // the shape, needed only to build the tree, and what the light finds there
struct Node { vec3 lo, hi; int l, n; };  // n > 0: leaf (l = start); otherwise children at l and l+1
struct Quad { F4 lx, ly, lz, hx, hy, hz; int kid[4]; };  // up to four boxes; kid >= 0: another Quad; < 0: leaf ~kid; EMPTY: nothing
struct Leaf { V3x4 a, e1, e2; int id[4]; };  // up to four triangles
constexpr int EMPTY = 0x7fffffff;

struct BVH {
    std::vector<Tri> t; std::vector<Found> m; std::vector<Quad> q; std::vector<Leaf> leaf;
    // A binary tree by surface area first, with the large halves built at the same time, then folded into nodes of four.
    void build(int threads) {
        const size_t N = t.size(); std::vector<Node> nd(2 * N); std::atomic<int> used{1}; std::vector<vec3> c(N); std::vector<int> id(N);
        for (size_t i = 0; i < N; i++) { id[i] = (int)i; c[i] = t[i].a + (t[i].e1 + t[i].e2) * (1 / 3.f); }
        struct J { int node, s, e; }; std::mutex mx; std::condition_variable cv; std::vector<J> big{{0, 0, (int)N}}; int busy = 0;
        const auto split = [&](J j, std::vector<J>& out) {
            AABB b, cb; for (int i = j.s; i < j.e; i++) { const Tri& T = t[id[i]]; b.grow(T.a); b.grow(T.a + T.e1); b.grow(T.a + T.e2); cb.grow(c[id[i]]); }
            nd[j.node].lo = b.lo; nd[j.node].hi = b.hi; const int n = j.e - j.s; if (n <= 4) { nd[j.node].l = j.s; nd[j.node].n = n; return; }
            vec3 ex = cb.hi - cb.lo; int ax = ex.x > ex.y ? (ex.x > ex.z ? 0 : 2) : (ex.y > ex.z ? 1 : 2); int mid = (j.s + j.e) / 2;
            if (n > 12 && comp(ex, ax) > 1e-6f) {  // SAH with 12 bins
                const int B = 12; AABB bb[B]; int cnt[B] = {}; float k0 = comp(cb.lo, ax), k1 = B * 0.9999f / comp(ex, ax); auto bin = [&](int i) { return std::clamp((int)((comp(c[i], ax) - k0) * k1), 0, B - 1); };
                for (int i = j.s; i < j.e; i++) { int k = bin(id[i]); cnt[k]++; const Tri& T = t[id[i]]; bb[k].grow(T.a); bb[k].grow(T.a + T.e1); bb[k].grow(T.a + T.e2); }
                auto area = [](const AABB& a) { vec3 d = a.hi - a.lo; return d.x < 0 ? 0 : d.x * d.y + d.y * d.z + d.z * d.x; }; float best = 1e30f; int bs = -1;
                for (int s = 1; s < B; s++) { AABB L, R; int nl = 0, nr = 0; for (int k = 0; k < B; k++) if (cnt[k]) { auto& Q = k < s ? L : R; Q.grow(bb[k].lo); Q.grow(bb[k].hi); (k < s ? nl : nr) += cnt[k]; } if (!nl || !nr) continue; float cost = area(L) * nl + area(R) * nr; if (cost < best) { best = cost; bs = s; } }
                if (bs > 0) mid = (int)(std::partition(id.begin() + j.s, id.begin() + j.e, [&](int i) { return bin(i) < bs; }) - id.begin());
            } else std::nth_element(id.begin() + j.s, id.begin() + mid, id.begin() + j.e, [&](int a, int b2) { return comp(c[a], ax) < comp(c[b2], ax); });
            if (mid == j.s || mid == j.e) mid = (j.s + j.e) / 2;
            const int l = used.fetch_add(2); nd[j.node].l = l; nd[j.node].n = 0; out.push_back({l, j.s, mid}); out.push_back({l + 1, mid, j.e});
        };
        const auto work = [&] {
            std::vector<J> own; for (;;) {
                J j; if (own.empty()) { std::unique_lock<std::mutex> l(mx); cv.wait(l, [&] { return !big.empty() || !busy; }); if (big.empty()) return; j = big.back(); big.pop_back(); busy++; } else { j = own.back(); own.pop_back(); }
                split(j, own); std::unique_lock<std::mutex> l(mx, std::defer_lock);
                if (j.e - j.s > 20000) { l.lock(); while (own.size() > 1) { big.push_back(own.back()); own.pop_back(); } cv.notify_all(); }  // a large half is left for whoever is free
                if (own.empty()) { if (!l.owns_lock()) l.lock(); if (!--busy && big.empty()) cv.notify_all(); }
            } };
        std::vector<std::thread> th; for (int k = 1; k < threads; k++) th.emplace_back([&] { lowPriority(); work(); }); work(); for (auto& x : th) x.join();
        q.reserve(N / 3); leaf.reserve(N / 2); const auto area = [&](int k) { const vec3 d = nd[k].hi - nd[k].lo; return d.x * d.y + d.y * d.z + d.z * d.x; }; const auto pack = [&](int k) { Leaf f{}; for (int i = 0; i < 4; i++) { const bool has = i < nd[k].n; f.id[i] = has ? id[nd[k].l + i] : -1; if (!has) continue; const Tri& T = t[f.id[i]]; f.a.x[i] = T.a.x; f.a.y[i] = T.a.y; f.a.z[i] = T.a.z; f.e1.x[i] = T.e1.x; f.e1.y[i] = T.e1.y; f.e1.z[i] = T.e1.z; f.e2.x[i] = T.e2.x; f.e2.y[i] = T.e2.y; f.e2.z[i] = T.e2.z; } leaf.push_back(f); return ~(int)(leaf.size() - 1); };
        std::vector<std::pair<int, int>> st{{0, 0}}; q.push_back(Quad{}); while (!st.empty()) {
            const auto [from, to] = st.back(); st.pop_back(); int k[4] = {from}, n = 1; while (n < 4) { int w = -1; for (int i = 0; i < n; i++) if (!nd[k[i]].n && (w < 0 || area(k[i]) > area(k[w]))) w = i; if (w < 0) break; const int l = nd[k[w]].l; k[w] = l; k[n++] = l + 1; }
            Quad x{}; for (int i = 0; i < 4; i++) { if (i >= n) { x.lx[i] = x.ly[i] = x.lz[i] = 1e30f; x.hx[i] = x.hy[i] = x.hz[i] = -1e30f; x.kid[i] = EMPTY; continue; } const Node& b = nd[k[i]]; x.lx[i] = b.lo.x; x.ly[i] = b.lo.y; x.lz[i] = b.lo.z; x.hx[i] = b.hi.x; x.hy[i] = b.hi.y; x.hz[i] = b.hi.z; if (b.n) x.kid[i] = pack(k[i]); else { x.kid[i] = (int)q.size(); q.push_back(Quad{}); st.push_back({k[i], x.kid[i]}); } } q[to] = x;
        }
        t.clear(); t.shrink_to_fit();
    }
    // Returns the index of the triangle hit (or -1); with any=true it stops at the first one.
    int hit(vec3 o, vec3 d, float& tm, bool any) const {
        const auto inv = [](float x) { return 1 / (std::fabs(x) < 1e-9f ? 1e-9f : x); }; const F4 ix = all(inv(d.x)), iy = all(inv(d.y)), iz = all(inv(d.z)), ox = all(o.x), oy = all(o.y), oz = all(o.z); const V3x4 D{all(d.x), all(d.y), all(d.z)};
        struct S { int k; float t; } st[128]; int sp = 0, r = -1; st[sp++] = {0, 0};
        while (sp) {
            const S top = st[--sp]; if (top.t >= tm) continue;
            if (top.k >= 0) {
                const Quad& n = q[top.k]; F4 a = (n.lx - ox) * ix, b = (n.hx - ox) * ix, t0 = lower(a, b), t1 = upper(a, b); a = (n.ly - oy) * iy; b = (n.hy - oy) * iy; t0 = upper(t0, lower(a, b)); t1 = lower(t1, upper(a, b)); a = (n.lz - oz) * iz; b = (n.hz - oz) * iz; t0 = upper(t0, lower(a, b)); t1 = lower(t1, upper(a, b)); t0 = upper(t0, all(0));
                const I4 in = (t0 <= t1) & (t0 < all(tm)); const int from = sp; for (int i = 0; i < 4; i++) if (in[i] && n.kid[i] != EMPTY) { int w = sp++; const S x{n.kid[i], t0[i]}; while (w > from && st[w - 1].t < x.t) { st[w] = st[w - 1]; w--; } st[w] = x; }  // the nearest one on top
                continue;
            }
            const Leaf& f = leaf[~top.k]; const V3x4 p = cross(D, f.e2); const F4 dt = dot(f.e1, p), k = 1 / dt; const V3x4 s{ox - f.a.x, oy - f.a.y, oz - f.a.z}, w = cross(s, f.e1); const F4 u = k * dot(s, p), v = k * dot(D, w), h = k * dot(f.e2, w);
            const I4 ok = ((dt > all(1e-10f)) | (dt < all(-1e-10f))) & (u >= all(0)) & (v >= all(0)) & (u + v <= all(1)) & (h > all(1e-3f)) & (h < all(tm)); for (int i = 0; i < 4; i++) if (ok[i] && h[i] < tm) { tm = h[i]; r = f.id[i]; if (any) return r; }
        }
        return r;
    }
};
vec3 skyCol(const Look& k, vec3 d) {
    if (d.y < 0) return mix(k.hor * 0.6f, k.gnd, sat(-d.y * 6)); vec3 c = mix(k.hor, k.zen, std::pow(d.y, 0.45f)); float s = std::max(dot(d, k.sunDir), 0.f); c += k.sunCol * (0.035f * std::pow(s, 6.f)); c = mix(c, (k.sunCol * 0.22f + k.zen * 0.6f) * 0.9f, k.sky.x * 0.4f);
    if (k.sky.z > 0.5f && k.sky.z < 1.5f) c += vec3{0.10f, 0.12f, 0.16f} * d.y; return c;
}
// Same rooms as the shader (giRoom): outdoor light does not leak inside.
vec3 room(vec3 P, vec3 n, vec3 q) {
    vec3 r = P + n * 0.12f; auto cl = [&](vec3 a, vec3 b) { return vmin(vmax(q, a), b); }; if (r.y < 0 || std::fabs(r.x) > 18) return q;
    if (r.z > -4 && r.z < 6) return r.y < 5.5f ? cl({-17, .55f, -3.5f}, {17, 4.95f, 5.5f}) : q;
    if (r.z <= -4) { if (r.x < -6) return r.z > -16 && r.y < 4 ? cl({-17, .55f, -15.5f}, {-7, 3.85f, -4.5f}) : q; if (r.x < 6) return r.z > -18 && r.y < 8 ? cl({-5, .55f, -17.5f}, {5, 7.15f, -4.5f}) : q; return r.z > -14 && r.y < 4 ? cl({7, .55f, -13.5f}, {17, 3.85f, -4.5f}) : q; }
    return r.x < -6 && r.z < 16 && r.y < 4.5f ? cl({-17, .55f, 6.5f}, {-7, 3.85f, 15.5f}) : q;
}
}  // namespace

GIData bakeGI(const MeshData& m, const std::vector<Light>& lights, const Look& look, std::atomic<bool>* cancel, const std::atomic<bool>* gentle) {
    GIData g; g.nx = 41; g.ny = 9; g.nz = 48; g.org = {-20.5f, 0, -19}; g.size = {41, 9.9f, 48}; int N = g.nx * g.ny * g.nz; g.r.assign(N * 4, 0); g.g = g.r; g.b = g.r;
    BVH b; b.t.reserve(m.i.size() / 3); b.m.reserve(m.i.size() / 3); auto lin = [](uint8_t c) { return std::pow(c / 255.f, 2.2f); };
    for (size_t k = 0; k < m.i.size(); k += 3) {
        const Vtx &A = m.v[m.i[k]], &B = m.v[m.i[k + 1]], &C = m.v[m.i[k + 2]]; int id = A.m[0]; if (id == M_LEAF) continue;
        Tri f; f.a = A.p; f.e1 = B.p - A.p; f.e2 = C.p - A.p; if (length(cross(f.e1, f.e2)) < 1e-9f) continue; Found t; t.n = normalize(A.n + B.n + C.n); t.alb = {lin(A.c[0]), lin(A.c[1]), lin(A.c[2])}; float e = A.c[3] / 255.f; e = e * e * 32;
        if (id == M_SCREEN) { t.alb = {.05f, .05f, .05f}; t.emi = vec3{.30f, .25f, .17f} * std::min(1.f, e); } else t.emi = t.alb * std::min(e, id == M_CRYSTAL ? 4.f : 0.9f);
        if (id == M_DECAL) t.alb = {0.3f, 0.28f, 0.22f}; if (id == M_LINO) t.alb = mix(t.alb, {0.55f, 0.5f, 0.4f}, 0.5f);
        t.alb = mix(t.alb, vec3{0.2f, 0.16f, 0.11f}, look.age.x * 0.45f * A.m[3] / 255.f); if (t.n.y > 0.7f) { t.alb = mix(t.alb, look.dust, look.age.y * 0.5f); t.alb = mix(t.alb, vec3{0.07f, 0.13f, 0.03f}, look.age.z * 0.5f); } b.t.push_back(f); b.m.push_back(t);
    }
    const int nth = std::max(2, (int)std::thread::hardware_concurrency() - 1); const auto crew = [&] { return gentle && *gentle ? std::max(1, nth / 3) : nth; }; if (b.t.empty()) return g; b.build(crew()); if (cancel && *cancel) return g;
    const int R = 112; std::vector<vec3> dirs(R); for (int i = 0; i < R; i++) { float z = 1 - (2.f * i + 1) / R, q = std::sqrt(1 - z * z), a = i * 2.39996f; dirs[i] = {q * std::cos(a), z, q * std::sin(a)}; }
    std::vector<uint8_t> bad(N, 0); GIData prev = g;
    auto sample = [&](const GIData& s, vec3 P, vec3 n) {
        vec3 u = room(P, n, P + n * 0.55f) - s.org; float fx = clampf(u.x / s.size.x * s.nx - 0.5f, 0, s.nx - 1.001f), fy = clampf(u.y / s.size.y * s.ny - 0.5f, 0, s.ny - 1.001f), fz = clampf(u.z / s.size.z * s.nz - 0.5f, 0, s.nz - 1.001f); int x = (int)fx, y = (int)fy, z = (int)fz; fx -= x; fy -= y; fz -= z; vec3 e;
        for (int k = 0; k < 8; k++) { float w = ((k & 1) ? fx : 1 - fx) * ((k >> 1 & 1) ? fy : 1 - fy) * ((k >> 2) ? fz : 1 - fz); int i = (((z + (k >> 2)) * s.ny + y + (k >> 1 & 1)) * s.nx + x + (k & 1)) * 4; auto ev = [&](const std::vector<float>& c) { return c[i] + c[i + 1] * n.x + c[i + 2] * n.y + c[i + 3] * n.z; }; e += vec3{ev(s.r), ev(s.g), ev(s.b)} * w; }
        return vmax(e, {0, 0, 0}); };
    // The rays are traced once. What each one finds is kept with the light that gets there directly, so the bounces only have to look up the light of the pass before.
    struct Hit { vec3 q, direct; int probe, tri; uint8_t dir; }; std::vector<std::vector<Hit>> hits(g.nz); std::vector<vec3> sky(N * 4); std::vector<vec2> turn(N);
    const auto toward = [&](int idx, int i) { const vec3 d = dirs[i]; const vec2 t = turn[idx]; return vec3{d.x * t.x - d.z * t.y, d.y, d.x * t.y + d.z * t.x}; };
    const auto add = [](vec3* c, vec3 L, vec3 d) { const float mx = std::max(L.x, std::max(L.y, L.z)); if (mx > 12) L *= 12 / mx; c[0] += L; c[1] += L * d.x; c[2] += L * d.y; c[3] += L * d.z; };
    const auto trace = [&](int z) {
        for (int y = 0; y < g.ny; y++) for (int x = 0; x < g.nx; x++) {
            const int idx = (z * g.ny + y) * g.nx + x; const vec3 P = g.org + vec3{(x + 0.5f) / g.nx * g.size.x, (y + 0.5f) / g.ny * g.size.y, (z + 0.5f) / g.nz * g.size.z}; Rng rn(idx * 7 + 267); const float ang = rn.r(0, 2 * PI); turn[idx] = {std::cos(ang), std::sin(ang)}; int back = 0;
            for (int i = 0; i < R; i++) {
                const vec3 d = toward(idx, i); float tm = 90; const int h = b.hit(P, d, tm, false); if (h < 0) { add(&sky[idx * 4], skyCol(look, d), d); continue; } const Found& t = b.m[h]; if (dot(t.n, d) > 0) { back++; continue; } const vec3 Q = P + d * tm + t.n * 0.01f; vec3 E{};
                float nl = dot(t.n, look.sunDir); if (nl > 0 && look.sunCol.x + look.sunCol.y + look.sunCol.z > 0) { float s = 120; if (b.hit(Q, look.sunDir, s, true) < 0) E += look.sunCol * nl; }
                for (auto& l : lights) { vec3 v = l.pos - Q; float dd = dot(v, v); if (dd > l.radius * l.radius || Q.x < l.lo.x || Q.y < l.lo.y || Q.z < l.lo.z || Q.x > l.hi.x || Q.y > l.hi.y || Q.z > l.hi.z) continue; float ds = std::sqrt(dd); vec3 ld = v / ds; float c = dot(ld, t.n); if (c <= 0) continue; float w = 1 - dd * dd / std::pow(l.radius, 4.f), a = w * w / (dd + 0.06f) * c; if (l.cosO > -1 && l.anim != 2) a *= smooth(l.cosO, l.cosI, dot(-ld, l.dir)); else if (l.anim == 2) a = w * w / (dd + 0.45f) * c * 0.5f; if (a < 0.002f) continue; float s = ds - 0.12f; if (l.shadow && s > 0.02f && b.hit(Q, ld, s, true) >= 0) continue; E += l.color * a; }
                hits[z].push_back({Q, t.alb * E * (1 / PI) + t.emi, idx, h, (uint8_t)i});
            }
            bad[idx] = back > R / 5;
        } };
    const auto gather = [&](int z, bool bounce) {
        std::vector<vec3> c(sky.begin() + (size_t)z * g.ny * g.nx * 4, sky.begin() + (size_t)(z + 1) * g.ny * g.nx * 4); const int first = z * g.ny * g.nx; for (const Hit& h : hits[z]) { const Found& t = b.m[h.tri]; add(&c[(h.probe - first) * 4], bounce ? h.direct + t.alb * sample(prev, h.q, t.n) * (1 / PI) : h.direct, toward(h.probe, h.dir)); }
        const float k0 = PI / R, k1 = 2 * PI / R; for (int n = 0; n < g.ny * g.nx; n++) { const vec3* v = &c[n * 4]; const auto put = [&](std::vector<float>& o, float a, float bx, float by, float bz) { float* p = &o[(size_t)(first + n) * 4]; p[0] = a * k0; const float lim = p[0] * 1.6f, q[3] = {bx * k1, by * k1, bz * k1}, l = std::sqrt(q[0] * q[0] + q[1] * q[1] + q[2] * q[2]), s = l > lim && l > 0 ? lim / l : 1; for (int i = 0; i < 3; i++) p[i + 1] = q[i] * s; }; put(g.r, v[0].x, v[1].x, v[2].x, v[3].x); put(g.g, v[0].y, v[1].y, v[2].y, v[3].y); put(g.b, v[0].z, v[1].z, v[2].z, v[3].z); } };
    for (int pass = 0; pass < 3; pass++) {
        std::atomic<int> next{0}; const auto work = [&] { for (int z; (z = next++) < g.nz && !(cancel && *cancel);) { if (!pass) trace(z); gather(z, pass > 0); } };
        std::vector<std::thread> th; for (int k = crew(); k > 0; k--) th.emplace_back([&] { lowPriority(); work(); }); for (auto& t : th) t.join();
        if (cancel && *cancel) return g;
        // Probes inside walls inherit the average of their valid neighbors.
        std::vector<uint8_t> bd = bad; for (int it = 0; it < 3; it++) { auto nb = bd; for (int z = 0; z < g.nz; z++) for (int y = 0; y < g.ny; y++) for (int x = 0; x < g.nx; x++) { int i = (z * g.ny + y) * g.nx + x; if (!bd[i]) continue; float a[12] = {}; int n = 0; for (int k = 0; k < 6; k++) { int X = x + (k == 0) - (k == 1), Y = y + (k == 2) - (k == 3), Z = z + (k == 4) - (k == 5); if (X < 0 || Y < 0 || Z < 0 || X >= g.nx || Y >= g.ny || Z >= g.nz) continue; int j = (Z * g.ny + Y) * g.nx + X; if (bd[j]) continue; n++; for (int q = 0; q < 4; q++) { a[q] += g.r[j * 4 + q]; a[4 + q] += g.g[j * 4 + q]; a[8 + q] += g.b[j * 4 + q]; } } if (!n) continue; nb[i] = 0; for (int q = 0; q < 4; q++) { g.r[i * 4 + q] = a[q] / n; g.g[i * 4 + q] = a[4 + q] / n; g.b[i * 4 + q] = a[8 + q] / n; } } bd = nb; }
        prev = g;
    }
    return g;
}
