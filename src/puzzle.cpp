// Puzzles: fusível, gaveteiro, borne do botão vermelho, vácuo, requisição, cartão do V.A.L.D.I.R., relógios, console e a parada.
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
    case A_VALVE: s.valves ^= 1 << a.arg; A.play(S_RATCHET, .8f, .8f); A.play(S_HISS, .5f); if (a.arg == 2 && s.valves & 4 && s.junta != State::JUNTA_OK) { A.play(S_HISS, .9f, 1.3f); say("", "O ponteiro sobe um dedo, assobia por baixo e desiste."); } save(); break;
    case A_PUMP: usePump(a.arg); break;
    case A_PARCEL: if (s.junta == State::JUNTA_OK) { say("", "Outra junta. Esta pode ficar de reserva por mais vinte anos."); A.play(S_UI, .4f); break; } s.junta = pedMat(s.pedido) + 1; s.pedido += PED_PEGO; A.play(S_PICK); notify(MATERIAL[s.junta - 1]); say("", "No fundo do caixote, um bilhete: \"favor devolver a palha\"."); changed(); break;
    case A_VISTO: if (s.visto) { say("", "Continua uma pilha. As que você pegou não fizeram falta."); A.play(S_UI, .4f); break; } s.visto = 1; A.play(S_PAGE); notify("Requisições assinadas"); say("", "Requisições em branco, todas já assinadas pelo Dr. Ferraz. Ele assina a semana inteira na segunda, sem ler. Você leva algumas."); changed(); break;
    case A_SCRAM: pressButton(); break;
    default: break;
    }
}
// A junta entre os flanges de cada bomba, em 1977. Só a da C acabou, e só a J-14 serve nela.
void Game::usePump(int k) {
    if (k < 2) { say("", "Borracha de vinte anos, ainda firme. Esta envelheceu bem."); A.play(S_UI, .4f); return; } if (s.junta == State::JUNTA_OK) { say("", "A junta nova abraçou o cano."); A.play(S_UI, .4f); return; }
    if (!s.junta) { say("", "A borracha virou farelo. A plaqueta também não ajuda: a ferrugem chegou antes."); A.play(S_UI, .4f); return; }
    if (s.junta == State::JUNTA_C) { s.junta = State::JUNTA_OK; A.play(S_RATCHET); A.play(S_LEVER, .6f); say("", "Entrou justa. Seis parafusos, e nenhum sobrou."); changed(); return; }
    A.play(S_CLINK); A.play(S_ERR, .3f); say("", s.junta < State::JUNTA_C ? "Pequena. Dança entre os flanges, dá até para ver o outro lado." : "Grande. Sobra borracha para fora, e nenhum parafuso passa.");
}
// Resposta do almoxarifado em 1977 ao que foi pedido em 1957. Reclama de uma coisa por vez, como todo almoxarifado.
std::string Game::reply() const {
    const int p = s.pedido; if (!p) return "Nada consta."; const std::string h = trf("Pedido: {}. Entregar em: {}.\n", {MATERIAL[pedMat(p)], SETOR[pedSet(p)]});
    if (pedMat(p) == 4) return h + tr("Atendido em onze minutos, sem carimbo, sem visto e sem fila. Café não se discute."); if (pedMat(p) == 5) return h + tr("Atendido em 1957. Vieram todos presos uns nos outros. Ninguém conseguiu soltar um só, e a corrente hoje vai até a estufa.");
    switch (pedCar(p)) { case 0: return h + tr("Devolvido. Pedido sem carimbo é carta, e carta é com a Neide."); case 2: return h + tr("Incluído na fila dos urgentes. Posição atual: 212. O que não é urgente a gente entrega na hora, porque não tem fila."); case 3: return h + tr("Voltamos no dia seguinte, como mandava o carimbo. No dia seguinte o carimbo dizia a mesma coisa. Voltamos todo dia por três anos. Arquivado em 1960."); default: break; }
    if (!((p - 1) & PED_VISTO)) return h + tr("Aprovado por quem? Sem o visto do diretor, isto é só um papel com uma opinião.");
    switch (pedSet(p)) { case 0: return h + tr("Entregue em 1958. A recepção informa que serve muito bem de descanso de xícara."); case 1: return h + tr("1958: aguarda verba.\n1964: aguarda verba.\n1970: aguarda verba.\n1976: aguarda verba. O laboratório pergunta se pode ao menos aguardar sentado."); case 3: return h + tr("Entregue em 1958. O Dr. Ferraz mandou emoldurar e quis saber de que congresso era."); case 4: return h + tr("Entregue em 1958. O seu Jurandir plantou. Não pegou."); default: break; }
    return h + tr("Entregue em março de 1971. O almoxarifado se orgulha: catorze anos, e a previsão era de vinte.");
}
std::string Game::noteBody(int id) const {
    if (id == N_RESPOSTA) return reply(); if (id != N_VALDIR40 || !cardOk(s.prog)) return NOTES[id].body;
    const std::string did = s.prog == 0x66 ? "Reguei o carro." : s.wet() ? "Completei a água do tanque da doutora, até o risco. Entro por um buraco no entulho que é do meu tamanho. Fui eu que fiz." : trf("{} {}.", {taskDid(s.prog), ROOMS[s.prog & 15]});
    return trf("Dia 103.369 de espera. {} Conversei com as plantas. Continuo guardando a frase que preparei para quando a visita da lata verde voltar. Não vou estragar a surpresa.\nTemperatura agradável. Nenhum visitante. Amanhã eu tento de novo.", {did});
}

