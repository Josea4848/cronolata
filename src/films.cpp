// Audio tapes, films and the Tin's archive, where everything already found can be read again.
#include "archive.hpp"
#include "panel.hpp"
#include "speech.hpp"
#include "toys.hpp"
using namespace panel;

// ---- Tapes ----
void Game::playTape(int id, bool here) {
    s.tapes |= 1 << id; save(); quiet(); A.play(S_LEVER, .5f, 1.6f); A.play(S_HISS, .35f); say("", trf("Fita: {}", {TAPES[id].title}), 1.6f); for (const TapeLine& l : TAPES[id].l) if (l.text) say(l.who, l.text); tapeOn = id; tapeN = (int)lines.size(); tapeHere = here; ear = {};
}
// A recorder stays where it is: walking away, its voice gets weaker, comes from one side and, behind a wall, loses the treble. The Tin goes along with the player, so its tapes do not change.
void Game::listen(float d) {
    Ear want; if (tapeOn >= 0 && tapeHere) {
        const vec3 p = TAPE_AT[tapeOn].p + vec3{0, .12f, 0}, q = p - eye(); const float r = length(q), flat = std::max(length(vec2{q.x, q.z}), 1e-3f); float open = 0;
        for (int k = -2; k <= 2; k++) {  // five rays side by side: past a door frame the wall covers them little by little
            const vec3 t = p + vec3{-q.z, 0, q.x} / flat * (k * .45f) - eye(); const float l = length(t); bool free = true; for (auto& b : er[s.era].w.walls) if (const float h = rayBox(eye(), t / l, b); h >= 0 && h < l - .3f) { free = false; break; } open += free * .2f;
        }
        want.gain = 1 / (1 + std::pow(std::max(0.f, r - 1.6f) / 4, 1.5f)) * sat((28 - r) / 10) * mixf(.55f, 1, open); want.pan = (q.x * std::cos(s.yaw) + q.z * std::sin(s.yaw)) / flat * .8f * sat((r - .5f) / 1.5f); want.clear = mixf(.28f, 1, open);
    }
    if (tapeOn < 0 || !tapeHere) ear = want; else ear = {damp(ear.gain, want.gain, 5, d), damp(ear.pan, want.pan, 9, d), damp(ear.clear, want.clear, 4, d)}; A.place(ear.gain, ear.pan, ear.clear);
}

