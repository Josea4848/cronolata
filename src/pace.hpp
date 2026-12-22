// Ritmo dos quadros: entrega ao jogo um passo de tempo uniforme, sem perder o relógio real.
#pragma once
#include <algorithm>

struct Pace {
    float h[9] = {}, lag = 0; int n = 0;
    void reset() { n = 0; lag = 0; }
    float next(float real) {
        real = std::min(real, .05f); h[n++ % 9] = real; int k = std::min(n, 9); float s[9] = {}; for (int i = 0; i < k; i++) { int j = i; for (; j > 0 && s[j - 1] > h[i]; j--) s[j] = s[j - 1]; s[j] = h[i]; } float med = s[k / 2];
        if (n < 5 || real > med * 2.5f + .004f) { lag = 0; return real; }  // engasgo de verdade: aceita o salto
        float d = std::clamp(med + lag * .12f, 0.f, .05f); lag += real - d; return d;
    }
};
