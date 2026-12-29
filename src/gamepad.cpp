// Controller: reading from SDL, configurable buttons, navigation on the screens and vibration.
#include <cmath>
#include "game.hpp"

namespace {
const int LT = JOY_AXIS + SDL_GAMEPAD_AXIS_LEFT_TRIGGER, RT = JOY_AXIS + SDL_GAMEPAD_AXIS_RIGHT_TRIGGER;
SDL_Scancode arrow(int c) { return c == SDL_GAMEPAD_BUTTON_DPAD_UP ? SDL_SCANCODE_UP : c == SDL_GAMEPAD_BUTTON_DPAD_DOWN ? SDL_SCANCODE_DOWN : c == SDL_GAMEPAD_BUTTON_DPAD_LEFT ? SDL_SCANCODE_LEFT : c == SDL_GAMEPAD_BUTTON_DPAD_RIGHT ? SDL_SCANCODE_RIGHT : SDL_SCANCODE_UNKNOWN; }
bool screenMode(Mode m) { return m == G_MENU || m == G_PAUSE || m == G_SETTINGS || m == G_BINDS || m == G_STATION; }
void swap(std::string& t, const std::string& a, const std::string& b) { for (size_t p = 0; (p = t.find(a, p)) != std::string::npos; p += b.size()) t.replace(p, a.size(), b); }
}

std::string joyLabel(int c, SDL_Gamepad* gp) {  // Xbox controller (or unknown brand): the drawn button. PlayStation and Switch: the name, because their letters and shapes differ
    SDL_GamepadType t = gp ? SDL_GetGamepadType(gp) : SDL_GAMEPAD_TYPE_XBOXONE; bool ps = t == SDL_GAMEPAD_TYPE_PS3 || t == SDL_GAMEPAD_TYPE_PS4 || t == SDL_GAMEPAD_TYPE_PS5, sw = t == SDL_GAMEPAD_TYPE_NINTENDO_SWITCH_PRO || t == SDL_GAMEPAD_TYPE_NINTENDO_SWITCH_JOYCON_PAIR;
    auto n = [&](const char* p, const char* s, int k) { return ps ? std::string(p) : sw ? std::string(s) : icon(k); }; if (c == LT) return n("L2", "ZL", IC_LT); if (c == RT) return n("R2", "ZR", IC_RT);
    switch (c) {
    case SDL_GAMEPAD_BUTTON_SOUTH: case SDL_GAMEPAD_BUTTON_EAST: case SDL_GAMEPAD_BUTTON_WEST: case SDL_GAMEPAD_BUTTON_NORTH:
        switch (gp ? SDL_GetGamepadButtonLabel(gp, (SDL_GamepadButton)c) : SDL_GAMEPAD_BUTTON_LABEL_UNKNOWN) {
        case SDL_GAMEPAD_BUTTON_LABEL_A: return n("A", "A", IC_A); case SDL_GAMEPAD_BUTTON_LABEL_B: return n("B", "B", IC_B); case SDL_GAMEPAD_BUTTON_LABEL_X: return n("X", "X", IC_X); case SDL_GAMEPAD_BUTTON_LABEL_Y: return n("Y", "Y", IC_Y);
        case SDL_GAMEPAD_BUTTON_LABEL_CROSS: return tr("Xis"); case SDL_GAMEPAD_BUTTON_LABEL_CIRCLE: return tr("Círculo"); case SDL_GAMEPAD_BUTTON_LABEL_SQUARE: return tr("Quadrado"); case SDL_GAMEPAD_BUTTON_LABEL_TRIANGLE: return tr("Triângulo"); default: break; }
        return c == SDL_GAMEPAD_BUTTON_SOUTH ? n("A", "A", IC_A) : c == SDL_GAMEPAD_BUTTON_EAST ? n("B", "B", IC_B) : c == SDL_GAMEPAD_BUTTON_WEST ? n("X", "X", IC_X) : n("Y", "Y", IC_Y);
    case SDL_GAMEPAD_BUTTON_BACK: return n("SHARE", "-", IC_VIEW); case SDL_GAMEPAD_BUTTON_START: return n("OPTIONS", "+", IC_MENU); case SDL_GAMEPAD_BUTTON_GUIDE: return tr("GUIA");
    case SDL_GAMEPAD_BUTTON_LEFT_SHOULDER: return n("L1", "L", IC_LB); case SDL_GAMEPAD_BUTTON_RIGHT_SHOULDER: return n("R1", "R", IC_RB);
    case SDL_GAMEPAD_BUTTON_LEFT_STICK: return icon(IC_L3); case SDL_GAMEPAD_BUTTON_RIGHT_STICK: return icon(IC_R3);
    case SDL_GAMEPAD_BUTTON_DPAD_UP: return icon(IC_UP); case SDL_GAMEPAD_BUTTON_DPAD_DOWN: return icon(IC_DOWN); case SDL_GAMEPAD_BUTTON_DPAD_LEFT: return icon(IC_LEFT); case SDL_GAMEPAD_BUTTON_DPAD_RIGHT: return icon(IC_RIGHT);
    default: return c < 0 ? "--" : trf("Botão {}", {std::to_string(c)}); }
}
static std::string tag(const std::string& t) { return (unsigned char)t[0] == 0xEE ? t : "[" + t + "]"; }  // a drawn button needs no brackets
std::string Game::keyName(int b) const { return joyOn ? joyLabel(cfg.joy[b], gp) : bindLabel(cfg.bind[b]); }
std::string Game::keyTag(int b) const { return tag(keyName(b)); }
std::string Game::hintText(std::string t) const {  // replaces the keys in a hint with the controller buttons
    t = tr(t); if (!joyOn) return t; auto l = [&](int c) { return tag(joyLabel(c, gp)); };
    swap(t, tr("Clique ou [0-9]"), trf("{} escolher · {} digitar", {icon(IC_PAD), l(SDL_GAMEPAD_BUTTON_SOUTH)})); swap(t, tr("[SETAS] ou números"), icon(IC_PAD) + tr(" girar")); swap(t, tr("[SETAS]"), icon(IC_PAD)); swap(t, "[↑↓]", icon(IC_PADV)); swap(t, "[←→]", icon(IC_PADH)); swap(t, "[ENTER]", l(SDL_GAMEPAD_BUTTON_SOUTH)); swap(t, "[ESC]", l(SDL_GAMEPAD_BUTTON_EAST)); swap(t, "[BACKSPACE]", l(SDL_GAMEPAD_BUTTON_WEST)); return t;
}
void Game::device(bool joy) { if (joy != joyOn) { joyOn = joy; facesDirty = true; } }
vec2 Game::joyStick(int a) const { vec2 v{ax[a], ax[a + 1]}; float l = length(v); return l < .18f ? vec2{} : v * (std::min(1.f, (l - .18f) / .77f) / l); }  // round dead zone

