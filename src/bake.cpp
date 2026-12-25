// Indirect light: traces rays on the CPU against the era's mesh and stores SH-L1 in a grid of probes.
#include "render.hpp"
#ifdef __linux__
#include <sys/resource.h>
#include <sys/syscall.h>
#include <unistd.h>
#else
#include <SDL3/SDL_thread.h>
#endif

namespace {
struct Tri { vec3 a, e1, e2, n, alb, emi; };
struct Node { vec3 lo, hi; int l, n; };  // n > 0: leaf (l = start); otherwise children at l and l+1

struct BVH {
    std::vector<Tri> t; std::vector<Node> nd;
    void build() {
        nd.clear(); nd.push_back({}); std::vector<vec3> c(t.size()); std::vector<int> id(t.size());
        for (size_t i = 0; i < t.size(); i++) { id[i] = (int)i; c[i] = t[i].a + (t[i].e1 + t[i].e2) * (1 / 3.f); }
        struct J { int node, s, e; }; std::vector<J> st{{0, 0, (int)t.size()}};
        while (!st.empty()) {
            J j = st.back(); st.pop_back(); AABB b, cb;
            for (int i = j.s; i < j.e; i++) { const Tri& q = t[id[i]]; b.grow(q.a); b.grow(q.a + q.e1); b.grow(q.a + q.e2); cb.grow(c[id[i]]); }
            nd[j.node].lo = b.lo; nd[j.node].hi = b.hi; int n = j.e - j.s;
            if (n <= 4) { nd[j.node].l = j.s; nd[j.node].n = n; continue; }
            vec3 ex = cb.hi - cb.lo; int ax = ex.x > ex.y ? (ex.x > ex.z ? 0 : 2) : (ex.y > ex.z ? 1 : 2); int mid = (j.s + j.e) / 2;
            if (n > 12 && comp(ex, ax) > 1e-6f) {  // SAH with 12 bins
                const int B = 12; AABB bb[B]; int cnt[B] = {}; float k0 = comp(cb.lo, ax), k1 = B * 0.9999f / comp(ex, ax); auto bin = [&](int i) { return std::clamp((int)((comp(c[i], ax) - k0) * k1), 0, B - 1); };
                for (int i = j.s; i < j.e; i++) { int q = bin(id[i]); cnt[q]++; const Tri& T = t[id[i]]; bb[q].grow(T.a); bb[q].grow(T.a + T.e1); bb[q].grow(T.a + T.e2); }
                auto area = [](const AABB& a) { vec3 d = a.hi - a.lo; return d.x < 0 ? 0 : d.x * d.y + d.y * d.z + d.z * d.x; }; float best = 1e30f; int bs = -1;
                for (int s = 1; s < B; s++) { AABB L, R; int nl = 0, nr = 0; for (int q = 0; q < B; q++) if (cnt[q]) { auto& Q = q < s ? L : R; Q.grow(bb[q].lo); Q.grow(bb[q].hi); (q < s ? nl : nr) += cnt[q]; } if (!nl || !nr) continue; float cost = area(L) * nl + area(R) * nr; if (cost < best) { best = cost; bs = s; } }
                if (bs > 0) mid = (int)(std::partition(id.begin() + j.s, id.begin() + j.e, [&](int i) { return bin(i) < bs; }) - id.begin());
            } else std::nth_element(id.begin() + j.s, id.begin() + mid, id.begin() + j.e, [&](int a, int b2) { return comp(c[a], ax) < comp(c[b2], ax); });
            if (mid == j.s || mid == j.e) mid = (j.s + j.e) / 2;
            int l = (int)nd.size(); nd.push_back({}); nd.push_back({}); nd[j.node].l = l; nd[j.node].n = 0; st.push_back({l, j.s, mid}); st.push_back({l + 1, mid, j.e});
        }
        std::vector<Tri> t2(t.size()); for (size_t i = 0; i < t.size(); i++) t2[i] = t[id[i]]; t.swap(t2);
    }
    // Returns the index of the triangle hit (or -1); with any=true it stops at the first one.
    int hit(vec3 o, vec3 d, float& tm, bool any) const {
        vec3 inv{1 / (std::fabs(d.x) < 1e-9f ? 1e-9f : d.x), 1 / (std::fabs(d.y) < 1e-9f ? 1e-9f : d.y), 1 / (std::fabs(d.z) < 1e-9f ? 1e-9f : d.z)}; int st[64], sp = 0, r = -1; st[sp++] = 0;
        auto box = [&](const Node& n) { float a = (n.lo.x - o.x) * inv.x, b = (n.hi.x - o.x) * inv.x, t0 = std::min(a, b), t1 = std::max(a, b); a = (n.lo.y - o.y) * inv.y; b = (n.hi.y - o.y) * inv.y; t0 = std::max(t0, std::min(a, b)); t1 = std::min(t1, std::max(a, b)); a = (n.lo.z - o.z) * inv.z; b = (n.hi.z - o.z) * inv.z; t0 = std::max(t0, std::min(a, b)); t1 = std::min(t1, std::max(a, b)); return t1 >= std::max(t0, 0.f) && t0 < tm ? t0 : 1e30f; };
        while (sp) {
            const Node& n = nd[st[--sp]];
            if (n.n > 0) { for (int i = n.l; i < n.l + n.n; i++) { const Tri& q = t[i]; vec3 p = cross(d, q.e2); float dt = dot(q.e1, p); if (std::fabs(dt) < 1e-10f) continue; float f = 1 / dt; vec3 s = o - q.a; float u = f * dot(s, p); if (u < 0 || u > 1) continue; vec3 qq = cross(s, q.e1); float v = f * dot(d, qq); if (v < 0 || u + v > 1) continue; float tt = f * dot(q.e2, qq); if (tt > 1e-3f && tt < tm) { tm = tt; r = i; if (any) return r; } } }
            else { float a = box(nd[n.l]), b = box(nd[n.l + 1]); if (a < b) { if (b < 1e29f) st[sp++] = n.l + 1; st[sp++] = n.l; } else { if (a < 1e29f) st[sp++] = n.l; if (b < 1e29f) st[sp++] = n.l + 1; } }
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

static void lowPriority() {
#ifdef __linux__
    setpriority(PRIO_PROCESS, (id_t)syscall(SYS_gettid), 15);  // on Linux this applies to this thread only
#else
    SDL_SetCurrentThreadPriority(SDL_THREAD_PRIORITY_LOW);
#endif
}
GIData bakeGI(const MeshData& m, const std::vector<Light>& lights, const Look& look, std::atomic<bool>* cancel, const std::atomic<bool>* gentle) {
    GIData g; g.nx = 41; g.ny = 9; g.nz = 48; g.org = {-20.5f, 0, -19}; g.size = {41, 9.9f, 48}; int N = g.nx * g.ny * g.nz; g.r.assign(N * 4, 0); g.g = g.r; g.b = g.r;
    BVH b; b.t.reserve(m.i.size() / 3); auto lin = [](uint8_t c) { return std::pow(c / 255.f, 2.2f); };
    for (size_t k = 0; k < m.i.size(); k += 3) {
        const Vtx &A = m.v[m.i[k]], &B = m.v[m.i[k + 1]], &C = m.v[m.i[k + 2]]; int id = A.m[0]; if (id == M_LEAF) continue;
        Tri t; t.a = A.p; t.e1 = B.p - A.p; t.e2 = C.p - A.p; t.n = normalize(A.n + B.n + C.n); if (length(cross(t.e1, t.e2)) < 1e-9f) continue; t.alb = {lin(A.c[0]), lin(A.c[1]), lin(A.c[2])}; float e = A.c[3] / 255.f; e = e * e * 32;
        if (id == M_SCREEN) { t.alb = {.05f, .05f, .05f}; t.emi = vec3{.30f, .25f, .17f} * std::min(1.f, e); } else t.emi = t.alb * std::min(e, id == M_CRYSTAL ? 4.f : 0.9f);
        if (id == M_DECAL) t.alb = {0.3f, 0.28f, 0.22f}; if (id == M_LINO) t.alb = mix(t.alb, {0.55f, 0.5f, 0.4f}, 0.5f);
        t.alb = mix(t.alb, vec3{0.2f, 0.16f, 0.11f}, look.age.x * 0.45f * A.m[3] / 255.f); if (t.n.y > 0.7f) { t.alb = mix(t.alb, look.dust, look.age.y * 0.5f); t.alb = mix(t.alb, vec3{0.07f, 0.13f, 0.03f}, look.age.z * 0.5f); } b.t.push_back(t);
    }
    if (b.t.empty()) return g; b.build();
    const int R = 112; std::vector<vec3> dirs(R); for (int i = 0; i < R; i++) { float z = 1 - (2.f * i + 1) / R, q = std::sqrt(1 - z * z), a = i * 2.39996f; dirs[i] = {q * std::cos(a), z, q * std::sin(a)}; }
    std::vector<uint8_t> bad(N, 0); GIData prev = g; int nth = std::max(2, (int)std::thread::hardware_concurrency() - 1);
    auto sample = [&](const GIData& s, vec3 P, vec3 n) {
        vec3 u = room(P, n, P + n * 0.55f) - s.org; float fx = clampf(u.x / s.size.x * s.nx - 0.5f, 0, s.nx - 1.001f), fy = clampf(u.y / s.size.y * s.ny - 0.5f, 0, s.ny - 1.001f), fz = clampf(u.z / s.size.z * s.nz - 0.5f, 0, s.nz - 1.001f); int x = (int)fx, y = (int)fy, z = (int)fz; fx -= x; fy -= y; fz -= z; vec3 e;
        for (int k = 0; k < 8; k++) { float w = ((k & 1) ? fx : 1 - fx) * ((k >> 1 & 1) ? fy : 1 - fy) * ((k >> 2) ? fz : 1 - fz); int i = (((z + (k >> 2)) * s.ny + y + (k >> 1 & 1)) * s.nx + x + (k & 1)) * 4; auto ev = [&](const std::vector<float>& c) { return c[i] + c[i + 1] * n.x + c[i + 2] * n.y + c[i + 3] * n.z; }; e += vec3{ev(s.r), ev(s.g), ev(s.b)} * w; }
        return vmax(e, {0, 0, 0}); };
    for (int pass = 0; pass < 3; pass++) {
        std::atomic<int> next{0}; auto work = [&] { for (;;) { int z = next++; if (z >= g.nz || (cancel && *cancel)) return; for (int y = 0; y < g.ny; y++) for (int x = 0; x < g.nx; x++) {
            int idx = (z * g.ny + y) * g.nx + x; vec3 P = g.org + vec3{(x + 0.5f) / g.nx * g.size.x, (y + 0.5f) / g.ny * g.size.y, (z + 0.5f) / g.nz * g.size.z}; Rng rn(idx * 7 + pass * 131 + 5); float ang = rn.r(0, 2 * PI), cs = std::cos(ang), sn = std::sin(ang); vec3 c0, cx, cy, cz; int back = 0;
            for (int i = 0; i < R; i++) { vec3 d = dirs[i]; d = {d.x * cs - d.z * sn, d.y, d.x * sn + d.z * cs}; float tm = 90; int h = b.hit(P, d, tm, false); vec3 L;
                if (h < 0) L = skyCol(look, d);
                else { const Tri& t = b.t[h]; if (dot(t.n, d) > 0) { back++; continue; } vec3 Q = P + d * tm + t.n * 0.01f, E = pass ? sample(prev, Q, t.n) : vec3{};
                    float nl = dot(t.n, look.sunDir); if (nl > 0 && look.sunCol.x + look.sunCol.y + look.sunCol.z > 0) { float s = 120; if (b.hit(Q, look.sunDir, s, true) < 0) E += look.sunCol * nl; }
                    for (auto& l : lights) { vec3 v = l.pos - Q; float dd = dot(v, v); if (dd > l.radius * l.radius || Q.x < l.lo.x || Q.y < l.lo.y || Q.z < l.lo.z || Q.x > l.hi.x || Q.y > l.hi.y || Q.z > l.hi.z) continue; float ds = std::sqrt(dd); vec3 ld = v / ds; float c = dot(ld, t.n); if (c <= 0) continue; float w = 1 - dd * dd / std::pow(l.radius, 4.f), a = w * w / (dd + 0.06f) * c; if (l.cosO > -1 && l.anim != 2) a *= smooth(l.cosO, l.cosI, dot(-ld, l.dir)); else if (l.anim == 2) a = w * w / (dd + 0.45f) * c * 0.5f; if (a < 0.002f) continue; float s = ds - 0.12f; if (l.shadow && s > 0.02f && b.hit(Q, ld, s, true) >= 0) continue; E += l.color * a; }
                    L = t.alb * E * (1 / PI) + t.emi; }
                float mx = std::max(L.x, std::max(L.y, L.z)); if (mx > 12) L *= 12 / mx; c0 += L; cx += L * d.x; cy += L * d.y; cz += L * d.z; }
            bad[idx] = back > R / 5; float k0 = PI / R, k1 = 2 * PI / R; auto put = [&](std::vector<float>& c, float a, float bx, float by, float bz) { float* p = &c[idx * 4]; p[0] = a * k0; float lim = p[0] * 1.6f, q[3] = {bx * k1, by * k1, bz * k1}, l = std::sqrt(q[0] * q[0] + q[1] * q[1] + q[2] * q[2]); float s = l > lim && l > 0 ? lim / l : 1; for (int i = 0; i < 3; i++) p[i + 1] = q[i] * s; };
            put(g.r, c0.x, cx.x, cy.x, cz.x); put(g.g, c0.y, cx.y, cy.y, cz.y); put(g.b, c0.z, cx.z, cy.z, cz.z); } } };
        int use = gentle && *gentle ? std::max(1, nth / 3) : nth; std::vector<std::thread> th; for (int k = 0; k < use; k++) th.emplace_back([&] { lowPriority(); work(); }); for (auto& t : th) t.join();
        if (cancel && *cancel) return g;
        // Probes inside walls inherit the average of their valid neighbors.
        std::vector<uint8_t> bd = bad; for (int it = 0; it < 3; it++) { auto nb = bd; for (int z = 0; z < g.nz; z++) for (int y = 0; y < g.ny; y++) for (int x = 0; x < g.nx; x++) { int i = (z * g.ny + y) * g.nx + x; if (!bd[i]) continue; float a[12] = {}; int n = 0; for (int k = 0; k < 6; k++) { int X = x + (k == 0) - (k == 1), Y = y + (k == 2) - (k == 3), Z = z + (k == 4) - (k == 5); if (X < 0 || Y < 0 || Z < 0 || X >= g.nx || Y >= g.ny || Z >= g.nz) continue; int j = (Z * g.ny + Y) * g.nx + X; if (bd[j]) continue; n++; for (int q = 0; q < 4; q++) { a[q] += g.r[j * 4 + q]; a[4 + q] += g.g[j * 4 + q]; a[8 + q] += g.b[j * 4 + q]; } } if (!n) continue; nb[i] = 0; for (int q = 0; q < 4; q++) { g.r[i * 4 + q] = a[q] / n; g.g[i * 4 + q] = a[4 + q] / n; g.b[i * 4 + q] = a[8 + q] / n; } } bd = nb; }
        prev = g;
    }
    return g;
}
