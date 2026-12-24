// Where the tapes and projectors are: both the scenery builder and the code that spins the reels read it from here.
#pragma once
#include "story.hpp"
#include "world.hpp"
struct TapeSpot { int era; vec3 p; float yaw; };
struct FilmSpot { int era; vec3 p; float yaw; vec3 scr; };  // the lens looks at scr
static const TapeSpot TAPE_AT[TP_N] = {
    {E57, {-9.50f, .932f, -9.78f}, 0}, {E57, {-6.72f, .905f, 10.05f}, -PI / 2}, {E57, {11.12f, .80f, -11.20f}, PI}, {E77, {4.03f, .768f, -6.72f}, -.30f},
    {E77, {-9.50f, .932f, -9.78f}, 0}, {E57, {13.72f, .73f, 16.90f}, PI}, {E77, {-5.72f, 1.086f, .28f}, .25f + PI}, {E40, {4.62f, .505f, 2.62f}, -2.4f}};
static const FilmSpot FILM_AT[2] = {{E57, {-14.35f, 0, 3.45f}, -PI / 2, {-17.0f, 0, 3.45f}}, {E77, {-13.75f, 0, -6.75f}, -PI / 2, {-16.75f, 0, -6.75f}}};
// Clocks that run: in 1957 and in the repaired future they follow the game's time; in 1977 they stopped at 23:47.
struct ClockSpot { vec3 p, n; float r; };
static const ClockSpot CLOCK_AT[5] = {{{-3.4f, 3.4f, -3.816f}, {0, 0, 1}, .235f}, {{16.2f, 2.75f, -3.795f}, {0, 0, 1}, .192f}, {{15.0f, 2.45f, -4.205f}, {0, 0, -1}, .170f}, {{6.466f, 1.80f, -9.86f}, {1, 0, 0}, .180f}, {{-10.52f, 1.68f, 5.6465f}, {0, 0, -1}, .125f}};
