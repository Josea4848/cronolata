// Estado do jogo e construção do cenário: cada época é uma função pura de (época, estado).
#pragma once
#include <string>
#include <vector>
#include "textures.hpp"
#include "render.hpp"

enum Era { E57, E77, E89, E40, EFIM, ERA_N };
inline const int ERA_YEAR[ERA_N] = {1957, 1977, 2089, 2240, 2089};

enum Muda { MU_NONE, MU_IPE, MU_FERN, MU_MANACA, MU_DUMB, MU_N };  // ipê, samambaia, manacá, comigo-ninguém-pode
enum PlantAge { PL_NONE, PL_SPROUT, PL_GROWN, PL_DEAD, PL_OLD };
enum CellLoc { CELL_BAY, CELL_HAND, CELL_CAP57, CELL_CAP77, CELL_CORE };

struct State {  // tudo que é salvo
    int era = E89;
    float x = 0, y = 0, z = 27.2f, yaw = 0, pitch = 0;
    int device = 0, cart77 = 0, cart40 = 0;          // cartucho: 0 não, 1 na mão, 2 calibrado
    int labOpen = 0, dirOpen = 0, ofiOpen = 0, coreOpen = 0;
    int muda = 0, bed = 0, bedEra = E57;             // muda na mão; muda no canteiro e a época em que foi plantada
    int safeOpen = 0, seed = 0;                      // 1 na mão, 2 no tanque
    int disco = 31 + 65 * 100 + SAFE_CODE[2] * 10000;  // os três discos do cofre, como o Dr. Ferraz deixou: o terceiro ele nunca tira do lugar
    int hacked = 0, shield = 0, crystal = 0;         // cristal: 1 na mão, 2 no Cronotron
    int panel = 0, cell = CELL_BAY;
    int ring0 = 2, ring1 = 8, ring2 = 3, done = 0;   // posição de cada anel, em horas de relógio; só vale para os que o freio segura
    int stops = 0, pincel = 0, risco = 0;            // anéis presos pelo freio, de fora para dentro (0 a 3); pincel com tinta na mão; risco de tinta passado em 1957
    int wire = 0, relay = 0, fuse = 0, fuseIn = 0;   // fio na mão; borne em que ele está (1 a 6, ver BORNE); fusível na mão (1 a 3, ver FUSE_A); 1 = circuito 7 consertado
    int valves = 0;                                  // volantes do vácuo já girados (bits)
    int pedido = 0, visto = 0, junta = 0;            // requisição mandada pelo tubo (ver PED_ em story.hpp); 1 = folhas assinadas pelo diretor; junta na mão (1 a 4, ver MATERIAL) ou JUNTA_OK instalada
    int card = 0, prog = 0x66;                       // cartão perfurado na mão (1 + código); código do cartão que o V.A.L.D.I.R. cumpre: tarefa * 16 + sala
    int notes = 0, tapes = 0, films = 0, jumps = 0, talks = 0, hints = 0;
    float time = 0;
    bool ipe() const { return bed == MU_IPE && bedEra == E57; }  // só este quebra a parede da diretoria
    static constexpr int JUNTA_C = 3, JUNTA_OK = 5;  // a J-14, a única que serve na bomba C
    bool vacuum() const { return valves == 4 && junta == JUNTA_OK; }  // só a bomba C estava fechada, e a junta dela acabou
    bool wet() const { return prog == 0x62; }                    // alguém completa a água do tanque depois do acidente
    bool ready() const { return cell == CELL_CORE && crystal == 2 && vacuum(); }  // tudo que é físico está no lugar
    int plant(int e) const {  // como o canteiro está na época e
        if (!bed || (e == EFIM ? bedEra != E57 : e < bedEra)) return PL_NONE; if (e == bedEra) return PL_SPROUT; const bool tough = bed == MU_DUMB;
        if (bedEra == E57) return e == E40 ? PL_OLD : e == E89 && !tough ? PL_DEAD : PL_GROWN; return bedEra == E77 && tough ? (e == E40 ? PL_OLD : PL_GROWN) : PL_DEAD; }
    int& ring(int i) { return i == 0 ? ring0 : i == 1 ? ring1 : ring2; }
    int ring(int i) const { return i == 0 ? ring0 : i == 1 ? ring1 : ring2; }
};

enum Act {
    A_NONE, A_DEVICE, A_NOTE, A_LOOK, A_VALDIR, A_KEYPAD, A_LABDOOR, A_TLAB, A_TRECEP, A_TDIR, A_PANEL, A_SAFE, A_CONSOLE, A_CART77, A_CART40, A_SAPLING, A_BED,
    A_VAT, A_BAY, A_CAPSULE, A_SOCKCELL, A_SOCKCRYS, A_LEVER, A_OFIBTN, A_DIRDOOR, A_RADIO, A_SHUT, A_TOY, A_GAG, A_STATION, A_TAPE, A_FILM, A_FUSEBOX, A_VALVE, A_SCRAM, A_PUMP, A_PARCEL, A_VISTO, A_TINTA, A_END
};
struct Interact { Act a; int arg; AABB box; std::string label; vec3 side{}; };  // side: só vale para quem olha desse lado

