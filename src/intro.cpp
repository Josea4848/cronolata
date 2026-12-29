// What the player sees before the menu: who made the game, the warning about flashing lights and the advice to wear headphones,
// with the loading going on behind them; and the loading screen itself, for whoever arrives before everything is ready.
#include <cmath>
#include "panel.hpp"
using namespace panel;

namespace {
constexpr float OPEN[4] = {0, 3.9f, 8.0f, 3.9f}, FADE = .40f;  // seconds of each card, and of its way in and out
constexpr float STAR = 1.05f;  // when the star opens: the last chord of Audio::makeSting
const vec3 BACK{.030f, .052f, .056f}, YEARC[4] = {{.42f, .78f, .74f}, {.70f, .48f, .92f}, {.93f, .60f, .25f}, {.47f, .78f, .40f}};
const Era LINE[4] = {E57, E77, E89, E40};
float outBack(float t) { t = sat(t) - 1; return 1 + 2.4f * t * t * t + 1.4f * t * t; }
float outCubic(float t) { t = 1 - sat(t); return 1 - t * t * t; }
// Sunbeams behind everything, as on a sign of the fifties. They turn so slowly that nothing seems to blink.
void beams(Draw2D& d, float x, float y, float time, float a) {
    for (int i = 0; i < 14; i++) { const float t = i * 2 * PI / 14 + time * .035f, h = PI / 14 * .55f, r = 1500; d.tri({x, y}, {x + r * std::cos(t - h), y + r * std::sin(t - h)}, {x + r * std::cos(t + h), y + r * std::sin(t + h)}, TEAL, a, a * .15f, a * .15f); }
}
// An atomic star: four long points and four short ones.
void star(Draw2D& d, vec2 c, float r, float turn, vec3 col) {
    for (int i = 0; i < 4; i++) { const float t = turn + i * PI / 4, L = i % 2 ? r * .52f : r * (i ? .80f : 1), w = r * (i % 2 ? .085f : .115f); const vec2 u{std::sin(t), -std::cos(t)}, n{-u.y, u.x}; d.poly({c + u * L, c + n * w, c - u * L, c - n * w}, col); }
    d.disc(c.x, c.y, r * .20f, col);
}
// The mark: a J drawn in one stroke, that leaves the ground and opens into a star, with something in orbit around it.
void mark(Draw2D& d, float x, float y, float t) {
    const float k = outBack(t / .55f), R = 172 * k; if (k <= 0) return;
    const float turn = -.42f, ca = std::cos(turn), sa = std::sin(turn), open = outCubic((t - .35f) / .7f); const auto orbit = [&](float a) { const float ex = 268 * std::cos(a), ey = 74 * std::sin(a); return vec2{x + (ex * ca - ey * sa) * k, y + (ex * sa + ey * ca) * k}; };
    const auto path = [&](bool front) { constexpr int M = 48; std::vector<vec2> p; for (int i = 0; i <= M && (front ? i : i + M) <= open * 2 * M; i++) p.push_back(orbit((front ? 0 : PI) + PI * i / M)); d.stroke(p, 6, GOLD); };
    const float at = t * 1.5f + .6f; const vec2 ball = orbit(at); const bool behind = std::sin(at) < 0; const auto moon = [&] { if (t > .5f) d.disc(ball.x, ball.y, 17 * outBack((t - .5f) / .4f), EN_RED * 1.25f); };
    path(false); if (behind) moon();
    d.disc(x, y, R + 15 * k, CR); d.disc(x, y, R, EN_TEAL); d.disc(x, y, R - 13 * k, CR * .8f, 1, 1 - 3 / std::max(20.f, R - 13 * k));
    // The J, from the tip of the hook to the foot of the star
    const float w = 44, r = 54, sx = x + 30, top = y - 30, foot = y + 52, len = PI * r * .92f, all = len + foot - top, go = all * sat((t - .30f) / .68f);
    const auto P = [&](float s) { if (s > len) return vec2{sx, foot - (s - len)}; const float a = PI * .92f * (1 - s / len); return vec2{sx - r + r * std::cos(a), foot + r * std::sin(a)}; };
    if (go > 0) { std::vector<vec2> p; for (int i = 0; i <= 48; i++) p.push_back(P(go * i / 48)); d.stroke(p, w, CR); d.disc(p[0].x, p[0].y, w / 2, CR); d.disc(p.back().x, p.back().y, w / 2, CR); }
    if (t > STAR - .05f) { const float g = outBack((t - STAR + .05f) / .45f); star(d, {sx, top - 40}, 78 * g, (1 - g) * .8f, EN_TEAL); star(d, {sx, top - 40}, 65 * g, (1 - g) * .8f, GOLD); }
    path(true); if (!behind) moon();
}
void spaced(Draw2D& d, float x, float y, float size, const std::string& s, vec3 c, float gap) {
    float w = -gap; for (char q : s) w += textWidth(fontDisp(), std::string(1, q).c_str(), size) + gap; x -= w / 2;
    for (char q : s) { const std::string g(1, q); d.text(x, y, size, g, c, 0, 1, true); x += textWidth(fontDisp(), g.c_str(), size) + gap; }
}
// A sign for "careful with the light": a bolt inside a triangle with round corners.
void hazard(Draw2D& d, float x, float y, float s) {
    const vec2 A{x, y - s * .86f}, B{x + s, y + s * .80f}, C{x - s, y + s * .80f}; const vec2 P[3] = {A, B, C}; const float w = s * .34f;
    d.tri(A, B, C, GOLD); for (int i = 0; i < 3; i++) { const vec2 p = P[i], q = P[(i + 1) % 3]; d.band(p.x, p.y, q.x, q.y, w, GOLD); d.disc(p.x, p.y, w / 2, GOLD); }
    const auto at = [&](float u, float v) { return vec2{x + u * s, y + v * s}; }; d.poly({at(.16f, -.52f), at(-.28f, .20f), at(-.04f, .20f), at(.06f, .02f)}, BACK); d.poly({at(-.04f, .20f), at(-.14f, .78f), at(.30f, .02f), at(.06f, .02f)}, BACK);
}
void headphones(Draw2D& d, float x, float y, float t) {
    const float r = 118; d.arc(x, y, r, PI, 2 * PI, 22, CR); d.arc(x, y - 4, r - 24, PI * 1.12f, PI * 1.88f, 12, EN_TEAL * 1.35f);
    for (float s : {-1.f, 1.f}) { const float X = x + s * r; d.band(X, y - 2, X, y + 34, 22, CR); d.capsule(X - s * 6, y + 44, X - s * 6, y + 104, 62, CR); d.capsule(X - s * 34, y + 34, X - s * 34, y + 114, 30, GOLD);
        for (int i = 0; i < 3; i++) { const float a = .30f + .60f * sat(std::sin(t * 2.2f - i * .9f)), m = s > 0 ? 0 : PI, R = 70 + i * 34.f; d.arc(X, y + 74, R, m - .52f, m + .52f, 9, GOLD, a * sat(t * 2 - i * .5f)); } }
}
}  // namespace

