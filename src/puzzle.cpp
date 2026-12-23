// Puzzles ligados ao Cronotron: fusível, gaveteiro, borne do botão vermelho, vácuo, console e a parada.
#include "panel.hpp"
#include "archive.hpp"
#include "props.hpp"
using namespace panel;

// ---- Objetos do cenário ----
void Game::usePuzzle(const Interact& a) {
    switch (a.a) {
    case A_STATION: openStation(a.arg); break;
    case A_TAPE: playTape(a.arg); break;
    case A_FILM: startFilm(a.arg); break;
    case A_FUSEBOX:
        if (s.fuseIn) say("", "O fusível novo está firme no lugar."); else if (!s.fuse) say("", LOOKS[K_FUSIVEL77]);
        else if (s.fuse == 2) { s.fuse = 0; s.fuseIn = 1; A.play(S_LEVER); A.play(S_HUM, .5f); say("", "Encaixou. O vidro continua claro."); changed(); }
        else { const bool weak = s.fuse == 1; s.fuse = 0; A.play(S_SPARK); A.play(S_ERR, .4f); shake = std::max(shake, .3f); say("", weak ? "O de 5 amperes pisca uma vez e fica preto na sua mão." : "O de 30 amperes aguenta. Quem não aguenta é a fiação: cheiro de queimado na parede. Você arranca depressa, e ele vai para o lixo."); changed(); } break;
    case A_VALVE: s.valves ^= 1 << a.arg; A.play(S_RATCHET, .8f, .8f); A.play(S_HISS, .5f); save(); break;
    case A_SCRAM: pressButton(); break;
    default: break;
    }
}
void Game::puzzleItems(int e, std::vector<DynItem>& o) {
    const vec4 ag = er[e].w.look.age;
    if (e == E57 || e == E77 || e == EFIM) for (int k = 0; k < 3; k++) {  // três manômetros do vácuo e os volantes
        const bool ok = (s.valves >> k & 1) == (k == 2); const float want = e == E57 ? -1.75f : e == EFIM || ok || s.done ? -.42f + .02f * std::sin(time * 3 + k) : 1.28f + .05f * std::sin(time * 17 + k * 2) * std::sin(time * 5.3f), wh = e == E77 ? (s.valves >> k & 1) * 4.2f : 0;
        if (e == E77) { needle[k] = damp(needle[k], want, 1.6f, dt); wheelA[k] = damp(wheelA[k], wh, 5, dt); } const mat4 M = onWall({-5.85f, 1.42f, -14.0f - k * .9f}, {1, 0, 0});
        o.push_back({&part[P_NEEDLE], M * translate({0, 0, .083f}) * rotZ(-(e == E77 ? needle[k] : want)), ag, 1, false}); o.push_back({&part[P_HANDWHEEL], M * translate({0, -.54f, .17f}) * rotZ(-(e == E77 ? wheelA[k] : 0)), ag, 1, true});
    }
    if (lines.empty()) tapeOn = -1; for (int i = 0; i < TP_N; i++) if (TAPE_AT[i].era == e) for (int k = -1; k <= 1; k += 2) o.push_back({&part[P_REEL], translate(TAPE_AT[i].p) * rotY(TAPE_AT[i].yaw) * translate({k * .078f, .117f, -.035f}) * rotY(tapeOn == i ? -time * 2.6f : k * .7f + i), ag, 1, false});
    for (const FilmSpot& f : FILM_AT) if (f.era == e) for (int k = -1; k <= 1; k += 2) o.push_back({&part[P_REEL], translate(f.p) * rotY(f.yaw) * translate({-.117f, 1.37f, k * .20f}) * rotZ(PI / 2) * scale({2.05f, 1.2f, 2.05f}), ag, 1, true});
    if (e == E77 && !s.done) { const int on = annun(); for (int k = 0; k < 28; k++) if (on >> k & 1) o.push_back({&lampOf[k], mat4(), {.2f, 0, 0, 0}, .82f + .18f * std::sin(time * (3.1f + k % 5) + k), false}); }
}
// Uma plaquinha acesa por alarme, na frente do painel apagado (Props::annunciator).
void Game::makeLamps() {
    const mat4 M = onWall({5.85f, 3.08f, -12.7f}, {-1, 0, 0}); for (int k = 0; k < 28; k++) { Props b; const float u0 = (2 + k % 7 * 72) / 512.f, v0 = (4 + k / 7 * 126) / 512.f, u1 = u0 + 72 / 512.f, v1 = v0 + 124 / 512.f; b.push(M); b.mat({1, .92f, .78f}, M_DECAL, .4f, 0, .62f, 0); b.decal({-.70f + .70f * (u0 + u1), .37f - .35f * (v0 + v1), .1222f}, {0, 0, 1}, {0, 1, 0}, 1.40f * (u1 - u0), .70f * (v1 - v0), T_ANNUN, {u0, v0}, {u1, v1}); b.pop(); lampOf[k].upload(b); }
}
// Quais das 28 lâmpadas estão acesas em 1977. Onze estão ligadas em alguma coisa; as outras o Zeca pôs para completar a fileira.
int Game::annun() const {
    int m = 1 << 0 | 1 << 11 | 1 << 16 | 1 << 17 | 1 << 20 | 1 << 27; auto on = [&](int k, bool v) { if (v) m |= 1 << k; };
    on(1, !s.vacuum()); on(5, !s.shield); on(6, !s.coreOpen); on(12, s.cell != CELL_CORE); on(13, s.crystal != 2); on(18, !s.relay); on(22, s.alarm & 1); on(23, s.alarm & 1); on(24, s.alarm & 1); on(25, s.alarm & 2); on(26, s.alarm & 4); return m;
}
// O botão vermelho das mesas. Só faz alguma coisa se alguém ligou o fio dele em 1957.
void Game::pressButton() {
    A.play(S_CLICK); shake = std::max(shake, .12f); if (s.done) { say("", "Clique. Desta vez, silêncio."); return; }
    if (!s.relay) { A.play(S_KEY, .6f, .7f); say("", "Clique. Nada."); return; }
    if (s.relay != 3) { static const Sfx SND[6] = {S_BUZZ, S_BUBBLE, S_N, S_BELL, S_SPARK, S_WATER}; A.play(SND[s.relay - 1], .7f); say("", SCRAM[s.relay - 1]); return; }
    A.play(S_HEAVY); if (!s.ready()) { shake = .9f; A.play(S_HUM, .7f, .7f); say("", "Os anéis freiam, tremem como quem vai parar e escapam de novo."); return; }
    const bool ring = s.ring0 == RING_SOL[0] && s.ring1 == RING_SOL[1] && s.ring2 == RING_SOL[2], hour = s.clockM == ZERO_MIN, order = s.levers == LEVER_SOL; s.levers = 0; s.alarm = (ring ? 0 : 1) | (hour ? 0 : 2) | (order ? 0 : 4);
    if (!s.alarm) { s.rings = 1; s.done = 1; endT = 0; A.play(S_WIN); A.play(S_BOOM); A.play(S_WARP); raised = false; changed(); return; }
    shake = 1.6f; A.play(S_BOOM); A.play(S_BUZZ, .6f); say("", "Os anéis param. Um segundo inteiro. Depois um tranco, e tudo volta a girar. No console, as quatro alavancas sobem sozinhas."); changed();
}
void Game::turnKnob(int k, int d) { for (int j : {k, (k + 1) % 3}) s.ring(j) = (s.ring(j) + d + 12) % 12; A.play(S_RING, .5f); A.play(S_ROTATE, .4f); }  // cada botão arrasta também o anel seguinte
void Game::pullLever(int k) {
    if (!leverDown(s.levers, k)) { s.levers = s.levers * 10 + k + 1; A.play(S_LEVER, .8f); shake = std::max(shake, .2f); return; } int o = 0, p = 1; for (int v = s.levers; v; v /= 10) if (v % 10 != k + 1) { o += v % 10 * p; p *= 10; } s.levers = o; A.play(S_LEVER, .6f, 1.2f);
}