// ---- Films ----
// A shot: camera from a to b, looking from la to lb. The films are shot inside the era's own scenery.
enum ShotKind { SH_CENA, SH_CARTAZ, SH_ALAVANCA, SH_CLARAO, SH_NADA };
struct Shot { int kind; vec3 a, b, la, lb; float fov, dur; const char *who, *text; int n = 0; };  // n: lever that moves, or seconds on the robot's clock
struct Film { const char* title; int era, look; std::vector<Shot> s; };
static int hms(int h, int m, int sec) { return h * 3600 + m * 60 + sec; }
static const Film FILMS[FM_CHEGADA + 1] = {
    {"Cinejornal Aurora nº 1 (1957)", E57, 1, {
        {SH_CARTAZ, {}, {}, {}, {}, 1, 3.6f, "CINEJORNAL AURORA", "Nº 1 · maio de 1957"},
        {SH_CENA, {-4.6f, 1.7f, 25.5f}, {-2.6f, 2.0f, 21.5f}, {2, 3.6f, 6}, {1, 4.0f, 6}, 1.0f, 6.5f, "LOCUTOR", "Alto da serra, maio de 1957. Onde ontem só havia neblina, ergue-se hoje a Estação Aurora."},
        {SH_CENA, {-1.6f, 1.75f, 5.1f}, {.4f, 1.8f, 4.4f}, {3.6f, 1.3f, 1.6f}, {3.5f, 1.2f, 1.6f}, .80f, 6.5f, "LOCUTOR", "No saguão, um autômato recebe as visitas, serve café e recolhe o lixo. Não necessariamente nessa ordem."},
        {SH_CENA, {-11.4f, 1.6f, -7.6f}, {-12.6f, 1.65f, -8.6f}, {-15.6f, 1.3f, -12.4f}, {-15.6f, 1.2f, -12.4f}, .85f, 7.0f, "LOCUTOR", "A doutora Iris Vaughn cuida do cristal que cresce no tanque e, perguntada sobre o seu trabalho, respondeu: \"Eu espero.\""},
        {SH_CENA, {-3.6f, 1.5f, -5.2f}, {-2.2f, 1.7f, -6.4f}, {0, 2.4f, -12.2f}, {0, 3.0f, -12.2f}, 1.05f, 6.5f, "LOCUTOR", "E eis o Cronotron! Três anéis de aço e doze milhões em dinheiro público! E para que serve? O doutor Fairfax garante que logo se saberá."},
        {SH_CENA, {9.0f, 1.6f, -9.2f}, {8.1f, 1.6f, -9.6f}, {6.4f, 1.7f, -9.9f}, {6.4f, 1.8f, -9.9f}, .70f, 7.0f, "LOCUTOR", "É pelo pêndulo da diretoria, herança do avô, que o próprio diretor acerta todos os relógios da casa. Precisão é coisa de família."},
        {SH_CENA, {2.4f, 1.6f, -6.9f}, {2.9f, 1.55f, -7.2f}, {4.4f, 1.2f, -7.0f}, {4.4f, 1.25f, -7.0f}, .75f, 6.0f, "LOCUTOR", "As plantas da máquina são da própria doutora, que preferiu desenhá-la vista pelos fundos. Segundo ela, é de lá que se enxerga melhor."},
        {SH_CARTAZ, {}, {}, {}, {}, 1, 3.4f, "FIM", "Aurora: o amanhã, com hora marcada"}}},
    {"Filme de treinamento nº 3 (1957)", E77, 1, {
        {SH_CARTAZ, {}, {}, {}, {}, 1, 3.6f, "TREINAMENTO Nº 3", "A partida"},
        {SH_CARTAZ, {}, {}, {}, {}, 1, 4.4f, "ANTES DE COMEÇAR", "Lave as mãos. Tire o relógio do pulso."},
        {SH_ALAVANCA, {}, {}, {}, {}, 1, 5.4f, "LOCUTOR", "O operador levanta a primeira alavanca e espera o ronco. O ronco é normal.", 0},
        {SH_ALAVANCA, {}, {}, {}, {}, 1, 5.8f, "LOCUTOR", "Agora, a segunda. Acende-se a lâmpada verde, sinal de que a ordem foi enviada. O operador, contente, não pergunta mais nada.", 1},
        {SH_ALAVANCA, {}, {}, {}, {}, 1, 6.6f, "LOCUTOR", "E a última. Os anéis já deixaram o repouso, um de cada vez. A partir de agora não convém olhar para o núcleo.", 2},
        {SH_CARTAZ, {}, {}, {}, {}, 1, 4.4f, "E PARA DESLIGAR?", "Consulte o manual. A verba deste filme acabou aqui."},
        {SH_CARTAZ, {}, {}, {}, {}, 1, 2.8f, "FIM", "A Estação Aurora agradece a atenção"}}},
    {"Memória do V.A.L.D.I.R., 16/05/1977", E77, 2, {
        {SH_CENA, {3.0f, 1.25f, 1.4f}, {2.6f, 1.25f, .6f}, {0, 1.6f, -3.9f}, {0, 1.6f, -3.9f}, .95f, 6.0f, "V.A.L.D.I.R.", "16 de maio de 1977. A festa era lá dentro. Eu fiquei na porta, recebendo quem não vinha.", hms(23, 17, 20)},
        {SH_CENA, {2.6f, 1.25f, 3.2f}, {2.6f, 1.25f, 3.2f}, {-2, 1.4f, 5.8f}, {1.2f, 1.4f, 6.4f}, .95f, 5.6f, "V.A.L.D.I.R.", "O Dr. Fairfax saiu para tomar um ar. Esqueceu o chapéu.", hms(23, 18, 5)},
        {SH_CENA, {-7.2f, 1.25f, -1.8f}, {-9.6f, 1.25f, -2.4f}, {-12, 1.4f, -4}, {-12, 1.3f, -4}, .90f, 6.0f, "V.A.L.D.I.R.", "A Dra. Iris desceu. Pediu que eu não fosse atrás. Eu obedeci. Ainda penso nisso.", hms(23, 36, 40)},
        {SH_CENA, {1.6f, 1.25f, 1.2f}, {1.2f, 1.25f, 2.2f}, {0, 1.5f, 6}, {.4f, 1.5f, 12}, .95f, 5.6f, "V.A.L.D.I.R.", "O Ted passou com a lata. Disse que voltava antes de sair.", hms(23, 45, 10)},
        {SH_CENA, {-1.6f, 1.35f, 1.0f}, {-2.2f, 1.45f, .2f}, {-3.4f, 3.3f, -3.85f}, {-3.4f, 3.35f, -3.85f}, .42f, 6.6f, "V.A.L.D.I.R.", "Fiquei olhando o relógio da parede. Nós dois nunca concordamos.", hms(23, 48, 30)},
        {SH_CLARAO, {-2.2f, 1.45f, .2f}, {-2.2f, 1.45f, .2f}, {-3.4f, 3.35f, -3.85f}, {-3.4f, 3.35f, -3.85f}, .42f, 4.4f, "", ""},
        {SH_NADA, {}, {}, {}, {}, 1, 5.6f, "V.A.L.D.I.R.", "Depois disso, silêncio. Nem a hora eu consegui registrar. Continuei gravando, por via das dúvidas."}}},
    {"", EFIM, 0, {{SH_CENA, {}, {}, {}, {}, 1, 25, "", ""}}}, {"", E89, 0, {{SH_CENA, {}, {}, {}, {}, 1, ARRIVE_END, "", ""}}},
};
// The way out: a single shot, from the spinning rings to the top of the road. The camera walks backwards through the blast door, the turnstiles and the
// entrance. After the last point it still drifts back slowly, behind the credits.
static const struct { float t; vec3 p, l; } SAIDA[] = {
    {0, {0, 1.95f, -6.7f}, {0, 3.1f, -12.2f}}, {4, {0, 1.80f, -4.6f}, {0, 2.7f, -12.2f}}, {7.5f, {0, 1.70f, -.9f}, {.6f, 1.9f, -9}}, {11.5f, {-.5f, 1.65f, 3.4f}, {2.7f, 1.35f, .4f}}, {14, {0, 1.70f, 6.2f}, {1.3f, 1.7f, 0}},
    {17, {0, 2.0f, 11.5f}, {.2f, 2.9f, 5}}, {20.5f, {.2f, 5.2f, 23.5f}, {0, 2.9f, 6}}, {25, {.4f, 10.5f, 36}, {0, 2.2f, 5}}};