void Game::joyEvent(const SDL_Event& e) {
    switch (e.type) {
    case SDL_EVENT_GAMEPAD_ADDED: if (!headless || SDL_IsJoystickVirtual(e.gdevice.which)) { SDL_Gamepad* n = SDL_OpenGamepad(e.gdevice.which); if (!gp) gp = n; } break;
    case SDL_EVENT_GAMEPAD_REMOVED: { SDL_Gamepad* o = SDL_GetGamepadFromID(e.gdevice.which); if (!o) break; SDL_CloseGamepad(o); if (o != gp) break; gp = nullptr; joyClear(); for (float& v : ax) v = 0; device(false); int n = 0; if (SDL_JoystickID* l = SDL_GetGamepads(&n)) { for (int i = 0; i < n && !gp; i++) gp = SDL_GetGamepadFromID(l[i]); SDL_free(l); } if (mode == G_PLAY && endT < 0) setMode(G_PAUSE); break; }
    case SDL_EVENT_GAMEPAD_BUTTON_DOWN: case SDL_EVENT_GAMEPAD_BUTTON_UP: if (SDL_Gamepad* q = SDL_GetGamepadFromID(e.gbutton.which)) { if (e.gbutton.down) gp = q; if (q == gp) joyButton(e.gbutton.button, e.gbutton.down); } break;
    case SDL_EVENT_GAMEPAD_AXIS_MOTION: {
        if (SDL_GetGamepadFromID(e.gaxis.which) != gp || e.gaxis.axis >= 6) break; int a = e.gaxis.axis; float v = std::max(-1.f, e.gaxis.value / 32767.f); bool trig = a >= SDL_GAMEPAD_AXIS_LEFT_TRIGGER, was = ax[a] > .5f; if (!trig) { ax[a] = v; if (std::fabs(v) > .35f) device(true); break; }
        bool now = v > (was ? .35f : .6f); ax[a] = now; if (now != was) joyButton(JOY_AXIS + a, now); break; }
    default: break; }
}
void Game::joyClear() { for (bool& h : joyHeld) h = false; for (bool& h : dpad) h = false; joyRun = false; navT = .38f; }