// ---- Painéis (832 x 624) ----
static void fuseIcon(Draw2D& d, float x, float y, int amp, bool on) {  // cartucho de vidro com pontas de latão
    if (on) d.rect(x - 100, y - 62, x + 100, y + 104, SEL); d.rect(x - 74, y - 24, x + 74, y + 24, {.70f, .82f, .80f}); d.rect(x - 74, y - 20, x + 74, y - 10, {.92f, .97f, .96f}); d.line(x - 50, y + 2, x + 50, y + 2, 2 + amp * .16f, {.55f, .55f, .52f}); for (int s = -1; s <= 1; s += 2) { d.rect(x + (s < 0 ? -86 : 46), y - 28, x + (s < 0 ? -46 : 86), y + 28, BR2); d.rect(x + (s < 0 ? -84 : 48), y - 24, x + (s < 0 ? -48 : 84), y + 14, BR); } d.text(x, y + 44, 40, num(amp) + " A", on ? IK : PAP, 1, 1, true);
}
bool Game::drawNewStation(int st, bool live) {
    Draw2D& d = d1; const int cur = live ? cursor : -1; const bool say = live && stMsgT > 0, bad = say && stMsg[0] == '!'; const std::string m = !say ? "" : bad ? stMsg.substr(1) : stMsg;
    if (st == ST_CONSOLE) { drawConsole(live); return true; }
    if (st == ST_DRAWERS) {
        board(d, {.27f, .37f, .31f}); if (live && tpage == 1) { d.rect(40, 36, 792, 480, PAP2); d.rect(48, 44, 784, 472, {.34f, .22f, .13f}); d.rect(48, 44, 784, 104, PAP); d.text(416, 50, 40, "FUSÍVEIS", IK, 1, 1, true); for (int i = 0; i < 3; i++) fuseIcon(d, 168 + i * 248.f, 262, FUSE_A[i], i == cur); }
        else for (int i = 0; i < DW_N; i++) {
            const float w = 188, h = 86, x = 40 + i % 4 * w, y = 40 + i / 4 * h; const bool on = i == cur, open = live && tpage == 2 && on; const vec3 c = i % 7 == 3 ? vec3{.60f, .22f, .13f} : i % 5 == 1 ? vec3{.36f, .50f, .47f} : vec3{.40f, .52f, .45f};
            d.rect(x + 2, y + 2, x + w - 2, y + h - 2, {.05f, .06f, .05f}); const float o = open ? 10.f : 0; d.rect(x + 5, y + 5 + o, x + w - 5, y + h - 5 + o * .4f, c * .75f); d.rect(x + 7, y + 7 + o, x + w - 7, y + h - 9 + o * .4f, c); if (on) d.frame(x + 3, y + 3 + o, x + w - 3, y + h - 3 + o * .4f, 4, SEL);
            d.rect(x + 14, y + 14 + o, x + w - 14, y + 46 + o, BR2); d.rect(x + 17, y + 17 + o, x + w - 17, y + 43 + o, PAP); float sz = 21; const float tw = textWidth(fontUi(), DRAWERS[i].name, sz); if (tw > w - 40) sz *= (w - 40) / tw; d.text(x + w / 2, y + 30 + o - sz * .70f, sz, DRAWERS[i].name, IK, 1); d.dot(x + w / 2, y + 62 + o, 9, BR2); d.dot(x + w / 2 - 1, y + 61 + o, 7, BR);
        }
        if (say) { auto w = wrapText(fontUi(), m, 25, 736); float y = w.size() < 2 ? 509.f : 493.f; d.rect(40, 486, 792, 570, bad ? EN_RED : PAP); for (auto& l : w) { d.text(416, y, 25, l, bad ? PAP : IK, 1); y += 34; } } if (live) d.text(416, 578, 21, hintText(tpage == 1 ? "[SETAS] escolher · [ENTER] pegar · [ESC] fechar a gaveta" : "[SETAS] escolher · [ENTER] abrir · [ESC] sair"), PAP, 1);
        return true;
    }
    if (st == ST_RELAY) {
        board(d, {.16f, .20f, .19f}); d.rect(250, 26, 582, 78, PAP2); d.rect(254, 30, 578, 74, PAP); d.text(416, 32, 32, "BASTIDOR 2", IK, 1, 1, true); static const vec3 C[6] = {{.94f, .78f, .16f}, {.05f, .05f, .05f}, {.14f, .52f, .24f}, {.14f, .30f, .66f}, {.90f, .89f, .84f}, {.78f, .13f, .09f}};
        d.rect(44, 196, 788, 304, {.30f, .17f, .10f}); d.rect(44, 196, 788, 202, {.42f, .25f, .15f}); auto X = [](int i) { return 96 + i * 128.f; };
        for (int i = 0; i < 6; i++) { const float x = X(i); d.line(x, 92 + 18 * std::sin(i * 2.f), x, 236, 15, C[i] * .55f + vec3{.02f, .02f, .02f}); d.line(x - 2, 92 + 18 * std::sin(i * 2.f), x - 2, 236, 9, C[i]); if (i == cur) d.dot(x, 250, 47, SEL); d.dot(x, 250, 38, C[i] * .7f); d.dot(x, 250, 33, C[i]); d.dot(x, 250, 20, BR2); d.dot(x - 1, 249, 17, BR); d.line(x - 11, 245, x + 11, 254, 4, BR2); }
        d.rect(330, 470, 502, 550, {.30f, .17f, .10f}); d.dot(416, 500, 24, BR2); d.dot(415, 499, 20, BR); d.text(416, 526, 21, "BOTÃO DAS MESAS", PAP, 1);  // a ponta que o Zeca deixou pronta
        const vec2 a{416, 500}; vec2 b = s.relay ? vec2{X(s.relay - 1), 252} : vec2{470, 420}, o = a; for (int k = 1; k <= 24; k++) { const float t = k / 24.f, sag = std::sin(t * PI); vec2 p{mixf(a.x, b.x, t) + (s.relay ? 0 : 26 * std::sin(t * 6)), mixf(a.y, b.y, t) + sag * (s.relay ? 46.f : 10.f)}; d.line(o.x, o.y, p.x, p.y, 9, {.38f, .06f, .04f}); d.line(o.x, o.y, p.x, p.y, 5, EN_RED); o = p; } d.dot(b.x, b.y, 7, BR);
        if (say) { const float w = textWidth(fontUi(), m.c_str(), 27) / 2 + 22; d.rect(416 - w, 330, 416 + w, 378, bad ? EN_RED : PAP); d.text(416, 335, 27, m, bad ? PAP : IK, 1); } if (live) d.text(416, 578, 21, hintText("[SETAS] escolher borne · [ENTER] ligar o fio · [ESC] sair"), PAP, 1); return true;
    }
    return false;
}
void Game::drawConsole(bool live) {
    Draw2D& d = d1; const int cur = live ? cursor : -1; board(d, {.17f, .13f, .115f}); const char* nm[3] = {"ALFA", "BETA", "GAMA"}; const float cx = 226, cy = 262;
    d.dot(cx, cy, 206, BR2); d.dot(cx, cy, 198, PAP); for (int h = 0; h < 60; h++) { const float a = h * PI / 30, r = h % 5 ? 191.f : 185.f; d.line(cx + std::sin(a) * r, cy - std::cos(a) * r, cx + std::sin(a) * 196, cy - std::cos(a) * 196, h % 5 ? 2 : 4, IK2); } for (int h = 0; h < 12; h++) { const float a = h * PI / 6; d.text(cx + std::sin(a) * 169, cy - std::cos(a) * 169 - 18, 25, num(h ? h : 12), IK, 1, 1, true); }
    for (int k = 0; k < 3; k++) { const float r = 58 + k * 43.f, a = s.ring(k) * PI / 6; const bool on = k == cur; d.circle(cx, cy, r, on ? 8 : 4, RINGC[k], on ? 1 : .75f, 72); const vec2 p{cx + std::sin(a) * r, cy - std::cos(a) * r}; d.dot(p.x, p.y, on ? 20 : 16, IK); d.dot(p.x, p.y, on ? 17 : 13, RINGC[k]); if (on) d.dot(p.x, p.y, 7, PAP); } d.dot(cx, cy, 20, BR2); d.dot(cx, cy, 15 + (live ? 2 * std::sin(time * 6) : 0), EN_RED);
    for (int k = 0; k < 3; k++) { const float x = 516 + k * 116.f, y = 112, a = s.ring(k) * PI / 6; if (k == cur) d.dot(x, y, 53, SEL); d.dot(x, y, 46, BR2); d.dot(x, y, 42, BAK); d.dot(x, y, 30, RINGC[k]); d.line(x, y, x + std::sin(a) * 38, y - std::cos(a) * 38, 7, PAP); d.text(x, y + 54, 24, nm[k], PAP, 1); }
    d.text(632, 208, 20, "HORA ZERO (oficial)", PAP, 1); if (cur == 3) d.rect(498, 234, 766, 324, SEL); d.rect(506, 242, 758, 316, BR2); const std::string t = "23" + num(s.clockM, 2); for (int i = 0; i < 4; i++) { const float x = 514 + i * 58.f + (i > 1 ? 16 : 0); d.rect(x, 248, x + 52, 310, BAK); d.text(x + 26, 242, 54, std::string(1, t[i]), PAP, 1, 1, true); d.rect(x, 277.5f, x + 52, 280.5f, {0, 0, 0}, .6f); } d.text(632, 250, 38, "h", PAP, 1);
    for (int k = 0; k < 4; k++) { const float x = 500 + k * 88.f; const bool dn = leverDown(s.levers, k), on = cur == 4 + k; if (on) d.rect(x - 38, 344, x + 38, 566, SEL); d.rect(x - 32, 350, x + 32, 560, {.24f, .19f, .16f}); d.dot(x, 370, 11, BR2); d.dot(x, 370, 8, {.30f, .95f, .40f}); d.dot(x - 2, 367, 3, {.85f, 1, .85f}); d.rect(x - 7, 392, x + 7, 526, BAK); const float y = dn ? 508.f : 408.f; d.line(x, 459, x, y, 11, BR); d.dot(x, y, 19, BR2); d.dot(x, y, 16, EN_RED); d.dot(x - 5, y - 5, 5, {1, .60f, .50f}); d.text(x, 531, 18, LEVER[k], PAP, 1); }
}

