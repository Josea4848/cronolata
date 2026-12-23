// Onde ficam as fitas e os projetores: quem constrói o cenário e quem faz os carretéis girarem leem daqui.
#pragma once
#include "story.hpp"
#include "world.hpp"
struct TapeSpot { int era; vec3 p; float yaw; };
struct FilmSpot { int era; vec3 p; float yaw; vec3 scr; };  // a lente olha para scr
static const TapeSpot TAPE_AT[TP_N] = {
    {E57, {-9.50f, .932f, -9.78f}, 0}, {E57, {-6.72f, .905f, 10.05f}, -PI / 2}, {E57, {11.12f, .80f, -11.20f}, PI}, {E77, {4.03f, .768f, -6.72f}, -.30f},
    {E77, {-9.50f, .932f, -9.78f}, 0}, {E57, {13.72f, .73f, 16.90f}, PI}, {E77, {-5.72f, 1.086f, .28f}, .25f + PI}, {E40, {4.62f, .505f, 2.62f}, -2.4f}};
static const FilmSpot FILM_AT[2] = {{E57, {-14.35f, 0, 3.45f}, -PI / 2, {-17.0f, 0, 3.45f}}, {E77, {-13.75f, 0, -6.75f}, -PI / 2, {-16.75f, 0, -6.75f}}};
