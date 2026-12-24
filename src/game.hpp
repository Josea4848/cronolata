// O jogo: estado de execução, regras, puzzles e telas.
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

enum Bind { B_FWD, B_BACK, B_LEFT, B_RIGHT, B_RUN, B_USE, B_LATA, B_LIGHT, B_PAD, B_E1, B_E2, B_E3, B_E4, B_READ, B_N };
extern const char* const BIND_NAME[B_N];
struct Config {
    int full = 1, vsync = 1, fpsMax = 0, scale = 100, fov = 75, sens = 100, sensJoy = 100, invY = 0, bob = 1, shake = 1, rumble = 1, showFps = 0, vMaster = 80, vMusic = 60, vSfx = 90, shadow = 2, refl = 1, light = 2, filter = 2, lang = LG_PT;  // filter: 0 desligado, 1 leve, 2 médio, 3 forte
    int bind[B_N];  // código de tecla do SDL, ou 1000 + botão do mouse
    int joy[B_N];   // botão do controle, ou JOY_AXIS + eixo do gatilho; -1 = nenhum
    Config(); void defaults(); void load(const std::string& f); void save(const std::string& f) const; bool operator==(const Config&) const = default;
};
constexpr float WAVE_TOL = .044f;  // folga da calibragem, para cada onda
constexpr int JOY_AXIS = 100;  // somado ao eixo do gatilho nos códigos de botão
std::string bindLabel(int code);
std::string joyLabel(int code, SDL_Gamepad* gp);  // nome do botão conforme a marca do controle

enum Item { IT_MUDA, IT_SEED, IT_CELL, IT_CRYSTAL, IT_WIRE, IT_FUSE, IT_VISTO, IT_JUNTA, IT_CARD, IT_BRUSH, IT_N };
constexpr float CRED_T = 46;  // duração dos créditos
enum Mode { G_LOADING, G_MENU, G_PLAY, G_PAUSE, G_SETTINGS, G_BINDS, G_STATION, G_PAPER, G_PAD, G_CREDITS, G_FILM };
enum Anim { AN_LAB, AN_DIR, AN_BLAST, AN_OFI, AN_SAFE, AN_SHIELD, AN_ENT, AN_LEVER, AN_N };

struct Panel {  // quadro de força: girar peças até a corrente chegar às duas saídas
    static constexpr int W = 5, H = 4; int rot[W * H]; int cx = 0, cy = 0; Panel(); int bits(int x, int y) const; std::vector<bool> flow(bool& a, bool& b) const; static int solution(int i);
};
struct PadPage { struct Stroke { std::vector<vec2> p; }; std::vector<Stroke> st; std::string text; };
struct Line { std::string who, text; float dur; };

