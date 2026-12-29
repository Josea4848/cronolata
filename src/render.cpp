#include "render.hpp"
#include "lang.hpp"
#include <SDL3/SDL.h>
#include <cstring>
#include "shaders.hpp"

bool Shader::build(const char* name, const std::string& vs, const std::string& fs) {
    auto comp1 = [&](GLenum t, const std::string& src) {
        GLuint s = glCreateShader(t); std::string full = std::string(GLSL_HEAD) + (lite ? "const bool LITE=true;\n" : "const bool LITE=false;\n") + src; const char* p = full.c_str(); glShaderSource(s, 1, &p, nullptr); glCompileShader(s);
        GLint ok; glGetShaderiv(s, GL_COMPILE_STATUS, &ok);
        if (!ok) { char log[4096]; glGetShaderInfoLog(s, sizeof log, nullptr, log); SDL_Log("shader %s (%s):\n%s", name, t == GL_VERTEX_SHADER ? "vs" : "fs", log); }
        return s;
    };
    if (id) glDeleteProgram(id), loc.clear();
    GLuint a = comp1(GL_VERTEX_SHADER, vs), b = comp1(GL_FRAGMENT_SHADER, fs); id = glCreateProgram();
    glAttachShader(id, a); glAttachShader(id, b); glLinkProgram(id); glDeleteShader(a); glDeleteShader(b);
    GLint ok; glGetProgramiv(id, GL_LINK_STATUS, &ok);
    if (!ok) { char log[4096]; glGetProgramInfoLog(id, sizeof log, nullptr, log); SDL_Log("link %s:\n%s", name, log); }
    return ok;
}
GLint Shader::at(const char* n) { auto it = loc.find(n); if (it != loc.end()) return it->second; return loc[n] = glGetUniformLocation(id, n); }

bool GpuMesh::send(const MeshData& d, size_t& sent, size_t budget) {
    if (!vao) {
        glCreateVertexArrays(1, &vao); glCreateBuffers(1, &vb); glCreateBuffers(1, &ib);
        glVertexArrayVertexBuffer(vao, 0, vb, 0, sizeof(Vtx)); glVertexArrayElementBuffer(vao, ib);
        auto at = [&](int l, int n, GLenum t, bool nm, size_t off) { glEnableVertexArrayAttrib(vao, l); glVertexArrayAttribFormat(vao, l, n, t, nm, (GLuint)off); glVertexArrayAttribBinding(vao, l, 0); };
        at(0, 3, GL_FLOAT, false, offsetof(Vtx, p)); at(1, 3, GL_FLOAT, false, offsetof(Vtx, n)); at(2, 4, GL_UNSIGNED_BYTE, true, offsetof(Vtx, c)); at(3, 4, GL_UNSIGNED_BYTE, true, offsetof(Vtx, m)); at(4, 2, GL_FLOAT, false, offsetof(Vtx, uv));
    }
    size_t a = d.v.size() * sizeof(Vtx), b = d.i.size() * 4, c = d.glass.size() * 4;
    if (!sent) { glNamedBufferData(vb, a, nullptr, GL_STATIC_DRAW); glNamedBufferData(ib, b + c, nullptr, GL_STATIC_DRAW); nOpaque = (int)d.i.size(); nGlass = (int)d.glass.size(); chunks = d.chunks; box = d.box; if (chunks.empty()) { box = {}; for (auto& q : d.v) box.grow(q.p); if (nOpaque) chunks.push_back({box, 0, (uint32_t)nOpaque}); } }
    auto part = [&](GLuint buf, size_t base, size_t off, size_t n, const void* src) { if (!budget || sent < base || sent >= base + n) return; size_t o = sent - base, k = std::min(n - o, budget); glNamedBufferSubData(buf, off + o, k, (const char*)src + o); sent += k; budget -= k; };
    part(vb, 0, 0, a, d.v.data()); part(ib, a, 0, b, d.i.data()); part(ib, a + b, b, c, d.glass.data()); return sent >= a + b + c;
}
// Planes of the view volume, from the matrix (perspective or orthographic).
static void planesOf(const mat4& M, vec4* p) { for (int k = 0; k < 4; k++) { int r = k / 2; float s = k & 1 ? -1.f : 1.f; p[k] = {M.m[3] + s * M.m[r], M.m[7] + s * M.m[4 + r], M.m[11] + s * M.m[8 + r], M.m[15] + s * M.m[12 + r]}; } p[4] = {M.m[3], M.m[7], M.m[11], M.m[15]}; }
static bool seen(const vec4* p, vec3 c, vec3 h) { for (int k = 0; k < 5; k++) if (p[k].x * c.x + p[k].y * c.y + p[k].z * c.z + p[k].w + std::fabs(p[k].x) * h.x + std::fabs(p[k].y) * h.y + std::fabs(p[k].z) * h.z < 0) return false; return true; }
static float boxDist2(const AABB& b, vec3 p) { vec3 q = vmax(vmax(b.lo - p, p - b.hi), {0, 0, 0}); return dot(q, q); }
void Renderer::drawChunks(const GpuMesh& m, const vec4* pl, vec3 eye, float radius, float fine, int kinds) {
    vis.clear(); for (auto& c : m.chunks) { if (!(kinds >> c.kind & 1)) continue; float d = boxDist2(c.box, eye); if (d <= radius * radius && (!c.fine || d <= fine * fine) && seen(pl, c.box.center(), (c.box.hi - c.box.lo) * .5f + vec3{.2f, .2f, .2f})) vis.push_back({d, &c}); } if (vis.empty()) return;
    std::sort(vis.begin(), vis.end(), [](auto& a, auto& b) { return a.first < b.first; }); mdN.clear(); mdO.clear(); for (auto& v : vis) { tris += v.second->count / 3; mdN.push_back(v.second->count); mdO.push_back((const void*)(size_t)(v.second->first * 4)); } glBindVertexArray(m.vao); glMultiDrawElements(GL_TRIANGLES, mdN.data(), GL_UNSIGNED_INT, mdO.data(), (GLsizei)mdN.size());
}
void Renderer::pace() { GLsync f = glFenceSync(GL_SYNC_GPU_COMMANDS_COMPLETE, 0); if (fence) { glClientWaitSync(fence, GL_SYNC_FLUSH_COMMANDS_BIT, 100000000); glDeleteSync(fence); } fence = f; }
// Four copies in mapped memory, in rotation: the GPU reads one while the new frame is written to another (at most two frames are queued, see Renderer::pace).
void GpuMesh::stream(const MeshData& d) {
    const GLsizeiptr n = (GLsizeiptr)(d.v.size() * sizeof(Vtx)); if (!vao) { upload(d); glDeleteBuffers(1, &vb); glCreateBuffers(1, &vb); const GLbitfield f = GL_MAP_WRITE_BIT | GL_MAP_PERSISTENT_BIT | GL_MAP_COHERENT_BIT; glNamedBufferStorage(vb, n * 4, nullptr, f); map = (char*)glMapNamedBufferRange(vb, 0, n * 4, f); }
    turn = (turn + 1) % 4; if (map) std::memcpy(map + n * turn, d.v.data(), (size_t)n); glVertexArrayVertexBuffer(vao, 0, vb, n * turn, sizeof(Vtx));
}
void GpuMesh::free() { if (vao) { glDeleteVertexArrays(1, &vao); glDeleteBuffers(1, &vb); glDeleteBuffers(1, &ib); vao = 0; } }

