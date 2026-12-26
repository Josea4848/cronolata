// The jump suits in the glass lockers of the Cronotron room: rubberized canvas with real folds, bellows at the joints and a brass helmet hung by its ring.
#include "props.hpp"
using namespace pal;
static const vec3 BAK{.10f, .09f, .085f}, HAMMER{.36f, .44f, .42f};

static float ease(float a, float b, float x) { const float t = sat((x - a) / (b - a)); return t * t * (3 - 2 * t); }
template <int N> static float along(const vec2 (&k)[N], float x) {  // smooth curve through the pairs (x, value), x growing
    if (x <= k[0].x) return k[0].y; for (int i = 0; i + 1 < N; i++) if (x <= k[i + 1].x) return mixf(k[i].y, k[i + 1].y, ease(k[i].x, k[i + 1].x, x)); return k[N - 1].y;
}

// Brass helmet: a dome, a big round window in front and a small one on each side, all bolted; on top, the ring it hangs by.
void Props::diverHelmet() {
    mat(brass, M_BRASS, .3f, 1); lathe({0, 0, 0}, {{.126f, 0}, {.136f, .004f}, {.136f, .020f}, {.126f, .026f}, {.128f, .045f}, {.146f, .085f}, {.155f, .135f}, {.151f, .185f}, {.133f, .235f}, {.098f, .274f}, {.050f, .297f}, {.018f, .302f}, {0, .303f}}, 36);
    for (int s = -1; s <= 1; s++) {
        const float r = s ? .043f : .066f, y = s ? .165f : .150f, z0 = s ? .118f : .108f, z1 = s ? .164f : .172f; push(rotY(s * 1.36f) * translate({0, y, 0}));
        mat(brass, M_BRASS, .28f, 1); cyl({0, 0, z0}, {0, 0, z1}, r + .012f, r + .008f, 30, false); torus({0, 0, z1}, {0, 0, 1}, r + .003f, .0075f, 34, 8); mat({.035f, .055f, .055f}, M_PAINT, .06f); sphere({0, 0, z1 - .012f}, {r, r, .010f}, 22);
        mat(brass, M_BRASS, .4f, 1); const int n = s ? 6 : 8; for (int k = 0; k < n; k++) { const float a = (k + .5f) * 2 * PI / n; const vec3 q{std::cos(a) * (r + .013f), std::sin(a) * (r + .013f), 0}; cyl(q + vec3{0, 0, z1 - .012f}, q + vec3{0, 0, z1 + .006f}, .0055f, .0050f, 6); } pop();
    }
    mat(brass, M_BRASS, .3f, 1); cyl({0, .296f, 0}, {0, .312f, 0}, .020f, .015f, 14); torus({0, .328f, 0}, {0, 0, 1}, .017f, .0042f, 20, 7);  // ring
    cyl({-.075f, .245f, -.070f}, {-.105f, .285f, -.090f}, .016f, .014f, 12); mat(BAK, M_PAINT, .5f); cyl({-.105f, .285f, -.090f}, {-.110f, .292f, -.094f}, .018f, .018f, 12);  // relief valve
    mat(brass, M_BRASS, .35f, 1); for (int s = -1; s <= 1; s += 2) { cyl({s * .095f, .050f, .082f}, {s * .108f, .040f, .106f}, .015f, .015f, 12); }  // where the hoses go in
}

