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
    void v4n(const char* n, const vec4* v, int k) { glProgramUniform4fv(id, at(n), k, &v->x); }
    void m4(const char* n, const mat4& m) { glProgramUniformMatrix4fv(id, at(n), 1, GL_FALSE, m.m); }
};

struct GpuMesh {
    GLuint vao = 0, vb = 0, ib = 0; int nOpaque = 0, nGlass = 0; AABB box; std::vector<Chunk> chunks;
    void upload(const MeshData& d) { size_t sent = 0; send(d, sent, ~size_t(0)); }
    bool send(const MeshData& d, size_t& sent, size_t budget);  // envia até budget bytes por chamada; true quando acabou
    void stream(const MeshData& d);  // malha que muda a cada quadro, sempre com o mesmo número de vértices
    void free();
    char* map = nullptr; int turn = 0;
};

struct Light {
    bool lamp = false;  // a lanterna: facho próprio e mapa de sombra próprio (Renderer::lampShadow)
    vec3 pos; float radius = 6; vec3 color{1, 1, 1};
    vec3 dir{0, -1, 0}; float cosO = -1, cosI = -1;     // cosO > -1: holofote; abaixo de -1.2: sirene (clareia em volta e gira)
    vec3 lo{-1e4f, -1e4f, -1e4f}, hi{1e4f, 1e4f, 1e4f}; // caixa que contém a luz (sala)
    bool shadow = true; int anim = 0;                    // 0 fixa, 1 pisca com defeito, 2 giroflex, 3 fogo, 4 pulsa
    float gain = 1;                                      // modulação do quadro
};

struct Look {  // clima e tratamento de cor de uma época
    vec3 sunDir{0.4f, 0.8f, 0.3f}, sunCol{5, 5, 5}, zen, hor, gnd; vec4 sky{0.4f, 0, 0, 1};
    vec4 age; vec3 dust{0.4f, 0.3f, 0.2f}; vec4 fog{0.02f, 0.2f, 1, 1}; vec3 fogCol{1, 1, 1};
    vec3 lift{0, 0, 0}, gain{1, 1, 1}; float gamma = 1, satu = 1, expoMin = 0.4f, expoMax = 2, expoKey = 0.2f, amb = 1, vig = 0.45f, bloom = 0.06f, wind = 0.6f;
    vec4 burn{0, 0, 0, -1};  // sombra queimada em uma parede que olha para -x: centro e camada da textura (-1: nenhuma)
};

struct Particle { vec3 p; float size; vec3 c; float a; float type, rot, stretch, lit; };  // a < 0: aditiva

struct DynItem { const GpuMesh* mesh; mat4 M; vec4 age; float emis = 1; bool shadow = true; int own = 0; };  // own: 1 pernas de quem joga, 2 mãos e Lata (não recebem a própria sombra)

struct GIData { int nx, ny, nz; vec3 org, size; std::vector<float> r, g, b; };
GIData bakeGI(const MeshData& mesh, const std::vector<Light>& lights, const Look& look, std::atomic<bool>* cancel = nullptr, const std::atomic<bool>* gentle = nullptr);  // gentle: partida em andamento, poucas threads e prioridade baixa

struct EraGpu {  // tudo que uma época precisa na GPU
    GpuMesh mesh; std::vector<Light> lights; Look look;
    GLuint sunTex = 0, cubeTex = 0, gi[3] = {0, 0, 0}; vec3 giOrg, giSize; bool shadowDirty = true; std::vector<vec4> moved; int cubes = 0;  // moved: esferas onde algo andou, para refazer só as sombras de perto
};

struct Camera { vec3 pos; vec3 dir{0, 0, -1}, up{0, 1, 0}; float fov = 1.2f; };

struct Draw2D {  // lote 2D: tela da Lata, painéis e interface
    struct V { float x, y, u, v, r, g, b, a, t; };
    std::vector<V> v; GLuint vao = 0, vb = 0; size_t cap = 0; float alpha = 1; bool term = false;  // term: letra de terminal, só na Crono-Lata
    void quad(float x0, float y0, float x1, float y1, vec2 u0, vec2 u1, vec3 c, float a, int t);
    void rect(float x0, float y0, float x1, float y1, vec3 c, float a = 1) { quad(x0, y0, x1, y1, {}, {}, c, a, 0); }
    void gradX(float x0, float y0, float x1, float y1, vec3 c, float a0, float a1);  // some da esquerda para a direita
    void image(float x0, float y0, float x1, float y1, int layer, vec2 u0 = {0, 0}, vec2 u1 = {1, 1}, float a = 1) { quad(x0, y0, x1, y1, u0, u1, {1, 1, 1}, a, 100 + layer); }  // desenho de textures.cpp
    void frame(float x0, float y0, float x1, float y1, float w, vec3 c, float a = 1);
    void line(float x0, float y0, float x1, float y1, float w, vec3 c, float a = 1);
    void circle(float x, float y, float r, float w, vec3 c, float a = 1, int seg = 48);
    void dot(float x, float y, float r, vec3 c, float a = 1) { quad(x - r, y - r, x + r, y + r, {-1, -1}, {1, 1}, c, a, 4); }
    float text(float x, float y, float size, const std::string& s, vec3 c, int align = 0, float a = 1, bool disp = false);
    void button(float x, float cy, float s, int icon, vec3 c, float a = 1);  // icons.cpp; quem chama é text()
};

