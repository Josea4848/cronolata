// Ler: abre, em letra comum e no idioma de quem joga, o que está escrito em um papel, livro, placa, painel ou na tela da Lata.
// O que está escrito no mundo é sempre em inglês (WORLD_LANG). Aqui o mesmo objeto é desenhado de novo no idioma do jogo, e só o texto dele é colhido.
#include <algorithm>
#include <cmath>
#include <sstream>
#include "panel.hpp"
#include "textures.hpp"
using namespace panel;

enum { RL_TEXT, RL_TITLE, RL_NOTE, RL_GAP };  // corrido, título, bilhete à mão, respiro

// Vale a pena ler? Duas letras seguidas ou letra com número (15 A, J-14). Algarismo solto e letra solta ficam no objeto.
static bool worth(const std::string& s) {
    int run = 0, best = 0, dig = 0, let = 0; for (unsigned char c : s) { const bool l = std::isalpha(c) || c >= 0xC3; if (std::isdigit(c)) dig++; if (l) { let++; run++; } else if ((c & 0xC0) != 0x80) run = 0; best = std::max(best, run); } return best >= 2 || (let && dig);
}
static std::string bare(const std::string& s) {  // sem os desenhos de botão nem as setas dos campos
    std::string o; const char* p = s.c_str(); while (*p) { const char* q = p; const uint32_t u = utf8next(p); if (iconOf(u) < 0 && !(u >= 0x2190 && u <= 0x25FF)) o.append(q, p - q); } while (!o.empty() && o.back() == ' ') o.pop_back(); return o;
}
// Junta em uma linha o que está na mesma altura, da esquerda para a direita.
static std::vector<std::string> rowsOf(std::vector<Spot> v) {
    std::vector<std::string> o; for (auto& q : v) q.s = bare(q.s); std::stable_sort(v.begin(), v.end(), [](const Spot& a, const Spot& b) { return a.y < b.y; });
    for (size_t i = 0; i < v.size();) {
        size_t j = i + 1; while (j < v.size() && v[j].y - v[i].y < .45f * std::min(v[i].size, v[j].size)) j++;
        std::stable_sort(v.begin() + i, v.begin() + j, [](const Spot& a, const Spot& b) { return a.x < b.x; }); std::string l; bool ok = false; for (size_t k = i; k < j; k++) { if (v[k].s.empty()) continue; ok |= worth(v[k].s); if (!l.empty()) l += "  ·  "; l += v[k].s; } if (ok) o.push_back(l); i = j;
    } return o;
}
static std::vector<Spot> inside(const std::vector<Spot>& v, const Sign& g) { std::vector<Spot> o; for (auto& q : v) { const float x = q.x / 512, y = (q.y + q.size * .55f) / 512; if (x >= g.a.x && x <= g.b.x && y >= g.a.y && y <= g.b.y) o.push_back(q); } return o; }
bool legible(const Sign& g) { if (g.layer <= 0 || g.layer >= (int)layerText.size()) return false; for (auto& q : inside(layerText[g.layer], g)) if (worth(q.s)) return true; return false; }

