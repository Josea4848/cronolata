#include <future>
#include "game.hpp"
#include "gpu.hpp"
#include "speech.hpp"
#include "hands.hpp"
#include <cstdio>
#include <cstring>
#include <fstream>
#include <sstream>
#include "textures.hpp"

const char* const BIND_NAME[B_N] = {"Andar para a frente", "Andar para trás", "Andar para a esquerda", "Andar para a direita", "Correr", "Usar / pegar", "Erguer a Crono-Lata", "Lanterna", "Bloco de notas", "Salto rápido: 1957", "Salto rápido: 1977", "Salto rápido: 2089", "Salto rápido: 2240", "Ler o que está escrito", "Largar o item"};
static const Era QUICK[4] = {E57, E77, E89, E40};

Config::Config() { defaults(); }
void Config::defaults() { const int d[B_N] = {SDL_SCANCODE_W, SDL_SCANCODE_S, SDL_SCANCODE_A, SDL_SCANCODE_D, SDL_SCANCODE_LSHIFT, SDL_SCANCODE_E, SDL_SCANCODE_TAB, SDL_SCANCODE_F, SDL_SCANCODE_N, SDL_SCANCODE_F1, SDL_SCANCODE_F2, SDL_SCANCODE_F3, SDL_SCANCODE_F4, SDL_SCANCODE_R, SDL_SCANCODE_Q};
    const int j[B_N] = {-1, -1, -1, -1, SDL_GAMEPAD_BUTTON_LEFT_STICK, SDL_GAMEPAD_BUTTON_WEST, SDL_GAMEPAD_BUTTON_NORTH, SDL_GAMEPAD_BUTTON_RIGHT_STICK, SDL_GAMEPAD_BUTTON_BACK, SDL_GAMEPAD_BUTTON_DPAD_UP, SDL_GAMEPAD_BUTTON_DPAD_RIGHT, SDL_GAMEPAD_BUTTON_DPAD_DOWN, SDL_GAMEPAD_BUTTON_DPAD_LEFT, JOY_AXIS + SDL_GAMEPAD_AXIS_LEFT_TRIGGER, SDL_GAMEPAD_BUTTON_EAST};
    for (int i = 0; i < B_N; i++) bind[i] = d[i], joy[i] = j[i]; }
#define CFG(X) X(perf) X(full) X(vsync) X(fpsMax) X(scale) X(fov) X(sens) X(sensJoy) X(invY) X(bob) X(shake) X(rumble) X(shadow) X(refl) X(ao) X(light) X(aa) X(detail) X(tex) X(glow) X(filter) X(showFps) X(vMaster) X(vMusic) X(vSfx) X(lang) X(resW) X(resH) X(bright) X(discord)
#define ST_I(X) X(era) X(device) X(cart77) X(cart40) X(labOpen) X(dirOpen) X(ofiOpen) X(coreOpen) X(muda) X(bed) X(bedEra) X(safeOpen) X(disco) X(seed) X(hacked) X(shield) X(crystal) X(panel) X(cell) X(lids) X(ring0) X(ring1) X(ring2) X(stops) X(pincel) X(risco) X(done) X(wire) X(relay) X(fuse) X(fuseIn) X(valves) X(pedido) X(visto) X(junta) X(card) X(prog) X(hand) X(tapes) X(films) X(notes) X(jumps) X(talks) X(hints)
#define ST_F(X) X(x) X(y) X(z) X(yaw) X(pitch) X(time)
static int slot(int i) { return i < B_USE ? i : i + 1; }  // number of the action in the file: 5 was the jump, which is gone, and the others keep the number they had
void Config::load(const std::string& f) { std::ifstream in(f); std::string k; int keys = 1; while (in >> k) { int v; if (!(in >> v)) break; if (k == "keys") keys = v;
#define X(n) if (k == #n) n = v;
    CFG(X)
#undef X
    for (int i = 0; i < B_N; i++) { if (i >= B_RUN && k == "joy" + std::to_string(slot(i))) joy[i] = v; if (k == "bind" + std::to_string(slot(i))) bind[i] = v; } }
    if (keys < 2) for (int i = 0; i < 4; i++) if (bind[B_E1 + i] == SDL_SCANCODE_1 + i) bind[B_E1 + i] = SDL_SCANCODE_F1 + i;  // the numbers used to jump; now they select items
    scale = std::clamp(scale, 50, 150); fov = std::clamp(fov, 55, 105); sens = std::clamp(sens, 10, 400); full = std::clamp(full, 0, 2); bright = std::clamp(bright, 50, 150); if (resW < 1 || resH < 1) resW = resH = 0; lang = std::clamp(lang, 0, LG_N - 1); }
void Config::save(const std::string& f) const { std::ofstream o(f); o << "keys 2\n";
#define X(n) o << #n << ' ' << n << '\n';
    CFG(X)
#undef X
    for (int i = 0; i < B_N; i++) o << "bind" << slot(i) << ' ' << bind[i] << "\njoy" << slot(i) << ' ' << joy[i] << '\n'; }
std::string bindLabel(int c) {
    if (c >= 1000) { const char* n[] = {"?", "Mouse esq.", "Mouse meio", "Mouse dir.", "Mouse 4", "Mouse 5"}; return tr(n[std::clamp(c - 1000, 0, 5)]); }
    switch (c) { case SDL_SCANCODE_TAB: return "TAB"; case SDL_SCANCODE_SPACE: return tr("ESPAÇO"); case SDL_SCANCODE_LSHIFT: return "SHIFT"; case SDL_SCANCODE_RSHIFT: return tr("SHIFT dir."); case SDL_SCANCODE_LCTRL: return "CTRL"; case SDL_SCANCODE_LALT: return "ALT"; case SDL_SCANCODE_RETURN: return "ENTER"; case SDL_SCANCODE_UP: return "↑"; case SDL_SCANCODE_DOWN: return "↓"; case SDL_SCANCODE_LEFT: return "←"; case SDL_SCANCODE_RIGHT: return "→"; default: break; }
    const char* n = SDL_GetKeyName(SDL_GetKeyFromScancode((SDL_Scancode)c, SDL_KMOD_NONE, false)); if (!n || !*n) n = SDL_GetScancodeName((SDL_Scancode)c); std::string r = n && *n ? n : "?"; if (r.size() == 1 && r[0] >= 'a' && r[0] <= 'z') r[0] -= 32; return r;
}

// ---------------------------------------------------------------- Power board
// Connection bits: N=1 E=2 S=4 W=8. The solution is drawn by hand; the pieces start out rotated.
static const int SOL[20] = {3, 6, 12, 6, 10, /**/ 12, 5, 7, 9, 3, /**/ 3, 9, 5, 7, 5, /**/ 7, 3, 3, 10, 10};
static const int SCR[20] = {1, 1, 3, 2, 1, 2, 1, 1, 2, 0, 3, 1, 1, 2, 0, 1, 3, 2, 1, 1};
int Panel::solution(int i) { return SOL[i]; }
Panel::Panel() { for (int i = 0; i < W * H; i++) rot[i] = SCR[i]; }
int Panel::bits(int x, int y) const { int b = SOL[y * W + x]; for (int k = 0; k < rot[y * W + x] % 4; k++) b = ((b << 1) | (b >> 3)) & 15; return b; }
std::vector<bool> Panel::flow(bool& a, bool& b) const {
    std::vector<bool> on(W * H, false); std::vector<int> st; a = b = false; if (bits(0, 1) & 8) { on[W] = true; st.push_back(W); }
    while (!st.empty()) { int i = st.back(); st.pop_back(); int x = i % W, y = i / W, c = bits(x, y); const int dx[4] = {0, 1, 0, -1}, dy[4] = {-1, 0, 1, 0}; for (int k = 0; k < 4; k++) if (c & (1 << k)) { int X = x + dx[k], Y = y + dy[k]; if (X == W && Y == 0) a = true; if (X == W && Y == 3) b = true; if (X < 0 || Y < 0 || X >= W || Y >= H) continue; int j = Y * W + X; if (!on[j] && (bits(X, Y) & (1 << ((k + 2) % 4)))) { on[j] = true; st.push_back(j); } } }
    return on;
}

// ---------------------------------------------------------------- Startup, eras and light
// Channel change: the picture loses sync, the static comes in and, at TV_CUT, the new channel enters, rolling and in black and white.
static const float TV_CUT = .16f, TV_END = 1.05f;
static void channel(FrameFx& fx, float t) {
    if (t < 0 || t > TV_END) return; float a = t / TV_CUT, b = t - TV_CUT; if (b < 0) { fx.sync = a * a; fx.stat = smooth(.3f, 1, a); fx.tape = a; return; }
    fx.stat = b < .18f ? 1 : std::exp(-(b - .18f) * 9); if (fx.stat < .01f) fx.stat = 0; fx.sync = b < .18f ? 1 : std::exp(-(b - .18f) * 7); if (fx.sync < .02f) fx.sync = 0; fx.tape = 1 - smooth(.38f, .89f, b); float r = 1 - b / .64f; fx.roll = r > 0 ? r * r * 1.9f : 0; fx.roll -= std::floor(fx.roll);
}
bool Game::init(int w, int h) {
    W = w; H = h; cfg.load(pref + "config.txt"); lang = cfg.lang; applyGfx(); const float k = innerScale(w, h); if (!R.init(std::max(320, (int)(w * k)), std::max(180, (int)(h * k)), w, h)) return false;
    A.master = cfg.vMaster / 100.f; A.music = cfg.vMusic / 100.f; A.sfx = cfg.vSfx / 100.f; if (!headless) A.init(); worker = std::thread([this] { workerMain(); }); loadPad(); return true;
}
void Game::shutdown() { stopWorker = true; cancelGI = true; noPictures = true; cv.notify_all(); if (worker.joinable()) worker.join(); if (pics.valid()) pics.wait(); if (building.valid()) building.wait(); A.quit(); (mode == G_SETTINGS || mode == G_BINDS ? cfg0 : cfg).save(pref + "config.txt"); }  // closed the window without answering: what was saved stands
void Game::applyGfx() { if (cfg.perf < 0) cfg.perf = !headless && gpu::weak(card); cfg.shadow = std::clamp(cfg.shadow, 0, 2); cfg.light = std::clamp(cfg.light, 0, 2); cfg.aa = std::clamp(cfg.aa, 0, 2); cfg.detail = std::clamp(cfg.detail, 0, 2); cfg.tex = std::clamp(cfg.tex, 0, 2); const bool p = cfg.perf; R.setLite(p); R.setDetail(p ? 0 : cfg.detail, p ? 0 : cfg.tex, !p && cfg.glow); if (R.setQuality(p ? 0 : cfg.shadow, !p && cfg.refl, !p && cfg.ao, p ? 0 : cfg.light, p ? 1 : cfg.aa)) for (auto& e : er) if (e.g.sunTex) { R.dropShadows(e.g); R.prepareEra(e.g); } }
// Some systems accept the resolution and keep the picture at the size it was (XWayland). There, the 3D is drawn with as many pixels as the chosen size would have.
// How much of the window's size the 3D is drawn with. In performance mode the count of pixels has a ceiling, because it is what costs the most, and goes down in steps while the game cannot reach 40 pictures per second.
static const float PERF_AREA = 1280 * 720, PERF_K[] = {1, .85f, .72f, .6f}; static const int PERF_LAST = 3;
float Game::innerScale(int w, int h) const { const float a = (float)w * h; float k = cfg.scale / 100.f; if (!headless && cfg.full == 1 && cfg.resW) k *= std::min(1.f, std::sqrt((float)cfg.resW * cfg.resH / a)); return cfg.perf > 0 ? std::min(k, std::sqrt(PERF_AREA / a)) * PERF_K[perfStep] : k; }
void Game::adapt(float real) {
    if (cfg.perf <= 0) { perfStep = 0; perfStop = false; perfFirst = perfT = 0; return; } if ((mode != G_PLAY && mode != G_FILM) || real > .5f || !settled() || perfStop) { perfT = -.6f; perfN = 0; perfSum = 0; return; }  // the lights of the other eras, done behind the game, would count as a slow computer
    if ((perfT += real) < 0) return; perfSum += real; perfN++; if (perfT < 2.5f) return; const float mean = perfSum / perfN; perfT = -.6f; perfSum = 0; perfN = 0; int to = perfStep;
    if (perfStep == PERF_LAST && perfFirst > 0) { if (mean > perfFirst * .93f) to = 0, perfStop = true; perfFirst = 0; }  // not even the smallest one helped: the delay is somewhere else, so it goes back to the sharp picture
    else if (perfStep < PERF_LAST && mean > std::max(1 / 40.f, cfg.fpsMax > 0 ? 1.1f / cfg.fpsMax : 0.f)) { if (!perfStep) perfFirst = mean; to++; }
    if (to != perfStep) { perfStep = to; resize(W, H); }
}
void Game::resize(int w, int h) { if (w < 16 || h < 16) return; W = w; H = h; const float k = innerScale(w, h); int iw = std::max(320, (int)(w * k)), ih = std::max(180, (int)(h * k)); if (iw != R.W || ih != R.H || w != R.OW || h != R.OH) R.resize(iw, ih, w, h); }
// The monitor's own size is kept as 0, so it follows a change of monitor. A size this monitor does not have goes back to it.
void Game::setSizes(std::vector<std::pair<int, int>> list, int own) { sizes = std::move(list); ownSize = own; for (Config* c : {&cfg, &cfg0}) { bool has = false; for (int i = 0; i < (int)sizes.size(); i++) has |= i != own && sizes[i] == std::pair(c->resW, c->resH); if (!has) c->resW = c->resH = 0; } }
int Game::sizeAt() const { for (int i = 0; i < (int)sizes.size(); i++) if (cfg.resW && sizes[i] == std::pair(cfg.resW, cfg.resH)) return i; return ownSize; }
void Game::workerMain() {
    for (;;) { Job j; { std::unique_lock<std::mutex> l(mx); cv.wait(l, [&] { return stopWorker || !jobs.empty(); }); if (stopWorker) return; j = std::move(jobs.front()); jobs.pop_front(); curJob = j.era; cancelGI = false; } GIData g = bakeGI(*j.mesh, j.lights, j.look, &cancelGI, &gentle); std::lock_guard<std::mutex> l(mx); curJob = -1; if (!cancelGI) done.push_back({j.era, j.gen, std::move(g)}); }
}
void Game::queueGI(int e) { std::lock_guard<std::mutex> l(mx); for (auto it = jobs.begin(); it != jobs.end();) it = it->era == e ? jobs.erase(it) : it + 1; if (curJob == e) cancelGI = true; Job j{e, ++er[e].gen, std::make_shared<MeshData>(std::move(static_cast<MeshData&>(er[e].w.mesh))), er[e].w.lights, er[e].w.look}; if (e == s.era) jobs.push_front(std::move(j)); else jobs.push_back(std::move(j)); cv.notify_one(); }
void Game::collectGI() { std::vector<Done> d; { std::lock_guard<std::mutex> l(mx); d.swap(done); } for (auto& x : d) if (x.gen == er[x.era].gen) { R.uploadGI(er[x.era].g, x.gi); lit[x.era] = true; } }
std::string Game::signature(int e) const {
    std::ostringstream o; int pl = s.ipe() ? 100 : s.plant(e) > PL_SPROUT ? s.bed * 10 + s.plant(e) + (s.bedEra == E57 ? 0 : 5) : 0;
    if (e == E57) o << s.labOpen << s.dirOpen << s.safeOpen << s.panel; else if (e == E77) o << pl << (s.cart40 > 0) << s.coreOpen << s.ofiOpen << s.done << (s.cell >= CELL_CAP57 && s.cell != CELL_FLOOR) << s.fuseIn << (s.pedido > 0) << (pedOk(s.pedido) && !pedPego(s.pedido)) << (s.junta == State::JUNTA_OK); else if (e == E89) o << pl << (s.cart77 > 0) << s.shield << s.wet(); else if (e == E40) o << pl << s.shield << s.wet() << (s.prog == 0x66); else o << pl;
    return o.str();
}
// A whole era takes tens of milliseconds to build: that happens in another thread, the upload to the GPU is sliced, and the swap is instant.
std::shared_ptr<Game::Build> Game::make(int e, State st, std::string sig) {
    auto b = std::make_shared<Build>(); b->era = e; b->sig = std::move(sig); buildEra((Era)e, st, b->w); b->w.col.push_back({POS_VALDIR - vec3{.33f, 0, .33f}, POS_VALDIR + vec3{.33f, 1.6f, .33f}}); b->w.survey(); b->w.mesh.split(5); return b;
}
void Game::install() {
    int e = ready->era; std::swap(er[e].w, ready->w); std::swap(er[e].g.mesh, stage); stage.free(); er[e].sig = ready->sig; ready.reset(); sent = 0; for (auto& l : er[e].w.lights) if (l.anim == 2) l.cosO = -1.5f; er[e].g.lights = er[e].w.lights; er[e].g.look = er[e].w.look; R.prepareEra(er[e].g); queueGI(e);
}
void Game::pumpBuild(bool wait) {
    if (ready && ready->sig != signature(ready->era)) { ready.reset(); stage.free(); sent = 0; }
    if (ready) { if (stage.send(ready->w.mesh, sent, wait ? ~size_t(0) : 4u << 20)) install(); return; }
    if (building.valid()) { if (wait || building.wait_for(std::chrono::seconds(0)) == std::future_status::ready) ready = building.get(); return; }
    for (int k = -1; k < ERA_N; k++) { int e = k < 0 ? s.era : k; if (stale(e)) { building = std::async(std::launch::async, make, e, s, signature(e)); return; } }
}
void Game::ensure(int e) { if (!stale(e)) return; if (building.valid()) building.get(); stage.free(); sent = 0; ready = make(e, s, signature(e)); stage.send(ready->w.mesh, sent, ~size_t(0)); install(); }
void Game::changed() { facesDirty = true; if (syncBuild) for (int e = 0; e < ERA_N; e++) while (stale(e)) pumpBuild(true); findTarget(); save(); }