// Suit standing in the locker, held up by the helmet. Origin on the locker floor, front +z. worn: 2089, the canvas gave way and the whole thing sagged.
void Props::jumpSuit(bool worn, int which, float em) {
    const vec3 C = worn ? vec3{.44f, .36f, .22f} : vec3{.80f, .56f, .17f}, DK = C * vec3{.62f, .56f, .52f}, RUB = worn ? vec3{.10f, .09f, .08f} : vec3{.055f, .055f, .058f}, HIDE = worn ? vec3{.20f, .14f, .10f} : vec3{.24f, .13f, .07f};
    const float SQ = worn ? .86f : 1, tilt = worn ? (which ? .16f : -.12f) : 0; const auto D = [&](vec3 p) { const float h = std::max(0.f, p.y - .30f), y = p.y < .30f ? p.y : .30f + h * SQ; return vec3{p.x + tilt * h * h, y, p.z + (worn ? .10f * h * h : 0)}; };  // everything made of cloth goes through here
    const float FO = worn ? 2.1f : 1; const auto canvas = [&] { mat(C, M_PAINT, .92f, 0, 0, worn ? .45f : .25f); };
    // Folds: diagonal ones pulled by whatever is tight, plus small ones that never repeat
    const auto fold = [&](float a, float y, float tight) { return FO * (.0052f * tight * std::sin(a * 2 + y * 74 + 1.6f * std::sin(y * 23 + a)) + .0030f * std::sin(a * 5 - y * 41 + 2 * std::sin(a * 2 + y * 9)) + .0022f * std::sin(a * 3 + y * 19)); };
    // Torso
    static const vec2 RX[] = {{.86f, .150f}, {.93f, .182f}, {1.05f, .158f}, {1.18f, .186f}, {1.33f, .204f}, {1.42f, .186f}, {1.50f, .125f}}, RZ[] = {{.86f, .100f}, {.93f, .128f}, {1.05f, .112f}, {1.18f, .128f}, {1.33f, .140f}, {1.42f, .124f}, {1.50f, .118f}};
    const auto body = [&](float a, float y, float out) { const float t = std::exp(-std::pow((y - 1.05f) / .07f, 2.f)) + .5f * std::exp(-std::pow((y - 1.45f) / .05f, 2.f)), f = fold(a, y, t) + out, sq = 1 + .10f * std::pow(std::sin(2 * a), 2.f); return D({std::cos(a) * (along(RX, y) * sq + f), y, std::sin(a) * (along(RZ, y) * sq + f)}); };
    canvas(); skin(44, 46, [&](float u, float w) { return body(u * 2 * PI, mixf(.86f, 1.505f, w), 0); }, true);
    // Limbs: horizontal slices along a line
    const auto sleeve = [&](const std::vector<vec3>& p, const std::vector<float>& r, float seed, float tightAt, float w0) {
        const int n = (int)p.size() - 1; const auto at = [&, n](float w, float& rr) { const float q = clampf(w, 0, 1) * n; const int i = std::min((int)q, n - 1); const float t = q - i; const vec3 a = p[std::max(0, i - 1)], b = p[i], c = p[i + 1], d = p[std::min(n, i + 2)]; rr = mixf(r[i], r[i + 1], t * t * (3 - 2 * t)); return (b * 2.f + (c - a) * t + (a * 2.f - b * 5.f + c * 4.f - d) * (t * t) + (b * 3.f - a - c * 3.f + d) * (t * t * t)) * .5f; };
        skin(26, 44, [&](float u, float w) { float rr; const vec3 c = at(w, rr); const float a = u * 2 * PI, k = std::exp(-std::pow((c.y - tightAt) / w0, 2.f)); rr += fold(a + seed, c.y, .55f + 1.3f * k); return D(c + vec3{std::cos(a) * rr, 0, std::sin(a) * rr}); }, false);
    };
    const auto bellows = [&](vec3 lo, vec3 hi, float r, int n) { mat(RUB, M_PAINT, .55f, 0, 0, worn ? .45f : .2f); for (int i = 0; i <= n; i++) { const vec3 c = D(lo + (hi - lo) * ((float)i / n)); torus(c, normalize(D(hi) - D(lo)), r, .0085f * (i % n ? 1 : 1.25f), 26, 7); } };
    const auto ringAt = [&](vec3 c, float r, float h) { mat(worn ? brass * .6f : brass, M_BRASS, .32f, 1); cyl(D(c - vec3{0, h / 2, 0}), D(c + vec3{0, h / 2, 0}), r, r, 26); torus(D(c + vec3{0, h / 2, 0}), {0, 1, 0}, r, .004f, 26, 6); torus(D(c - vec3{0, h / 2, 0}), {0, 1, 0}, r, .004f, 26, 6); };
    for (int s = -1; s <= 1; s += 2) {
        const float S = (float)s; canvas(); sleeve({{S * .105f, 1.462f, 0}, {S * .170f, 1.440f, .002f}, {S * .222f, 1.375f, .006f}, {S * .243f, 1.270f, .010f}, {S * .252f, 1.170f, .018f}, {S * .256f, 1.060f, .030f}, {S * .254f, .955f, .040f}}, {.040f, .072f, .074f, .064f, .058f, .056f, .046f}, 1.3f * s, 1.00f, .06f);
        sleeve({{S * .070f, .950f, 0}, {S * .088f, .840f, .002f}, {S * .098f, .700f, .006f}, {S * .102f, .560f, .012f}, {S * .104f, .420f, .006f}, {S * .104f, .300f, 0}}, {.088f, .101f, .088f, .079f, .078f, .070f}, 2.1f * s, .345f, .06f);
        bellows({S * .2475f, 1.225f, .013f}, {S * .2535f, 1.135f, .021f}, .0585f, 6); bellows({S * .101f, .600f, .010f}, {S * .103f, .490f, .010f}, .0785f, 7);
        // Seams along the outside of the leg and of the arm, and a patch on the shoulder
        mat(DK, M_PAINT, .9f, 0, 0, .4f); { std::vector<vec3> l; for (int i = 0; i <= 9; i++) { const float y = mixf(.88f, .63f, i / 9.f); l.push_back(D({S * (.092f + .102f + (.88f - y) * -.02f), y, .004f})); } tube(l, .0032f, 5); }
        // Glove: brass cuff, palm and fingers hanging half closed
        ringAt({S * .254f, .945f, .041f}, .0505f, .026f); mat(RUB, M_PAINT, .5f, 0, 0, worn ? .45f : .15f); const vec3 h{S * .254f, .930f, .042f}; const auto L = [&](vec3 p) { return D(h + vec3{S * p.x, p.y, p.z}); };
        limb({L({0, .004f, 0}), L({0, -.030f, .002f}), L({-.002f, -.066f, .006f}), L({-.004f, -.092f, .010f})}, {.045f, .038f, .041f, .030f}, 14, 5); for (int f = 0; f < 4; f++) { const float z = -.026f + f * .0175f, k = f == 0 ? .80f : f == 3 ? .92f : 1.f; limb({L({.002f, -.078f, z + .008f}), L({.006f, -.078f - .034f * k, z + .012f}), L({-.004f, -.078f - .062f * k, z + .013f}), L({-.020f, -.078f - .080f * k, z + .012f})}, {.0135f, .0125f, .0115f, .0085f}, 9, 4); }
        limb({L({-.012f, -.034f, .030f}), L({-.020f, -.062f, .052f}), L({-.026f, -.088f, .058f})}, {.0150f, .0135f, .0095f}, 9, 4);
        // Boot: shaft with two straps, thick sole and a lead toe cap
        push(translate({S * .106f, 0, 0}) * rotY(S * .13f)); mat(RUB, M_PAINT, .45f, 0, 0, worn ? .45f : .2f); limb({{0, .345f, -.004f}, {0, .285f, -.004f}, {0, .200f, -.006f}, {0, .150f, .004f}}, {.081f, .078f, .066f, .058f}, 20, 5); torus({0, .345f, -.004f}, {0, 1, 0}, .079f, .007f, 24, 7); limb({{0, .176f, -.030f}, {0, .182f, .030f}, {0, .166f, .090f}, {0, .152f, .135f}}, {.052f, .057f, .054f, .040f}, 18, 5);
        mat(RUB * 1.7f, M_PAINT, .9f); rbox({0, .134f, .036f}, {.116f, .030f, .262f}, .012f, 3); rbox({0, .131f, -.062f}, {.118f, .036f, .072f}, .010f, 3); mat({.42f, .43f, .43f}, M_METAL, .5f, 1); sphere({0, .150f, .122f}, {.0555f, .040f, .052f}, 20); for (float y : {.225f, .290f}) { mat(HIDE, M_PAINT, .6f, 0, 0, .4f); const float r = y > .25f ? .0795f : .0715f; cyl({0, y - .009f, -.005f}, {0, y + .009f, -.005f}, r, r + .001f, 24); mat(brass, M_BRASS, .35f, 1); box({S * .030f, y, r - .010f}, {.024f, .024f, .008f}, .002f); } pop();
    }
    // Seam down the front with its hooks, and the lap that covers it
    mat(DK, M_PAINT, .9f, 0, 0, .4f); { std::vector<vec3> l; for (int i = 0; i <= 16; i++) l.push_back(body(PI / 2 - .10f, mixf(.90f, 1.49f, i / 16.f), .002f)); tube(l, .0034f, 5); } steel(); for (int i = 0; i < 7; i++) { const float y = .915f + i * .022f; if (y > 1.02f) break; const vec3 q = body(PI / 2 - .10f, y, .006f); box(q, {.020f, .005f, .004f}, .001f); }
    // Harness: two straps over the shoulders, belt with buckle, pouches and lead weights
    mat(HIDE, M_PAINT, .65f, 0, 0, .45f); for (int s = -1; s <= 1; s += 2) for (int b = 0; b < 2; b++) { const float a0 = b ? -PI / 2 - s * .52f : PI / 2 + s * .52f, a1 = b ? -PI / 2 - s * .62f : PI / 2 + s * .62f; skin(3, 26, [&](float u, float w) { return body(mixf(a0, a1, w) + (u - .5f) * .20f, mixf(1.04f, 1.478f, w), .0065f); }, true); }
    skin(48, 3, [&](float u, float w) { return body(u * 2 * PI, mixf(1.028f, 1.072f, w), .0095f); }, true); mat(brass, M_BRASS, .3f, 1); { const vec3 q = body(PI / 2, 1.05f, .012f); box(q + vec3{0, .021f, .002f}, {.060f, .007f, .006f}, .002f); box(q - vec3{0, .021f, -.002f}, {.060f, .007f, .006f}, .002f); for (int k = -1; k <= 1; k++) box(q + vec3{k * .027f, 0, .002f}, {.006f, .042f, .006f}, .002f); }
    for (int s = -1; s <= 1; s += 2) { const vec3 q = body(PI / 2 + s * .80f, 1.045f, .016f); push(translate(q) * rotY(s * -.72f)); mat(HIDE * 1.15f, M_PAINT, .7f, 0, 0, .5f); rbox({0, -.012f, .010f}, {.066f, .076f, .036f}, .008f, 3); rbox({0, .014f, .013f}, {.070f, .030f, .038f}, .007f, 3); mat(brass, M_BRASS, .35f, 1); cyl({0, -.004f, .030f}, {0, -.004f, .035f}, .0052f, .0052f, 10); pop(); const vec3 e = body(PI / 2 + s * 1.45f, 1.045f, .016f); push(translate(e) * rotY(s * -1.40f)); mat({.33f, .34f, .35f}, M_METAL, .6f, 1); rbox({0, -.006f, .008f}, {.058f, .070f, .028f}, .007f, 3); pop(); }
    // Chest panel: gauge, two valves and a lamp; from it, two ribbed hoses to the helmet
    const vec3 cp = body(PI / 2, 1.265f, .018f); push(translate(cp) * rotX(worn ? .16f : -.03f)); mat(HAMMER, M_PAINTMETAL, .42f); rbox({0, 0, .012f}, {.190f, .150f, .046f}, .010f, 3); chrome(); for (int i = 0; i < 4; i++) cyl({(i % 2 ? 1 : -1) * .083f, (i / 2 ? 1 : -1) * .063f, .034f}, {(i % 2 ? 1 : -1) * .083f, (i / 2 ? 1 : -1) * .063f, .038f}, .0045f, .0045f, 8); gauge({-.034f, .014f, .036f}, .040f, worn ? 0.f : .5f, em * .3f);
    for (int k = 0; k < 2; k++) { mat(k ? red : cream, M_PAINT, .35f); cyl({.044f, .034f - k * .042f, .034f}, {.044f, .034f - k * .042f, .050f}, .0125f, .0110f, 12); } mat({.95f, .30f, .12f}, M_PAINT, .25f, 0, worn ? 0.f : em * 2.0f, 0); sphere({.076f, .034f, .036f}, {.0075f, .0075f, .006f}, 10); mat(cream, M_PAINT, .7f, 0, 0, .5f); box({-.034f, -.050f, .0355f}, {.070f, .015f, .002f}, 0); pop();
    const float hy = worn ? .30f + (1.505f - .30f) * SQ : 1.505f; const vec3 hp = D({0, 1.505f, 0}); (void)hy; const mat4 HT = translate(hp) * rotZ(worn ? (which ? -.30f : .22f) : 0) * rotX(worn ? .24f : 0);
    for (int s = -1; s <= 1; s += 2) { const vec3 a = cp + vec3{s * .070f, .066f, .020f}, z = xpoint(HT, {s * .108f, .066f, .106f}); const std::vector<vec3> P{a, a + vec3{s * .012f, .040f, .034f}, (a + z) * .5f + vec3{s * .034f, .006f, .046f}, z + vec3{s * .010f, -.030f, .034f}, z}; mat(RUB, M_PAINT, .5f, 0, 0, worn ? .4f : .1f); limb(P, {.0125f, .0125f, .0125f, .0125f, .0125f}, 10, 6);
        const int n = 20; const auto cr = [&](float w) { const float q = w * 4; const int i = std::min((int)q, 3); const float t = q - i; const vec3 A = P[std::max(0, i - 1)], B = P[i], C2 = P[i + 1], E = P[std::min(4, i + 2)]; return (B * 2.f + (C2 - A) * t + (A * 2.f - B * 5.f + C2 * 4.f - E) * (t * t) + (B * 3.f - A - C2 * 3.f + E) * (t * t * t)) * .5f; }; for (int i = 1; i < n; i++) { const vec3 c = cr((float)i / n), d = normalize(cr((i + .2f) / n) - cr((i - .2f) / n)); torus(c, d, .0125f, .0026f, 12, 5); } steel(); cyl(a - vec3{0, .010f, .004f}, a + vec3{0, .008f, .004f}, .0165f, .0165f, 12); }
    // Brass collar with its wing nuts, and the helmet on top
    push(HT); mat(brass, M_BRASS, .32f, 1); lathe({0, -.018f, 0}, {{.108f, -.004f}, {.166f, -.010f}, {.172f, .002f}, {.166f, .012f}, {.136f, .018f}, {.132f, .032f}}, 34); for (int k = 0; k < 8; k++) { const float a = (k + .5f) * PI / 4; push(translate({std::cos(a) * .154f, -.004f, std::sin(a) * .154f}) * rotY(-a + .5f * k)); cyl({0, 0, 0}, {0, .015f, 0}, .0055f, .0050f, 8); box({0, .017f, 0}, {.024f, .010f, .0042f}, .0016f); pop(); } push(translate({0, .012f, 0})); diverHelmet(); pop(); pop();
}

