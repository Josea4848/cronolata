// The rain of 1977: the map of what the drops hit first, the drops themselves, and how wet the player gets.
#include <cmath>
#include "game.hpp"

// Edges where the water gathers and drips: from, to, how many dripping spots, and how high the ground is under them.
static const struct { vec4 a, b; } EAVES[] = {
    {{-4.05f, 3.52f, 9.14f, 27}, {4.05f, 3.52f, 9.14f, .03f}}, {{-4.19f, 3.22f, 6.3f, 7}, {-4.19f, 3.50f, 9.0f, .0f}}, {{4.19f, 3.22f, 6.3f, 7}, {4.19f, 3.50f, 9.0f, .0f}},  // canopy
    {{1.91f, 2.36f, 22.8f, 17}, {1.91f, 2.36f, 27.2f, .02f}}, {{1.95f, 2.36f, 22.76f, 15}, {6.25f, 2.36f, 22.76f, .0f}}, {{-2.8f, 3.02f, 27.91f, 15}, {1.9f, 3.02f, 27.91f, .03f}},  // gatehouse and portico
    {{14.46f, 3.05f, 18.4f, 33}, {14.46f, 3.05f, 31.0f, .0f}}};  // garage

static mat4 rainMatrix(const Look& k) { const vec3 c{4, 0, 8}; return ortho01(64, 64, 1, 90) * lookDir(c - k.rainDir * 45, k.rainDir, {0, 0, 1}); }

void Renderer::rainMap(EraGpu& e, const std::vector<DynItem>& dyn) {
    const int N = 1024; if (!e.rainTex) { glCreateTextures(GL_TEXTURE_2D, 1, &e.rainTex); glTextureStorage2D(e.rainTex, 1, GL_DEPTH_COMPONENT32F, N, N); for (GLenum p : {GL_TEXTURE_MIN_FILTER, GL_TEXTURE_MAG_FILTER}) glTextureParameteri(e.rainTex, p, GL_NEAREST); for (GLenum p : {GL_TEXTURE_WRAP_S, GL_TEXTURE_WRAP_T}) glTextureParameteri(e.rainTex, p, GL_CLAMP_TO_EDGE); }
    e.rainPx.clear(); glNamedFramebufferTexture(fShadow, GL_DEPTH_ATTACHMENT, e.rainTex, 0); glViewport(0, 0, N, N); glClear(GL_DEPTH_BUFFER_BIT); sShadow.i("uBare", 1); depthOnly(e, dyn, rainMatrix(e.look), {0, 0, 0}, 1e5f);
    sShadow.m4("uM", mat4()); if (e.mesh.nGlass) { glBindVertexArray(e.mesh.vao); glDrawElements(GL_TRIANGLES, e.mesh.nGlass, GL_UNSIGNED_INT, (void*)(size_t)(e.mesh.nOpaque * 4)); }  // glass keeps the rain out too
    sShadow.i("uBare", 0);
}
float Renderer::openSky(EraGpu& e, vec3 p) {
    const int N = 1024; if (!e.rainTex) return 0; std::vector<float>& px = e.rainPx; if (px.empty()) { px.resize(N * N); glNamedFramebufferTexture(fShadow, GL_DEPTH_ATTACHMENT, e.rainTex, 0); glBindFramebuffer(GL_FRAMEBUFFER, fShadow); glReadPixels(0, 0, N, N, GL_DEPTH_COMPONENT, GL_FLOAT, px.data()); }
    const vec3 q = xpoint(rainMatrix(e.look), p); const int x = (int)((q.x * .5f + .5f) * N), y = (int)((q.y * .5f + .5f) * N); return x < 0 || y < 0 || x >= N || y >= N || q.z <= px[y * N + x] ? 1.f : 0.f;
}
void Renderer::rainUniforms(Shader& s, EraGpu& e) {
    const float k = e.rainTex ? e.look.rain * rain : 0; s.i("uRainD", 16); s.f("uRain", k); if (k <= 0) return; glBindTextureUnit(16, e.rainTex); s.m4("uRainVP", rainMatrix(e.look));
}
void Renderer::drawRain(EraGpu& e, const Camera& cam, GLuint fbo, int w, int h, GLuint depth, GLuint g1) {
    static const int DROPS[3][2] = {{1500, 700}, {2600, 1300}, {4200, 2200}}, HITS[3] = {260, 480, 900}; const int q = fineR < 10 ? 0 : fineR < 100 ? 1 : 2;
    bindEra(e); glBindTextureUnit(6, g1); glBindTextureUnit(7, depth); glBindFramebuffer(GL_FRAMEBUFFER, fbo); glViewport(0, 0, w, h); glDisable(GL_DEPTH_TEST); glEnable(GL_BLEND); glBlendFuncSeparate(GL_ONE, GL_ONE_MINUS_SRC_ALPHA, GL_ZERO, GL_ONE);
    Shader& s = sRain; s.use(); sceneUniforms(s, e, cam); rainUniforms(s, e); s.i("uD", 7); s.i("uG1", 6); s.m4("uRainInv", inverse(rainMatrix(e.look))); s.v3("uRight", normalize(cross(cam.dir, cam.up))); s.v3("uFall", e.look.rainDir); s.f("uPx", 2 * std::tan(cam.fov / 2) / h);
    vec4 a[8], b[8]; int n = 0; for (auto& q2 : EAVES) a[n] = q2.a, b[n++] = q2.b; s.v4n("uEaveA", a, n); s.v4n("uEaveB", b, n); s.i("uEaves", n);
    glBindVertexArray(emptyVao); auto go = [&](int kind, int near, int count) { s.i("uKind", kind); s.i("uClose", near); glDrawArraysInstanced(GL_TRIANGLE_STRIP, 0, 4, count); };
    go(1, q == 0, HITS[q]); go(2, q == 0, HITS[q]); go(3, 0, n * 44); { const int all = DROPS[q][0] + DROPS[q][1]; go(0, roofed ? all / 6 : DROPS[q][0], all); } glDisable(GL_BLEND);
}

