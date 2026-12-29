// Texture layers drawn by code (512x512 each).
#pragma once
#include <atomic>
#include "font.hpp"
#include "lang.hpp"
enum Layer {
    T_NONE, T_LEAF, T_GRASS, T_IPE, T_IVY, T_P_ATOMO, T_P_AMANHA, T_P_SEGURA, T_P_SODA, T_CODE, T_S_LAB, T_S_DIR, T_S_OFI, T_S_EST, T_S_NUC, T_S_AURORA,
    T_EMBLEM, T_CLOCK, T_CLOCK2347, T_CALENDAR, T_PORTRAIT, T_SCRATCH, T_TROPHY, T_BLUEPRINT, T_BURN, T_GLOW, T_I_TERM, T_I_KEYPAD, T_I_PANEL, T_I_SAFE, T_I_CONSOLE, T_BOARD,
    T_RAD, T_STRIPES, T_CAPSULE, T_PAPER, T_BOOKS, T_DIALS, T_PLATE, T_MAP, T_GRAF, T_I_DRAWERS, T_RUG, T_I_DEAD, T_FERN, T_FUSE,
    T_PALM, T_WAVES, T_PERIODIC, T_NOTICE, T_DIPLOMA, T_COMPUTER, T_VEND, T_MAGS, T_CRATE, T_I_RELAY, T_ROADSIGN, T_PLAZA, T_JORNAL, T_HERBAL, T_WALLP, T_ORGANO, T_PHOTOS, T_PHOTOS_END = T_PHOTOS + 3, T_RUG2,
    T_DAYS, T_BADGES, T_CARDS, T_JACKS, T_GAUGES, T_ANNUN, T_STRIP, T_TV, T_SEEDS, T_WARN, T_ACESSO, T_P_HORA, T_P_AREIA, T_P_FESTA, T_HERB2, T_HERB3, T_HERB4, T_I_FORM, T_I_PUNCH, T_JUNTA, T_PLANTA, T_ROBO_FIG, T_ROBO_CAPA, T_MAGS2, T_MAGS3, T_CALTOP, T_VISTO, T_PEDIDO, T_TREM, T_HOJE, T_EXTINTOR, T_COUNT
};
std::vector<Canvas> makeTextures();
extern std::vector<std::vector<Spot>> layerText;  // what is written on each layer, and where
std::vector<Spot> readLayer(int id, int l);       // the same, in another language
extern std::atomic<bool> noPictures;  // the game is closing: stop at the end of the current picture
std::vector<std::pair<int, Canvas>> makePictures();  // layer and drawing of the pictures with people: they are the slowest, so they are made while the rest loads
void paintPortrait(Canvas& c); void paintPhoto(Canvas& c, int k);  // pictures with people (portraits.cpp)
// Correct positions of the three Cronotron rings, in clock hours (alpha, beta, gamma).
constexpr int RING_SOL[3] = {10, 5, 9};
constexpr int LAB_CODE = 4719;
constexpr int SAFE_CODE[3] = {17, 42, 8};
