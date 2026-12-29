#include "mesh.hpp"
#include <map>

static uint8_t u8(float x) { return (uint8_t)(sat(x) * 255 + 0.5f); }
void MeshData::split(float cell) {
    box = {}; for (auto& q : v) box.grow(q.p); chunks.clear(); size_t n = i.size() / 3; if (!n) return; auto warp = [&](float a) { float q = std::fabs(a), k = q < 35 ? q : 35 + (q - 35) / 7; return a < 0 ? -k : k; }; auto at = [&](float a, float lo) { return (uint32_t)std::clamp((int)((warp(a) - warp(lo)) / cell), 0, 1023); };
    std::vector<uint32_t> key(n), cnt; uint32_t nx = at(box.hi.x, box.lo.x) + 1, nz = at(box.hi.z, box.lo.z) + 1; const uint32_t K = CK_N * 2; cnt.assign(nx * nz * K + 1, 0);
    for (size_t t = 0; t < n; t++) { const vec3 p = v[i[t * 3]].p, q = v[i[t * 3 + 1]].p, r = v[i[t * 3 + 2]].p, c = (p + q + r) * (1 / 3.f); const int id = v[i[t * 3]].m[0], kind = id == M_LEAF ? CK_LEAF : id == M_DECAL ? CK_PRINT : CK_SOLID; const float e = std::max({dot(p - q, p - q), dot(q - r, q - r), dot(r - p, r - p)}); key[t] = (at(c.z, box.lo.z) * nx + at(c.x, box.lo.x)) * K + kind * 2 + (e < .03f * .03f); cnt[key[t] + 1]++; }
    for (size_t k = 1; k < cnt.size(); k++) cnt[k] += cnt[k - 1]; std::vector<uint32_t> out(i.size()), pos(cnt.begin(), cnt.end() - 1); std::vector<AABB> bx(nx * nz * K);
    for (size_t t = 0; t < n; t++) { uint32_t o = pos[key[t]]++ * 3; for (int k = 0; k < 3; k++) { out[o + k] = i[t * 3 + k]; bx[key[t]].grow(v[i[t * 3 + k]].p); } }
    for (size_t k = 0; k + 1 < cnt.size(); k++) if (cnt[k + 1] > cnt[k]) chunks.push_back({bx[k], cnt[k] * 3, (cnt[k + 1] - cnt[k]) * 3, k % 2 == 1, (uint8_t)(k % K / 2)}); i.swap(out);
}

