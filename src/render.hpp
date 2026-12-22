// Renderizador: G-buffer, sombras, GI por sondas, névoa volumétrica, TAA, bloom e onda de salto temporal.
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
    GLuint id = 0; std::unordered_map<std::string, GLint> loc;
    bool build(const char* name, const std::string& vs, const std::string& fs);
    GLint at(const char* n);
    void use() { glUseProgram(id); }
    void i(const char* n, int v) { glProgramUniform1i(id, at(n), v); }
    void f(const char* n, float v) { glProgramUniform1f(id, at(n), v); }
    void v2(const char* n, float x, float y) { glProgramUniform2f(id, at(n), x, y); }
    void v3(const char* n, vec3 v) { glProgramUniform3f(id, at(n), v.x, v.y, v.z); }
    void v4(const char* n, vec4 v) { glProgramUniform4f(id, at(n), v.x, v.y, v.z, v.w); }
    void m4(const char* n, const mat4& m) { glProgramUniformMatrix4fv(id, at(n), 1, GL_FALSE, m.m); }
};

struct GpuMesh {
    GLuint vao = 0, vb = 0, ib = 0; int nOpaque = 0, nGlass = 0; AABB box;
    void upload(const MeshData& d);
    void free();
};

struct Light {
    vec3 pos; float radius = 6; vec3 color{1, 1, 1};
    vec3 dir{0, -1, 0}; float cosO = -1, cosI = -1;     // cosO > -1: holofote
    vec3 lo{-1e4f, -1e4f, -1e4f}, hi{1e4f, 1e4f, 1e4f}; // caixa que contém a luz (sala)
    bool shadow = true; int anim = 0;                    // 0 fixa, 1 pisca com defeito, 2 giroflex, 3 fogo, 4 pulsa
    float gain = 1;                                      // modulação do quadro
};

struct Look {  // clima e tratamento de cor de uma época
    vec3 sunDir{0.4f, 0.8f, 0.3f}, sunCol{5, 5, 5}, zen, hor, gnd; vec4 sky{0.4f, 0, 0, 1};
    vec4 age; vec3 dust{0.4f, 0.3f, 0.2f}; vec4 fog{0.02f, 0.2f, 1, 1}; vec3 fogCol{1, 1, 1};
    vec3 lift{0, 0, 0}, gain{1, 1, 1}; float gamma = 1, satu = 1, expoMin = 0.4f, expoMax = 2, expoKey = 0.2f, amb = 1, vig = 0.45f, bloom = 0.06f, wind = 0.6f;
};

struct Particle { vec3 p; float size; vec3 c; float a; float type, rot, stretch, lit; };  // a < 0: aditiva

struct DynItem { const GpuMesh* mesh; mat4 M; vec4 age; float emis = 1; bool shadow = true; };

struct GIData { int nx, ny, nz; vec3 org, size; std::vector<float> r, g, b; };
GIData bakeGI(const MeshData& mesh, const std::vector<Light>& lights, const Look& look, std::atomic<bool>* cancel = nullptr);

struct EraGpu {  // tudo que uma época precisa na GPU
    GpuMesh mesh; std::vector<Light> lights; Look look;
    GLuint sunTex = 0, cubeTex = 0, gi[3] = {0, 0, 0}; vec3 giOrg, giSize; bool shadowDirty = true; int cubes = 0;
};

struct Camera { vec3 pos; vec3 dir{0, 0, -1}, up{0, 1, 0}; float fov = 1.2f; };

struct Draw2D {  // lote 2D: tela da Lata, painéis e interface
    struct V { float x, y, u, v, r, g, b, a, t; };
    std::vector<V> v; GLuint vao = 0, vb = 0; size_t cap = 0; float alpha = 1; bool term = false;  // term: letra de terminal, só na Crono-Lata
    void quad(float x0, float y0, float x1, float y1, vec2 u0, vec2 u1, vec3 c, float a, int t);
    void rect(float x0, float y0, float x1, float y1, vec3 c, float a = 1) { quad(x0, y0, x1, y1, {}, {}, c, a, 0); }
    void gradX(float x0, float y0, float x1, float y1, vec3 c, float a0, float a1);  // some da esquerda para a direita
    void frame(float x0, float y0, float x1, float y1, float w, vec3 c, float a = 1);
    void line(float x0, float y0, float x1, float y1, float w, vec3 c, float a = 1);
    void circle(float x, float y, float r, float w, vec3 c, float a = 1, int seg = 48);
    void dot(float x, float y, float r, vec3 c, float a = 1) { quad(x - r, y - r, x + r, y + r, {-1, -1}, {1, 1}, c, a, 4); }
    float text(float x, float y, float size, const std::string& s, vec3 c, int align = 0, float a = 1, bool disp = false);
};

