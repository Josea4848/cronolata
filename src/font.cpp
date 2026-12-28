#include <algorithm>
#include "font.hpp"
#include "lang.hpp"
#include "font_data.inc"
#include "font_print.inc"

static const Font MONO{mono_cw, mono_ch, mono_cols, mono_n, mono_w, mono_h, mono_pad, mono_base, mono_px, mono_cp, mono_adv, mono_px_data};
static const Font DISP{disp_cw, disp_ch, disp_cols, disp_n, disp_w, disp_h, disp_pad, disp_base, disp_px, disp_cp, disp_adv, disp_px_data};
static const Font UI{ui_cw, ui_ch, ui_cols, ui_n, ui_w, ui_h, ui_pad, ui_base, ui_px, ui_cp, ui_adv, ui_px_data};
const Font& fontUi() { return UI; }
const Font& pickFont(const Font& f, uint32_t c, int& g) { g = f.find(c); if (f.adv[g] > 0) return f; g = MONO.find(c); return MONO; }
const Font& fontMono() { return MONO; }
const Font& fontDisp() { return DISP; }
static std::vector<unsigned char> unpack(const char* s, size_t n) { std::vector<unsigned char> o(n); for (size_t i = 0; i < n; i++) o[i] = (unsigned char)(((s[i] > 92 ? s[i] - 37 : s[i] > 63 ? s[i] - 36 : s[i] - 35) * 255 + 31) / 63); return o; }
#define PRINT_FONT(fn, n) const Font& fn() { static const std::vector<unsigned char> d = unpack(n##_px_txt, sizeof n##_px_txt - 1); static const Font f{n##_cw, n##_ch, n##_cols, n##_n, n##_w, n##_h, n##_pad, n##_base, n##_px, n##_cp, n##_adv, d.data(), 8}; return f; }
PRINT_FONT(fontSwash, swash) PRINT_FONT(fontSlab, slab) PRINT_FONT(fontRoman, roman)

int Font::find(uint32_t c) const {
    if (c >= 32 && c < 127) return (int)c - 32;
    for (int i = 95; i < n; i++) if (cp[i] == (int)c) return i;
    return '?' - 32;
}
uint32_t utf8next(const char*& s) {
    unsigned char c = (unsigned char)*s;
    if (!c) return 0;
    s++;
    if (c < 0x80) return c;
    int n = c >= 0xF0 ? 3 : c >= 0xE0 ? 2 : 1;
    uint32_t v = c & (0x3F >> n);
    while (n-- && *s) v = (v << 6) | ((unsigned char)*s++ & 0x3F);
    return v;
}
int utf8len(const std::string& s) { int n = 0; for (unsigned char c : s) n += (c & 0xC0) != 0x80; return n; }
std::string utf8head(const std::string& s, int n) { size_t i = 0; while (i < s.size() && n-- > 0) { i++; while (i < s.size() && ((unsigned char)s[i] & 0xC0) == 0x80) i++; } return s.substr(0, i); }

template <class F> static std::vector<std::string> wrapBy(const std::string& s, F fits) {
    std::vector<std::string> out; std::string line, word;
    auto flushWord = [&] {
        if (word.empty()) return;
        if (!line.empty() && !fits(line, word)) { out.push_back(line); line.clear(); }
        if (!line.empty()) line += ' ';
        line += word; word.clear();
    };
    for (char c : s) {
        if (c == '\n') { flushWord(); out.push_back(line); line.clear(); }
        else if (c == ' ') { if (line.empty() && word.empty()) line += ""; flushWord(); }
        else word += c;
    }
    flushWord(); out.push_back(line);
    return out;
}
std::vector<std::string> wrapText(const std::string& s, int cols) { return wrapBy(tr(s), [&](const std::string& l, const std::string& w) { return utf8len(l) + 1 + utf8len(w) <= cols; }); }
std::vector<std::string> wrapText(const Font& f, const std::string& s, float size, float width) { return wrapBy(tr(s), [&](const std::string& l, const std::string& w) { return textWidth(f, (l + ' ' + w).c_str(), size) <= width; }); }
float textWidth(const Font& f, const char* s, float size) {
    s = tr(s); float w = 0; int g; while (uint32_t c = utf8next(s)) { if (int k = iconOf(c); k >= 0) { w += iconWidth(k); continue; } const Font& q = pickFont(f, c, g); w += q.adv[g] / q.px; }
    return w * size;
}

