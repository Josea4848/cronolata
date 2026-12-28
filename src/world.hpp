// State of the game and construction of the scenery: each era is a pure function of (era, state).
#pragma once
#include <string>
#include <vector>
#include "textures.hpp"
#include "render.hpp"

enum Era { E57, E77, E89, E40, EFIM, ERA_N };
inline const int ERA_YEAR[ERA_N] = {1957, 1977, 2089, 2240, 2089};

enum Muda { MU_NONE, MU_IPE, MU_FERN, MU_MANACA, MU_DUMB, MU_N };  // ipê, fern, manacá, dumb cane
enum PlantAge { PL_NONE, PL_SPROUT, PL_GROWN, PL_DEAD, PL_OLD };
enum CellLoc { CELL_BAY, CELL_HAND, CELL_CAP57, CELL_CAP77, CELL_CORE, CELL_FLOOR };
enum Fallen { FL_CELL, FL_SEED, FL_CRYS, FL_WIRE, FL_LOOSE, FL_N = 12 };  // places for what lies on the floor: the first four belong to one item each, the others take whatever is dropped

struct State {  // everything that is saved
    int era = E89;
    float x = 0, y = 0, z = 27.2f, yaw = 0, pitch = 0;
    int device = 0, cart77 = 0, cart40 = 0;          // cartridge: 0 no, 1 in hand, 2 calibrated
    int labOpen = 0, dirOpen = 0, ofiOpen = 0, coreOpen = 0;
    int muda = 0, bed = 0, bedEra = E57;             // seedling in hand; seedling in the bed and the era in which it was planted
    int safeOpen = 0, seed = 0;                      // 1 in hand, 2 in the tank, 3 on the floor
    int disco = 31 + 65 * 100 + SAFE_CODE[2] * 10000;  // the three safe dials, as Dr. Fairfax left them: he never moves the third one
    int hacked = 0, shield = 0, crystal = 0;         // crystal: 1 in hand, 2 in the Cronotron, 3 on the floor
    int panel = 0, cell = CELL_BAY, lids = 1;        // lids: time capsule open in 1957 (1) and in 1977 (2)
    int ring0 = 2, ring1 = 8, ring2 = 3, done = 0;   // position of each ring, in clock hours; valid only for those held by the brake
    int stops = 0, pincel = 0, risco = 0;            // rings held by the brake, from the outside in (0 to 3); brush with paint in hand; stripe of paint applied in 1957
    int wire = 0, relay = 0, fuse = 0, fuseIn = 0;   // wire: 1 in hand, 2 on the floor; terminal it is on (1 to 6, see BORNE); fuse in hand (1 to 3, see FUSE_A); 1 = circuit 7 repaired
    int valves = 0;                                  // vacuum wheels already turned (bits)
    int pedido = 0, visto = 0, junta = 0;            // requisition sent through the tube (see PED_ in story.hpp); 1 = forms signed by the director; gasket in hand (1 to 4, see MATERIAL) or JUNTA_OK installed
    int card = 0, prog = 0x66;                       // punched card in hand (1 + code); code of the card V.A.L.D.I.R. is following: task * 16 + room
    int hand = 0;                                    // item selected in the bar: 1 + Item (see game.hpp); 0 = empty hand. Only the selected one can be used or handed over
    int notes = 0, tapes = 0, films = 0, jumps = 0, talks = 0, hints = 0;
    struct Drop { int e = 0, x = 0, z = 0, k = 0, v = 0; } drop[FL_N];  // where each dropped item lies: era and position, in centimeters; from FL_LOOSE on, also which item it is (IT_) and its value (which seedling, fuse, gasket, card)
    float time = 0;
    bool fallen(int k) const { return k == FL_CELL ? cell == CELL_FLOOR : k == FL_SEED ? seed == 3 : k == FL_CRYS ? crystal == 3 : k == FL_WIRE ? wire == 2 : drop[k].v > 0; }
    bool lies(int item, int v = 0) const { for (int k = FL_LOOSE; k < FL_N; k++) if (drop[k].v && drop[k].k == item && (!v || drop[k].v == v)) return true; return false; }
    bool stored() const { return cell == CELL_CAP57 || cell == CELL_CAP77 || cell == CELL_CORE || (cell == CELL_HAND ? era : cell == CELL_FLOOR ? drop[FL_CELL].e : E57) == E77; }  // in 1957 the cell is still in the capsule, whatever is done with it twenty years later
    bool ipe() const { return bed == MU_IPE && bedEra == E57; }  // only this one breaks the wall of the director's office
    static constexpr int JUNTA_C = 3, JUNTA_OK = 5;  // the J-14, the only one that fits pump C
    bool vacuum() const { return valves == 4 && junta == JUNTA_OK; }  // only pump C was closed, and its gasket wore out
    bool wet() const { return prog == 0x62; }                    // someone tops up the tank's water after the accident
    bool ready() const { return cell == CELL_CORE && crystal == 2 && vacuum(); }  // everything physical is in place
    int plant(int e) const {  // what the garden bed is like in era e
        if (!bed || (e == EFIM ? bedEra != E57 : e < bedEra)) return PL_NONE; if (e == bedEra) return PL_SPROUT; const bool tough = bed == MU_DUMB;
        if (bedEra == E57) return e == E40 ? PL_OLD : e == E89 && !tough ? PL_DEAD : PL_GROWN; return bedEra == E77 && tough ? (e == E40 ? PL_OLD : PL_GROWN) : PL_DEAD; }
    int& ring(int i) { return i == 0 ? ring0 : i == 1 ? ring1 : ring2; }
    int ring(int i) const { return i == 0 ? ring0 : i == 1 ? ring1 : ring2; }
};

