// How a new game begins: the scrap car comes along the road, stops at the gate, and a pair of boots gets out of it. Only the boots are ever in the picture.
// The car stays parked outside for the whole game, in 2089.
#include "game.hpp"

static const float V = 11, BRAKE = 5.5f, STOP = 5.4f, ENGINE_OFF = 6.25f;  // speed, deceleration, when it stops and when the engine dies
static const float CUT_B = 3.72f, CUT_C = 6.95f, CUT_D = 11.05f;           // passing by, stopping, getting out, walking to the gate
static const float CUT_BOOTS = CUT_C + .80f;                                // the door is heard opening from afar; the picture only cuts to it for the boots
static const float WALK = 1.10f;                                               // the boots stop short of the gate, which is shut: ARRIVE_DARK says when the picture goes
static const vec3 PARK{1.2f, 0, 0};
// The car draws in to the kerb far down the road, and the last 13 meters are straight: a car that still turns as it stops looks as if something pushed it
static float kz(float x) { const float k = sat((x + 46) / 34); return roadZ(x) - 1.45f - .77f * k * k * k * (k * (k * 6 - 15) + 10); }

struct Drive { mat4 M; vec3 p; float yaw, roll, tilt; };  // roll: how far it has run, for the wheels; tilt: the road falls away to the kerb, and the car leans with it
static Drive driveAt(float t) {
    const float tb = STOP - V / BRAKE, left = t >= STOP ? 0 : t > tb ? .5f * BRAKE * (STOP - t) * (STOP - t) : .5f * V * V / BRAKE + V * (tb - t), x = PARK.x - left, z = kz(x), q = (z - roadZ(x)) / 3.3f; Drive d; d.roll = -left; d.p = {x, roadY(x) + .05f * (1 - q * q), z}; d.yaw = std::atan2(.1f, kz(x + .05f) - kz(x - .05f)); d.tilt = std::atan(.1f * q / 3.3f);
    // The nose dips on the brakes and comes back up in two swings; the rest is the road and the engine shaking what is loose
    const float dip = t < tb ? 0 : t < STOP ? .030f * smooth(0, .35f, t - tb) : .030f * std::exp(-(t - STOP) * 3.2f) * std::cos((t - STOP) * 8.5f), sp = t < tb ? 1.f : std::max(0.f, (STOP - t) * BRAKE / V), on = t < ENGINE_OFF ? 1.f : std::max(0.f, 1 - (t - ENGINE_OFF) * 2) * 2.2f, h = sp * (.012f * std::sin(t * 19) + .009f * std::sin(t * 31 + 1)) + on * .0014f * std::sin(t * 77);
    d.M = translate(d.p + vec3{0, h, 0}) * rotY(d.yaw) * rotX(dip + sp * .006f * std::sin(t * 13)) * rotZ(d.tilt + sp * .010f * std::sin(t * 11 + 2) + on * .0022f * std::sin(t * 58)); return d;
}
static float doorAt(float t) { const float u = t - CUT_C; return t >= CUT_D ? 0 : 1.12f * smooth(.25f, 1.05f, u) + .05f * std::sin(std::max(0.f, u - 1.0f) * 7) * std::exp(-std::max(0.f, u - 1.0f) * 3); }

Camera Game::arriveCam(float t) {
    Camera c; vec3 look; if (t < CUT_B) { const vec3 q = driveAt(t).p; c.pos = {-8.1f, .50f, 34.35f}; look = q + vec3{-.3f, .62f, 0}; c.fov = .84f; if (length(q - c.pos) < 6) c.pos.y += .006f * std::sin(t * 61); }
    else if (t < CUT_BOOTS) { const float k = smooth(CUT_B, CUT_BOOTS, t); c.pos = mix(vec3{6.6f, .52f, 40.4f}, vec3{5.9f, .60f, 40.0f}, k); look = mix(vec3{1.0f, .95f, 35.9f}, vec3{1.4f, .92f, 35.9f}, k); c.fov = .82f; }
    // From here on only the boots are in the picture, never what is above them
    else if (t < CUT_D) { const mat4 M = driveAt(99).M; const float k = smooth(CUT_BOOTS, CUT_D, t); c.pos = xpoint(M, mix(vec3{3.35f, .17f, -1.20f}, vec3{3.20f, .16f, -1.00f}, k)); look = xpoint(M, mix(vec3{1.20f, .165f, .16f}, vec3{1.24f, .155f, .05f}, k)); c.fov = .165f; }
    else { const float u = t - CUT_D, z = 33.62f - WALK * std::max(0.f, u); const vec3 at{.95f, 0, z}; c.pos = at + vec3{-.46f, .16f, 1.22f}; look = at + vec3{.02f, .20f, 0}; c.fov = .42f; }
    c.dir = normalize(look - c.pos); return c;
}
bool Game::bootsOut() const { return arriving() && shotT >= CUT_BOOTS; }  // before that the body waits at the spot where the car will stop, and must not be drawn: it would sit there on its own
static vec4 carAt(float t) { const vec3 p = driveAt(t).p; return {p.x, .8f, p.z, 3.2f}; }
void Game::arriveStart() { er[E89].g.moved.push_back(carAt(99));  /* until now it was parked there */ bodyOk = false; vel = {}; gait = spd = 0; actP = driveAt(99).p; actYaw = 0; arrivePose(CUT_C); A.play(S_MOTOR); }
void Game::arriveEnd() { film = -1; er[E89].g.moved.push_back(carAt(99)); R.resetTAA = true; bodyOk = false; vel = {}; gait = spd = 0; stepPh = 0; hipYaw = s.yaw; A.hush({S_MOTOR, S_DOOR, S_SCREECH, S_HEAVY}); setMode(G_PLAY); welcome(); }

