// The Cronotron shutdown: spin and braking of the rings, stripe of paint, console, lit circuit on the board and the red button.
#include "panel.hpp"
#include "props.hpp"
using namespace panel;

// ---- Spin and braking ----
static constexpr float SPIN[3] = {1.9f, -1.5f, 1.15f};  // spin of each loose ring, in radians per second
static constexpr float ARM_T = .55f, BRAKE_T = 1.9f, HIT_T = .42f, HIT_D = .45f, JUDGE_T = 1.35f;  // the arm arrives, the ring stops, the arm meets whichever is still spinning and takes a beating for a moment, the machine decides
bool Game::ringHeld(int k) const { return s.stops >= 3 - k; }  // from the outside in: GAMMA, BETA, ALPHA
bool Game::leverUp(int k) const { return !ringHeld(k) && armK != k; }
float Game::armHit() const { return (ARM_X0 - RING_R[2 - s.stops] - .02f) / (ARM_X0 - armReach(std::max(0, armK))); }  // where the arm meets the first ring still spinning
void Game::ringsNow() { armK = -1; judgeT = riscoT = -1; for (int k = 0; k < 3; k++) { armX[k] = ringHeld(k); if (ringHeld(k)) ringA[k] = s.ring(k) * PI / 6; } }
void Game::freeRings() {  // not enough power: the arms go limp and the rings spin again
    if (!s.stops) return; s.stops = 0; armK = judgeT = -1; A.play(S_HISS, .8f, .6f); A.play(S_HUM, .7f, .7f); shake = std::max(shake, .8f); say("", "Os braços do freio murcham, e os três anéis saem girando.");
}
void Game::pullLever(int k) {
    if (armK >= 0 || judgeT >= 0 || s.done) return; if (ringHeld(k)) { A.play(S_CLICK); return; }
    A.play(S_LEVER, .8f); shake = std::max(shake, .2f); armK = k; armT = 0; armWhy = !s.ready() ? 2 : k != 2 - s.stops ? 1 : 0; if (armWhy) return;
    // Where it will stop by itself, at the nearest position. Never at rest by luck
    const float end = ringA[k] + ringV[k] * (ARM_T + BRAKE_T * .5f); int r = ((int)std::lround(end * 6 / PI) % 12 + 12) % 12; if (r == RING_SOL[k]) r = (r + 1) % 12; s.ring(k) = r; s.stops++; changed();
}
void Game::turnRing(int k, int d) {
    if (!ringHeld(k) || armK == k || judgeT >= 0 || s.done) { A.play(S_ERR, .5f); return; } s.ring(k) = (s.ring(k) + d + 12) % 12; A.play(S_RING, .5f); A.play(S_ROTATE, .5f); save();
}
void Game::stepRings(float d) {
    if (s.stops && !s.done && !s.ready()) freeRings();
    calm = damp(calm, (judgeT >= 0 && judgeT > .12f) || (endT >= 0 && endT < 2.6f) ? 1.f : 0.f, 9, d); if (riscoT >= 0 && (riscoT += d) > 1.7f) riscoT = -1;
    if (armK >= 0) {
        const float was = armT; armT += d; const auto at = [&](float t) { return was < t && armT >= t; }; const int k = armK; float& x = armX[k];
        if (armWhy == 0) { x = smooth(0, ARM_T, armT); if (at(ARM_T)) { A.play(S_HEAVY, .3f, 1.8f); A.play(S_SCREECH, .8f, 1 - k * .12f); shake = std::max(shake, .35f); } if (at(ARM_T + BRAKE_T)) { A.play(S_RING); A.play(S_CLINK, .8f); shake = std::max(shake, .3f); armK = -1; } }
        else if (armWhy == 1) {
            const float f = armHit(), h = armT - HIT_T; const int hit = 2 - s.stops; x = h < 0 ? f * smooth(-.05f, HIT_T, armT) : h < HIT_D ? f - .05f * std::fabs(std::sin(h * 34)) : f * (1 - smooth(HIT_D, HIT_D + .25f, h)); if (at(HIT_T)) { A.play(S_BOOM, .6f, 1.7f); A.play(S_RING, .8f, 1.5f); shake = std::max(shake, .9f); ringW[hit] = 3.2f; }
            for (int j = 0; j < 4; j++) if (at(HIT_T + j * .11f)) A.play(S_CLINK, .9f, 1 - j * .07f); if (at(HIT_T + HIT_D + .35f)) { A.play(S_LEVER, .7f, 1.25f); armK = -1; } }
        else { x = .30f * std::sin(PI * sat(armT / 1.5f)); if (at(.12f)) A.play(S_HISS, .8f, .7f); if (at(1.5f)) { A.play(S_LEVER, .5f, 1.25f); armK = -1; } }  // no power: it comes out limp and goes back by itself
    }
    for (int k = 0; k < 3; k++) {
        const bool held = ringHeld(k), going = armK == k && armWhy == 0; if (armK != k) armX[k] = damp(armX[k], held ? 1.f : 0.f, 5, d); ringW[k] = damp(ringW[k], held && !(going && armT < ARM_T) ? 0.f : 1.f, 2.6f, d);
        if (!held || (going && armT < ARM_T)) { ringV[k] = damp(ringV[k], SPIN[k], 1.1f, d); ringA[k] += ringV[k] * d; ringF[k] = ringA[k]; ringG[k] = ringA[k] + ringV[k] * BRAKE_T * .5f; ringG[k] += wrapPi(s.ring(k) * PI / 6 - ringG[k]); }
        else if (going) { const float u = 1 - sat((armT - ARM_T) / BRAKE_T); ringA[k] = mixf(ringG[k], ringF[k], u * u); ringV[k] = 0; } else { ringV[k] = 0; ringA[k] += wrapPi(s.ring(k) * PI / 6 - ringA[k]) * sat(d * 9); }
    }
    if (judgeT >= 0 && (judgeT += d) >= JUDGE_T) {  // only here does the machine respond, and for all three at once
        judgeT = -1; if (s.stops == 3 && s.ring0 == RING_SOL[0] && s.ring1 == RING_SOL[1] && s.ring2 == RING_SOL[2]) { s.done = 1; endT = 0; A.play(S_RING); A.play(S_WIN); raised = false; changed(); return; }
        shake = 1.6f; A.play(S_BOOM); A.play(S_BUZZ, .6f); say("", "Silêncio. Um segundo inteiro. Depois um tranco, e o núcleo acende de novo, como quem não reconheceu a própria cama.");
    }
}
// The red button on the desks. It only does something if someone connected its wire in 1957.
void Game::pressButton() {
    A.play(S_CLICK); if (judgeT >= 0) return; shake = std::max(shake, .12f); if (s.done) { say("", "Clique. Desta vez, silêncio."); return; }
    if (!s.relay) { A.play(S_KEY, .6f, .7f); say("", "Clique. Nada."); return; }
    if (s.relay != 3) { static const Sfx SND[6] = {S_BUZZ, S_BUBBLE, S_N, S_BELL, S_SPARK, S_WATER}; A.play(SND[s.relay - 1], .7f); say("", SCRAM[s.relay - 1]); return; }
    A.play(S_HEAVY, .8f); if (s.stops < 3 || armK >= 0) { shake = .7f; A.play(S_HUM, .7f, .7f); say("", "Um estalo nos braços do freio. Quem está girando nem notou."); return; } quiet(); judgeT = 0;
}