uint32_t MeshB::vert(vec3 p, vec3 n, vec2 uv) {
    Vtx q; q.p = xpoint(T, p); q.n = normalize(xdir(T, n));
    q.c[0] = u8(m.c.x); q.c[1] = u8(m.c.y); q.c[2] = u8(m.c.z); q.c[3] = u8(std::sqrt(m.emis / 32.0f));
    q.m[0] = m.id; q.m[1] = u8(m.rough); q.m[2] = u8(m.metal); q.m[3] = u8(m.wear);
    q.uv = m.id == M_WOOD ? vec2{std::atan2(-T.at(2, 0), T.at(0, 0)), 0} : uv; v.push_back(q);  // wood: the rotation of the piece, so the grain follows it
    return (uint32_t)v.size() - 1;
}
void MeshB::tri(uint32_t a, uint32_t b, uint32_t c) { auto& d = m.id == M_GLASS ? glass : i; d.push_back(a); d.push_back(b); d.push_back(c); }
void MeshB::quad(vec3 a, vec3 b, vec3 c, vec3 d, vec2 u0, vec2 u1) {
    vec3 n = normalize(cross(b - a, c - a));
    uint32_t i0 = vert(a, n, {u0.x, u1.y}), i1 = vert(b, n, {u1.x, u1.y}), i2 = vert(c, n, {u1.x, u0.y}), i3 = vert(d, n, {u0.x, u0.y});
    quadv(i0, i1, i2, i3);
}
void MeshB::box(vec3 c, vec3 s, float b) {
    vec3 h = s * 0.5f; b = std::min(b, 0.45f * std::min(s.x, std::min(s.y, s.z)));
    uint32_t id[3][2][2][2];  // [axis][side][s][t]
    for (int ax = 0; ax < 3; ax++) for (int sd = 0; sd < 2; sd++) {
        int a1 = (ax + 1) % 3, a2 = (ax + 2) % 3; float hh[3] = {h.x, h.y, h.z};
        for (int i = 0; i < 2; i++) for (int j = 0; j < 2; j++) {
            float p[3]; p[ax] = sd ? hh[ax] : -hh[ax]; p[a1] = (i ? 1 : -1) * (hh[a1] - b); p[a2] = (j ? 1 : -1) * (hh[a2] - b);
            float n[3] = {0, 0, 0}; n[ax] = sd ? 1.f : -1.f;
            id[ax][sd][i][j] = vert(c + vec3{p[0], p[1], p[2]}, {n[0], n[1], n[2]}, {(float)i, (float)j});
        }
        if (sd) quadv(id[ax][1][0][0], id[ax][1][1][0], id[ax][1][1][1], id[ax][1][0][1]);
        else quadv(id[ax][0][0][0], id[ax][0][0][1], id[ax][0][1][1], id[ax][0][1][0]);
    }
    if (b <= 0.0005f) return;
    for (int ax = 0; ax < 3; ax++) {  // edges parallel to axis ax, between faces a1 and a2
        int a1 = (ax + 1) % 3, a2 = (ax + 2) % 3;
        for (int s1 = 0; s1 < 2; s1++) for (int s2 = 0; s2 < 2; s2++) {
            // face a1: indices [a2][ax]; face a2: indices [ax][a1]
            uint32_t A = id[a1][s1][s2][0], B = id[a1][s1][s2][1], C = id[a2][s2][0][s1], D = id[a2][s2][1][s1];
            if (s1 == s2) quadv(A, C, D, B); else quadv(A, B, D, C);
        }
    }
    for (int x = 0; x < 2; x++) for (int y = 0; y < 2; y++) for (int z = 0; z < 2; z++) {
        uint32_t A = id[0][x][y][z], B = id[1][y][z][x], C = id[2][z][x][y];
        if ((x + y + z) & 1) tri(A, B, C); else tri(A, C, B);
    }
}
void MeshB::rbox(vec3 c, vec3 s, float r, int seg) {
    // Rounded box surface: a sphere "stretched" at its eight corners.
    vec3 h = s * 0.5f; r = std::min(r, std::min(h.x, std::min(h.y, h.z)) * 0.999f); vec3 q = h - vec3{r, r, r};
    int n = seg * 2 + 2;  // rows per face
    for (int ax = 0; ax < 3; ax++) for (int sd = -1; sd <= 1; sd += 2) {
        int a1 = (ax + 1) % 3, a2 = (ax + 2) % 3; uint32_t base = (uint32_t)v.size();
        for (int i = 0; i < n; i++) for (int j = 0; j < n; j++) {
            auto ang = [&](int k) { return k <= seg ? -PI / 4 + PI / 4 * k / seg : PI / 4 * (k - seg - 1) / seg; };
            float d[3]; d[ax] = (float)sd; d[a1] = std::tan(ang(i)); d[a2] = std::tan(ang(j));
            vec3 nn = normalize({d[0], d[1], d[2]}); float o[3]; float qq[3] = {q.x, q.y, q.z};
            o[ax] = sd * qq[ax]; o[a1] = (i <= seg ? -1 : 1) * qq[a1]; o[a2] = (j <= seg ? -1 : 1) * qq[a2];
            vert(c + vec3{o[0], o[1], o[2]} + nn * r, nn, {(float)i / (n - 1), (float)j / (n - 1)});
        }
        for (int i = 0; i < n - 1; i++) for (int j = 0; j < n - 1; j++) {
            uint32_t A = base + i * n + j, B = A + n, C = B + 1, D = A + 1;
            if (sd > 0) quadv(A, B, C, D); else quadv(A, D, C, B);
        }
    }
}
static void frameOf(vec3 d, vec3& x, vec3& y) { x = normalize(std::fabs(d.y) > 0.95f ? cross(d, {1, 0, 0}) : cross(d, {0, 1, 0})); y = cross(x, d); }

