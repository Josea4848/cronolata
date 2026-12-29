// The game: runtime state, rules, puzzles and screens.
#pragma once
#include <array>
#include <SDL3/SDL.h>
#include <condition_variable>
#include <deque>
#include <future>
#include <mutex>
#include <string>
#include "audio.hpp"
#include "render.hpp"
#include "story.hpp"
#include "toys.hpp"
#include "world.hpp"
#include "lang.hpp"

enum Bind { B_FWD, B_BACK, B_LEFT, B_RIGHT, B_RUN, B_USE, B_LATA, B_LIGHT, B_PAD, B_E1, B_E2, B_E3, B_E4, B_READ, B_DROP, B_N };
extern const char* const BIND_NAME[B_N];
struct Config {
    int perf = -1, full = 1, vsync = 1, fpsMax = 0, scale = 100, fov = 75, sens = 100, sensJoy = 100, invY = 0, bob = 1, shake = 1, rumble = 1, showFps = 0, vMaster = 80, vMusic = 60, vSfx = 90, shadow = 2, refl = 1, ao = 1, light = 2, aa = 2, detail = 2, tex = 2, glow = 1, filter = 2, lang = LG_PT, resW = 0, resH = 0, bright = 100, discord = 1;  // perf: performance mode, which overrules everything from shadow to glow and the scale; -1 = not chosen yet, on only if the graphics card is a weak one. aa: 0 off, 1 FXAA, 2 TAA; detail: how far the small things are drawn; tex: how sharp the textures are from afar; glow: around the lights; filter: 0 off, 1 light, 2 medium, 3 strong; full: 0 window, 1 full screen, 2 borderless; resW, resH: size of the picture in full screen, 0 = the monitor's own; bright: 50 to 150%
    int bind[B_N];  // SDL key code, or 1000 + mouse button
    int joy[B_N];   // controller button, or JOY_AXIS + trigger axis; -1 = none
    Config(); void defaults(); void load(const std::string& f); void save(const std::string& f) const; bool operator==(const Config&) const = default;
};
constexpr float WAVE_TOL = .044f;  // calibration tolerance, for each wave
constexpr int JOY_AXIS = 100;  // added to the trigger axis in button codes
std::string bindLabel(int code);
std::string joyLabel(int code, SDL_Gamepad* gp);  // name of the button according to the controller brand

enum Item { IT_MUDA, IT_SEED, IT_CELL, IT_CRYSTAL, IT_WIRE, IT_FUSE, IT_VISTO, IT_JUNTA, IT_CARD, IT_BRUSH, IT_N };
constexpr float CRED_T = 46;  // length of the credits
enum Mode { G_LOADING, G_MENU, G_PLAY, G_PAUSE, G_SETTINGS, G_BINDS, G_STATION, G_PAPER, G_PAD, G_CREDITS, G_FILM };
enum Anim { AN_LAB, AN_DIR, AN_BLAST, AN_OFI, AN_SAFE, AN_SHIELD, AN_ENT, AN_LEVER, AN_CAP57, AN_CAP77, AN_N };

struct Panel {  // power board: turn pieces until the current reaches both outputs
    static constexpr int W = 5, H = 4; int rot[W * H]; int cx = 0, cy = 0; Panel(); int bits(int x, int y) const; std::vector<bool> flow(bool& a, bool& b) const; static int solution(int i);
};
struct PadPage { struct Stroke { std::vector<vec2> p; }; std::vector<Stroke> st; std::string text; };
struct Line { std::string who, text; float dur; std::string said; };  // said: the English that is heard