// ---- Stripe of paint ----
void Game::usePaint() {
    if (s.risco) { say("", "O pincel endureceu dentro da lata. A mão de tinta que ele tinha para dar, já deu."); A.play(S_UI, .4f); return; }
    if (s.lies(IT_BRUSH)) { say("", "A lata ficou sem pincel."); A.play(S_UI, .4f); return; }
    s.pincel ^= 1; A.play(s.pincel ? S_PICK : S_CLINK, .8f); if (s.pincel) { notify("Pincel com tinta"); say("", "Tinta das que brilham no escuro. A lata está aberta, e o Zeca ainda não começou."); } changed();
}
void Game::paintRings() { s.pincel = 0; s.risco = 1; riscoT = 0; A.play(S_BRUSH); say("", "Um risco só, da base até o anel de dentro, atravessando os três. O Zeca vai culpar alguém."); changed(); }

// ---- What moves in the room ----
mat4 Game::ringMat(int k) const { const float w = ringW[k]; return translate(POS_CORE) * rotY(std::sin(time * (1.1f + k * .4f) + k) * .045f * w) * rotX(std::sin(time * (1.6f + k * .3f)) * .04f * w) * rotZ(-ringA[k]); }
void Game::ringItems(int e, std::vector<DynItem>& o) {
    const vec4 ag = er[e].w.look.age; const auto add = [&](Part p, const mat4& M, float em = 1, bool sh = true) { o.push_back({&part[p], M, ag, em, sh}); };
    const auto mark = [&](int k) { return rotZ(-(PI - RING_SOL[k] * PI / 6)) * translate({0, RING_R[k], .121f}); };  // the stripe ends up at the bottom when the ring is at rest
    const float g = e == E57 && riscoT >= 0 ? riscoT / 1.5f : 1; const auto grown = [&](int i) { return scale({1, std::max(.001f, smooth(i * .25f, i * .25f + .22f, g)), 1}); };  // the brush stroke goes up from the base to the inner ring
    add(P_RISCOB, translate({0, 0, POS_CORE.z}), e == E89 || e == E40 ? .35f : .55f, false);  // Zeca painted the base himself; the rings are still on the list
    if (e == E57) {
        if (!s.pincel && !s.lies(IT_BRUSH)) add(P_BRUSH, translate(POS_TINTA)); for (int k = 0; k < 3; k++) for (int sd = -1; sd <= 1; sd += 2) { const mat4 A0 = translate(POS_CORE + vec3{sd * ARM_X0, ARM_Y[k], ARM_Z}); add(P_SHOE, A0); add(P_ROD, A0 * rotY(sd > 0 ? 0 : PI) * scale({2.68f - ARM_X0, 1, 1})); }
        if (s.risco) add(P_RISCO, translate({0, POS_CORE.y - 2.455f, POS_CORE.z + .2515f}) * scale({1, .34f, std::max(.001f, smooth(.1f, .3f, g))}), 1, false);  // the wooden wedge got paint on it too
        if (s.risco) for (int k = 0; k < 3; k++) add(P_RISCO, translate(POS_CORE) * rotZ(-RING_SOL[k] * PI / 6) * mark(k) * translate({0, .12f, 0}) * grown(3 - k) * translate({0, -.12f, 0}), 1, false); return;
    }
    if (e == E89 || e == E40) { if (s.risco) { add(P_RISCO, translate({2.6f, 1.6f, -15.2f}) * rotY(.5f) * rotX(1.1f) * rotZ(.7f) * translate({0, 1.95f, .108f}) * scale({1, .5f, 1}), .35f, false); add(P_RISCO, translate({0, 2.2f, -12.2f}) * rotY(1.0f) * rotX(.4f) * rotZ(1.9f) * translate({0, 1.5f, .108f}) * scale({1, .5f, 1}), .35f, false); } return; }
    if (e != E77 && e != EFIM) return; const bool fim = e == EFIM;
    for (int k = 0; k < 3; k++) {
        mat4 M = ringMat(k); if (fim) { const float sp = time * (.5f + k * .23f); M = translate(POS_CORE) * rotY(sp * (k % 2 ? 1 : -1)) * rotX(sp * .7f + k); } o.push_back({&part[P_RING0 + k], M, {}, 1, false}); if (s.risco) add(P_RISCO, M * mark(k), 1, false);
        for (int sd = -1; sd <= 1; sd += 2) { const float x = mixf(ARM_X0, armReach(k), fim ? 0 : armX[k]); const mat4 A0 = translate(POS_CORE + vec3{sd * x, ARM_Y[k], ARM_Z}); add(P_SHOE, A0); add(P_ROD, A0 * rotY(sd > 0 ? 0 : PI) * scale({std::max(.02f, 2.68f - x), 1, 1})); }
    }
    const float pu = 1 + .06f * std::sin(time * 7) + .04f * std::sin(time * 17), rest = fim || (s.done && e == E77) ? 1.f : pu; o.push_back({&part[P_ORB], translate(POS_CORE) * scale(vec3{1, 1, 1} * (rest * (1 - .30f * (fim ? 0 : calm)))), {}, fim ? .8f : mixf(1.1f, .10f, calm), false});
    const int on = circuit(); for (int i = 0; i < BP_N; i++) { const bool bad = i >= BP_BAD; if (fim ? bad : !(on >> i & 1)) continue; if (bad && std::fmod(time * 1.3f, 1.f) > .55f) continue; o.push_back({&lampOf[i], mat4(), {.2f, 0, 0, 0}, bad ? 1.f : .94f + .06f * std::sin(time * 9 + i), false}); }
}
void Game::ringSparks() {  // sparks of the shoe biting the ring it brakes, or of the ring hitting an arm that went in too early
    if (armK < 0) return; const bool hit = armWhy == 1; const float t0 = hit ? HIT_T : ARM_T, d = armT - t0, len = hit ? HIT_D : BRAKE_T * .8f; if (armWhy == 2 || d < 0 || d > len + .6f) return; const float x = hit ? RING_R[2 - s.stops] + .08f : armReach(armK); const float k = hit ? 1.f : .6f;
    for (int sd = -1; sd <= 1; sd += 2) {
        const vec3 o = POS_CORE + vec3{sd * x, ARM_Y[armK], ARM_Z}; if (d < len) { const float fl = (hit ? .75f + .25f * std::sin(time * 70) : .35f + .15f * std::sin(time * 50)) * (1 - d / len * .6f); parts.push_back({o + vec3{0, 0, .08f}, .34f * k, vec3{2.6f, 1.0f, .22f} * fl, -.30f, 0, 0, 1, 0}); parts.push_back({o + vec3{0, 0, .10f}, .085f * k, vec3{9, 6, 2.6f} * fl, -.8f, 0, 0, 1, 0}); }
        for (int i = 0; i < (hit ? 70 : 46); i++) {
            const float q = d * 1.9f + hash21(i, 5), f = q - std::floor(q), born = d - f / 1.9f; if (born < 0 || born > len) continue; const int id = (int)std::floor(q) * 37 + i * 3 + sd; const float T = f / 1.9f; const vec3 v{(hash21(id, 1) - .5f) * 2.6f - sd * (hit ? .7f : 0), hash21(id, 2) * 3.2f - .8f, .4f + hash21(id, 3) * 1.6f};
            vec3 p = o + v * T + vec3{0, -4.9f * T * T, 0}; if (p.y < .02f) p.y = .02f; parts.push_back({p, .036f * (1 - .5f * f), vec3{16, 7.0f, 1.5f} * (1 - f * f), -1, 0, 0, 1, 0});
        }
    }
}