// ---------------------------------------------------------------- Playthrough
static std::string slotKey(int k) { return std::string("drop") + (char)(k < 10 ? '0' + k : 'a' + k - 10); }  // name of each place on the floor in the save
void Game::save() { if (mode == G_LOADING) return; std::ofstream o(pref + "save.txt"); 
#define X(n) o << #n << ' ' << s.n << '\n';
    ST_I(X) ST_F(X)
#undef X
    for (int k = 0; k < FL_N; k++) if (s.fallen(k)) { const auto& d = s.drop[k]; const std::string n = slotKey(k); o << n << "e " << d.e << '\n' << n << "x " << d.x << '\n' << n << "z " << d.z << '\n'; if (k >= FL_LOOSE) o << n << "k " << d.k << '\n' << n << "v " << d.v << '\n'; }
}
bool Game::hasSave() const { return std::ifstream(pref + "save.txt").good(); }
bool Game::readSave(State& n) const { std::ifstream in(pref + "save.txt"); if (!in) return false; std::string k; double v; bool now = false, old = true; while (in >> k >> v) { now |= k == "valves"; old &= k != "stops";
    if (k == "sapling") { if (v == 1) n.muda = MU_IPE; else if (v == 2) n.bed = MU_IPE, n.bedEra = E57; }  // saves from when only the ipê existed
#define X(m) if (k == #m) n.m = (int)v;
    ST_I(X)
#undef X
#define X(m) if (k == #m) n.m = (float)v;
    ST_F(X)
#undef X
    if (k.size() == 6 && k.rfind("drop", 0) == 0) for (int i = 0; i < FL_N; i++) if (k.compare(0, 5, slotKey(i)) == 0) { auto& d = n.drop[i]; (k[5] == 'e' ? d.e : k[5] == 'x' ? d.x : k[5] == 'z' ? d.z : k[5] == 'k' ? d.k : d.v) = (int)v; }
    } for (auto& d : n.drop) { d.e = std::clamp(d.e, 0, (int)ERA_N - 1); const int top = d.k == IT_MUDA ? MU_N - 1 : d.k == IT_FUSE ? 3 : d.k == IT_JUNTA ? 4 : d.k == IT_CARD ? 256 : d.k == IT_VISTO || d.k == IT_BRUSH ? 1 : 0; d.v = std::clamp(d.v, 0, top); } if (!now) n.notes &= 0x5FF;  // save from before the new puzzles: the other bits meant something else
    if (old) { const State z; for (int k = 0; k < 3; k++) n.ring(k) = n.done ? RING_SOL[k] : z.ring(k); n.stops = n.done ? 3 : 0; }  // save from when the shutdown was a different one: it starts over, and the rest stays
    if (n.prog >> 4 == 9) n.prog = 3 << 4 | (n.prog & 15);  // Watching used to be task 9
    if (const int q = n.pedido - 1; n.pedido < 0 || (q & 511) > 5) n.pedido = q > 0 && q & 256 && (q & 7) < 6 ? 1 + (q & 7) + (q & PED_PEGO) : 0;  // the requisition used to have a department, a stamp and a signature, each in its own bits
    n.era = std::clamp(n.era, 0, (int)ERA_N - 1); n.lids = (n.lids & 2) | !n.stored(); return true; }  // once it has the cell, the capsule of 1957 is closed
bool Game::load() { State n; if (!readSave(n)) return false; s = n; safeDials(); ringsNow(); lines.clear(); credT = 0; film = filmNext = -1; cartT = punchT = -1; had = -1; if (s.cell == CELL_HAND) s.cell = s.era == E77 ? CELL_CAP77 : CELL_BAY, s.lids = s.era != E77; for (int i = 0; i < AN_N; i++) an[i] = 0; an[AN_LAB] = s.labOpen; an[AN_DIR] = s.dirOpen; an[AN_BLAST] = an[AN_LEVER] = s.coreOpen; an[AN_OFI] = s.ofiOpen; an[AN_SAFE] = s.safeOpen; an[AN_SHIELD] = s.shield; an[AN_CAP57] = s.lids & 1; an[AN_CAP77] = s.lids >> 1 & 1; for (int e = 0; e < ERA_N; e++) ensure(e); fallK = -1; settleDrops();
    // An object may have moved since the game was saved: a player left inside it goes out to the nearest free spot, in the same room
    const vec3 p = pos(); for (float r = .2f; blocked(s.era, pos()) && r < 4; r += .1f) for (int k = 0; k < 16; k++) { const vec3 q = p + vec3{std::cos(k * PI / 8) * r, 0, std::sin(k * PI / 8) * r}; if (room(q) == room(p) && !blocked(s.era, q)) { s.x = q.x; s.z = q.z; break; } }
    return true; }
void Game::newGame(bool scene) { s = State(); fallK = -1; cartT = punchT = -1; had = -1; padTip = 0; vel = {}; for (float& a : an) a = 0; an[AN_CAP57] = 1; raised = false; raise = 0; sel = E57; panel = Panel(); film = filmNext = -1; credT = 0; arq = 0; lines.clear(); for (auto& e : toy) for (auto& t : e) t = ToyRt(); for (int& g : gagN) g = 0; for (int& g : toySaid) g = 0; endT = -1; transOld = -1; safeDials(); ringsNow(); form = dial = punch = 0; words.clear(); lamp = false; page = 0; pad.assign(4, {}); savePad(); for (int e = 0; e < ERA_N; e++) ensure(e); R.resetTAA = true; setMode(G_PLAY); save(); if (scene) startFilm(FM_CHEGADA); else welcome(); }
void Game::welcome() { say("", "2089. Serra da Aurora.", 3.5f); say("", "Os antigos diziam que havia uma estação aqui, e que ela parou o relógio do mundo.", 5); }
// Language change: menus, hints and captions. What is written in the world does not change (WORLD_LANG), and those who can't read English use Read.
void Game::setLang(int l) { cfg.lang = l; lang = l; facesDirty = true; toastT = denyT = 0; }
void Game::notify(const std::string& t) { toast = t; toastT = 3.6f; }
void Game::say(const std::string& who, const std::string& text, float d, const std::string& said) {
    std::string en = said; if (!who.empty() && en.empty()) { const InTongue english(LG_EN); en = tr(text); }
    lines.push_back({who, text, d > 0 ? d : 2.0f + utf8len(tr(text)) * .052f, en}); if (lines.size() == 1) startLine();
}
void Game::sayf(const std::string& who, const char* f, std::initializer_list<std::string> a) { std::string en; { const InTongue english(LG_EN); en = trf(f, a); } say(who, trf(f, a), 0, en); }
// The line at the front of the queue begins: whoever has a name speaks, in English, and the caption waits for the voice.
void Game::startLine() {
    lineT = lineV = 0; voiced = false; if (lines.empty() || lines.front().who.empty()) return; Line& l = lines.front(); const auto k = speech::pieces(l.said); if (k.empty()) { noVoice(l.said); return; }
    for (int c : k) lineV += speech::length(c) + .05f; if (mode == G_PLAY) lineVoice();
    if (const float t = speech::talk(k[0]); t <= 0) l.dur = std::max(l.dur, lineV + .8f);
    else { l.dur = lines.size() > 1 ? speech::length(k[0]) - speech::JOIN : std::max(l.dur, lineV); lineV = t; }  // the people of a scene answer each other as recorded: its clips already have the silences
}
// The voice of the line on screen, from where the caption is. A screen opened on top (a note, the pause, a panel) stops both; when it closes, setMode calls this and both go on.
void Game::lineVoice() { if (lines.empty() || lineT >= lineV) return; A.speak(speech::pieces(lines.front().said), std::max(0.f, lineT - .3f)); voiced = true; }
void Game::quiet() { lines.clear(); tapeOn = -1; lineT = lineV = 0; voiced = false; A.hush(); }  // cuts the caption and the voice together

int Game::room(vec3 p) const { if (p.z > -4 && p.z < 6 && std::fabs(p.x) < 18) return 1; if (p.x < -6 && p.z < -4 && p.z > -16) return 2; if (std::fabs(p.x) < 6 && p.z < -4) return 3; if (p.x > 6 && p.z < -4 && p.z > -14) return 4; if (p.x < -6 && p.z > 6 && p.z < 16) return 5; if (p.x > 6 && p.z > 6 && p.z < 18) return 6; return 0; }
bool Game::blocked(int e, vec3 p, float h) const { const float r = .27f; for (auto& c : er[e].w.rounds) if (length(vec2{p.x, p.z} - c.c) < c.r + r - .001f && p.y + h > c.y0 && p.y + .02f < c.y1) return true; for (auto& b : er[e].w.col) if (p.x + r > b.lo.x && p.x - r < b.hi.x && p.z + r > b.lo.z && p.z - r < b.hi.z && p.y + h > b.lo.y && p.y + .02f < b.hi.y) return true; return false; }

