// Fontes SDF embutidas e uma tela 2D em CPU para pôsteres, placas e folhas.
#pragma once
#include <string>
#include <vector>
#include "math.hpp"

struct Font {
    int cw, ch, cols, n, w, h, pad, base, px;
    const int* cp; const float* adv; const unsigned char* data;
    int find(uint32_t c) const;
};
const Font& fontMono();
const Font& fontDisp();
const Font& fontUi();                           // menus, legendas e placas; a mono é só da Crono-Lata
const Font& pickFont(const Font& f, uint32_t c, int& g);  // letra que falta em f vem da mono
uint32_t utf8next(const char*& s);              // 0 no fim
int utf8len(const std::string& s);
std::string utf8head(const std::string& s, int n);  // as n primeiras letras
std::vector<std::string> wrapText(const std::string& s, int cols);  // por colunas, para a mono
std::vector<std::string> wrapText(const Font& f, const std::string& s, float size, float width);
float textWidth(const Font& f, const char* s, float size);

// Botões do controle no meio do texto (icons.cpp). PADV e PADH: direcional vertical e horizontal; L e R: analógicos.
enum Icon { IC_A, IC_B, IC_X, IC_Y, IC_LB, IC_RB, IC_LT, IC_RT, IC_VIEW, IC_MENU, IC_L3, IC_R3, IC_L, IC_R, IC_UP, IC_DOWN, IC_LEFT, IC_RIGHT, IC_PAD, IC_PADV, IC_PADH, IC_N };
std::string icon(int k);
int iconOf(uint32_t c);     // -1 se for letra comum
float iconWidth(int k);     // em alturas de letra

struct Canvas {
    int w, h;
    std::vector<unsigned char> px;  // RGBA
    bool words = false;             // tem letras: muda com o idioma
    Canvas(int W, int H) : w(W), h(H), px(W * H * 4, 0) {}
    void put(int x, int y, vec3 c, float a, bool alphaOnly = false);
    void fill(vec3 c, float a = 1);
    void circle(float x, float y, float r, vec3 c, float a = 1);
    void ring(float x, float y, float r, float wd, vec3 c, float a = 1);
    void ellipse(float x, float y, float rx, float ry, float rot, float wd, vec3 c, float a = 1);
    void rect(float x0, float y0, float x1, float y1, vec3 c, float a = 1, float round = 0);
    void frame(float x0, float y0, float x1, float y1, float wd, vec3 c, float a = 1);
    void line(float x0, float y0, float x1, float y1, float wd, vec3 c, float a = 1);
    void poly(const std::vector<vec2>& p, vec3 c, float a = 1);
    void rays(float x, float y, int n, float r, vec3 c, float a = 1, float phase = 0);
    // align: 0 esquerda, 1 centro, 2 direita. y é o topo da linha.
    void text(const Font& f, float x, float y, float size, const char* s, vec3 c, int align = 0, float squeeze = 1, float a = 1);
    void grunge(uint32_t seed, float amount);
    template <class Fn> void pixels(Fn f) { for (int y = 0; y < h; y++) for (int x = 0; x < w; x++) { const vec4 q = f(x + .5f, y + .5f); unsigned char* o = &px[(y * w + x) * 4]; const float v[4] = {q.x, q.y, q.z, q.w}; for (int i = 0; i < 4; i++) o[i] = (unsigned char)(sat(v[i]) * 255 + .5f); } }  // cor e alfa de cada ponto, sem misturar
};