struct FrameFx { float warp = 0, fade = 0, stat = 0, roll = 0, sync = 0, tape = 0, blur = 0, expo = 1; vec3 fadeCol{0, 0, 0}; int filter = 0; float fine = 0; int film = 0; };  // filter: opção do menu; fine = 1 desliga o que atrapalha a leitura

struct Renderer {
    int W = 0, H = 0, OW = 0, OH = 0;  // resolução interna e de saída
    std::vector<std::pair<const char*, float>> prof; uint64_t profT = 0; bool profOn = false; void mark(const char* n);  // tempo de cada etapa, para o comando "perfil"
    vec3 storm{0, 0, 0};  // raio de 1977: clarão, desenho, direção
    GLuint lampTex = 0; mat4 lampVP;
    vec4 bodyA[20], bodyB[20], bodyS; int bodyN = 0; float bodyK = 1;  // cápsulas do corpo (raio em w), esfera que o envolve, força da sombra
    float time = 0; int frame = 0; int activeScreen = -1; bool resetTAA = true; float quality = 1;
    GLuint scr0 = 0, scr1 = 0, peek = 0; static constexpr int S0W = 640, S0H = 480, S1W = 832, S1H = 624, PW = 480, PH = 360;
    bool init(int w, int h, int ow, int oh);
    void resize(int w, int h, int ow, int oh);
    void setTexArray(const std::vector<Canvas>& layers);
    void setTexLayers(const std::vector<std::pair<int, Canvas>>& L);  // troca algumas camadas depois que o resto já subiu
    bool setQuality(int shadow, bool refl, int light);  // 0 a 2; devolve true se as sombras mudaram de tamanho
    void dropShadows(EraGpu& e);
    void prepareEra(EraGpu& e);                     // cria texturas
    void uploadGI(EraGpu& e, const GIData& d);
    void updateShadows(EraGpu& e, const std::vector<DynItem>& dyn);
    void lampShadow(EraGpu& e, const std::vector<DynItem>& dyn, const Light& l);  // a lanterna anda com o jogador: refeito a cada quadro em que está acesa
    void depthOnly(EraGpu& e, const std::vector<DynItem>& dyn, const mat4& vp, vec3 lp, float r);
    void pace();  // no fim do quadro: no máximo um quadro na fila da placa
    // Desenha a cena da época em um alvo (0 principal, 1 espiada).
    void scene(int target, EraGpu& e, const std::vector<DynItem>& dyn, const std::vector<Particle>& parts, const Camera& cam, const std::vector<Light>& extra);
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
    struct RT { int w = 0, h = 0; GLuint g0 = 0, g1 = 0, g2 = 0, d = 0, hdr = 0, ao = 0, ao2 = 0, fog = 0; GLuint fG = 0, fH = 0, fA = 0, fA2 = 0, fF = 0; } rt[2];
    void makeRT(RT& r, int w, int h, bool full); void freeRT(RT& r);
    void sceneUniforms(Shader& s, EraGpu& e, const Camera& cam); void bindEra(EraGpu& e);
    void full() { glBindVertexArray(emptyVao); glDrawArrays(GL_TRIANGLES, 0, 3); }
    void drawChunks(const GpuMesh& m, const vec4* planes, vec3 eye, float radius);  // só o que aparece, do perto para o longe
    GLsync fence = nullptr; std::vector<std::pair<float, const Chunk*>> vis; std::vector<GLsizei> mdN; std::vector<const void*> mdO;
    Shader sGeo, sShadow, sLight, sAO, sAOB, sFog, sFogA, sGlass, sPart, sTAA, sDown, sUp, sExpo, sFinal, s2D;
    GLuint emptyVao = 0, noise = 0, texArr = 0, ubo = 0, fShadow = 0, partVao = 0, partVb = 0, monoTex = 0, dispTex = 0, uiTex = 0, fFace = 0, texW = 0, texH = 0, fS0 = 0, fS1 = 0;
    GLuint hist[2] = {0, 0}, fHist[2] = {0, 0}, expo[2] = {0, 0}, fExpo[2] = {0, 0}; int histI = 0;
    std::vector<GLuint> bloom, fBloom; std::vector<std::pair<int, int>> bloomSz;
    mat4 VP, prevVP, invVP; float nearZ = 0.006f;  // profundidade invertida em 32 bits: perto assim não custa precisão, e a mão não é cortada com campo de visão largo
};
