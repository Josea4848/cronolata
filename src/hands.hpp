#pragma once
#include "props.hpp"

enum HandPose { HAND_FREE, HAND_GRIP, HAND_LATA, HAND_PINCH, HAND_TORCH, HAND_TORCH_UP, HAND_CARD, HAND_ROUND, HAND_POT, HAND_FIST, HAND_COIL, HAND_N };
void buildHand(Props& b, HandPose p);
mat4 handAt(HandPose p);  // from the hand to the space of what it holds; the hand's origin is the wrist, fingers towards +y