// Getting out, in the space of the car: the left boot, on the side of the door, finds the ground, the hips slide over the sill and rise, and the right one follows.
// Turned to the door (+x), the left of the body is -z: the left boot must land behind the right one, or the legs cross and it reads as the wrong leg.
void Game::arrivePose(float t) {
    const float u = t - CUT_C; const mat4 M = driveAt(99).M; const auto key = [](std::initializer_list<std::pair<float, vec3>> k, float x) { auto a = k.begin(); if (x <= a->first) return a->second; for (auto b = a + 1; b != k.end(); a = b++) if (x < b->first) { const float q = (x - a->first) / (b->first - a->first); return mix(a->second, b->second, q * q * (3 - 2 * q)); } return a->second; };
    const vec3 hip = key({{.95f, {.42f, .60f, -.06f}}, {1.75f, {.72f, .60f, .02f}}, {2.05f, {.80f, .63f, .04f}}, {2.85f, {1.20f, .925f, .04f}}, {3.05f, {1.24f, .918f, .03f}}, {3.35f, {1.25f, .925f, .03f}}}, u);
    const vec3 l = key({{.95f, {.52f, .335f, .43f}}, {1.30f, {.86f, .56f, .27f}}, {1.62f, {1.24f, .07f, -.02f}}, {1.74f, {1.26f, 0, -.05f}}}, u), r = key({{2.55f, {.36f, .335f, .40f}}, {2.85f, {.76f, .47f, .34f}}, {3.12f, {1.14f, .17f, .22f}}, {3.32f, {1.25f, 0, .17f}}}, u);
    const float turn = smooth(.95f, 1.95f, u) * 1.45f, tl = smooth(.95f, 1.6f, u) * 1.35f, tr2 = smooth(2.5f, 3.2f, u) * 1.55f; const auto yawOf = [&](float a) { const vec3 d = xdir(M, {std::sin(a), 0, std::cos(a)}); return std::atan2(d.x, -d.z); };
    pel = xpoint(M, hip); actP = {pel.x, xpoint(M, {0, 0, 0}).y, pel.z}; actYaw = hipA = hipYaw = yawOf(turn); gait = 0; airK = 0; bodyOk = true; const vec3 f[2] = {l, r}; const float a[2] = {tl, tr2}, pt[2] = {-.30f * smooth(1.30f, 1.5f, u) * (1 - smooth(1.62f, 1.78f, u)), .55f * smooth(2.5f, 2.75f, u) * (1 - smooth(2.9f, 3.3f, u))};
    for (int k = 0; k < 2; k++) { foot[k] = Foot(); foot[k].p = xpoint(M, f[k]); if (f[k].y < .01f) foot[k].p.y = .017f;  /* on the lowered kerb */ foot[k].yaw = yawOf(a[k]); foot[k].pitch = pt[k]; foot[k].ank = ankleOf(foot[k]); }
}
void Game::arriveStep(float was, float d) {
    const float t = shotT; if (was < CUT_D + .1f) er[E89].g.moved.push_back(carAt(t));  /* its shadow comes along */ const auto at = [&](float x) { return was < x && t >= x; }; if ((was < CUT_B) != (t < CUT_B) || (was < CUT_BOOTS) != (t < CUT_BOOTS) || (was < CUT_D) != (t < CUT_D)) R.resetTAA = true;
    if (at(CUT_C + .22f)) { A.play(S_HEAVY, .25f, 1.9f); A.play(S_SCREECH, .22f, .62f); } if (at(CUT_C + 1.70f)) A.step(S_STEP_RUBBLE, .9f); if (at(CUT_C + 3.30f)) A.step(S_STEP_RUBBLE, .8f); if (at(CUT_D + .12f)) { A.play(S_HEAVY, .5f, 1.35f); A.play(S_CLINK, .35f, .7f); } if (at(ARRIVE_DARK - .10f)) A.play(S_SCREECH, .45f, .50f); if (at(ARRIVE_END - .30f)) A.play(S_HEAVY, .6f, .9f);
    if (t < CUT_D) { if (t >= CUT_C) arrivePose(t); return; }
    // The walk is the player's own, only taken to another place
    if (was < CUT_D) { actP = {.95f, .017f, 33.62f}; actYaw = 0; bodyOk = false; gait = 1; spd = WALK; stepPh = .15f; goDir = {0, 0, -1}; } actP.z -= WALK * d; const vec3 keep{s.x, s.y, s.z}; const float ky = s.yaw, kw = wish; s.x = actP.x; s.y = actP.y; s.z = actP.z; s.yaw = actYaw; vel = {0, 0, -WALK}; wish = WALK; ground = true; const float ph = stepPh; stepPh += d * WALK / stride(WALK); stepBody(); if (std::floor(stepPh) != std::floor(ph)) A.step(S_STEP_RUBBLE, .55f);
    s.x = keep.x; s.y = keep.y; s.z = keep.z; s.yaw = ky; wish = kw; vel = {};
}
void Game::arriveItems(std::vector<DynItem>& o) {
    const float t = arriving() ? shotT : 99; const Drive c = driveAt(t); vec4 ag = er[E89].w.look.age; ag.x *= .55f; const auto add = [&](Part p, const mat4& M, float em) { o.push_back({&part[p], M, ag, em, true}); };
    add(P_JUNK, c.M, t < ENGINE_OFF + .15f ? 1.f : .02f); add(P_JUNKDOOR, c.M * translate({JUNK_X, 0, JUNK_HZ}) * rotY(-doorAt(t)), 1);
    const mat4 G = translate(c.p) * rotY(c.yaw) * rotZ(c.tilt); for (int s1 = -1; s1 <= 1; s1 += 2) for (int f = 0; f < 2; f++) { const float R = f ? .36f : .44f, k = R / .40f; add(P_JUNKWHEEL, G * translate({s1 * (f ? .775f : .80f), R - .008f, f ? JUNK_ZF : JUNK_ZR}) * rotX(c.roll / R) * (s1 < 0 ? rotY(PI) : mat4()) * scale({f ? .88f : 1.25f, k, k}), 1); }
}
// Sand thrown up by the wheels, and the smoke of the pipes. Every puff follows from the time alone, so the scene looks the same at any frame rate.
void Game::arriveDust() {
    const float t = shotT; const auto h = [](int i, int k) { return hash21(i * 7 + k, k * 31 + 5); };
    for (int i = std::max(0, (int)((t - 3.4f) / .035f)); i * .035f < std::min(t, STOP + .1f); i++) { const float b = i * .035f, u = (t - b) / (1.9f + 1.5f * h(i, 1)); if (u <= 0 || u >= 1) continue; const Drive c = driveAt(b); const float sp = b < STOP - 2 ? 1 : std::max(.25f, (STOP - b) * .5f), side = i % 2 ? 1.f : -1.f; vec3 p = xpoint(c.M, {side * (.75f + .25f * h(i, 2)), .12f, JUNK_ZR - .35f}); p = p + vec3{(.9f * sp + .5f) * u + (h(i, 3) - .5f) * .7f * u, (.35f + 1.15f * h(i, 4)) * u, (h(i, 5) - .5f) * 1.7f * u + side * .3f * u}; parts.push_back({p, (.16f + .95f * u) * (.6f + .6f * h(i, 6)), vec3{.86f, .68f, .44f} * (.8f + .3f * h(i, 7)), .30f * sp * std::sin(PI * std::sqrt(u)), 1, h(i, 8) * 6 + u, 1, 1}); }
    for (int i = std::max(0, (int)((t - 1.6f) / .06f)); i * .06f < std::min(t, ENGINE_OFF + .9f); i++) { const float b = i * .06f, u = (t - b) / 1.5f; if (u <= 0 || u >= 1 || b < STOP - 1.5f) continue; const float side = i % 2 ? 1.f : -1.f; const vec3 p = xpoint(driveAt(b).M, {side * .80f, 1.24f, 1.36f - .185f * (i % 4)}); parts.push_back({p + vec3{side * .1f * u, .8f * u, (h(i, 3) - .5f) * .5f * u}, .05f + .30f * u, vec3{.16f, .15f, .14f} * 2.f, .26f * std::sin(PI * std::sqrt(u)), 1, h(i, 8) * 6 + u, 1, 1}); }
}
