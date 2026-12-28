#pragma once
#include "props.hpp"

enum HandPose { HAND_FREE, HAND_GRIP, HAND_LATA, HAND_PINCH, HAND_TORCH, HAND_TORCH_UP, HAND_CARD, HAND_ROUND, HAND_POT, HAND_CUP, HAND_BRUSH, HAND_COIL, HAND_N };
void buildHand(Props& b, HandPose p);
void skinField(Props& b, const std::function<float(vec3)>& field, vec3 lo, vec3 hi, float cell, bool mirror, const std::function<Mat(vec3 p, vec3 n, float open)>& paint);  // the skin of a distance field
mat4 crystalHeld(), brushHeld();  // the crystal and the brush, in the space of the hand that carries them
float gloveAt(HandPose p, vec3 q);  // distance from the glove to a point in the space of what it holds: negative inside the hand
mat4 handAt(HandPose p);  // from the hand to the space of what it holds; the hand's origin is the wrist, fingers towards +y
