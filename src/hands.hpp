#pragma once
#include "props.hpp"

enum HandPose { HAND_FREE, HAND_GRIP, HAND_LATA, HAND_PINCH, HAND_TORCH, HAND_TORCH_UP, HAND_N };
void buildHand(Props& b, HandPose p);
mat4 handAt(HandPose p);  // da mão para o espaço do que ela segura; a origem da mão é o punho, dedos para +y