// Um pé: onde está pousado, e o passo em andamento (t de 0 a 1; n é a passada que o pousa, -1 se for só um ajuste de T segundos).
struct Foot { vec3 p, f, to, ank; float yaw = 0, fy = 0, ty = 0, t = 1, span = 1, T = .3f, h = 0, lp = 0, pitch = 0, fr = .2f; int n = -1; };
struct Cloth { MeshData d; GpuMesh g; size_t n = 0; std::vector<std::array<float, 8>> memo; };  // roupa refeita a cada quadro (body.cpp)
// Encaixe do cartucho, em segundos: a mão chega, começa a empurrar, o clique, o fim (e a calibragem abre).
const float CART_PUSH = .86f, CART_IN = 1.32f, CART_END = 2.35f;
struct Game {
    Renderer R; Audio A; Config cfg; State s; Mode mode = G_LOADING, back = G_MENU; std::string pref; bool quit = false, headless = false; float time = 0, dt = 0; float boltT = -1, thunderT = 0, thunderPan = 0; static vec3 storm(float t, float* start = nullptr); int W = 0, H = 0;
    // Épocas
    struct EraRt { EraWorld w; EraGpu g; std::string sig; int gen = 0; } er[ERA_N]; GpuMesh part[P_N]; float an[AN_N] = {};
    int loadStage = 0; float loadPct = 0; std::string loadMsg;
    // Jogador
    vec3 vel; bool ground = true, held[B_N] = {}, space = false; float walk = 0, stepPh = 0, gait = 0, spd = 0, airK = 0, airT = 0, hipYaw = 0, hipY = .925f, hipA = 0, legErr = 0, wish = 0, bobA = 0, eyeY = 1.62f, shake = 0, landT = 0; Foot foot[2]; vec3 goDir{0, 0, -1}, pel; Cloth cloth[7]; vec3 lampD{0, 0, -1}; float lampK = 0, lampHit = 4, torchA = 0, torchT = 0; bool lampOn = false, lamp = false, turning = false, showBody = false, bodyOk = false, wasAir = false, wasMv = false; int target = -1; int prevRoom = -1;
    // Crono-Lata
    bool raised = false; float raise = 0, knob = 0, snowT = 0; float cartT = -1; int cartE = E77;  /* cartucho que está sendo encaixado */ int page = 0, sel = E57; int transOld = -1; float transT = 0; std::string denyMsg; float denyT = 0; float wave[3] = {.3f, .3f, .3f}, waveOk = 0, waveHold[3] = {}; vec2 lm{224, 226}; int waveDrag = -1, barDrag = -1; bool entNear = false;  /* ponteiro do mouse na tela da Lata, 640 x 480 */ int lastJump = 0;
    // Interações soltas (src/toys.cpp)
    ToyRt toy[ERA_N][TOY_N]; int gagN[GAG_N] = {}, toySaid[TOY_N] = {}; float tri[2] = {}, triTo[2] = {}, triZ[2] = {}; float cradleAmp(const ToyRt& r) const; void useToy(int t); void useGag(int id); void toyStep(); void toyItems(int e, std::vector<DynItem>& o); void toyLights(std::vector<Light>& o) const; void toyParticles(int e, vec3 cam);
    // Telas fixas
    int station = -1; float zoom = 0; std::string typed; int cursor = 0, tpage = 0; std::vector<std::string> words; int pass = 0, tries = 0; std::vector<std::pair<int, int>> tried; Panel panel; int safe[3] = {31, 65, 8}, form[3] = {}, punch = 0, dial = 0;  /* discos do cofre; campos da requisição; furos do cartão; estação do rádio em 1957 */ std::string stMsg; float stMsgT = 0; int noteOpen = -1, bookPage = 0, bookId = -1; int bookPages() const; float bookT = 0; int bookDir = 1;
    // Interface
    int menuI = 0; int waitBind = -1; Draw2D d0, d1, hud; std::deque<Line> lines; float punchT = -1;  /* cartão sendo perfurado */ void punchStep(float d); void punchDone(); float punchCut() const; static float punchSlide(float t); float lineT = 0, lineV = 0;  /* lineV: quanto dura a fala que está soando; as letras saem junto com ela */ void quiet(); std::string toast; float toastT = 0; float hintT = 0, radioOn = 1; bool mouseFree = true; vec2 mouse; std::vector<PadPage> pad{4}; int padPage = 0; bool drawing = false; float padMute = 0, padTip = 0;  /* aviso do bloco: segundos na tela, -1 depois que o jogador o abre */ float credT = 0;
    float endT = -1, rumbleT = 9, geigerT = 0, fps = 60; bool applyWindow = false; std::vector<Particle> parts;