static GLuint tex2D(int w, int h, GLenum fmt, bool linear = true, int mips = 1) {
    GLuint t; glCreateTextures(GL_TEXTURE_2D, 1, &t); glTextureStorage2D(t, mips, fmt, w, h);
    glTextureParameteri(t, GL_TEXTURE_MIN_FILTER, mips > 1 ? GL_LINEAR_MIPMAP_LINEAR : linear ? GL_LINEAR : GL_NEAREST); glTextureParameteri(t, GL_TEXTURE_MAG_FILTER, linear ? GL_LINEAR : GL_NEAREST);
    glTextureParameteri(t, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE); glTextureParameteri(t, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE); return t;
}
static GLuint fboOf(std::initializer_list<GLuint> cols, GLuint depth = 0) {
    GLuint f; glCreateFramebuffers(1, &f); GLenum bufs[8]; int n = 0;
    for (GLuint c : cols) { glNamedFramebufferTexture(f, GL_COLOR_ATTACHMENT0 + n, c, 0); bufs[n] = GL_COLOR_ATTACHMENT0 + n; n++; }
    if (depth) glNamedFramebufferTexture(f, GL_DEPTH_ATTACHMENT, depth, 0);
    if (n) glNamedFramebufferDrawBuffers(f, n, bufs); else glNamedFramebufferDrawBuffer(f, GL_NONE);
    return f;
}

// Repeatable 3D noise: r = wide fbm, g = fine fbm, b = cells (Worley), a = value.
static GLuint makeNoise() {
    const int N = 96; std::vector<unsigned char> px(N * N * N * 4);
    auto h3 = [](int x, int y, int z, int per, int s) { x = ((x % per) + per) % per; y = ((y % per) + per) % per; z = ((z % per) + per) % per; uint32_t h = x * 374761393u + y * 668265263u + z * 2147483647u + s * 1274126177u; h = (h ^ (h >> 13)) * 1274126177u; h ^= h >> 16; return (h & 0xFFFF) / 65535.f; };
    auto vn = [&](float x, float y, float z, int per, int s) {
        int ix = (int)std::floor(x), iy = (int)std::floor(y), iz = (int)std::floor(z); float fx = x - ix, fy = y - iy, fz = z - iz; auto q = [](float t) { return t * t * t * (t * (t * 6 - 15) + 10); }; fx = q(fx); fy = q(fy); fz = q(fz); float r = 0;
        for (int k = 0; k < 8; k++) r += h3(ix + (k & 1), iy + (k >> 1 & 1), iz + (k >> 2), per, s) * ((k & 1) ? fx : 1 - fx) * ((k >> 1 & 1) ? fy : 1 - fy) * ((k >> 2) ? fz : 1 - fz); return r; };
    auto slice = [&](int z0, int z1) {
        for (int z = z0; z < z1; z++) for (int y = 0; y < N; y++) for (int x = 0; x < N; x++) {
            float X = (float)x / N, Y = (float)y / N, Z = (float)z / N; auto fbm = [&](int f, int oct, int s) { float a = 0.5f, r = 0, t = 0; for (int o = 0; o < oct; o++) { r += a * vn(X * f, Y * f, Z * f, f, s + o); t += a; a *= 0.55f; f *= 2; } return r / t; };
            float w = 9; { int f = 6; float px_ = X * f, py = Y * f, pz = Z * f; int ix = (int)px_, iy = (int)py, iz = (int)pz; float d1 = 9, d2 = 9;
                for (int a = -1; a <= 1; a++) for (int b = -1; b <= 1; b++) for (int c = -1; c <= 1; c++) { float qx = ix + a + h3(ix + a, iy + b, iz + c, f, 71) - px_, qy = iy + b + h3(ix + a, iy + b, iz + c, f, 72) - py, qz = iz + c + h3(ix + a, iy + b, iz + c, f, 73) - pz; float d = std::sqrt(qx * qx + qy * qy + qz * qz); if (d < d1) { d2 = d1; d1 = d; } else if (d < d2) d2 = d; }
                w = 1 - sat((d2 - d1) * 1.6f); }
            unsigned char* p = &px[(size_t)((z * N + y) * N + x) * 4]; auto ct = [](float v, float k) { return (unsigned char)(sat((v - 0.5f) * k + 0.5f) * 255); };
            p[0] = ct(fbm(4, 4, 1), 1.9f); p[1] = ct(fbm(12, 3, 21), 1.8f); p[2] = (unsigned char)(w * 255); p[3] = (unsigned char)(h3(x, y, z, N, 99) * 255);
        } };
    std::vector<std::thread> th; int n = std::max(2u, std::thread::hardware_concurrency()); for (int k = 0; k < n; k++) th.emplace_back(slice, N * k / n, N * (k + 1) / n); for (auto& t : th) t.join();
    GLuint t; glCreateTextures(GL_TEXTURE_3D, 1, &t); glTextureStorage3D(t, 6, GL_RGBA8, N, N, N); glTextureSubImage3D(t, 0, 0, 0, 0, N, N, N, GL_RGBA, GL_UNSIGNED_BYTE, px.data()); glGenerateTextureMipmap(t);
    glTextureParameteri(t, GL_TEXTURE_MIN_FILTER, GL_LINEAR_MIPMAP_LINEAR); glTextureParameteri(t, GL_TEXTURE_MAG_FILTER, GL_LINEAR); return t;
}

static void APIENTRY dbg(GLenum, GLenum type, GLuint, GLenum sev, GLsizei, const GLchar* msg, const void*) { if (type == GL_DEBUG_TYPE_ERROR || sev == GL_DEBUG_SEVERITY_HIGH) SDL_Log("GL: %s", msg); }