void Game::joyButton(int c, bool down) {
    if (mode == G_LOADING) { if (down) device(true), introSkip(c == SDL_GAMEPAD_BUTTON_EAST || c == SDL_GAMEPAD_BUTTON_START); return; } if (down) device(true); int dp = c - SDL_GAMEPAD_BUTTON_DPAD_UP; bool isDp = dp >= 0 && dp < 4;
    if (!down) { if (isDp) dpad[dp] = false; for (int i = 0; i < B_N; i++) if (cfg.joy[i] == c) joyHeld[i] = false; }
    if (waitBind >= 0) { if (!down) return; if (bindCol == 1 && c != SDL_GAMEPAD_BUTTON_START) cfg.joy[waitBind] = c; waitBind = -1; storeCfg(); facesDirty = true; A.play(S_OK, .5f); return; }
    if (mode == G_PAD) {
        if (c == SDL_GAMEPAD_BUTTON_SOUTH) mouseButton(1, down); else if (c == SDL_GAMEPAD_BUTTON_WEST) mouseButton(3, down); else if (!down) return; else if (c == SDL_GAMEPAD_BUTTON_LEFT_SHOULDER) wheel(1); else if (c == SDL_GAMEPAD_BUTTON_RIGHT_SHOULDER) wheel(-1); else if (c == SDL_GAMEPAD_BUTTON_EAST || c == SDL_GAMEPAD_BUTTON_START || c == SDL_GAMEPAD_BUTTON_BACK) key(SDL_SCANCODE_ESCAPE, true, false); return; }
    if (!down) return; if (reading) { if (c == SDL_GAMEPAD_BUTTON_DPAD_UP || c == SDL_GAMEPAD_BUTTON_DPAD_DOWN) wheel(c == SDL_GAMEPAD_BUTTON_DPAD_UP ? 1.f : -1.f); else if (c == SDL_GAMEPAD_BUTTON_RIGHT_SHOULDER || c == SDL_GAMEPAD_BUTTON_DPAD_RIGHT) readPage(1); else if (c == SDL_GAMEPAD_BUTTON_LEFT_SHOULDER || c == SDL_GAMEPAD_BUTTON_DPAD_LEFT) readPage(-1); else readToggle(); return; }
    if (c == cfg.joy[B_READ] && readToggle()) return; if (isDp) dpad[dp] = true; auto hit = [&](SDL_Scancode k) { key(k, true, false); };
    if (screenMode(mode)) {
        if (isDp) { navDir = c; navT = .38f; hit(arrow(c)); } else if (c == SDL_GAMEPAD_BUTTON_SOUTH) hit(SDL_SCANCODE_RETURN); else if (c == SDL_GAMEPAD_BUTTON_EAST || (c == SDL_GAMEPAD_BUTTON_START && mode != G_MENU)) { if (ask || mode == G_SETTINGS || mode == G_BINDS || mode == G_PAUSE || mode == G_STATION) hit(SDL_SCANCODE_ESCAPE); }
        else if (c == SDL_GAMEPAD_BUTTON_START) hit(SDL_SCANCODE_RETURN); else if (c == SDL_GAMEPAD_BUTTON_WEST && mode == G_STATION) hit(SDL_SCANCODE_BACKSPACE); else if (c == SDL_GAMEPAD_BUTTON_LEFT_SHOULDER || c == SDL_GAMEPAD_BUTTON_RIGHT_SHOULDER) { if (!ask && (mode == G_SETTINGS || mode == G_BINDS)) setTab(tab + (c == SDL_GAMEPAD_BUTTON_LEFT_SHOULDER ? -1 : 1)); else if (barOn()) stepHand(c == SDL_GAMEPAD_BUTTON_LEFT_SHOULDER ? -1 : 1); }
        return; }
    if (mode == G_PAPER && c == cfg.joy[B_PAD]) { A.play(S_PAGE, .6f); setMode(G_PAD); return; }
    if (mode == G_PAPER && bookPages()) { const int q = c == SDL_GAMEPAD_BUTTON_RIGHT_SHOULDER || c == SDL_GAMEPAD_BUTTON_DPAD_RIGHT ? 1 : c == SDL_GAMEPAD_BUTTON_LEFT_SHOULDER || c == SDL_GAMEPAD_BUTTON_DPAD_LEFT ? -1 : 0; if (q) { turnPage(q); return; } }
    if (mode == G_FILM && c != SDL_GAMEPAD_BUTTON_EAST && c != SDL_GAMEPAD_BUTTON_START) { filmTip = 3; return; } if (mode == G_PAPER || mode == G_CREDITS || mode == G_FILM) { hit(SDL_SCANCODE_ESCAPE); return; }
    if (endT >= 0) return; if (c == SDL_GAMEPAD_BUTTON_START) { setMode(G_PAUSE); return; }
    if (cartT >= 0) { if (!isDp) skipCart(); return; }
    if (raised) {  // with the Tin raised, D-pad and shoulders operate it
        if (c == SDL_GAMEPAD_BUTTON_EAST) { raised = false; A.play(S_LOWER); return; }
        if (!calibrating()) switch (c) {
            case SDL_GAMEPAD_BUTTON_DPAD_UP: wheel(1); return; case SDL_GAMEPAD_BUTTON_DPAD_DOWN: wheel(-1); return; case SDL_GAMEPAD_BUTTON_DPAD_LEFT: case SDL_GAMEPAD_BUTTON_LEFT_SHOULDER: hit(SDL_SCANCODE_LEFT); return; case SDL_GAMEPAD_BUTTON_DPAD_RIGHT: case SDL_GAMEPAD_BUTTON_RIGHT_SHOULDER: hit(SDL_SCANCODE_RIGHT); return;
            case SDL_GAMEPAD_BUTTON_SOUTH: case RT: mouseButton(1, true); return; default: break; }
        else if (isDp || c == SDL_GAMEPAD_BUTTON_LEFT_SHOULDER || c == SDL_GAMEPAD_BUTTON_RIGHT_SHOULDER) return;
    }
    bool any = false; for (int i = B_RUN; i < B_N; i++) if (cfg.joy[i] == c) { any = true; joyHeld[i] = true; if (i == B_RUN) joyRun = !joyRun; action(i); } if (!any && c == RT) action(B_USE); if (!any && !raised && barOn() && (c == SDL_GAMEPAD_BUTTON_LEFT_SHOULDER || c == SDL_GAMEPAD_BUTTON_RIGHT_SHOULDER)) stepHand(c == SDL_GAMEPAD_BUTTON_LEFT_SHOULDER ? -1 : 1);
}
void Game::joyUpdate(float d) {
    if (!gp) return; vec2 l = joyStick(0), r = joyStick(2);
    int dir = 0; for (int i = 0; i < 4; i++) if (dpad[i]) dir = SDL_GAMEPAD_BUTTON_DPAD_UP + i; bool stick = !dir && length(l) > .6f; if (stick) dir = std::fabs(l.y) > std::fabs(l.x) ? (l.y < 0 ? SDL_GAMEPAD_BUTTON_DPAD_UP : SDL_GAMEPAD_BUTTON_DPAD_DOWN) : (l.x < 0 ? SDL_GAMEPAD_BUTTON_DPAD_LEFT : SDL_GAMEPAD_BUTTON_DPAD_RIGHT);
    if (!screenMode(mode) || waitBind >= 0) { navDir = dir; navT = .38f; } else if (dir != navDir) { navDir = dir; navT = .38f; if (stick) key(arrow(dir), true, false); } else if (dir && (navT -= d) <= 0) { navT = onBar() && (dir == SDL_GAMEPAD_BUTTON_DPAD_LEFT || dir == SDL_GAMEPAD_BUTTON_DPAD_RIGHT) ? .033f : .085f; key(arrow(dir), true, true); }
    if (reading) { readY += (std::fabs(r.y) > std::fabs(l.y) ? r.y : l.y) * 900 * d; return; } if (mode == G_PLAY && !calibrating() && endT < 0 && !talking()) { auto curve = [](float v) { return v * (.35f + .65f * std::fabs(v)); }; float k = cfg.sensJoy / 100.f * 3.0f * d * (raise > .5f ? .6f : 1); s.yaw = wrapPi(s.yaw + curve(r.x) * k); s.pitch = clampf(s.pitch - curve(r.y) * k * .75f * (cfg.invY ? -1 : 1), -1.52f, 1.52f); }
    if (length(l) < .3f) joyRun = false;  // running lasts until the stick is released
    if (mode == G_PAD && length(l) > 0) { float x = clampf(mouse.x + l.x * 620 * d, 0, R.viewW()), y = clampf(mouse.y + l.y * 620 * d, 0, 1080); mouseMove(0, 0, x / R.viewW() * W, y / 1080 * H); }
    rumbleN -= d; float f = !cfg.rumble || !joyOn || mode != G_PLAY ? 0 : sat(std::max(shake * .7f, transOld >= 0 ? .6f * sat(1.2f - transT) : 0.f)); if (rumbleN <= 0 && f > .03f) { rumbleN = .08f; SDL_RumbleGamepad(gp, (Uint16)(f * 50000), (Uint16)(f * 30000), 140); }
}
