// Fonte Aurora: o alfabeto da empresa, desenhado em traços (monolinha, anos 50). Serve para pintar placas e para dobrar neon.
#pragma once
#include <string>
#include <vector>
#include "font.hpp"

using Stroke = std::vector<vec2>;
struct AuroraText { std::vector<Stroke> s; std::vector<int> g; std::vector<float> cx; float w = 0; };  // altura das maiúsculas = 1, y para cima; g: letra de cada traço; cx: centro de cada letra
AuroraText auroraText(const std::string& t, float track = .22f, bool atoms = false);  // atoms: os O viram átomos
// y é a linha de base; align: 0 esquerda, 1 centro, 2 direita. Devolve a largura.
float auroraDraw(Canvas& c, float x, float y, float h, const std::string& t, vec3 col, float weight = .15f, int align = 1, float track = .22f, float fit = 0);  // fit: largura máxima, estreitando as letras
void auroraRing(Canvas& c, float x, float y, float r, float h, const std::string& t, vec3 col, float weight, float a0, float a1);  // letras em pé sobre um arco, de a0 a a1; com a1 < a0 o texto lê certo na parte de baixo do círculo