void Canvas::put(int x, int y, vec3 c, float a, bool alphaOnly) {
    if (x < 0 || y < 0 || x >= w || y >= h || a <= 0) return;
    unsigned char* p = &px[(y * w + x) * 4]; a = std::min(a, 1.f);
    if (alphaOnly) { p[3] = (unsigned char)(p[3] * (1 - a)); return; }
    float A0 = p[3] / 255.f, A = a + A0 * (1 - a);
    for (int i = 0; i < 3; i++) p[i] = (unsigned char)clampf((comp(c, i) * 255 * a + p[i] * A0 * (1 - a)) / A + 0.5f, 0, 255);
    p[3] = (unsigned char)(A * 255 + 0.5f);
}
void Canvas::fill(vec3 c, float a) {
    for (int i = 0; i < w * h; i++) { for (int k = 0; k < 3; k++) px[i * 4 + k] = (unsigned char)(sat(comp(c, k)) * 255); px[i * 4 + 3] = (unsigned char)(a * 255); }
}
// Paints everything with a negative distance according to d(x, y).
template <class F> static void sdf(Canvas& c, float x0, float y0, float x1, float y1, vec3 col, float a, F d) {
    for (int y = std::max(0, (int)y0 - 1); y <= std::min(c.h - 1, (int)y1 + 1); y++)
        for (int x = std::max(0, (int)x0 - 1); x <= std::min(c.w - 1, (int)x1 + 1); x++) {
            float k = sat(0.5f - d(x + 0.5f, y + 0.5f));
            if (k > 0) c.put(x, y, col, k * a);
        }
}
void Canvas::circle(float x, float y, float r, vec3 c, float a) {
    sdf(*this, x - r, y - r, x + r, y + r, c, a, [=](float px, float py) { return std::hypot(px - x, py - y) - r; });
}
void Canvas::ring(float x, float y, float r, float wd, vec3 c, float a) {
    sdf(*this, x - r - wd, y - r - wd, x + r + wd, y + r + wd, c, a, [=](float px, float py) { return std::fabs(std::hypot(px - x, py - y) - r) - wd / 2; });
}
void Canvas::ellipse(float x, float y, float rx, float ry, float rot, float wd, vec3 c, float a) {
    float m = std::max(rx, ry) + wd, cs = std::cos(rot), sn = std::sin(rot);
    sdf(*this, x - m, y - m, x + m, y + m, c, a, [=](float px, float py) {
        float dx = px - x, dy = py - y, u = (dx * cs + dy * sn) / rx, v = (-dx * sn + dy * cs) / ry;
        float k = std::sqrt(u * u + v * v), g = std::sqrt(u * u / (rx * rx) + v * v / (ry * ry)) / std::max(k, 1e-4f);
        float d = (k - 1) / std::max(g, 1e-5f);
        return wd > 0 ? std::fabs(d) - wd / 2 : d;
    });
}
void Canvas::rect(float x0, float y0, float x1, float y1, vec3 c, float a, float round) {
    float cx = (x0 + x1) / 2, cy = (y0 + y1) / 2, hx = (x1 - x0) / 2 - round, hy = (y1 - y0) / 2 - round;
    sdf(*this, x0, y0, x1, y1, c, a, [=](float px, float py) {
        float qx = std::fabs(px - cx) - hx, qy = std::fabs(py - cy) - hy;
        return std::hypot(std::max(qx, 0.f), std::max(qy, 0.f)) + std::min(std::max(qx, qy), 0.f) - round;
    });
}
void Canvas::frame(float x0, float y0, float x1, float y1, float wd, vec3 c, float a) {
    rect(x0, y0, x1, y0 + wd, c, a); rect(x0, y1 - wd, x1, y1, c, a); rect(x0, y0, x0 + wd, y1, c, a); rect(x1 - wd, y0, x1, y1, c, a);
}
void Canvas::line(float x0, float y0, float x1, float y1, float wd, vec3 c, float a) {
    vec2 A{x0, y0}, d{x1 - x0, y1 - y0}; float L = std::max(dot(d, d), 1e-6f);
    sdf(*this, std::min(x0, x1) - wd, std::min(y0, y1) - wd, std::max(x0, x1) + wd, std::max(y0, y1) + wd, c, a, [=](float px, float py) {
        vec2 p{px - A.x, py - A.y}; float t = sat(dot(p, d) / L); return std::hypot(p.x - d.x * t, p.y - d.y * t) - wd / 2;
    });
}
// The distance only matters next to the edges, so it is measured there alone; the inside comes from counting the edges to the right of each point, row by row.
void Canvas::poly(const std::vector<vec2>& p, vec3 c, float a) {
    vec2 lo{1e9f, 1e9f}, hi{-1e9f, -1e9f}; for (auto& q : p) { lo.x = std::min(lo.x, q.x); lo.y = std::min(lo.y, q.y); hi.x = std::max(hi.x, q.x); hi.y = std::max(hi.y, q.y); }
    const int x0 = std::max(0, (int)lo.x - 1), y0 = std::max(0, (int)lo.y - 1), x1 = std::min(w - 1, (int)hi.x + 1), y1 = std::min(h - 1, (int)hi.y + 1), W = x1 - x0 + 1; if (p.empty() || W <= 0 || y1 < y0) return;
    std::vector<float> near((size_t)W * (y1 - y0 + 1), 1e9f); std::vector<std::vector<float>> cross(y1 - y0 + 1);
    for (size_t i = 0, j = p.size() - 1; i < p.size(); j = i++) {
        const vec2 e = p[j] - p[i]; const float top = std::min(p[i].y, p[j].y), end = std::max(p[i].y, p[j].y), L = std::max(dot(e, e), 1e-9f);
        for (int y = std::max(y0, (int)top - 2); y <= std::min(y1, (int)end + 2); y++) {
            const float Y = y + 0.5f; if ((p[i].y > Y) != (p[j].y > Y)) cross[y - y0].push_back(e.x * (Y - p[i].y) / e.y + p[i].x);
            float l = std::min(p[i].x, p[j].x), r = std::max(p[i].x, p[j].x); if (std::fabs(e.y) > 1e-3f) { const float u = e.x * (Y - 1 - p[i].y) / e.y + p[i].x, v = e.x * (Y + 1 - p[i].y) / e.y + p[i].x; l = std::max(l, std::min(u, v)); r = std::min(r, std::max(u, v)); }  // the stretch of the edge that passes by this row
            for (int x = std::max((float)x0, l - 2); x <= std::min((float)x1, r + 2); x++) { const vec2 q{x + 0.5f - p[i].x, Y - p[i].y}; const float t = sat(dot(q, e) / L); float& o = near[(size_t)(y - y0) * W + x - x0]; o = std::min(o, std::hypot(q.x - e.x * t, q.y - e.y * t)); }
        }
    }
    for (int y = y0; y <= y1; y++) {
        auto& X = cross[y - y0]; std::sort(X.begin(), X.end()); size_t k = 0; for (int x = x0; x <= x1; x++) { while (k < X.size() && X[k] <= x + 0.5f) k++; const float d = near[(size_t)(y - y0) * W + x - x0], v = sat(0.5f - ((X.size() - k) % 2 ? -d : d)); if (v > 0) put(x, y, c, v * a); }
    }
}
void Canvas::rays(float x, float y, int n, float r, vec3 c, float a, float phase) {
    for (int i = 0; i < n; i++) {
        float a0 = 2 * PI * (i + phase) / n, a1 = 2 * PI * (i + phase + 0.5f) / n;
        poly({{x, y}, {x + r * std::cos(a0), y + r * std::sin(a0)}, {x + r * std::cos(a1), y + r * std::sin(a1)}}, c, a);
    }
}
void Canvas::text(const Font& face, float x, float top, float size, const char* s, vec3 c, int align, float squeeze, float a) { const char* pt = s; s = tr(s);
    if (s != pt && &face == &fontDisp()) { const KeepText raw; const float a = textWidth(face, pt, size), b = textWidth(face, s, size); if (b > a) squeeze *= std::max(.62f, a / b); }  // the translation fits in the space the original text had
    if (align) x -= textWidth(face, s, size) * squeeze * (align == 1 ? 0.5f : 1.f);
    if (logging()) logText(x + textWidth(face, s, size) * squeeze / 2, top, size, s);
    while (uint32_t u = utf8next(s)) {
        int g; const Font& f = pickFont(face, u, g); const float k = size / f.px, y = top + (face.base / (float)face.px - f.base / (float)f.px) * size; int gx = (g % f.cols) * f.cw, gy = (g / f.cols) * f.ch;
        float x0 = x - f.pad * k * squeeze;
        for (int py = std::max(0, (int)y); py < std::min((float)h, y + f.ch * k); py++)
            for (int px_ = std::max(0, (int)x0); px_ < std::min((float)w, x0 + f.cw * k * squeeze); px_++) {
                float u0 = (px_ + 0.5f - x0) / (k * squeeze) - 0.5f, v0 = (py + 0.5f - y) / k - 0.5f;
                int iu = (int)std::floor(u0), iv = (int)std::floor(v0); float fu = u0 - iu, fv = v0 - iv;
                auto at = [&](int i, int j) { i = std::clamp(i, 0, f.cw - 1); j = std::clamp(j, 0, f.ch - 1); return (float)f.data[(gy + j) * f.w + gx + i]; };
                float d = mixf(mixf(at(iu, iv), at(iu + 1, iv), fu), mixf(at(iu, iv + 1), at(iu + 1, iv + 1), fu), fv);
                float cov = sat((d - 128) / 25.6f * k + 0.5f);
                if (cov > 0) put(px_, py, c, cov * a);
            }
        x += f.adv[g] * k * squeeze;
    }
}
void Canvas::grunge(uint32_t seed, float amount) {
    for (int y = 0; y < h; y++) for (int x = 0; x < w; x++) {
        float n = vnoise(x * 0.02f + seed * 7.1f, y * 0.02f) * 0.5f + vnoise(x * 0.09f, y * 0.09f + seed * 3.3f) * 0.3f + vnoise(x * 0.4f + seed, y * 0.4f) * 0.2f;
        float k = 1 - amount * smooth(0.35f, 0.75f, n); unsigned char* p = &px[(y * w + x) * 4];
        p[0] = (unsigned char)(p[0] * mixf(1, k, 0.75f)); p[1] = (unsigned char)(p[1] * mixf(1, k, 0.9f)); p[2] = (unsigned char)(p[2] * k);
    }
}
