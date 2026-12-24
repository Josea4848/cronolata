// Ring brake, shutdown circuit board, button conduit and brake cable, paint: models.
#include "build.hpp"
#include "textures.hpp"
using namespace pal;

void Props::brakeShoe() {  // yellow shoe with the rubber facing the ring, a white stripe and a lamp so it can be seen from afar
    mat({.95f, .70f, .10f}, M_PAINTMETAL, .40f, 0, .10f); rbox({0, 0, .022f}, {.19f, .13f, .105f}, .016f, 2); mat({.06f, .06f, .06f}, M_FABRIC, .85f); box({0, 0, -.045f}, {.16f, .115f, .035f}, .006f); mat({.92f, .92f, .86f}, M_PAINT, .5f, 0, .15f); for (int a = -1; a <= 1; a += 2) box({a * .066f, 0, .0755f}, {.026f, .118f, .003f}, 0);
    chrome(); cyl({0, 0, .070f}, {0, 0, .084f}, .036f, .036f, 18); mat({1, .42f, .08f}, M_PAINT, .3f, 0, 6, 0); sphere({0, 0, .084f}, {.028f, .028f, .018f}, 12);
}
void Props::brakeRod() { mat({.86f, .87f, .84f}, M_PAINTMETAL, .30f, .2f, .10f); cyl({0, 0, 0}, {1, 0, 0}, .030f, .030f, 14, false); }  // one meter of rod: the game stretches it to the pillar
void Props::brakePorts(float sd) {  // on the pillar head, where the three arms come out; origin at the center of the rings
    mat({.20f, .21f, .21f}, M_PAINTMETAL, .4f, .4f); rbox({sd * 2.655f, .08f, ARM_Z}, {.05f, .62f, .20f}, .012f, 2); chrome(); for (int k = 0; k < 3; k++) cyl({sd * 2.70f, ARM_Y[k], ARM_Z}, {sd * 2.615f, ARM_Y[k], ARM_Z}, .062f, .056f, 20);
}
// A stroke of paint with the uneven edge of a brush. The y axis is the direction of the stroke.
void Props::paintStroke(float w, float h) { mat({.96f, .95f, .74f}, M_PAINT, .7f, 0, 1.5f, .2f); box({0, 0, .0010f}, {w, h, .003f}, 0); for (int i = 0; i < 5; i++) { const float x = -w / 2 + (i + .5f) * w / 5, e = .010f + .022f * hash21(i, 7), f = .010f + .022f * hash21(i, 9); box({x, h / 2 + e / 2, .0008f}, {w / 5 * .9f, e, .0026f}, 0); box({x, -h / 2 - f / 2, .0008f}, {w / 5 * .9f, f, .0026f}, 0); } }
// The piece of the stripe on the base: it follows the profile of Build::core, at the front, below the rings.
void Props::paintBase() {
    mat({.96f, .95f, .74f}, M_PAINT, .7f, 0, 1.5f, .2f); const vec2 q[] = {{.31f, .856f}, {.70f, .856f}, {1.203f, .756f}, {1.408f, .424f}, {2.10f, .392f}}; const float w = .055f;  // z from the center, height
    for (int i = 0; i + 1 < 5; i++) quad({-w, q[i + 1].y, q[i + 1].x}, {w, q[i + 1].y, q[i + 1].x}, {w, q[i].y, q[i].x}, {-w, q[i].y, q[i].x});
}