enum Act {
    A_NONE, A_DEVICE, A_NOTE, A_LOOK, A_VALDIR, A_KEYPAD, A_LABDOOR, A_TLAB, A_TRECEP, A_TDIR, A_PANEL, A_SAFE, A_CONSOLE, A_CART77, A_CART40, A_SAPLING, A_BED,
    A_VAT, A_BAY, A_CAPSULE, A_SOCKCELL, A_SOCKCRYS, A_LEVER, A_OFIBTN, A_DIRDOOR, A_RADIO, A_SHUT, A_TOY, A_GAG, A_STATION, A_TAPE, A_FILM, A_FUSEBOX, A_VALVE, A_SCRAM, A_PUMP, A_PARCEL, A_VISTO, A_TINTA, A_END
};
struct Interact { Act a; int arg; AABB box; std::string label; vec3 side{}; };  // side: only valid for someone looking from that side

enum StationId { ST_KEYPAD, ST_LAB, ST_RECEP, ST_DIR, ST_PANEL, ST_SAFE, ST_CONSOLE, ST_DRAWERS, ST_RELAY, ST_FORM, ST_PUNCH, ST_N };
struct Station { int id; vec3 c, n, up; float w, h, dist; };

enum EmitType { EM_DUST, EM_SMOKE, EM_FIRE, EM_SPARK, EM_FIREFLY, EM_PETAL, EM_STEAM, EM_CORE, EM_ASH, EM_POLLEN };
struct Emitter { EmitType t; vec3 p, ext; float rate; vec3 c{1, 1, 1}; };

struct Round { vec2 c; float r, y0, y1; };  // round collision: stops the player, without the corners of a box

struct EraWorld {
    MeshB mesh; std::vector<AABB> col, walls; std::vector<Round> rounds; std::vector<Light> lights; Look look;  // walls repeats only the walls: the aim does not go through them
    std::vector<Interact> acts; std::vector<Sign> signs; std::vector<Emitter> emits; std::vector<Station> stations;
    size_t added = 0, addedGlass = 0;  // from here on, the mesh and its glass hold what only the repaired 2089 has (future.cpp)
    std::vector<uint8_t> top;  // height of whatever covers the ground (paving, mats, soil, rubble), up to 34 cm, on a grid of 5 cm
    void survey(); float topAt(float x, float z) const;  // survey needs the mesh, which leaves for the light baking as soon as the era is ready
};
bool tallGrass(int era, float x, float z);  // the garden of 2240: what is dropped here lies on the grass, not under it
bool thicket(int era, float x, float z);  // among the plants of a flower bed: whatever falls here is not seen again
Look eraLook(Era e);
void buildEra(Era e, const State& s, EraWorld& out);
bool legible(const Sign& g);  // has something written on it (read.cpp)

// What is under the foot. cover: what time has laid on top, 0 nothing, 1 sand and shards (2089), 2 moss (2240).
enum Floor { F_LINO, F_TILE, F_WOOD, F_CARPET, F_METAL, F_CONCRETE, F_STONE, F_DIRT, F_GRASS, F_N };
Floor floorAt(int era, vec3 p, int& cover);

