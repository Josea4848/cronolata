// O corpo de quem joga: pernas que aparecem ao olhar para baixo e a silhueta que faz sombra.
// As pernas são malhas; a sombra vem de cápsulas (ver bodyVis em shaders.hpp), então vale para toda luz sem custo de mapa.
#include "game.hpp"
#include "props.hpp"
using namespace pal;

static const float LEG = .43f, ANKLE = .095f;  // coxa e canela têm o mesmo comprimento

// ---------------------------------------------------------------- Malhas (y para cima, z para a frente)
static float shoeW(float t) { float w = .036f + .013f * smooth(.35f, .70f, t); if (t > .70f) { float q = (t - .70f) / .30f; w *= std::sqrt(std::max(0.f, 1 - q * q)); } if (t < .14f) { float q = 1 - t / .14f; w *= std::sqrt(std::max(0.f, 1 - q * q * .96f)); } return w; }
static float shoeH(float t) { float h = mixf(.112f, .050f, smooth(.26f, .72f, t)); if (t > .74f) { float q = (t - .74f) / .26f; h *= std::pow(std::max(0.f, 1 - q * q), .42f); } if (t < .10f) h *= std::sqrt(std::max(.02f, 1 - (1 - t / .10f) * (1 - t / .10f))); return h; }
static float shoeZ(float t) { return -.080f + .272f * t; }
static void boot(Props& b) {  // origem no tornozelo, sola em y = -ANKLE
    const vec3 lt{.30f, .155f, .085f}; const float y0 = -.072f;
    b.mat(lt, M_SKIN, .42f, 0, 0, .45f); b.skin(40, 24, [&](float t, float w) { float a = PI * w, s = std::sin(a); return vec3{shoeW(t) * std::cos(a), y0 + shoeH(t) * std::pow(s, .72f), shoeZ(t)}; }, true);
    b.mat(lt * .80f, M_SKIN, .38f, 0, 0, .4f); b.skin(14, 22, [&](float u, float w) { float t = .775f + .222f * u, a = PI * w; return vec3{(shoeW(t) + .0016f) * std::cos(a), y0 + (shoeH(t) + .0018f) * std::pow(std::sin(a), .72f), shoeZ(t) + .0015f}; }, true);  // biqueira
    b.mat(lt * .92f, M_SKIN, .5f, 0, 0, .45f); b.skin(8, 26, [&](float u, float w) { float a = 2 * PI * w, y = mixf(-.004f, .122f, u), k = 1 + .05f * std::sin(u * 9); return vec3{std::cos(a) * .0465f * k, y, -.016f + std::sin(a) * .060f * k}; }, false);  // cano
    b.mat({.085f, .065f, .05f}, M_PAINT, .85f, 0, 0, .3f); b.skin(4, 44, [&](float u, float w) { float a = 2 * PI * w, t = .5f + .5f * std::sin(a), k = u < .5f ? 1.f : mixf(1, .82f, (u - .5f) * 2); float x = (shoeW(t) + .0055f) * (std::cos(a) < 0 ? -1.f : 1.f) * k; if (std::fabs(std::cos(a)) < .04f) x *= std::fabs(std::cos(a)) / .04f; return vec3{x, u < .5f ? mixf(-ANKLE, y0 + .003f, u * 2) : y0 + .003f, shoeZ(t) + (t - .5f) * .010f * k}; }, false);  // sola
    b.mat({.86f, .80f, .64f}, M_FABRIC, .9f, 0, 0, .3f); auto top = [&](float t, float x) { float w = shoeW(t), c = clampf(x / w, -1, 1); return vec3{x, y0 + shoeH(t) * std::pow(std::sqrt(1 - c * c), .72f) + .0022f, shoeZ(t)}; };  // cadarço
    for (int i = 0; i < 4; i++) { float t = .40f + i * .062f; for (int s = -1; s <= 1; s += 2) b.tube({top(t, s * .017f), top(t + .02f, 0) + vec3{0, .0016f, 0}, top(t + .045f, -s * .017f)}, .0024f, 6); b.chrome(); for (int s = -1; s <= 1; s += 2) b.sphere(top(t, s * .0185f), {.0032f, .0022f, .0032f}, 8); b.mat({.86f, .80f, .64f}, M_FABRIC, .9f, 0, 0, .3f); }
    for (int s = -1; s <= 1; s += 2) { vec3 p = top(.385f, 0) + vec3{0, .003f, 0}; b.tube({p, p + vec3{s * .016f, .007f, .010f}, p + vec3{s * .026f, .001f, .004f}, p + vec3{s * .015f, .001f, -.004f}, p}, .0021f, 6); b.tube({p, p + vec3{s * .012f, .002f, .016f}, p + vec3{s * .022f, -.006f, .026f}}, .0021f, 6); }
}
// Pano com dobras: tubo de y0 a y1 (para baixo), raio e amassado por altura.
template <class F> static void cloth(Props& b, float len, F rad, float fold, float seed, int nu = 26, int nv = 28) {
    b.skin(nu, nv, [&](float u, float w) { float a = 2 * PI * w, y = -len * u, n = vnoise(std::cos(a) * 1.6f + seed, y * 9 + std::sin(a) * 1.6f) - .5f, c = std::sin(y * 46 + std::sin(a + seed) * 2.2f) * .35f; vec2 r = rad(u); float k = 1 + fold * (n * 1.6f + c); return vec3{std::cos(a) * r.x * k, y, std::sin(a) * r.y * k}; }, true);
}
void buildBody(Props& b, Part p) {
    const vec3 pant{.40f, .335f, .235f}, coat{.35f, .37f, .27f};
    if (p == P_BOOT) boot(b);
    else if (p == P_SHIN) { b.mat(pant, M_SKIN, .95f, 0, 0, .5f); b.sphere({0, 0, 0}, {.070f, .070f, .072f}, 18); cloth(b, LEG - .035f, [](float u) { float r = mixf(.069f, .073f, std::sin(u * PI)) + .004f * u; return vec2{r, r * 1.08f}; }, .055f, 3); b.mat(pant * .86f, M_SKIN, .95f, 0, 0, .5f); b.skin(8, 28, [&](float u, float w) { float a = 2 * PI * w, q = u < .25f ? u * 4 : u > .75f ? (1 - u) * 4 : 1, r = mixf(.0715f, .0805f, q); return vec3{std::cos(a) * r, -LEG + .080f - .052f * u, std::sin(a) * r * 1.08f}; }, true); }  // barra dobrada
    else if (p == P_THIGH) { b.mat(pant, M_SKIN, .95f, 0, 0, .5f); cloth(b, LEG, [](float u) { float r = mixf(.098f, .070f, std::pow(u, .8f)); return vec2{r, r * 1.05f}; }, .045f, 8); }
    else { b.mat(coat, M_SKIN, .92f, 0, 0, .5f); const float H = .40f; auto R = [](float u) { float x = mixf(.186f, .168f, smooth(0, .35f, u)) + .022f * smooth(.4f, .8f, u), z = mixf(.140f, .122f, smooth(0, .35f, u)) + .012f * smooth(.4f, .8f, u), t = u > .82f ? std::sqrt(std::max(0.f, 1 - (u - .82f) * (u - .82f) / .0325f)) : 1; return vec2{x * t, z * t}; };
        auto S = [&](float u, float w, float out) { float a = 2 * PI * w, y = -.13f + H * u; vec2 r = R(u); float n = 1 + .045f * (vnoise(std::cos(a) * 2 + 4, y * 7 + std::sin(a) * 2) - .5f) * (1 - u); return vec3{std::cos(a) * (r.x * n + out), y, std::sin(a) * (r.y * n + out)}; };
        b.skin(30, 40, [&](float u, float w) { return S(u, w, 0); }, false); b.mat(coat * .8f, M_SKIN, .92f, 0, 0, .5f); b.skin(24, 3, [&](float u, float w) { return S(u * .84f, .25f + (w - .5f) * .030f, .0035f); }, false); b.skin(3, 40, [&](float u, float w) { return S(.02f + u * .04f, w, .0028f); }, false);
        b.mat({.24f, .15f, .08f}, M_SKIN, .5f, 0, 0, .4f); b.skin(3, 44, [&](float u, float w) { return S(.29f + u * .075f, w, .006f); }, false); b.mat(brass, M_BRASS, .3f, 1, 0, .4f); vec3 bk = S(.3275f, .25f, .009f); b.torus(bk, {0, 0, 1}, .017f, .003f, 18, 6); for (int i = 0; i < 4; i++) b.sphere(S(.10f + i * .17f + (i > 1 ? .05f : 0), .25f, .005f), {.007f, .007f, .004f}, 10); }
}

