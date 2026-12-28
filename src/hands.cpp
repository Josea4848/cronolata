// The player's hands: leather gloves made of one continuous surface, not of parts placed side by side.
// The hand is a distance field (bones of varying radius that blend together) and the mesh is taken from it once, when the game opens.
// The fingers close by themselves around what they hold: each joint turns until the finger touches the object.
// Measurements in meters. Origin at the wrist, fingers towards +y, back of the hand towards +z. Left hand: thumb at +x; the right one is its mirror.
#include <array>
#include <functional>
#include <memory>
#include "hands.hpp"
using namespace pal;

namespace {
struct Bone { vec3 a, b; float ra, rb; };
struct Hand { Bone ray[4], seg[4][3], th[3], pad[4]; vec3 nail; std::vector<std::pair<vec3, vec3>> crease; };
using Field = std::function<float(vec3)>;
const vec3 KN[4] = {{.0315f, .0915f, -.001f}, {.0105f, .0960f, .0025f}, {-.0105f, .0905f, .001f}, {-.0305f, .0800f, -.004f}};
const float LEN[4][3] = {{.045f, .027f, .020f}, {.050f, .031f, .021f}, {.046f, .029f, .021f}, {.036f, .022f, .018f}};
const float RAD[4][4] = {{.0118f, .0108f, .0101f, .0090f}, {.0120f, .0110f, .0103f, .0092f}, {.0115f, .0105f, .0098f, .0088f}, {.0105f, .0096f, .0089f, .0080f}};
const float TR[4] = {.0165f, .0132f, .0123f, .0106f};
const vec3 T0{.0190f, .0140f, -.0080f};

float bone(vec3 p, const Bone& b) { vec3 d = b.b - b.a, q = p - b.a; float t = sat(dot(q, d) / dot(d, d)); return length(q - d * t) - mixf(b.ra, b.rb, t); }
// Thumb phalanx: oval, wider than thick (n points to the nail), with a radius of its own in the middle
float oval(vec3 p, const Bone& b, float mid, vec3 n, float fa, float fb) { vec3 d = b.b - b.a, q = p - b.a; float t = sat(dot(q, d) / dot(d, d)); n = normalize(n - d * (dot(n, d) / dot(d, d))); q = q - d * t; float f = mixf(fa, fb, t); q = q + n * (dot(q, n) * (1 / f - 1)); return (length(q) - (mixf(b.ra, b.rb, t) + 4 * t * (1 - t) * (mid - (b.ra + b.rb) * .5f))) * .9f; }
float smin(float a, float b, float k) { float h = std::max(k - std::fabs(a - b), 0.f) / k; return std::min(a, b) - h * h * k * .25f; }

float field(const Hand& h, vec3 p) {
    float palm = 9; for (auto& b : h.ray) palm = smin(palm, bone(p, b), .014f); for (auto& b : h.pad) palm = smin(palm, bone(p, b), .016f);
    for (float x : {-.0100f, .0100f}) palm = smin(palm, bone(p, {{x, .016f, 0}, {x * .80f, -.031f, 0}, .0205f, .0160f}), .012f);  // wrist
    if (p.z > -.004f && p.y > .026f && p.y < .086f) for (int i = 0; i < 3; i++) { float t = (p.y - .006f) / .087f, x = mixf(mixf(.012f, -.012f, i * .5f), (KN[i].x + KN[i + 1].x) * .5f, t), d = (p.x - x) / .0016f; palm -= .0011f * std::exp(-d * d) * smooth(.026f, .036f, p.y) * smooth(.086f, .074f, p.y); }  // the three seams on the back
    float fg = 9; for (auto& f : h.seg) { float d = smin(smin(bone(p, f[0]), bone(p, f[1]), .004f), bone(p, f[2]), .004f); fg = smin(fg, d, .0022f); }
    float d = smin(palm, fg, .010f), t = smin(oval(p, h.th[1], .0119f, h.nail, .95f, .88f), oval(p, h.th[2], .0120f, h.nail, .88f, .76f), .008f); d = smin(d, bone(p, h.th[0]), .022f); d = smin(d, t, mixf(.010f, .0022f, smooth(.018f, .034f, length(p - h.th[0].b))));
    if (std::fabs(t) < .005f) {  // glove seam: runs along the inside of the thumb and disappears before the tip
        const Bone &B1 = h.th[1], &B2 = h.th[2]; const vec3 ax = normalize(B2.b - B1.a), sd = normalize(cross(ax, h.nail)), up = cross(sd, ax), q = p - B1.a; const float x = dot(q, ax) / length(B2.b - B1.a), z = dot(q, up) - mixf(0, dot(B1.b - B1.a, up), sat(x * 1.8f)), s1 = (std::atan2(dot(q, sd), z) - .95f) * 6.5f;
        d -= .0007f * std::exp(-s1 * s1) * smooth(.02f, .22f, x) * smooth(1.0f, .86f, x) * smooth(.005f, .003f, std::fabs(t)); }
    if (d < .004f) for (auto& c : h.crease) { vec3 q = p - c.first; float r = length(q) / .0185f; if (r > 1.4f) continue; float x = dot(q, c.second); d += std::exp(-r * r * r * r) * (.0007f * std::exp(-x * x / 6e-6f) - .0002f * std::exp(-(std::fabs(x) - .0056f) * (std::fabs(x) - .0056f) / 9e-6f)); }  // leather creases at the joints
    return d;
}

vec3 aim(float flex, float side) { return normalize(vec3{std::sin(side), std::cos(side) * std::cos(flex), -std::cos(side) * std::sin(flex)}); }
void finger(Hand& h, int i, const float a[3], float side) { vec3 p = KN[i]; float f = 0; for (int j = 0; j < 3; j++) { f += a[j]; vec3 q = p + aim(f, side) * LEN[i][j]; h.seg[i][j] = {p, q, RAD[i][j], RAD[i][j + 1]}; p = q; } }
vec3 elbow(vec3 a, vec3 b, float l1, float l2, vec3 pole) { vec3 d = b - a; float L = std::min(length(d), (l1 + l2) * .998f); d = normalize(d); float x = (l1 * l1 - l2 * l2 + L * L) / (2 * L); return a + d * x + normalize(pole - d * dot(pole, d)) * std::sqrt(std::max(0.f, l1 * l1 - x * x)); }

struct Grasp { mat4 at; bool right; float most[3]; float ratio[3]; float side[4]; vec3 thumb, pole; Field solid; };  // solid: distance to the object, in the object's space
float slab(vec3 p, vec3 c, vec3 s, float r) { vec3 q{std::fabs(p.x - c.x) - s.x * .5f + r, std::fabs(p.y - c.y) - s.y * .5f + r, std::fabs(p.z - c.z) - s.z * .5f + r}; return length(vec3{std::max(q.x, 0.f), std::max(q.y, 0.f), std::max(q.z, 0.f)}) + std::min(std::max(q.x, std::max(q.y, q.z)), 0.f) - r; }
mat4 frame(vec3 o, vec3 y, vec3 z) { y = normalize(y); vec3 x = normalize(cross(y, z)); return basis(x, y, cross(x, y), o); }

const Grasp& grasp(HandPose p) {
    static const std::array<Grasp, HAND_N> G = [] { std::array<Grasp, HAND_N> g;
        g[HAND_FREE] = {mat4(), true, {.62f, .95f, .50f}, {1, 1.5f, .8f}, {.05f, .01f, -.03f, -.08f}, {.0370f, .0960f, -.0400f}, {1, .1f, .2f}, nullptr};
        // cell handle: a bar along x, passing through the origin
        { const vec3 y = normalize(vec3{0, .26f, -.966f}), z = normalize(vec3{0, .966f, .26f}); g[HAND_GRIP] = {frame(y * -.0800f + z * .0238f, y, z), true, {1.45f, 1.75f, 1.1f}, {1, 1.15f, .8f}, {-.02f, 0, .01f, .03f}, {.0100f, .0800f, -.0700f}, {1, -.3f, -.5f}, [](vec3 q) { return bone(q, {{-.053f, 0, 0}, {.053f, 0, 0}, .0075f, .0075f}); }}; }
        // left side of the Tin: palm on the flank, fingers behind, thumb on the screen frame
        g[HAND_LATA] = {frame({-.1640f, -.0740f, .0060f}, {.05f, .50f, -.87f}, {-1, 0, 0}), false, {1.55f, 1.0f, .7f}, {1, .75f, .5f}, {.06f, .02f, -.03f, -.08f}, {}, {.14f, -.87f, .50f}, [](vec3 q) { return std::min(slab(q, {0, 0, -.045f}, {.270f, .205f, .085f}, .026f), std::min(slab(q, {0, 0, -.007f}, {.278f, .213f, .013f}, .006f), slab(q, {-.030f, .014f, .006f}, {.184f, .144f, .022f}, .010f))); }};
        // cartridge held like a key: it points to -x, pinched between the thumb (in front) and the side of the index finger; fingers closed
        g[HAND_PINCH] = {frame({.0953f, -.0091f, -.0545f}, {-.94f, .34f, 0}, {.34f, .94f, 0}), true, {1.10f, 1.70f, 1.0f}, {1, 1.55f, .9f}, {-.02f, 0, .02f, .04f}, {}, {1, -.25f, .35f}, [](vec3 q) { return slab(q, {-.0297f, 0, 0}, {.0594f, .0918f, .0189f}, .005f); }};
        // flashlight: upright handle (y), lens towards -z; in one hand the thumb presses the button, in the other it is raised
        for (HandPose q : {HAND_TORCH, HAND_TORCH_UP}) { const vec3 y = normalize(vec3{0, .34f, -.94f}), z{1, 0, 0}; g[q] = {frame(y * -.0780f + z * .0305f, y, z), true, {1.5f, 1.5f, 1.0f}, {1, 1.0f, .7f}, {.05f, .02f, 0, -.02f}, {}, {.8f, -.2f, -.6f}, [](vec3 k) { return bone(k, {{0, -.075f, 0}, {0, .060f, 0}, .0165f, .0165f}); }}; }
        // items of the item bar: a sheet and a small cylinder pinched like the cartridge; a pot with the hand closed around it; a coil of wire hanging from the fingers
        { const vec3 y{-.94f, .34f, 0}, z{.34f, .94f, 0}; g[HAND_CARD] = g[HAND_ROUND] = g[HAND_PINCH]; g[HAND_CARD].at = frame({.0953f, -.0091f, -.0460f}, y, z); g[HAND_CARD].solid = [](vec3 q) { return slab(q, {-.0297f, 0, 0}, {.0594f, .0918f, .0020f}, .0009f); }; g[HAND_ROUND].at = frame({.0953f, -.0091f, -.0580f}, y, z); g[HAND_ROUND].solid = [](vec3 q) { return bone(q, {{-.120f, 0, 0}, {.004f, 0, 0}, .0130f, .0130f}); }; }
        // the pot: below the rim, which rests on the hand; the forearm comes from the right, the fingers go round the far side and the thumb lies across the near one
        { const vec3 y = normalize(vec3{-.58f, .14f, -.86f}), z0{.86f, 0, -.58f}, z = normalize(z0 - y * dot(z0, y)); g[HAND_POT] = {frame(y * -.0840f + z * .0660f + vec3{0, -.0220f, 0}, y, z), true, {1.2f, 1.2f, .9f}, {1, 1.0f, .7f}, {.05f, .02f, -.01f, -.04f}, {}, {.9f, .1f, -.2f}, [](vec3 k) {
            const float r = std::hypot(k.x, k.z); return std::min({bone(k, {{0, -.049f, 0}, {0, .036f, 0}, .0405f, .0532f}), std::max(r - .0607f, std::fabs(k.y - .0418f) - .0077f), slab(k, {0, .004f, .0515f}, {.040f, .020f, .004f}, .001f)}); }}; }  // clay, rim and label
        // the brush: the fist closes around the handle, and the thumb lies along it, pointing to the bristles
        { const vec3 y = normalize(vec3{0, .34f, -.94f}), z{1, 0, 0}; g[HAND_BRUSH] = {frame(y * -.0790f + z * .0300f, y, z), true, {1.5f, 1.75f, 1.1f}, {1, 1.15f, .8f}, {.03f, .01f, 0, .01f}, {}, {.8f, -.2f, -.6f}, [](vec3 k) { return bone(k, {{0, -.080f, 0}, {0, .104f, 0}, .0106f, .0084f}); }}; }
        // the crystal: it stands in the open hand, palm up, and the fingers rise between the shards; the forearm comes from below, on the right
        { const vec3 y = normalize(vec3{-.36f, .35f, -.87f}), z = normalize(vec3{0, -1, 0} + y * y.y); static const auto shards = crystalShards(11, .20f); static const mat4 back = inverse(crystalHeld() * scale({5, 5, 5}));
          const Field f = [](vec3 k) { k = xpoint(back, k); float d = 9; for (auto& c : shards) d = std::min(d, std::min(bone(k, {c.o, c.neck, c.r * .8f, c.r}), bone(k, {c.neck, c.tip, c.r, .0006f}))); return std::max(d, -k.y); };
          g[HAND_CUP] = {frame(xpoint(crystalHeld(), {}) - y * .0600f + z * .0250f, y, z), true, {1.3f, 1.1f, .8f}, {1, .8f, .6f}, {.10f, .03f, -.04f, -.10f}, {}, {1, -.1f, -.2f}, f}; }
        g[HAND_COIL] = g[HAND_GRIP]; g[HAND_COIL].solid = [](vec3 q) { return slab(q, {0, 0, 0}, {.110f, .0160f, .0420f}, .007f); };
        auto inv = [](const mat4& m, vec3 w, bool r) { vec3 q = w - xpoint(m, {0, 0, 0}); vec3 l{dot(q, xdir(m, {1, 0, 0})), dot(q, xdir(m, {0, 1, 0})), dot(q, xdir(m, {0, 0, 1}))}; if (r) l.x = -l.x; return l; };
        g[HAND_LATA].thumb = inv(g[HAND_LATA].at, {-.1110f, .0290f, .0258f}, false); g[HAND_PINCH].thumb = inv(g[HAND_PINCH].at, {-.0120f, .0010f, .0184f}, true); g[HAND_TORCH].thumb = inv(g[HAND_TORCH].at, {-.0290f, .0330f, .0000f}, true); g[HAND_TORCH_UP].thumb = inv(g[HAND_TORCH_UP].at, {-.0370f, .0420f, .0040f}, true);
        g[HAND_CARD].thumb = inv(g[HAND_CARD].at, {-.0120f, .0010f, .0105f}, true); g[HAND_ROUND].thumb = inv(g[HAND_ROUND].at, {-.0120f, .0010f, .0222f}, true);
        // the thumb comes in from one side until it rests on the object, and its joint bends away from it
        auto settle = [&](HandPose p, vec3 from, vec3 to) { Grasp& c = g[p]; for (int k = 0; k < 120 && c.solid(from) > .0108f; k++) from = mix(from, to, .02f); c.thumb = inv(c.at, from, true); const vec3 ax = normalize(c.thumb - T0), u = normalize(c.pole - ax * dot(c.pole, ax)), v = cross(ax, u); float best = -9; vec3 pole = u;
            for (int k = -9; k <= 9; k++) { const float a = k * .175f; const vec3 q = u * std::cos(a) + v * std::sin(a), e = elbow(T0, c.thumb, .046f, .058f, q); float room = .001f; for (int n = 3; n <= 10; n++) for (int s = 0; s < 2; s++) { vec3 w = s ? mix(e, c.thumb, n * .1f) : mix(T0, e, n * .1f); w.x = -w.x; room = std::min(room, c.solid(xpoint(c.at, w)) - (s ? mixf(.0142f, .0104f, n * .1f) : mixf(.0165f, .0135f, n * .1f))); } if (const float worth = room - .0004f * std::fabs(a); worth > best) best = worth, pole = q; }
            c.pole = pole; };
        settle(HAND_CUP, xpoint(crystalHeld(), {0, .26f, 0}) + vec3{.085f, .004f, .030f}, xpoint(crystalHeld(), {0, .26f, 0})); settle(HAND_POT, {.004f, .012f, .110f}, {-.004f, .012f, 0}); settle(HAND_BRUSH, {.016f, .079f, .060f}, {0, .079f, 0});
        return g; }();
    return G[p];
}
Hand pose(HandPose which) {
    const Grasp& g = grasp(which); Hand h; auto world = [&](vec3 q) { if (g.right) q.x = -q.x; return xpoint(g.at, q); };
    for (int i = 0; i < 4; i++) { float x = KN[i].x; h.ray[i] = {{x * .52f, .010f, KN[i].z * .5f}, KN[i], .0180f, .0150f - (i == 3 ? .0018f : 0)}; }
    h.pad[0] = {{.0170f, .0180f, -.0075f}, {.0260f, .0480f, -.0120f}, .0165f, .0125f}; h.pad[1] = {{-.0185f, .0180f, -.0070f}, {-.0275f, .0600f, -.0090f}, .0155f, .0125f};
    for (int i = 0; i < 4; i++) {
        float a[3] = {0, 0, 0}; if (!g.solid) for (int j = 0; j < 3; j++) a[j] = g.most[j] * (1 + .10f * (i - 1)); else { a[0] = -.25f; bool stop[3] = {}; const float st = .02f;
            auto hits = [&](int from) { for (int j = from; j < 3; j++) { const Bone& b = h.seg[i][j]; for (int k = 1; k <= 8; k++) { float t = k / 8.f; if (g.solid(world(mix(b.a, b.b, t))) < mixf(b.ra, b.rb, t) - .0010f) return j; } } return -1; };
            for (int n = 0; n < 200; n++) for (int j = 0; j < 3; j++) { if (stop[j]) continue; float o = a[j]; a[j] = std::min(g.most[j], a[j] + st * g.ratio[j]); finger(h, i, a, g.side[i]); if (int w = hits(j); w >= 0) { a[j] = o; for (int q = 0; q <= std::min(w, j); q++) stop[q] = true; } else if (a[j] >= g.most[j]) stop[j] = true; } }
        finger(h, i, a, g.side[i]); for (int j = 0; j < 3; j++) { vec3 u = normalize(h.seg[i][j].b - h.seg[i][j].a), o = j ? normalize(h.seg[i][j - 1].b - h.seg[i][j - 1].a) : vec3{0, 1, 0}; if (j) h.crease.push_back({h.seg[i][j].a, normalize(u + o)}); }
    }
    const float l1 = .046f, l2 = .058f; vec3 k = elbow(T0, g.thumb, l1, l2, g.pole), e = k + normalize(g.thumb - k) * l2, m = mix(k, e, .56f) + normalize(cross(cross(e - k, k - T0), e - k)) * -.0035f; h.nail = normalize(vec3{.80f, 0, .60f});
    if (g.solid) {  // the nail faces away from the object, and the last phalanx lies on it
        const float o = .002f; auto f = [&](vec3 q) { return g.solid(world(q)); }; h.nail = normalize(vec3{f(e + vec3{o, 0, 0}) - f(e - vec3{o, 0, 0}), f(e + vec3{0, o, 0}) - f(e - vec3{0, o, 0}), f(e + vec3{0, 0, o}) - f(e - vec3{0, 0, o})});
        vec3 a = normalize(e - k), s = normalize(a - h.nail * dot(a, h.nail)); m = e - normalize(mix(a, s, .75f)) * .026f; }
    h.th[0] = {T0, k, .0165f, .0118f}; h.th[1] = {k, m, .0142f, .0119f}; h.th[2] = {m, e, .0119f, .0104f}; h.crease.push_back({m, normalize(e - k)}); h.pad[2] = {mix(T0, k, .70f), KN[0] - vec3{.003f, .026f, .005f}, .0095f, .0095f}; h.pad[3] = {{.0120f, .0030f, -.0030f}, mix(T0, k, .72f), .0165f, .0128f}; return h;  // the skin between the thumb and the index finger, and the flesh from the wrist to the joint
}
}  // namespace