    bool init(int w, int h); void shutdown(); void resize(int w, int h);
    void update(float dt); void render();
    void key(SDL_Scancode k, bool down, bool rep); void text(const char* t); void mouseMove(float dx, float dy, float x, float y); void mouseButton(int b, bool down); void wheel(float y); void action(int bind);
    // Controle (src/gamepad.cpp)
    SDL_Gamepad* gp = nullptr; bool joyOn = false, joyHeld[B_N] = {}, joyRun = false, dpad[4] = {}; float ax[6] = {}; int navDir = 0; float navT = 0, rumbleN = 0;
    void joyEvent(const SDL_Event& e); void joyButton(int code, bool down); void joyUpdate(float d); void joyClear(); void device(bool joy); vec2 joyStick(int axis) const; bool on(int b) const { return held[b] || joyHeld[b]; }
    std::string keyName(int bind) const; std::string keyTag(int bind) const; std::string hintText(std::string t) const;
    // Configurações
    int tab = 0, bindCol = 0; bool hoverOn = false; void setTab(int t); void setLang(int l); int tabAt() const; void drawTabs(); std::string setValue(int id) const; void applyGfx();
    // Regras
    void newGame(); void save(); bool readSave(State& n) const; bool load(); bool hasSave() const; void changed(); std::string signature(int e) const;
    bool available(int e) const { return s.device && (e == E57 || e == E89 || (e == E77 && s.cart77 == 2) || (e == E40 && s.cart40 == 2)); }
    bool blocked(int e, vec3 p, float h = 1.72f) const; bool tryJump(int e); void use(const Interact& a); void openStation(int id); void openNote(int id); void talkValdir(); void say(const std::string& who, const std::string& t, float d = 0); void notify(const std::string& t);
    int room(vec3 p) const; std::string targetLabel() const; void useBed(); vec3 pos() const { return {s.x, s.y, s.z}; } vec3 eye() const { return {s.x, s.y + eyeY, s.z}; } vec3 dir() const { return {std::sin(s.yaw) * std::cos(s.pitch), std::sin(s.pitch), -std::cos(s.yaw) * std::cos(s.pitch)}; }
    bool freeCam = false; Camera freeC;  // retrato de modelo, sem mão nem textos (jogador automático)
    Camera camera() const; Camera menuCam() const; int menuEra() const; void movePlayer(); void footfall(float vol); void findTarget(); void updateLata(); void lataPress(); void applySound(); void dragBar(); bool backAt() const; void drawBack(int row); void setPage(int p); bool pointing() const { return mode == G_PLAY && raised && raise > .9f && endT < 0; } void dynList(int e, std::vector<DynItem>& out); void viewModel(std::vector<DynItem>& out, const Camera& c); void poseBody(std::vector<DynItem>& out, const Camera& c); void stepBody(); float stride(float v) const, bodyBack() const; mat4 viewBasis(const Camera& c) const, lataPose(const Camera& c) const, cellPose(const Camera& c) const, torchPose(const Camera& c) const, cartPose(const Camera& c, mat4& hand, float& away) const; void lampStep(); void lampLights(std::vector<Light>& o, const Camera& c) const; void animate(); void lights(int e); void particles(int e, vec3 cam); bool calibrating() const { return raised && (s.cart77 == 1 || s.cart40 == 1); } void insertCart(int e); int calEra() const { return cartT >= 0 ? cartE : s.cart77 == 1 ? E77 : E40; } void skipCart(); void cartClick(); vec3 waveGoal() const;
    // Puzzles do Cronotron e aparelhos novos (src/puzzle.cpp)
    float needle[3] = {}, wheelA[3] = {}; void usePuzzle(const Interact& a); void puzzleItems(int e, std::vector<DynItem>& o); bool drawNewStation(int st, bool live); bool newStationKey(SDL_Scancode k); std::string noteBody(int id) const; std::string reply() const; float clockMin(int e) const; void turnDial(); void safeDials(); /* põe os discos do cofre como estão no jogo salvo */ void usePump(int k); void drawForm(bool live); void drawPunch(bool live); float filmClock() const;
    // Parada do Cronotron (src/rings.cpp)
    GpuMesh lampOf[BP_N]; float ringA[3] = {}, ringV[3] = {}, ringW[3] = {1, 1, 1}, ringF[3] = {}, ringG[3] = {}, armX[3] = {}; int armK = -1, armWhy = 0;  /* ângulo, velocidade e bambeio de cada anel; de onde e até onde freia; quanto o braço avançou; alavanca em andamento e por que ela falha: 1 ordem, 2 força */ float armT = 0, judgeT = -1, riscoT = -1, calm = 0;  /* tempo da alavanca, do julgamento e da pincelada; calm: silêncio da máquina */
    bool ringHeld(int k) const, leverUp(int k) const; float armHit() const; void ringsNow(); void freeRings(); void pullLever(int k); void turnRing(int k, int d); void stepRings(float d); void pressButton(); void usePaint(); void paintRings(); mat4 ringMat(int k) const; void ringItems(int e, std::vector<DynItem>& o); void ringSparks(); int circuit() const; void makeLamps(); void consoleBoard(Draw2D& d, float X, float Y, float z, int cur) const; void drawConsole(bool live); void consoleHud(Draw2D& d, float vw) const; bool consoleHover(float mx, float my); void consoleKey(bool up, bool dn, bool lf, bool rt, bool ok);
    // Fitas, filmes e o arquivo da Lata (src/films.cpp)
    int tapeOn = -1, film = -1, filmNext = -1, shot = 0, arq = 0, chat[ERA_N] = {}; float shotT = 0, filmHum = 0, filmV = 0, filmTip = 0;  /* filmV: duração da fala do plano */ void filmVoice(); bool filmLeave(SDL_Scancode k) const; bool outside() const { return film == FM_SAIDA && (mode == G_FILM || mode == G_CREDITS); }  /* a câmera saiu da usina */ static Camera exitCam(float t); bool goal() const { return s.era == EFIM && credT != -1; }  /* falta a conversa final */ struct Entry { int kind, id; std::string title; }; std::vector<Entry> archive() const; void openEntry(int i); void playTape(int id); void startFilm(int id); void filmStep(float d); Camera filmCam() const; int filmEra() const; void drawFilm(); void filmFx(FrameFx& fx) const; void endFilm();
    // Telas
    struct ReadLine { std::string s; int k; }; std::vector<ReadLine> readL; bool reading = false; float readY = 0; vec4 readBtn; int sign = -1;  /* pop-up do Ler (read.cpp) e a placa no meio da tela */ int findSign() const; int readable() const; void readFill(); bool readToggle(); void readPage(int dir); void readKey(SDL_Scancode k, bool rep); float readButton(Draw2D& d, float x, float y); bool overRead() const; void drawRead();
    void drawLata(); void drawStation(int st, bool live); void drawFaces(); bool facesDirty = true; void stationKey(SDL_Scancode k, bool rep); void drawHud(); void drawMenu(); enum { ASK_NONE, ASK_QUIT, ASK_NEW, ASK_CFG }; int ask = ASK_NONE, askI = 0;  /* pergunta aberta por cima da tela, e a resposta marcada: 0 sim, 1 não */ Config cfg0;  /* como estavam as configurações ao abrir a tela */ void storeCfg(); void leaveCfg(); void revertCfg(); void askOpen(int what); void askPick(int i); void askKey(SDL_Scancode k); int askAt() const; void drawAsk(); void drawSettings(); void drawBinds(); void drawPaper(); void drawBook(); void drawManual(); std::string bookHint() const; void paperFoot(float y, const std::string& t); void turnPage(int dir); struct Pocket { std::string name, text; int kind, arg; std::string tag; };  /* o que está nos bolsos; tag: legenda curta da barra */ std::vector<Pocket> pockets() const; float gotT[IT_N] = {}; int had = -1; void stepItems(float d); float itemBar(bool draw); int itm = 0; bool onBar() const; void drawPad(); void drawCredits(); void drawLoading(); void menuKey(SDL_Scancode k); void menuPick(int i); std::vector<std::string> menuItems() const; void adjust(int id, int dir); void setMode(Mode m); void startHack(); void savePad(); void loadPad(); int hoverRow(float x0, float x1, float y0, float step, int n) const;
    // Trabalho em segundo plano (luz indireta)
    struct Build { int era = 0; std::string sig; EraWorld w; }; std::future<std::shared_ptr<Build>> building; std::future<std::vector<std::pair<int, Canvas>>> pics; /* quadros com gente, desenhados durante a carga */ std::shared_ptr<Build> ready; GpuMesh stage; size_t sent = 0; bool syncBuild = false;  // época remontada fora do laço principal
    static std::shared_ptr<Build> make(int e, State st, std::string sig); bool stale(int e) const { return er[e].sig != signature(e); } void pumpBuild(bool wait = false); void install(); void ensure(int e);
    struct Job { int era, gen; std::shared_ptr<MeshData> mesh; std::vector<Light> lights; Look look; }; std::atomic<bool> gentle{false}; struct Done { int era, gen; GIData gi; }; std::deque<Job> jobs; std::vector<Done> done; std::mutex mx; std::condition_variable cv; std::thread worker; std::atomic<bool> stopWorker{false}, cancelGI{false}; int curJob = -1; void workerMain(); void queueGI(int e); void collectGI(); int giLeft = 0; bool busyGI() { std::lock_guard<std::mutex> l(mx); return curJob >= 0 || !jobs.empty() || !done.empty(); }
};