void Game::introStart() { introCard = 1; introT = introWait = 0; introAll = introSang = false; loadPct = 0; goTo = GO_MENU; setMode(G_LOADING); }
// all: straight to the menu. Otherwise, only this card goes away, sooner but not suddenly.
void Game::introSkip(bool all) { if (!introOn()) return; introAll |= all; introT = std::max(introT, OPEN[introCard] - FADE); if (introCard == 1) A.stingOff(); }
void Game::introKey(int k) {  // volume keys, print screen and the ones that only go with others are not an answer
    if (k >= SDL_SCANCODE_F1 && k <= SDL_SCANCODE_PAUSE) return; if (k >= SDL_SCANCODE_LCTRL || k == SDL_SCANCODE_CAPSLOCK || k == SDL_SCANCODE_MUTE || k == SDL_SCANCODE_VOLUMEUP || k == SDL_SCANCODE_VOLUMEDOWN) return; introSkip(k == SDL_SCANCODE_ESCAPE);
}
void Game::introStep(float d) {
    if (!introOn()) return; if (introCard == 1 && !introSang) { if (!A.sting() && (introWait += d) < 1.5f) return; introSang = true; }  // the picture waits for the music, which is made while the window opens
    if ((introT += d) < OPEN[introCard]) return; introT = 0; introCard = introAll || introCard == 3 ? 0 : introCard + 1; if (!introCard) menuIn = 1;
}
void Game::drawIntro() {
    Draw2D& d = hud; const float vw = R.viewW(), x = vw / 2, t = introT; d.v.clear();
    if (introCard == 1) {
        beams(d, x, 430, time, .13f * sat(t * 1.5f)); mark(d, x, 430, t); const float n = outCubic((t - STAR) / .5f);
        if (n > 0) { d.alpha = n; spaced(d, x, 726 + 26 * (1 - n), 92, "JOSEA4848", CR, 9); const std::string s = tr("apresenta"); const float w = textWidth(fontUi(), s.c_str(), 36) / 2 + 28, L = 150 * n; d.rect(x - w - L, 875, x - w, 879, GOLD); d.rect(x + w, 875, x + w + L, 879, GOLD); d.text(x, 852, 36, s, GOLD, 1); d.alpha = 1; }
    } else if (introCard) {
        const bool warn = introCard == 2; if (warn) hazard(d, x, 290, 118); else headphones(d, x, 350, t); float y = warn ? 480 : 620; if (warn) d.text(x, y, 72, "AVISO DE FOTOSSENSIBILIDADE", GOLD, 1, 1, true), y += 130;
        const float size = warn ? 38 : 50; const auto say = [&](const char* p) { for (auto& l : wrapText(fontUi(), p, size, std::min(1340.f, vw - 120))) { d.text(x, y, size, l, CR, 1); y += size * 1.42f; } y += 26; };
        if (warn) say("Uma porcentagem muito pequena de pessoas pode ter convulsões quando exposta a certas imagens, como luzes piscantes e padrões visuais que aparecem em jogos."), say("Se você ou alguém da sua família tem histórico de epilepsia, consulte um médico antes de jogar. Pare imediatamente se sentir tontura, visão alterada ou desorientação."); else say("Para uma melhor experiência, use fones de ouvido.");
    }
    const float in = std::min(1.f, t / FADE), out = sat((OPEN[introCard] - t) / FADE); d.rect(0, 0, vw, 1080, BACK, 1 - std::min(in, out)); if (introCard > 1 || t > 1.6f) d.text(vw - 40, 1030, 24, hintText("[ENTER] avançar · [ESC] pular"), CR, 2, .5f * std::min(sat(introCard > 1 ? 1.f : (t - 1.6f) * 2), introCard == 3 || introAll ? out : 1.f));
}
void Game::drawLoading() {
    Draw2D& d = hud; const float vw = R.viewW(), x = vw / 2, W = 960, y = 640; d.v.clear(); beams(d, x, 420, time, .13f); d.text(x, 318, 150, "CRONOLATA", CR, 1, 1, true);
    loadShow = loadPct < loadShow ? loadPct : damp(loadShow, loadPct, 9, dt); d.band(x - W / 2, y, x + W / 2, y, 6, CR * .22f); d.band(x - W / 2, y, x - W / 2 + W * loadShow, y, 6, GOLD);
    for (int i = 0; i < 4; i++) { const float X = x - W / 2 + W * i / 3, on = smooth(i / 3.f - .06f, i / 3.f, loadShow); d.disc(X, y, 21, mix(CR * .22f, CR, on)); d.disc(X, y, 15, mix(BACK, YEARC[i], on)); d.text(X, y + 42, 44, num(ERA_YEAR[LINE[i]]), mix(CR * .42f, YEARC[i], on), 1, 1, true); }
    d.text(x, 800, 32, loadMsg.empty() ? "Aquecendo as válvulas" : loadMsg, CR, 1, .8f);
}
