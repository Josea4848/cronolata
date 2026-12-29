// Renderer: G-buffer, shadows, probe GI, volumetric fog, TAA, bloom and the time jump wave.
#pragma once
#include <atomic>
#include <memory>
#include <string>
#include <thread>
#include <unordered_map>
#include "font.hpp"
#include "gl.hpp"
#include "mesh.hpp"

struct Shader {
    static inline bool lite = false;  // the constant LITE of the shaders, for the ones built from now on
    GLuint id = 0; std::unordered_map<std::string, GLint> loc;
    bool build(const char* name, const std::string& vs, const std::string& fs);
    GLint at(const char* n);
    void use() { glUseProgram(id); }
    void i(const char* n, int v) { glProgramUniform1i(id, at(n), v); }
    void f(const char* n, float v) { glProgramUniform1f(id, at(n), v); }
    void v2(const char* n, float x, float y) { glProgramUniform2f(id, at(n), x, y); }
    void v3(const char* n, vec3 v) { glProgramUniform3f(id, at(n), v.x, v.y, v.z); }
    void v4(const char* n, vec4 v) { glProgramUniform4f(id, at(n), v.x, v.y, v.z, v.w); }
    void v4n(const char* n, const vec4* v, int k) { glProgramUniform4fv(id, at(n), k, &v->x); }
    void m4(const char* n, const mat4& m) { glProgramUniformMatrix4fv(id, at(n), 1, GL_FALSE, m.m); }
};

struct GpuMesh {
    GLuint vao = 0, vb = 0, ib = 0; int nOpaque = 0, nGlass = 0; AABB box; std::vector<Chunk> chunks;
    void upload(const MeshData& d) { size_t sent = 0; send(d, sent, ~size_t(0)); }
    bool send(const MeshData& d, size_t& sent, size_t budget);  // uploads up to budget bytes per call; true when it is done
    void stream(const MeshData& d);  // mesh that changes every frame, always with the same number of vertices
    void free();
    char* map = nullptr; int turn = 0;
};

struct Light {
    bool lamp = false;  // the flashlight: a beam of its own and a shadow map of its own (Renderer::lampShadow)
    vec3 pos; float radius = 6; vec3 color{1, 1, 1};
    vec3 dir{0, -1, 0}; float cosO = -1, cosI = -1;     // cosO > -1: spotlight; below -1.2: siren (lights up around it and spins)
    vec3 lo{-1e4f, -1e4f, -1e4f}, hi{1e4f, 1e4f, 1e4f}; // box that contains the light (room)
    bool shadow = true; int anim = 0;                    // 0 steady, 1 faulty flicker, 2 rotating beacon, 3 fire, 4 pulsing
    float gain = 1;                                      // modulation for this frame
};

struct Look {  // climate and color grading of an era
    vec3 sunDir{0.4f, 0.8f, 0.3f}, sunCol{5, 5, 5}, zen, hor, gnd; vec4 sky{0.4f, 0, 0, 1};
    vec4 age; vec3 dust{0.4f, 0.3f, 0.2f}; vec4 fog{0.02f, 0.2f, 1, 1}; vec3 fogCol{1, 1, 1};
    vec3 lift{0, 0, 0}, gain{1, 1, 1}; float gamma = 1, satu = 1, expoMin = 0.4f, expoMax = 2, expoKey = 0.2f, amb = 1, vig = 0.45f, bloom = 0.06f, wind = 0.6f;
    float rain = 0; vec3 rainDir{0, -1, 0};  // how hard it rains and which way the drops fall
    vec4 burn{0, 0, 0, -1};  // shadow burned onto a wall that faces -x: center and texture layer (-1: none)
};

struct Particle { vec3 p; float size; vec3 c; float a; float type, rot, stretch, lit; };  // a < 0: additive

struct DynItem { const GpuMesh* mesh; mat4 M; vec4 age; float emis = 1; bool shadow = true; int own = 0; float wet = 0; };  // own: 1 the player's legs, 2 hands and Tin (they don't receive their own shadow); wet: how long those have been out in the rain

struct GIData { int nx, ny, nz; vec3 org, size; std::vector<float> r, g, b; };
GIData bakeGI(const MeshData& mesh, const std::vector<Light>& lights, const Look& look, std::atomic<bool>* cancel = nullptr, const std::atomic<bool>* gentle = nullptr);  // gentle: during play, few threads and low priority

struct EraGpu {  // everything an era needs on the GPU
    GpuMesh mesh; std::vector<Light> lights; Look look;
    GLuint sunTex = 0, cubeTex = 0, rainTex = 0, gi[3] = {0, 0, 0}; std::vector<float> rainPx; vec3 giOrg, giSize; bool shadowDirty = true; std::vector<vec4> moved; int cubes = 0;  // moved: spheres where something moved, to redo only the shadows nearby; rainPx: the rain map read back, for the tests
};

struct Camera { vec3 pos; vec3 dir{0, 0, -1}, up{0, 1, 0}; float fov = 1.2f; };

