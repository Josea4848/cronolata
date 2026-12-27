#include "game.hpp"
#include <algorithm>
#include <cmath>

// ---- Dropping the selected item ----
// Everything dropped stays on the floor, in the era and at the spot where it fell, until it is picked up again. Nothing is thrown away,
// so nothing dropped can lock the game.
static const struct { int item; const char *name, *say; } ONE[FL_LOOSE] = {
    {IT_CELL, "Célula de fusão", "A célula fica no chão, ainda zumbindo."}, {IT_SEED, "Semente de cristal", "A semente fica no chão, brilhando baixinho."},
    {IT_CRYSTAL, "Cristal de fase crescido", "O cristal fica no chão. Não lascou, por sorte."}, {IT_WIRE, "Pedaço de fio", "O fio fica no chão, enrolado."}};
static const float FALL_T = .34f;

int& Game::carried(int item) { return item == IT_MUDA ? s.muda : item == IT_FUSE ? s.fuse : item == IT_VISTO ? s.visto : item == IT_JUNTA ? s.junta : item == IT_CARD ? s.card : s.pincel; }

void Game::dropItem() {
    if (!s.hand || s.hand > IT_N || transOld >= 0 || endT >= 0 || judgeT >= 0 || cartT >= 0 || calibrating()) return;
    const int it = s.hand - 1; bool has = false; for (auto& p : pockets()) has |= p.kind == it; if (!has) return; quiet();
    int k = 0; while (k < FL_LOOSE && ONE[k].item != it) k++;
    if (k == FL_LOOSE) {  // a free place on the floor; with all taken, a spare fuse, gasket or card gives way, since its source hands out another one
        while (k < FL_N && s.drop[k].v) k++;
        if (k == FL_N) for (k = FL_LOOSE; k < FL_N - 1 && s.drop[k].k != IT_FUSE && s.drop[k].k != IT_JUNTA && s.drop[k].k != IT_CARD;) k++;
    }
    // It falls up to 75 cm ahead, only where the player also fits: whatever is dropped can be reached again. If something already lies there, it falls to the side
    vec3 at = pos(); float far = -1; for (float a : {0.f, .5f, -.5f, 1.f, -1.f, 1.6f, -1.6f, 2.4f, -2.4f}) {
        const vec3 f{std::sin(s.yaw + a), 0, -std::cos(s.yaw + a)}; vec3 q = pos(); for (float r = .05f; r < .76f && !blocked(s.era, pos() + f * r); r += .05f) q = pos() + f * r;
        float d = 9; for (int i = 0; i < FL_N; i++) if (i != k && s.fallen(i) && s.drop[i].e == s.era) d = std::min(d, length(vec2{q.x - s.drop[i].x * .01f, q.z - s.drop[i].z * .01f}));
        if (thicket(s.era, q.x, q.z)) d *= .01f; if (d > far + .02f) at = q, far = d; if (far > .30f) break; }
    if (thicket(s.era, at.x, at.z)) clear(at);
    s.drop[k] = {s.era, (int)std::lround(at.x * 100), (int)std::lround(at.z * 100)}; const vec3 f{std::sin(s.yaw), 0, -std::cos(s.yaw)}; fallK = k; fallT = 0; fallP = eye() + f * .42f - vec3{0, .55f, 0}; s.hand = 0;
    if (k < FL_LOOSE) { (k == FL_CELL ? s.cell : k == FL_SEED ? s.seed : k == FL_CRYS ? s.crystal : s.wire) = k == FL_CELL ? (int)CELL_FLOOR : k == FL_WIRE ? 2 : 3; say("", ONE[k].say); }
    else { int& c = carried(it); s.drop[k].k = it; s.drop[k].v = c; c = 0; if (it == IT_VISTO) facesDirty = true;
        say("", it == IT_MUDA ? "A muda fica no chão, de pé." : it == IT_FUSE ? "O fusível fica no chão. O vidro aguentou." : it == IT_VISTO ? "As requisições ficam no chão, com visto e tudo." : it == IT_JUNTA ? "A junta fica no chão, deitada." : it == IT_CARD ? "O cartão fica no chão, com os furos para cima." : "O pincel fica no chão, ainda brilhando."); }
    changed();
}
// The nearest free spot of the same room, away from the flower beds, where nothing is seen again
bool Game::clear(vec3& p) const {
    for (float r = .15f; r < 4; r += .1f) for (int i = 0; i < 16; i++) { const vec3 q = p + vec3{std::cos(i * PI / 8) * r, 0, std::sin(i * PI / 8) * r}; if (room(q) == room(p) && !blocked(s.era, q) && !thicket(s.era, q.x, q.z)) { p = q; return true; } } return false;
}
// Where an item on the floor lies: on top of whatever is under it, no higher than one step.
vec3 Game::dropAt(int k) const {
    vec3 p{s.drop[k].x * .01f, 0, s.drop[k].z * .01f}; p.y = std::max(0.f, er[s.drop[k].e].w.topAt(p.x, p.z)); if (tallGrass(s.drop[k].e, p.x, p.z) && !(k >= FL_LOOSE && s.drop[k].k == IT_MUDA)) p.y += .42f; for (auto& b : er[s.drop[k].e].w.col) if (p.x > b.lo.x && p.x < b.hi.x && p.z > b.lo.z && p.z < b.hi.z && b.hi.y < .75f) p.y = std::max(p.y, b.hi.y); return p;
}
void Game::settleDrops() {  // the place may have changed since (a tree, a fallen wall)
    for (int k = 0; k < FL_N; k++) { auto& d = s.drop[k]; if (!s.fallen(k) || d.e != s.era) continue; vec3 p = dropAt(k); if ((blocked(d.e, p) || thicket(d.e, p.x, p.z)) && clear(p)) { d.x = (int)std::lround(p.x * 100); d.z = (int)std::lround(p.z * 100); } }
}
int Game::aimDrop(vec3 o, vec3 d, float reach, float& score) const {  // the item on the floor under the aim, or -1
    int hit = -1; for (int k = 0; k < FL_N; k++) if (s.fallen(k) && s.drop[k].e == s.era && fallK != k) { const bool pot = k >= FL_LOOSE && s.drop[k].k == IT_MUDA; const vec3 p = dropAt(k); const float r = k == FL_CELL ? .24f : .18f; AABB b; b.grow(p - vec3{r, .02f, r}); b.grow(p + vec3{r, pot ? .55f : k == FL_CELL ? .30f : .20f, r}); const float t = rayBox(o, d, b); if (t < 0 || t > 3 || t > reach + .12f) continue; if (t + .05f < score) score = t + .05f, hit = k; } return hit;
}
std::string Game::dropName(int k) const {
    if (k < FL_LOOSE) return ONE[k].name; const int v = s.drop[k].v; switch (s.drop[k].k) {
    case IT_MUDA: return trf("Muda de {}", {MUDA_NAME[v]}); case IT_FUSE: return trf("Fusível de {} A", {std::to_string(FUSE_A[v - 1])}); case IT_VISTO: return "Requisições assinadas";
    case IT_JUNTA: return MATERIAL[v - 1]; case IT_CARD: return "Cartão perfurado"; default: return "Pincel com tinta"; }
}
void Game::takeDrop(int k) {
    quiet(); if (k >= FL_LOOSE && s.drop[k].k == IT_JUNTA && s.junta == State::JUNTA_OK) { say("", "Outra junta. Esta pode ficar de reserva por mais vinte anos."); A.play(S_UI, .4f); return; }
    const std::string name = dropName(k); if (k == FL_CELL) { s.cell = CELL_HAND; s.hand = 1 + IT_CELL; A.play(S_HEAVY, .35f, 1.7f); }
    else if (k < FL_LOOSE) { (k == FL_SEED ? s.seed : k == FL_CRYS ? s.crystal : s.wire) = 1; A.play(S_PICK); }
    else { std::swap(carried(s.drop[k].k), s.drop[k].v); if (s.drop[k].k == IT_VISTO) facesDirty = true; A.play(s.drop[k].k == IT_VISTO || s.drop[k].k == IT_CARD ? S_PAGE : S_PICK); }  // whoever already carries one of the same kind leaves it in its place
    notify(name); changed();
}
void Game::stepDrop(float d) {
    if (fallK < 0) return; fallT += d; if (fallT < FALL_T) return; const int k = fallK, it = k < FL_LOOSE ? ONE[k].item : s.drop[k].k; fallK = -1; switch (it) {
    case IT_CELL: A.play(S_HEAVY, .30f, 1.9f); A.play(S_CLINK, .6f, .5f); break; case IT_WIRE: case IT_JUNTA: A.play(S_PICK, .8f, .6f); break; case IT_VISTO: case IT_CARD: A.play(S_PAGE, .8f); break; case IT_MUDA: A.play(S_PLANT, .5f); break;
    default: A.play(S_CLINK, .7f, it == IT_SEED || it == IT_FUSE ? 1.7f : it == IT_BRUSH ? .8f : 1.1f); }
}
void Game::dropItems(int e, std::vector<DynItem>& o) {
    for (int k = 0; k < FL_N; k++) { if (!s.fallen(k) || s.drop[k].e != e) continue; const float t = fallK == k ? sat(fallT / FALL_T) : 1, spin = (s.drop[k].x * 7 + s.drop[k].z * 3) * .01f; const vec3 q = dropAt(k); vec3 p = mix(fallP, q, t); if (t < 1) p.y = mixf(fallP.y, q.y, t * t); const mat4 M = translate(p) * rotY(spin + (1 - t) * 1.2f);  // lying on the floor, each time facing a different way
        const auto put = [&](int m, const mat4& L, float em = 1, bool sh = true, float worn = 0) { o.push_back({&part[m], L, {worn, 0, 0, 0}, em, sh}); }; const int v = s.drop[k].v;
        switch (k < FL_LOOSE ? ONE[k].item : s.drop[k].k) {
        case IT_CELL: put(P_CELL, M * translate({-.19f, .116f, 0}) * rotZ(-PI / 2)); break; case IT_SEED: put(P_SEED, M * translate({0, .026f, 0}) * rotZ(1.45f) * scale({1.5f, 1.5f, 1.5f}), .42f, false); break;
        case IT_CRYSTAL: put(P_CRYSTAL_L, M * translate({.09f, .045f, 0}) * rotZ(1.36f) * scale({.40f, .40f, .40f}), .42f, false); break; case IT_WIRE: put(P_WIRE, M, 1, true, .1f); break;
        case IT_MUDA: put(P_POT, M); put(P_MUDA1 + v - 1, M * translate({0, .185f, 0})); break; case IT_FUSE: put(P_FUSE, M); break; case IT_VISTO: put(P_FORMS, M); break; case IT_BRUSH: put(P_BRUSH, M * translate({0, -.210f, 0})); break;
        case IT_JUNTA: { const float z = .76f + .08f * v; put(P_GASKET, M * scale({z, 1, z})); break; }
        case IT_CARD: { const mat4 C = M * translate({0, .003f, 0}) * rotX(-PI / 2); put(P_CARD, C); for (int i = 0; i < 8; i++) if ((v - 1) >> (7 - i) & 1) put(P_HOLE, C * translate({(266 + i % 4 * 100 - 416) * .48f / 832, (407 - (376 + i / 4 * 72)) * .48f / 832, 0}), 1, false); break; } } }
}
