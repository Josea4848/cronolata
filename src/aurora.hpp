// Aurora font: the company's alphabet, drawn in strokes (monoline, 1950s). Used both to paint signs and to bend neon.
#pragma once
#include <string>
#include <vector>
#include "font.hpp"

using Stroke = std::vector<vec2>;
struct AuroraText { std::vector<Stroke> s; std::vector<int> g; std::vector<float> cx; float w = 0; };  // capital height = 1, y up; g: letter each stroke belongs to; cx: center of each letter
AuroraText auroraText(const std::string& t, float track = .22f, bool atoms = false);  // atoms: the Os become atoms
// y is the baseline; align: 0 left, 1 center, 2 right. Returns the width.
float auroraDraw(Canvas& c, float x, float y, float h, const std::string& t, vec3 col, float weight = .15f, int align = 1, float track = .22f, float fit = 0);  // fit: maximum width, narrowing the letters
void auroraRing(Canvas& c, float x, float y, float r, float h, const std::string& t, vec3 col, float weight, float a0, float a1);  // upright letters along an arc, from a0 to a1; with a1 < a0 the text reads correctly at the bottom of the circle