// ---- Circuit board ----
constexpr float BW = 2.76f, BH = 1.30f, LY = .37f;  // LY: height of the fault lamps
mat4 boardAt(bool ruin) { const mat4 M = translate({4.36f, 3.34f, -10.80f}) * rotY(-.54f) * rotX(.11f); return ruin ? M * translate({BW / 2, .3f, 0}) * rotZ(.34f) * translate({-BW / 2, -.3f, 0}) : M; }  // in the ruin, only the wall side holds
static const float NX[6] = {-1.16f, -.78f, -.40f, .16f, .76f, 1.16f}; constexpr float NY = 0;  // where each part sits in the drawing
// One part of the circuit, off or lit. The lit one is the same, a hair larger, to cover the other.
void Props::boardPiece(int i, bool lit) {
    const float g = lit ? .0035f : 0, em = lit ? 6.5f : 0; const auto tint = [&](vec3 c, float k = 1) { if (lit) mat(c, M_PAINT, .3f, 0, em * k, 0); else mat(c * .07f + vec3{.012f, .015f, .016f}, M_PAINT, .14f); };
    const vec3 AMB{1, .62f, .20f}, AQ{.35f, 1, .85f}, W{1, .86f, .56f}; const float Z = .075f; const auto line = [&](float a, float b) { tint(W, .8f); cyl({a, NY, Z}, {b, NY, Z}, .020f + g, .020f + g, 12); };
    switch (i) {
    case BP_CEL: tint(AMB); cyl({NX[0], NY - .095f, Z}, {NX[0], NY + .095f, Z}, .055f + g, .055f + g, 18); break;
    case BP_CRI: tint(AQ); cyl({NX[1], NY, Z}, {NX[1], NY + .15f + g, Z}, .062f + g, 0, 6); cyl({NX[1], NY, Z}, {NX[1], NY - .15f - g, Z}, .062f + g, 0, 6); break;
    case BP_VAC: tint({.92f, 1, .86f}, .5f); cyl({NX[2], NY, .055f}, {NX[2], NY, .080f + g}, .092f, .092f, 28); if (lit) { mat({.05f, .05f, .05f}, M_PAINT, .5f, 0, 0, 0); push(translate({NX[2], NY - .03f, .0855f}) * rotZ(-.45f)); box({0, .05f, 0}, {.012f, .11f, .003f}, 0); pop(); } break;
    case BP_ALFA: case BP_BETA: case BP_GAMA: { const int k = i - BP_ALFA; const vec3 c[3] = {{1, .70f, .25f}, {.35f, 1, .85f}, {1, .40f, .55f}}; tint(c[k]); torus({NX[3], NY, Z}, {0, 0, 1}, .115f + k * .085f, .017f + g, 44, 8); break; }
    case BP_FREIO: tint({.25f, 1, .40f}, .7f); for (int sd = -1; sd <= 1; sd += 2) { rbox({NX[4], NY + sd * .075f, Z}, {.150f + g, .070f + g, .05f + g}, .012f, 2); box({NX[4], NY + sd * .125f, Z}, {.040f + g, .05f, .04f + g}, 0); } break;
    case BP_BOTAO: tint({1, .16f, .08f}, .9f); cyl({NX[5], NY, .055f}, {NX[5], NY, .105f + g}, .078f + g, .066f + g, 24); break;
    case BP_L1: line(NX[0] + .085f, NX[1] - .085f); break; case BP_L2: line(NX[1] + .085f, NX[2] - .125f); break; case BP_L3: line(NX[2] + .125f, NX[3] - .325f); break; case BP_L4: line(NX[3] + .325f, NX[4] - .105f); break; case BP_L5: line(NX[4] + .105f, NX[5] - .110f); break;
    default: { const float x[5] = {NX[0], NX[1], NX[2], NX[3], (NX[4] + NX[5]) / 2}; if (lit) mat({1, .07f, .03f}, M_PAINT, .25f, 0, 13, 0); else mat({.16f, .03f, .025f}, M_PAINT, .2f); sphere({x[i - BP_BAD], LY, .062f}, vec3{.036f, .036f, .030f} * (lit ? 1.06f : 1), 16); break; }
    }
}
void Props::stopBoard(bool ruin, bool wreck) {
    push(boardAt(ruin)); const vec3 iron = ruin ? vec3{.36f, .26f, .19f} : vec3{.30f, .33f, .32f}; mat(ruin ? vec3{.24f, .26f, .22f} : vec3{.34f, .46f, .42f}, M_PAINTMETAL, ruin ? .7f : .42f, 0, ruin ? 0 : .05f); rbox({0, 0, 0}, {BW, BH, .10f}, .02f, 2); mat(iron, M_PAINTMETAL, .45f); for (int k = -1; k <= 1; k += 2) { box({0, k * (BH / 2 - .02f), .03f}, {BW + .05f, .055f, .13f}, .008f); box({k * (BW / 2 - .01f), 0, .03f}, {.055f, BH, .13f}, .008f); }
    chrome(); for (int a = -1; a <= 1; a += 2) for (int b = -1; b <= 1; b += 2) sphere({a * (BW / 2 - .02f), b * (BH / 2 - .02f), .096f}, {.016f, .016f, .008f}, 10);
    signs.push_back({xpoint(T, {0, 0, .08f}), normalize(xdir(T, {0, 0, 1})), xdir(T, {BW / 2, 0, 0}), xdir(T, {0, BH / 2, 0}), T_ANNUN, {0, 0}, {1, 1}});  // Read covers the whole board, not one plate at a time
    // Enamel plates: title and names
    const auto plate = [&](float x, float y, float w, float h, vec4 q) { mat({1, 1, 1}, M_DECAL, .5f, 0, ruin ? 0 : .30f, ruin ? 1.f : .3f); decal({x, y, .0515f}, {0, 0, 1}, {0, 1, 0}, w, h, T_ANNUN, {q.x / 512, q.y / 512}, {q.z / 512, q.w / 512}); };
    plate(0, .53f, 1.30f, .203f, {0, 0, 512, 80}); plate(NX[3], -.45f, .74f, .139f, {0, 84, 512, 180}); static const int PL[5] = {0, 1, 2, 4, 5}; for (int i = 0; i < 5; i++) { const float u = i % 2 * 256.f, v = 184 + i / 2 * 100.f; plate(NX[PL[i]], -.27f, .37f, .139f, {u, v, u + 256, v + 96}); }
    // Rail behind the circuit, rings and unlit parts
    mat({.10f, .13f, .13f}, M_PAINTMETAL, .5f); box({0, NY, .053f}, {2.46f, .080f, .010f}, .002f); chrome(); torus({NX[2], NY, .078f}, {0, 0, 1}, .096f, .010f, 32, 8); torus({NX[5], NY, .056f}, {0, 0, 1}, .092f, .010f, 28, 8); for (int k = -1; k <= 1; k += 2) cyl({NX[0], NY + k * .095f, .075f}, {NX[0], NY + k * .125f, .075f}, .062f, .062f, 18); for (float x : {NX[0], NX[1], NX[2], NX[3], (NX[4] + NX[5]) / 2}) torus({x, LY, .053f}, {0, 0, 1}, .040f, .008f, 20, 6);
    for (int i = 0; i < BP_N; i++) if (!(wreck && hash21(i, 31) < .38f)) boardPiece(i, false); pop();
    // Support: two arms on the wall and, while there is a ceiling, two tie rods
    steel(); const auto P = [&](float x, float y) { return xpoint(boardAt(ruin), {x, y, -.05f}); }; for (int b = -1; b <= 1; b += 2) { const vec3 q = P(BW / 2 - .10f, b * .45f); cyl(q, {5.86f, q.y, q.z}, .028f, .028f, 12); cyl({5.85f, q.y, q.z}, {5.82f, q.y, q.z}, .075f, .075f, 16); } if (!ruin) for (float x : {-1.22f, -.30f}) { const vec3 q = P(x, BH / 2 + .02f); cyl(q, {q.x, 8, q.z}, .014f, .014f, 8, false); cyl(q, q - vec3{0, .07f, 0}, .03f, .03f, 10); }
}

