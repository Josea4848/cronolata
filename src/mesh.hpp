// Construtor de malhas procedurais. Todo o cenário nasce daqui: nenhum modelo externo.
#pragma once
#include <functional>
#include <vector>
#include "math.hpp"

enum MatId : uint8_t {
    M_PAINT, M_CONCRETE, M_PAINTMETAL, M_METAL, M_LINO, M_WOOD, M_SOIL, M_LEAF, M_DECAL, M_SCREEN,
    M_GLASS, M_FABRIC, M_TILE, M_BARK, M_ROCK, M_ASPHALT, M_CRYSTAL, M_BRASS, M_GRATE, M_SKIN,
    M_CLOTH, M_HIDE,  // pano e couro de peças que se dobram: a textura segue o uv, e não a posição
    M_GLOVE,  // couro das mãos
    M_BOARD,  // concreto aparente com a marca das tábuas da forma
    M_PLANK  // piso de tábua corrida; M_WOOD é a madeira dos móveis, só com o veio
};
struct Mat { vec3 c{0.8f, 0.8f, 0.8f}; MatId id = M_PAINT; float rough = 0.6f, metal = 0, emis = 0, wear = 1; };

struct Vtx {
    vec3 p, n;
    uint8_t c[4];   // cor + emissão (raiz)
    uint8_t m[4];   // id, rugosidade, metal, desgaste
    vec2 uv;
};
static_assert(sizeof(Vtx) == 40);

struct Chunk { AABB box; uint32_t first, count; };  // pedaço da malha que pode ser descartado inteiro
struct MeshData {
    std::vector<Vtx> v; std::vector<uint32_t> i, glass; std::vector<Chunk> chunks; AABB box;
    void split(float cell);  // agrupa os triângulos por vizinhança; não usa a placa, pode rodar em outra thread
};

struct Sign { vec3 c, n, r, u; int layer; vec2 a, b; };  // desenho plano colado no cenário: centro, frente, meia largura, meia altura, camada e pedaço dela
struct MeshB : MeshData {
    mat4 T; Mat m; std::vector<Sign> signs;
    std::vector<mat4> stack;
    void push(const mat4& t) { stack.push_back(T); T = T * t; }
    void pop() { T = stack.back(); stack.pop_back(); }

    uint32_t vert(vec3 p, vec3 n, vec2 uv = {});
    void tri(uint32_t a, uint32_t b, uint32_t c);
    void quadv(uint32_t a, uint32_t b, uint32_t c, uint32_t d) { tri(a, b, c); tri(a, c, d); }
    // Quatro cantos em sentido anti-horário visto de frente; uv de (u0,v1) a (u1,v0).
    void quad(vec3 a, vec3 b, vec3 c, vec3 d, vec2 uv0 = {0, 0}, vec2 uv1 = {1, 1});
    void box(vec3 center, vec3 size, float bevel = 0.012f);
    void boxLH(vec3 lo, vec3 hi, float bevel = 0.0f) { box((lo + hi) * 0.5f, hi - lo, bevel); }
    void rbox(vec3 center, vec3 size, float r, int seg = 4);   // cantos bem arredondados
    void cyl(vec3 a, vec3 b, float r0, float r1, int seg = 16, bool caps = true);
    void disc(vec3 c, vec3 n, float r, int seg = 24, float r0 = 0);
    void sphere(vec3 c, vec3 r, int seg = 20, float v0 = 0, float v1 = 1);
    void torus(vec3 c, vec3 axis, float R, float r, int seg = 32, int sides = 10, float a0 = 0, float a1 = 2 * PI);
    void lathe(vec3 c, const std::vector<vec2>& prof, int seg = 24, bool smoothN = true);  // (raio, altura)
    void tube(const std::vector<vec3>& p, float r, int seg = 8);
    void limb(const std::vector<vec3>& p, const std::vector<float>& r, int seg = 10, int sub = 3);  // tubo contínuo que afina: tronco, galho, raiz
    void cable(vec3 a, vec3 b, float sag, float r, int n = 12);
    void rock(vec3 c, vec3 r, uint32_t seed, int sub = 2);
    void slab(vec3 c, vec3 size, const mat4& rot, uint32_t seed);     // laje quebrada
    void leafQuad(vec3 c, vec3 n, float size, float roll, int layer, vec3 shadeN);
    void decal(vec3 center, vec3 normal, vec3 up, float w, float h, int layer, vec2 uv0 = {0, 0}, vec2 uv1 = {1, 1});
    void append(const MeshData& o, const mat4& t);
};