Camera Game::exitCam(float t) {
    const int N = (int)std::size(SAIDA); const vec3 drift{.02f, .55f, 1.3f}; Camera c; c.fov = .98f; vec3 look; const float T = SAIDA[N - 1].t;
    if (t >= T) { c.pos = SAIDA[N - 1].p + drift * (9 * (1 - std::exp(-(t - T) / 9))); look = SAIDA[N - 1].l; } else {
        int i = 0; while (i < N - 2 && t >= SAIDA[i + 1].t) i++; const float d = SAIDA[i + 1].t - SAIDA[i].t, u = std::max(0.f, (t - SAIDA[i].t) / d), a = u * u * (3 - 2 * u), h0 = u * (1 - u) * (1 - u) * d, h1 = u * u * (u - 1) * d;
        const auto vel = [&](int k, bool pos) { if (k == 0) return vec3{0, 0, 0}; if (k == N - 1) return pos ? drift : vec3{0, 0, 0}; const auto &p = SAIDA[k - 1], &q = SAIDA[k + 1]; return ((pos ? q.p : q.l) - (pos ? p.p : p.l)) / (q.t - p.t); };
        c.pos = mix(SAIDA[i].p, SAIDA[i + 1].p, a) + vel(i, true) * h0 + vel(i + 1, true) * h1; look = mix(SAIDA[i].l, SAIDA[i + 1].l, a) + vel(i, false) * h0 + vel(i + 1, false) * h1; }
    c.dir = normalize(look - c.pos); return c;
}
// What time the wall clocks show in the current shot. The robot's is right; the ones in the building run five minutes late.
float Game::filmClock() const { if (film != FM_VALDIR) return -1; const Shot& q = FILMS[film].s[shot]; return q.n ? (q.n + shotT) / 60 - 5 : 23 * 60 + 47; }
int Game::filmEra() const { return film < 0 ? s.era : FILMS[film].era; }
int Game::song() const { const int e = mode == G_FILM ? filmEra() : s.era; return mode == G_MENU ? M_MENU : recording() ? M_NONE_ : mode == G_CREDITS || e == EFIM ? M_END : e == E57 ? M_57 : e == E77 ? M_77 : e == E89 ? M_89 : M_40; }
int Game::filmReel() const { return FILMS[film].look == 2 ? 3 : 2; }  // the videos hiss, the films crackle
void Game::filmVoice() { const Film& f = FILMS[film]; const Shot& q = f.s[shot]; filmV = filmL = 0; if (q.kind == SH_CARTAZ || !*q.text) return; std::string en; { const InTongue english(LG_EN); en = tr(q.text); } const auto k = speech::pieces(en); if (k.empty()) noVoice(en); filmV = filmL = A.speak(k); if (const float t = k.empty() ? 0 : speech::talk(k[0]); t > 0) { filmV = t; filmL -= speech::JOIN; } else if (filmL > 0) filmL += .9f; }
// A shot waits for whoever is speaking in it.
float Game::shotDur() const { return std::max(FILMS[film].s[std::min(shot, (int)FILMS[film].s.size() - 1)].dur, filmL); }
void Game::startFilm(int id) {
    if (id >= FM_N) { quiet(); film = id; shot = 0; shotT = 0; filmTip = 4; raised = false; setMode(G_FILM); R.resetTAA = true; if (id == FM_CHEGADA) arriveStart(); return; }
    s.films |= 1 << id; save(); quiet(); film = id; shot = 0; shotT = 0; filmTip = 3; raised = false; ensure(filmEra()); setMode(G_FILM); R.resetTAA = true; A.play(S_LEVER, .6f, 1.4f); if (FILMS[id].look == 2) A.play(S_CHANNEL, .7f); else A.play(S_CLICK, .6f); filmVoice();
}
void Game::endFilm() {
    if (film == FM_SAIDA) { if (shotT < FILMS[film].s[0].dur) R.resetTAA = true; shotT = FILMS[film].s[0].dur; credT = 0; setMode(G_CREDITS); return; }  // the credits roll over the last view
    if (film == FM_CHEGADA) { arriveEnd(); return; }
    film = -1; R.resetTAA = true; A.hush({S_VOICE, S_BOOM, S_STATIC, S_LEVER, S_CHANNEL}); A.play(S_CLICK, .6f, .8f); setMode(G_PLAY);  // the sound ends with the picture
}
bool Game::filmLeave(SDL_Scancode k) const { return k == SDL_SCANCODE_ESCAPE || k == SDL_SCANCODE_BACKSPACE; }  // only these close it: one click too many when opening the film does not end it
void Game::filmStep(float d) {
    if (film < 0) { setMode(G_PLAY); return; } const Film& f = FILMS[film]; const float was = shotT; shotT += d; filmTip = std::max(0.f, filmTip - d); if (film == FM_CHEGADA) { if (shotT >= ARRIVE_END) endFilm(); else arriveStep(was, d); return; } if ((filmHum -= d) < 0 && f.look == 1) { filmHum = .11f; A.play(S_KEY, .05f, .55f); } const Shot& q = f.s[shot]; if (q.kind == SH_ALAVANCA && was < 1.6f && shotT >= 1.6f) A.play(S_LEVER, .7f); if (q.kind == SH_CLARAO && was < .35f && shotT >= .35f) { A.play(S_BOOM); A.play(S_STATIC, .8f); }
    if (shotT < shotDur()) return; if (++shot >= (int)f.s.size()) { endFilm(); return; } shotT = 0; R.resetTAA = true; filmVoice();
}
Camera Game::filmCam() const {
    Camera c; if (film < 0) return c; if (film == FM_SAIDA) return exitCam(shotT); if (film == FM_CHEGADA) return arriveCam(shotT); const Shot& q = FILMS[film].s[std::min(shot, (int)FILMS[film].s.size() - 1)]; const float t = sat(shotT / shotDur()), k = t * t * (3 - 2 * t); if (q.kind == SH_CENA || q.kind == SH_CLARAO) { c.pos = mix(q.a, q.b, k); c.dir = normalize(mix(q.la, q.lb, k) - c.pos); c.fov = q.fov; } else { c.pos = {0, 40, 60}; c.dir = {0, 1, .001f}; }
    if (FILMS[film].look == 1) c.pos.y += .0016f * std::sin(time * 31) + .001f * std::sin(time * 53); return c;  // the film weaves in the projector gate
}
void Game::filmFx(FrameFx& fx) const {
    if (film < 0) return; if (film == FM_SAIDA) { fx.fadeCol = {0, 0, 0}; fx.fade = 1 - smooth(.2f, 1.5f, shotT); return; } if (film == FM_CHEGADA) { fx.fadeCol = {0, 0, 0}; fx.fade = std::max(1 - smooth(.1f, 1.1f, shotT), smooth(ARRIVE_DARK - .55f, ARRIVE_DARK, shotT)); return; } const Shot& q = FILMS[film].s[shot]; fx.film = FILMS[film].look; fx.filter = 0; fx.fine = 1; fx.warp = fx.tape = fx.roll = fx.sync = 0; const float in = 1 - sat(shotT * (fx.film == 1 ? 3.f : 7.f)), out = sat((shotT - shotDur() + .28f) * 4); fx.fadeCol = {0, 0, 0}; fx.fade = std::max(in, out) * (q.kind == SH_CLARAO || q.kind == SH_NADA ? 0 : 1); fx.stat = fx.film == 2 ? .05f : 0;
    if (q.kind == SH_CLARAO) { fx.fadeCol = {.90f, 1, .93f}; fx.fade = sat((shotT - .35f) * 9); } if (q.kind == SH_NADA || q.kind == SH_CARTAZ || q.kind == SH_ALAVANCA) { fx.fadeCol = {.012f, .016f, .015f}; fx.fade = 1; }
}
// Lever desk in the training film: k is the one going up now; those of earlier shots are already up.
static void leverBoard(Draw2D& d, float cx, const Film& f, int shot, float t, float amb) {
    const WorldText world;
    d.rect(cx - 560, 190, cx + 560, 800, vec3{.20f, .20f, .19f} * amb); d.frame(cx - 560, 190, cx + 560, 800, 8, vec3{.62f, .61f, .57f} * amb); for (int k = 0; k < 3; k++) {
        const float x = cx + (k - 1) * 330.f; float up = 0; for (int i = 0; i <= shot; i++) if (f.s[i].kind == SH_ALAVANCA && f.s[i].n == k) up = i < shot ? 1.f : sat((t - .9f) / .8f); up = up * up * (3 - 2 * up); d.rect(x - 92, 240, x + 92, 760, vec3{.30f, .30f, .28f} * amb); d.rect(x - 13, 360, x + 13, 660, vec3{.05f, .05f, .05f} * amb);
        d.dot(x, 300, 26, vec3{.10f, .10f, .10f} * amb); d.dot(x, 300, 20, up > .98f ? vec3{1, 1, .95f} * amb : vec3{.24f, .24f, .22f} * amb); const float y = mixf(630, 390, up); d.line(x, 510, x, y, 22, vec3{.72f, .71f, .66f} * amb); d.dot(x, y, 38, vec3{.08f, .08f, .08f} * amb); d.dot(x, y, 33, vec3{.56f, .55f, .52f} * amb); d.dot(x - 10, y - 10, 9, vec3{.95f, .95f, .90f} * amb); d.rect(x - 86, 690, x + 86, 742, vec3{.90f, .88f, .80f} * amb); d.text(x, 688, 38, RINGN[k], vec3{.06f, .06f, .06f} * amb, 1, 1, true);
    }
}
void Game::drawFilm() {
    if (film < 0) return; Draw2D& d = hud; const float vw = 1080.f * W / H, cx = vw / 2; const Film& f = FILMS[film]; const Shot& q = f.s[shot]; const float on = sat(shotT * 4) * sat((shotDur() - shotT) * 4), amb = (f.look == 1 ? .90f + .10f * std::sin(std::floor(time * 18) * 2.3f) : 1.f) * on; const vec3 W0{.97f, .94f, .84f};
    if (film >= FM_N) { if (filmTip > 0) d.text(vw - 40, 1034, 22, joyOn ? joyLabel(SDL_GAMEPAD_BUTTON_EAST, gp) + tr(" pular") : "[ESC] pular", W0, 2, .55f * sat(filmTip * 2)); return; }
    if (f.look == 1) {  // projector gate: dark corners, scratches and dust over the title cards too
        if (q.kind == SH_CARTAZ) { const WorldText world; d.rect(cx - 620, 250, cx + 620, 830, vec3{.09f, .09f, .085f} * amb); d.frame(cx - 600, 270, cx + 600, 810, 5, W0 * amb * .8f); d.frame(cx - 584, 286, cx + 584, 794, 2, W0 * amb * .6f); d.text(cx, 416, 92, q.who, W0 * amb, 1, 1, true); d.rect(cx - 150, 562, cx + 150, 566, W0 * amb * .8f); auto w = wrapText(fontUi(), q.text, 46, 1080); float y = 606; for (auto& l : w) { d.text(cx, y, 46, l, W0 * amb, 1); y += 60; } }
        if (q.kind == SH_ALAVANCA) leverBoard(d, cx, f, shot, shotT, amb);
        const float tk = std::floor(time * 18); auto h = [&](float a) { return hash21((int)tk, (int)a); }; for (int i = 0; i < 2; i++) if (h(i + 3) > .5f) d.rect(h(i + 9) * vw, 0, h(i + 9) * vw + 2, 1080, W0, .16f); for (int i = 0; i < 3; i++) if (h(i + 20) > .55f) d.dot(h(i + 30) * vw, h(i + 40) * 1080, 2 + 5 * h(i + 50), {.02f, .02f, .02f});
        if (q.kind == SH_CARTAZ && shot == 0 && shotT < .5f) d.circle(cx, 540, 300, 6, W0);
    } else {
        const int sec = q.n + (int)shotT; char b[64]; snprintf(b, 64, "%02d:%02d:%02d", sec / 3600, sec / 60 % 60, sec % 60); if (!q.n) snprintf(b, 64, "--:--:--"); const vec3 g{.62f, 1, .90f}; const bool boom = q.kind == SH_CLARAO; const vec3 c = boom ? vec3{.03f, .10f, .08f} : g; const WorldText world; d.term = true; d.text(110, 84, 40, "OLHO 1", c, 0, 1); d.text(vw - 110, 84, 40, "16/05/1977", c, 2, 1); d.text(vw - 110, 132, 56, b, c, 2, 1); if (std::fmod(time, 1.f) < .6f) d.dot(92, 108, 9, boom ? c : vec3{1, .3f, .2f}); d.term = false;
        if (q.kind == SH_NADA) for (int i = 0; i < 160; i++) { const float u = hash21(i, (int)(time * 30)), v2 = hash21(i + 500, (int)(time * 30) + 7); d.rect(u * vw, v2 * 1080, u * vw + 30 * hash21(i, 3) + 4, v2 * 1080 + 3, g, .10f + .16f * hash21(i, 11)); } d.line(cx - 26, 540, cx - 8, 540, 2, c); d.line(cx + 8, 540, cx + 26, 540, 2, c); d.line(cx, 514, cx, 532, 2, c); d.line(cx, 548, cx, 566, 2, c);
    }
    if (q.kind != SH_CARTAZ && *q.text) { auto w = wrapText(fontUi(), q.text, 34, 1180); const float h = w.size() * 46.f; float y = 1008 - h, mw = 0; for (auto& l : w) mw = std::max(mw, textWidth(fontUi(), l.c_str(), 34)); d.rect(cx - mw / 2 - 28, y - 10, cx + mw / 2 + 28, y + h + 6, {.01f, .012f, .012f}, .62f * on); captionLines(d, w, cx, y, 34, 46, W0, on, filmV > 0 ? shotT / std::min(filmV, shotDur() - .6f) : 1); }
    if (q.kind == SH_CARTAZ && f.look == 1 && lang != WORLD_LANG) {  // the card is in English; the caption goes below it
        auto w = wrapText(fontUi(), tr(std::string(q.who)) + (*q.text ? ". " + tr(std::string(q.text)) : ""), 34, 1180); const float h = w.size() * 46.f; float y = 1008 - h, mw = 0; for (auto& l : w) mw = std::max(mw, textWidth(fontUi(), l.c_str(), 34)); d.rect(cx - mw / 2 - 28, y - 10, cx + mw / 2 + 28, y + h + 6, {.01f, .012f, .012f}, .62f * on); captionLines(d, w, cx, y, 34, 46, W0, on, 1); }
    if (filmTip > 0) d.text(vw - 40, 1034, 22, joyOn ? joyLabel(SDL_GAMEPAD_BUTTON_EAST, gp) + tr(" sair") : "[ESC] sair", W0, 2, .55f * sat(filmTip * 2));
}