void MeshB::cyl(vec3 a, vec3 b, float r0, float r1, int seg, bool caps) {
    vec3 d = normalize(b - a), x, y; frameOf(d, x, y); float L = length(b - a), sl = (r0 - r1) / std::max(L, 1e-5f);
    uint32_t base = (uint32_t)v.size();
    for (int i = 0; i <= seg; i++) {
        float t = 2 * PI * i / seg; vec3 n = x * std::cos(t) + y * std::sin(t);
        vert(a + n * r0, n + d * sl, {(float)i / seg, 0}); vert(b + n * r1, n + d * sl, {(float)i / seg, 1});
    }
    for (int i = 0; i < seg; i++) { uint32_t k = base + i * 2; quadv(k, k + 1, k + 3, k + 2); }
    if (caps) { if (r0 > 1e-4f) disc(a, -d, r0, seg); if (r1 > 1e-4f) disc(b, d, r1, seg); }
}
void MeshB::disc(vec3 c, vec3 n, float r, int seg, float r0) {
    vec3 x, y; n = normalize(n); frameOf(n, x, y); y = cross(n, x); uint32_t base = (uint32_t)v.size();
    for (int i = 0; i <= seg; i++) { float t = 2 * PI * i / seg; vec3 q = x * std::cos(t) + y * std::sin(t); vert(c + q * r0, n, {0.5f, 0.5f}); vert(c + q * r, n, {0.5f + 0.5f * std::cos(t), 0.5f + 0.5f * std::sin(t)}); }
    for (int i = 0; i < seg; i++) { uint32_t k = base + i * 2; tri(k, k + 1, k + 3); if (r0 > 0) tri(k, k + 3, k + 2); }
}
void MeshB::sphere(vec3 c, vec3 r, int seg, float v0, float v1) {
    int rows = std::max(3, (int)(seg / 2 * (v1 - v0) + 0.5f)); uint32_t base = (uint32_t)v.size();
    for (int j = 0; j <= rows; j++) for (int i = 0; i <= seg; i++) {
        float ph = PI * mixf(v0, v1, (float)j / rows), t = 2 * PI * i / seg;
        vec3 n{std::sin(ph) * std::cos(t), std::cos(ph), std::sin(ph) * std::sin(t)};
        vert(c + n * r, {n.x / r.x, n.y / r.y, n.z / r.z}, {(float)i / seg, (float)j / rows});
    }
    for (int j = 0; j < rows; j++) for (int i = 0; i < seg; i++) { uint32_t A = base + j * (seg + 1) + i; quadv(A, A + 1, A + seg + 2, A + seg + 1); }
}
void MeshB::torus(vec3 c, vec3 axis, float R, float r, int seg, int sides, float a0, float a1) {
    vec3 n = normalize(axis), x, y; frameOf(n, x, y); y = cross(n, x); uint32_t base = (uint32_t)v.size();
    for (int i = 0; i <= seg; i++) {
        float t = mixf(a0, a1, (float)i / seg); vec3 q = x * std::cos(t) + y * std::sin(t);
        for (int j = 0; j <= sides; j++) { float s = 2 * PI * j / sides; vec3 nn = q * std::cos(s) + n * std::sin(s); vert(c + q * R + nn * r, nn, {(float)i / seg, (float)j / sides}); }
    }
    for (int i = 0; i < seg; i++) for (int j = 0; j < sides; j++) { uint32_t A = base + i * (sides + 1) + j, B = A + sides + 1; quadv(A, B, B + 1, A + 1); }
}
void MeshB::lathe(vec3 c, const std::vector<vec2>& P, int seg, bool sm) {
    size_t n = P.size();
    auto segN = [&](size_t k) { vec2 d = P[k + 1] - P[k]; float l = std::max(length(d), 1e-6f); return vec2{d.y / l, -d.x / l}; };
    auto row = [&](size_t k, vec2 nn) {
        uint32_t base = (uint32_t)v.size();
        for (int i = 0; i <= seg; i++) { float t = 2 * PI * i / seg, cs = std::cos(t), sn = std::sin(t); vert(c + vec3{cs * P[k].x, P[k].y, sn * P[k].x}, {cs * nn.x, nn.y, sn * nn.x}, {(float)i / seg, (float)k / (n - 1)}); }
        return base;
    };
    auto link = [&](uint32_t A, uint32_t B) { for (int i = 0; i < seg; i++) quadv(A + i, B + i, B + i + 1, A + i + 1); };
    if (!sm) { for (size_t k = 0; k + 1 < n; k++) { vec2 nn = segN(k); uint32_t A = row(k, nn), B = row(k + 1, nn); link(A, B); } return; }
    uint32_t prev = 0;
    for (size_t k = 0; k < n; k++) {
        vec2 a = segN(k ? k - 1 : 0), b = segN(k + 1 < n ? k : n - 2);
        if (k && k + 1 < n && dot(a, b) < 0.55f) { uint32_t r = row(k, a); link(prev, r); prev = row(k, b); }  // sharp edge
        else { uint32_t r = row(k, (a + b) * 0.5f); if (k) link(prev, r); prev = r; }
    }
}
void MeshB::tube(const std::vector<vec3>& p, float r, int seg) {
    vec3 x, y; frameOf(normalize(p[1] - p[0]), x, y); uint32_t base = (uint32_t)v.size();
    for (size_t k = 0; k < p.size(); k++) {
        vec3 d = normalize(p[std::min(k + 1, p.size() - 1)] - p[k ? k - 1 : 0]);
        x = normalize(x - d * dot(x, d)); y = cross(x, d);
        for (int i = 0; i <= seg; i++) { float t = 2 * PI * i / seg; vec3 n = x * std::cos(t) + y * std::sin(t); vert(p[k] + n * r, n, {(float)i / seg, (float)k}); }
    }
    for (size_t k = 0; k + 1 < p.size(); k++) for (int i = 0; i < seg; i++) { uint32_t A = base + (uint32_t)k * (seg + 1) + i, B = A + seg + 1; quadv(A, B, B + 1, A + 1); }
}
void MeshB::limb(const std::vector<vec3>& c, const std::vector<float>& cr, int seg, int sub) {
    std::vector<vec3> p; std::vector<float> r; int n = (int)c.size(); auto at = [&](int i) { return i < 0 ? c[0] * 2.f - c[1] : i >= n ? c[n - 1] * 2.f - c[n - 2] : c[i]; };
    for (int i = 0; i + 1 < n; i++) for (int k = 0; k < sub; k++) { float t = (float)k / sub; vec3 a = at(i - 1), b = at(i), d = at(i + 1), e = at(i + 2); p.push_back((b * 2.f + (d - a) * t + (a * 2.f - b * 5.f + d * 4.f - e) * (t * t) + (b * 3.f - a - d * 3.f + e) * (t * t * t)) * .5f); r.push_back(mixf(cr[i], cr[i + 1], t)); }
    p.push_back(c[n - 1]); r.push_back(cr[n - 1]); vec3 x, y; frameOf(normalize(p[1] - p[0]), x, y); uint32_t base = (uint32_t)v.size(); size_t N = p.size();
    for (size_t k = 0; k < N; k++) { size_t a = k ? k - 1 : 0, b = std::min(k + 1, N - 1); vec3 d = p[b] - p[a]; float L = std::max(1e-5f, length(d)), sl = (r[a] - r[b]) / L; d = d / L; x = normalize(x - d * dot(x, d)); y = cross(x, d); for (int i = 0; i <= seg; i++) { float t = 2 * PI * i / seg; vec3 q = x * std::cos(t) + y * std::sin(t); vert(p[k] + q * r[k], normalize(q + d * sl), {(float)i / seg, (float)k}); } }
    for (size_t k = 0; k + 1 < N; k++) for (int i = 0; i < seg; i++) { uint32_t A = base + (uint32_t)k * (seg + 1) + i, B = A + seg + 1; quadv(A, B, B + 1, A + 1); }
}
void MeshB::cable(vec3 a, vec3 b, float sag, float r, int n) {
    std::vector<vec3> p; for (int i = 0; i <= n; i++) { float t = (float)i / n; vec3 q = mix(a, b, t); q.y -= sag * 4 * t * (1 - t); p.push_back(q); }
    tube(p, r, 6);
}
void MeshB::rock(vec3 c, vec3 r, uint32_t seed, int sub) {
    // Subdivided, dented icosahedron with flat faces (looks like rubble).
    static const float X = .525731112f, Z = .850650808f;
    std::vector<vec3> p = {{-X,0,Z},{X,0,Z},{-X,0,-Z},{X,0,-Z},{0,Z,X},{0,Z,-X},{0,-Z,X},{0,-Z,-X},{Z,X,0},{-Z,X,0},{Z,-X,0},{-Z,-X,0}};
    std::vector<int> t = {0,1,4,0,4,9,9,4,5,4,8,5,4,1,8,8,1,10,8,10,3,5,8,3,5,3,2,2,3,7,7,3,10,7,10,6,7,6,11,11,6,0,0,6,1,6,10,1,9,11,0,9,2,11,9,5,2,7,11,2};
    for (int s = 1; s < sub; s++) {
        std::vector<int> t2; std::map<std::pair<int, int>, int> mid;
        auto md = [&](int a, int b) { auto k = std::minmax(a, b); auto it = mid.find(k); if (it != mid.end()) return it->second; p.push_back(normalize(p[a] + p[b])); return mid[k] = (int)p.size() - 1; };
        for (size_t k = 0; k < t.size(); k += 3) { int a = t[k], b = t[k + 1], d = t[k + 2], ab = md(a, b), bd = md(b, d), da = md(d, a); for (int q : {a, ab, da, ab, b, bd, da, bd, d, ab, bd, da}) t2.push_back(q); }
        t = t2;
    }
    Rng g(seed); for (auto& q : p) q = q * g.r(0.72f, 1.18f) * r + c;
    for (size_t k = 0; k < t.size(); k += 3) {
        vec3 a = p[t[k]], b = p[t[k + 1]], d = p[t[k + 2]], n = normalize(cross(b - a, d - a)); if (dot(n, a - c) < 0) { std::swap(b, d); n = -n; }
        uint32_t i0 = vert(a, n, {0, 0}), i1 = vert(b, n, {1, 0}), i2 = vert(d, n, {0, 1}); tri(i0, i1, i2);
    }
}
void MeshB::slab(vec3 c, vec3 s, const mat4& rot, uint32_t seed) {
    // Irregular polygon, extruded.
    Rng g(seed); int n = g.i(5, 8); std::vector<vec3> top, bot;
    for (int k = 0; k < n; k++) { float a = 2 * PI * (k + g.r(-0.3f, 0.3f)) / n, r = g.r(0.75f, 1.1f); vec3 q{std::cos(a) * r * s.x * 0.5f, 0, -std::sin(a) * r * s.z * 0.5f}; top.push_back(q + vec3{0, s.y / 2, 0}); bot.push_back(q * g.r(0.9f, 1.05f) - vec3{0, s.y / 2, 0}); }
    push(translate(c) * rot);
    uint32_t b0 = (uint32_t)v.size(); for (auto& q : top) vert(q, {0, 1, 0}); for (int k = 1; k + 1 < n; k++) tri(b0, b0 + k, b0 + k + 1);
    b0 = (uint32_t)v.size(); for (auto& q : bot) vert(q, {0, -1, 0}); for (int k = 1; k + 1 < n; k++) tri(b0, b0 + k + 1, b0 + k);
    for (int k = 0; k < n; k++) { int l = (k + 1) % n; quad(bot[k], bot[l], top[l], top[k]); }
    pop();
}
void MeshB::leafQuad(vec3 c, vec3 n, float s, float roll, int layer, vec3 shadeN) {
    vec3 x, y; n = normalize(n); frameOf(n, x, y); y = cross(n, x); vec3 a = x * std::cos(roll) + y * std::sin(roll), b = cross(n, a); a *= s / 2; b *= s / 2; float L = layer * 2.0f;
    uint32_t i0 = vert(c - a - b, shadeN, {L, 1}), i1 = vert(c + a - b, shadeN, {L + 1, 1}), i2 = vert(c + a + b, shadeN, {L + 1, 0}), i3 = vert(c - a + b, shadeN, {L, 0});
    quadv(i0, i1, i2, i3);
}
void MeshB::decal(vec3 c, vec3 n, vec3 up, float w, float h, int layer, vec2 u0, vec2 u1) {
    n = normalize(n); vec3 r = normalize(cross(up, n)); up = cross(n, r); r *= w / 2; up *= h / 2; float L = layer * 2.0f; if (m.id == M_DECAL) signs.push_back({xpoint(T, c), normalize(xdir(T, n)), xdir(T, r), xdir(T, up), layer, u0, u1});
    quad(c - r - up, c + r - up, c + r + up, c - r + up, {L + u0.x, u0.y}, {L + u1.x, u1.y});
}
void MeshB::append(const MeshData& o, const mat4& t) {
    uint32_t base = (uint32_t)v.size(); mat4 M = T * t;
    for (Vtx q : o.v) { q.p = xpoint(M, q.p); q.n = normalize(xdir(M, q.n)); v.push_back(q); }
    for (uint32_t k : o.i) i.push_back(k + base);
    for (uint32_t k : o.glass) glass.push_back(k + base);
}
