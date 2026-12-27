// A talking machine of the seventies: linear prediction, twelve reflection coefficients a frame, and a buzz on fixed notes in place of the voice.
// robot NOTES HOLD FLAT < s16 mono 10 kHz > the same     NOTES: hertz, commas;  HOLD: how many 10 ms frames each sound is frozen for;  FLAT: 0 keeps the loudness of the voice, 1 makes every sound equally loud
// tools/voices.py builds and runs it.
#include <algorithm>
#include <cmath>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <sstream>
#include <string>
#include <vector>
int main(int, char** av) {
    const int R = 10000, HOP = 100, WIN = 300, P = 12; std::vector<double> notes; { std::stringstream s(av[1]); std::string n; while (std::getline(s, n, ',')) notes.push_back(atof(n.c_str())); }
    const int hold = atoi(av[2]); const double flat = atof(av[3]); std::vector<double> x; int16_t v; while (fread(&v, 2, 1, stdin) == 1) x.push_back(v / 32768.); const int N = (int)x.size(), F = N / HOP; if (F < 2) return 1;
    struct Frame { double k[P + 1] = {}, g = 0, voiced = 0; }; std::vector<Frame> f(F); double top = 0;
    for (int i = 0; i < F; i++) {
        double w[WIN], r[P + 1]; const int c = i * HOP + HOP / 2 - WIN / 2; auto at = [&](int n) { return n < 0 || n >= N ? 0. : x[n]; };
        for (int n = 0; n < WIN; n++) w[n] = (at(c + n) - .92 * at(c + n - 1)) * (.54 - .46 * std::cos(2 * M_PI * n / (WIN - 1)));
        for (int l = 0; l <= P; l++) { r[l] = 0; for (int n = l; n < WIN; n++) r[l] += w[n] * w[n - l]; } r[0] = r[0] * 1.0005 + 1e-9;
        double a[P + 1] = {1}, E = r[0]; for (int m = 1; m <= P; m++) { double s = r[m]; for (int j = 1; j < m; j++) s += a[j] * r[m - j]; const double k = -s / E; f[i].k[m] = k; double b[P + 1]; for (int j = 1; j < m; j++) b[j] = a[j] + k * a[m - j]; for (int j = 1; j < m; j++) a[j] = b[j]; a[m] = k; E *= 1 - k * k; }
        f[i].g = std::sqrt(E / (WIN * .397)); top = std::max(top, f[i].g);
        double y[500], best = 0; const int d = i * HOP + HOP / 2 - 250; double lp = 0; for (int n = 0; n < 500; n++) y[n] = lp += .35 * (at(d + n) - lp);
        for (int l = 25; l < 170; l++) { double c0 = 0, c1 = 1e-7, c2 = 1e-7; for (int n = l; n < 500; n++) { c0 += y[n] * y[n - l]; c1 += y[n] * y[n]; c2 += y[n - l] * y[n - l]; } best = std::max(best, c0 / std::sqrt(c1 * c2)); }
        f[i].voiced = std::clamp((best - .38) / .22, 0., 1.);
    }
    for (Frame& q : f) { const double l = q.g / top; q.g = l < .012 ? 0 : .10 * std::pow(l, 1 - .6 * flat); }
    if (hold > 1) for (int i = 0; i < F; i++) f[i] = f[std::min(F - 1, i / hold * hold + hold / 2)];
    std::vector<double> ph(notes.size()); double b[P + 1] = {}, de = 0; uint32_t rng = 7;
    for (int n = 0; n < F * HOP; n++) {
        const double pos = std::max(0., (n - HOP / 2.) / HOP); const int i = (int)pos; double t = pos - i; if (hold > 1) t = std::clamp((t - .5) * 4 + .5, 0., 1.); const Frame &A = f[i], &B = f[std::min(F - 1, i + 1)];
        double e = 0; for (size_t j = 0; j < notes.size(); j++) { ph[j] += notes[j] / R; if (ph[j] >= 1) { ph[j] -= 1; e += std::sqrt(R / notes[j] / notes.size()); } }
        rng = rng * 1664525 + 1013904223; const double vo = A.voiced + (B.voiced - A.voiced) * t, noise = ((rng >> 8 & 65535) / 32767.5 - 1) * 1.7; double s = (e * vo + noise * (1 - vo) * .8) * (A.g + (B.g - A.g) * t);
        for (int m = P; m >= 1; m--) { const double k = A.k[m] + (B.k[m] - A.k[m]) * t; s -= k * b[m - 1]; b[m] = b[m - 1] + k * s; } b[0] = s;
        de = s + .92 * de; v = (int16_t)(32000 * std::tanh(de * .9)); fwrite(&v, 2, 1, stdout);
    }
}
