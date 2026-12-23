// O que ficou guardado: papéis, fitas, projetores, e a parte fixa dos aparelhos dos puzzles (fusível, bastidor, vácuo).
#include "archive.hpp"
#include "build.hpp"
#include "toys.hpp"

static const vec3 HAMMER{.34f, .40f, .37f}, GREY{.56f, .58f, .55f}, BAK{.10f, .09f, .085f};

// ---- Peças ----
// Gravador de rolo: caixa forrada, tampo de alumínio, dois carretéis (o disco que gira é P_REEL) e teclas de marfim.
void Props::tapeDeck(vec3 p, float yaw, bool dead) {
    push(translate(p) * rotY(yaw)); mat(dead ? vec3{.30f, .24f, .18f} : vec3{.52f, .20f, .13f}, M_FABRIC, .7f); rbox({0, .055f, 0}, {.36f, .11f, .30f}, .016f, 3); mat({.72f, .72f, .68f}, M_METAL, .32f, 1); box({0, .113f, 0}, {.33f, .006f, .27f}, .002f);
    for (int k = -1; k <= 1; k += 2) { chrome(); cyl({k * .078f, .116f, -.035f}, {k * .078f, .136f, -.035f}, .008f, .006f, 10); } mat(BAK, M_PAINT, .4f); rbox({0, .124f, .058f}, {.10f, .020f, .034f}, .006f, 2); mat({.30f, .16f, .08f}, M_PAINT, .35f); for (int k = -1; k <= 1; k += 2) box({k * .058f, .127f, .022f}, {.052f, .007f, .0008f}, 0);
    for (int i = 0; i < 5; i++) { mat(i == 4 ? red : cream, M_PAINT, .3f); rbox({-.108f + i * .031f, .122f, .108f}, {.026f, .014f, .034f}, .004f, 2); } knob3(vec3{.075f, .116f, .108f}); knob3(vec3{.125f, .116f, .108f}); chrome(); tube({{-.12f, .06f, .151f}, {-.12f, .06f, .172f}, {.12f, .06f, .172f}, {.12f, .06f, .151f}}, .006f, 6); pop();
}
void Props::knob3(vec3 c) { mat(BAK, M_PAINT, .35f); cyl(c, c + vec3{0, .016f, 0}, .016f, .013f, 14); mat(cream, M_PAINT, .5f); box(c + vec3{0, .0165f, .007f}, {.003f, .001f, .010f}, 0); }
// Projetor de 16 mm no tripé, com a lente virada para +z.
void Props::projector(vec3 p, float yaw, float em) {
    push(translate(p) * rotY(yaw)); mat(BAK, M_PAINTMETAL, .4f); for (int k = 0; k < 3; k++) { const float a = k * 2 * PI / 3 + PI / 6; cyl({std::sin(a) * .30f, 0, std::cos(a) * .30f}, {std::sin(a) * .05f, .90f, std::cos(a) * .05f}, .014f, .018f, 8); } mat(wood, M_WOOD, .45f); box({0, .915f, 0}, {.34f, .03f, .52f}, .006f);
    mat(HAMMER, M_PAINTMETAL, .4f); rbox({0, 1.06f, -.02f}, {.17f, .26f, .30f}, .02f, 3); rbox({.02f, 1.06f, -.20f}, {.20f, .22f, .12f}, .04f, 3); mat(BAK, M_PAINT, .7f, 0, 0, 0); for (int i = 0; i < 5; i++) box({.02f, .98f + i * .036f, -.262f}, {.13f, .012f, .004f}, 0);
    chrome(); cyl({0, 1.10f, .13f}, {0, 1.10f, .22f}, .040f, .036f, 20); cyl({0, 1.10f, .22f}, {0, 1.10f, .25f}, .046f, .046f, 20, true); mat({.75f, .88f, 1}, M_PAINT, .05f, 0, em * 1.6f, 0); disc({0, 1.10f, .2512f}, {0, 0, 1}, .034f, 20);
    mat(HAMMER, M_PAINTMETAL, .4f); for (int k = -1; k <= 1; k += 2) { tube({{-.09f, 1.16f, k * .05f}, {-.10f, 1.28f, k * .14f}, {-.10f, 1.37f, k * .20f}}, .010f, 7); chrome(); cyl({-.11f, 1.37f, k * .20f}, {-.145f, 1.37f, k * .20f}, .012f, .010f, 10); mat(HAMMER, M_PAINTMETAL, .4f); } mat({.12f, .08f, .05f}, M_PAINT, .3f); tube({{-.13f, 1.26f, .27f}, {-.12f, 1.17f, .12f}, {-.10f, 1.02f, .10f}, {-.12f, 1.17f, -.06f}, {-.13f, 1.27f, -.13f}}, .004f, 5);
    for (int i = 0; i < 3; i++) { mat(i ? cream : red, M_PAINT, .3f); cyl({.086f, 1.0f, -.08f + i * .06f}, {.10f, 1.0f, -.08f + i * .06f}, .014f, .012f, 10); } pop();
}
// Tela de tripé, 1,30 x 1,00 m, virada para +z. torn: rasgada.
void Props::filmScreen(vec3 p, float yaw, bool torn) {
    push(translate(p) * rotY(yaw)); mat(BAK, M_PAINTMETAL, .4f); for (int k = 0; k < 3; k++) { const float a = k * 2 * PI / 3 + PI; cyl({std::sin(a) * .42f, 0, std::cos(a) * .42f - .05f}, {0, .55f, -.05f}, .012f, .012f, 8); } steel(); cyl({0, .35f, -.05f}, {0, 2.05f, -.05f}, .015f, .013f, 10); mat({.30f, .34f, .32f}, M_PAINTMETAL, .4f); cyl({-.69f, .86f, 0}, {.69f, .86f, 0}, .042f, .042f, 14); cyl({-.66f, 1.93f, 0}, {.66f, 1.93f, 0}, .014f, .014f, 10); chrome(); cyl({0, 1.98f, -.045f}, {0, 1.93f, 0}, .008f, .008f, 6);
    if (!torn) { mat({.90f, .90f, .86f}, M_FABRIC, .8f, 0, 0, .15f); box({0, 1.40f, 0}, {1.30f, 1.04f, .006f}, 0); mat(BAK, M_FABRIC, .9f, 0, 0, 0); for (int k = -1; k <= 1; k += 2) { box({k * .632f, 1.40f, .0036f}, {.036f, 1.04f, .001f}, 0); box({0, 1.40f + k * .502f, .0036f}, {1.30f, .036f, .001f}, 0); } }
    else { mat({.52f, .48f, .38f}, M_FABRIC, .95f); for (int i = 0; i < 9; i++) { const float x = -.65f + i * 1.30f / 9, h = .35f + .65f * hash21(i, 77); quad({x, 1.92f, 0}, {x, 1.92f - h, .03f * std::sin(i * 2.f)}, {x + 1.30f / 9, 1.92f - h * .86f, .03f * std::sin(i * 2.f + 2)}, {x + 1.30f / 9, 1.92f, 0}); quad({x + 1.30f / 9, 1.92f, -.002f}, {x + 1.30f / 9, 1.92f - h * .86f, .03f * std::sin(i * 2.f + 2) - .002f}, {x, 1.92f - h, .03f * std::sin(i * 2.f) - .002f}, {x, 1.92f, -.002f}); } } pop();
}
// Caixa de fusível aberta: base de louça, duas garras, plaqueta. state: 0 novo, 1 queimado, 2 trocado, 3 ferrugem.
void Props::fuseBox(vec3 p, vec3 n, int state) {
    const bool old = state == 3; push(onWall(p, n)); mat(old ? vec3{.42f, .26f, .16f} : HAMMER, M_PAINTMETAL, .45f); box({0, 0, .01f}, {.40f, .50f, .02f}, .004f); for (int k = -1; k <= 1; k += 2) { box({k * .193f, 0, .06f}, {.014f, .50f, .10f}, .003f); box({0, k * .243f, .06f}, {.40f, .014f, .10f}, .003f); }
    push(translate({-.20f, 0, .11f}) * rotY(-1.95f)); box({.20f, 0, 0}, {.40f, .50f, .014f}, .004f); mat({1, 1, 1}, M_DECAL, .6f, 0, 0, old ? 1.f : .3f); if (!old) decal({.20f, .06f, -.0085f}, {0, 0, -1}, {0, 1, 0}, .30f, .30f, T_FUSE, {state ? .5f : 0, 0}, {state ? 1.f : .5f, 1}); pop();
    mat({.86f, .84f, .78f}, M_TILE, .3f); rbox({0, .02f, .04f}, {.24f, .34f, .04f}, .012f, 3); mat({.75f, .50f, .24f}, M_BRASS, .35f, 1); for (int k = -1; k <= 1; k += 2) { for (int j = -1; j <= 1; j += 2) box({j * .026f, .02f + k * .105f, .085f}, {.006f, .05f, .055f}, .001f); box({0, .02f + k * .105f, .062f}, {.052f, .05f, .006f}, 0); tube({{0, .02f + k * .13f, .06f}, {0, .02f + k * .19f, .05f}, {.0f, k * .25f, .04f}}, .008f, 6); }
    if (!old) { const bool dead = state == 1; mat({.75f, .50f, .24f}, M_BRASS, .3f, 1); for (int k = -1; k <= 1; k += 2) cyl({0, .02f + k * .078f, .092f}, {0, .02f + k * .128f, .092f}, .0215f, .0215f, 16); mat(dead ? vec3{.05f, .04f, .035f} : vec3{.80f, .92f, .90f}, dead ? M_PAINT : M_GLASS, dead ? .35f : .1f, 0, 0, dead ? .5f : 0); cyl({0, -.058f, .092f}, {0, .098f, .092f}, .0185f, .0185f, 16, false); if (!dead) { mat({.5f, .5f, .48f}, M_METAL, .4f, 1); cyl({0, -.058f, .092f}, {0, .098f, .092f}, .0016f, .0016f, 5, false); } } pop();
}
// Manômetro grande com o volante da válvula embaixo. O ponteiro e o volante são P_NEEDLE e P_HANDWHEEL (Game::puzzleItems).
void Props::vacuumGauge(vec3 p, vec3 n, const char* tag, bool dead) {
    push(onWall(p, n)); steel(); cyl({0, 0, 0}, {0, 0, .075f}, .235f, .235f, 40); chrome(); torus({0, 0, .078f}, {0, 0, 1}, .225f, .013f, 44, 8); mat(dead ? vec3{.46f, .40f, .28f} : vec3{.93f, .90f, .80f}, M_PAINT, .5f, 0, 0, dead ? 1.f : .15f); disc({0, 0, .0765f}, {0, 0, 1}, .216f, 44);
    auto arc = [&](float a0, float a1, vec3 c) { mat(c, M_PAINT, .6f, 0, 0, 0); for (int i = 0; i < 12; i++) { const float a = mixf(a0, a1, i / 12.f), b = mixf(a0, a1, (i + 1) / 12.f); auto P = [](float t, float r) { return vec3{std::sin(t) * r, std::cos(t) * r, .0772f}; }; quad(P(a, .176f), P(b, .176f), P(b, .206f), P(a, .206f)); } }; if (!dead) { arc(-.85f, .05f, {.12f, .45f, .22f}); arc(.90f, 1.75f, {.74f, .13f, .09f}); }
    mat({.10f, .10f, .10f}, M_PAINT, .6f, 0, 0, 0); for (int i = 0; i <= 20; i++) { const float a = mixf(-1.95f, 1.95f, i / 20.f); push(rotZ(-a)); box({0, .185f, .0776f}, {i % 5 ? .003f : .006f, i % 5 ? .022f : .038f, .0006f}, 0); pop(); } if (!dead) { push(translate({0, -.10f, .0772f})); letters2(tag, .062f); pop(); }
    if (dead) { mat({.12f, .08f, .06f}, M_PAINT, .5f); push(translate({.05f, -.19f, .079f}) * rotZ(1.3f)); box({0, .05f, 0}, {.010f, .16f, .003f}, 0); pop(); }
    mat({.55f, .56f, .52f}, M_PAINTMETAL, .45f); cyl({0, -.24f, .05f}, {0, -.46f, .05f}, .030f, .030f, 14); rbox({0, -.54f, .06f}, {.15f, .17f, .13f}, .02f, 3); cyl({0, -.62f, .05f}, {0, -1.42f, .05f}, .030f, .030f, 14); mat(mustard, M_PAINTMETAL, .4f); for (float y : {-.44f, -.64f}) cyl({0, y - .012f, .05f}, {0, y + .012f, .05f}, .050f, .050f, 16); steel(); cyl({0, -.54f, .12f}, {0, -.54f, .17f}, .014f, .014f, 10); if (dead) { mat({.42f, .24f, .14f}, M_METAL, .8f, .6f); torus({0, -.54f, .175f}, {0, 0, 1}, .115f, .011f, 28, 8); } pop();
}
void Props::letters2(const char* t, float h) { const Mat old = m; mat({.10f, .10f, .10f}, M_PAINT, .6f, 0, 0, 0); const float s = h * .5f, w = h * .10f; auto seg = [&](float x0, float y0, float x1, float y1) { const float dx = x1 - x0, dy = y1 - y0, l = std::sqrt(dx * dx + dy * dy); push(translate({(x0 + x1) / 2, (y0 + y1) / 2, 0}) * rotZ(std::atan2(dy, dx))); box({0, 0, .0003f}, {l + w, w, .0008f}, 0); pop(); };
    if (*t == 'A') { seg(-s * .62f, -s, 0, s); seg(0, s, s * .62f, -s); seg(-s * .36f, -s * .25f, s * .36f, -s * .25f); } else if (*t == 'B') { seg(-s * .5f, -s, -s * .5f, s); seg(-s * .5f, s, s * .3f, s); seg(-s * .5f, 0, s * .4f, 0); seg(-s * .5f, -s, s * .3f, -s); seg(s * .3f, s, s * .4f, s * .5f); seg(s * .4f, s * .5f, s * .3f, 0); seg(s * .4f, 0, s * .52f, -s * .5f); seg(s * .52f, -s * .5f, s * .3f, -s); } else { seg(s * .5f, s * .7f, s * .1f, s); seg(s * .1f, s, -s * .4f, s * .6f); seg(-s * .4f, s * .6f, -s * .5f, 0); seg(-s * .5f, 0, -s * .4f, -s * .6f); seg(-s * .4f, -s * .6f, s * .1f, -s); seg(s * .1f, -s, s * .5f, -s * .7f); } m = old; }