struct FrameFx { float warp = 0, fade = 0, stat = 0, roll = 0, blur = 0, expo = 1; vec3 fadeCol{0, 0, 0}; };

struct Renderer {
    int W = 0, H = 0, OW = 0, OH = 0;  // resolução interna e de saída
    float time = 0; int frame = 0; int activeScreen = -1; bool resetTAA = true; float quality = 1;
    GLuint scr0 = 0, scr1 = 0, peek = 0; static constexpr int S0W = 640, S0H = 480, S1W = 832, S1H = 624, PW = 480, PH = 360;
    bool init(int w, int h, int ow, int oh);
    void resize(int w, int h, int ow, int oh);
    void setTexArray(const std::vector<Canvas>& layers);
    bool setQuality(int shadow, bool refl, int light);  // 0 a 2; devolve true se as sombras mudaram de tamanho
    void dropShadows(EraGpu& e);
    void prepareEra(EraGpu& e);                     // cria texturas
    void uploadGI(EraGpu& e, const GIData& d);
    void updateShadows(EraGpu& e, const std::vector<DynItem>& dyn);
    // Desenha a cena da época em um alvo (0 principal, 1 alternativo, 2 espiada).
    void scene(int target, EraGpu& e, const std::vector<DynItem>& dyn, const std::vector<Particle>& parts, const Camera& cam, const std::vector<Light>& extra);
    void warp(float radius, vec3 tint, const Camera& cam);  // funde alvo 1 (antes) e 0 (depois)
    void finish(const Look& look, const FrameFx& fx, float dt);
    void flush2D(Draw2D& d, GLuint fbo, int w, int h, float vw, float vh, bool clear, bool flip);
    void drawScreen0(Draw2D& d) { flush2D(d, fS0, S0W, S0H, S0W, S0H, true, true); glGenerateTextureMipmap(scr0); }
    void drawScreen1(Draw2D& d) { flush2D(d, fS1, S1W, S1H, S1W, S1H, true, true); glGenerateTextureMipmap(scr1); }
    float viewW() const { return 1080.f * OW / OH; }  // interface em coordenadas virtuais: 1080 de altura
    void faceMips() { glGenerateTextureMipmap(texArr); }
    void drawFace(Draw2D& d, int layer);  // pinta o painel parado de um aparelho em uma camada das texturas
    void overlay(Draw2D& d) { flush2D(d, outFbo, OW, OH, viewW(), 1080, false, true); }
    bool saveShot(const std::string& path);
    GLuint outFbo = 0;

  private:
    int sunRes = 4096, cubeRes = 512, aoN = 12, fogN = 22; bool ssr = true;
    struct RT { int w = 0, h = 0; GLuint g0 = 0, g1 = 0, g2 = 0, d = 0, hdr = 0, ao = 0, ao2 = 0, fog = 0; GLuint fG = 0, fH = 0, fA = 0, fA2 = 0, fF = 0; } rt[3];
    void makeRT(RT& r, int w, int h, bool full); void freeRT(RT& r);
    void sceneUniforms(Shader& s, EraGpu& e, const Camera& cam); void bindEra(EraGpu& e);
    void full() { glBindVertexArray(emptyVao); glDrawArrays(GL_TRIANGLES, 0, 3); }
    Shader sGeo, sShadow, sLight, sAO, sAOB, sFog, sFogA, sGlass, sPart, sWarp, sTAA, sDown, sUp, sExpo, sFinal, s2D;
    GLuint emptyVao = 0, noise = 0, texArr = 0, ubo = 0, fShadow = 0, partVao = 0, partVb = 0, monoTex = 0, dispTex = 0, uiTex = 0, fFace = 0, texW = 0, texH = 0, fS0 = 0, fS1 = 0;
    GLuint hist[2] = {0, 0}, fHist[2] = {0, 0}, warpTex = 0, fWarp = 0, expo[2] = {0, 0}, fExpo[2] = {0, 0}; int histI = 0; bool warped = false;
    std::vector<GLuint> bloom, fBloom; std::vector<std::pair<int, int>> bloomSz;
    mat4 VP, prevVP, invVP; float nearZ = 0.02f;
};
