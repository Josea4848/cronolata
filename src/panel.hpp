// Peças comuns aos painéis dos aparelhos e às telas: cores, números, parafusos.
#pragma once
#include <cstdio>
#include "game.hpp"
#include "textures.hpp"
namespace panel {
const vec3 CR{.96f, .91f, .78f}, INK{.10f, .085f, .07f}, TEAL{.20f, .55f, .53f}, GOLD{.98f, .74f, .27f}, RD{1, .32f, .22f};
const vec3 PAP{.93f, .88f, .74f}, PAP2{.80f, .72f, .55f}, IK{.13f, .11f, .10f}, IK2{.42f, .34f, .25f}, SEL{.97f, .77f, .34f}, EN_RED{.70f, .15f, .10f}, EN_TEAL{.08f, .36f, .36f}, BR{.82f, .60f, .24f}, BR2{.44f, .30f, .12f}, BAK{.11f, .085f, .075f};
const vec3 RINGC[3] = {EN_RED, EN_TEAL, {.80f, .50f, .06f}};
inline std::string num(int v, int w = 0) { char b[32]; snprintf(b, 32, w ? "%0*d" : "%*d", w, v); return b; }
inline void screw(Draw2D& d, float x, float y, float a) { d.dot(x, y, 11, BR2); d.dot(x - 1, y - 1, 9, BR); d.line(x - std::cos(a) * 7, y - std::sin(a) * 7, x + std::cos(a) * 7, y + std::sin(a) * 7, 2.6f, BR2); }
inline void board(Draw2D& d, vec3 bg) { d.rect(0, 0, 832, 624, bg * .45f); d.rect(8, 8, 824, 616, bg); d.rect(8, 8, 824, 12, bg * 1.35f); screw(d, 26, 26, .6f); screw(d, 806, 26, 1.9f); screw(d, 26, 598, 2.6f); screw(d, 806, 598, .2f); }
inline void oval(Draw2D& d, float x, float y, float rx, float ry, float rot, float w, vec3 c) { vec2 o; for (int i = 0; i <= 64; i++) { float t = i * PI / 32, a = std::cos(t) * rx, b = std::sin(t) * ry; vec2 p{x + a * std::cos(rot) - b * std::sin(rot), y + a * std::sin(rot) + b * std::cos(rot)}; if (i) d.line(o.x, o.y, p.x, p.y, w, c); o = p; } }
const char* const LEVER[4] = {"VÁCUO", "CAMPO", "BOMBAS", "FASE"};  // ordem do painel; a da manobra está em LEVER_SOL
inline bool leverDown(int levers, int k) { for (; levers; levers /= 10) if (levers % 10 == k + 1) return true; return false; }
// Legenda centralizada em x; f de 0 a 1: quanto dela já foi dito. A linha não anda enquanto as letras saem.
inline void captionLines(Draw2D& d, const std::vector<std::string>& w, float x, float y, float size, float step, vec3 c, float a, float f) {
    int all = 0; for (auto& l : w) all += utf8len(l); int left = f >= 1 ? all : (int)std::ceil(all * std::max(0.f, f)); for (auto& l : w) { const int n = utf8len(l); if (left > 0) d.text(x - textWidth(fontUi(), l.c_str(), size) / 2, y, size, left >= n ? l : utf8head(l, left), c, 0, a); left -= n; y += step; }
}
}  // namespace panel
