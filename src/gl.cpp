#include "gl.hpp"
#include <SDL3/SDL.h>
#define X(t, n) t n = nullptr;
GL_FUNCS(X)
#undef X
bool loadGL() {
    bool ok = true;
#define X(t, n) n = (t)SDL_GL_GetProcAddress(#n); if (!n) { SDL_Log("OpenGL: falta %s", #n); ok = false; }
    GL_FUNCS(X)
#undef X
    return ok;
}