struct Draw2D {  // 2D batch: the Tin's screen, panels and interface
    struct V { float x, y, u, v, r, g, b, a, t; };
    std::vector<V> v; GLuint vao = 0, vb = 0; size_t cap = 0; float alpha = 1; bool term = false;  // term: terminal type, only on the Chrono-Tin
    void quad(float x0, float y0, float x1, float y1, vec2 u0, vec2 u1, vec3 c, float a, int t);
    void rect(float x0, float y0, float x1, float y1, vec3 c, float a = 1) { quad(x0, y0, x1, y1, {}, {}, c, a, 0); }
    void gradX(float x0, float y0, float x1, float y1, vec3 c, float a0, float a1);  // fades out from left to right
    void image(float x0, float y0, float x1, float y1, int layer, vec2 u0 = {0, 0}, vec2 u1 = {1, 1}, float a = 1) { quad(x0, y0, x1, y1, u0, u1, {1, 1, 1}, a, 100 + layer); }  // drawing from textures.cpp
    void frame(float x0, float y0, float x1, float y1, float w, vec3 c, float a = 1);
    void line(float x0, float y0, float x1, float y1, float w, vec3 c, float a = 1);
    void circle(float x, float y, float r, float w, vec3 c, float a = 1, int seg = 48);
    // Shapes with soft edges, whatever the size: strokes, discs (inner > 0: a ring, from 0 to 1), arcs and filled polygons
    void band(float x0, float y0, float x1, float y1, float w, vec3 c, float a = 1); void disc(float x, float y, float r, vec3 c, float a = 1, float inner = 0);
    void capsule(float x0, float y0, float x1, float y1, float w, vec3 c) { band(x0, y0, x1, y1, w, c); disc(x0, y0, w / 2, c); disc(x1, y1, w / 2, c); }
    void stroke(const std::vector<vec2>& p, float w, vec3 c, float a = 1); void arc(float x, float y, float r, float t0, float t1, float w, vec3 c, float a = 1); void poly(const std::vector<vec2>& p, vec3 c);  // poly: convex or seen whole from its first point
    void tri(vec2 p, vec2 q, vec2 r, vec3 c, float ap = 1, float aq = 1, float ar = 1);
    void dot(float x, float y, float r, vec3 c, float a = 1) { quad(x - r, y - r, x + r, y + r, {-1, -1}, {1, 1}, c, a, 4); }
    float text(float x, float y, float size, const std::string& s, vec3 c, int align = 0, float a = 1, bool disp = false);
    void button(float x, float cy, float s, int icon, vec3 c, float a = 1);  // icons.cpp; called by text()
};

struct FrameFx { float warp = 0, fade = 0, stat = 0, roll = 0, sync = 0, tape = 0, blur = 0, expo = 1; vec3 fadeCol{0, 0, 0}; int filter = 0; float fine = 0; int film = 0; float bright = 1; };  // filter: menu option; bright: exponent over the finished picture, below 1 opens up the dark; fine = 1 turns off what gets in the way of reading