mat4 handAt(HandPose p) { return grasp(p).at; }
mat4 crystalHeld() { return translate({0, -.050f, 0}) * rotZ(.10f) * scale({.20f, .20f, .20f}); }
mat4 brushHeld() { return rotY(1.25f) * rotZ(-PI / 2) * scale({.80f, .80f, .80f}) * translate({-.110f, -.0090f, 0}) * rotY(-.6f) * translate({-.02f, -.218f, -.01f}); }  // the mesh lies across the mouth of the can (paintBrush); here the bristles point to +y
float gloveAt(HandPose p, vec3 q) { static std::array<std::unique_ptr<Hand>, HAND_N> H; if (!H[p]) H[p] = std::make_unique<Hand>(pose(p)); const Grasp& g = grasp(p); q = xpoint(inverse(g.at), q); if (g.right) q.x = -q.x; return field(*H[p], q); }

// The surface nets method: one vertex per cube crossed by the surface d = 0. paint gives the material from the point, the normal and how deep in a crevice it is (1 in the open).
void skinField(Props& b, const std::function<float(vec3)>& field, vec3 lo, vec3 hi, float S, bool mirror, const std::function<Mat(vec3, vec3, float)>& paint) {
    const int nx = (int)((hi.x - lo.x) / S) + 2, ny = (int)((hi.y - lo.y) / S) + 2, nz = (int)((hi.z - lo.z) / S) + 2, B = 6; auto id = [&](int x, int y, int z) { return (size_t)(z * ny + y) * nx + x; }; auto P = [&](float x, float y, float z) { return lo + vec3{x, y, z} * S; };
    std::vector<float> d((size_t)nx * ny * nz, 1.f); for (int z = 0; z < nz; z += B) for (int y = 0; y < ny; y += B) for (int x = 0; x < nx; x += B) { float c = field(P(x + B * .5f, y + B * .5f, z + B * .5f)); const bool far = std::fabs(c) > S * B * 1.2f; for (int k = z; k < std::min(nz, z + B); k++) for (int j = y; j < std::min(ny, y + B); j++) for (int i = x; i < std::min(nx, x + B); i++) d[id(i, j, k)] = far ? c : field(P((float)i, (float)j, (float)k)); }
    std::vector<uint32_t> vi(d.size(), ~0u); const Mat old = b.m;
    for (int z = 0; z + 1 < nz; z++) for (int y = 0; y + 1 < ny; y++) for (int x = 0; x + 1 < nx; x++) {
        float q[8]; int in = 0; for (int k = 0; k < 8; k++) { q[k] = d[id(x + (k & 1), y + (k >> 1 & 1), z + (k >> 2))]; in += q[k] < 0; } if (!in || in == 8) continue;
        vec3 m{}; int n = 0; for (int k = 0; k < 8; k++) for (int e = 1; e < 8; e <<= 1) { if (k & e) continue; float u = q[k], w = q[k | e]; if ((u < 0) == (w < 0)) continue; float t = u / (u - w); m += vec3{(float)(k & 1), (float)(k >> 1 & 1), (float)(k >> 2)} + vec3{(float)(e & 1), (float)(e >> 1 & 1), (float)(e >> 2)} * t; n++; }
        vec3 p = P((float)x, (float)y, (float)z) + m * (S / n); auto grad = [&](vec3 a) { const float e = .0005f; return normalize(vec3{field(a + vec3{e, 0, 0}) - field(a - vec3{e, 0, 0}), field(a + vec3{0, e, 0}) - field(a - vec3{0, e, 0}), field(a + vec3{0, 0, e}) - field(a - vec3{0, 0, e})}); };
        vec3 g = grad(p); p = p - g * clampf(field(p), -S, S); g = grad(p); float ao = 0; for (int k = 1; k <= 4; k++) ao += std::max(0.f, k * .0032f - field(p + g * (k * .0032f))) / (k * .0032f) * .25f; ao = 1 - .85f * std::min(1.f, ao);  // darker in the gaps
        vi[id(x, y, z)] = (uint32_t)b.v.size(); b.m = paint(p, g, ao); if (mirror) p.x = -p.x, g.x = -g.x; b.vert(p, g); }
    for (int z = 1; z + 1 < nz; z++) for (int y = 1; y + 1 < ny; y++) for (int x = 1; x + 1 < nx; x++) { const float a = d[id(x, y, z)]; for (int e = 0; e < 3; e++) { const float w = d[id(x + (e == 0), y + (e == 1), z + (e == 2))]; if ((a < 0) == (w < 0)) continue; int s = (e + 1) % 3, t = (e + 2) % 3; auto at = [&](int ds, int dt) { int o[3] = {x, y, z}; o[s] -= ds; o[t] -= dt; return vi[id(o[0], o[1], o[2])]; }; uint32_t A = at(1, 1), B2 = at(0, 1), C = at(0, 0), D = at(1, 0); if ((a < 0) != mirror) b.quadv(A, B2, C, D); else b.quadv(A, D, C, B2); } }
    b.m = old;
}