void Props::suitLocker(vec3 p, float yaw, bool suit, bool broken, float em) {
    push(translate(p) * rotY(yaw)); mat(HAMMER, M_PAINTMETAL, .42f); box({0, 1.08f, -.27f}, {.80f, 2.16f, .04f}, 0); for (int k = -1; k <= 1; k += 2) box({k * .39f, 1.08f, 0}, {.04f, 2.16f, .58f}, .006f); box({0, 2.14f, 0}, {.82f, .06f, .60f}, .01f); box({0, .06f, 0}, {.82f, .12f, .60f}, .01f); mat({.95f, .97f, 1}, M_PAINT, .3f, 0, em * 2.4f, 0); box({0, 2.10f, .12f}, {.50f, .02f, .05f}, 0); mat({.74f, .90f, .86f}, M_GLASS, .12f); if (!broken) quad({-.37f, .14f, .27f}, {.37f, .14f, .27f}, {.37f, 2.10f, .27f}, {-.37f, 2.10f, .27f}); mat({1, 1, 1}, M_DECAL, .5f, 0, 0, .5f); decal({0, 2.14f, .302f}, {0, 0, 1}, {0, 1, 0}, .60f, .045f, T_STRIPES, {0, .4f}, {1, .5f});
    chrome(); cyl({-.37f, 1.985f, -.03f}, {.37f, 1.985f, -.03f}, .011f, .011f, 10); const int which = hash21((int)std::lround(p.z * 100), 3) > .5f;
    if (suit) {
        push(translate({0, 0, -.03f})); jumpSuit(broken, which, em); steel(); if (!broken) tube({{0, 1.832f, 0}, {.010f, 1.842f, 0}, {.012f, 1.865f, 0}, {0, 1.890f, 0}, {0, 1.960f, 0}, {.004f, 1.990f, .012f}, {0, 2.000f, 0}, {-.002f, 1.985f, -.013f}}, .0042f, 7); else tube({{0, 1.905f, .002f}, {0, 1.960f, 0}, {.004f, 1.990f, .012f}, {0, 2.000f, 0}, {-.002f, 1.985f, -.013f}}, .0042f, 7); pop();
    } else { mat(wood, M_WOOD, .5f); tube({{-.18f, 1.84f, -.03f}, {0, 1.90f, -.03f}, {.18f, 1.84f, -.03f}}, .010f, 6); chrome(); tube({{0, 1.90f, -.03f}, {0, 1.96f, -.03f}, {.012f, 1.995f, -.03f}, {-.004f, 2.000f, -.03f}}, .004f, 5); } pop();
}