// One step: the sound of the exact floor under the foot, plus the sand of 2089 or the moss of 2240 on top.
void Game::footfall(float vol) {
    static const Sfx fs[F_N] = {S_STEP_LINO, S_STEP_TILE, S_STEP_WOOD, S_STEP_CARPET, S_STEP_METAL, S_STEP_CONCRETE, S_STEP_STONE, S_STEP_DIRT, S_STEP_GRASS};
    int cov = 0; Sfx b = fs[floorAt(s.era, pos(), cov)]; A.step(b, vol * (cov == 2 ? .55f : cov ? .85f : 1), cov == 1 ? S_STEP_RUBBLE : cov ? S_STEP_GRASS : S_N, vol * (cov == 1 ? .6f : .8f)); if (raining() && !sheltered(pos())) A.play(S_STEP_WET, vol * .5f, .92f + .18f * hash21((int)(time * 97), 5));
}
void Game::movePlayer() {
    bool ok = mode == G_PLAY && !calibrating() && endT < 0 && !reading && !talking(); float f = 0, r = 0; if (ok) { vec2 j = joyStick(0); f = (float)held[B_FWD] - held[B_BACK] - j.y; r = (float)held[B_RIGHT] - held[B_LEFT] + j.x; } float l = std::sqrt(f * f + r * r); if (l > 1) { f /= l; r /= l; }
    float sp = ((on(B_RUN) || joyRun) && raise < .5f && s.cell != CELL_HAND ? 5.4f : 3.1f) * (raise > .5f ? .65f : 1) * (s.cell == CELL_HAND ? .82f : 1); vec3 fw{std::sin(s.yaw), 0, -std::cos(s.yaw)}, rt{std::cos(s.yaw), 0, std::sin(s.yaw)}; vec3 w = (fw * f + rt * r) * sp; wish = length(w); float k = ground ? 12.f : 3.f; vel.x = damp(vel.x, w.x, k, dt); vel.z = damp(vel.z, w.z, k, dt); vel.y -= 13.5f * dt;
    vec3 p = pos(); auto tryMove = [&](vec3 d) { vec3 q = p + d; if (!blocked(s.era, q)) { p = q; return true; } if (ground || vel.y < .5f) for (float st : {.16f, .3f, .46f}) { vec3 u = q; u.y += st; if (!blocked(s.era, u) && !blocked(s.era, p + vec3{0, st, 0})) { p = u; return true; } } return false; };
    // Around a round object: removes from the step only the part that would enter it, so the player slides along the curve
    bool slid = false; if (dt > 0) for (auto& c : er[s.era].w.rounds) { const vec2 q = vec2{p.x, p.z} - c.c, v{vel.x, vel.z}; const float D = length(q), R = c.r + .27f; if (D < .01f || p.y + 1.72f <= c.y0 || p.y + .02f >= c.y1 || length(q + v * dt) >= R) continue; const vec2 n = q * (1 / D); const float in = dot(v, n) + std::max(D - R, 0.f) / dt; if (in < 0) { vel.x -= n.x * in; vel.z -= n.y * in; slid = true; } }
    if (!slid || !tryMove({vel.x * dt, 0, vel.z * dt})) { if (!tryMove({vel.x * dt, 0, 0})) vel.x = 0; if (!tryMove({0, 0, vel.z * dt})) vel.z = 0; } bool was = ground; float vy = vel.y; float dy = vel.y * dt; ground = false; p.y += dy; if (p.y <= 0) { p.y = 0; ground = true; vel.y = 0; } else if (blocked(s.era, p)) { float hi = p.y - dy, lo = p.y; for (int i = 0; i < 9; i++) { float m = (hi + lo) / 2; vec3 q = p; q.y = m; if (blocked(s.era, q)) lo = m; else hi = m; } p.y = hi; if (dy < 0) ground = true; vel.y = 0; }
    if (!was && ground && vy < -3) { float hit = sat(-vy / 9); A.play(S_LAND, hit * .7f); s.x = p.x; s.z = p.z; footfall(.55f + .5f * hit); landT = hit; } eyeY = damp(eyeY, 1.62f, 14, dt); if (std::fabs(p.y - s.y) > .1f && was && ground) eyeY -= p.y - s.y; 
    float d = length(vec2{p.x - s.x, p.z - s.z}); s.x = p.x; s.y = p.y; s.z = p.z; if (ground && d > 1e-5f) { float o = stepPh; walk += d; stepPh += d / stride(d / dt); bobA = damp(bobA, sat(d / dt / 3), 8, dt); if ((int)o != (int)stepPh) { footfall(sp > 4 ? .75f : .5f); } } else bobA = damp(bobA, 0, 8, dt);
    int rm = room(p); if (rm != prevRoom) prevRoom = rm;
}
void Game::findTarget() {
    sign = findSign(); target = -1; if (mode != G_PLAY || endT >= 0) return; vec3 o = eye(), d = dir(); float best = 2.7f, wall = 1e9f; for (auto& b : er[s.era].w.col) { float t = rayBox(o, d, b); if (t >= 0) wall = std::min(wall, t); } float solid = 1e9f; for (auto& b : er[s.era].w.walls) { float t = rayBox(o, d, b); if (t >= 0) solid = std::min(solid, t); } auto& a = er[s.era].w.acts; float bv = 1e9f; for (size_t i = 0; i < a.size(); i++) { if (a[i].a == A_NONE) continue; if (a[i].a == A_BED && s.ipe()) continue; if (a[i].a == A_SAPLING && potGone(a[i].arg)) continue; if (a[i].a == A_VISTO && (s.visto || s.lies(IT_VISTO))) continue; float t = rayBox(o, d, a[i].box); if (t < 0 || t > best || t > wall + .55f || t > solid + .02f) continue; if (dot(a[i].side, a[i].side) > 0 && dot(o - (a[i].box.lo + a[i].box.hi) * .5f, a[i].side) < 0) continue; vec3 e = a[i].box.hi - a[i].box.lo; const bool idle = a[i].a == A_GAG || a[i].a == A_TOY; float vol = e.x * e.y * e.z * (a[i].a == A_LOOK || idle ? 4.f : 1.f); float sc = t + .25f * std::cbrt(vol) + (idle ? .10f : 0); if (a[i].a == A_VALVE || a[i].a == A_PUMP) { vec3 c = (a[i].box.lo + a[i].box.hi) * .5f; c.z = clampf(o.z + d.z * dot(c - o, d), a[i].box.lo.z, a[i].box.hi.z); sc += 5.f * length(cross(d, c - o)); }  /* wheel and gasket overlap when seen from above: the one nearest the center of the aim wins */ if (sc < bv) { bv = sc; target = (int)i; } }
    // V.A.L.D.I.R. and loose items are moving parts: boxes of their own.
    AABB vb; vb.grow(POS_VALDIR - vec3{.45f, 0, .45f}); vb.grow(POS_VALDIR + vec3{.45f, 1.7f, .45f}); float t = rayBox(o, d, vb); if (t >= 0 && t < 3.2f && t < wall + .4f && t < bv) target = -2; if (s.era == E89 && !s.device) { AABB l; l.grow({2.05f, 0, 23.85f}); l.grow({2.75f, .5f, 24.55f}); t = rayBox(o, d, l); if (t >= 0 && t < 3.2f) target = -3; }
    if (target != -2 && target != -3) if (const int k = aimDrop(o, d, wall, bv); k >= 0) target = -4 - k;  // an item on the floor (drop.cpp)
}
bool Game::tryJump(int e) {
    auto deny = [&](const std::string& m) { denyMsg = m; denyT = 2.6f; A.play(S_DENY, .7f); if (!raised) notify(m); return false; };
    if (!s.device || transOld >= 0 || endT >= 0 || judgeT >= 0) return false; if (s.era == EFIM) return deny("Sem destino. Você já está onde precisava estar."); if (e == s.era) return deny(trf("Você já está em {}.", {std::to_string(ERA_YEAR[e])})); if (!available(e)) return deny(trf("Época sem calibragem: falta o cartucho de {}.", {std::to_string(ERA_YEAR[e])})); if (s.cell == CELL_HAND) return deny("Você carrega massa instável. A célula não atravessa o salto.");
    ensure(e); vec3 p = pos(); bool ok = !blocked(e, p); for (float up : {.16f, .30f, .46f}) if (!ok && !blocked(e, p + vec3{0, up, 0})) { p.y += up; ok = true; } /* low rubble: the player arrives on top of it */ if (!ok) for (float r : {.2f, .4f, .6f}) { for (int k = 0; k < 8 && !ok; k++) { vec3 q = p + vec3{std::cos(k * PI / 4) * r, 0, std::sin(k * PI / 4) * r}; if (!blocked(e, q) && !blocked(s.era, q)) { p = q; ok = true; } } if (ok) break; }
    if (!ok) return deny(trf("Destino ocupado em {}. Dê alguns passos.", {std::to_string(ERA_YEAR[e])}));
    quiet(); transOld = s.era; transT = 0; s.era = e; if (length(p - pos()) > .02f) bodyOk = false; /* the player was moved: the feet go along */ s.x = p.x; s.y = p.y; s.z = p.z; s.jumps++; A.play(S_CHANNEL, 1.f); A.play(S_WARP, .3f); shake = .25f; toastT = 0; settleDrops(); save();
    if (e == E77 && !(s.hints & 1)) { s.hints |= 1; say("ALTO-FALANTE", "Atenção. Perda de contenção no Cronotron. Isto não é um treinamento. O treinamento foi cancelado por falta de verba."); } if (e == E40 && !(s.hints & 2)) { s.hints |= 2; say("", "2240. Ninguém consertou nada. A mata resolveu do jeito dela.", 4.5f); } if (e == E57 && !(s.hints & 4)) { s.hints |= 4; say("", "1957. Véspera da inauguração. Todo mundo foi para o baile na cidade.", 4.5f); }
    target = -1; return true;
}
void Game::openNote(int id) { noteOpen = id; if (bookPages() && id != bookId) bookId = id, bookPage = 0; s.notes |= 1 << id; A.play(S_PAGE); setMode(G_PAPER); save(); }
void Game::openStation(int id) { station = id; typed.clear(); cursor = id == ST_KEYPAD && !joyOn ? -1 : 0; tpage = 0; stMsg.clear(); stMsgT = 0; raised = false; A.play(S_OK, .5f); if (id == ST_SAFE) facesDirty = true; if (id == ST_LAB && !s.hacked) startHack(); setMode(G_STATION); }
void Game::startHack() { static const char* W[] = {"CRISTAL", "MOMENTO", "PASSADO", "SEGUNDO", "RELOGIO", "MINUTOS", "FUTUROS", "CAPSULA", "ORBITAS", "SEMANAS", "DECADAS", "ETERNOS", "ATOMICO", "ENERGIA", "MISTURA", "FORMULA"}; const InTongue world(WORLD_LANG); Rng g(headless ? 5u : (uint32_t)SDL_GetTicks() | 1u); words.clear(); for (auto* w : W) words.push_back(tr(w)); for (int i = 15; i > 0; i--) std::swap(words[i], words[g.i(0, i)]); words.resize(10); pass = g.i(0, 9); tries = 4; tried.clear(); cursor = 0; }

