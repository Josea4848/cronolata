// Frame pacing: gives the game an even time step without losing the real clock.
#pragma once
#include <algorithm>

struct Pace {
    static constexpr float SLOW = .15f, STEP = .05f;  // below 7 frames per second the game slows down; the rules never advance more than STEP at a time, so a slow computer takes several steps for each picture
    float h[9] = {}, lag = 0; int n = 0;
    void reset() { n = 0; lag = 0; }
    float next(float real) {
        real = std::min(real, SLOW); h[n++ % 9] = real; int k = std::min(n, 9); float s[9] = {}; for (int i = 0; i < k; i++) { int j = i; for (; j > 0 && s[j - 1] > h[i]; j--) s[j] = s[j - 1]; s[j] = h[i]; } float med = s[k / 2];
        if (n < 5 || real > med * 2.5f + .004f) { lag = 0; return real; }  // a real stutter: accept the jump
        float d = std::clamp(med + lag * .12f, 0.f, SLOW); lag += real - d; return d;
    }
};
