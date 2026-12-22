#include "bot.hpp"
#include <cstdio>
#include <fstream>
#include <queue>
#include <sstream>
#include "game.hpp"

namespace {
struct Bot {
    Game& g; std::string out; int fails = 0, line = 0, shots = 0; bool dead = false;
    void err(const std::string& m) { printf("  FALHA linha %d: %s\n", line, m.c_str()); fails++; }
    void step(int n = 1) { for (int i = 0; i < n; i++) g.update(1 / 60.f); }
    void press(SDL_Scancode k) { g.key(k, true, false); step(); g.key(k, false, false); step(); }
    void bind(int b) { press((SDL_Scancode)g.cfg.bind[b]); }
    void look(vec3 p) { vec3 d = normalize(p - g.eye()); g.s.yaw = std::atan2(d.x, -d.z); g.s.pitch = std::asin(d.y); step(); }
    // Caminho por A* na grade de colisão; depois anda com as teclas.
    bool go(float x, float z, float tol) {
        const float C = .16f; const int N = 460; auto I = [&](float v) { return (int)std::lround(v / C) + N / 2; }; auto P = [&](int i) { return (i - N / 2) * C; }; int sx = I(g.s.x), sz = I(g.s.z), tx = I(x), tz = I(z); std::vector<signed char> bl(N * N, -1); std::vector<float> co(N * N, 1e9f); std::vector<int> from(N * N, -1); auto B = [&](int a, int b) { if (a < 0 || b < 0 || a >= N || b >= N) return true; auto& q = bl[b * N + a]; if (q < 0) { q = g.blocked(g.s.era, {P(a), 0, P(b)}) && g.blocked(g.s.era, {P(a), .30f, P(b)}); } return q == 1; };
        using Q = std::pair<float, int>; std::priority_queue<Q, std::vector<Q>, std::greater<Q>> q; co[sz * N + sx] = 0; q.push({0, sz * N + sx}); int end = -1; while (!q.empty()) { auto [f, i] = q.top(); q.pop(); int a = i % N, b = i / N; float dx = P(a) - x, dz = P(b) - z; if (std::sqrt(dx * dx + dz * dz) <= tol) { end = i; break; } for (int da = -1; da <= 1; da++) for (int db = -1; db <= 1; db++) { if (!da && !db) continue; int u = a + da, v = b + db; if (B(u, v) || (da && db && (B(a + da, b) || B(a, b + db)))) continue; float c = co[i] + std::sqrt((float)(da * da + db * db)); int k = v * N + u; if (c < co[k]) { co[k] = c; from[k] = i; float hx = (float)(u - tx), hz = (float)(v - tz); q.push({c + std::sqrt(hx * hx + hz * hz), k}); } } }
        if (end < 0) { char m[128]; snprintf(m, 128, "sem caminho de (%.1f, %.1f) até (%.1f, %.1f) em %d", g.s.x, g.s.z, x, z, ERA_YEAR[g.s.era]); err(m); return false; } std::vector<vec2> path; for (int i = end; i >= 0; i = from[i]) path.push_back({P(i % N), P(i / N)}); std::reverse(path.begin(), path.end()); size_t k = 0; int stuck = 0; float best = 1e9f; g.s.pitch = 0;
        for (int t = 0; t < 60 * 60 && k < path.size(); t++) { vec2 d{path[k].x - g.s.x, path[k].y - g.s.z}; float l = length(d); if (l < .12f) { k++; best = 1e9f; stuck = 0; continue; } if (l < best - .01f) { best = l; stuck = 0; } else if (++stuck > 90) { char m[128]; snprintf(m, 128, "preso em (%.2f, %.2f), indo a (%.2f, %.2f)", g.s.x, g.s.z, path[k].x, path[k].y); g.held[B_FWD] = false; err(m); return false; } g.s.yaw = std::atan2(d.x, -d.y); g.held[B_FWD] = true; step(); } g.held[B_FWD] = false; step(10); return true;
    }
    void shot(const std::string& n) { for (int i = 0; i < 26; i++) { step(); g.render(); } char b[256]; snprintf(b, 256, "%s/%02d_%s.png", out.c_str(), ++shots, n.c_str()); if (!g.R.saveShot(b)) err("não gravou a imagem"); }
    int field(const std::string& f) { auto& s = g.s;
#define F(n) if (f == #n) return s.n;
        F(era) F(device) F(cart77) F(cart40) F(labOpen) F(dirOpen) F(ofiOpen) F(coreOpen) F(sapling) F(safeOpen) F(seed) F(hacked) F(shield) F(crystal) F(panel) F(cell) F(rings) F(done) F(jumps) F(notes)
#undef F
        if (f == "ano") return ERA_YEAR[s.era]; if (f == "modo") return g.mode; if (f == "alvo") return g.target; err("campo desconhecido " + f); return -1; }
};
}  // namespace
int runBot(Game& g, const std::string& script, const std::string& out) {
    std::ifstream in(script); if (!in) { fprintf(stderr, "Roteiro não encontrado: %s\n", script.c_str()); return 2; } Bot b{g, out}; while (g.mode == G_LOADING) { g.update(1 / 60.f); g.render(); SDL_Delay(1); } printf("Carregado em %.1f s\n", SDL_GetTicks() / 1000.f); std::string l; int ok = 0;
    while (std::getline(in, l)) {
        b.line++; std::istringstream is(l); std::string c; if (!(is >> c) || c[0] == '#') { if (!c.empty()) printf("%s\n", l.c_str()); continue; } int f0 = b.fails; std::string rest; auto R = [&] { std::getline(is >> std::ws, rest); return rest; };
        if (c == "novo") { g.newGame(); b.step(5); } else if (c == "continuar") { if (!g.load()) b.err("sem jogo salvo"); g.setMode(G_PLAY); b.step(2); } else if (c == "ir") { float x, z, t = .15f; is >> x >> z >> t; b.go(x, z, t); } else if (c == "olhar") { vec3 p; is >> p.x >> p.y >> p.z; b.look(p); }
        else if (c == "usar") { R(); b.step(); std::string got = g.target >= 0 ? g.er[g.s.era].w.acts[g.target].label : g.target == -2 ? "VALDIR" : g.target == -3 ? "LATA" : "(nada)"; if (got.find(rest) == std::string::npos) b.err("esperava mirar \"" + rest + "\", mas a mira está em \"" + got + "\""); else b.bind(B_USE); }
        else if (c == "saltar" || c == "saltar_nao") { int y; is >> y; int e0 = g.s.era; g.raised = false; b.step(100); b.bind(y == 1957 ? B_E1 : y == 1977 ? B_E2 : y == 2089 ? B_E3 : B_E4); bool j = g.s.era != e0; if (c == "saltar" && !j) b.err("salto recusado: " + g.denyMsg); if (c == "saltar_nao" && j) b.err("o salto devia ser recusado"); if (c == "saltar_nao" && !j) printf("  recusado: %s\n", g.denyMsg.c_str()); if (j) { b.step(); if (g.blocked(g.s.era, g.pos())) b.err("caiu dentro de algo sólido"); } }
        else if (c == "tecla") { std::string k; while (is >> k) { SDL_Scancode sc = SDL_GetScancodeFromName(k.c_str()); if (sc == SDL_SCANCODE_UNKNOWN) b.err("tecla " + k); else b.press(sc); } } else if (c == "esperar") { float t; is >> t; b.step((int)(t * 60)); } else if (c == "conferir") { std::string f; int v; is >> f >> v; int q = b.field(f); if (q != v) b.err(f + " = " + std::to_string(q) + ", esperava " + std::to_string(v)); }
        else if (c == "calibrar") { if (!g.raised) b.bind(B_LATA); b.step(30); vec3 w = g.waveGoal(); for (int t = 0; t < 60 * 20 && g.calibrating(); t++) { auto ax = [&](int k, float t_, int p, int m) { g.held[p] = g.wave[k] < t_ - .006f; g.held[m] = g.wave[k] > t_ + .006f; }; ax(0, w.x, B_RIGHT, B_LEFT); ax(1, w.y, B_FWD, B_BACK); ax(2, w.z, B_RUN, B_JUMP); b.step(); } for (bool& h : g.held) h = false; if (g.s.cart77 == 1 || g.s.cart40 == 1) b.err("não calibrou"); g.raised = false; b.step(40); }
        else if (c == "erguer") { if (!g.raised) b.bind(B_LATA); int p = 0; is >> p; g.page = p; b.step(40); } else if (c == "baixar") { if (g.raised) b.bind(B_LATA); b.step(30); } else if (c == "escolher") { int y; is >> y; for (int e = 0; e < 4; e++) if (ERA_YEAR[e] == y) g.sel = e; b.step(30); }
        else if (c == "hackear") { for (int t = 0; t < 40 && g.cursor != g.pass; t++) { if (g.cursor / 2 < g.pass / 2) b.press(SDL_SCANCODE_DOWN); else if (g.cursor / 2 > g.pass / 2) b.press(SDL_SCANCODE_UP); else b.press(g.cursor < g.pass ? SDL_SCANCODE_RIGHT : SDL_SCANCODE_LEFT); } b.press(SDL_SCANCODE_RETURN); if (!g.s.hacked) b.err("não hackeou"); }
        else if (c == "circuito") { for (int y = 0; y < 4 && !g.s.panel; y++) for (int x = 0; x < 5 && !g.s.panel; x++) { while (g.panel.cx != x) b.press(SDL_SCANCODE_RIGHT); while (g.panel.cy != y) b.press(SDL_SCANCODE_DOWN); for (int k = 0; k < 4 && !g.s.panel && g.panel.bits(x, y) != Panel::solution(y * 5 + x); k++) b.press(SDL_SCANCODE_RETURN); } if (!g.s.panel) b.err("circuito não fechou"); }
        else if (c == "aneis") { int v[3]; is >> v[0] >> v[1] >> v[2]; for (int k = 0; k < 3; k++) { while (g.cursor != k) b.press(SDL_SCANCODE_DOWN); for (int t = 0; t < 12 && g.s.ring(k) != v[k]; t++) b.press(SDL_SCANCODE_RIGHT); } while (g.cursor != 3) b.press(SDL_SCANCODE_DOWN); }
        else if (c == "camera") { vec3 p; float y, pt; int an; is >> an >> p.x >> p.y >> p.z >> y >> pt; for (int e = 0; e < 4; e++) if (ERA_YEAR[e] == an) g.s.era = e; if (an == 1) g.s.era = EFIM; g.s.x = p.x; g.s.y = 0; g.s.z = p.z; g.s.yaw = rad(y); g.s.pitch = rad(pt); g.vel = {}; g.lines.clear(); g.toastT = 0; g.R.resetTAA = true; if (g.blocked(g.s.era, g.pos())) printf("  aviso: câmera dentro de colisão\n"); }
        else if (c == "estado") { std::string f; int v; while (is >> f >> v) { auto& s = g.s;
#define F(n) if (f == #n) s.n = v;
            F(device) F(cart77) F(cart40) F(labOpen) F(dirOpen) F(ofiOpen) F(coreOpen) F(sapling) F(safeOpen) F(seed) F(hacked) F(shield) F(crystal) F(panel) F(cell) F(ring0) F(ring1) F(ring2) F(done) F(notes) F(jumps)
#undef F
            } g.changed(); while (g.busyGI()) { g.collectGI(); SDL_Delay(2); } b.step(200); }
        else if (c == "luz") { while (g.busyGI()) { g.collectGI(); SDL_Delay(2); } g.collectGI(); } else if (c == "modo") { R(); g.setMode(rest == "menu" ? G_MENU : rest == "pausa" ? G_PAUSE : rest == "config" ? G_SETTINGS : rest == "teclas" ? G_BINDS : rest == "bloco" ? G_PAD : rest == "creditos" ? G_CREDITS : G_PLAY); b.step(30); } else if (c == "relogio") { float t; is >> t; g.time = t; b.step(); } else if (c == "clicar") { float x, y; is >> x >> y; g.mouseMove(0, 0, x / g.R.viewW() * g.W, y / 1080 * g.H); g.mouseButton(1, true); b.step(); g.mouseButton(1, false); b.step(); } else if (c == "arrastar") { float x, y; bool first = true; while (is >> x >> y) { g.mouseMove(0, 0, x / g.R.viewW() * g.W, y / 1080 * g.H); if (first) g.mouseButton(1, true); first = false; b.step(); } g.mouseButton(1, false); } else if (c == "digitar") { R(); g.text(rest.c_str()); b.step(); } else if (c == "falas") { int n = 0; while (!g.lines.empty() && n++ < 6000) b.step(); } else if (c == "foto") { std::string n; is >> n; b.shot(n); } else if (c == "instante") { std::string n; int k; is >> n >> k; for (int i = 0; i < k; i++) { b.step(); g.render(); } char f[256]; snprintf(f, 256, "%s/%02d_%s.png", out.c_str(), ++b.shots, n.c_str()); g.R.saveShot(f); } else if (c == "quadros") { int n; is >> n; for (int i = 0; i < n; i++) { b.step(); g.render(); } }
        else if (c == "medir") { glFinish(); uint64_t t0 = SDL_GetTicksNS(); for (int i = 0; i < 120; i++) { b.step(); g.render(); } glFinish(); printf("  %.2f ms por quadro\n", (SDL_GetTicksNS() - t0) / 120e6f); } else b.err("comando desconhecido: " + c);
        if (b.fails == f0) ok++; else if (b.fails > 12) { printf("Falhas demais, parando.\n"); break; }
    }
    GLenum e; while ((e = glGetError())) { printf("erro OpenGL 0x%x\n", e); b.fails++; } printf("%d comandos certos, %d falhas\n", ok, b.fails); return b.fails ? 1 : 0;
}