// ---- Relógios e rádio ----
// Que horas a parede marca, em minutos. Todos os relógios da casa seguem o pêndulo da diretoria, que atrasa cinco minutos.
float Game::clockMin(int e) const { if (e == E77) { const float f = mode == G_FILM ? filmClock() : -1; return f >= 0 ? f : 23 * 60 + 47; } return 9 * 60 + 15 + std::floor(s.time / 60); }
static std::string spokenEn(int m) {  // "nine hours and twenty minutes"
    static const char* const U[20] = {"zero", "one", "two", "three", "four", "five", "six", "seven", "eight", "nine", "ten", "eleven", "twelve", "thirteen", "fourteen", "fifteen", "sixteen", "seventeen", "eighteen", "nineteen"}; static const char* const T[6] = {"", "", "twenty", "thirty", "forty", "fifty"};
    auto n = [&](int v) { return v < 20 ? std::string(U[v]) : T[v / 10] + (v % 10 ? std::string("-") + U[v % 10] : ""); }; const int h = m / 60 % 24, q = m % 60; const std::string r = n(h) + (h == 1 ? " hour" : " hours"); return q ? r + " and " + n(q) + (q == 1 ? " minute" : " minutes") : r + " exactly";
}
static std::string spoken(int m) {  // "nove horas e vinte minutos"
    if (lang == LG_EN) return spokenEn(m);
    static const char* const U[20] = {"", "um", "dois", "três", "quatro", "cinco", "seis", "sete", "oito", "nove", "dez", "onze", "doze", "treze", "catorze", "quinze", "dezesseis", "dezessete", "dezoito", "dezenove"}; static const char* const T[6] = {"", "", "vinte", "trinta", "quarenta", "cinquenta"};
    auto n = [&](int v, bool fem) { std::string a = v < 20 ? "" : T[v / 10], b; const int u = v < 20 ? v : v % 10; b = fem && u == 1 ? "uma" : fem && u == 2 ? "duas" : U[u]; return a.empty() ? b : b.empty() ? a : a + " e " + b; };
    const int h = m / 60 % 24, q = m % 60; std::string r = h ? n(h, true) + (h == 1 ? " hora" : " horas") : "zero hora"; if (!q) return r + " em ponto"; return r + " e " + n(q, false) + (q == 1 ? " minuto" : " minutos");
}
// O rádio da recepção em 1957: a estação da casa, a Rádio Relógio, um jogo e o silêncio.
void Game::turnDial() {
    dial = (dial + 1) % 4; radioOn = dial == 1; quiet(); A.play(S_DIAL); A.play(S_STATIC, .6f);
    if (dial == 1) say("", "Rádio Aurora, 57 megaciclos."); else if (dial == 2) { say("RÁDIO RELÓGIO", "Tique, taque. Você sabia? O café entrou no Brasil escondido em um buquê de flores."); say("RÁDIO RELÓGIO", trf("Hora certa do Observatório Nacional: {}.", {spoken((int)clockMin(E57) + 5)})); A.play(S_OK, .3f, 1.4f); }
    else if (dial == 3) say("LOCUTOR ESPORTIVO", "Zero a zero, minha gente, e o goleiro já está lendo o jornal!"); else say("", "Rádio desligado.");
}
void Game::safeDials() { safe[0] = s.disco % 100; safe[1] = s.disco / 100 % 100; safe[2] = s.disco / 10000 % 100; facesDirty = true; }