bool Game::raining() const { return !(mode == G_FILM && film < FM_N) && er[mode == G_MENU ? menuEra() : mode == G_FILM ? filmEra() : s.era].w.look.rain > 0; }
// Rooms, canopy, gatehouse, portico and garage. The drops come in a little under each eave, blown towards the station, and through the two holes in the roof: the chimney of the Cronotron and the one the ipê opened.
bool Game::sheltered(vec3 p) const {
    const vec3 D = eraLook(E77).rainDir; const auto from = [&](float y) { const float h = std::max(0.f, y - p.y - 1.4f) / -D.y; return vec2{p.x - D.x * h, p.z - D.z * h}; };  // where the drop that lands on the head went past that height
    if (const int rm = room(p)) return !(rm == 3 && length(from(8) - vec2{0, -12.2f}) < 2.8f) && !(rm == 1 && s.ipe() && length(from(5.5f) - vec2{10.8f, -2.4f}) < 2);
    if (room(p + vec3{0, 0, .2f}) > 0 || room(p - vec3{0, 0, .2f}) > 0) return true;  // on a doorstep
    const auto under = [&](float x0, float x1, float z0, float z1, float y) { const vec2 q = from(y); return q.x > x0 && q.x < x1 && q.y > z0 && q.y < z1; };
    return under(-4.2f, 4.2f, 6, 9.15f, 3.42f) || under(1.9f, 6.3f, 22.75f, 27.25f, 2.4f) || under(-2.85f, 5.7f, 27.9f, 31.9f, 3.02f) || under(14.45f, 30.5f, 18.2f, 31.1f, 3.05f);
}
void Game::rainStep(float d, float duck) {
    const bool on = raining(), play = mode == G_PLAY || mode == G_STATION; const vec3 p = mode == G_MENU ? menuCam().pos : mode == G_FILM || outside() ? camera().pos : pos(); const int rm = room(p); const bool dry = !on || sheltered(p); R.roofed = dry;
    if (play) wetA = sat(wetA + d * (dry ? -1 / 16.f : 1 / 5.f)); else if (mode == G_MENU) wetA = 0;
    // x: the rain itself; y: on the roof, from below; z: on the glass. Indoors the first one only gets in through the front door and the chimney
    vec3 to; float clear = 1; if (on) { if (rm == 0) to = dry ? vec3{.80f, .45f, 0} : vec3{1, 0, .12f * smooth(9, 5.5f, p.x > 0 && p.z < 20 ? length(vec2{p.x - 12, p.z - 12}) : 20.f)}; else if (rm == 6) to = {.16f, .10f, 1}, clear = .45f; else { const float door = smooth(9, .5f, length(vec2{p.x, p.z - 6})); to = {rm == 1 ? .14f + .34f * door : rm == 3 ? .30f : .10f, rm == 3 ? .50f : .80f, rm == 4 || rm == 5 ? .10f : 0}, clear = rm == 1 ? .30f + .22f * door : rm == 3 ? .50f : .24f; } }
    const float k = 1 - std::exp(-3.5f * d); wetMix = mix(wetMix, to, k); wetClear = mixf(wetClear, clear, k); A.rain(wetMix.x * duck, wetMix.y * duck, wetMix.z * duck, wetClear);
}