void buildHand(Props& b, HandPose which) {
    const Hand h = pose(which); const bool right = grasp(which).right; vec3 lo{9, 9, 9}, hi{-9, -9, -9}; const vec3 c{.41f, .262f, .152f}; const Mat old = b.m;
    auto grow = [&](const Bone& q) { for (vec3 c : {q.a, q.b}) { float r = std::max(q.ra, q.rb) + .004f; lo = vmin(lo, c - vec3{r, r, r}); hi = vmax(hi, c + vec3{r, r, r}); } };
    for (auto& q : h.ray) grow(q); for (auto& q : h.pad) grow(q); for (auto& f : h.seg) for (auto& q : f) grow(q); for (auto& q : h.th) grow(q); lo = vmin(lo, {-.034f, -.060f, -.026f}); hi = vmax(hi, {.034f, 0, .026f});
    skinField(b, [&](vec3 p) { return field(h, p); }, lo, hi, .0021f, right, [&](vec3, vec3, float ao) { return mk(c * (.45f + .55f * ao), M_GLOVE, .62f, 0, 0, .3f); });
    // wrist strap, with the brass button on the back of the hand
    const float sx = right ? -1.f : 1.f; b.mat(c * .42f, M_GLOVE, .85f, 0, 0, .3f); b.skin(8, 44, [&](float u, float w) { float a = -2 * PI * w, q = PI * u, o = .0006f + .0024f * std::sin(q); return vec3{std::sin(a) * (.0312f + o), -.0165f - .0075f * std::cos(q), std::cos(a) * (.0212f + o)}; }, false);
    b.mat(brass, M_BRASS, .3f, 1, 0, .3f); b.sphere({sx * .006f, -.0165f, .0242f}, {.0050f, .0050f, .0022f}, 12); b.m = old;
}