// ---------------------------------------------------------------- Pose
void Game::poseBody(std::vector<DynItem>& o, const Camera& c) {
    R.bodyN = 0; if (mode == G_MENU || mode == G_CREDITS || endT >= 0 || (freeCam && !showBody)) return; R.bodyK = 1 - sat(zoom * 2); if (R.bodyK <= 0) return;
    const float yaw = s.yaw, sp = length(vec2{vel.x, vel.z}); vec3 look{std::sin(yaw), 0, -std::cos(yaw)}, side{-std::cos(yaw), 0, -std::sin(yaw)};
    if (!showBody) {  // andando, o quadril vira para onde se vai; parado, os pés só acompanham depois de 40 graus
        bool mv = sp > .35f && ground; gait = damp(gait, mv ? 1.f : 0.f, 9, dt); runK = damp(runK, sat((sp - 3.5f) / 1.4f), 7, dt); airK = damp(airK, ground ? 0.f : 1.f, ground ? 16 : 9, dt); float want = yaw;
        if (mv) { float a = std::atan2(-dot(vec3{vel.x, 0, vel.z}, side), dot(vec3{vel.x, 0, vel.z}, look)); if (a > PI / 2 + .05f) a -= PI; else if (a < -PI / 2 - .05f) a += PI; want = yaw + clampf(a, -.95f, .95f); turning = true; } float df = wrapPi(want - hipYaw); if (std::fabs(df) > .70f) turning = true; if (turning) { hipYaw = wrapPi(hipYaw + df * (1 - std::exp(-8 * dt))); if (!mv && std::fabs(df) < .05f) turning = false; } turnK = damp(turnK, turning && !mv ? sat(std::fabs(df) * 2) : 0.f, 14, dt);
        if (sp > .2f) { vec3 f{std::sin(hipYaw), 0, -std::cos(hipYaw)}, l{-std::cos(hipYaw), 0, -std::sin(hipYaw)}; vec3 v{vel.x / sp, 0, vel.z / sp}; float k = 1 - std::exp(-10 * dt); goX += (dot(v, l) - goX) * k; goZ += (dot(v, f) - goZ) * k; } }
    const vec3 fw{std::sin(hipYaw), 0, -std::cos(hipYaw)}, lf{-std::cos(hipYaw), 0, -std::sin(hipYaw)}, up{0, 1, 0}, at = pos(); auto W = [&](vec3 p) { return at + lf * p.x + up * p.y + fw * p.z; }; auto U = [&](vec3 p) { return at + side * p.x + up * p.y + look * p.z; };
    const float z0 = -.115f, stl = mixf(.78f, 1.05f, runK), duty = mixf(.50f, .36f, runK), half = duty * stl, ph = stepPh; const float bend = showBody ? 0 : sat(-c.dir.y * 1.25f - .15f), hz = z0 - .15f * bend;  // curvar-se para olhar os pés leva o quadril e o tronco para trás dos olhos
    float py = .935f - .035f * bend - gait * mixf(.030f, .085f, runK) - landT * .10f - .02f * airK - std::fabs(std::cos(ph * PI)) * gait * .018f;
    auto cap = [&](vec3 a, vec3 b, float r) { if (R.bodyN < 16) { R.bodyA[R.bodyN] = {a.x, a.y, a.z, r}; R.bodyB[R.bodyN++] = {b.x, b.y, b.z, 0}; } }; const mat4 F = basis(lf, up, fw, {0, 0, 0}); vec3 hip[2], knee[2], ank[2], toe[2]; float pit[2];
    for (int k = 0; k < 2; k++) { const float sd = k ? -1.f : 1.f; float q = (ph + k) / 2, cy = q - std::floor(q), off, lift = 0, p = 0;
        if (cy < duty) { float u = cy / duty; off = mixf(half, -half, u); p = -.32f * (1 - smooth(0, .16f, u)) + .55f * smooth(.68f, 1, u); } else { float u = (cy - duty) / (1 - duty), e = u * u * (3 - 2 * u); off = mixf(-half, half, e); lift = std::pow(std::sin(PI * u), .8f) * mixf(.065f, .20f, runK); p = .55f * (1 - smooth(0, .5f, u)) + mixf(.12f, .45f, runK) * std::sin(PI * u) - .32f * smooth(.55f, 1, u); }
        float tl = turnK * .05f * sat(std::sin(time * 11 + k * PI)); p *= gait; lift = lift * gait + tl; if (p > 0) lift += std::sin(p) * .115f;  // na ponta do pé, o tornozelo sobe
        vec3 a{sd * .098f + goX * off * .55f * gait, ANKLE + lift, z0 + .065f + sd * .030f * (1 - gait) + goZ * off * gait}; vec3 ja{sd * .10f, ANKLE + (k ? .20f : .10f), z0 + (k ? -.16f : .14f)}; a = mix(a, ja, airK); p = mixf(p, k ? .75f : .25f, airK);
        vec3 h{sd * .092f, py, hz}, d = a - h; float L = length(d), mx = LEG * 2 * .995f; if (L > mx) { a = h + d * (mx / L); d = a - h; L = mx; } d = d / L; float m = L / 2, b = std::sqrt(std::max(0.f, LEG * LEG - m * m)); vec3 pole = normalize(vec3{sd * .10f, .15f, 1} - d * dot(vec3{sd * .10f, .15f, 1}, d));
        hip[k] = h; knee[k] = h + d * m + pole * b; ank[k] = a; pit[k] = p; float ty = sd * .13f; vec3 fd{std::sin(ty) * std::cos(p), -std::sin(p), std::cos(ty) * std::cos(p)}; toe[k] = a + vec3{0, -.050f, 0} + fd * .125f; }
    auto bone = [&](Part m, vec3 a, vec3 b, float own) { vec3 y = normalize(a - b), z{0, .12f, 1}; z = normalize(z - y * dot(z, y)); o.push_back({&part[m], translate(W(a)) * F * basis(cross(y, z), y, z, {0, 0, 0}), {.45f, 0, 0, 0}, 1, false, (int)own}); };
    if (showBody || c.dir.y < -.12f) { for (int k = 0; k < 2; k++) { bone(P_THIGH, hip[k], knee[k], 1); bone(P_SHIN, knee[k], ank[k], 1); o.push_back({&part[P_BOOT], translate(W(ank[k])) * F * rotY(k ? -.13f : .13f) * rotX(pit[k]), {.45f, 0, 0, 0}, 1, false, 1}); }
        mat4 T = translate(W({0, py + .02f, hz - .02f})) * F * rotX(.04f + .10f * runK * gait * (1 - bend) - .50f * bend); o.push_back({&part[P_TORSO], T, {.45f, 0, 0, 0}, 1, false, 2}); }
    // Silhueta: pernas primeiro (o próprio pé ignora essas seis), depois tronco, cabeça, braços e a Lata
    for (int k = 0; k < 2; k++) cap(W(hip[k]), W(knee[k]), .080f); for (int k = 0; k < 2; k++) cap(W(knee[k]), W(ank[k]), .062f); for (int k = 0; k < 2; k++) cap(W(ank[k] + vec3{0, -.052f, -.045f}), W(toe[k]), .040f);
    const float ty = py + .45f, lean = .05f * runK * gait; cap(W({0, py + .03f, z0 - .02f}), U({0, ty - .10f, z0 + lean}), .142f); cap(U({.145f, ty, z0 + lean}), U({-.145f, ty, z0 + lean}), .068f); cap(U({0, ty + .13f, z0 + .02f + lean}), U({0, ty + .27f, z0 + .035f + lean}), .088f);
    cap(U({0, ty, z0 + lean}), U({0, ty + .15f, z0 + .02f + lean}), .056f);
    const bool cell = s.cell == CELL_HAND; float sw = std::cos(ph * PI) * gait * mixf(.17f, .30f, runK), k = raise * raise * (3 - 2 * raise); vec3 ls{.205f, ty - .01f, z0 + lean}, rs{-.205f, ty - .01f, z0 + lean}, lh{.25f, mixf(.86f, 1.08f, runK * gait), z0 + .08f - sw}, rh{-.25f, mixf(.86f, 1.08f, runK * gait), z0 + .08f + sw}, lt{mixf(.33f, 0, k), mixf(1.36f, 1.60f, k) - sat(-s.pitch) * .22f, mixf(.46f, .27f, k)};
    if (cell) { lh = {.13f, 1.12f, .24f}; rh = {-.13f, 1.12f, .24f}; } else if (s.device) { lh = lt + vec3{.13f, -.03f, -.02f}; rh = mix(rh, lt + vec3{-.12f, .02f, .02f}, k); }
    auto arm = [&](vec3 a, vec3 h, float sd) { vec3 e = (a + h) * .5f; float m = length(h - a) / 2; e += vec3{sd * .5f, -1, -.35f} * (std::sqrt(std::max(0.f, .285f * .285f - m * m)) / 1.17f); cap(U(a), U(e), .050f); cap(U(e), U(h), .043f); }; arm(ls, lh, 1); arm(rs, rh, -1);
    if (cell) cap(U({0, 1.02f, .27f}), U({0, 1.30f, .27f}), .105f); else if (s.device) { cap(U(lt + vec3{.095f, .045f, .03f}), U(lt + vec3{-.095f, .045f, .03f}), .050f); cap(U(lt + vec3{.095f, -.045f, .03f}), U(lt + vec3{-.095f, -.045f, .03f}), .050f); }
    vec3 mid = U({0, .92f, .10f}); R.bodyS = {mid.x, mid.y, mid.z, .56f};
}