void Game::puzzleItems(int e, std::vector<DynItem>& o) {
    const vec4 ag = er[e].w.look.age;
    if (e == E57 || e == E77 || e == EFIM) { const float m = clockMin(e) + (e == E77 && mode != G_FILM ? .10f * std::sin(time * 9) * (std::sin(time * 1.7f) > .4f) : 0); for (const ClockSpot& c : CLOCK_AT) { const mat4 M = onWall(c.p, c.n) * scale({c.r, c.r, c.r}); o.push_back({&part[P_HOURH], M * rotZ(-m / 60 * PI / 6), ag, 1, false}); o.push_back({&part[P_MINH], M * rotZ(-m * PI / 30), ag, 1, false}); } }
    if (e == E57 || e == E77 || e == EFIM) for (int k = 0; k < 3; k++) {  // três manômetros do vácuo e os volantes
        const bool open = (s.valves >> k & 1) == (k == 2), leak = k == 2 && s.junta != State::JUNTA_OK, ok = open && !leak; const float want = e == E57 ? -1.75f : e == EFIM || ok || s.done ? -.42f + .02f * std::sin(time * 3 + k) : open ? .98f + .13f * std::sin(time * 11) * std::sin(time * 3.7f) : 1.28f + .05f * std::sin(time * 17 + k * 2) * std::sin(time * 5.3f), wh = e == E77 ? (s.valves >> k & 1) * 4.2f : 0;
        if (e == E77) { needle[k] = damp(needle[k], want, 1.6f, dt); wheelA[k] = damp(wheelA[k], wh, 5, dt); } const mat4 M = onWall({-5.85f, 1.42f, -14.0f - k * .9f}, {1, 0, 0});
        o.push_back({&part[P_NEEDLE], M * translate({0, 0, .083f}) * rotZ(-(e == E77 ? needle[k] : want)), ag, 1, false}); o.push_back({&part[P_HANDWHEEL], M * translate({0, -.54f, .17f}) * rotZ(-(e == E77 ? wheelA[k] : 0)), ag, 1, true});
    }
    if (lines.empty()) tapeOn = -1; for (int i = 0; i < TP_N; i++) if (TAPE_AT[i].era == e) for (int k = -1; k <= 1; k += 2) o.push_back({&part[P_REEL], translate(TAPE_AT[i].p) * rotY(TAPE_AT[i].yaw) * translate({k * .078f, .117f, -.035f}) * rotY(tapeOn == i ? -time * 2.6f : k * .7f + i), ag, 1, false});
    for (const FilmSpot& f : FILM_AT) if (f.era == e) for (int k = -1; k <= 1; k += 2) o.push_back({&part[P_REEL], translate(f.p) * rotY(f.yaw) * translate({-.117f, 1.37f, k * .20f}) * rotZ(PI / 2) * scale({2.05f, 1.2f, 2.05f}), ag, 1, true});
    if (punchT >= 0 && e == s.era) for (auto& t : er[e].w.stations) if (t.id == ST_PUNCH) {  // o cartão corre por dentro da máquina, sai pela fenda da direita, vem para perto e desce para a mão
        const float c = punchT - punchCut(), x = punchSlide(c); if (c < 0) break; const float in = smooth(.77f, 1.15f, c), out = smooth(1.72f, 2.05f, c), arc = std::sin(in * PI); const vec3 r = cross(t.up, t.n), q = mix(mix(vec3{x, 0, -.022f}, vec3{0, .004f, .205f}, in) + vec3{.03f, 0, .05f} * arc, vec3{.07f, -.32f, .27f}, out);
        const mat4 M = basis(r, t.up, t.n, t.c + r * q.x + t.up * q.y + t.n * q.z) * rotY(-.55f * arc - .10f * in) * rotX(-.10f * in - .5f * out) * rotZ(-.045f * in);
        o.push_back({&part[P_CARD], M, {}, 1, false}); for (int k = 0; k < 8; k++) if (punch >> (7 - k) & 1) o.push_back({&part[P_HOLE], M * translate({(266 + k % 4 * 100 - 416) * .48f / 832, (407 - (376 + k / 4 * 72)) * .48f / 832, 0}), {}, 1, false});
    }
    if (e == E77 && !s.done) { const int on = annun(); for (int k = 0; k < 28; k++) if (on >> k & 1) o.push_back({&lampOf[k], mat4(), {.2f, 0, 0, 0}, .82f + .18f * std::sin(time * (3.1f + k % 5) + k), false}); }
}
// Perfurar: os furos batem um a um, o cartão corre para a fenda e sai.
float Game::punchCut() const { return .40f + .14f * __builtin_popcount(punch); }
float Game::punchSlide(float t) { return t <= 0 ? 0 : t < .45f ? .245f * t / .45f : .245f + .275f * smooth(.57f, .77f, t); }
void Game::punchStep(float d) {
    const float o = punchT, c = punchCut(); punchT += d; auto at = [&](float t) { return o < t && punchT >= t; }; for (int j = 0; j < __builtin_popcount(punch); j++) if (at(.25f + j * .14f)) { A.play(S_STAMP, .55f, 1.45f); A.play(S_CLICK, .5f); } if (at(c)) A.play(S_RATCHET, .6f, 1.4f); if (at(c + .57f)) A.play(S_PAGE, .8f); if (punchT > c + 2.05f) punchDone();
}
void Game::punchDone() { s.card = 1 + punch; punch = 0; punchT = -1; facesDirty = true; A.play(S_PICK, .8f); notify("Cartão perfurado"); setMode(G_PLAY); changed(); }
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
    if (st == ST_CONSOLE) { drawConsole(live); return true; } if (st == ST_FORM) { drawForm(live); return true; } if (st == ST_PUNCH) { drawPunch(live); return true; }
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