// ---- Teclas dos painéis novos ----
bool Game::newStationKey(SDL_Scancode k) {
    const bool up = k == SDL_SCANCODE_UP || k == SDL_SCANCODE_W, dn = k == SDL_SCANCODE_DOWN || k == SDL_SCANCODE_S, lf = k == SDL_SCANCODE_LEFT || k == SDL_SCANCODE_A, rt = k == SDL_SCANCODE_RIGHT || k == SDL_SCANCODE_D, ok = k == SDL_SCANCODE_RETURN || k == SDL_SCANCODE_KP_ENTER || k == SDL_SCANCODE_SPACE || k == SDL_SCANCODE_E;
    auto msg = [&](const std::string& m, float t = 3.4f) { stMsg = m; stMsgT = t; };
    if (station == ST_CONSOLE) {
        if (up) cursor = (cursor + 7) % 8; if (dn) cursor = (cursor + 1) % 8; if (up || dn) A.play(S_KEY, .7f); if (s.done) return true;
        if (lf || rt) { const int q = rt ? 1 : -1; if (cursor < 3) turnKnob(cursor, q); else if (cursor == 3) { s.clockM = (s.clockM + q + 60) % 60; A.play(S_DIAL, .7f); } else { cursor = 4 + (cursor - 4 + q + 4) % 4; A.play(S_KEY, .7f); } } if (ok) { if (cursor >= 4) pullLever(cursor - 4); else { cursor++; A.play(S_KEY); } } return true;
    }
    if (station == ST_RELAY) {
        const int o = cursor; if (lf || up) cursor = (cursor + 5) % 6; if (rt || dn) cursor = (cursor + 1) % 6; if (o != cursor) A.play(S_KEY, .7f); if (!ok) return true;
        if (s.relay == cursor + 1) { s.relay = 0; s.wire = 1; A.play(S_CLINK); msg("Solto"); } else if (!s.wire && !s.relay) { A.play(S_ERR, .7f); msg("!A ponta é curta demais. Não alcança."); return true; } else { s.relay = cursor + 1; s.wire = 0; A.play(S_CLINK); A.play(S_LEVER, .5f, 1.4f); msg("Emendado"); } changed(); return true;
    }
    if (station != ST_DRAWERS) return false;
    if (tpage == 1) { const int o = cursor; if (lf || up) cursor = (cursor + 2) % 3; if (rt || dn) cursor = (cursor + 1) % 3; if (o != cursor) A.play(S_KEY, .7f); if (ok) { s.fuse = cursor + 1; A.play(S_PICK); msg("Fusível de " + std::to_string(FUSE_A[cursor]) + " amperes"); notify("Fusível de " + std::to_string(FUSE_A[cursor]) + " A"); tpage = 0; cursor = DW_FUSE; changed(); } return true; }
    if (up) cursor = (cursor + DW_N - 4) % DW_N; if (dn) cursor = (cursor + 4) % DW_N; if (lf) cursor = cursor / 4 * 4 + (cursor + 3) % 4; if (rt) cursor = cursor / 4 * 4 + (cursor + 1) % 4; if (up || dn || lf || rt) { tpage = 0; A.play(S_KEY, .7f); } if (!ok) return true;
    const DrawerText& q = DRAWERS[cursor]; const bool old = s.era != E57; A.play(S_DRAWER); tpage = 2; if (!old && cursor == DW_FUSE) { tpage = 1; cursor = 0; stMsgT = 0; return true; }
    if (!old && cursor == DW_WIRE) { if (s.wire || s.relay) msg("Só o carretel. O fio está com você, ou onde você o deixou."); else { s.wire = 1; A.play(S_PICK); msg("Dois metros de fio vermelho, grosso. Era o fim do carretel."); notify("Pedaço de fio"); changed(); } return true; }
    if (old && cursor == DW_GUARDA && !s.cart40) { s.cart40 = 1; setMode(G_PLAY); insertCart(); notify("Cartucho temporal: 2240"); changed(); return true; }
    msg(old ? q.y77 : q.y57); return true;
}