// ---- Colocação ----
void Build::archive() {
    const Rng keepG = g; const float R = PI / 2; static const vec3 L{1, 0, 0};
    // Fitas
    for (int i = 0; i < TP_N; i++) { const TapeSpot& t = TAPE_AT[i]; if (t.era != e) continue; tapeDeck(t.p, t.yaw, n40); act(A_TAPE, i, t.p + vec3{0, .08f, 0}, {.40f, .26f, .38f}, "Ouvir gravação"); }
    if (n57) { crate({13.72f, 0, 16.92f}, 0, {.50f, .72f, .46f}, {.66f, .48f, .28f}); colC({13.72f, .36f, 16.92f}, {.52f, .72f, .48f}); }  // caixote da estufa, embaixo do gravador
    if (n40) { crate({4.62f, 0, 2.62f}, .3f, {.52f, .50f, .44f}, {.40f, .32f, .20f}); colC({4.62f, .25f, 2.62f}, {.60f, .5f, .56f}); }
    // Projetores: o do saguão em 1957, o do laboratório em 1977
    for (int i = 0; i < FM_VALDIR; i++) { const FilmSpot& f = FILM_AT[i]; const bool rot = f.era == E77 && n89; if (f.era != e && !rot) continue; projector(f.p, f.yaw, rot ? 0 : 1); solid(f.p, f.yaw, {.46f, 1.4f, .60f}); filmScreen(f.scr, f.yaw + PI, rot); solid(f.scr, f.yaw, {1.36f, 1.95f, .22f}); if (!rot) { act(A_FILM, i, f.p + vec3{0, 1.12f, 0}, {.50f, .70f, .60f}, "Ligar projetor"); } else gag(G_PROJ, f.p + vec3{0, 1.1f, 0}, {.5f, .7f, .6f}, "Olhar projetor"); }
    // Papéis
    const auto flat = [&](int id, vec3 p, float yaw, const char* l) { note(id, p, {0, 1, 0}, {std::sin(yaw), 0, -std::cos(yaw)}, l); };
    if (n57) {
        flat(N_BORNES, {-6.75f, .925f, 10.86f}, 1.45f, "Ler tabela"); flat(N_PEND, {-4.80f, .845f, -5.45f}, .15f, "Ler lista"); flat(N_MINIST, {11.56f, .802f, -11.33f}, PI + .12f, "Ler carta"); flat(N_CAPELA, {8.90f, .93f, 6.72f}, PI + .15f, "Ler recorte"); openBook({-9.98f, .932f, -9.62f}, .25f, .15f, {.16f, .22f, .34f}); act(A_NOTE, N_CADERNO, {-9.98f, .98f, -9.62f}, {.36f, .20f, .30f}, "Ler caderno");
    }
    if (n77) { const mat4 T = translate(vec3{-4.25f, 0, -6.95f}) * rotY(.30f); const vec3 q = xpoint(T, {-.30f, .768f, .20f}); flat(N_MANUAL, q, -.30f, "Ler manual"); }
    if (n89) {
        { const mat4 T = translate(vec3{-5.2f, 0, -1.1f}) * rotY(.25f); const vec3 q = xpoint(T, {std::sin(-.35f) * 1.485f, 1.086f, std::cos(-.35f) * 1.485f}); push(translate(q) * rotY(.25f - .35f) * rotX(-R)); mat({.72f, .66f, .50f}, M_PAINT, .9f); box({0, 0, .004f}, {.30f, .40f, .008f}, 0); mat({1, 1, 1}, M_DECAL, .9f, 0, 0, .6f); decal({0, 0, .0085f}, {0, 0, 1}, {0, 1, 0}, .30f, .40f, T_JORNAL); pop(); act(A_NOTE, N_JORNAL, q + vec3{0, .05f, 0}, {.42f, .20f, .42f}, "Ler jornal"); }
        flat(N_COMISSAO, {12.3f, .815f, -10.72f}, PI - .25f, "Ler relatório"); flat(N_CARTA, {-6.75f, .925f, 11.25f}, 1.6f, "Ler carta");
    }
    // Circuito 7, no laboratório
    { const vec3 p{-13.35f, 1.52f, -15.82f}; const int st = n57 || fim ? 0 : n77 ? s.fuseIn ? 2 : 1 : 3; if (!n40) { fuseBox(p, {0, 0, 1}, st); mat({.55f, .56f, .52f}, M_PAINTMETAL, .45f); cyl(p + vec3{0, .25f, .04f}, {p.x, 3.55f, p.z + .04f}, .016f, .016f, 8); cyl(p + vec3{0, -.25f, .04f}, {p.x, .30f, p.z + .04f}, .016f, .016f, 8); const vec3 c = p + vec3{0, 0, .12f}, z{.46f, .56f, .30f}; if (n77) act(A_FUSEBOX, 0, c, z, "Caixa de fusível"); else if (!fim) look(n57 ? K_FUSIVEL57 : K_FUSIVEL89, c, z, "Examinar caixa de fusível"); } }
    // Bastidor 2: em 1957 a régua de bornes está à mostra; depois, tampa parafusada
    if (!ruin) { const vec3 p{4.866f, 1.36f, -12.7f}; mat({.20f, .24f, .22f}, M_PAINTMETAL, .45f); box(p + vec3{.004f, 0, 0}, {.03f, .50f, .64f}, .006f); if (n57) { screen(p + vec3{-.0125f, 0, 0}, {-1, 0, 0}, {0, 1, 0}, .56f, .42f, ST_RELAY, T_I_RELAY, .38f); station(ST_RELAY, p + vec3{-.016f, 0, 0}, {-1, 0, 0}, {0, 1, 0}, .56f, .42f); act(A_STATION, ST_RELAY, p + vec3{-.10f, 0, 0}, {.24f, .52f, .66f}, "Mexer nos bornes"); } else { mat({.42f, .46f, .43f}, M_PAINTMETAL, .42f); box(p + vec3{-.016f, 0, 0}, {.012f, .44f, .58f}, .004f); chrome(); for (int a = -1; a <= 1; a += 2) for (int b = -1; b <= 1; b += 2) sphere(p + vec3{-.023f, a * .195f, b * .262f}, {.004f, .010f, .010f}, 8); } }
    // Vácuo: três manômetros grandes e três volantes
    if (!n40) { static const char* const T[3] = {"A", "B", "C"}; static const char* const LB[3] = {"Girar volante A", "Girar volante B", "Girar volante C"}; for (int k = 0; k < 3; k++) { const vec3 p{-5.85f, 1.42f, -14.0f - k * .9f}; vacuumGauge(p, L, T[k], n89); if (n77) act(A_VALVE, k, p + vec3{.17f, -.54f, 0}, {.34f, .36f, .40f}, LB[k]); } if (!fim && !n77) look(n57 ? K_MANO57 : K_MANO89, {-5.72f, 1.36f, -14.9f}, {.34f, .60f, 2.3f}, "Ver manômetros"); if (n77) look(K_MANO77, {-5.74f, 1.44f, -14.9f}, {.24f, .5f, 2.3f}, "Ver manômetros"); }
    g = keepG;
}