// Moving parts (single meshes, transformed every frame).
constexpr vec3 HINGE{7.218f, 0, -4.204f}, HINGE_C{.78f, .56f, .24f}; constexpr float HINGE_Y[3] = {.28f, 1.24f, 2.20f};  // axis of the director's office door and the height of its three hinges
enum Part { P_DOOR, P_HINGE, P_BLAST, P_RING0, P_RING1, P_RING2, P_ORB, P_VBODY, P_VHEAD, P_VARM, P_SAFEDOOR, P_CART, P_SEED, P_CRYSTAL_S, P_CRYSTAL_M, P_CRYSTAL_L, P_CELL, P_POT, P_MUDA1, P_MUDA2, P_MUDA3, P_MUDA4, P_VASO1, P_VASO2, P_VASO3, P_VASO4, P_SECA1, P_SECA2, P_SECA3, P_SECA4, P_MATA1, P_MATA2, P_MATA3, P_MATA4, P_SHIELD, P_BEACON, P_LATA, P_KNOB, P_HAND, P_VEYE, P_FLAG, P_GLASSDOOR, P_BOOT, P_GLOVE, P_GRIP, P_HANDR, P_GUARD, P_TORCH, P_TORCH0, P_TORCH1, P_TVON, P_BLADES, P_ROTOR, P_TRIPOD, P_WHEELS, P_CHUCK, P_HOIST, P_ROPE, P_BALL, P_NEEDLE, P_HANDWHEEL, P_REEL, P_LEVER, P_HOURH, P_MINH, P_SLAT, P_SLATLOW, P_HANGER, P_CARD, P_HOLE, P_SHOE, P_ROD, P_RISCO, P_RISCOB, P_BRUSH, P_WIRE, P_FUSE, P_GASKET, P_FORMS, P_GLOVE_CARD, P_GLOVE_ROUND, P_GLOVE_POT, P_GLOVE_CUP, P_GLOVE_BRUSH, P_GLOVE_COIL, P_JUNK, P_JUNKDOOR, P_JUNKWHEEL, P_REEL2, P_CAPLID, P_CAPARM, P_TRAIN, P_TRAINNOSE, P_WATERER, P_ROTOR2, P_GLOBE, P_N };  // P_TORCH0 and 1: the flashlight hand with the thumb raised and pressing
MeshB buildPart(Part p);
// The player's car, in its own space: front and back axles, hinge of the driver's door (JUNK_X, JUNK_HZ)
constexpr float JUNK_ZF = 1.42f, JUNK_ZR = -1.38f, JUNK_X = .90f, JUNK_HZ = .64f;
float landY(float x, float z); bool cleared(float x, float z); bool trainClear(float x); mat4 railFrame(float x); vec3 wateringAt(int k, float t); constexpr int WATERERS = 3; const vec3 POS_GLOBE{6.95f, 1.62f, .62f};  // height of the land; future.cpp: no trees here in the repaired 2089, place of a flying watering can
float roadZ(float x); float roadY(float x);  // middle of the road that passes in front of the gate
// Ring brake: radius of each ring; for each arm, the retracted shoe, its height and its distance in front of the plane of the rings
constexpr float RING_R[3] = {1.35f, 1.85f, 2.35f}, ARM_Y[3] = {.30f, .14f, -.14f}, ARM_X0 = 2.57f, ARM_Z = .163f;
inline float armReach(int k) { return std::sqrt(RING_R[k] * RING_R[k] - ARM_Y[k] * ARM_Y[k]); }
// Shutdown circuit board: the parts, the stretches between them and the red fault lamps
enum BoardPiece { BP_CEL, BP_CRI, BP_VAC, BP_ALFA, BP_BETA, BP_GAMA, BP_FREIO, BP_BOTAO, BP_L1, BP_L2, BP_L3, BP_L4, BP_L5, BP_BAD, BP_N = BP_BAD + 5 };
mat4 boardAt(bool ruin);
const vec3 POS_TINTA{-4.45f, 0, -8.95f};  // open can of paint, in 1957

// Places used by both the construction and the logic.
// Time capsule, from POS_CAPS: hinge of the lid, guide of the bar that holds it, and how far from the hinge the bar is attached
inline const vec3 CAP_HINGE{0, 1.245f, -.415f}, CAP_GUIDE{.425f, 1.12f, -.14f}; constexpr float CAP_EAR = .26f;
inline const vec3 POS_CORE{0, 3.35f, -12.2f}, POS_VAT{-15.6f, 0, -12.4f}, POS_CAPS{5.22f, 0, -.82f}, POS_VALDIR{3.4f, 0, 1.6f}, POS_BAY{-14.6f, 0, 15.35f}, POS_SAFE{16.6f, 0, -13.35f}, POS_FORMS{12.08f, .8118f, -11.10f};
