// Things to play with that belong to no puzzle: toys (parts that move) and quips (lines that take turns).
#pragma once
#include "audio.hpp"
#include "math.hpp"

enum Toy { TOY_TV, TOY_FAN, TOY_CENTRI, TOY_BURNER, TOY_SHOWER, TOY_GRINDER, TOY_LATHE, TOY_HOIST, TOY_RAIN, TOY_CRADLE, TOY_N };
struct ToySpot { vec3 p; float yaw; const char* on; const char* off; bool in77; };  // origin of the furniture, rotation, labels; in77: still works on the night of the accident
inline const ToySpot TOYS[TOY_N] = {
    {{-17.25f, 0, -2.0f}, 1.0f, "Ligar televisão", "Desligar televisão", true}, {{-14.2f, 0, -1.1f}, .2f, "Ligar ventilador", "Desligar ventilador", false}, {{-10.18f, .93f, -12.66f}, 0, "Ligar centrífuga", "Desligar centrífuga", true}, {{-10.72f, .93f, -12.52f}, 0, "Acender bico de Bunsen", "Apagar bico de Bunsen", true},
    {{-14.75f, 0, -4.32f}, PI, "Puxar chuveiro de emergência", "Soltar chuveiro", true}, {{-6.68f, .92f, 9.62f}, -PI / 2, "Ligar esmeril", "Desligar esmeril", true}, {{-9.8f, 0, 9.45f}, PI, "Ligar torno", "Desligar torno", false}, {{-10.72f, 3.88f, 12}, PI / 2, "Descer talha", "Subir talha", true}, {{10.55f, 1.15f, 6.15f}, 0, "Abrir irrigação", "Fechar irrigação", true}, {{11.36f, .80f, -10.52f}, 0, "Soltar a esfera", "Parar as esferas", true}};

constexpr float TRI_X = .62f, TRI_Z = -1.6f;  // the two turnstiles: their arms meet in the middle of the passage
enum GagId { G_FONE, G_PABX, G_TUBO, G_PONTO, G_CRACHA, G_DOSI, G_ESCAN, G_SINO, G_LIVRO, G_MAOS, G_CATRACA, G_DIAS, G_TV, G_VENT, G_REVISTA, G_VITRINE, G_CAPAC, G_ATOMO, G_FILTRO, G_BEBED, G_MAQ, G_CARIMBO,
    G_LUVAS, G_GEIGER, G_BALANCA, G_FITA, G_DESTIL, G_GELAD, G_JALECO, G_CHUMBO, G_CENTRI, G_CHUV, G_BICO, G_NITRO, G_SCRAM, G_CIRCUITO, G_MANO, G_RELES, G_TRAJE, G_CAPACORE, G_ANDAIME, G_ARMARIO, G_TORNO, G_ESMERIL, G_TALHA, G_GAVETA, G_SOLDA, G_COMPR, G_ESTRADO, G_MORSA,
    G_SEMENTE, G_ABELHA, G_CHAPEU, G_ESTUFIM, G_TERMO, G_IRRIG, G_VASOS, G_XADREZ, G_CHARUTO, G_INTERCOM, G_BEBIDA, G_BENGALA, G_BERCO, G_LIVROS, G_PROJ, GAG_N };
enum EraBits { Y57 = 1, Y77 = 2, Y89 = 4, Y40 = 8, YFIM = 16, YNOVO = Y57 | YFIM, YRUINA = Y89 | Y40, YTODAS = 31 };
struct Gag { GagId id; int eras; Sfx snd; const char* who; const char* text; };
extern const Gag GAGS[]; extern const int GAG_ROWS; int gagLines(int id, int era);  // how many lines an object has in that era
struct ToyRt { bool on = false; float v = 0, ph = 0, t = 0, lt = 0; };  // v: momentum from 0 to 1; ph: spin; t: seconds since it was turned on; lt: until the sound's next clip
