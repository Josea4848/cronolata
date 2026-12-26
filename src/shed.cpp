// Workshop windows: a factory wall of small panes in thin iron, with a sash that pivots at mid-height and the repairs of whoever had no glass at hand.
#include "build.hpp"
using namespace pal;

void Build::shedWindow(int ax, float c, float a0, float a1, float y0, float y1) {
    const vec3 r = ax ? vec3{0, 0, 1} : vec3{1, 0, 0}, up{0, 1, 0}, n = cross(r, up); push(basis(r, up, n, ax ? vec3{c, 0, 0} : vec3{0, 0, c}));
    const int nx = std::max(4, (int)std::lround((a1 - a0) / .38f)), ny = std::max(4, (int)std::lround((y1 - y0) / .40f)); const float dx = (a1 - a0) / nx, dy = (y1 - y0) / ny; const vec3 iron = n89 ? vec3{.30f, .19f, .12f} : n40 ? vec3{.27f, .28f, .22f} : vec3{.16f, .21f, .19f}; const auto metal = [&] { mat(iron, M_PAINTMETAL, n89 ? .85f : .5f, 0, 0, n89 ? 1.f : .35f); };
    const auto X = [&](float i) { return a0 + i * dx; }; const auto Y = [&](float j) { return y0 + j * dy; };
    // The sash: the middle columns of the second and third rows from the top turn around their own middle
    const int s0 = nx / 2 - (nx > 7 ? 2 : 1), s1 = nx / 2 + (nx > 7 ? 2 : 1), t0 = ny - 3, t1 = ny - 1; const float open = n57 || nice ? .34f : n77 ? .10f : .52f, ym = Y((t0 + t1) / 2.f); const auto sash = [&](int i, int j) { return i >= s0 && i < s1 && j >= t0 && j < t1; };
    const auto pane = [&](int i, int j) {
        const float x0 = X(i) + .010f, x1 = X(i + 1) - .010f, b = Y(j) + .010f, t = Y(j + 1) - .010f, h = hash21(i * 7 + j, 31 + ax * 5), z = .004f * (hash21(i, j + 50) - .5f);
        if (ruin && h < .62f) { if (hash21(i, j + 9) < .55f) { mat({.72f, .84f, .78f}, M_GLASS, .22f); const float f = hash21(i, j + 3), q = b + (t - b) * (.2f + .5f * hash21(i + 5, j)); quad({x0, b, z}, {x1, b, z}, {mixf(x0, x1, f), q, z}, {x0, b + (q - b) * .4f, z}); quad({x0, b + (q - b) * .4f, z - .001f}, {mixf(x0, x1, f), q, z - .001f}, {x1, b, z - .001f}, {x0, b, z - .001f}); } return; }
        if (h > .985f) { mat({.56f, .42f, .27f}, M_PAINT, .95f, 0, 0, .4f); box({(x0 + x1) / 2, (b + t) / 2, z}, {x1 - x0 + .012f, t - b + .012f, .006f}, 0); mat({.72f, .62f, .40f}, M_PAINT, .5f); for (int k = -1; k <= 1; k += 2) box({(x0 + x1) / 2, (b + t) / 2 + k * (t - b) * .46f, z}, {x1 - x0 + .015f, .030f, .008f}, 0); return; }  // cardboard and tape
        if (h > .965f) { mat({.70f, .56f, .38f}, M_WOOD, .8f); box({(x0 + x1) / 2, (b + t) / 2, z}, {x1 - x0 + .010f, t - b + .010f, .010f}, 0); return; }  // a piece of plywood
        mat(h > .72f ? vec3{.62f, .74f, .62f} : h > .5f ? vec3{.74f, .86f, .80f} : vec3{.80f, .91f, .87f}, M_GLASS, h > .72f ? .35f : .12f); quad({x0, b, z}, {x1, b, z}, {x1, t, z}, {x0, t, z});
    };
    metal(); const float e = .035f; boxLH({a0, y0, -e}, {a0 + .040f, y1, e}); boxLH({a1 - .040f, y0, -e}, {a1, y1, e}); boxLH({a0, y0, -e}, {a1, y0 + .040f, e}); boxLH({a0, y1 - .040f, -e}, {a1, y1, e});
    for (int i = 1; i < nx; i++) { const bool cut = i > s0 && i < s1, wide = i == s0 || i == s1; const float w = wide ? .019f : .0095f, d = wide ? .026f : .016f; if (cut) { boxLH({X(i) - w, y0, -d}, {X(i) + w, Y(t0), d}); boxLH({X(i) - w, Y(t1), -d}, {X(i) + w, y1, d}); } else boxLH({X(i) - w, y0, -d}, {X(i) + w, y1, d}); }
    for (int j = 1; j < ny; j++) { const bool cut = j > t0 && j < t1, wide = j == t0 || j == t1; const float w = wide ? .019f : .0095f, d = wide ? .026f : .016f; if (cut) { boxLH({a0, Y(j) - w, -d}, {X(s0), Y(j) + w, d}); boxLH({X(s1), Y(j) - w, -d}, {a1, Y(j) + w, d}); } else boxLH({a0, Y(j) - w, -d}, {a1, Y(j) + w, d}); }
    for (int i = 0; i < nx; i++) for (int j = 0; j < ny; j++) if (!sash(i, j)) pane(i, j);
    push(translate({0, ym, 0}) * rotX(open) * translate({0, -ym, 0})); metal(); const float b = Y(t0) + .022f, t = Y(t1) - .022f, l = X(s0) + .022f, q = X(s1) - .022f; boxLH({l, b, -.016f}, {l + .024f, t, .016f}); boxLH({q - .024f, b, -.016f}, {q, t, .016f}); boxLH({l, b, -.016f}, {q, b + .024f, .016f}); boxLH({l, t - .024f, -.016f}, {q, t, .016f}); for (int i = s0 + 1; i < s1; i++) boxLH({X(i) - .0095f, b, -.014f}, {X(i) + .0095f, t, .014f}); for (int j = t0 + 1; j < t1; j++) boxLH({l, Y(j) - .0095f, -.014f}, {q, Y(j) + .0095f, .014f}); for (int i = s0; i < s1; i++) for (int j = t0; j < t1; j++) pane(i, j); pop();
    // Pivots, and the chain that opens it from the floor
    const float in = -1; /* indoors is at the back of this plane, on both walls */ steel(); for (float x : {X(s0), X(s1)}) cyl({x - .03f, ym, 0}, {x + .03f, ym, 0}, .014f, .014f, 10); if (!ruin) { const float cx = X(s1) - .30f; tube({{cx, b + .02f, in * std::sin(open) * (t - b) / 2}, {cx + .01f, b - .30f, in * .10f}, {cx, y0 + .10f, in * .06f}}, .0045f, 5); mat(brass, M_BRASS, .4f, 1); torus({cx, y0 + .075f, in * .06f}, {0, 0, 1}, .022f, .004f, 14, 6); }
    // Concrete sill with a drip edge, and the steel lintel
    mat(n89 ? vec3{.42f, .37f, .30f} : vec3{.58f, .57f, .53f}, M_CONCRETE, .9f); boxLH({a0 - .10f, y0 - .09f, -.26f}, {a1 + .10f, y0, .26f}, .008f); mat(iron, M_PAINTMETAL, .6f, 0, 0, .5f); for (int k = -1; k <= 1; k += 2) boxLH({a0 - .14f, y1, k > 0 ? .150f : -.166f}, {a1 + .14f, y1 + .14f, k > 0 ? .166f : -.150f}); pop();
    const auto P = [&](float a, float y, float z) { return ax ? vec3{c + z, y, a} : vec3{a, y, c + z}; }; col(P(a0, y0, -.1f), P(a1, y1, .1f));
}
