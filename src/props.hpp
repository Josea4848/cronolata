// Scene objects made of primitives.
#pragma once
#include "mesh.hpp"
#include "textures.hpp"
#include "world.hpp"

inline Mat mk(vec3 c, MatId id, float rough = 0.6f, float metal = 0, float emis = 0, float wear = 1) { return {c, id, rough, metal, emis, wear}; }
namespace pal {
const vec3 cream{.90f, .86f, .74f}, teal{.22f, .49f, .48f}, mint{.66f, .82f, .74f}, red{.72f, .20f, .14f}, mustard{.86f, .62f, .18f}, wood{.50f, .30f, .17f}, darkwood{.32f, .18f, .10f}, steel{.62f, .63f, .62f}, dark{.13f, .13f, .14f}, brass{.80f, .62f, .30f}, concrete{.56f, .54f, .50f}, bone{.82f, .76f, .62f};
}
mat4 onWall(vec3 p, vec3 n);  // base of a wall-mounted piece: front towards n
struct Shard { vec3 o, neck, tip; float r; };  // .8 r at the foot, r at the neck, then it narrows to the tip
std::vector<Shard> crystalShards(int n, float s);

struct Props : MeshB {
    Rng g{7}; float fill = .45f;  // how full the glassware is
    void mat(vec3 c, MatId id, float rough = 0.6f, float metal = 0, float emis = 0, float wear = 1) { m = mk(c, id, rough, metal, emis, wear); }
    void chrome() { mat({.78f, .78f, .76f}, M_METAL, .22f, 1); }
    void steel() { mat(pal::steel, M_METAL, .42f, 1); }
    void screen(vec3 c, vec3 n, vec3 up, float w, float h, int station, int idle, float emis = 3.2f);
    void reader(vec3 p, float yaw, int station, int idle, bool dead);   // microfilm reader; front = +z before rotation
    void desk(vec3 p, float yaw, vec3 size, vec3 top, vec3 body);
    void chair(vec3 p, float yaw, vec3 c, bool fallen = false);
    void stool(vec3 p, vec3 c);
    void pendant(vec3 p, float drop, vec3 c, float emis);
    void shelf(vec3 p, float yaw, float w, float h, bool messy, int kind);  // 0 books, 1 boxes/cans, 2 glassware
    void crate(vec3 p, float yaw, vec3 s, vec3 c);
    void barrel(vec3 p, vec3 c, bool lying, float yaw = 0);
    void flask(vec3 p, float h, vec3 liquid, int kind, float emis);
    void microscope(vec3 p, float yaw);
    void vine(vec3 p, float L, uint32_t seed);
    void phone(vec3 p, float yaw, vec3 c);
    void openBook(vec3 p, float yaw, float s, vec3 cover = {.42f, .12f, .09f}, int art = 0);  // art: four-quadrant texture to illustrate the pages
    void deskSet(vec3 p);
    void bench(vec3 p, float yaw, vec3 c);
    void clockWall(vec3 p, vec3 n, int layer);
    void skeleton(const mat4& pose);
    void car(vec3 p, float yaw, vec3 c, bool wreck);
    // The 2089 without the accident (future.cpp)
    void train(bool nose); void waterer(); void rotor(); void pod(vec3 p, float yaw, vec3 c); void chargePost(vec3 p, float yaw, vec3 to); void halo(vec3 p, float drop, float r, float emis, bool cup = true); void speedGate(vec3 p, float side); void glassRail(vec3 a, vec3 b); void infoWall(vec3 p, vec3 n, float w, float h, int page); void lightBox(vec3 c, vec3 n, float w, float h, int layer, float emis); void globe(float r);
    void tree(vec3 p, float h, float r, uint32_t seed, int leaf, vec3 leafCol, int density, int depth = 4, vec3 barkCol = {.34f, .27f, .20f});
    void bush(vec3 p, float r, int leaf, vec3 c, int n);
    void grass(vec3 p, float h, vec3 c, int layer = T_GRASS);
    void mushroom(vec3 p, float h, vec3 c, float emis);
    void ivyWall(vec3 a, vec3 b, float h, vec3 n, float dens, vec3 c);
    float keepZ = -1e9f;  // wall behind the tree: the branches turn before reaching it
    void rubble(vec3 c, vec3 ext, int n, float smin, float smax, vec3 col);
    void rebar(vec3 p, int n, float h);
    void radio(vec3 p, float yaw);
    void lampPost(vec3 p, float emis);
    void brakeShoe(); void brakeRod(); void brakePorts(float sd); void paintStroke(float w, float h); void paintBase(); void boardPiece(int i, bool lit); void stopBoard(bool ruin, bool wreck); void stopWiring(bool desks, bool ruin); void glowPaint(vec3 p); void paintBrush();  // brakes.cpp
    void ringBody(int k); void doorLever(vec3 p, vec3 n, bool open); void pipeRun(const std::vector<vec3>& p, float r, vec3 c);
    void easel(vec3 p, float yaw, int layer);
    void plantPot(vec3 p, float s, int leaf, vec3 c, bool dead, int wear = 0);
    void fern(vec3 p, float len, int n, vec3 c, bool dead = false);
    void manaca(vec3 p, float h, int leaves, int flowers, bool dead = false);
    void dumbcane(vec3 p, float h, int n, float leaf);
    void ipe(vec3 p, float h, int flowers, bool dead = false);
    void seedling(int kind);  // freshly planted seedling, with the soil at y = 0
    void potted(int kind, int stage);  // the same plant forgotten in its pot: 0 in 1977, 1 in 2089 (dry), 2 in 2240
    void rocketStatue(vec3 p);
    // Furniture and clutter of the rooms (decor.cpp). Front = +z before rotation; origin on the floor, unless noted.
    void filing(vec3 p, float yaw, int drawers, vec3 c, int open = -1);
    void typewriter(vec3 p, float yaw);
    void waterCooler(vec3 p, float yaw, bool dry);
    struct Cover { int tex; vec2 a, b; }; static Cover cover(int k); void loungeTable(vec3 p, float yaw, int mags);
    void vending(vec3 p, float yaw, float emis);
    void coatRack(vec3 p, float yaw, int style, bool doctor); void labCoat(vec3 at, float yaw, float L, int id, vec3 c, float torn); void feltHat(vec3 c);
    void trashCan(vec3 p, vec3 c, bool lying);
    void extinguisher(vec3 p, vec3 n, bool old = false);  // p: on the wall, at the middle of the cylinder; old: the paper tag is long gone
    void giltFrame(vec3 c, float w, float h);  // stepped gold frame, with a screw in each corner (facing +z)
    void framed(vec3 c, vec3 n, float w, float h, int layer, vec3 frame, float tilt = 0, vec2 uv0 = {0, 0}, vec2 uv1 = {1, 1});
    void sputnik(vec3 p, float drop, float r, float emis);
    void sunClock(vec3 c, vec3 n, float r);
    void fumeHood(vec3 p, float yaw, float emis);
    void oscilloscope(vec3 p, float yaw, float emis);
    void computer(vec3 p, float yaw, int n, float emis);
    // Panel parts, in the z = 0 plane and facing +z. em 0 is off, and without power the lights stay out.
    void gauge(vec3 c, float r, int face, float val, bool glass = true, float em = 0);  // face: 0 to 8, in the T_DIALS texture; val: 0 to 1
    void pilot(vec3 c, float r, vec3 col, float em);                                    // pilot light with a ring
    void dialPanel(float w, float h, float em, uint32_t seed, bool old = false);        // six dials, lights and switches
    void brainPanel(float em, uint32_t seed, bool old = false);                         // front of the Cérebro 57, 74 x 74 cm
    void gasCylinders(vec3 p, float yaw, int n);
    void sink(vec3 p, float yaw, float w);
    void cart(vec3 p, float yaw, int kind);  // 0 glassware, 1 parts
    void sofa(vec3 p, float yaw, float w, vec3 c);
    void floorLamp(vec3 p, vec3 c, float emis);
    void sideboard(vec3 p, float yaw, float w, bool bar);
    void curtain(vec3 a, vec3 b, float h, vec3 c, float open);
    void drillPress(vec3 p, float yaw);
    void toolChest(vec3 p, float yaw, vec3 c);
    void tires(vec3 p, int n);
    void jerrycan(vec3 p, float yaw, vec3 c);
    void junkBody(); void junkEngine(); void junkDoor(int s); void junkWheel();  // the player's car (src/junker.cpp)
    void ladder(vec3 p, float yaw, float h);
    void cableReel(vec3 p, float yaw, vec3 c);
    void cabinet(vec3 p, float yaw, int n, float emis);  // control board
    void wateringCan(vec3 p, float yaw, vec3 c);
    void hoseReel(vec3 p, vec3 n, int wear);
    void sacks(vec3 p, float yaw, int n);
    void hangingPot(vec3 p, float len, vec3 leaf, bool dead, float chain = 0);
    void wheelbarrow(vec3 p, float yaw, vec3 c, int wear);
    void beaconGuard(vec3 p); void beacon(vec3 p, bool broken, bool lit = false);  // unlit siren dome, standing on p
    void potStack(vec3 p, int n);
    void mopBucket(vec3 p, float yaw);
    void maquette(vec3 p, float yaw, bool broken);
    void planter(vec3 p, float yaw, float w, vec3 box, bool dead);
    void suitcase(vec3 p, float yaw, vec3 c); void signedForms(); void fuseItem(); void gasketItem(); void flange(vec3 p, vec3 n, float r, vec3 c); void plug(vec3 p, vec3 n); void hood(vec3 c, float w, float d, float h, float neck, vec3 k); void domeLamp(vec3 p, float emis, bool dead);
    void papers(vec3 p, int n, float r);
    void boxes(vec3 p, float yaw, int n, uint32_t seed);
    void medCross(vec3 c, vec3 n);
    // Dr. Fairfax's office (office.cpp).
    void fireplace(vec3 p, float w, float h, int fire);
    void award(vec3 p, int kind, float s);
    void chandelier(vec3 p, float drop, float r, float emis);
    void bust(vec3 p, float yaw);
    void pendulumClock(vec3 p, float yaw, int face, float swing);
    void telescope(vec3 p, float yaw, float pitch);
    void globeBar(vec3 p, float yaw, bool open);
    void hifi(vec3 p, float yaw, float emis);
    void robotTrophy(vec3 c, vec3 n);
    void flagStand(vec3 p, float yaw, bool bare);
    void speech(vec3 p, float yaw);
    // Inside the plant (interior.cpp): small bits, finishing, lobby and Cronotron room.
    void wallCalendar(vec3 p, vec3 n); void framedDiploma(vec3 p, vec3 n, float tilt, float glow, float wear);  // calendar.cpp
    void art(vec3 c, float w, float h, int layer, float emis = 0, vec2 uv0 = {0, 0}, vec2 uv1 = {1, 1}, float wear = .5f); void knob(vec3 c, float r); void bulb(vec3 c, float r, vec3 k, float emis); void gauge(vec3 c, float r, float turn, float emis); void handset(vec3 p, float yaw); void mug(vec3 p, vec3 c, float yaw = 0);
    std::vector<int> cobogo(vec3 p, float yaw, int nx, int ny, float cell, vec3 c, float gone = 0); void slats(vec3 a, vec3 b, vec3 n, float h, vec3 c, float lost = 0); void sconce(vec3 p, vec3 n, float emis); void grille(vec3 p, vec3 n, float w, float h);
    void duct(vec3 a, vec3 b, float w, float h, vec3 c, float up = 0); void cableTray(vec3 a, vec3 b, float w, int n); void fluor(vec3 p, float len, bool alongX, float emis, float drop); void wiring(vec3 p, vec3 n, int kind, float top = 0); void horn(vec3 p, vec3 n); void catwalk(vec3 a, vec3 b, float w, float gap0 = 2, float gap1 = 2); void guardRail(vec3 a, vec3 b);
    void turnstile(vec3 p, float yaw); void handFoot(vec3 p, float yaw, float emis); void badgeBoard(vec3 p, vec3 n, float w, bool torn); void dosimeters(vec3 p, vec3 n, int left); void switchboard(vec3 p, float yaw, float emis); void pigeonholes(vec3 p, vec3 n, float w, float h, bool messy); void pneumatic(vec3 p, float yaw, float top, bool open);
    void punchClock(vec3 p, vec3 n, float hour, float minute); void cardRack(vec3 p, vec3 n); void phoneBooth(vec3 p, float yaw, bool dead, float emis); void tvSet(vec3 p, float yaw, bool broken); void seatRow(vec3 p, float yaw, int n, vec3 c); void showcase(vec3 p, float yaw, float w, int kind, bool broken, float emis); void helmet(vec3 p, float yaw, vec3 c, bool diver); void atomMobile(vec3 p, float drop, float r, float emis);
    void ashStand(vec3 p); void magRack(vec3 p, float yaw, bool old); void ropeLine(const std::vector<vec3>& posts, bool closed = false); void fanBody(vec3 p, float yaw); void clayFilter(vec3 p, float yaw); void thermos(vec3 p, vec3 c); void letterTray(vec3 p, float yaw, int n); void stamps(vec3 p, float yaw);
    void relayRack(vec3 p, float yaw, int n, float emis, bool gutted); void gaugeWall(vec3 p, vec3 n, float w, float h, float emis); void controlDesk(vec3 p, float yaw, float emis, bool wreck); void suitLocker(vec3 p, float yaw, bool suit, bool broken, float emis); void diverHelmet(); void jumpSuit(bool worn, int which, float emis); void helmetRack(vec3 p, vec3 n, int k, int left); void scaffold(vec3 p, float yaw, float h);
    // Lab, workshop, greenhouse and director's office (benches.cpp).
    void geiger(vec3 p, float yaw); void chartRecorder(vec3 p, float yaw, float emis); void centrifuge(vec3 p, float yaw); void balance(vec3 p, float yaw); void ringStand(vec3 p, float yaw, vec3 liquid); void distiller(vec3 p, float yaw); void testTubes(vec3 p, float yaw, int n); void gloveBox(vec3 p, float yaw, bool broken, float emis); void safetyShower(vec3 p, float yaw); void coats(vec3 p, vec3 n, int k, int left, float torn); void fridge(vec3 p, float yaw, vec3 c, bool open); void leadCastle(vec3 p, float yaw, float emis); void dewar(vec3 p); void tongs(vec3 p, float yaw, float len); void bottles(vec3 p, float yaw, int n, uint32_t seed); void clipboard(vec3 p, float yaw); void bookPile(vec3 p, int n, uint32_t seed);
    void tool(vec3 c, int kind, float roll); void pegboard(vec3 p, vec3 n, float w, float h, float miss); void vise(vec3 p, float yaw); void grinder(vec3 p, float yaw); void metalLathe(vec3 p, float yaw); void partsBins(vec3 p, vec3 n, int nx, int ny, int open); void oilCan(vec3 p, float yaw); void paintCans(vec3 p, int n); void toolbox(vec3 p, float yaw, vec3 c, bool open); void lockers(vec3 p, float yaw, int n, int open, vec3 c); void welder(vec3 p, float yaw); void motor(vec3 p, float yaw, float s, vec3 c); void compressor(vec3 p, float yaw); void pallet(vec3 p, float yaw, int kind); void sawhorses(vec3 p, float yaw); void broom(vec3 p, vec3 n); void stain(vec3 p, float r, uint32_t seed); void craneRail(vec3 a, vec3 b, float carAt);
    void pottingBench(vec3 p, float yaw, float w, bool dry); void plank(vec3 a, float len, float w, float th, bool broken, uint32_t seed); void potShard(vec3 p, float R, float len, float yaw, uint32_t seed); void brokenPot(vec3 p, float s, float yaw, uint32_t seed, int wear); void glassShards(vec3 p, vec3 e, int n, uint32_t seed); void lyingPot(vec3 p, float yaw, float s, int wear); void spill(vec3 p, float rx, float rz, float h, int wear);  // aged.cpp
    void pottingBenchRuin(vec3 p, float yaw, float w, int wear); void seedCabinetRuin(vec3 p, float yaw, float w, int wear); void propagatorRuin(vec3 p, float yaw, float w, int wear); void beeBoxRuin(vec3 p, float yaw, int wear);
    void fade(size_t n, int wear); void sofaRuin(vec3 p, float yaw, float w, vec3 c, int wear); void benchRuin(vec3 p, float yaw, vec3 c, int wear); void stoolRuin(vec3 p, vec3 c, int wear); void sideboardRuin(vec3 p, float yaw, float w, int wear); void potStackRuin(vec3 p, int n, int wear); void sacksRuin(vec3 p, float yaw, int n, int wear);
    void seedCabinet(vec3 p, float yaw, float w, int open); void propagator(vec3 p, float yaw, float w, bool broken, bool alive); void cloche(vec3 p, float s, bool plant); void gardenTools(vec3 p, vec3 n, int wear); void thermometer(vec3 p, vec3 n); void sprinklers(vec3 a, vec3 b, float drop); void beeBox(vec3 p, float yaw); void labels(vec3 a, vec3 b, int n, uint32_t seed);
    void tapeDeck(vec3 p, float yaw, bool dead, vec3 cover); void knob3(vec3 c); void projector(vec3 p, float yaw, float emis); void filmScreen(vec3 p, float yaw, bool torn); void pumpFlange(vec3 p, vec3 n, int k, int state); void formDesk(vec3 p, bool live, bool ruin); void keyPunch(vec3 p, float yaw, bool live, bool ruin); void robotManual(vec3 p, float yaw); void parcel(vec3 p, float yaw); void fuseBox(vec3 p, vec3 n, int state); void vacuumGauge(vec3 p, vec3 n, const char* tag, bool dead); void letters2(const char* t, float h);  // src/archive.cpp
    void cradle(vec3 p, float yaw); void intercom(vec3 p, float yaw, float emis); void chess(vec3 p, float yaw, bool fallen); void cigarBox(vec3 p, float yaw); void drinksCart(vec3 p, float yaw); void umbrellaStand(vec3 p);
    // Garden and landscape (garden.cpp).
    void leafCard(vec3 o, vec3 ex, vec3 ey, int layer, vec3 shadeN);  // drawn leaf, held by its corner
    void blade(vec3 p, vec3 d, float len, float w, float droop, vec3 c0, vec3 c1, float fold = .25f);
    void rosette(vec3 p, float s, int n, vec3 c0, vec3 c1, vec3 heart, float wide = 1);  // bromeliad, agave
    void heliconia(vec3 p, float h, int n, vec3 c, bool flower);
    void bloom(vec3 p, vec3 n, float r, vec3 petal, vec3 core);
    void palm(vec3 p, float h, float r, uint32_t seed, vec3 leaf, int state);  // 0 alive, 1 neglected, 2 dead
    void araucaria(vec3 p, float h, uint32_t seed, vec3 leaf, bool dead);
    void farTree(vec3 p, float h, vec3 leaf, int n, Rng& q);
    void snag(vec3 p, float h, Rng& q, float lean = .12f);  // dry trunk, cheap
    void hedge(vec3 a, vec3 b, float w, float h, vec3 leaf, float wild, bool dead);
    void topiary(vec3 p, float r, int balls, vec3 leaf, bool dead);
    void lilyPad(vec3 p, float r, vec3 c);
    void sundial(vec3 p);
    void powerPole(vec3 p, float yaw, float lean);
    // Surface of pos(u, v), with normals by difference. flip swaps the outer side.
    template <class F> void skin(int nu, int nv, F f, bool flip) {
        uint32_t b = (uint32_t)v.size(); const float e = .002f;
        for (int i = 0; i <= nu; i++) for (int j = 0; j <= nv; j++) {
            float u = (float)i / nu, w = (float)j / nv; vec3 n = cross(f(std::min(1.f, u + e), w) - f(std::max(0.f, u - e), w), f(u, std::min(1.f, w + e)) - f(u, std::max(0.f, w - e)));
            if (length(n) < 1e-11f) { float uu = clampf(u, .01f, .99f); n = cross(f(uu + e, w) - f(uu - e, w), f(uu, std::min(1.f, w + e)) - f(uu, std::max(0.f, w - e))); } if (length(n) < 1e-11f) { const float uu = clampf(u, .01f, .99f), ww = clampf(w, .02f, .98f); n = cross(f(uu + e, ww) - f(uu - e, ww), f(uu, ww + e) - f(uu, ww - e)); }  // the point where a disc closes
            if (length(n) < 1e-11f) n = {0, flip ? -1.f : 1.f, 0}; n = normalize(n); vert(f(u, w), flip ? n * -1.f : n);
        }
        for (int i = 0; i < nu; i++) for (int j = 0; j < nv; j++) { uint32_t a = b + i * (nv + 1) + j, c = a + nv + 1; if (flip) quadv(a, a + 1, c + 1, c); else quadv(a, c, c + 1, a + 1); }
    }
  private:
    void branch(vec3 p, vec3 d, float len, float r, int depth, Rng& q, int leaf, vec3 lc, int dens, const Mat& bark);
};