static const int LAYERS_GI = 9;
bool Renderer::buildMain() {
    const std::string F = VS_FULL, G = GLSL_LIGHT, S = GLSL_SKY; Shader::lite = lite; const auto geo = [&](Shader& s, const char* n, int kind) { return s.build(n, VS_GEO, std::string(kind < 0 ? "" : "layout(early_fragment_tests) in;\n") + "const int KIND=" + std::to_string(kind) + ";\n" + GLSL_RAIN + FS_GEO); };
    bool ok = geo(sGeo, "geo", -1); ok &= geo(sSolid, "geo-solido", CK_SOLID); ok &= geo(sLeaf, "geo-folha", CK_LEAF); ok &= sLight.build("luz", F, S + G + GLSL_RAIN + FS_LIGHT); ok &= sFog.build("nevoa", F, S + G + FS_FOG);
    ok &= sGlass.build("vidro", VS_GEO, S + G + GLSL_RAIN + FS_GLASS); ok &= sDown.build("down", F, FS_DOWN); ok &= sFinal.build("final", F, FS_FINAL); return ok;
}
void Renderer::setLite(bool on) { if (lite == on) return; lite = on; resetTAA = true; if (sGeo.id) buildMain(), resize(W, H, OW, OH); }
bool Renderer::init(int w, int h, int ow, int oh) {
    glEnable(GL_DEBUG_OUTPUT); glDebugMessageCallback(dbg, nullptr);
    glClipControl(GL_LOWER_LEFT, GL_ZERO_TO_ONE); glEnable(0x884F /*GL_TEXTURE_CUBE_MAP_SEAMLESS*/); glPixelStorei(GL_UNPACK_ALIGNMENT, 1); glPixelStorei(GL_PACK_ALIGNMENT, 1);
    std::string F = VS_FULL, G = GLSL_LIGHT, S = GLSL_SKY; bool ok = buildMain(); ok &= sShadow.build("sombra", VS_GEO, FS_SHADOW);
    ok &= sAO.build("ao", F, FS_AO); ok &= sAOB.build("aoblur", F, FS_AOBLUR); ok &= sFogA.build("nevoa2", F, FS_FOGAPPLY);
    ok &= sRain.build("chuva", S + G + GLSL_RAIN + VS_RAIN, FS_RAIN); ok &= sPart.build("particula", S + G + VS_PART, S + FS_PART); ok &= sTAA.build("taa", F, FS_TAA); ok &= sFXAA.build("fxaa", F, FS_FXAA);
    ok &= sUp.build("up", F, FS_UP); ok &= sExpo.build("expo", F, FS_EXPO); ok &= s2D.build("2d", VS_2D, FS_2D);
    if (!ok) return false;
    glCreateVertexArrays(1, &emptyVao); noise = makeNoise(); glCreateBuffers(1, &ubo); glNamedBufferData(ubo, 24 * 80 + 16, nullptr, GL_DYNAMIC_DRAW); glCreateFramebuffers(1, &fShadow); glNamedFramebufferDrawBuffer(fShadow, GL_NONE);
    glCreateVertexArrays(1, &partVao); glCreateBuffers(1, &partVb); glVertexArrayVertexBuffer(partVao, 0, partVb, 0, 48); glVertexArrayBindingDivisor(partVao, 0, 1); for (int k = 0; k < 3; k++) { glEnableVertexArrayAttrib(partVao, k); glVertexArrayAttribFormat(partVao, k, 4, GL_FLOAT, false, k * 16); glVertexArrayAttribBinding(partVao, k, 0); }
    auto fontTex = [](const Font& f) { GLuint t = tex2D(f.w, f.h, GL_R8); glTextureSubImage2D(t, 0, 0, 0, f.w, f.h, GL_RED, GL_UNSIGNED_BYTE, f.data); return t; }; monoTex = fontTex(fontMono()); dispTex = fontTex(fontDisp()); uiTex = fontTex(fontUi());
    scr0 = tex2D(S0W, S0H, GL_RGBA16F, true, 6); fS0 = fboOf({scr0}); scr1 = tex2D(S1W, S1H, GL_RGBA16F, true, 6); fS1 = fboOf({scr1}); for (int k = 0; k < 2; k++) { expo[k] = tex2D(1, 1, GL_R32F, false); fExpo[k] = fboOf({expo[k]}); float z[4] = {0, 0, 0, 0}; glClearNamedFramebufferfv(fExpo[k], GL_COLOR, 0, z); }
    makeRT(rt[1], PW, PH, false); peek = rt[1].hdr; resize(w, h, ow, oh); return true;
}
void Renderer::freeRT(RT& r) { for (GLuint* t : {&r.g0, &r.g1, &r.g2, &r.d, &r.hdr, &r.ao, &r.ao2, &r.fog}) if (*t) { glDeleteTextures(1, t); *t = 0; } for (GLuint* t : {&r.fG, &r.fH, &r.fA, &r.fA2, &r.fF}) if (*t) { glDeleteFramebuffers(1, t); *t = 0; } }
void Renderer::makeRT(RT& r, int w, int h, bool fullq) {
    freeRT(r); r.w = w; r.h = h; r.g0 = tex2D(w, h, GL_RGBA8, false); r.g1 = tex2D(w, h, GL_RGBA16F, false); r.g2 = tex2D(w, h, GL_R11F_G11F_B10F, false); r.d = tex2D(w, h, GL_DEPTH_COMPONENT32F, false); r.hdr = tex2D(w, h, GL_RGBA16F);
    r.fG = fboOf({r.g0, r.g1, r.g2}, r.d); r.fH = fboOf({r.hdr}, r.d); r.ao = tex2D((w + 1) / 2, (h + 1) / 2, GL_R8); r.ao2 = tex2D(w, h, GL_R8); r.fA = fboOf({r.ao}); r.fA2 = fboOf({r.ao2}); float one[4] = {1, 1, 1, 1}; glClearNamedFramebufferfv(r.fA2, GL_COLOR, 0, one);
    if (fullq) { const int q = lite ? 4 : 2; r.fog = tex2D((w + q - 1) / q, (h + q - 1) / q, GL_RGBA16F); r.fF = fboOf({r.fog}); }
}
void Renderer::resize(int w, int h, int ow, int oh) {
    W = w; H = h; OW = ow; OH = oh; makeRT(rt[0], w, h, true); resetTAA = true; if (fxaa) { glDeleteTextures(1, &fxaa); glDeleteFramebuffers(1, &fFxaa); fxaa = fFxaa = 0; } if (wetTex) { glDeleteTextures(1, &wetTex); glDeleteFramebuffers(1, &fWet); wetTex = fWet = 0; }
    for (int k = 0; k < 2; k++) { if (hist[k]) { glDeleteTextures(1, &hist[k]); glDeleteFramebuffers(1, &fHist[k]); } hist[k] = tex2D(w, h, GL_RGBA16F); fHist[k] = fboOf({hist[k]}); }
    for (auto t : bloom) glDeleteTextures(1, &t); for (auto t : fBloom) glDeleteFramebuffers(1, &t); bloom.clear(); fBloom.clear(); bloomSz.clear();
    for (int k = 0; k < 7; k++) { w = std::max(4, w / 2); h = std::max(4, h / 2); GLuint t = tex2D(w, h, GL_R11F_G11F_B10F); bloom.push_back(t); fBloom.push_back(fboOf({t})); bloomSz.push_back({w, h}); }
}
void Renderer::setTexArray(const std::vector<Canvas>& L) {
    int w = texW = L[0].w, h = texH = L[0].h; if (texArr) glDeleteTextures(1, &texArr); glCreateTextures(GL_TEXTURE_2D_ARRAY, 1, &texArr); glTextureStorage3D(texArr, 9, GL_RGBA8, w, h, (int)L.size());
    for (size_t k = 0; k < L.size(); k++) glTextureSubImage3D(texArr, 0, 0, 0, (int)k, w, h, 1, GL_RGBA, GL_UNSIGNED_BYTE, L[k].px.data());
    glGenerateTextureMipmap(texArr); glTextureParameteri(texArr, GL_TEXTURE_MIN_FILTER, GL_LINEAR_MIPMAP_LINEAR); glTextureParameteri(texArr, GL_TEXTURE_MAG_FILTER, GL_LINEAR); glTextureParameteri(texArr, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE); glTextureParameteri(texArr, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE); texFilter();
}
// Fewer samples across a slanted surface, and smaller copies from afar. Up close nothing changes: papers must stay readable.
void Renderer::texFilter() { if (!texArr) return; static const float AN[3] = {1, 2, 8}, BIAS[3] = {1, .5f, 0}; glTextureParameterf(texArr, 0x84FE /*GL_TEXTURE_MAX_ANISOTROPY*/, AN[texQ]); glTextureParameterf(texArr, GL_TEXTURE_LOD_BIAS, BIAS[texQ]); }
void Renderer::setDetail(int dist, int tex, bool gl) { static const float R[3] = {7, 15, 1e6f}; fineR = R[dist]; glow = gl; if (texQ != tex) { texQ = tex; texFilter(); } }
void Renderer::setTexLayers(const std::vector<std::pair<int, Canvas>>& L) { for (auto& q : L) glTextureSubImage3D(texArr, 0, 0, 0, q.first, q.second.w, q.second.h, 1, GL_RGBA, GL_UNSIGNED_BYTE, q.second.px.data()); glGenerateTextureMipmap(texArr); }
bool Renderer::setQuality(int sh, bool refl, bool occ, int li, int smooth) { static const int SU[3] = {1024, 2048, 4096}, CU[3] = {128, 256, 512}, FN[3] = {8, 14, 22}; ssr = refl; ao = occ; fogN = FN[li]; if (aa != smooth) aa = smooth, resetTAA = true; bool ch = sunRes != SU[sh]; if (ch && still) glDeleteTextures(1, &still), still = 0, stillOf = nullptr; sunRes = SU[sh]; cubeRes = CU[sh]; return ch; }
void Renderer::dropShadows(EraGpu& e) { if (stillOf == &e) stillOf = nullptr; if (e.sunTex) glDeleteTextures(1, &e.sunTex); if (e.cubeTex) glDeleteTextures(1, &e.cubeTex); if (e.rainTex) glDeleteTextures(1, &e.rainTex); e.sunTex = e.cubeTex = e.rainTex = 0; e.cubes = 0; }
void Renderer::prepareEra(EraGpu& e) {
    if (!e.sunTex) {
        e.sunTex = tex2D(sunRes, sunRes, GL_DEPTH_COMPONENT32F); glTextureParameteri(e.sunTex, GL_TEXTURE_COMPARE_MODE, GL_COMPARE_REF_TO_TEXTURE); glTextureParameteri(e.sunTex, GL_TEXTURE_COMPARE_FUNC, GL_LEQUAL);
        float b[4] = {1, 1, 1, 1}; glTextureParameteri(e.sunTex, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_BORDER); glTextureParameteri(e.sunTex, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_BORDER); glTextureParameterfv(e.sunTex, GL_TEXTURE_BORDER_COLOR, b);
    }
    int n = 0; for (auto& l : e.lights) n += l.shadow; n = std::max(n, 1);
    if (n > e.cubes) { if (e.cubeTex) glDeleteTextures(1, &e.cubeTex); e.cubes = n; glCreateTextures(GL_TEXTURE_CUBE_MAP_ARRAY, 1, &e.cubeTex); glTextureStorage3D(e.cubeTex, 1, GL_DEPTH_COMPONENT16, cubeRes, cubeRes, n * 6);
        glTextureParameteri(e.cubeTex, GL_TEXTURE_MIN_FILTER, GL_LINEAR); glTextureParameteri(e.cubeTex, GL_TEXTURE_MAG_FILTER, GL_LINEAR); glTextureParameteri(e.cubeTex, GL_TEXTURE_COMPARE_MODE, GL_COMPARE_REF_TO_TEXTURE); glTextureParameteri(e.cubeTex, GL_TEXTURE_COMPARE_FUNC, GL_LEQUAL); }
    e.shadowDirty = true;
}
void Renderer::uploadGI(EraGpu& e, const GIData& d) {
    const std::vector<float>* c[3] = {&d.r, &d.g, &d.b}; e.giOrg = d.org; e.giSize = d.size;
    for (int k = 0; k < 3; k++) { if (!e.gi[k]) { glCreateTextures(GL_TEXTURE_3D, 1, &e.gi[k]); glTextureStorage3D(e.gi[k], 1, GL_RGBA16F, d.nx, d.ny, d.nz); for (GLenum p : {GL_TEXTURE_WRAP_S, GL_TEXTURE_WRAP_T, GL_TEXTURE_WRAP_R}) glTextureParameteri(e.gi[k], p, GL_CLAMP_TO_EDGE); glTextureParameteri(e.gi[k], GL_TEXTURE_MIN_FILTER, GL_LINEAR); glTextureParameteri(e.gi[k], GL_TEXTURE_MAG_FILTER, GL_LINEAR); }
        glTextureSubImage3D(e.gi[k], 0, 0, 0, 0, d.nx, d.ny, d.nz, GL_RGBA, GL_FLOAT, c[k]->data()); }
}
static mat4 sunMatrix(const Look& k) { vec3 c{0, 2, 4}; return ortho01(72, 72, 1, 140) * lookDir(c + k.sunDir * 70, -k.sunDir, std::fabs(k.sunDir.y) > 0.95f ? vec3{0, 0, 1} : vec3{0, 1, 0}); }