// ---- Red button conduit and green brake cable: both end at Rack 2 ----
void Props::stopWiring(bool desks, bool ruin) {
    const float y = .040f, r = .030f, xm = 4.93f, zm = -8.55f, zr = -11.70f; const vec3 rd = ruin ? vec3{.34f, .13f, .08f} : vec3{.62f, .11f, .06f};
    const auto pipe = [&](const std::vector<vec3>& q) { mat(rd, M_PAINTMETAL, .42f); for (size_t i = 0; i + 1 < q.size(); i++) cyl(q[i], q[i + 1], r, r, 14); for (size_t i = 0; i < q.size(); i++) sphere(q[i], {r * 1.25f, r * 1.25f, r * 1.25f}, 12); chrome(); for (size_t i = 0; i + 1 < q.size(); i++) { const vec3 d = q[i + 1] - q[i]; const float L = length(d); if (std::fabs(d.y) > L * .5f) continue; for (float t = .5f; t < L; t += 1.1f) { const vec3 c = q[i] + d * (t / L); torus(c, d / L, r + .003f, .007f, 14, 6); } } };
    // In 1957 the desks have not arrived yet: both ends wait capped on the floor
    const auto rise = [&](vec3 desk, float yaw) { const mat4 T = translate(desk) * rotY(yaw); const vec3 a = xpoint(T, {.68f, 0, -.37f}); const float h = desks ? .80f : .34f; if (!desks) { chrome(); cyl({a.x, h, a.z}, {a.x, h + .05f, a.z}, r * 1.5f, r * 1.5f, 16); } return vec3{a.x, h, a.z}; };
    const vec3 L = rise({-4.25f, 0, -6.95f}, .30f), Q = rise({4.2f, 0, -7.0f}, -.30f); pipe({L, {L.x, y, L.z}, {L.x, y, zm}, {xm, y, zm}, {xm, y, zr}, {xm, 1.36f, zr}, {xm, 1.36f, -11.84f}}); pipe({Q, {Q.x, y, Q.z}, {Q.x, y, zm}});
    // Green armored cable: leaves the pillar head, where the brake arms live, goes down, runs along the floor and climbs to the same place
    const vec3 gr = ruin ? vec3{.10f, .20f, .11f} : vec3{.06f, .50f, .18f}; mat(gr, M_PAINT, .34f); const float gx = 3.23f, gz = -11.755f; std::vector<vec3> c{{gx, 3.02f, gz}, {gx, 2.2f, gz}, {gx, 1.2f, gz}, {gx, .20f, gz}, {gx + .05f, .07f, gz + .04f}}; for (int i = 1; i <= 8; i++) { const float u = i / 8.f; c.push_back({mixf(gx + .05f, 5.20f, u), .055f, gz + .06f + .07f * std::sin(u * 7)}); } c.push_back({5.24f, .16f, -11.70f}); c.push_back({5.24f, .8f, -11.70f}); c.push_back({5.24f, 1.44f, -11.70f}); c.push_back({5.22f, 1.55f, -11.76f}); c.push_back({5.20f, 1.56f, -11.86f}); tube(c, .043f, 12);
    chrome(); for (float h : {.45f, 1.25f, 2.05f, 2.85f}) box({gx, h, gz}, {.13f, .035f, .096f}, .006f); for (float h : {.5f, 1.1f}) box({5.24f, h, -11.745f}, {.13f, .035f, .10f}, .006f); torus({gx, 3.02f, gz}, {0, 1, 0}, .048f, .014f, 18, 6);
}
void Props::glowPaint(vec3 p) {  // open can of luminous paint
    steel(); lathe(p, {{0, 0}, {.105f, 0}, {.105f, .20f}, {.111f, .204f}, {.097f, .204f}, {.095f, .175f}, {0, .175f}}, 28, false); mat({.86f, .80f, .62f}, M_PAINT, .5f); cyl(p + vec3{0, .035f, 0}, p + vec3{0, .165f, 0}, .1064f, .1064f, 28, false); mat({.96f, .95f, .74f}, M_PAINT, .12f, 0, 1.3f, 0); disc(p + vec3{0, .178f, 0}, {0, 1, 0}, .094f, 28); box(p + vec3{.04f, .12f, .1065f}, {.022f, .13f, .004f}, 0); sphere(p + vec3{.19f, .003f, .10f}, {.035f, .003f, .028f}, 12);
}
void Props::paintBrush() {  // lying across the mouth of the can, which is at the origin
    push(translate({.02f, .218f, .01f}) * rotY(.6f)); mat(wood, M_WOOD, .45f); cyl({-.02f, .006f, 0}, {.21f, .012f, 0}, .010f, .013f, 10); chrome(); box({-.045f, .004f, 0}, {.055f, .020f, .058f}, .004f); mat({.90f, .88f, .66f}, M_FABRIC, .8f, 0, .9f, 0); box({-.105f, .001f, 0}, {.070f, .016f, .055f}, .004f); pop();
}
