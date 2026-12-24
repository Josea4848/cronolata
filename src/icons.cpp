// Controller buttons drawn in the middle of text. Each one is a letter in Unicode's private use area,
// so any hint written with icon(IC_A) comes out with the button, and the text width already accounts for it.
#include <cmath>
#include "render.hpp"

std::string icon(int k) { const uint32_t u = 0xE000 + k; return {(char)(0xE0 | u >> 12), (char)(0x80 | (u >> 6 & 63)), (char)(0x80 | (u & 63))}; }
int iconOf(uint32_t u) { return u >= 0xE000 && u < 0xE000u + IC_N ? (int)(u - 0xE000) : -1; }
float iconWidth(int k) { return k == IC_LB || k == IC_RB ? 1.62f : k == IC_LT || k == IC_RT ? 1.46f : 1.24f; }

// x is the left of the icon and cy the middle of the capitals. On the Tin's screen (term) everything takes the text color, because the phosphor has a single color.
void Draw2D::button(float x, float cy, float s, int k, vec3 c, float a) {
    const vec3 ink = term ? vec3{.008f, .030f, .014f} : vec3{.045f, .055f, .060f}, pale = term ? c : vec3{.93f, .90f, .80f}, dim = term ? c * .35f : vec3{.36f, .38f, .37f}, hot = term ? c : vec3{1, .76f, .26f};
    const float W = iconWidth(k) * s, cx = x + W / 2, R = .56f * s;
    // Top and bottom corners with radii of their own, without overlapping pieces: when transparent, the seam would show.
    auto slab = [&](float hw, float y0, float y1, float rt, float rb, vec3 q) {
        const float x0 = cx - hw, x1 = cx + hw; quad(x0, y0, x0 + rt, y0 + rt, {-1, -1}, {0, 0}, q, a, 4); quad(x1 - rt, y0, x1, y0 + rt, {0, -1}, {1, 0}, q, a, 4); rect(x0 + rt, y0, x1 - rt, y0 + rt, q, a);
        rect(x0, y0 + rt, x1, y1 - rb, q, a); quad(x0, y1 - rb, x0 + rb, y1, {-1, 0}, {0, 1}, q, a, 4); quad(x1 - rb, y1 - rb, x1, y1, {0, 0}, {1, 1}, q, a, 4); rect(x0 + rb, y1 - rb, x1 - rb, y1, q, a); };
    auto word = [&](const char* t, float z, vec3 q) { const bool tm = term; term = false; text(cx, cy - .72f * z * s, z * s, t, q, 1, a, true); term = tm; };
    static const char* NAME[] = {"A", "B", "X", "Y", "LB", "RB", "LT", "RT"}; static const vec3 FACE[4] = {{.50f, .80f, .32f}, {.95f, .40f, .33f}, {.42f, .68f, .98f}, {.98f, .80f, .28f}};
    if (k <= IC_Y) { dot(cx, cy, R, ink, a); dot(cx, cy, R * .90f, term ? c : FACE[k], a); word(NAME[k], .80f, ink); return; }
    if (k <= IC_RT) { const bool tr = k >= IC_LT; const float hw = W / 2 - .07f * s, h = (tr ? .54f : .44f) * s, e = .055f * s, rt = (tr ? .40f : .20f) * s, rb = (tr ? .12f : .20f) * s; slab(hw, cy - h, cy + h, rt, rb, ink); slab(hw - e, cy - h + e, cy + h - e, rt - e, rb - e, pale); word(NAME[k], .66f, ink); return; }
    dot(cx, cy, R, ink, a); const float w = .075f * s;
    switch (k) {
    case IC_VIEW: dot(cx, cy, R * .90f, pale, a); frame(cx - .27f * s, cy - .23f * s, cx + .10f * s, cy + .08f * s, w, ink, a); rect(cx - .12f * s, cy - .10f * s, cx + .28f * s, cy + .24f * s, pale, a); frame(cx - .10f * s, cy - .08f * s, cx + .27f * s, cy + .23f * s, w, ink, a); break;
    case IC_MENU: dot(cx, cy, R * .90f, pale, a); for (int i = -1; i < 2; i++) rect(cx - .25f * s, cy + i * .17f * s - w / 2, cx + .25f * s, cy + i * .17f * s + w / 2, ink, a); break;
    case IC_L3: case IC_R3: dot(cx, cy, R * .90f, pale, a); word(k == IC_L3 ? "L3" : "R3", .56f, ink); break;
    case IC_L: case IC_R: circle(cx, cy, R * .80f, .07f * s, pale, a, 32); word(k == IC_L ? "L" : "R", .66f, pale); break;
    default: {  // D-pad: the arms that count are lit
        const float b = .13f * s, l = .43f * s; const bool all = k == IC_PAD; auto on = [&](int d) { return all || k == d || (k == IC_PADV && (d == IC_UP || d == IC_DOWN)) || (k == IC_PADH && (d == IC_LEFT || d == IC_RIGHT)) ? (all ? pale : hot) : dim; };
        rect(cx - b, cy - l, cx + b, cy - b, on(IC_UP), a); rect(cx - b, cy + b, cx + b, cy + l, on(IC_DOWN), a); rect(cx - l, cy - b, cx - b, cy + b, on(IC_LEFT), a); rect(cx + b, cy - b, cx + l, cy + b, on(IC_RIGHT), a); rect(cx - b, cy - b, cx + b, cy + b, all ? pale : dim, a); } }
}