void Renderer::mark(const char* n) { if (!profOn) return; glFinish(); uint64_t t = SDL_GetTicksNS(); float ms = (t - profT) / 1e6f; profT = t; if (!n) return; for (auto& p : prof) if (p.first == n) { p.second += ms; return; } prof.push_back({n, ms}); }
void Renderer::depthOnly(EraGpu& e, const std::vector<DynItem>& dyn, const mat4& vp, vec3 lp, float r, int what) {  // what: 1 the scenery, 2 what moves, 3 both
    sShadow.m4("uVP", vp); sShadow.m4("uM", mat4()); vec4 pl[5]; planesOf(vp, pl); if (what & 1) drawChunks(e.mesh, pl, lp, r); if (!(what & 2)) return;
    for (auto& d : dyn) { if (!d.shadow) continue; vec3 c = xpoint(d.M, d.mesh->box.center()); float dr = length(d.mesh->box.hi - d.mesh->box.lo); if (length(c - lp) > r + dr || !seen(pl, c, {dr * .5f, dr * .5f, dr * .5f})) continue; sShadow.m4("uM", d.M); glBindVertexArray(d.mesh->vao); glDrawElements(GL_TRIANGLES, d.mesh->nOpaque, GL_UNSIGNED_INT, nullptr); }
}
void Renderer::lampShadow(EraGpu& e, const std::vector<DynItem>& dyn, const Light& l) {
    const int N = 1024; if (!lampTex) { lampTex = tex2D(N, N, GL_DEPTH_COMPONENT24); glTextureParameteri(lampTex, GL_TEXTURE_COMPARE_MODE, GL_COMPARE_REF_TO_TEXTURE); glTextureParameteri(lampTex, GL_TEXTURE_COMPARE_FUNC, GL_LEQUAL); }
    lampVP = persp01(rad(70), 1, .08f, l.radius) * lookDir(l.pos, l.dir, std::fabs(l.dir.y) < .95f ? vec3{0, 1, 0} : vec3{1, 0, 0}); sShadow.use(); glBindTextureUnit(1, texArr); sShadow.i("uTex", 1); sShadow.f("uTime", 0); sShadow.f("uWind", 0);
    glEnable(GL_DEPTH_TEST); glDepthFunc(GL_LESS); glDepthMask(GL_TRUE); glClearDepth(1); glBindFramebuffer(GL_FRAMEBUFFER, fShadow); glNamedFramebufferTexture(fShadow, GL_DEPTH_ATTACHMENT, lampTex, 0); glViewport(0, 0, N, N); glClear(GL_DEPTH_BUFFER_BIT);
    glEnable(GL_POLYGON_OFFSET_FILL); glPolygonOffset(1.5f, 2); depthOnly(e, dyn, lampVP, l.pos, l.radius); glDisable(GL_POLYGON_OFFSET_FILL);
}
// The sun map holds the whole valley: drawing it again at every frame of a door that opens, or of a car that arrives, would cost as much as the picture. So what never moves is drawn once, apart, and the rest goes over a copy of it.
void Renderer::sunMap(EraGpu& e, const std::vector<DynItem>& dyn, bool all) {
    const mat4 VP = sunMatrix(e.look); const auto into = [&](GLuint t) { glNamedFramebufferTexture(fShadow, GL_DEPTH_ATTACHMENT, t, 0); }; glViewport(0, 0, sunRes, sunRes); glEnable(GL_POLYGON_OFFSET_FILL); glPolygonOffset(1.5f, 2);
    if (all) { if (stillOf == &e) stillOf = nullptr; into(e.sunTex); glClear(GL_DEPTH_BUFFER_BIT); depthOnly(e, dyn, VP, {0, 0, 0}, 1e5f); }
    else { if (stillOf != &e) { if (!still) still = tex2D(sunRes, sunRes, GL_DEPTH_COMPONENT32F); into(still); glClear(GL_DEPTH_BUFFER_BIT); depthOnly(e, dyn, VP, {0, 0, 0}, 1e5f, 1); stillOf = &e; } glCopyImageSubData(still, GL_TEXTURE_2D, 0, 0, 0, 0, e.sunTex, GL_TEXTURE_2D, 0, 0, 0, 0, sunRes, sunRes, 1); into(e.sunTex); depthOnly(e, dyn, VP, {0, 0, 0}, 1e5f, 2); }
    glDisable(GL_POLYGON_OFFSET_FILL);
}
void Renderer::updateShadows(EraGpu& e, const std::vector<DynItem>& dyn) {
    if (!e.shadowDirty && e.moved.empty()) return;
    bool all = e.shadowDirty; std::vector<vec4> mv; mv.swap(e.moved); e.shadowDirty = false; sShadow.use(); glBindTextureUnit(1, texArr); sShadow.i("uTex", 1); sShadow.f("uTime", 0); sShadow.f("uWind", 0); sShadow.i("uBare", 0); glEnable(GL_DEPTH_TEST); glDepthFunc(GL_LESS); glDepthMask(GL_TRUE); glClearDepth(1);
    auto drawAll = [&](const mat4& vp, vec3 lp, float r) { depthOnly(e, dyn, vp, lp, r); };
    glBindFramebuffer(GL_FRAMEBUFFER, fShadow);
    if (dot(e.look.sunCol, vec3{1, 1, 1}) > 0) sunMap(e, dyn, all);
    if (all && e.look.rain > 0) rainMap(e, dyn);
    static const vec3 D[6] = {{1, 0, 0}, {-1, 0, 0}, {0, 1, 0}, {0, -1, 0}, {0, 0, 1}, {0, 0, -1}}, U[6] = {{0, -1, 0}, {0, -1, 0}, {0, 0, 1}, {0, 0, -1}, {0, -1, 0}, {0, -1, 0}}; int idx = 0; glViewport(0, 0, cubeRes, cubeRes);
    for (auto& l : e.lights) { if (!l.shadow) continue; bool hit = all; for (auto& q : mv) hit |= length(vec3{q.x, q.y, q.z} - l.pos) < q.w + l.radius; if (!hit) { idx++; continue; } mat4 P = persp01(PI / 2, 1, 0.04f, l.radius); for (int f = 0; f < 6; f++) { glNamedFramebufferTextureLayer(fShadow, GL_DEPTH_ATTACHMENT, e.cubeTex, 0, idx * 6 + f); glClear(GL_DEPTH_BUFFER_BIT); drawAll(P * lookDir(l.pos, D[f], U[f]), l.pos, l.radius); } idx++; }
}
void Renderer::bindEra(EraGpu& e) { if (lampTex) glBindTextureUnit(0, lampTex); glBindTextureUnit(8, noise); glBindTextureUnit(9, e.sunTex); glBindTextureUnit(10, e.cubeTex); for (int k = 0; k < 3; k++) glBindTextureUnit(11 + k, e.gi[k]); glBindBufferBase(GL_UNIFORM_BUFFER, 0, ubo); }
void Renderer::sceneUniforms(Shader& s, EraGpu& e, const Camera& cam) {
    const Look& k = e.look; s.i("uNoise", 8); s.i("uSunSh", 9); s.i("uLampSh", 0); s.m4("uLampVP", lampVP); s.i("uCubeSh", 10); s.i("uGIr", 11); s.i("uGIg", 12); s.i("uGIb", 13); s.v3("uGIo", e.giOrg); s.v3("uGIs", e.giSize); s.v3("uSunDir", k.sunDir); s.v3("uSunCol", k.sunCol + vec3{1.0f, .95f, 1.35f} * (storm.x * 1.7f)); s.v3("uStorm", storm); s.v3("uZen", k.zen); s.v3("uHor", k.hor); s.v3("uGnd", k.gnd); s.v4("uSkyP", k.sky); s.f("uTime", time);
    s.m4("uSunVP", sunMatrix(k)); s.v3("uCam", cam.pos); s.f("uFrame", (float)(frame % 512)); s.f("uAmb", k.amb); s.f("uNear", nearZ); s.m4("uVP", VP); s.m4("uInvVP", invVP); s.m4("uPrevVP", prevVP);
}
void Renderer::scene(int target, EraGpu& e, const std::vector<DynItem>& dyn, const std::vector<Particle>& parts, const Camera& cam, const std::vector<Light>& extra) {
    RT& r = rt[target]; bool main = target == 0; const Look& k = e.look;
    auto hal = [](int i, int b) { float f = 1, x = 0; while (i) { f /= b; x += f * (i % b); i /= b; } return x; };
    mat4 P = perspRevInf(cam.fov, (float)r.w / r.h, nearZ), V = lookDir(cam.pos, cam.dir, cam.up); mat4 VP0 = P * V;
    if (main && aa == 2) { int j = frame % 8 + 1; P.m[8] += (hal(j, 2) - 0.5f) * 2 / r.w; P.m[9] += (hal(j, 3) - 0.5f) * 2 / r.h; } VP = P * V; invVP = inverse(VP); (void)VP0;
    struct GL_ { vec4 pr, col, dir, lo, hi; }; struct { GL_ L[24]; vec4 cnt; } u{}; int n = 0, si = 0;
    vec4 pl[5]; planesOf(VP, pl); auto add = [&](const Light& l, bool sh, float mine = 0) { int idx = sh && l.shadow ? si++ : -1; vec3 lo = vmax(l.pos - vec3{l.radius, l.radius, l.radius}, l.lo), hi = vmin(l.pos + vec3{l.radius, l.radius, l.radius}, l.hi); if (n >= 24 || l.gain <= 0.001f || !seen(pl, (lo + hi) * .5f, (hi - lo) * .5f)) return; vec3 c = l.color * l.gain; u.L[n++] = {{l.pos.x, l.pos.y, l.pos.z, l.radius}, {c.x, c.y, c.z, l.lamp ? 2.f : mine}, {l.dir.x, l.dir.y, l.dir.z, l.cosO}, {l.lo.x, l.lo.y, l.lo.z, (float)idx}, {l.hi.x, l.hi.y, l.hi.z, l.cosI}}; };
    // Only the five lights that light the body the most cast its shadow: the others would change nothing visible.
    std::vector<std::pair<float, const Light*>> top; if (main && bodyN) { vec3 b{bodyS.x, bodyS.y, bodyS.z}; for (auto& l : e.lights) { float D = length(l.pos - b), w = std::max(0.f, 1 - std::pow(D / (l.radius + 2), 4.f)); float g = dot(l.color, vec3{.3f, .5f, .2f}) * l.gain * w * w / (D * D + .3f); if (g > .01f) top.push_back({g, &l}); } std::sort(top.begin(), top.end(), [](auto& x, auto& y) { return x.first > y.first; }); if (top.size() > 5) top.resize(5); while (!top.empty() && top.back().first < top[0].first * .06f) top.pop_back(); }
    for (auto& l : e.lights) { bool in = false; for (auto& t : top) in |= t.second == &l; add(l, true, in ? 0.f : 1.f); } for (auto& l : extra) add(l, false, 1); u.cnt.x = (float)n; glNamedBufferSubData(ubo, 0, sizeof u, &u);
    bindEra(e); glBindTextureUnit(1, texArr); glBindTextureUnit(2, scr0); glBindTextureUnit(3, scr1);
    // Geometry
    glBindFramebuffer(GL_FRAMEBUFFER, r.fG); glViewport(0, 0, r.w, r.h); glEnable(GL_DEPTH_TEST); glDepthMask(GL_TRUE); glDepthFunc(GL_GREATER); glClearDepth(0); glClear(GL_DEPTH_BUFFER_BIT); glDisable(GL_BLEND);
    const auto start = [&](Shader& g) { g.use(); g.i("uNoise", 8); g.i("uTex", 1); g.i("uScr0", 2); g.i("uScr1", 3); g.m4("uVP", VP); g.f("uTime", time); g.v3("uDust", k.dust); g.i("uActive", activeScreen); g.f("uWind", k.wind); g.v4("uBurn", k.burn); rainUniforms(g, e); };
    const auto still = [&](Shader& g) { g.f("uOwn", 0); g.f("uWet", 0); g.m4("uM", mat4()); g.v4("uAge", k.age); g.f("uEmis", 1); g.f("uLocal", 0); };
    Shader& g = sGeo; start(g);
    auto draw = [&](const GpuMesh& m, const mat4& M, vec4 age, float em, float local, int own, float wet) { g.f("uOwn", (float)own); g.f("uWet", wet); g.m4("uM", M); g.v4("uAge", age); g.f("uEmis", em); g.f("uLocal", local); tris += m.nOpaque / 3; glBindVertexArray(m.vao); glDrawElements(GL_TRIANGLES, m.nOpaque, GL_UNSIGNED_INT, nullptr); };
    for (auto& d : dyn) draw(*d.mesh, d.M, d.age, d.emis, 1, d.own, d.wet);
    // A drawing with holes only knows whether it covers a point after painting it, so the GPU cannot skip what is behind. The solid things, which have none, go in a shader of their own where it can; the leaves, that cover one another many times over, first mark only where they are.
    still(g); drawChunks(e.mesh, pl, cam.pos, 1e6f, fineR, 1 << CK_PRINT); start(sSolid); still(sSolid); drawChunks(e.mesh, pl, cam.pos, 1e6f, fineR, 1 << CK_SOLID);
    sShadow.use(); sShadow.i("uTex", 1); sShadow.i("uBare", 0); sShadow.m4("uVP", VP); sShadow.m4("uM", mat4()); sShadow.f("uTime", time); sShadow.f("uWind", k.wind); glColorMask(0, 0, 0, 0); drawChunks(e.mesh, pl, cam.pos, 1e6f, fineR, 1 << CK_LEAF); glColorMask(1, 1, 1, 1);
    start(sLeaf); still(sLeaf); glDepthMask(GL_FALSE); glDepthFunc(GL_GEQUAL); drawChunks(e.mesh, pl, cam.pos, 1e6f, fineR, 1 << CK_LEAF); glDepthMask(GL_TRUE); glDepthFunc(GL_GREATER);
    glDisable(GL_DEPTH_TEST); mark("geometria");
    glBindTextureUnit(4, r.g0); glBindTextureUnit(5, r.g1); glBindTextureUnit(6, r.g2); glBindTextureUnit(7, r.d);
    if (main && !ao) { const float one[4] = {1, 1, 1, 1}; glClearNamedFramebufferfv(r.fA2, GL_COLOR, 0, one); }
    if (main && ao) { const vec3 rt_ = normalize(cross(cam.dir, cam.up)); sAO.use(); sAO.i("uG1", 5); sAO.i("uD", 7); sAO.m4("uInvVP", invVP); sAO.v3("uEye", cam.pos); sAO.v3("uRight", rt_); sAO.v3("uUp", cross(rt_, normalize(cam.dir))); sAO.v2("uLens", P.m[0] * .5f, P.m[5] * .5f); sAO.f("uNear", nearZ); sAO.f("uFrame", (float)(frame % 512)); glBindFramebuffer(GL_FRAMEBUFFER, r.fA); glViewport(0, 0, (r.w + 1) / 2, (r.h + 1) / 2); full(); glViewport(0, 0, r.w, r.h);
        sAOB.use(); glBindTextureUnit(14, r.ao); sAOB.i("uAO", 14); sAOB.i("uD", 7); sAOB.f("uNear", nearZ); glBindFramebuffer(GL_FRAMEBUFFER, r.fA2); full(); mark("oclusão"); }
    // Lighting
    glDepthMask(GL_FALSE); glBindFramebuffer(GL_FRAMEBUFFER, r.fH); glNamedFramebufferTexture(r.fH, GL_DEPTH_ATTACHMENT, 0, 0); Shader& l = sLight; l.use(); sceneUniforms(l, e, cam); rainUniforms(l, e); l.i("uG0", 4); l.i("uG1", 5); l.i("uG2", 6); l.i("uD", 7); glBindTextureUnit(14, r.ao2); l.i("uAO", 14); glBindTextureUnit(15, hist[histI]); l.i("uHist", 15); l.i("uSSR", ssr && main && !resetTAA); l.i("uAOOn", ao); l.i("uBodyN", main ? bodyN : 0); if (main && bodyN) { l.v4n("uBodyA", bodyA, bodyN); l.v4n("uBodyB", bodyB, bodyN); l.v4("uBodyS", bodyS); l.f("uBodyK", bodyK); } full(); mark("luz");
    if (main) { const int fd = lite ? 4 : 2;  // fog at half resolution, or a quarter
        glBindFramebuffer(GL_FRAMEBUFFER, r.fF); glViewport(0, 0, (r.w + fd - 1) / fd, (r.h + fd - 1) / fd); sFog.use(); sceneUniforms(sFog, e, cam); sFog.i("uD", 7); sFog.i("uK", lite ? 5 : fogN); sFog.v4("uFog", k.fog); sFog.v3("uFogCol", k.fogCol); full();
        glBindFramebuffer(GL_FRAMEBUFFER, r.fH); glViewport(0, 0, r.w, r.h); glEnable(GL_BLEND); glBlendFuncSeparate(GL_ONE, GL_SRC_ALPHA, GL_ZERO, GL_ONE); sFogA.use(); glBindTextureUnit(15, r.fog); sFogA.i("uFogT", 15); sFogA.i("uD", 7); sFogA.f("uNear", nearZ); full(); glDisable(GL_BLEND); mark("névoa"); }
    // Glass and particles
    glEnable(GL_BLEND); glNamedFramebufferTexture(r.fH, GL_DEPTH_ATTACHMENT, r.d, 0); glEnable(GL_DEPTH_TEST); glDepthFunc(GL_GREATER); Shader& q = sGlass; q.use(); sceneUniforms(q, e, cam); rainUniforms(q, e); q.v3("uDust", k.dust); q.f("uWind", 0); glBlendFuncSeparate(GL_ONE, GL_ONE_MINUS_SRC_ALPHA, GL_ZERO, GL_ONE);
    auto drawG = [&](const GpuMesh& m, const mat4& M, vec4 age, float em) { if (!m.nGlass) return; q.m4("uM", M); q.v4("uAge", age); q.f("uEmis", em); glBindVertexArray(m.vao); glDrawElements(GL_TRIANGLES, m.nGlass, GL_UNSIGNED_INT, (void*)(size_t)(m.nOpaque * 4)); };
    drawG(e.mesh, mat4(), k.age, 1); for (auto& d : dyn) { if (d.own) q.f("uRain", 0); drawG(*d.mesh, d.M, d.age, d.emis); }
    if (main && !parts.empty()) { static_assert(sizeof(Particle) == 48); glNamedBufferData(partVb, parts.size() * sizeof(Particle), parts.data(), GL_STREAM_DRAW); glDisable(GL_DEPTH_TEST); glNamedFramebufferTexture(r.fH, GL_DEPTH_ATTACHMENT, 0, 0); sPart.use(); sceneUniforms(sPart, e, cam); sPart.i("uD", 7); vec3 rr = normalize(cross(cam.dir, cam.up)), uu = cross(rr, normalize(cam.dir)); sPart.v3("uRight", rr); sPart.v3("uUp", uu); glBindVertexArray(partVao); glDrawArraysInstanced(GL_TRIANGLE_STRIP, 0, 4, (GLsizei)parts.size()); }
    glDisable(GL_BLEND); glDisable(GL_DEPTH_TEST); mark("vidro e partículas");
    const bool wet = k.rain * rain > 0 && e.rainTex && (!main || roofed < 2); if (main) { wetEra = wet ? &e : nullptr; wetCam = cam; } else if (wet) drawRain(e, cam, r.fH, r.w, r.h, r.d, r.g1);
}
void Renderer::finish(const Look& k, const FrameFx& fx, float dt) {
    glDisable(GL_DEPTH_TEST); glDisable(GL_BLEND); glViewport(0, 0, W, H); GLuint cur = rt[0].hdr;
    if (!lite) { int nx = histI ^ 1; glBindFramebuffer(GL_FRAMEBUFFER, fHist[nx]); sTAA.use(); glBindTextureUnit(4, cur); glBindTextureUnit(5, hist[histI]); glBindTextureUnit(7, rt[0].d); sTAA.i("uCur", 4); sTAA.i("uHist", 5); sTAA.i("uD", 7); sTAA.m4("uInvVP", invVP); sTAA.m4("uPrevVP", prevVP); sTAA.f("uReset", resetTAA ? 1.f : 0.f); sTAA.f("uNear", nearZ); sTAA.f("uFast", storm.x > .02f ? 1.f : 0.f); sTAA.f("uNew", aa == 2 ? 1.f : 2.f); full(); histI = nx; } prevVP = VP; resetTAA = false;
    // This pass runs in every mode but the performance one, which has no noise, because it also averages the noise of shadows, reflections, fog and occlusion. What smooths the edges is the jitter of the camera, only with the TAA, or the FXAA after it.
    GLuint pic = lite ? cur : hist[histI]; if (fxaa && aa != 1) { glDeleteTextures(1, &fxaa); glDeleteFramebuffers(1, &fFxaa); fxaa = fFxaa = 0; }
    if (aa == 1) { if (!fxaa) fxaa = tex2D(W, H, GL_RGBA16F), fFxaa = fboOf({fxaa}); glBindFramebuffer(GL_FRAMEBUFFER, fFxaa); sFXAA.use(); glBindTextureUnit(4, pic); glBindTextureUnit(5, expo[(frame & 1) ^ 1]); sFXAA.i("uCur", 4); sFXAA.i("uExpo", 5); full(); pic = fxaa; }
    if (wetEra) { GLuint to = fFxaa; if (aa != 1) { if (!wetTex) wetTex = tex2D(W, H, GL_RGBA16F), fWet = fboOf({wetTex}); glBlitNamedFramebuffer(lite ? rt[0].fH : fHist[histI], fWet, 0, 0, W, H, 0, 0, W, H, GL_COLOR_BUFFER_BIT, GL_NEAREST); to = fWet; pic = wetTex; } drawRain(*wetEra, wetCam, to, W, H, rt[0].d, rt[0].g1); mark("chuva"); }
    sDown.use(); sDown.i("uS", 4); GLuint src = pic; for (size_t i = 0; i < bloom.size(); i++) { glBindFramebuffer(GL_FRAMEBUFFER, fBloom[i]); glViewport(0, 0, bloomSz[i].first, bloomSz[i].second); glBindTextureUnit(4, src); sDown.f("uFirst", i == 0); full(); src = bloom[i]; }
    int en = frame & 1; glBindFramebuffer(GL_FRAMEBUFFER, fExpo[en]); glViewport(0, 0, 1, 1); sExpo.use(); glBindTextureUnit(4, bloom[4]); glBindTextureUnit(5, expo[en ^ 1]); sExpo.i("uS", 4); sExpo.i("uPrev", 5); sExpo.f("uK", 1 - std::exp(-dt * 2.2f)); sExpo.v3("uRange", {k.expoMin, k.expoMax, k.expoKey}); full();
    sUp.use(); sUp.i("uS", 4); glEnable(GL_BLEND); glBlendFunc(GL_ONE, GL_ONE); for (size_t i = bloom.size() - 1; i > 0 && (glow || fx.blur > 0); i--) { glBindFramebuffer(GL_FRAMEBUFFER, fBloom[i - 1]); glViewport(0, 0, bloomSz[i - 1].first, bloomSz[i - 1].second); glBindTextureUnit(4, bloom[i]); full(); } glDisable(GL_BLEND);
    glBindFramebuffer(GL_FRAMEBUFFER, outFbo); glViewport(0, 0, OW, OH); Shader& f = sFinal; f.use(); glBindTextureUnit(4, pic); glBindTextureUnit(5, bloom[0]); glBindTextureUnit(6, expo[en]); f.i("uS", 4); f.i("uBloom", 5); f.i("uExpo", 6); f.f("uTime", time); f.f("uWarp", fx.warp); f.f("uFade", fx.fade); f.f("uStatic", fx.stat); f.f("uRoll", fx.roll); f.f("uSync", fx.sync); f.f("uTape", fx.tape); f.f("uBlur", fx.blur); f.v3("uFadeCol", fx.fadeCol); f.f("uExpoK", fx.expo); f.f("uBloomK", glow ? k.bloom * .30f : 0); f.f("uVig", k.vig); f.v3("uLift", k.lift); f.v3("uGain", k.gain); f.f("uSatu", k.satu); f.f("uGamma", k.gamma); f.f("uAspect", (float)W / H); { static const float LV[4][4] = {{0, 0, 3, 64}, {0, .55f, 360, 64}, {540, 1, 360, 46}, {360, 1.45f, 270, 32}}; const float* L = LV[std::clamp(fx.filter, 0, 3)]; auto px = [&](float rows) { return rows > 0 ? std::max(1.f, std::round(OH / rows)) : 1.f; }; f.v4("uFilt", {px(L[0]), L[1], std::max(2.f, px(L[2])), L[3]}); f.f("uFine", fx.fine); f.i("uFilm", fx.film); f.f("uBright", fx.bright); } full(); mark("acabamento"); frame++;
}