// ---- The Tin's archive: papers, tapes and films already found ----
// The Tin shows one group at a time; the index of an entry goes through all of them, in this order.
std::vector<Game::Entry> Game::archive() const {
    std::vector<Entry> o; for (int g : {AR_MANUAL, AR_PAPER}) for (int i = 0; i < N_NOTES; i++) if (s.notes >> i & 1 && isManual(i) == (g == AR_MANUAL)) o.push_back({0, i, NOTES[i].title, g}); for (int i = 0; i < TP_N; i++) if (s.tapes >> i & 1) o.push_back({1, i, TAPES[i].title, AR_TAPE}); for (int i = 0; i < FM_N; i++) if (s.films >> i & 1) o.push_back({2, i, FILMS[i].title, AR_FILM}); return o;
}
Game::Shelf Game::shelf(const std::vector<Entry>& L) const {
    Shelf r; for (auto& q : L) r.count[q.group]++; if (L.empty()) return r; r.group = L[std::clamp(arq, 0, (int)L.size() - 1)].group; for (int g = 0; g < r.group; g++) r.first += r.count[g]; r.n = r.count[r.group]; r.from = r.first + std::clamp(arq - r.first - SHELF_ROWS / 2, 0, std::max(0, r.n - SHELF_ROWS)); return r;
}
void Game::openEntry(int i) { const auto L = archive(); if (i < 0 || i >= (int)L.size()) return; if (L[i].kind == 0) openNote(L[i].id); else if (L[i].kind == 1) { playTape(L[i].id); raised = false; A.play(S_LOWER, .5f); } else startFilm(L[i].id); }