int Game::findSign() const {  // a placa no meio da tela, se estiver perto e à vista
    if (mode != G_PLAY || endT >= 0 || raise > .5f) return -1; const vec3 o = eye(), d = dir(); const auto& w = er[s.era].w; float wall = 1e9f, solid = 1e9f, best = 1e9f; int id = -1;
    for (auto& b : w.col) { const float t = rayBox(o, d, b); if (t >= 0) wall = std::min(wall, t); } for (auto& b : w.walls) { const float t = rayBox(o, d, b); if (t >= 0) solid = std::min(solid, t); }
    for (size_t i = 0; i < w.signs.size(); i++) {
        const Sign& g = w.signs[i]; const float k = dot(d, g.n); if (k > -.15f) continue; const float t = dot(g.c - o, g.n) / k, hw = length(g.r), hh = length(g.u); if (t <= 0 || t > best || t > 2.6f + 3.2f * std::max(hw, hh) || t > solid + .05f || t > wall + .6f) continue;
        const vec3 q = o + d * t - g.c; if (std::fabs(dot(q, g.r)) > hw * hw * 1.05f || std::fabs(dot(q, g.u)) > hh * hh * 1.05f) continue; best = t; id = (int)i;
    } return id;
}
int Game::readable() const {  // o que há para ler agora: 0 nada, 1 papel ou livro, 2 painel, 3 tela da Lata, 4 placa
    if (mode == G_PAPER) return noteOpen >= 0; if (mode == G_STATION) return zoom > .9f ? 2 : 0; if (mode != G_PLAY || endT >= 0 || cartT >= 0) return 0; return raised ? raise > .9f ? 3 : 0 : sign >= 0 ? 4 : 0;
}
void Game::readFill() {
    readL.clear(); readY = 0; const InTongue mine(lang); const auto add = [&](const std::string& t, int k) { readL.push_back({t, k}); }; const int src = readable();
    if (src == 1) {
        if (noteOpen == N_ROBO) {
            add(tr(NOTES[N_ROBO].title), RL_TITLE); for (int k = 0; k < 2; k++) {
                std::stringstream ss(tr(MANUAL_ROBO[bookPage * 2 + k])); for (std::string l; std::getline(ss, l);) {
                    if (l[0] == '#') { add("", RL_GAP); add(l.substr(1), RL_TITLE); } else if (l == "!C") { add("1.  " + tr(std::string("Tarefa")), RL_TEXT); add("2.  " + tr(std::string("Sala")), RL_TEXT); } else if (l == "!T") { for (int i = 1; i <= 7; i++) add(num(i) + "   " + tr(TASK[i][0]), RL_TEXT); }
                    else if (l[0] == '!') continue; else if (l[0] == '~') add(l.substr(1), RL_NOTE); else if (l.find('|') == 1) add(l.substr(0, 1) + "   " + l.substr(2), RL_TEXT); else add(l, RL_TEXT);
                } } return;
        }
        add(tr(NOTES[noteOpen].title), RL_TITLE); std::stringstream ss(noteOpen == N_LIVRO ? tr(NOTES[N_LIVRO].body) : tr(noteBody(noteOpen))); int n = 0; for (std::string l; std::getline(ss, l); n++) {
            if (noteOpen != N_LIVRO) { add(l, RL_TEXT); continue; } if (n / 4 != bookPage) continue; std::stringstream f(l); for (int k = 0; k < 3; k++) { std::string q; if (!std::getline(f, q, '|') || q.empty()) continue; if (!k) add("", RL_GAP); add(q, k == 0 ? RL_TITLE : k == 1 ? RL_TEXT : RL_NOTE); }
        } return;
    }
    std::vector<Spot> v; if (src == 4) { const Sign& g = er[s.era].w.signs[sign]; v = inside(readLayer(g.layer, lang), g); }
    else if (src) { TextLog log; if (src == 2) drawStation(station, true), d1.v.clear(); else drawLata(), d0.v.clear(); v = log.v; }
    for (auto& l : rowsOf(v)) add(l, RL_TEXT);
}
bool Game::readToggle() {
    if (reading) { reading = false; A.play(S_PAGE, .5f, 1.15f); return true; } if (!readable()) return false;
    readFill(); if (readL.empty()) return false; reading = true; for (bool& h : held) h = false; space = false; joyClear(); A.play(S_PAGE, .6f, 1.1f); return true;
}
void Game::readPage(int dir) { if (mode != G_PAPER || !bookPages()) return; const int o = bookPage; turnPage(dir); if (o != bookPage) readFill(); }
void Game::readKey(SDL_Scancode k, bool rep) {
    if (k == SDL_SCANCODE_UP || k == SDL_SCANCODE_W) readY -= 90; else if (k == SDL_SCANCODE_DOWN || k == SDL_SCANCODE_S) readY += 90; else if (k == SDL_SCANCODE_LEFT || k == SDL_SCANCODE_A || k == SDL_SCANCODE_PAGEUP) { if (!rep) readPage(-1); } else if (k == SDL_SCANCODE_RIGHT || k == SDL_SCANCODE_D || k == SDL_SCANCODE_PAGEDOWN) { if (!rep) readPage(1); }
    else if (!rep && (k == SDL_SCANCODE_ESCAPE || k == SDL_SCANCODE_RETURN || k == SDL_SCANCODE_BACKSPACE || cfg.bind[B_READ] == (int)k || cfg.bind[B_USE] == (int)k)) readToggle();
}
// O botãozinho. Devolve onde ele ficou, para o mouse acertar.
float Game::readButton(Draw2D& d, float x, float y) {
    const std::string t = keyTag(B_READ) + " " + tr("Ler"); const float w = textWidth(fontUi(), t.c_str(), 26) + 36; readBtn = {x, y, x + w, y + 46}; const bool on = !joyOn && mouseFree && mouse.x >= x && mouse.x <= x + w && mouse.y >= y && mouse.y <= y + 46;
    d.rect(x, y, x + w, y + 46, on ? GOLD : vec3{.02f, .03f, .035f}, on ? .95f : .74f); d.frame(x, y, x + w, y + 46, 2, GOLD, on ? 1 : .65f); d.text(x + 18, y + 4, 26, t, on ? INK : CR); return w;
}
bool Game::overRead() const { return mouse.x >= readBtn.x && mouse.x <= readBtn.z && mouse.y >= readBtn.y && mouse.y <= readBtn.w; }
void Game::drawRead() {
    Draw2D& d = hud; const float vw = R.viewW(), W = std::min(1120.f, vw - 80), x = vw / 2 - W / 2, in = W - 120; static const float SZ[4] = {28, 35, 26, 0}, LH[4] = {39, 47, 36, 12};
    struct Row { std::string s; int k; float y; }; std::vector<Row> rows; float h = 0; for (auto& l : readL) { if (l.k == RL_GAP || l.s.empty()) { h += LH[RL_GAP]; continue; } for (auto& q : wrapText(fontUi(), l.s, SZ[l.k], in - (l.k == RL_NOTE ? 28 : 0))) { rows.push_back({q, l.k, h}); h += LH[l.k]; } h += 6; }
    const float top = 84, room = 800, box = std::min(room, h), y0 = top + (room - box) * .42f + 40; readY = clampf(readY, 0, std::max(0.f, h - box)); d.rect(0, 0, vw, 1080, {0, 0, 0}, .35f); d.rect(x, y0 - 34, x + W, y0 + box + 28, {0, 0, 0}, mode == G_PAPER ? .94f : .84f);  // sobre papel claro, mais fechado: as letras de trás não podem atrapalhar
    for (auto& r : rows) { const float y = r.y - readY; if (y < -2 || y + LH[r.k] > box + 12) continue; if (r.k == RL_NOTE) d.rect(x + 60, y0 + y + 4, x + 63, y0 + y + LH[r.k] - 2, GOLD, .7f); d.text(x + 60 + (r.k == RL_NOTE ? 28 : 0), y0 + y, SZ[r.k], r.s, r.k == RL_TITLE ? GOLD : r.k == RL_NOTE ? vec3{.80f, .84f, .82f} : vec3{.96f, .96f, .94f}); }
    if (h > box + 1) { const float k = box * box / h, q = y0 + (box - k) * readY / (h - box); d.rect(x + W - 26, y0, x + W - 20, y0 + box, {1, 1, 1}, .14f); d.rect(x + W - 26, q, x + W - 20, q + k, GOLD, .8f); }
    std::string t = keyTag(B_READ) + tr(" fechar"); if (mode == G_PAPER && bookPages()) t = (joyOn ? joyLabel(SDL_GAMEPAD_BUTTON_LEFT_SHOULDER, gp) + " " + joyLabel(SDL_GAMEPAD_BUTTON_RIGHT_SHOULDER, gp) : std::string("[←] [→]")) + tr(" virar a página   ") + t; if (h > box + 1) t += "   " + (joyOn ? icon(IC_PADV) : std::string("[↑] [↓]")) + tr(" rolar"); const float w = textWidth(fontUi(), t.c_str(), 26) / 2 + 24, ty = std::min(1022.f, y0 + box + 46); d.rect(vw / 2 - w, ty, vw / 2 + w, ty + 46, {0, 0, 0}, .84f); d.text(vw / 2, ty + 4, 26, t, CR, 1);
}