// One foot: where it is planted, and the step in progress (t from 0 to 1; n is the stride that lands it, -1 if it is only an adjustment of T seconds).
struct Foot { vec3 p, f, to, ank; float yaw = 0, fy = 0, ty = 0, t = 1, span = 1, T = .3f, h = 0, lp = 0, pitch = 0, fr = .2f; int n = -1; };
vec3 ankleOf(const Foot& f);  // where the ankle is, with the foot turned on its ball or on its heel (body.cpp)
struct Cloth { MeshData d; GpuMesh g; size_t n = 0; std::vector<std::array<float, 8>> memo; };  // clothes rebuilt every frame (body.cpp)
// Inserting the cartridge, in seconds: the hand arrives, starts to push, the click, the end (and the calibration opens).
const float CART_PUSH = .86f, CART_IN = 1.32f, CART_END = 2.35f;
struct Game {
    Renderer R; Audio A; Config cfg; State s; Mode mode = G_LOADING, back = G_MENU; std::string pref, card; bool quit = false, headless = false; float time = 0, dt = 0; float boltT = -1, thunderT = 0, thunderPan = 0; static vec3 storm(float t, float* start = nullptr); int W = 0, H = 0;
    // Eras
    struct EraRt { EraWorld w; EraGpu g; std::string sig; int gen = 0; } er[ERA_N]; GpuMesh part[P_N]; float an[AN_N] = {};
    // Opening (src/intro.cpp): who made it (1), the warning about flashing lights (2), the headphones (3); 0 = over, or never asked for. The loading goes on behind it
    int introCard = 0; float introT = 0, introWait = 0, menuIn = 0, loadShow = 0; bool introAll = false, introSang = false; bool introOn() const { return introCard > 0; } void introStart(); void introStep(float d); void introSkip(bool all); void introKey(int k); void drawIntro();
    int loadStage = -1; float loadPct = 0; std::string loadMsg; bool lit[ERA_N] = {}, early = true; enum { GO_MENU, GO_ON, GO_NEW }; int goTo = GO_MENU;  /* early: the menu opens with one era lit (the tests wait for all of them); goTo: what the loading ends in */ void loadStep(); bool settled() const; void start(int go);
    // Player
    vec3 vel; bool ground = true, held[B_N] = {}, space = false; float walk = 0, stepPh = 0, gait = 0, spd = 0, airK = 0, airT = 0, hipYaw = 0, hipY = .925f, hipA = 0, legErr = 0, wish = 0, bobA = 0, eyeY = 1.62f, shake = 0, landT = 0; Foot foot[2]; vec3 goDir{0, 0, -1}, pel; Cloth cloth[7]; vec3 lampD{0, 0, -1}; float lampK = 0, lampHit = 4, torchA = 0, torchT = 0, holdA = 0; int holdK = 0; bool lampOn = false, lamp = false, turning = false, showBody = false, bodyOk = false, wasAir = false, wasMv = false; int target = -1; int prevRoom = -1;
    float wetA = 0; vec3 wetMix; float wetClear = 1; bool raining() const; bool sheltered(vec3 p) const; void rainStep(float d, float duck);  // rain of 1977 (src/rain.cpp): how wet what the player carries is, and how it sounds from there
    // Chrono-Tin
    bool raised = false; float raise = 0, knob = 0, snowT = 0; float cartT = -1; int cartE = E77;  /* cartridge being inserted */ int page = 0, sel = E57; int transOld = -1; float transT = 0; std::string denyMsg; float denyT = 0; float wave[3] = {.3f, .3f, .3f}, waveOk = 0, waveHold[3] = {}; vec2 lm{224, 226}; int waveDrag = -1, barDrag = -1; bool entNear = false;  /* mouse pointer on the Tin's screen, 640 x 480 */ int lastJump = 0;
    // Loose interactions (src/toys.cpp)
    ToyRt toy[ERA_N][TOY_N]; int gagN[GAG_N] = {}, toySaid[TOY_N] = {}; float tri[2] = {}, triTo[2] = {}, triZ[2] = {}; float cradleAmp(const ToyRt& r) const; void useToy(int t); void useGag(int id); void toyStep(); void toyItems(int e, std::vector<DynItem>& o); void futureItems(std::vector<DynItem>& o); void toyLights(std::vector<Light>& o) const; void toyParticles(int e, vec3 cam);
    // Fixed screens
    int station = -1; float zoom = 0; std::string typed; int cursor = 0, tpage = 0; std::vector<std::string> words; int pass = 0, tries = 0; std::vector<std::pair<int, int>> tried; Panel panel; int safe[3] = {31, 65, 8}, form = 0, punch = 0, dial = 0;  /* safe dials; material on the requisition; holes of the card; radio station in 1957 */ std::string stMsg; float stMsgT = 0; int noteOpen = -1, bookPage = 0, bookId = -1; int bookPages() const; float bookT = 0; int bookDir = 1;
    // Interface
    int menuI = 0; int waitBind = -1; Draw2D d0, d1, hud; std::deque<Line> lines; float punchT = -1;  /* card being punched */ void punchStep(float d); void punchDone(); float punchCut() const; static float punchSlide(float t); float lineT = 0, lineV = 0;  /* lineV: how long the current speech lasts; the letters come out along with it */ bool voiced = false;  /* the voice of the line on screen is on */ void quiet(); std::string toast; float toastT = 0; float hintT = 0, radioOn = 1; bool mouseFree = true; vec2 mouse; std::vector<PadPage> pad{4}; int padPage = 0; bool drawing = false; float padMute = 0, padTip = 0;  /* notepad notice: seconds on screen, -1 once the player opens it */ float credT = 0;
    float endT = -1, rumbleT = 9, geigerT = 0, fps = 60, shown = 1 / 60.f; bool applyWindow = false; int fullWas = 1;  /* where F11 goes back to */ float resWait = -1;  // a new resolution waits for the arrows to rest
    std::vector<std::pair<int, int>> sizes; int ownSize = 0; void setSizes(std::vector<std::pair<int, int>> list, int own); int sizeAt() const;  // resolutions of the monitor, largest first, and which one is its own
    std::vector<Particle> parts;

