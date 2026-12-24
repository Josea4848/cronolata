#include "game.hpp"
#include <algorithm>
#include <cmath>

// ---- Dropping the selected item ----
// What exists only once (cell, seed, crystal, wire) stays on the floor, in the era and at the spot where it fell, until it is picked up.
// What can be obtained again is thrown away: the place it came from hands out another one. So nothing dropped can lock the game.
static const struct { int item; const char *name, *say; } ONE[FL_N] = {
    {IT_CELL, "Célula de fusão", "A célula fica no chão, ainda zumbindo."}, {IT_SEED, "Semente de cristal", "A semente fica no chão, brilhando baixinho."},
    {IT_CRYSTAL, "Cristal de fase adulto", "O cristal fica no chão. Não lascou, por sorte."}, {IT_WIRE, "Pedaço de fio", "O fio fica no chão, enrolado."}};
static const float FALL_T = .34f;

void Game::dropItem() {
    if (!s.hand || s.hand > IT_N || transOld >= 0 || endT >= 0 || judgeT >= 0 || cartT >= 0 || calibrating()) return;
    const int it = s.hand - 1; bool has = false; for (auto& p : pockets()) has |= p.kind == it; if (!has) return; quiet();
    for (int k = 0; k < FL_N; k++) if (ONE[k].item == it) {
        // It falls up to 75 cm ahead, only where the player also fits: whatever is dropped can be reached again
        const vec3 f{std::sin(s.yaw), 0, -std::cos(s.yaw)}; vec3 q = pos(); for (float r = .05f; r < .76f && !blocked(s.era, pos() + f * r); r += .05f) q = pos() + f * r;
        s.drop[k] = {s.era, (int)std::lround(q.x * 100), (int)std::lround(q.z * 100)}; (k == FL_CELL ? s.cell : k == FL_SEED ? s.seed : k == FL_CRYS ? s.crystal : s.wire) = k == FL_CELL ? (int)CELL_FLOOR : k == FL_WIRE ? 2 : 3;
        fallK = k; fallT = 0; fallP = eye() + f * .42f - vec3{0, .55f, 0}; s.hand = 0; say("", ONE[k].say); changed(); return; }
    switch (it) {
    case IT_MUDA: say("", trf("A muda de {} voltou para a bancada.", {MUDA_NAME[s.muda]})); s.muda = 0; A.play(S_PLANT, .5f); break;
    case IT_FUSE: s.fuse = 0; say("", "O fusível foi para o lixo."); A.play(S_CLINK, .8f); break;
    case IT_VISTO: s.visto = 0; say("", "As requisições foram para o lixo, com visto e tudo."); A.play(S_PAGE); break;
    case IT_JUNTA: s.junta = 0; say("", "A junta foi para o lixo."); A.play(S_PICK, .8f, .6f); break;
    case IT_CARD: s.card = 0; say("", "O cartão foi para o lixo, com furo e tudo."); A.play(S_PAGE); break;
    case IT_BRUSH: s.pincel = 0; say("", "O pincel voltou para dentro da lata de tinta."); A.play(S_CLINK, .8f); break;
    default: return;
    }
    s.hand = 0; changed();
}
// Where an item on the floor lies: on top of whatever is under it, no higher than one step.
vec3 Game::dropAt(int k) const {
    vec3 p{s.drop[k].x * .01f, 0, s.drop[k].z * .01f}; for (auto& b : er[s.drop[k].e].w.col) if (p.x > b.lo.x && p.x < b.hi.x && p.z > b.lo.z && p.z < b.hi.z && b.hi.y < .75f) p.y = std::max(p.y, b.hi.y); return p;
}
// The place may have changed since (a tree, a fallen wall): the item goes to the nearest free spot of the same room.
void Game::settleDrops() {
    for (int k = 0; k < FL_N; k++) { auto& d = s.drop[k]; if (!s.fallen(k) || d.e != s.era) continue; const vec3 p = dropAt(k); bool ok = !blocked(d.e, p);
        for (float r = .15f; !ok && r < 4; r += .1f) for (int i = 0; i < 16 && !ok; i++) { const vec3 q = p + vec3{std::cos(i * PI / 8) * r, 0, std::sin(i * PI / 8) * r}; if (room(q) == room(p) && !blocked(d.e, q)) { d.x = (int)std::lround(q.x * 100); d.z = (int)std::lround(q.z * 100); ok = true; } } }
}
int Game::aimDrop(vec3 o, vec3 d, float reach, float& score) const {  // the item on the floor under the aim, or -1
    int hit = -1; for (int k = 0; k < FL_N; k++) if (s.fallen(k) && s.drop[k].e == s.era && fallK != k) { const vec3 p = dropAt(k); const float r = k == FL_CELL ? .24f : .18f; AABB b; b.grow(p - vec3{r, .02f, r}); b.grow(p + vec3{r, k == FL_CELL ? .30f : .20f, r}); const float t = rayBox(o, d, b); if (t < 0 || t > 3 || t > reach + .12f) continue; if (t + .05f < score) score = t + .05f, hit = k; } return hit;
}
const char* Game::dropName(int k) const { return ONE[k].name; }
void Game::takeDrop(int k) {
    quiet(); if (k == FL_CELL) { s.cell = CELL_HAND; s.hand = 1 + IT_CELL; A.play(S_HEAVY, .35f, 1.7f); } else { (k == FL_SEED ? s.seed : k == FL_CRYS ? s.crystal : s.wire) = 1; A.play(S_PICK); } notify(ONE[k].name); changed();
}
void Game::stepDrop(float d) {
    if (fallK < 0) return; fallT += d; if (fallT < FALL_T) return; const int k = fallK; fallK = -1; if (k == FL_CELL) A.play(S_HEAVY, .30f, 1.9f), A.play(S_CLINK, .6f, .5f); else if (k == FL_WIRE) A.play(S_PICK, .8f, .6f); else A.play(S_CLINK, .7f, k == FL_SEED ? 1.7f : 1.1f);
}
void Game::dropItems(int e, std::vector<DynItem>& o) {
    for (int k = 0; k < FL_N; k++) { if (!s.fallen(k) || s.drop[k].e != e) continue; const float t = fallK == k ? sat(fallT / FALL_T) : 1, spin = (s.drop[k].x * 7 + s.drop[k].z * 3) * .01f; const vec3 q = dropAt(k); vec3 p = mix(fallP, q, t); if (t < 1) p.y = mixf(fallP.y, q.y, t * t); const mat4 M = translate(p) * rotY(spin + (1 - t) * 1.2f);  // lying on the floor, each time facing a different way
        const mat4 L = k == FL_CELL ? M * translate({-.19f, .116f, 0}) * rotZ(-PI / 2) : k == FL_SEED ? M * translate({0, .026f, 0}) * rotZ(1.45f) * scale({1.5f, 1.5f, 1.5f}) : k == FL_CRYS ? M * translate({.09f, .045f, 0}) * rotZ(1.36f) * scale({.40f, .40f, .40f}) : M; o.push_back({&part[k == FL_CELL ? P_CELL : k == FL_SEED ? P_SEED : k == FL_CRYS ? P_CRYSTAL_L : P_WIRE], L, {k == FL_WIRE ? .1f : 0, 0, 0, 0}, k == FL_SEED || k == FL_CRYS ? .42f : 1, k == FL_CELL || k == FL_WIRE}); }
}