// ---------------------------------------------------------------- 2D
void Draw2D::quad(float x0, float y0, float x1, float y1, vec2 a, vec2 b, vec3 c, float al, int t) {
    al = t == 3 ? al : al * alpha; V q[4] = {{x0, y0, a.x, a.y, c.x, c.y, c.z, al, (float)t}, {x1, y0, b.x, a.y, c.x, c.y, c.z, al, (float)t}, {x1, y1, b.x, b.y, c.x, c.y, c.z, al, (float)t}, {x0, y1, a.x, b.y, c.x, c.y, c.z, al, (float)t}};
    for (int k : {0, 1, 2, 0, 2, 3}) v.push_back(q[k]);
}
void Draw2D::gradX(float x0, float y0, float x1, float y1, vec3 c, float a0, float a1) { size_t n = v.size(); quad(x0, y0, x1, y1, {}, {}, c, 1, 0); for (size_t i = n; i < v.size(); i++) v[i].a = (v[i].x < (x0 + x1) / 2 ? a0 : a1) * alpha; }
void Draw2D::frame(float x0, float y0, float x1, float y1, float w, vec3 c, float a) { rect(x0, y0, x1, y0 + w, c, a); rect(x0, y1 - w, x1, y1, c, a); rect(x0, y0 + w, x0 + w, y1 - w, c, a); rect(x1 - w, y0 + w, x1, y1 - w, c, a); }
void Draw2D::line(float x0, float y0, float x1, float y1, float w, vec3 c, float a) {
    vec2 d{x1 - x0, y1 - y0}; float l = std::max(length(d), 1e-4f); vec2 n{-d.y / l * w / 2, d.x / l * w / 2}; a *= alpha;
    V q[4] = {{x0 + n.x, y0 + n.y, 0, 0, c.x, c.y, c.z, a, 0}, {x1 + n.x, y1 + n.y, 0, 0, c.x, c.y, c.z, a, 0}, {x1 - n.x, y1 - n.y, 0, 0, c.x, c.y, c.z, a, 0}, {x0 - n.x, y0 - n.y, 0, 0, c.x, c.y, c.z, a, 0}}; for (int k : {0, 1, 2, 0, 2, 3}) v.push_back(q[k]);
}
void Draw2D::circle(float x, float y, float r, float w, vec3 c, float a, int seg) { for (int i = 0; i < seg; i++) { float t0 = 2 * PI * i / seg, t1 = 2 * PI * (i + 1) / seg; line(x + r * std::cos(t0), y + r * std::sin(t0), x + r * std::cos(t1), y + r * std::sin(t1), w, c, a); } }
void Draw2D::band(float x0, float y0, float x1, float y1, float w, vec3 c, float a) {
    vec2 d{x1 - x0, y1 - y0}; const float l = length(d); if (l < 1e-4f) return; const float h = w / 2 + 1.5f, k = h / (w / 2); const vec2 n{-d.y / l * h, d.x / l * h}; a *= alpha; const auto P = [&](float x, float y, float s) { return V{x + n.x * s, y + n.y * s, 0, k * s, c.x, c.y, c.z, a, 7}; };
    const V q[4] = {P(x0, y0, 1), P(x1, y1, 1), P(x1, y1, -1), P(x0, y0, -1)}; for (int i : {0, 1, 2, 0, 2, 3}) v.push_back(q[i]);
}
void Draw2D::disc(float x, float y, float r, vec3 c, float a, float inner) { if (r <= .1f) return; const float h = r + 1.5f, k = h / r; const size_t n = v.size(); quad(x - h, y - h, x + h, y + h, {-k, -k}, {k, k}, c, a, 8); for (size_t i = n; i < v.size(); i++) v[i].t += inner * .4f; }
// The sides of each piece are shared with the next one, so a tight curve has neither gaps nor teeth.
void Draw2D::stroke(const std::vector<vec2>& p, float w, vec3 c, float a) {
    const int n = (int)p.size(); const float h = w / 2 + 1.5f, k = h / (w / 2); V l0{}, r0{}; a *= alpha;
    for (int i = 0; i < n; i++) { const vec2 d = p[std::min(i + 1, n - 1)] - p[std::max(i - 1, 0)]; const float l = std::max(length(d), 1e-4f); const vec2 q{-d.y / l * h, d.x / l * h}; const V L{p[i].x + q.x, p[i].y + q.y, 0, k, c.x, c.y, c.z, a, 7}, R{p[i].x - q.x, p[i].y - q.y, 0, -k, c.x, c.y, c.z, a, 7}; if (i) for (const V& x : {l0, L, R, l0, R, r0}) v.push_back(x); l0 = L; r0 = R; }
}
void Draw2D::arc(float x, float y, float r, float t0, float t1, float w, vec3 c, float a) { const int n = std::max(8, (int)(std::fabs(t1 - t0) * 16)); std::vector<vec2> p; for (int i = 0; i <= n; i++) { const float t = mixf(t0, t1, i / (float)n); p.push_back({x + r * std::cos(t), y + r * std::sin(t)}); } stroke(p, w, c, a); }
void Draw2D::tri(vec2 p, vec2 q, vec2 r, vec3 c, float ap, float aq, float ar) { v.push_back({p.x, p.y, 0, 0, c.x, c.y, c.z, ap * alpha, 0}); v.push_back({q.x, q.y, 0, 0, c.x, c.y, c.z, aq * alpha, 0}); v.push_back({r.x, r.y, 0, 0, c.x, c.y, c.z, ar * alpha, 0}); }
void Draw2D::poly(const std::vector<vec2>& p, vec3 c) { for (size_t i = 1; i + 1 < p.size(); i++) tri(p[0], p[i], p[i + 1], c); for (size_t i = 0; i < p.size(); i++) { const vec2 a = p[i], b = p[(i + 1) % p.size()]; band(a.x, a.y, b.x, b.y, 2, c); } }  // the thin stroke along the edge is what makes it soft
float Draw2D::text(float x, float y, float size, const std::string& str, vec3 c, int align, float a, bool dsp) {
    const Font& face = dsp ? fontDisp() : term ? fontMono() : fontUi(); const std::string say = tr(str); const char* s = say.c_str(); const float mid = y + size * .70f; if (align) x -= textWidth(face, s, size) * (align == 1 ? 0.5f : 1); if (logging()) logText(x + textWidth(face, s, size) / 2, y, size, say); y -= size * (dsp ? .06f : term ? .13f : .087f);  // centers the capitals on the line
    while (uint32_t u = utf8next(s)) { if (int b = iconOf(u); b >= 0) { button(x, mid, size, b, c, a); x += iconWidth(b) * size; continue; } int g; const Font& f = pickFont(face, u, g); float k = size / f.px; if (u != ' ') { float gx = (float)(g % f.cols * f.cw), gy = (float)(g / f.cols * f.ch), X = x - f.pad * k, Y = y + (face.base / (float)face.px - f.base / (float)f.px) * size; quad(X, Y, X + f.cw * k, Y + f.ch * k, {gx / f.w, gy / f.h}, {(gx + f.cw) / f.w, (gy + f.ch) / f.h}, c, a, &f == &fontDisp() ? 2 : &f == &fontMono() ? 1 : 6); } x += f.adv[g] * k; }
    return x;
}
void Renderer::flush2D(Draw2D& d, GLuint fbo, int w, int h, float vw, float vh, bool clear, bool flip) {
    glBindFramebuffer(GL_FRAMEBUFFER, fbo); glViewport(0, 0, w, h); glDisable(GL_DEPTH_TEST); if (clear) { glClearColor(0, 0, 0, 1); glClear(GL_COLOR_BUFFER_BIT); }
    if (d.v.empty()) return;
    if (!d.vao) { glCreateVertexArrays(1, &d.vao); glCreateBuffers(1, &d.vb); glVertexArrayVertexBuffer(d.vao, 0, d.vb, 0, sizeof(Draw2D::V)); int sz[4] = {2, 2, 4, 1}, off[4] = {0, 8, 16, 32}; for (int k = 0; k < 4; k++) { glEnableVertexArrayAttrib(d.vao, k); glVertexArrayAttribFormat(d.vao, k, sz[k], GL_FLOAT, false, off[k]); glVertexArrayAttribBinding(d.vao, k, 0); } }
    glNamedBufferData(d.vb, d.v.size() * sizeof(Draw2D::V), d.v.data(), GL_STREAM_DRAW); glEnable(GL_BLEND); glBlendFuncSeparate(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA, GL_ONE, GL_ONE); s2D.use(); s2D.v2("uSize", vw, vh); s2D.f("uFlip", flip ? 1.f : -1.f); s2D.f("uTime", time);
    glBindTextureUnit(4, monoTex); glBindTextureUnit(5, dispTex); glBindTextureUnit(6, peek); glBindTextureUnit(7, uiTex); glBindTextureUnit(1, texArr); s2D.i("uTex", 1); s2D.i("uUi", 7); s2D.i("uMono", 4); s2D.i("uDisp", 5); s2D.i("uPeek", 6); glBindVertexArray(d.vao); glDrawArrays(GL_TRIANGLES, 0, (GLsizei)d.v.size()); glDisable(GL_BLEND); d.v.clear();
}
void Renderer::drawFace(Draw2D& d, int layer) { if (!fFace) glCreateFramebuffers(1, &fFace); glNamedFramebufferTextureLayer(fFace, GL_COLOR_ATTACHMENT0, texArr, 0, layer); flush2D(d, fFace, texW, texH, S1W, S1H, true, false); }
bool Renderer::saveShot(const std::string& path, bool cut) {
    std::vector<unsigned char> px((size_t)OW * OH * 4); glBindFramebuffer(GL_FRAMEBUFFER, outFbo); glReadPixels(0, 0, OW, OH, GL_RGBA, GL_UNSIGNED_BYTE, px.data());
    std::vector<unsigned char> f(px.size()); for (int y = 0; y < OH; y++) std::memcpy(&f[(size_t)y * OW * 4], &px[(size_t)(OH - 1 - y) * OW * 4], (size_t)OW * 4); for (size_t i = 3; i < f.size(); i += 4) f[i] = 255;
    if (cut && W == OW && H == OH) { std::vector<float> z((size_t)W * H); glBindFramebuffer(GL_FRAMEBUFFER, rt[0].fG); glReadPixels(0, 0, W, H, GL_DEPTH_COMPONENT, GL_FLOAT, z.data()); for (int y = 0; y < H; y++) for (int x = 0; x < W; x++) if (z[(size_t)(H - 1 - y) * W + x] <= 0) { unsigned char* p = &f[((size_t)y * W + x) * 4]; const int m = std::max({p[0], p[1], p[2]}); p[3] = (unsigned char)m; for (int k = 0; k < 3 && m; k++) p[k] = (unsigned char)(p[k] * 255 / m); } }
    SDL_Surface* s = SDL_CreateSurfaceFrom(OW, OH, SDL_PIXELFORMAT_RGBA32, f.data(), OW * 4); bool ok = SDL_SavePNG(s, path.c_str()); SDL_DestroySurface(s); return ok;
}