enum StationId { ST_KEYPAD, ST_LAB, ST_RECEP, ST_DIR, ST_PANEL, ST_SAFE, ST_CONSOLE, ST_DRAWERS, ST_RELAY, ST_FORM, ST_PUNCH, ST_N };
struct Station { int id; vec3 c, n, up; float w, h, dist; };

enum EmitType { EM_DUST, EM_SMOKE, EM_FIRE, EM_SPARK, EM_FIREFLY, EM_PETAL, EM_STEAM, EM_CORE, EM_ASH, EM_POLLEN };
struct Emitter { EmitType t; vec3 p, ext; float rate; vec3 c{1, 1, 1}; };

struct Round { vec2 c; float r, y0, y1; };  // colisão redonda: barra quem anda, sem as quinas de uma caixa

struct EraWorld {
    MeshB mesh; std::vector<AABB> col, walls; std::vector<Round> rounds; std::vector<Light> lights; Look look;  // walls repete só as paredes: a mira não as atravessa
    std::vector<Interact> acts; std::vector<Sign> signs; std::vector<Emitter> emits; std::vector<Station> stations;
};
Look eraLook(Era e);
void buildEra(Era e, const State& s, EraWorld& out);
bool legible(const Sign& g);  // tem alguma coisa escrita (read.cpp)

// O que está sob o pé. cover: o que o tempo pôs por cima, 0 nada, 1 areia e cacos (2089), 2 musgo (2240).
enum Floor { F_LINO, F_TILE, F_WOOD, F_CARPET, F_METAL, F_CONCRETE, F_STONE, F_DIRT, F_GRASS, F_N };
Floor floorAt(int era, vec3 p, int& cover);

// Peças móveis (malhas únicas, transformadas a cada quadro).
constexpr vec3 HINGE{7.218f, 0, -4.204f}, HINGE_C{.78f, .56f, .24f}; constexpr float HINGE_Y[3] = {.28f, 1.24f, 2.20f};  // eixo da porta da diretoria e a altura das três dobradiças
enum Part { P_DOOR, P_HINGE, P_BLAST, P_RING0, P_RING1, P_RING2, P_ORB, P_VBODY, P_VHEAD, P_VARM, P_SAFEDOOR, P_CART, P_SEED, P_CRYSTAL_S, P_CRYSTAL_M, P_CRYSTAL_L, P_CELL, P_POT, P_MUDA1, P_MUDA2, P_MUDA3, P_MUDA4, P_VASO1, P_VASO2, P_VASO3, P_VASO4, P_SECA1, P_SECA2, P_SECA3, P_SECA4, P_MATA1, P_MATA2, P_MATA3, P_MATA4, P_SHIELD, P_BEACON, P_LATA, P_KNOB, P_HAND, P_VEYE, P_FLAG, P_GLASSDOOR, P_BOOT, P_GLOVE, P_GRIP, P_HANDR, P_GUARD, P_TORCH, P_TORCH0, P_TORCH1, P_TVON, P_BLADES, P_ROTOR, P_TRIPOD, P_WHEELS, P_CHUCK, P_HOIST, P_ROPE, P_BALL, P_NEEDLE, P_HANDWHEEL, P_REEL, P_LEVER, P_HOURH, P_MINH, P_SLAT, P_SLATLOW, P_HANGER, P_CARD, P_HOLE, P_SHOE, P_ROD, P_RISCO, P_RISCOB, P_BRUSH, P_N };  // P_TORCH0 e 1: a mão da lanterna com o polegar levantado e apertando
MeshB buildPart(Part p);
// Freio dos anéis: raio de cada anel; sapata recolhida, altura e distância à frente do plano dos anéis de cada braço
constexpr float RING_R[3] = {1.35f, 1.85f, 2.35f}, ARM_Y[3] = {.30f, .14f, -.14f}, ARM_X0 = 2.57f, ARM_Z = .163f;
inline float armReach(int k) { return std::sqrt(RING_R[k] * RING_R[k] - ARM_Y[k] * ARM_Y[k]); }
// Painel do circuito de parada: as peças, os trechos entre elas e as lâmpadas vermelhas de defeito
enum BoardPiece { BP_CEL, BP_CRI, BP_VAC, BP_ALFA, BP_BETA, BP_GAMA, BP_FREIO, BP_BOTAO, BP_L1, BP_L2, BP_L3, BP_L4, BP_L5, BP_BAD, BP_N = BP_BAD + 5 };
mat4 boardAt(bool ruin);
const vec3 POS_TINTA{-4.45f, 0, -8.95f};  // lata de tinta aberta, em 1957

// Lugares usados tanto pela construção quanto pela lógica.
inline const vec3 POS_CORE{0, 3.35f, -12.2f}, POS_VAT{-15.6f, 0, -12.4f}, POS_CAPS{5.22f, 0, -.82f}, POS_VALDIR{3.4f, 0, 1.6f}, POS_BAY{-14.6f, 0, 15.35f}, POS_SAFE{16.6f, 0, -13.35f};
