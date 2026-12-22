// Objetos de cena compostos por primitivas.
#pragma once
#include "mesh.hpp"
#include "textures.hpp"
#include "world.hpp"

inline Mat mk(vec3 c, MatId id, float rough = 0.6f, float metal = 0, float emis = 0, float wear = 1) { return {c, id, rough, metal, emis, wear}; }
namespace pal {
const vec3 cream{.90f, .86f, .74f}, teal{.22f, .49f, .48f}, mint{.66f, .82f, .74f}, red{.72f, .20f, .14f}, mustard{.86f, .62f, .18f}, wood{.50f, .30f, .17f}, darkwood{.32f, .18f, .10f}, steel{.62f, .63f, .62f}, dark{.13f, .13f, .14f}, brass{.80f, .62f, .30f}, concrete{.56f, .54f, .50f}, bone{.82f, .76f, .62f};
}
struct Props : MeshB {
    Rng g{7};
    void mat(vec3 c, MatId id, float rough = 0.6f, float metal = 0, float emis = 0, float wear = 1) { m = mk(c, id, rough, metal, emis, wear); }
    void chrome() { mat({.78f, .78f, .76f}, M_METAL, .22f, 1); }
    void steel() { mat(pal::steel, M_METAL, .42f, 1); }
    void screen(vec3 c, vec3 n, vec3 up, float w, float h, int station, int idle, float emis = 3.2f);
    void reader(vec3 p, float yaw, int station, int idle, bool dead);   // leitor de microfilme; frente = +z antes do giro
    void desk(vec3 p, float yaw, vec3 size, vec3 top, vec3 body);
    void chair(vec3 p, float yaw, vec3 c, bool fallen = false);
    void stool(vec3 p, vec3 c);
    void pendant(vec3 p, float drop, vec3 c, float emis);
    void shelf(vec3 p, float yaw, float w, float h, bool messy, int kind);  // 0 livros, 1 caixas/latas, 2 vidraria
    void crate(vec3 p, float yaw, vec3 s, vec3 c);
    void barrel(vec3 p, vec3 c, bool lying, float yaw = 0);
    void flask(vec3 p, float h, vec3 liquid, int kind, float emis);
    void microscope(vec3 p, float yaw);
    void vine(vec3 p, float L, uint32_t seed);
    void phone(vec3 p, float yaw, vec3 c);
    void openBook(vec3 p, float yaw, float s);
    void deskSet(vec3 p);
    void bench(vec3 p, float yaw, vec3 c);
    void clockWall(vec3 p, vec3 n, int layer);
    void skeleton(const mat4& pose);
    void car(vec3 p, float yaw, vec3 c, bool wreck);
    void tree(vec3 p, float h, float r, uint32_t seed, int leaf, vec3 leafCol, int density, int depth = 4, vec3 barkCol = {.34f, .27f, .20f});
    void bush(vec3 p, float r, int leaf, vec3 c, int n);
    void grass(vec3 p, float h, vec3 c, int layer = T_GRASS);
    void mushroom(vec3 p, float h, vec3 c, float emis);
    void ivyWall(vec3 a, vec3 b, float h, vec3 n, float dens, vec3 c);
    void rubble(vec3 c, vec3 ext, int n, float smin, float smax, vec3 col);
    void rebar(vec3 p, int n, float h);
    void radio(vec3 p, float yaw);
    void lampPost(vec3 p, float emis);
    void pipeRun(const std::vector<vec3>& p, float r, vec3 c);
    void easel(vec3 p, float yaw, int layer);
    void plantPot(vec3 p, float s, int leaf, vec3 c, bool dead);
    void rocketStatue(vec3 p);
    // Superfície de pos(u, v), com normais por diferença. flip inverte o lado de fora.
    template <class F> void skin(int nu, int nv, F f, bool flip) {
        uint32_t b = (uint32_t)v.size(); const float e = .002f;
        for (int i = 0; i <= nu; i++) for (int j = 0; j <= nv; j++) {
            float u = (float)i / nu, w = (float)j / nv; vec3 n = cross(f(std::min(1.f, u + e), w) - f(std::max(0.f, u - e), w), f(u, std::min(1.f, w + e)) - f(u, std::max(0.f, w - e)));
            if (length(n) < 1e-11f) { float uu = clampf(u, .01f, .99f); n = cross(f(uu + e, w) - f(uu - e, w), f(uu, std::min(1.f, w + e)) - f(uu, std::max(0.f, w - e))); } if (length(n) < 1e-11f) n = {0, 1, 0}; n = normalize(n); vert(f(u, w), flip ? n * -1.f : n);
        }
        for (int i = 0; i < nu; i++) for (int j = 0; j < nv; j++) { uint32_t a = b + i * (nv + 1) + j, c = a + nv + 1; if (flip) quadv(a, a + 1, c + 1, c); else quadv(a, c, c + 1, a + 1); }
    }
  private:
    void branch(vec3 p, vec3 d, float len, float r, int depth, Rng& q, int leaf, vec3 lc, int dens, const Mat& bark);
};