struct Renderer {
    int W = 0, H = 0, OW = 0, OH = 0;  // internal and output resolution
    std::vector<std::pair<const char*, float>> prof; uint64_t profT = 0; bool profOn = false; void mark(const char* n);  // time of each stage, for the "perfil" command
    size_t tris = 0;  // triangles sent to the GPU, for `perfil`
    vec3 storm{0, 0, 0};  // lightning of 1977: flash, drawing, direction
    int roofed = 0;  // 1 the camera is under a roof: the drops close to it would not be seen, so more of them fall farther out; 2 no view of the sky from there: none fall
    float rain = 1;  // turns the rain of the era off (the evening before the accident, in V.A.L.D.I.R.'s memory)
    GLuint lampTex = 0; mat4 lampVP;
    GLuint still = 0; const EraGpu* stillOf = nullptr; void sunMap(EraGpu& e, const std::vector<DynItem>& dyn, bool all);  // sun shadows of what never moves, and the era they belong to
    vec4 bodyA[20], bodyB[20], bodyS; int bodyN = 0; float bodyK = 1;  // capsules of the body (radius in w), the sphere around it, strength of the shadow
    float time = 0; int frame = 0; int activeScreen = -1; bool resetTAA = true; float quality = 1;
    GLuint scr0 = 0, scr1 = 0, peek = 0; static constexpr int S0W = 640, S0H = 480, S1W = 832, S1H = 624, PW = 480, PH = 360;
    bool init(int w, int h, int ow, int oh);
    void resize(int w, int h, int ow, int oh);
    void setTexArray(const std::vector<Canvas>& layers);
    void setTexLayers(const std::vector<std::pair<int, Canvas>>& L);  // replaces some layers after the rest has been uploaded
    void setLite(bool on);  // performance mode: the same picture with fewer samples, and a smaller fog
    bool setQuality(int shadow, bool refl, bool occlusion, int fog, int smooth); void setDetail(int distance, int textures, bool glow);  // 0 to 2, the least to the most
     // shadow and fog from 0 to 2; smooth: 0 no anti-aliasing, 1 FXAA, 2 TAA; returns true if the shadows changed size
    void dropShadows(EraGpu& e);
    void prepareEra(EraGpu& e);                     // creates textures
    void uploadGI(EraGpu& e, const GIData& d);
    void updateShadows(EraGpu& e, const std::vector<DynItem>& dyn);
    void lampShadow(EraGpu& e, const std::vector<DynItem>& dyn, const Light& l);  // the flashlight moves with the player: redone on every frame in which it is on
    void depthOnly(EraGpu& e, const std::vector<DynItem>& dyn, const mat4& vp, vec3 lp, float r, int what = 3);
    void rainMap(EraGpu& e, const std::vector<DynItem>& dyn);  // rain.cpp: what the drops hit first; redone with the shadows
    float openSky(EraGpu& e, vec3 p);  // the same question the shaders ask the rain map, for the tests: 1 = the drops reach p
    void drawRain(EraGpu& e, const Camera& cam, GLuint fbo, int w, int h, GLuint depth, GLuint g1);  // falling drops, splashes and dripping eaves, over a finished picture
    void pace();  // at the end of the frame: at most one frame queued on the GPU
    // Draws the era's scene into a target (0 main, 1 peek).
    void scene(int target, EraGpu& e, const std::vector<DynItem>& dyn, const std::vector<Particle>& parts, const Camera& cam, const std::vector<Light>& extra);
    void finish(const Look& look, const FrameFx& fx, float dt);
    void flush2D(Draw2D& d, GLuint fbo, int w, int h, float vw, float vh, bool clear, bool flip);
    void drawScreen0(Draw2D& d) { flush2D(d, fS0, S0W, S0H, S0W, S0H, true, true); glGenerateTextureMipmap(scr0); }
    void drawScreen1(Draw2D& d) { flush2D(d, fS1, S1W, S1H, S1W, S1H, true, true); glGenerateTextureMipmap(scr1); }
    float viewW() const { return 1080.f * OW / OH; }  // interface in virtual coordinates: 1080 high
    void faceMips() { glGenerateTextureMipmap(texArr); }
    void drawFace(Draw2D& d, int layer);  // paints the idle panel of a device into a texture layer
    void overlay(Draw2D& d) { flush2D(d, outFbo, OW, OH, viewW(), 1080, false, true); }
    bool saveShot(const std::string& path, bool cut = false);  // cut: the empty sky becomes transparent, and glow over it keeps its light
    GLuint outFbo = 0;

  private:
    int sunRes = 4096, cubeRes = 512, fogN = 22, aa = 2, texQ = 2; float fineR = 1e6f; bool ssr = true, ao = true, glow = true; void texFilter();
    struct RT { int w = 0, h = 0; GLuint g0 = 0, g1 = 0, g2 = 0, d = 0, hdr = 0, ao = 0, ao2 = 0, fog = 0; GLuint fG = 0, fH = 0, fA = 0, fA2 = 0, fF = 0; } rt[2];
    void makeRT(RT& r, int w, int h, bool full); void freeRT(RT& r);
    void sceneUniforms(Shader& s, EraGpu& e, const Camera& cam); void bindEra(EraGpu& e);
    void full() { glBindVertexArray(emptyVao); glDrawArrays(GL_TRIANGLES, 0, 3); }
    void drawChunks(const GpuMesh& m, const vec4* planes, vec3 eye, float radius, float fine = 1e6f, int kinds = 7);  // only what is visible, from near to far; fine: how far the small pieces go; kinds: one bit for each CK_
    GLsync fence = nullptr; std::vector<std::pair<float, const Chunk*>> vis; std::vector<GLsizei> mdN; std::vector<const void*> mdO;
    Shader sGeo, sSolid, sLeaf, sShadow, sLight, sAO, sAOB, sFog, sFogA, sGlass, sPart, sRain, sTAA, sFXAA, sDown, sUp, sExpo, sFinal, s2D;
    GLuint emptyVao = 0, noise = 0, texArr = 0, ubo = 0, fShadow = 0, partVao = 0, partVb = 0, monoTex = 0, dispTex = 0, uiTex = 0, fFace = 0, texW = 0, texH = 0, fS0 = 0, fS1 = 0;
    bool lite = false; bool buildMain();  // the shaders that paint the whole screen, in the version for this mode
    EraGpu* wetEra = nullptr; Camera wetCam; void rainUniforms(Shader& s, EraGpu& e);  // the era on screen, when it rains there: the drops go in after the TAA, which would wipe them out
    GLuint fxaa = 0, fFxaa = 0, wetTex = 0, fWet = 0, hist[2] = {0, 0}, fHist[2] = {0, 0}, expo[2] = {0, 0}, fExpo[2] = {0, 0}; int histI = 0;
    std::vector<GLuint> bloom, fBloom; std::vector<std::pair<int, int>> bloomSz;
    mat4 VP, prevVP, invVP; float nearZ = 0.006f;  // 32-bit reversed depth: a plane this close costs no precision, and the hand isn't clipped with a wide field of view
};
