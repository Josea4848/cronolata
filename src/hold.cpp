// The item chosen on the item bar, held in the right hand. The fusion cell has a pose of its own (Game::cellPose) and the flashlight too
// (Game::torchPose); the three never share the hand: whichever is up goes down before the next one comes up.
#include "game.hpp"
#include "hands.hpp"

namespace {
// Where the hand stops, in camera space, and how it is turned. The item is modelled around the point where the fingers close.
struct HoldAt { HandPose hand; Part glove; vec3 p; float yaw, pitch, roll; };
const HoldAt PINCH{HAND_PINCH, P_HANDR, {.245f, -.170f, -.450f}, -.12f, -.10f, -.62f}, SHEET{HAND_CARD, P_GLOVE_CARD, {.250f, -.185f, -.450f}, -.12f, -.14f, -.62f}, ROUND{HAND_ROUND, P_GLOVE_ROUND, {.235f, -.165f, -.430f}, -.12f, 0, -.62f};
const HoldAt POT{HAND_POT, P_GLOVE_POT, {.255f, -.225f, -.500f}, 0, .06f, .04f}, FIST{HAND_FIST, P_GLOVE_FIST, {.245f, -.190f, -.470f}, 0, -.08f, .16f}, COIL{HAND_COIL, P_GLOVE_COIL, {.245f, -.095f, -.540f}, .30f, .05f, .03f};
const HoldAt& holdAt(int item) { switch (item) { case IT_MUDA: return POT; case IT_CRYSTAL: return FIST; case IT_WIRE: return COIL; case IT_FUSE: case IT_SEED: return ROUND; case IT_VISTO: case IT_CARD: return SHEET; default: return PINCH; } }
}

int Game::holdPose() const { return holdAt(holdK).hand; }
Part Game::holdGlove() const { return holdAt(holdK).glove; }
mat4 Game::holdPlace(const Camera& c) const {
    const HoldAt& h = holdAt(holdK); const float low = 1 - smooth(0, 1, holdA), b = bobA;
    return viewBasis(c) * translate(h.p + vec3{.05f, -.42f, .06f} * low + vec3{std::sin(stepPh * PI) * b * .009f, -std::fabs(std::cos(stepPh * PI)) * b * .009f + std::sin(time * 1.25f + .5f) * .0016f, 0}) * rotY(h.yaw) * rotX(h.pitch - .5f * low) * rotZ(h.roll + .012f * std::sin(stepPh * PI) * b);
}
// The parts of the item, in the space of the hand (see holdAt); nothing once it has been used, dropped or handed over.
void Game::holdItem(const mat4& M, const std::function<void(Part, const mat4&, float, float)>& put) const {
    const auto I = pockets(); if (std::none_of(I.begin(), I.end(), [&](const Pocket& p) { return p.kind == holdK; })) return; const float up = -holdAt(holdK).roll; const auto S = [](float k) { return scale({k, k, k}); };
    switch (holdK) {
    case IT_MUDA: { const mat4 P = M * translate({0, -.049f, 0}) * S(.46f); put(P_POT, P, 0, 1); put(Part(P_MUDA1 + s.muda - 1), P * translate({0, .185f, 0}), 0, 1); break; }
    case IT_SEED: put(P_SEED, M * translate({.012f, 0, 0}) * rotZ(PI / 2) * S(.90f), 0, .42f); break;
    case IT_CRYSTAL: put(P_CRYSTAL_L, M * translate({0, -.050f, 0}) * S(.20f), 0, .42f); break;
    case IT_WIRE: put(P_WIRE, M * translate({0, -.072f, 0}) * rotX(PI / 2) * S(.70f) * translate({0, -.036f, 0}), .1f, 1); break;
    case IT_FUSE: put(P_FUSE, M * translate({-.036f, 0, 0}) * S(.62f) * translate({0, -.021f, 0}), 0, 1); break;
    case IT_VISTO: put(P_FORMS, M * rotZ(up - .10f) * translate({-.046f, .070f, -.006f}) * rotZ(PI) * rotX(PI / 2) * S(.62f), 0, 1); break;
    case IT_JUNTA: { const float k = (.76f + .08f * s.junta) * .62f; put(P_GASKET, M * translate({-.010f - .094f * k, 0, -.009f}) * rotX(PI / 2) * scale({k, 1, k}), 0, 1); break; }
    case IT_CARD: { const mat4 C = M * rotZ(up - .06f) * translate({-.078f, .012f, 0}) * S(.56f); put(P_CARD, C, 0, 1); for (int i = 0; i < 8; i++) if ((s.card - 1) >> (7 - i) & 1) put(P_HOLE, C * translate({(266 + i % 4 * 100 - 416) * .48f / 832, (407 - (376 + i / 4 * 72)) * .48f / 832, 0}), 0, 1); break; }
    case IT_BRUSH: put(P_BRUSH, M * translate({-.075f, 0, 0}) * S(.80f) * translate({0, -.010f, 0}) * rotY(-.6f) * translate({-.02f, -.218f, -.01f}), 0, 1); break;
    default: break; }
}
// Changing items lowers the one that was up before raising the next. With the Tin raised, at a panel or with a cartridge in the fingers, the hand is out of sight.
void Game::stepHold(float d) {
    const int item = s.hand - 1; const bool want = item >= 0 && item != IT_CELL && holding(Item(item)) && cellA <= 0 && torchA <= 0 && cartT < 0 && !raised && station < 0;
    if (holdA > 0 && (!want || item != holdK)) { holdA = std::max(0.f, holdA - d / .20f); return; } if (want) { holdK = item; holdA = std::min(1.f, holdA + d / .28f); }
}