// ---- Shutdown circuit, on the big board ----
// Each part lights up when that part itself is good, and each stretch when it joins two good parts: every fault can be seen at the same time.
int Game::circuit() const {
    const bool c = s.cell == CELL_CORE, x = s.crystal == 2, v = s.vacuum(), st = s.stops == 3 && armK < 0; int m = 0; const auto on = [&](int i, bool b) { if (b) m |= 1 << i; };
    on(BP_CEL, c); on(BP_CRI, x); on(BP_VAC, v); for (int k = 0; k < 3; k++) on(BP_ALFA + k, ringHeld(k) && armK != k); on(BP_FREIO, true); on(BP_BOTAO, true); on(BP_L1, c && x); on(BP_L2, x && v); on(BP_L3, c && x && v); on(BP_L4, st); on(BP_L5, s.relay == 3);
    on(BP_BAD, !c); on(BP_BAD + 1, !x); on(BP_BAD + 2, !v); on(BP_BAD + 3, !st); on(BP_BAD + 4, s.relay != 3); return m;
}
void Game::makeLamps() { for (int i = 0; i < BP_N; i++) { Props b; b.push(boardAt(false)); b.boardPiece(i, true); b.pop(); lampOf[i].upload(b); } }

// ---- Console ----
// The same drawing in two places: on the desk and, for whoever is operating it, large at the bottom of the screen. Measured in 1000 x 330.
// Controls: 0 to 2, the levers; 3 to 8, two turning buttons per ring. The arrows only move between them; what changes anything is the action button.
static void turnIcon(Draw2D& d, float x, float y, float r, int dir, float w, vec3 c) {  // arrow that bends in the direction the ring will turn
    vec2 o; for (int i = 0; i <= 22; i++) { const float a = -2.2f + i * .19f; const vec2 p{x + dir * std::sin(a) * r, y - std::cos(a) * r}; if (i) d.line(o.x, o.y, p.x, p.y, w, c); o = p; } const float a = -2.2f + 22 * .19f, tx = dir * std::cos(a), ty = std::sin(a), nx = dir * std::sin(a), ny = -std::cos(a);
    for (int i = 0; i <= 8; i++) { const float t = i / 8.f, h = r * .52f * (1 - t); const float px = o.x + tx * t * r * .72f, py = o.y + ty * t * r * .72f; d.line(px - nx * h, py - ny * h, px + nx * h, py + ny * h, w * .75f, c); }
}
static vec4 ctl(int c) { const int k = c < 3 ? c : (c - 3) / 2; const float x = 14 + k * 326.f; if (c < 3) return {x + 12, 62, x + 308, 214}; const float b = x + 12 + (c - 3) % 2 * 152.f; return {b, 226, b + 144, 304}; }
void Game::consoleBoard(Draw2D& d, float X, float Y, float z, int cur) const {
    const WorldText world;
    const auto R = [&](float x0, float y0, float x1, float y1, vec3 c, float a = 1) { d.rect(X + x0 * z, Y + y0 * z, X + x1 * z, Y + y1 * z, c, a); }; const auto T = [&](float x, float y, float sz, const std::string& t, vec3 c, bool disp = false) { d.text(X + x * z, Y + y * z, sz * z, t, c, 1, 1, disp); };
    R(0, 0, 1000, 330, vec3{.17f, .13f, .115f} * .45f); R(6, 6, 994, 324, {.17f, .13f, .115f}); R(6, 6, 994, 10, {.30f, .24f, .21f});
    for (int k = 0; k < 3; k++) {
        const float x = 14 + k * 326.f; const bool held = ringHeld(k), up = leverUp(k); R(x, 14, x + 320, 316, {.23f, .185f, .16f}); R(x + 12, 20, x + 308, 54, RINGC[k]); T(x + 160, 15, 32, RINGN[k], PAP, true);
        { const vec4 q = ctl(k); const bool on = cur == k; R(q.x, q.y, q.z, q.w, on ? SEL : vec3{.10f, .08f, .07f}); R(q.x + 5, q.y + 5, q.z - 5, q.w - 5, on ? vec3{.36f, .28f, .20f} : vec3{.15f, .12f, .105f}); R(x + 64, 78, x + 80, 198, BAK); const float y = up ? 96.f : 180.f; d.line(X + (x + 72) * z, Y + 138 * z, X + (x + 72) * z, Y + y * z, 11 * z, BR); d.dot(X + (x + 72) * z, Y + y * z, 23 * z, BR2); d.dot(X + (x + 72) * z, Y + y * z, 19.5f * z, EN_RED); d.dot(X + (x + 66) * z, Y + (y - 6) * z, 6 * z, {1, .60f, .50f});
          const bool ok = held && armK != k; d.dot(X + (x + 206) * z, Y + 112 * z, 19 * z, BR2); d.dot(X + (x + 206) * z, Y + 112 * z, 15 * z, ok ? vec3{1, .80f, .36f} : vec3{.20f, .15f, .11f}); T(x + 206, 142, 29, ok ? "parado" : "girando", ok ? GOLD : PAP); }
        for (int j = 0; j < 2; j++) { const int c = 3 + k * 2 + j; const vec4 q = ctl(c); const bool on = cur == c, use = held && armK != k; R(q.x, q.y, q.z, q.w, on ? SEL : BR2 * .7f); R(q.x + 5, q.y + 5, q.z - 5, q.w - 5, use ? on ? vec3{.95f, .74f, .38f} : BR : vec3{.24f, .20f, .17f}); turnIcon(d, X + (q.x + q.z) / 2 * z, Y + (q.y + q.w) / 2 * z, 22 * z, j ? 1 : -1, 6.5f * z, use ? IK : vec3{.45f, .39f, .33f}); }
    }
}
void Game::drawConsole(bool) { Draw2D& d = d1; board(d, {.17f, .13f, .115f}); d.text(416, 60, 44, "CRONOTRON", PAP, 1, 1, true); d.rect(236, 122, 596, 125, PAP, .55f); consoleBoard(d, 26, 190, .78f, -1); }
static vec3 consoleAt(float vw) { const float z = std::min(1.f, (vw - 40) / 1000); return {vw / 2 - 500 * z, 1024 - 330 * z, z}; }  // corner and scale of the console on the screen
void Game::consoleHud(Draw2D& d, float vw) const {
    const vec3 q = consoleAt(vw); consoleBoard(d, q.x, q.y, q.z, cursor); const std::string tip = hintText("[SETAS] escolher · [ENTER] acionar · [ESC] sair"); const float w = textWidth(fontUi(), tip.c_str(), 24) / 2 + 18; d.rect(vw / 2 - w, 1032, vw / 2 + w, 1068, {.02f, .03f, .035f}, .70f); d.text(vw / 2, 1034, 24, tip, CR, 1, .9f);
}
bool Game::consoleHover(float mx, float my) {  // the control under the mouse pointer
    const vec3 q = consoleAt(R.viewW()); const float x = (mx - q.x) / q.z, y = (my - q.y) / q.z; for (int c = 0; c < 9; c++) { const vec4 r = ctl(c); if (x >= r.x && x <= r.z && y >= r.y && y <= r.w) { cursor = c; return true; } } return false;
}
void Game::consoleKey(bool up, bool dn, bool lf, bool rt, bool ok) {
    const int o = cursor; if (up || dn) cursor = cursor < 3 ? 3 + cursor * 2 : (cursor - 3) / 2; if (lf || rt) { const int q = rt ? 1 : -1; cursor = cursor < 3 ? (cursor + q + 3) % 3 : 3 + (cursor - 3 + q + 6) % 6; } if (o != cursor) A.play(S_KEY, .7f);
    if (!ok) return; if (cursor < 3) pullLever(cursor); else turnRing((cursor - 3) / 2, (cursor - 3) % 2 ? 1 : -1);
}