// Requisição de material: três campos para escolher, o visto que se tem ou não, e o tubo.
void Game::drawForm(bool live) {
    Draw2D& d = d1; const int cur = live ? cursor : -1; const vec3 BL{.12f, .18f, .42f}; d.rect(0, 0, 832, 624, PAP); d.frame(16, 16, 816, 608, 3, IK); d.text(44, 28, 36, "REQUISIÇÃO DE MATERIAL", IK, 0, 1, true); d.text(788, 36, 24, "nº 0412", EN_RED, 2); d.rect(16, 86, 816, 89, IK); d.text(44, 100, 23, "Uma via. Vai pelo tubo. A resposta fica no escaninho da recepção,", IK2); d.text(44, 130, 23, "quando houver resposta.", IK2);
    static const char* const LB[4] = {"MATERIAL", "ENTREGAR EM", "CARIMBO", "VISTO DO DIRETOR"}; for (int i = 0; i < 4; i++) {
        const float y = 176 + i * 78.f; const bool on = i == cur && i < 3; if (on) d.rect(268, y + 4, 792, y + 70, SEL, .55f); d.text(44, y + 22, 22, LB[i], IK2); d.rect(276, y + 64, 784, y + 66, IK); if (on) d.text(286, y + 14, 34, "◄", EN_RED), d.text(774, y + 14, 34, "►", EN_RED, 2); if (i == 0) d.text(530, y + 14, 34, MATERIAL[form[0]], BL, 1); if (i == 1) d.text(530, y + 14, 34, SETOR[form[1]], BL, 1);
        if (i == 2) { if (form[2]) { const float w = textWidth(fontUi(), CARIMBO[form[2]], 34) / 2 + 16; d.frame(530 - w, y + 8, 530 + w, y + 58, 4, EN_RED); d.text(530, y + 13, 34, CARIMBO[form[2]], EN_RED, 1); } else d.text(530, y + 20, 25, "sem carimbo", IK2 * 1.2f, 1); }
        if (i == 3) { if (s.visto) { vec2 o{430, y + 46}; for (int k = 1; k <= 60; k++) { const float t = k / 60.f; const vec2 q{430 + 210 * t + 10 * std::sin(t * 40), y + 40 - 20 * std::sin(t * 23) * (1 - t * .6f)}; d.line(o.x, o.y, q.x, q.y, 3, BL); o = q; } d.line(420, y + 56, 660, y + 48, 2.5f, BL); } else d.text(530, y + 20, 25, "em branco", IK2 * 1.2f, 1); }
    }
    d.rect(236, 500, 596, 556, cur == 3 ? SEL : BR2); d.rect(241, 505, 591, 551, cur == 3 ? SEL : BR); d.text(416, 508, 30, "Mandar pelo tubo", IK, 1); if (live && stMsgT > 0) { d.rect(140, 494, 692, 562, EN_TEAL); d.text(416, 508, 28, stMsg, PAP, 1); } if (live) d.text(416, 570, 21, hintText("[SETAS] escolher · [ENTER] confirmar · [ESC] sair"), IK2, 1);
}
// Perfuradora: um cartão em branco, oito casas e nenhuma legenda. O que cada fileira quer dizer está no manual do robô.
void Game::drawPunch(bool live) {
    const bool run = live && punchT >= 0; Draw2D& d = d1; const int cur = live && !run ? cursor : -1; board(d, {.13f, .27f, .27f}); const vec3 CD{.93f, .86f, .66f}, GR{.40f, .42f, .41f}, GL{.66f, .68f, .66f}; const float Y = 281;  // Y: altura da fileira de cima; o cartão fica no meio do painel, como P_CARD
    d.text(416, 58, 38, "CARTÕES DO V.A.L.D.I.R.", PAP, 1, 1, true); d.rect(196, 118, 636, 121, PAP, .55f); d.text(416, 130, 22, "Cérebro 57 · perfuradora de mesa", PAP, 1, .8f);
    int cut = 0xff; if (run) { cut = 0; int j = 0; for (int k = 0; k < 8; k++) if (punch >> (7 - k) & 1 && punchT >= .25f + .14f * j++) cut |= 1 << (7 - k); } const float ox = run ? punchSlide(punchT - punchCut()) * 832 / .48f : 0;  // cut: furos que já bateram
    d.rect(112, Y - 64, 832, Y + 126, {.05f, .10f, .10f}); d.rect(ox + 150, Y - 58, ox + 712, Y + 120, CD); d.rect(ox + 120, Y - 28, ox + 150, Y + 120, CD); for (int i = 0; i < 15; i++) d.line(ox + 120 + i * 2.f, Y - 28 - i * 2.f, ox + 152, Y - 28 - i * 2.f, 2.4f, CD);
    for (int k = 0; k < 8; k++) { const float x = ox + 266 + k % 4 * 100.f, y = Y + k / 4 * 72.f; const bool h = punch >> (7 - k) & 1; if (cur == k) d.dot(x, y, 35, SEL); if (h && cut >> (7 - k) & 1) { d.rect(x - 13, y - 24, x + 13, y + 24, {.03f, .05f, .05f}); d.rect(x - 13, y - 24, x + 13, y - 20, {0, 0, 0}); } else { if (h) d.rect(x - 13, y - 24, x + 13, y + 24, CD * .84f); d.frame(x - 13, y - 24, x + 13, y + 24, 2, CD * .72f); } }
    if (run) { int j = 0; for (int k = 0; k < 8; k++) if (punch >> (7 - k) & 1) { const float t = punchT - (.25f + .14f * j++); if (t < -.10f || t > .08f) continue; const float x = 266 + k % 4 * 100.f, p = t < 0 ? (1 + t / .10f) : 1 - t / .08f, b = Y - 64 + (k / 4 * 72.f + 40) * p; d.rect(x - 24, Y - 70, x + 24, b, {.55f, .57f, .56f}); d.rect(x - 24, Y - 70, x - 16, b, {.80f, .82f, .80f}); d.rect(x - 13, b, x + 13, b + 24, {.30f, .31f, .31f}); } }  // o punção desce em cada furo marcado
    d.rect(112, Y - 76, 832, Y - 62, GR); d.rect(112, Y - 76, 832, Y - 72, GL); if (run) return;
    d.rect(226, 512, 606, 566, cur == 8 ? SEL : BR2); d.rect(231, 517, 601, 561, cur == 8 ? SEL : BR); d.text(416, 520, 28, "Perfurar e retirar", IK, 1); if (live && stMsgT > 0) { d.rect(180, 506, 652, 570, EN_RED); d.text(416, 520, 27, stMsg, PAP, 1); } if (live) d.text(416, 578, 21, hintText("[SETAS] mover · [ENTER] marcar furo · [ESC] sair"), PAP, 1);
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
    if (station == ST_FORM) {
        static const int N[3] = {6, 5, 4}; if (up) cursor = (cursor + 3) % 4; if (dn) cursor = (cursor + 1) % 4; if (up || dn) A.play(S_KEY, .7f); if ((lf || rt) && cursor < 3) { form[cursor] = (form[cursor] + (rt ? 1 : N[cursor] - 1)) % N[cursor]; A.play(cursor == 2 ? S_STAMP : S_PENCIL, .6f); facesDirty = true; } if (!ok) return true; if (cursor < 3) { cursor++; A.play(S_KEY); return true; }
        s.pedido = 1 + form[0] + form[1] * 8 + form[2] * 64 + (s.visto ? PED_VISTO : 0); A.play(S_WHOOSH); msg("Fuuup. O tubo engoliu o papel."); changed(); return true;
    }
    if (station == ST_PUNCH) {
        const int o = cursor, c = cursor % 4; int row = cursor / 4; if (up || dn) { row = (row + (dn ? 1 : 2)) % 3; cursor = row * 4 + (row < 2 ? c : 0); } if ((lf || rt) && row < 2) cursor = row * 4 + (c + (rt ? 1 : 3)) % 4; if (o != cursor) A.play(S_KEY, .7f); if (!ok) return true;  // 0 a 7: casas; 8: botão
        if (cursor < 8) { punch ^= 1 << (7 - cursor); A.play(S_CLICK); facesDirty = true; } else if (!punch) { A.play(S_ERR, .6f); msg("Sem furo nenhum. A máquina devolveu."); } else { punchT = 0; stMsgT = 0; A.play(S_LEVER, .4f, 1.5f); } return true;
    }
    if (station != ST_DRAWERS) return false;
    if (tpage == 1) { const int o = cursor; if (lf || up) cursor = (cursor + 2) % 3; if (rt || dn) cursor = (cursor + 1) % 3; if (o != cursor) A.play(S_KEY, .7f); if (ok) { s.fuse = cursor + 1; A.play(S_PICK); msg(trf("Fusível de {} amperes", {std::to_string(FUSE_A[cursor])})); notify(trf("Fusível de {} A", {std::to_string(FUSE_A[cursor])})); tpage = 0; cursor = DW_FUSE; changed(); } return true; }
    if (up) cursor = (cursor + DW_N - 4) % DW_N; if (dn) cursor = (cursor + 4) % DW_N; if (lf) cursor = cursor / 4 * 4 + (cursor + 3) % 4; if (rt) cursor = cursor / 4 * 4 + (cursor + 1) % 4; if (up || dn || lf || rt) { tpage = 0; A.play(S_KEY, .7f); } if (!ok) return true;
    const DrawerText& q = DRAWERS[cursor]; const bool old = s.era != E57; A.play(S_DRAWER); tpage = 2; if (!old && cursor == DW_FUSE) { tpage = 1; cursor = 0; stMsgT = 0; return true; }
    if (!old && cursor == DW_WIRE) { if (s.wire || s.relay) msg("Só o carretel. O fio está com você, ou onde você o deixou."); else { s.wire = 1; A.play(S_PICK); msg("Dois metros de fio vermelho, grosso. Era o fim do carretel."); notify("Pedaço de fio"); changed(); } return true; }
    if (old && cursor == DW_GUARDA && !s.cart40) { s.cart40 = 1; setMode(G_PLAY); insertCart(E40); notify("Cartucho temporal: 2240"); changed(); return true; }
    msg(old ? q.y77 : q.y57); return true;
}