    bool init(int w, int h); void shutdown(); void resize(int w, int h);
    void adapt(float real);  // performance mode: fewer pixels while the computer cannot keep up
    int perfStep = 0, perfN = 0; bool perfStop = false; float perfT = 0, perfSum = 0, perfFirst = 0; float innerScale(int w, int h) const; int slowTick = 0, peekAt = -1;
    void update(float dt); void render(); void clock(float real) { shown = damp(shown, std::min(real, 1.f), 2, real); fps = 1 / std::max(shown, 1e-4f); }  // the counter follows the real time between two pictures, not the one the rules receive
    void key(SDL_Scancode k, bool down, bool rep); void text(const char* t); void mouseMove(float dx, float dy, float x, float y); void mouseButton(int b, bool down); void wheel(float y); float wheelY = 0; void action(int bind);
    // Controller (src/gamepad.cpp)
    SDL_Gamepad* gp = nullptr; bool joyOn = false, joyHeld[B_N] = {}, joyRun = false, dpad[4] = {}; float ax[6] = {}; int navDir = 0; float navT = 0, rumbleN = 0;
    void joyEvent(const SDL_Event& e); void joyButton(int code, bool down); void joyUpdate(float d); void joyClear(); void device(bool joy); vec2 joyStick(int axis) const; bool on(int b) const { return held[b] || joyHeld[b]; }
    std::string keyName(int bind) const; std::string keyTag(int bind) const; std::string hintText(std::string t) const;
    // Settings
    int tab = 0, bindCol = 0; float seeK = 0;  /* 1 = the scene shows behind the settings, to judge the brightness */ bool judging() const; bool hoverOn = false; void setTab(int t); void setLang(int l); int tabAt() const; void drawTabs(); std::string setValue(int id) const; void applyGfx();
    // Rules
    void newGame(bool scene = false);  /* scene: with the arrival by car */ void save(); bool readSave(State& n) const; bool load(); bool hasSave() const; void changed(); std::string signature(int e) const;
    bool available(int e) const { return s.device && (e == E57 || e == E89 || (e == E77 && s.cart77 == 2) || (e == E40 && s.cart40 == 2)); }
    bool blocked(int e, vec3 p, float h = 1.72f) const; bool tryJump(int e); void use(const Interact& a); void openStation(int id); void openNote(int id); void talkValdir(); void say(const std::string& who, const std::string& t, float d = 0, const std::string& said = ""); void sayf(const std::string& who, const char* f, std::initializer_list<std::string> a); void startLine(); void lineVoice();  /* sayf: a sentence with {} in it */ void notify(const std::string& t);
    int room(vec3 p) const; std::string targetLabel() const; void useBed(); vec3 pos() const { return {s.x, s.y, s.z}; } vec3 eye() const { return {s.x, s.y + eyeY, s.z}; } vec3 dir() const { return {std::sin(s.yaw) * std::cos(s.pitch), std::sin(s.pitch), -std::cos(s.yaw) * std::cos(s.pitch)}; }
    bool clean = false;  // no text on the screen (automatic player)
    bool freeCam = false; Camera freeC;  // portrait of a model, with no hand or text (automatic player)
    Camera camera() const; Camera menuCam() const; int menuE = E89, menuSlot = 0; int menuEra() const { return menuE; } void menuStep(); void movePlayer(); void footfall(float vol); void findTarget(); void updateLata(); void lataPress(); void applySound(); void dragBar(); bool backAt() const; void drawBack(int row); void setPage(int p); bool pointing() const { return mode == G_PLAY && raised && raise > .9f && endT < 0; } void dynList(int e, std::vector<DynItem>& out); void viewModel(std::vector<DynItem>& out, const Camera& c); void poseBody(std::vector<DynItem>& out, const Camera& c); void stepBody(); float stride(float v) const, bodyBack() const; mat4 viewBasis(const Camera& c) const, lataPose(const Camera& c) const, cellPose(const Camera& c) const, torchPose(const Camera& c) const, cartPose(const Camera& c, mat4& hand, float& away) const; void lampStep(); void stepHold(float d); mat4 holdPlace(const Camera& c) const; int holdPose() const; Part holdGlove() const; void holdItem(const mat4& M, const std::function<void(Part, const mat4&, float, float)>& put) const; void lampLights(std::vector<Light>& o, const Camera& c) const; void animate(); void lights(int e); void particles(int e, vec3 cam); bool calibrating() const { return raised && (s.cart77 == 1 || s.cart40 == 1); } void insertCart(int e); int calEra() const { return cartT >= 0 ? cartE : s.cart77 == 1 ? E77 : E40; } void skipCart(); void cartClick(); vec3 waveGoal() const;
    // Cronotron puzzles and newer devices (src/puzzle.cpp)
    float needle[3] = {}, wheelA[3] = {}; void usePuzzle(const Interact& a); void puzzleItems(int e, std::vector<DynItem>& o); bool drawNewStation(int st, bool live); bool newStationKey(SDL_Scancode k); std::string noteBody(int id) const; std::string reply() const; float clockMin(int e) const; void turnDial(); void safeDials(); /* sets the safe dials to what the saved game says */ void usePump(int k); void drawForm(bool live); void drawPunch(bool live); float filmClock() const;
    // Cronotron shutdown (src/rings.cpp)
    GpuMesh lampOf[BP_N]; float ringA[3] = {}, ringV[3] = {}, ringW[3] = {1, 1, 1}, ringF[3] = {}, ringG[3] = {}, armX[3] = {}; int armK = -1, armWhy = 0;  /* angle, speed and wobble of each ring; where it brakes from and to; how far the arm has moved; lever in progress and why it fails: 1 order, 2 power */ float armT = 0, judgeT = -1, riscoT = -1, calm = 0;  /* time of the lever, of the verdict and of the brush stroke; calm: silence of the machine */
    bool ringHeld(int k) const, leverUp(int k) const; float armHit() const; void ringsNow(); void freeRings(); void pullLever(int k); void turnRing(int k, int d); void stepRings(float d); void pressButton(); void usePaint(); void paintRings(); mat4 ringMat(int k) const; void ringItems(int e, std::vector<DynItem>& o); void ringSparks(); int circuit() const; void makeLamps(); void consoleBoard(Draw2D& d, float X, float Y, float z, int cur) const; void drawConsole(bool live); void consoleHud(Draw2D& d, float vw) const; bool consoleHover(float mx, float my); void consoleKey(bool up, bool dn, bool lf, bool rt, bool ok);
    // Tapes, films and the Tin's archive (src/films.cpp)
    int tapeOn = -1, tapeN = 0 /* lines of the tape still to come */; bool tapeHere = false;  /* it plays on a recorder of the scenery, not on the Tin */ struct Ear { float gain = 1, pan = 0, clear = 1; } ear; void listen(float d);  /* how that recorder reaches the player: strength, side and how muffled */ int film = -1, filmNext = -1, shot = 0, arq = 0, chat[ERA_N] = {}; float shotT = 0, filmHum = 0, filmV = 0, filmL = 0, filmTip = 0;  /* length of the shot's speech, alone and with the silence after it */ void filmVoice(); int filmReel() const; bool recording() const { return mode == G_FILM ? film >= 0 && film < FM_N : tapeOn >= 0 && ear.gain > .05f && mode != G_MENU && mode != G_CREDITS; } int song() const;  /* the music of the moment: none while a tape, a film or a video plays */ float shotDur() const; bool filmLeave(SDL_Scancode k) const; bool outside() const { return film == FM_SAIDA && (mode == G_FILM || mode == G_CREDITS); }  /* the camera has left the plant */ static Camera exitCam(float t); bool goal() const { return s.era == EFIM && credT != -1; } bool talking() const { return s.era == EFIM && credT == -1 && mode == G_PLAY; }  /* the one conversation nobody may walk out of */  /* the final conversation is still missing */ enum { AR_MANUAL, AR_PAPER, AR_TAPE, AR_FILM, AR_N }; static constexpr int SHELF_ROWS = 10; struct Entry { int kind, id; std::string title; int group = 0; }; struct Shelf { int group = 0, first = 0, n = 0, from = 0, count[AR_N] = {}; };  /* the group on screen: its first entry, how many, and the first one that fits */ std::vector<Entry> archive() const; Shelf shelf(const std::vector<Entry>& all) const; void openEntry(int i); void playTape(int id, bool here = false); void startFilm(int id); void filmStep(float d); Camera filmCam() const; int filmEra() const; void drawFilm(); void filmFx(FrameFx& fx) const; void endFilm();
    // Arrival by car, when a new game starts (src/arrival.cpp)
    bool arriving() const { return film == FM_CHEGADA && mode == G_FILM; } bool bootsOut() const; void welcome(); void arriveStart(); void arriveStep(float was, float d); void arriveEnd(); void arrivePose(float t); static Camera arriveCam(float t); void arriveItems(std::vector<DynItem>& o); void arriveDust(); vec3 actP; float actYaw = 0;  /* where the player stands in the scene; the saved position does not move */
    // Screens
    struct ReadLine { std::string s; int k; }; std::vector<ReadLine> readL; bool reading = false; float readY = 0; vec4 readBtn; int sign = -1;  /* the Read pop-up (read.cpp) and the sign at the center of the screen */ int findSign() const; int readable() const; void readFill(); bool readToggle(); void readPage(int dir); void readKey(SDL_Scancode k, bool rep); float readButton(Draw2D& d, float x, float y); bool overRead() const; void drawRead();
    void drawLata(); void drawStation(int st, bool live); void drawFaces(); bool facesDirty = true; void stationKey(SDL_Scancode k, bool rep); void drawHud(); void drawMenu(); enum { ASK_NONE, ASK_QUIT, ASK_NEW, ASK_CFG }; int ask = ASK_NONE, askI = 0;  /* question open on top of the screen, and the marked answer: 0 yes, 1 no */ Config cfg0;  /* what the settings were when the screen was opened */ void storeCfg(); std::string presence() const;  /* what Discord shows; "" with the option off */ void leaveCfg(); void revertCfg(); void askOpen(int what); void askPick(int i); void askKey(SDL_Scancode k); int askAt() const; void drawAsk(); void drawSettings(); void drawBinds(); void drawPaper(); void drawBook(); void drawManual(); std::string bookHint() const; void paperFoot(float y, const std::string& t); void turnPage(int dir); struct Pocket { std::string name, text; int kind, arg; std::string tag; };  /* what is in the pockets; tag: short caption for the bar */ std::vector<Pocket> pockets() const; float gotT[IT_N] = {}; int had = -1; void stepItems(float d); float itemBar(bool draw); float cellA = 0;  /* the cell comes up into the hand (1) and goes away (0) */ int selAt() const; bool holding(int kind) const { return s.hand == kind + 1; } bool barOn() const; void setHand(int h); void pick(int slot); void stepHand(int k); void dropItem(); vec3 dropAt(int k) const; void settleDrops(); bool clear(vec3& p) const; int aimDrop(vec3 o, vec3 d, float reach, float& score) const; std::string dropName(int k) const; void takeDrop(int k); int& carried(int item); bool potGone(int m) const { return s.muda == m || s.bed == m || s.lies(IT_MUDA, m); }  /* the seedling is not on the bench */ void stepDrop(float d); void dropItems(int e, std::vector<DynItem>& out); int fallK = -1; float fallT = 0; vec3 fallP;  /* the item falling from the hand (drop.cpp) */ bool onBar() const; void drawPad(); void drawCredits(); void drawLoading(); void menuKey(SDL_Scancode k); void menuPick(int i); std::vector<std::string> menuItems() const; void adjust(int id, int dir); void setMode(Mode m); void startHack(); void savePad(); void loadPad(); int hoverRow(float x0, float x1, float y0, float step, int n) const;
    // Background work (indirect light)
    struct Build { int era = 0; std::string sig; EraWorld w; }; std::future<std::shared_ptr<Build>> building; std::future<std::vector<Canvas>> madeTex; std::future<std::vector<std::pair<int, Canvas>>> pics; /* pictures with people, drawn during loading */ std::vector<std::future<MeshB>> madePart; std::vector<std::future<std::shared_ptr<Build>>> madeEra; std::shared_ptr<Build> ready; GpuMesh stage; size_t sent = 0; bool syncBuild = false;  // era rebuilt outside the main loop
    static std::shared_ptr<Build> make(int e, State st, std::string sig); bool stale(int e) const { return er[e].sig != signature(e); } void pumpBuild(bool wait = false); void install(); void ensure(int e);
    struct Job { int era, gen; std::shared_ptr<MeshData> mesh; std::vector<Light> lights; Look look; }; std::atomic<bool> gentle{false}; struct Done { int era, gen; GIData gi; }; std::deque<Job> jobs; std::vector<Done> done; std::mutex mx; std::condition_variable cv; std::thread worker; std::atomic<bool> stopWorker{false}, cancelGI{false}; int curJob = -1; void workerMain(); void queueGI(int e); void collectGI(); bool busyGI() { std::lock_guard<std::mutex> l(mx); return curJob >= 0 || !jobs.empty() || !done.empty(); }
};