void Game::use(const Interact& a) {
    bool e57 = s.era == E57; quiet();
    switch (a.a) {
    case A_LOOK: if (a.arg == K_CRONO57 && s.pincel && holding(IT_BRUSH)) { if (s.z > POS_CORE.z + 1.5f && std::fabs(s.x) < 1.9f) paintRings(); else say("", "Daqui o risco sai torto. De frente dá para alcançar os três."); break; } say("", a.arg == K_CRONO57 && s.risco ? "O risco já secou. Sai da base e atravessa os três anéis, sem falha." : LOOKS[a.arg]); A.play(S_UI, .4f); break;
    case A_GAG: useGag(a.arg); break; case A_TOY: useToy(a.arg); break;
    case A_NOTE: openNote(a.arg); break;
    case A_KEYPAD: openStation(ST_KEYPAD); break;
    case A_LABDOOR: say("", "Trancada. O teclado ao lado pede quatro dígitos."); A.play(S_ERR, .5f); break;
    case A_TLAB: openStation(ST_LAB); break; case A_TRECEP: openStation(ST_RECEP); break;
    case A_TDIR: s.notes |= 1 << N_FAIRFAX; openStation(ST_DIR); break;
    case A_PANEL: openStation(ST_PANEL); break; case A_CONSOLE: openStation(ST_CONSOLE); break;
    case A_SAFE: if (!s.safeOpen) openStation(ST_SAFE); else if (s.seed == 0) { s.seed = 1; A.play(S_CHIME); notify("Semente de cristal"); say("", "Pequena, morna e vibrando um pouco."); changed(); } else say("", "Só sobrou um sanduíche de 1957. Fresquinho."); break;
    case A_CART77: s.cart77 = 1; insertCart(E77); notify("Cartucho temporal: 1977"); changed(); break;
    case A_CART40: break;
    case A_SAPLING: { const int old = s.muda; s.muda = a.arg; A.play(S_PLANT, .6f); notify(trf("Muda de {}", {MUDA_NAME[s.muda]})); say("", MUDA_TAKE[s.muda]); if (old) say("", trf("A muda de {} voltou para a bancada.", {MUDA_NAME[old]})); changed(); break; }
    case A_BED: useBed(); break;
    case A_VAT: if (e57) { if (s.seed == 1 && holding(IT_SEED)) { s.seed = 2; A.play(S_CHIME); notify("Semente no tanque"); say("", "A semente afundou e começou a brilhar."); changed(); } else say("", s.seed == 2 ? "A semente brilha no fundo. Ainda não dá para ver crescer." : "Tanque de crescimento, morno e sem nada dentro. A água está no risco vermelho. Tem um regador encostado."); }
        else if (s.era == E77) say("", s.seed == 2 ? s.shield ? "A blindagem está fechada. Por uma fresta passa um brilho fraco." : "Um cristal de dois milímetros gira devagar no líquido. O vidro do tanque treme junto com o chão." : s.shield ? "Blindagem fechada, tanque vazio." : "O tanque ainda funciona, mas não há nada crescendo.");
        else if (s.era == E89) say("", s.shield ? s.seed == 2 ? s.wet() ? "A blindagem aguentou o Clarão. A água está no risco, e alguma coisa brilha lá dentro, ainda pequena." : "A blindagem aguentou o Clarão. A água, não: baixou até dois dedos do fundo, e o cristal ficou fora d'água." : "A blindagem aguentou o Clarão. Dentro do tanque, nada." : s.seed == 2 ? "O vidro explodiu em 1977. Só restou pó de cristal." : "Vidro estilhaçado, e nada dentro.");
        else if (s.era == E40) { if (s.seed == 2 && s.shield && s.crystal == 0 && !s.wet()) say("", "Um cristal de quatro milímetros, preso no fundo seco. No vidro, uma escada de marcas de água: a última tem mais de cem anos."); else if (s.seed == 2 && s.shield && s.crystal == 0) { s.crystal = 1; A.play(S_CHIME); A.play(S_WIN, .5f); notify("Cristal de fase crescido"); say("", "Duzentos e oitenta e três anos de paciência, na palma da mão."); changed(); } else say("", s.crystal ? "O tanque cumpriu a missão." : s.shield ? "Blindagem inteira, tanque vazio. Protegeu muito bem coisa nenhuma." : "O tanque não sobreviveu a 1977."); } else say("", "Tanque de crescimento. Em produção desde 1957."); break;
    case A_BAY: if (!s.panel) { say("", "Atrás da grade, uma célula de fusão novinha. A trava está sem energia."); A.play(S_ERR, .4f); } else if (s.cell == CELL_BAY) { s.cell = CELL_HAND; s.hand = 1 + IT_CELL; A.play(S_HEAVY, .35f, 1.7f); notify("Célula de fusão"); say("", "Nove quilos e um zumbido nos dentes."); changed(); } else if (s.cell == CELL_HAND && holding(IT_CELL)) { s.cell = CELL_BAY; A.play(S_LEVER); changed(); } else say("", "Baia vazia."); break;
    case A_CAPSULE: { const bool in57 = s.cell == CELL_CAP57, in77 = s.cell == CELL_CAP77, was = e57 && !in57 && s.stored(); const int k = s.era == E77; const float a = an[AN_CAP57 + k]; const bool ours = e57 || k;
        if (ours && a > 0 && a < 1) break;  // the lid is still moving
        if (was) say("", "A célula está aqui, mas você já a tirou daqui em 1977. Melhor deixar quieto.");
        else if (ours && !(s.lids >> k & 1)) { s.lids |= 1 << k; A.play(S_HISS, .35f, 1.2f); A.play(S_SCREECH, .10f, .55f); A.play(S_HEAVY, .22f, 1.9f); if (k && !in57 && !in77) say("", "Só o jornal de 1957, um cheiro de guardado e muito espaço sobrando."); changed(); }
        else if (s.cell == CELL_HAND && holding(IT_CELL)) { s.cell = e57 ? CELL_CAP57 : CELL_CAP77; s.lids = 0; A.play(S_CLINK, .5f, .6f); notify(e57 ? "Célula guardada na cápsula de 1957" : "Célula de volta à cápsula"); say("", "A tampa fecha com um som pesado."); changed(); }
        else if (ours && (in57 || in77)) { s.cell = CELL_HAND; s.hand = 1 + IT_CELL; A.play(S_HEAVY, .4f, 1.6f); if (k) { notify("Célula de fusão"); say("", "Vinte anos de espera, e o mostrador ainda marca 94%."); } changed(); }
        else if (s.era == E89) say("", in57 || in77 ? "A célula está aqui, descarregada há mais de um século. Tarde demais." : "Cápsula saqueada. Sobrou um bilhete: \"bom futuro!\"."); else if (s.era == E40) say("", "Um ninho de joão-de-barro. A cápsula finalmente guarda alguma coisa viva."); else if (s.era == EFIM) say("", "Aberta em 2057, como combinado. Dentro havia uma foto sua. Ninguém soube explicar."); else say("", e57 ? "CÁPSULA DO TEMPO, para abrir em 2057. Parede de chumbo de 40 mm. Por enquanto só tem o jornal de hoje." : "Só o jornal de 1957, um cheiro de guardado e muito espaço sobrando."); break; }
    case A_SOCKCELL: if (s.cell == CELL_HAND && holding(IT_CELL)) { s.cell = CELL_CORE; A.play(S_LEVER); A.play(S_WIN, .7f); notify("Célula instalada"); shake = .35f; changed(); } else say("", s.cell == CELL_CORE ? "Encaixada. O zumbido mudou de tom." : "Um soquete redondo, da largura de um garrafão. Os contatos estão queimados."); break;
    case A_SOCKCRYS: if (s.crystal == 1 && holding(IT_CRYSTAL)) { s.crystal = 2; A.play(S_CHIME); A.play(S_WIN, .7f); notify("Cristal instalado"); shake = .35f; changed(); } else say("", s.crystal == 2 ? "O cristal canta na mesma nota do núcleo." : "Um soquete de garras finas, vazio. Sobrou um pó brilhante."); break;
    case A_LEVER: if (!s.coreOpen) { s.coreOpen = 1; A.play(S_RATCHET, .7f, .8f); changed(); } else say("", "A porta já está aberta."); break;
    case A_OFIBTN: if (!s.ofiOpen) { s.ofiOpen = 1; A.play(S_LEVER); A.play(S_DOOR); notify("Oficina aberta em 1977"); changed(); } else say("", "A persiana já está aberta."); break;
    case A_DIRDOOR: if (a.arg == 1) { s.dirOpen = 1; A.play(S_LEVER, .6f); A.play(S_DOOR, .8f); notify("Diretoria destrancada em 1957"); changed(); } else { say("", "Trancada por dentro. Uma plaquinha: \"Se baterem, o diretor finge que não está\"."); A.play(S_ERR, .4f); } break;
    case A_RADIO: if (s.era == E57) { turnDial(); break; } radioOn = radioOn > .5f ? 0.f : 1.f; A.play(S_DIAL); A.play(S_STATIC, .6f); say("", s.era == E77 ? "...serra da Aurora, permaneçam em suas casas... repito..." : radioOn > .5f ? "Rádio Aurora, 57 megaciclos." : "Rádio desligado."); break;
    default: usePuzzle(a); break;
    }
}
void Game::talkValdir() {
    const std::string V = "V.A.L.D.I.R."; if (s.era == EFIM && credT == -1) return;  /* the final conversation has already started */ A.play(S_UI, .4f); quiet(); s.talks++;
    if (s.era == E57 && s.card && holding(IT_CARD)) {  // hands over the punched card
        const int c = s.card - 1; s.card = 0; A.play(S_CART); if (cardOk(c)) { s.prog = c; sayf(V, "Cartão novo! \"{} {}\". Vou fazer isso todo dia, até alguém me dar outro.", {taskSay(c), ROOMS[c & 15]}); } else say(V, "Li o cartão duas vezes. Não é ordem nenhuma, mas os furos são bonitos. Fico com o de antes."); changed(); return;
    }
    if (s.era == EFIM) { say(V, "Boas-vindas à Estação Aurora! Hoje é um dia normal. Em 1977 também foi."); say(V, "O relógio da parede e eu finalmente concordamos. Foi ele que cedeu."); say(V, "Eu me lembro das duas versões, sabia? Numa delas, esperei 283 anos pela visita da lata verde."); say(V, "Nesta, a visita chegou na hora. Guardei a frase mesmo assim. Posso dizer?"); say(V, "Obrigado por voltar."); credT = -1; raised = lamp = false; return; }
    const auto lore = [&] { const int e = s.era, k = chat[e]++ % 6; if (e == E57 && k == 1 && s.prog != 0x66 && cardOk(s.prog)) sayf(V, "Já cumpri o cartão de hoje: \"{} {}\". Amanhã cumpro de novo.", {taskSay(s.prog), ROOMS[s.prog & 15]}); else say(V, VALDIR_SAY[e][k]); };
    if (s.era == E57) { if (!(s.hints & 8)) { s.hints |= 8; say(V, "Olá! Sou o V.A.L.D.I.R.: Veículo Autônomo de Limpeza, Diplomacia, Inspeção e Recepção."); say(V, "Essa lata na sua mão é igualzinha à da Dra. Iris. Que coincidência: ela só termina de construir a dela amanhã."); } else lore(); }
    else if (s.era == E77) { if (!(s.hints & 16)) { s.hints |= 16; say(V, "É você! De 1957! Não envelheceu nada. Já o prédio, em compensação..."); } else lore(); }
    else if (s.era == E89) { if (!(s.hints & 32)) { s.hints |= 32; say(V, "Bzzt... ainda... aqui. Bateria... 2%."); } else lore(); }
    else if (!(s.hints & 64)) { s.hints |= 64; const bool own = s.plant(E40) == PL_OLD; sayf(V, "Você demorou 283 anos. Não estou reclamando. Fiz amizade com {}", {s.ipe() ? "um ipê." : own && s.bed == MU_MANACA ? "um manacá." : own && s.bed == MU_DUMB ? "uma comigo-ninguém-pode. Conversa pouco." : "uma samambaia."}); openNote(N_VALDIR40); }
    else if (!(s.films >> FM_VALDIR & 1)) { say(V, "Naquela noite eu gravei tudo com o meu olho bom. Ninguém nunca pediu para ver. Eu mostro assim mesmo."); filmNext = FM_VALDIR; }
    else lore();
}
// Garden bed: accepts any seedling in any era. It can only be pulled out or replaced in the era in which it was planted.
void Game::useBed() {
    const int e = s.era, now = s.plant(e), put = holding(IT_MUDA) ? s.muda : 0; auto year = [](int k) { return std::to_string(ERA_YEAR[k]); };
    if (now == PL_NONE && !put) { say("", BED_EMPTY[e]); return; }
    if (now > PL_SPROUT) { say("", s.bedEra == E57 ? BED_GROWN[s.bed][e - E77] : s.bedEra == E89 ? BED_LATE89 : s.bed == MU_DUMB ? BED_TOUGH77 : BED_LATE77); if (put) say("", trf("Para trocar o que está plantado aqui, só voltando a {}.", {year(s.bedEra)})); return; }
    const int old = now == PL_SPROUT ? s.bed : 0, lost = now == PL_NONE ? s.bed : 0, back = put ? 0 : s.muda; s.muda = old; s.bed = put; s.bedEra = put ? e : E57; A.play(S_PLANT);
    if (!put) { notify(trf("Muda de {}", {MUDA_NAME[old]})); say("", "Arrancada com raiz e tudo. Cabe no bolso de novo."); if (back) say("", trf("A muda de {} voltou para a bancada.", {MUDA_NAME[back]})); }
    else { notify(trf("Canteiro de {}: {}", {year(e), MUDA_NAME[put]})); say("", BED_PUT[e]); if (old) say("", trf("A muda de {} voltou para o bolso.", {MUDA_NAME[old]})); if (lost) say("", "O que você plantou aqui no futuro acaba de nunca ter existido."); }
    changed();
}
std::string Game::targetLabel() const {
    if (target == -2) return s.era == EFIM && !goal() ? "" : s.era == E57 && s.card && holding(IT_CARD) ? "Dar cartão ao V.A.L.D.I.R." : s.era == E89 ? "Cutucar V.A.L.D.I.R." : "Falar com V.A.L.D.I.R."; if (target == -3) return "Pegar a lata que apita"; if (target <= -4) return dropName(-4 - target); if (target < 0) return ""; const Interact& a = er[s.era].w.acts[target]; if (a.a == A_LOOK && a.arg == K_CRONO57 && s.pincel && holding(IT_BRUSH)) return "Passar o pincel nos anéis"; if (a.a == A_TOY) return toy[s.era][a.arg].on ? TOYS[a.arg].off : TOYS[a.arg].on; if (a.a != A_BED) return a.label;
    const int now = s.plant(s.era), put = holding(IT_MUDA) ? s.muda : 0; if (now > PL_SPROUT || (now == PL_NONE && !put)) return a.label; if (!put) return trf("Arrancar muda de {}", {MUDA_NAME[s.bed]}); return trf(now ? "Trocar por muda de {}" : "Plantar muda de {}", {MUDA_NAME[put]});
}
Camera Game::camera() const {
    if (freeCam) return freeC; if (mode == G_FILM) return filmCam(); if (outside()) return exitCam(shotT + credT);
    Camera c; float amp = cfg.bob ? bobA * .022f : 0, ph = stepPh * PI; c.pos = eye() + vec3{std::cos(s.yaw), 0, std::sin(s.yaw)} * (std::sin(ph) * amp * .7f) + vec3{0, -std::fabs(std::cos(ph)) * amp - landT * .10f, 0}; float sh = cfg.shake ? shake : 0; float y = s.yaw + sh * .018f * std::sin(time * 41), p = s.pitch + sh * .018f * std::sin(time * 53 + 1); c.dir = {std::sin(y) * std::cos(p), std::sin(p), -std::cos(y) * std::cos(p)}; c.fov = rad((float)cfg.fov);
    if (zoom > .001f && station >= 0) for (auto& t : er[s.era].w.stations) if (t.id == station) { float k = zoom * zoom * (3 - 2 * zoom); bool con = t.id == ST_CONSOLE; vec3 tp = t.c + t.n * (t.h * 1.62f), td = -t.n; if (con) { tp = {0, 1.95f, -6.30f}; td = {0, std::sin(-.10f), -std::cos(-.10f)};  /* the rings, the base and the board at the top; the controls stay in the bottom strip (Game::consoleHud) */ } c.pos = mix(c.pos, tp, k); c.dir = normalize(mix(c.dir, td, k)); c.fov = mixf(c.fov, con ? rad(84) : rad(42), k); if (!con) c.up = normalize(mix(vec3{0, 1, 0}, t.up, k)); }
    return c;
}
void Game::animate() {
    auto mv = [&](int a, float to, float sp, int e) { float o = an[a]; an[a] = to > o ? std::min(to, o + sp * dt) : std::max(to, o - sp * dt); if (an[a] != o) { static const vec4 AT[AN_N] = {{-12, 1.2f, -4, 2}, {8, 1.2f, -4, 2}, {0, 2.5f, -4, 4}, {-12, 1.5f, 6, 3}, {POS_SAFE.x, 1, POS_SAFE.z, 1.5f}, {POS_VAT.x, 1.5f, POS_VAT.z, 2}, {}, {2.55f, 1.35f, -4.3f, .8f}, {POS_CAPS.x, 1.1f, POS_CAPS.z, 1.3f}, {POS_CAPS.x, 1.1f, POS_CAPS.z, 1.3f}}; er[e].g.moved.push_back(AT[a]); } }; mv(AN_LAB, (float)s.labOpen, 1.0f, E57); mv(AN_DIR, (float)s.dirOpen, 1.1f, E57); { const float o = an[AN_LEVER]; mv(AN_LEVER, (float)s.coreOpen, 1.7f, E77); if (o < .8f && an[AN_LEVER] >= .8f && s.era == E77 && mode == G_PLAY) { A.play(S_LEVER); A.play(S_HEAVY); shake = .4f; notify("Porta blindada aberta em 1977"); } } mv(AN_BLAST, s.coreOpen && an[AN_LEVER] >= .8f ? 1.f : 0.f, .42f, E77); mv(AN_OFI, (float)s.ofiOpen, .8f, E77); for (int k = 0; k < 2; k++) { const int a = AN_CAP57 + k, e = k ? E77 : E57; const float o = an[a]; mv(a, (float)(s.lids >> k & 1), .75f, e); if (o > 0 && an[a] <= 0 && s.era == e && mode == G_PLAY) { A.play(S_HEAVY, .45f, 1.5f); A.play(S_CLINK, .5f, .42f); shake = .12f; } }  /* the lid reaches the rim */ mv(AN_SAFE, (float)s.safeOpen, .8f, E57); mv(AN_SHIELD, (float)s.shield, .5f, E77);
    if (s.era == E57 || s.era == E77 || s.era == EFIM) {  // automatic entrance door
        vec3 p = outside() ? camera().pos : pos(); bool near = mode != G_MENU && std::fabs(p.x) < 2.6f && std::fabs(p.z - 6) < 3.1f; if (near != entNear) { entNear = near; A.play(S_DOOR, .32f, 1.45f); if (near && s.era != E77) A.play(S_CHIME, .10f, 1.3f); } an[AN_ENT] = clampf(an[AN_ENT] + (near ? 2.3f : -1.6f) * dt, 0, 1); }
    shake = damp(shake, s.era == E77 && !s.done ? .05f * (1 - calm) : 0, 2.2f, dt); landT = damp(landT, 0, 9, dt);
}
void Game::lights(int e) {
    auto& L = er[e].g.lights; const auto& B = er[e].w.lights; for (size_t i = 0; i < L.size() && i < B.size(); i++) { float t = time, h = i * 3.7f, g = 1; switch (B[i].anim) { case 1: { float n = std::sin(t * 13 + h) + std::sin(t * 29.3f + h * 2) + std::sin(t * 3.1f + h); g = n > -.9f ? .92f + .08f * std::sin(t * 60) : .12f; break; } case 2: { float a = t * 3.6f + h; L[i].dir = normalize(vec3{std::cos(a), -.18f, std::sin(a)}); break; } case 3: g = .78f + .14f * std::sin(t * 9 + h) + .10f * std::sin(t * 23.7f + h) + .06f * std::sin(t * 41); break; case 4: g = .85f + .15f * std::sin(t * 2.1f + h); break; default: break; }
        if (e == E77) g *= (1 - .80f * calm) * (s.done && endT > 2.4f ? 1 + (endT - 2.4f) * 1.8f : 1); L[i].gain = g; }
}
void Game::dynList(int e, std::vector<DynItem>& o) {
    vec4 ag = er[e].w.look.age; auto add = [&](Part p, const mat4& m, float em = 1, bool sh = true, float wk = 1) { vec4 a = ag; a.x *= wk; o.push_back({&part[p], m, a, em, sh}); }; auto T = [](float x, float y, float z) { return translate({x, y, z}); }; bool ruin = e == E89 || e == E40;
    float capIn = 0; auto ez = [](float t) { return t * t * (3 - 2 * t); }; const float lab = e == E57 ? ez(an[AN_LAB]) : 1;
    // No door goes into the wall: sliding ones run in front of it, rolling ones disappear into their box (Build::slideTrack and rollBox) and the director's office door swings into the room
    auto slide = [&](const mat4& M) { add(P_DOOR, M * scale({1.05f, 1, 1})); add(P_HANGER, M); }; auto roll = [&](const mat4& M, float up) { for (int i = 0; i < 13; i++) { const float y = .1f + i * .2f + up; if (y < 2.82f) add(i ? P_SLAT : P_SLATLOW, M * T(0, y, 0)); } };
    if (e != E89 && e != E40) { slide(T(-12 + lab * 2.04f, 0, -4.30f)); if (e == E77) roll(T(-12, 0, 6.24f), ez(an[AN_OFI]) * 2.5f); else slide(T(-14.04f, 0, 6.30f) * rotY(PI)); }
    if (e == E77) roll(T(8, 0, -4.24f) * scale({.8f, 1, 1}), 0); else { const float t = e == EFIM ? 1 : e == E57 ? ez(an[AN_DIR]) : 0; const mat4 M = translate(HINGE) * rotY(t * 1.7f); add(P_HINGE, M); add(P_DOOR, M * T(.782f, 0, .042f) * rotY(PI) * scale({.785f, .96f, 1})); }
    if (e == E57 || e == E77 || e == EFIM) { float t = ez(an[AN_ENT]) * .875f; add(P_GLASSDOOR, T(.555f + t, .01f, 5.90f), 1, false); add(P_GLASSDOOR, T(-.555f - t, .01f, 5.90f) * rotY(PI), 1, false); }  // in 2089 the rubble has crushed it
    float bl = e == E57 || e == EFIM ? 1 : e == E77 ? ez(an[AN_BLAST]) : 0; add(P_BLAST, T(0, bl * 3.30f, -4.34f));  // in front of the wall, between the rails (Build::core)
   
    if (e == E77 || e == EFIM) { const float t = e == EFIM ? 1 : an[AN_LEVER], k = t < .8f ? t * t / .64f : 1 - .045f * std::sin((t - .8f) * 5 * PI); add(P_LEVER, onWall({2.55f, 1.35f, -4.235f}, {0, 0, -1}) * rotX(rad(mixf(38, 142, k))), 1, true, .5f); }  // falls faster and faster, hits the bottom and only then does the door move
    // Safe
    float sf = e == E57 ? ez(an[AN_SAFE]) : e == E89 ? .12f : 1; add(P_SAFEDOOR, translate(POS_SAFE + vec3{-.55f, .63f, .42f}) * rotY(-sf * 1.9f), e == E57 && !s.safeOpen ? 1 : .0f);
    if (e == E57 && s.safeOpen && s.seed == 0) add(P_SEED, translate(POS_SAFE + vec3{0, .66f, .10f}) * scale({1.5f, 1.5f, 1.5f}) * rotY(time * .5f), 1, false, 0);
    ringItems(e, o);
    // Tank
    if (s.seed == 2) { vec3 v = POS_VAT + vec3{0, .56f, 0}; float bob = std::sin(time * .8f) * .03f; if (e == E57) add(P_SEED, translate(v + vec3{0, .5f + bob, 0}) * rotY(time * .4f), 1, false, 0); if (e == E77) add(P_CRYSTAL_S, translate(v + vec3{0, .1f, 0}) * rotY(time * .1f), 1, false, 0); if ((e == E89 || e == E40) && s.shield && !s.wet() && s.crystal == 0) add(P_CRYSTAL_S, translate(v) * rotZ(.5f) * scale({1.4f, 1.4f, 1.4f}), 1.25f, false, 0); else if (e == E89 && s.shield) add(P_CRYSTAL_M, translate(v), 1, false, 0); else if (e == E40 && s.shield && s.crystal == 0) add(P_CRYSTAL_L, translate(v) * scale({1.25f, 1.35f, 1.25f}), 1, false, 0); if (e == E89 && !s.shield) {} }
    if (e != E57 && e != EFIM && (s.shield || an[AN_SHIELD] > 0)) { float t = e == E77 ? ez(an[AN_SHIELD]) : e == E40 ? .16f : 1; add(P_SHIELD, translate(POS_VAT + vec3{0, .5f + (1 - t) * 1.72f, 0}) * scale({1, std::max(.12f, mixf(.14f, 1, t)), 1})); }
    // Cell, crystal, cartridges, seedling
    // Time capsule: closing, the cell goes in first and then the lid falls, faster and faster; opening, it rises slowly
    { const int k = e == E77; const bool ours = e == E57 || k, up = s.lids >> k & 1; const float a = ours ? an[AN_CAP57 + k] : 1, f = !ours || up ? ez(a) : 1 - (1 - std::min(1.f, a / .72f)) * (1 - std::min(1.f, a / .72f)); capIn = ours && !up ? .46f * smooth(.72f, 1, a) : 0; const mat4 L = translate(POS_CAPS + CAP_HINGE) * rotX(-1.83f * f); add(P_CAPLID, L);
        const vec3 q = xpoint(L, {.425f, 0, CAP_EAR}), d = POS_CAPS + CAP_GUIDE - q; add(P_CAPARM, translate(q) * rotX(std::atan2(-d.y, d.z))); }
    vec3 cp = POS_CAPS + vec3{0, .62f + capIn, 0}; if (e == E57 && s.cell == CELL_BAY) add(P_CELL, translate(POS_BAY + vec3{0, .80f, -.02f}) * rotY(PI), 1, false, 0); if ((e == E57 && s.stored()) || (e == E77 && (s.cell == CELL_CAP57 || s.cell == CELL_CAP77))) add(P_CELL, translate(cp + vec3{0, .135f, 0}), 1, false, 0); if (e == E89 && (s.cell == CELL_CAP57 || s.cell == CELL_CAP77)) add(P_CELL, translate(cp + vec3{0, .135f, 0}), .04f, false);
    if (e == E77 || e == EFIM) { if (s.cell == CELL_CORE) add(P_CELL, T(-2.5f, .86f, -7.9f), 1, false, 0); if (s.crystal == 2) add(P_CRYSTAL_L, T(2.5f, .92f, -7.9f) * scale({.8f, .8f, .8f}), 1, false, 0); } if (e == E89 && s.cart77 == 0) add(P_CART, T(-7.55f, .06f, -7.95f) * rotY(.5f) * rotX(-1.35f), 1, false, 0); for (int k = 0; k < 4; k++) { const int m = BENCH[k]; if (potGone(m)) continue; const mat4 M = T(11.0f + k * .62f, .85f, 16.9f) * rotY(PI); if (e != E40 || m != MU_IPE) add(P_POT, M, 1, true, e == E57 ? 0 : 1); add(Part((e == E57 ? P_MUDA1 : e == E89 ? P_SECA1 : e == E40 ? P_MATA1 : P_VASO1) + m - 1), M * T(0, .185f, 0), 1, true, 0); }  // the seedling taken in 1957 is missing from every era
    if (s.plant(e) == PL_SPROUT) add(Part(P_MUDA1 + s.bed - 1), T(10.7f, .36f, -3.15f), 1, true, 0);
    if (e == E89) arriveItems(o); if (e == EFIM) futureItems(o); toyItems(e, o); puzzleItems(e, o); dropItems(e, o);
    // Rotating beacon
    if (e == E77) for (auto& l : er[e].g.lights) if (l.anim == 2) add(P_BEACON, translate(l.pos + vec3{0, .10f, 0}) * rotY(-std::atan2(l.dir.z, l.dir.x)) * rotX(PI), 1, false, .3f), add(P_GUARD, translate(l.pos + vec3{0, .10f, 0}) * rotX(PI), 1, false, .3f);
    // V.A.L.D.I.R.
    { const bool bye = outside(); vec3 d = (bye ? camera().pos : eye()) - POS_VALDIR; float want = std::atan2(d.x, d.z), base = -.25f; bool near = length(vec2{d.x, d.z}) < 9 && e == s.era && e != E89; static float hy[ERA_N] = {}; float rel = clampf(wrapPi(want - base), -1.25f, 1.25f); hy[e] = damp(hy[e], near ? rel : .25f * std::sin(time * .4f), 4, dt); bool dead = e == E89; bool talk = !lines.empty() && lines.front().who == "V.A.L.D.I.R." && e == s.era; float hov = dead ? 0 : std::sin(time * 1.6f) * .006f; mat4 B = translate(POS_VALDIR + vec3{0, hov, 0}) * rotY(base); if (dead) B = translate(POS_VALDIR + vec3{.05f, -.02f, 0}) * rotY(base) * rotZ(-.16f) * rotX(.08f); add(P_VBODY, B, 1, !talk);
        mat4 Hd = B * translate({0, 1.12f, 0}) * (dead ? rotZ(.30f) * rotX(.34f) * rotY(.3f) : rotY(hy[e]) * rotX(talk ? .05f * std::sin(time * 9) : .02f * std::sin(time * 1.1f)) * rotZ(e == E40 ? .06f : 0)); add(P_VHEAD, Hd, 1, false); float bk = std::fmod(time + e * 1.3f, 4.7f) < .12f ? .08f : 1; float gl = dead ? (std::sin(time * 21) + std::sin(time * 7.7f) > 1.2f ? .5f : .06f) : talk ? 1.0f + .5f * std::sin(time * 31) : 1; if (!(dead && gl < .1f)) for (int k = -1; k <= 1; k += 2) { if ((e == E40 || dead) && k > 0) continue; add(P_VEYE, Hd * translate({k * .08f, .155f, .247f}) * scale({1, bk, 1}), gl, false, 0); }
        for (int k = -1; k <= 1; k += 2) { float sw = dead ? .1f * k : talk ? std::sin(time * 4 + k) * .35f - .4f : std::sin(time * .9f + k) * .06f; if (bye && k > 0) { add(P_VARM, B * translate({k * .43f, .87f, 0}) * rotZ(2.45f + .32f * std::sin(time * 6)), 1, false); continue; }  /* waves goodbye to whoever is leaving */ if (e == E89 && k > 0) { add(P_VARM, translate({POS_VALDIR.x + .7f, .08f, POS_VALDIR.z + .5f}) * rotY(.8f) * rotX(1.5f), 1, false); continue; } add(P_VARM, B * translate({k * .43f, .87f, 0}) * rotZ(k * .16f) * rotX(sw), 1, false); } }
    if (e == E89 && !s.device) { mat4 m = T(2.40f, .115f, 24.2f) * rotY(-1.35f) * rotX(-.42f) * scale({1.15f, 1.15f, 1.15f}); o.push_back({&part[P_LATA], m, {.5f, .15f, 0, 0}, 1.3f, true}); o.push_back({&part[P_KNOB], m * translate({.098f, .050f, .0065f}), {.4f, 0, 0, 0}, 1, false}); } (void)ruin;
}
// Place of each cartridge on the side of the Tin, in the Tin's own space: lying down, contacts inwards, the tip sticking out.
static vec3 cartAt(int era) { return {.1363f, era == E77 ? .0485f : -.0485f, -.0285f}; }
static mat4 cartLie() { return rotZ(-PI / 2) * scale({.54f, .54f, .54f}); }
// What is carried in the hand is drawn at 30% of its size, right next to the eye, so it never goes through a wall.
mat4 Game::viewBasis(const Camera& c) const {
    vec3 r = normalize(cross(c.dir, c.up)), u = cross(r, c.dir); return basis(r, u, -c.dir, c.pos) * scale({.3f, .3f, .3f}) * scale({1, 1, std::tan(rad(75) / 2) / std::tan(c.fov / 2)});
}
mat4 Game::lataPose(const Camera& c) const {
    float sway = std::sin(time * 1.3f) * .0015f, bx = std::sin(stepPh * PI) * bobA * .006f, by = -std::fabs(std::cos(stepPh * PI)) * bobA * .006f, k = raise * raise * (3 - 2 * raise); vec3 p = mix(vec3{-.330f, -.235f, -.470f}, vec3{.013f, -.006f, -.178f}, k); float yw = mixf(.50f, 0, k), pt = mixf(-.42f, .0f, k), rl = mixf(.12f, .0f, k);
    // Insertion: the Tin moves a little aside and shows its flank; it gives with the push and jumps at the click
    const float ct = cartT, sh = ct < 0 ? 0 : smooth(0, .40f, ct) * (1 - smooth(CART_IN + .38f, CART_END - .05f, ct)), prs = ct < 0 ? 0 : smooth(CART_PUSH + .20f, CART_IN - .03f, ct) * (ct < CART_IN ? 1.f : 0.f), kc = ct < CART_IN ? 0 : std::exp(-(ct - CART_IN) * 9) * std::cos((ct - CART_IN) * 46);
    p = p + vec3{-.074f, .004f, -.052f} * sh + vec3{-.007f, .001f, 0} * prs + vec3{-.013f, .004f, .004f} * kc; yw -= .82f * sh - .03f * prs; pt += .05f * sh; rl += .035f * prs - .05f * kc;
    float j = transOld >= 0 && transT < .5f ? (.5f - transT) * .012f : 0; return viewBasis(c) * translate(p + vec3{bx + std::sin(time * 71) * j, by + sway + std::cos(time * 83) * j, 0}) * rotY(yw) * rotX(pt) * rotZ(rl);
}
mat4 Game::cellPose(const Camera& c) const { const float low = 1 - smooth(0, 1, cellA); return viewBasis(c) * translate({.215f + std::sin(stepPh * PI) * bobA * .008f, -.455f - .55f * low - std::fabs(std::cos(stepPh * PI)) * bobA * .008f + std::sin(time * 1.3f) * .0015f, -.52f}) * rotX(.10f + .05f * std::sin(stepPh * PI + .6f) * bobA) * rotY(.32f) * rotZ(.05f * std::cos(stepPh * PI) * bobA); }
// Flashlight in hand: it rises from below and points where the beam lands, a moment after the gaze.
mat4 Game::torchPose(const Camera& c) const {
    const float k = smooth(0, 1, torchA), b = bobA, kick = torchT > 0 ? std::sin(sat(torchT / .16f) * PI) : 0; const vec3 r = normalize(cross(c.dir, c.up)), u = cross(r, c.dir), h = lampD * std::max(lampHit, 1.4f); vec3 p = mix(vec3{.330f, -.640f, -.340f}, vec3{.232f, -.205f, -.455f}, k) + vec3{std::sin(stepPh * PI) * b * .010f, -std::fabs(std::cos(stepPh * PI)) * b * .010f + std::sin(time * 1.2f + 1) * .0016f, .004f * kick};
    vec3 f = normalize(mix(vec3{-.25f, .75f, -.60f}, normalize(vec3{dot(h, r), dot(h, u), -dot(h, c.dir)} - p), k)), z = f * -1.f, y0{-.12f - .025f * kick, 1, .10f}, x = normalize(cross(y0, z)); return viewBasis(c) * translate(p) * basis(x, cross(z, x), z, {0, 0, 0});
}
// Cartridge on its way to the slot: it arrives, slides, sticks, goes in for good. The hand goes along and then leaves sideways, away from the eye; away reaches 1 once it is out of the picture.
mat4 Game::cartPose(const Camera& c, mat4& hand, float& away) const {
    const float ct = cartT; if (ct < 0) { away = 1; return hand = mat4(); } const int e = cartE; const float a = smooth(.20f, .78f, ct), in = smooth(CART_PUSH, CART_PUSH + .22f, ct), w = ct > CART_PUSH + .22f && ct < CART_IN ? std::sin(ct * 38) : 0; float last = sat((ct - CART_IN + .07f) / .07f); last *= last; away = smooth(CART_IN + .14f, CART_IN + .60f, ct);
    const mat4 M = lataPose(c) * translate(cartAt(e) + vec3{.20f, -.24f, -.10f} * (1 - a) + vec3{.060f - .040f * in - .020f * last, 0, 0}) * rotY(-.35f * (1 - a)) * rotZ(-.45f * (1 - a) + .035f * w);
    hand = M * translate({.0297f + .24f * away, -.28f * away * away, -.24f * smooth(.22f, 1, away)}) * rotZ(-.30f * away); return M;
}
void Game::viewModel(std::vector<DynItem>& o, const Camera& c) {
    if (freeCam || zoom > .5f || mode == G_MENU || mode == G_CREDITS || mode == G_FILM || endT >= 0) return;
    auto put = [&](Part p, const mat4& M, float age = .3f, float em = 1) { o.push_back({&part[p], M, {age, 0, 0, 0}, em, false, 2}); };
    if (cellA > 0) { const mat4 M = cellPose(c); put(P_CELL, M * scale({.62f, .62f, .62f}), .1f); put(P_GRIP, M * translate({0, .279f, 0}) * handAt(HAND_GRIP)); }
    else if (holdA > 0 && cartT < 0) { const mat4 M = holdPlace(c); holdItem(M, [&](Part p, const mat4& L, float worn, float em) { put(p, L, worn, em); }); put(holdGlove(), M * handAt(HandPose(holdPose()))); }
    else if (torchA > 0 && cartT < 0) { const mat4 M = torchPose(c); const bool press = torchT > .04f; put(P_TORCH, M, .55f, lampK); put(press ? P_TORCH1 : P_TORCH0, M * handAt(press ? HAND_TORCH : HAND_TORCH_UP)); }
    if (!s.device) return; const mat4 M = lataPose(c); put(P_LATA, M, .52f); put(P_KNOB, M * translate({.098f, .050f, .0065f}) * rotZ(-knob)); put(P_HAND, M * handAt(HAND_LATA)); float away; mat4 H; const mat4 K = cartPose(c, H, away);
    for (int e : {E77, E40}) { const int has = e == E77 ? s.cart77 : s.cart40; if (has < 1) continue; if (cartT < 0 || e != cartE) { put(P_CART, M * translate(cartAt(e)) * cartLie(), .2f); continue; }
        put(P_CART, K * cartLie(), .2f); if (away < 1) put(P_HANDR, H * handAt(HAND_PINCH)); }
}
void Game::particles(int e, vec3 cam) {
    if (e == E77) ringSparks();
    toyParticles(e, cam); if (arriving()) arriveDust();
    if (e == E77) for (auto& l : er[e].g.lights) if (l.anim == 2) { vec3 q = cam - l.pos; float D = length(q); if (D > 22 || D < .5f) continue; q = q / D; float k = smooth(.35f, 1, dot(q, l.dir)); vec3 at = l.pos + q * .13f; parts.push_back({at, .20f + .16f * k, vec3{2.6f, .20f, .07f} * (.35f + 1.3f * k), -.32f, 0, 0, 1, 0}); }  // halo of the siren, stronger when the reflector looks this way
    const float t = time; auto& E = er[e].w.emits; for (size_t ei = 0; ei < E.size(); ei++) { const Emitter& m = E[ei]; if (length(m.p - cam) > 26 + length(m.ext)) continue; auto h = [&](int i, int k) { return hash21(i * 13 + k, (int)ei * 131 + k * 7); }; auto fr = [](float x) { return x - std::floor(x); };
        auto box = [&](int i, vec3 v) { return m.p + vec3{(fr(h(i, 1) + v.x * t) * 2 - 1) * m.ext.x, (fr(h(i, 2) + v.y * t) * 2 - 1) * m.ext.y, (fr(h(i, 3) + v.z * t) * 2 - 1) * m.ext.z}; };
        auto cyc = [&](int i, float life, float& f) { float q = t / life + h(i, 5); f = fr(q); return (int)std::floor(q) * 57 + i; };
        switch (m.t) {
        case EM_DUST: case EM_POLLEN: { int n = (int)(m.rate * 5); for (int i = 0; i < n; i++) { float s1 = .004f + .006f * h(i, 6); vec3 p = box(i, vec3{(h(i, 7) - .5f) * .02f, (h(i, 8) - .55f) * .03f, (h(i, 9) - .5f) * .02f}) + vec3{std::sin(t * .5f + i), std::sin(t * .37f + i * 2.f), std::cos(t * .43f + i)} * .08f; float dn = sat((length(p - cam) - 1.1f) * 1.6f); if (dn <= 0) continue; vec3 c = m.t == EM_DUST ? vec3{1, .85f, .62f} * m.c : vec3{1, .98f, .75f}; parts.push_back({p, s1, c * 1.5f, -.75f * dn, 0, 0, 1, 1}); } break; }
        case EM_ASH: { int n = (int)(m.rate * 6); for (int i = 0; i < n; i++) { vec3 p = box(i, vec3{.006f * (h(i, 7) + .3f), -.03f - .03f * h(i, 8), .008f * (h(i, 9) - .3f)}) + vec3{std::sin(t * 1.1f + i) * .15f, 0, std::cos(t * .9f + i * 1.7f) * .15f}; parts.push_back({p, .006f + .008f * h(i, 6), m.c * .5f, .8f, 3, h(i, 4) * 6 + t, .5f, 1}); } break; }
        case EM_FIREFLY: { int n = (int)(m.rate * 3); for (int i = 0; i < n; i++) { vec3 p = box(i, {}) + vec3{std::sin(t * .31f + i * 1.9f), .4f * std::sin(t * .53f + i), std::cos(t * .27f + i * 2.3f)} * .8f; float b = sat(std::sin(t * (1 + h(i, 6)) + i * 2.4f)); parts.push_back({p, .05f, m.c * (2.2f * b), -.35f, 0, 0, 1, 0}); parts.push_back({p, .010f, m.c * (9 * b + .2f), -1, 0, 0, 1, 0}); } break; }
        case EM_PETAL: { int n = (int)(m.rate * 6); for (int i = 0; i < n; i++) { float f; int id = cyc(i, 7 + 3 * h(i, 6), f); float y0 = m.p.y + m.ext.y * (h(id, 2) * 2 - 1); vec3 p{m.p.x + (h(id, 1) * 2 - 1) * m.ext.x + std::sin(f * 14 + i) * .4f + f * .8f, y0 * (1 - f) + .02f, m.p.z + (h(id, 3) * 2 - 1) * m.ext.z + std::cos(f * 11 + i) * .4f}; parts.push_back({p, .034f, m.c * 1.4f, sat((1 - f) * 8) * sat(f * 8), 2, f * 20 + i, .3f + .7f * std::fabs(std::sin(f * 26 + i)), 1}); } break; }
        case EM_FIRE: { if (m.ext.y > 0) { for (int i = 0; i < (int)m.rate; i++) { float u = (i + .5f) / (int)m.rate * 2 - 1, y = .13f * (1.15f - .55f * u * u) * (.80f + .28f * std::sin(t * (5 + 3 * h(i, 1)) + i * 2.1f)); vec3 p = m.p + vec3{u * m.ext.x, y * .95f, (h(i, 3) - .5f) * 2 * m.ext.z}; parts.push_back({p, .085f, {3.4f, 1.05f, .14f}, -.55f, 4, 0, y / .085f, 0}); parts.push_back({p - vec3{0, y * .35f, 0}, .05f, {4.2f, 2.2f, .5f}, -.5f, 4, 0, y * .62f / .05f, 0}); } break; } int n = (int)m.rate; for (int i = 0; i < n; i++) { float f; int id = cyc(i, .65f + .35f * h(i, 6), f); vec3 p = m.p + vec3{(h(id, 1) - .5f) * .42f * (1 - f * .6f), f * .95f, (h(id, 3) - .5f) * .42f * (1 - f * .6f)}; vec3 c = mix(vec3{7, 3.4f, .9f}, vec3{2.6f, .5f, .08f}, f); parts.push_back({p, .17f * (1 - f * .72f), c, -.42f * sat(f * 6) * (1 - f), 1, h(id, 4) * 6, 1.2f, 0}); if (i % 5 == 0) parts.push_back({m.p + vec3{(h(id, 7) - .5f) * .7f * f, f * 2.2f, (h(id, 8) - .5f) * .7f * f}, .006f, {9, 4, 1}, -(1 - f), 0, 0, 1, 0}); } break; }
        case EM_SMOKE: case EM_STEAM: { int n = (int)(m.rate * 3); bool st = m.t == EM_STEAM; for (int i = 0; i < n; i++) { float f; int id = cyc(i, st ? 2.2f : 4, f); vec3 p = m.p + vec3{(h(id, 1) * 2 - 1) * m.ext.x + f * f * .4f, f * (st ? 1.1f : 2.6f), (h(id, 3) * 2 - 1) * m.ext.z}; float sz = m.ext.x < .06f ? .02f + f * .09f : .14f + f * (st ? .5f : .75f); parts.push_back({p, sz, m.c * (st ? 2.4f : 2), (st ? .22f : .34f) * std::sin(PI * f), 1, h(id, 4) * 6 + f, 1, 1}); } break; }
        case EM_SPARK: { int n = (int)(m.rate * 3); for (int i = 0; i < n; i++) { float q = t * .55f + h(0, 11); float c0 = std::floor(q); if (hash21((int)c0, (int)ei) > .62f) continue; float f = fr(q) * 2.4f - h(i, 6) * .15f; if (f < 0 || f > 1) continue; int id = (int)c0 * 91 + i; vec3 v{(h(id, 1) - .5f) * 3.4f, h(id, 2) * 2.2f, (h(id, 3) - .5f) * 3.4f}; float tt = f * .8f; vec3 p = m.p + v * tt + vec3{0, -4.9f * tt * tt, 0}; if (p.y < .02f) p.y = .02f; parts.push_back({p, .010f, m.c * (14 * (1 - f)), -1, 0, 0, 1, 0}); } break; }
        case EM_CORE: { int n = (int)(m.rate * 3 * (1 - calm)); for (int i = 0; i < n; i++) { float f; int id = cyc(i, 1.6f + h(i, 6), f); bool out = s.done; float r = out ? .6f + f * 3 : 3.3f * (1 - f) + .5f, a = h(id, 1) * 6.28f + f * (3 + 3 * h(id, 2)), b = (h(id, 3) - .5f) * 2.4f; vec3 p = m.p + vec3{std::cos(a) * std::cos(b), std::sin(b), std::sin(a) * std::cos(b)} * r; parts.push_back({p, .016f + .02f * h(id, 4), m.c * 5, -.8f * std::sin(PI * f), 0, 0, 1, 0}); } for (int i = 0; i < 34; i++) { float f = fr(t * .7f + i / 34.f); parts.push_back({m.p + vec3{std::sin(t * 2 + i) * .08f, f * 24, std::cos(t * 1.7f + i) * .08f}, .75f - f * .25f, m.c * 1.1f, -.22f * (1 - f * .8f), 1, i * 1.7f + t, 1.4f, 0}); } break; }
        } }
}
vec3 Game::waveGoal() const { return calEra() == E77 ? vec3{.68f, .55f, .3f} : vec3{.36f, .74f, .80f}; }
// Found a cartridge: the Tin rises, the other hand pushes it until the click and the calibration opens by itself. The state is valid from
// the very start; the animation is only what is seen, so a game saved in the middle of it comes back with the cartridge in place.
void Game::insertCart(int e) { cartE = e; cartT = 0; raised = true; page = 0; waveDrag = -1; waveOk = 0; wave[0] = wave[1] = wave[2] = .3f; lm = {224, 226}; quiet(); A.play(S_PICK); A.play(S_RAISE); }
void Game::cartClick() { snowT = .5f; shake = std::max(shake, .35f); A.play(S_CART); A.play(S_CHANNEL, .45f); say("", cartE == E40 ? "Outro clique. Esta onda tem fase: agora são três barras." : "Encaixou. Agora é igualar as duas ondas na tela."); }
void Game::skipCart() { if (cartT < .15f) return; if (cartT < CART_IN) cartClick(); cartT = -1; }
void Game::updateLata() {
    if (cartT >= 0 && mode == G_PLAY) { float o = cartT; cartT += dt; auto at = [&](float t) { return o < t && cartT >= t; }; if (at(CART_PUSH)) A.play(S_SLIDE); if (at(CART_IN)) cartClick(); if (cartT >= CART_END) { cartT = -1; snowT = std::max(snowT, .16f); } }
    raise = clampf(raise + (raised ? 1 : -1) * dt * 4.2f, 0, 1); denyT = std::max(0.f, denyT - dt); snowT = std::max(0.f, snowT - dt); float kt = calibrating() ? wave[0] * 5 : (sel == E57 ? 0 : sel == E77 ? 1 : sel == E89 ? 2 : 3) * .85f - 1.3f; knob = damp(knob, kt, 10, dt);
    if (calibrating() && cartT < 0 && mode == G_PLAY && raise > .9f) { vec2 j = joyStick(0); auto sh = [&](SDL_GamepadButton b) { return gp && SDL_GetGamepadButton(gp, b) ? 1.f : 0.f; }; float jp = sh(SDL_GAMEPAD_BUTTON_RIGHT_SHOULDER) - sh(SDL_GAMEPAD_BUTTON_LEFT_SHOULDER); bool ph = calEra() == E40; float in[3] = {(float)held[B_RIGHT] - held[B_LEFT] + j.x, (float)held[B_FWD] - held[B_BACK] - j.y, ph ? (float)held[B_RUN] - space + jp : 0.f};
        for (int i = 0; i < 3; i++) { waveHold[i] = std::fabs(in[i]) > .02f ? waveHold[i] + dt : 0; wave[i] = clampf(wave[i] + in[i] * mixf(.05f, .32f, smooth(.18f, .75f, waveHold[i])) * dt, 0, 1); }  // short tap: fine adjustment
        if (waveDrag >= 0) wave[waveDrag] = sat((lm.x - 194) / 212); vec3 g = waveGoal(); float e = std::max(std::fabs(wave[0] - g.x), std::fabs(wave[1] - g.y)); if (ph) e = std::max(e, std::fabs(wave[2] - g.z)); if (e < WAVE_TOL) { waveOk += dt; if (waveOk > 1.0f) { int era = calEra(); if (era == E77) s.cart77 = 2; else s.cart40 = 2; sel = era; waveOk = 0; waveDrag = -1; lm = {224, 226}; wave[0] = wave[1] = wave[2] = .3f; snowT = .35f; A.play(S_WIN); A.play(S_CHANNEL, .5f); notify(trf("Nova época: {}", {std::to_string(ERA_YEAR[era])})); changed(); } } else waveOk = 0; if ((held[B_LEFT] || held[B_RIGHT] || held[B_FWD] || held[B_BACK] || length(j) > .2f || jp != 0) && (int)(time * 14) != (int)((time - dt) * 14)) A.play(S_DIAL, .5f); }
    if (transOld >= 0) { if (transT < TV_CUT && transT + dt >= TV_CUT) R.resetTAA = true; transT += dt; if (transT > TV_END) { transOld = -1; } }
}
// One step of the loading per frame, and none of them waits: what is not ready yet is asked for again on the next one, because the opening is moving on the screen.
// The menu opens as soon as the era it starts with has its light; the others are lit behind it, and whoever asks to play before that waits on the loading screen.
void Game::loadStep() {
    static const int ORD[ERA_N] = {E89, E57, E77, E40, EFIM}; static const char* const MSG[ERA_N] = {"Inaugurando 1957", "Soando o alarme de 1977", "Empoeirando 2089", "Regando 2240", "Desenrolando o futuro"}; const int built = 3 + ERA_N, want = early && goTo == GO_MENU ? 1 : ERA_N; int n = 0; for (bool b : lit) n += b;
    const auto made = [](auto& f) { return f.wait_for(std::chrono::seconds(0)) == std::future_status::ready; };
    if (loadStage < 0) loadMsg.clear();  // the first frame only shows the screen
    else if (loadStage == 0) { readSave(s); madeTex = std::async(std::launch::async, makeTextures); loadMsg = "Recortando cartazes"; }
    else if (loadStage == 1) {  // the eras need what is written on the textures, to know which signs can be read
        if (!made(madeTex)) return; R.setTexArray(madeTex.get()); pics = std::async(std::launch::async, makePictures); for (int p = 0; p < P_N; p++) madePart.push_back(std::async(std::launch::async, buildPart, (Part)p)); for (int e : ORD) madeEra.push_back(std::async(std::launch::async, make, e, s, signature(e))); loadMsg = "Soldando a lata";
    } else if (loadStage == 2) { for (auto& m : madePart) if (!made(m)) return; for (int p = 0; p < P_N; p++) part[p].upload(madePart[p].get()); madePart.clear(); makeLamps(); }
    else if (loadStage < built) { const int k = loadStage - 3; if (!ready) { if (!made(madeEra[k])) return; ready = madeEra[k].get(); sent = 0; } if (!stage.send(ready->w.mesh, sent, 8u << 20)) return; install(); loadMsg = MSG[ORD[k]]; if (k == ERA_N - 1) madeEra.clear(); }
    else if (want == 1 ? lit[E89] : settled()) { if (introOn()) return; const int go = goTo; goTo = GO_MENU; setMode(G_MENU); if (go != GO_MENU) start(go); return; }
    else loadMsg = "Espalhando a luz";
    loadStage = std::min(loadStage + 1, built); loadPct = (loadStage + (loadStage < built ? 0 : std::min(n, want))) / float(built + want);
}
bool Game::settled() const { for (bool b : lit) if (!b) return false; return !pics.valid(); }
void Game::start(int go) {  // from the menu into the game: the one that was saved, or a new one
    if (!settled()) { goTo = go; loadPct = 0; setMode(G_LOADING); return; } if (go == GO_NEW) newGame(true); else if (load()) { R.resetTAA = true; raised = false; setMode(G_PLAY); }
}
void Game::update(float d) {
    dt = d; time += d; R.time = time; collectGI(); if (pics.valid() && pics.wait_for(std::chrono::seconds(0)) == std::future_status::ready) R.setTexLayers(pics.get()); if (mode == G_LOADING) { introStep(d); loadStep(); return; }
    menuIn = std::max(0.f, menuIn - d * 1.6f); gentle = mode != G_MENU && settled(); if (mode == G_MENU) menuStep(); pumpBuild(); joyUpdate(d); bool world = mode == G_PLAY || mode == G_STATION || mode == G_PAPER || mode == G_PAD || mode == G_FILM; if (world && !s.done) s.time += d;
    if (mode == G_PLAY || mode == G_STATION) { movePlayer(); stepBody(); } if (world) toyStep(); if (world || mode == G_MENU) stepRings(d); lampStep(); zoom = clampf(zoom + (mode == G_STATION ? 1 : -1) * d * 3, 0, 1); if (zoom <= 0 && mode != G_STATION) station = -1; R.activeScreen = station; updateLata(); animate(); findTarget(); if (punchT >= 0) punchStep(d); stepItems(d); stMsgT = std::max(0.f, stMsgT - d); toastT = std::max(0.f, toastT - d); padMute = std::max(0.f, padMute - d); bookT = std::max(0.f, bookT - d * 4); if (padTip > 0 && mode == G_PLAY) padTip = std::max(0.f, padTip - d);
    if (!lines.empty() && mode == G_PLAY) { lineT += d; if (lineT > lines.front().dur) { lines.pop_front(); if (tapeOn >= 0 && --tapeN <= 0) tapeOn = -1; startLine(); } }
    if (talking()) { const vec3 to = POS_VALDIR + vec3{0, 1.18f, 0} - eye(); const float k = 1 - std::exp(-3.2f * d); s.yaw = wrapPi(s.yaw + wrapPi(std::atan2(to.x, -to.z) - s.yaw) * k); s.pitch += (std::atan2(to.y, length(vec2{to.x, to.z})) - s.pitch) * k; }  // the head turns to the robot and stays there
    if (talking() && lines.empty()) { startFilm(FM_SAIDA); credT = 0; }  // the conversation is over: the camera leaves the plant
    if (mode == G_FILM) filmStep(d); else if (filmNext >= 0 && lines.empty() && mode == G_PLAY) { const int f = filmNext; filmNext = -1; startFilm(f); }
    if (mode == G_CREDITS) { credT += d; if (credT > CRED_T) setMode(G_MENU); }
    // Sound mood and scares
    if (s.era == E77 && (world || mode == G_MENU)) { float t0 = -1; vec3 b = storm(time, &t0); if (b.x > 0 && t0 != boltT) { boltT = t0; thunderT = .35f + 1.5f * hash21((int)(t0 * 10), 7); thunderPan = clampf(std::sin(b.z - s.yaw) * .8f, -.7f, .7f); } }
    if (thunderT > 0 && (thunderT -= d) <= 0 && s.era == E77 && world) A.play(S_THUNDER, (room(pos()) > 0 ? .34f : .7f) * (1.1f - .25f * hash21((int)(boltT * 10), 8)), .86f + .24f * hash21((int)(boltT * 10), 9), thunderPan);
    int era = mode == G_MENU ? menuEra() : mode == G_FILM ? filmEra() : s.era; vec3 p = outside() ? camera().pos : pos(); int rm = room(p); if (world && s.era == E89) { float near = 1 / (1 + .12f * dot(p - vec3{0, 0, -12}, p - vec3{0, 0, -12})); geigerT -= d; if (geigerT < 0) { A.play(S_GEIGER, .5f + near); geigerT = -std::log(1 - .999f * hash21((int)(time * 1000), 3)) / (.7f + 22 * near); } } if (world && s.era == E77 && !s.done && judgeT < 0) { rumbleT -= d; if (rumbleT < 0) { rumbleT = 14 + 9 * hash21((int)time, 5); A.play(S_BOOM, .45f); shake = 1.1f; } if (hash21((int)(time * 8), 9) > .985f && (int)(time * 8) != (int)((time - d) * 8)) A.play(S_SPARK, .5f); }
    if (endT >= 0) { endT += d; if (endT > 7) { endT = -1; s.era = EFIM; bodyOk = false; s.x = 0; s.y = 0; s.z = -5.7f; s.yaw = PI; s.pitch = 0; raised = false; R.resetTAA = true; transOld = -1; lines.clear(); changed(); say("", "Silêncio.", 3); say("", "2089, de novo. Só que desta vez a estação continua de pé.", 5); say("", "Tem música no saguão. Alguém deixou a luz acesa para você.", 5); hintT = 4; } }
    hintT = std::max(0.f, hintT - d); listen(d); float rd = length(p - vec3{-4.2f, 0, -.1f}); const float duck = mode == G_PAUSE || mode == G_SETTINGS || mode == G_BINDS ? .45f : mode == G_FILM && film < FM_N ? .25f : 1 - .92f * calm; A.scene(era, rm > 0 && mode != G_MENU ? 1.f : 0.f, song(), d, radioOn * sat(1.2f - rd / 13), era == E77 ? sat(1.2f - length(p - vec3{0, 0, -12}) / 14) * (1 - calm) : 0, duck); rainStep(d, duck); A.reel(mode == G_FILM && film >= 0 && film < FM_N ? filmReel() : tapeOn >= 0 && mode == G_PLAY ? 1 : 0);
}
// Lightning of 1977: one every four or five seconds, with two or three strokes (never more than three flashes per second).
vec3 Game::storm(float t, float* start) {
    const float P = 4.6f; vec3 r{0, 0, 0}; for (int k = std::max(0, (int)(t / P) - 1); k <= (int)(t / P); k++) {
        float t0 = k * P + hash21(k, 41) * 2.8f, a = t - t0; if (a < 0 || a > 1.5f) continue; auto st = [&](float d, float amp, float dec) { return a > d ? amp * std::exp(-(a - d) / dec) * sat((a - d) / .014f) : 0.f; };
        float f = st(0, .5f, .06f) + st(.13f, .75f + .35f * hash21(k, 43), .15f) + (hash21(k, 44) > .55f ? st(.48f, .5f, .11f) : 0); if (f > r.x) { r = {f, 1 + (k * 37 % 211) * 1.7f, (hash21(k, 42) - .5f) * 1.5f}; if (start) *start = t0; } }
    return r;
}
// Flashlight: the right hand rises, the thumb presses and only then does the light come on. To turn it off, it presses and then lowers.
// With an item chosen on the bar there is no hand left for it: it goes out and only comes back with the hand empty. With a cartridge or the Tin raised it stays clipped to the chest and keeps shining.
// The beam arrives a moment after the gaze, sways with the steps and weakens when the target is near, so it doesn't blow out.
void Game::lampStep() {
    const bool hold = cellA <= 0 && holdA <= 0 && !(s.cell == CELL_HAND && holding(IT_CELL)) && cartT < 0 && !raised && station < 0; torchT = std::max(0.f, torchT - dt);
    if (lamp != lampOn && (!hold || !lamp || torchA > .86f)) { lampOn = lamp; torchT = .16f; A.play(S_KEY, .8f); }
    const bool up = hold && (lamp || torchT > 0); torchA = up ? std::min(1.f, torchA + dt / .30f) : std::max(0.f, torchA - dt / .34f);
    vec3 d = dir(), o = eye(); lampK = damp(lampK, lampOn ? 1.f : 0.f, lampOn ? 24 : 34, dt); lampD = dot(lampD, d) < .3f ? d : normalize(mix(lampD, d, 1 - std::exp(-17 * dt))); if (lampK < .01f) return;
    float t = 14; for (auto* v : {&er[s.era].w.col, &er[s.era].w.walls}) for (auto& b : *v) { float q = rayBox(o, lampD, b); if (q >= 0) t = std::min(t, q); } if (lampD.y < -.01f) t = std::min(t, -o.y / lampD.y); lampHit = damp(lampHit, std::max(t, .3f), 14, dt);
}
void Game::lampLights(std::vector<Light>& o, const Camera& c) const {
    if (lampK < .01f) return; const vec3 r = normalize(cross(c.dir, c.up)), u = cross(r, c.dir), warm{1, .84f, .60f}; const float ph = stepPh * PI, b = bobA; vec3 hit = c.pos + lampD * std::max(lampHit, 1.2f);
    Light l; l.lamp = true; l.pos = c.pos + r * (.17f + std::sin(ph) * b * .012f) - u * .20f; if (torchA > 0 && cellA <= 0) { vec3 q = (xpoint(torchPose(c), {0, .064f, -.045f}) - c.pos) / .3f; float L = length(q), t = L + .15f; q = q / L; for (auto* v : {&er[s.era].w.col, &er[s.era].w.walls}) for (auto& w : *v) { float x = rayBox(c.pos, q, w); if (x >= 0) t = std::min(t, x); } l.pos = mix(l.pos, c.pos + q * std::max(.06f, std::min(L, t - .12f)), smooth(0, 1, torchA)); } /* leaves the lens, without going through a wall */ l.dir = normalize(normalize(hit - l.pos) + r * (std::sin(ph) * b * .010f) + u * (std::cos(2 * ph) * b * .007f)); l.color = warm * (mixf(34, 82, smooth(1, 5.5f, lampHit)) * lampK); l.radius = 26; l.shadow = false; o.push_back(l);
    // What the beam lights up gives light back to the room: a weak light with no shadow, a little before the point hit, held within the walls of that room.
    static const AABB box[7] = {{{-60, -1, -60}, {60, 20, 60}}, {{-18, -1, -4}, {18, 5.6f, 6}}, {{-18, -1, -16}, {-6, 4.1f, -4}}, {{-6, -1, -18}, {6, 8.1f, -4}}, {{6, -1, -14}, {18, 4.1f, -4}}, {{-18, -1, 6}, {-6, 4.6f, 16}}, {{6, -1, 6}, {18, 8, 18}}};
    float k = lampK * smooth(13, 6, lampHit); if (k < .01f) return; Light f; f.pos = c.pos + lampD * (lampHit - std::min(.8f, lampHit * .45f)); f.dir = lampD * -1.f; f.cosO = -1.5f; f.color = warm * (3.4f * k); f.radius = 7.5f; f.shadow = false; const AABB& q = box[room(f.pos)]; f.lo = q.lo; f.hi = q.hi; o.push_back(f);
}
void Game::render() {
    if (mode == G_LOADING) { glBindFramebuffer(GL_FRAMEBUFFER, R.outFbo); glViewport(0, 0, R.OW, R.OH); glClearColor(.030f, .052f, .056f, 1); glClear(GL_COLOR_BUFFER_BIT); introOn() ? drawIntro() : drawLoading(); R.overlay(hud); return; }
    int e = s.era; Camera c = camera(); if (mode == G_MENU) { e = menuEra(); c = menuCam(); } else if (mode == G_FILM) e = filmEra(); else if (transOld >= 0 && transT < TV_CUT) e = transOld; std::vector<DynItem> dy; std::vector<Light> ex; std::vector<Particle> none; lights(e); R.storm = e == E77 ? storm(time) : vec3{0, 0, 0}; R.rain = mode == G_FILM && film < FM_N ? 0.f : 1.f; vec3 rt = normalize(cross(c.dir, c.up));
    if (mode != G_MENU && mode != G_CREDITS && mode != G_FILM) { lampLights(ex, c); toyLights(ex); if (s.device && !freeCam) { Light l; l.pos = c.pos + c.dir * .5f - vec3{0, .25f, 0} - rt * .2f; l.color = vec3{.10f, .42f, .16f} * (.35f + raise); l.radius = 3; l.shadow = false; ex.push_back(l); } }
    if (const int k = e == E77; (e == E57 || k) && an[AN_CAP57 + k] > 0 && (k ? s.cell == CELL_CAP57 || s.cell == CELL_CAP77 : s.stored())) { Light l; l.pos = POS_CAPS + vec3{0, 1.12f, .06f}; l.color = vec3{1.5f, .82f, .24f} * smooth(0, .5f, an[AN_CAP57 + k]); l.radius = 1.4f; l.shadow = false; l.lo = POS_CAPS + vec3{-.43f, .55f, -.95f}; l.hi = POS_CAPS + vec3{.43f, 2.2f, .43f}; ex.push_back(l); }  // the glow of the cell, inside the capsule and on the lid
    if (s.era == E89 && !s.device) { Light l; float b = std::fmod(time, 1.4f) < .25f ? 1.f : .35f; l.pos = {2.27f, .20f, 24.23f}; l.dir = normalize(vec3{-.891f, .25f, .2f}); l.cosO = -.55f; l.cosI = .8f; l.color = vec3{.40f, 1.9f, .70f} * b; /* leaves the Tin's screen */ l.radius = 4; l.shadow = false; ex.push_back(l); }
    if (facesDirty) drawFaces();
    const bool slow = cfg.perf > 0; slowTick++; const auto tin = [&] { drawLata(); if (!slow || slowTick % (raise > .3f ? 2 : 6) == 0) R.drawScreen0(d0); else d0.v.clear(); };  // in performance mode, the Tin's screen and the other era on it do not follow every picture
    if (mode != G_MENU) { bool pk = raise > .3f && page == 0 && !calibrating() && sel != s.era && available(sel); if (!pk) peekAt = -1; else if (!slow || peekAt != sel || slowTick % 3 == 0) { peekAt = sel; vec3 keep = R.storm; R.storm = sel == E77 ? storm(time) : vec3{0, 0, 0}; std::vector<DynItem> d2; lights(sel); dynList(sel, d2); R.updateShadows(er[sel].g, d2); R.scene(1, er[sel].g, d2, none, camera(), {}); R.storm = keep; } tin(); if (station >= 0) { drawStation(station, true); R.drawScreen1(d1); } } else tin();
    R.mark("tela da Lata"); dynList(e, dy); R.updateShadows(er[e].g, dy); for (auto& l : ex) if (l.lamp) R.lampShadow(er[e].g, dy, l); R.mark("sombras"); Look lk = er[e].w.look; if (mode != G_MENU && mode != G_FILM && !outside()) { std::vector<DynItem> vm; viewModel(vm, c); poseBody(vm, c); for (auto& x : vm) x.wet = wetA, dy.push_back(x); } else R.bodyN = 0; if (bootsOut()) { std::vector<DynItem> vm; poseBody(vm, c); for (auto& x : vm) dy.push_back(x); }
    parts.clear(); particles(e, c.pos); R.scene(0, er[e].g, dy, parts, c, ex);
    FrameFx fx; if (mode == G_MENU) { float q = std::fmod(time, 14.f); channel(fx, q > 14 - TV_CUT ? q - 14 + TV_CUT : q + TV_CUT); } else if (transOld >= 0) channel(fx, transT); bool tuning = fx.tape > 0;
    if (denyT > 2.3f) fx.stat = std::max(fx.stat, (denyT - 2.3f) * 1.4f); if (endT >= 0) { fx.fade = smooth(3.8f, 6.8f, endT); fx.fadeCol = {1, .97f, .88f}; fx.warp = smooth(3, 7, endT) * .3f; } else if (hintT > 0 && s.era == EFIM) { fx.fade = sat(hintT / 4); fx.fadeCol = {1, .97f, .88f}; } bool dim = mode == G_PAUSE || (mode == G_SETTINGS && !judging()) || mode == G_BINDS || mode == G_PAPER || mode == G_PAD || (mode == G_CREDITS && !outside()); static float bl = 0; bl = damp(bl, dim ? 1.f : 0.f, 10, dt); fx.blur = bl > .02f ? bl : 0; fx.expo = 1 - .45f * bl; static float fine = 0; fine = damp(fine, raised || station >= 0 ? 1.f : 0.f, 9, dt); seeK = damp(seeK, judging() ? 1.f : 0.f, 10, dt); fx.bright = std::exp2((100 - cfg.bright) / 70.f); fx.filter = cfg.filter; fx.fine = fine > .995f ? 1 : fine < .005f ? 0 : fine; if (mode == G_FILM) filmFx(fx); if (s.era == EFIM && credT == -1 && lines.size() == 1) { fx.fadeCol = {0, 0, 0}; fx.fade = smooth(1.1f, .1f, lines.front().dur - lineT); } if (mode == G_CREDITS) { fx.fadeCol = {0, 0, 0}; fx.fade = smooth(CRED_T - 2, CRED_T - .3f, credT); } R.finish(lk, fx, headless ? .25f : tuning ? dt * 8 : dt); drawHud(); R.overlay(hud); R.mark("interface");
}
