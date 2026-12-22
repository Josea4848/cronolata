// Gera src/font_data.inc (atlas SDF) a partir de fontes OFL do sistema.
// Só é preciso rodar de novo para trocar de fonte:
//   g++ tools/bake_font.cpp -o /tmp/bake $(pkg-config --cflags --libs freetype2) && /tmp/bake mono.ttf display.ttf interface.ttf > src/font_data.inc
// Hoje: JetBrainsMonoNerdFont-Bold, NotoSans-Black e NotoSans-Medium.
#include <ft2build.h>
#include FT_FREETYPE_H
#include FT_MODULE_H
#include <cstdio>
#include <string>
#include <vector>
static std::vector<int> charset() {
    std::vector<int> c;
    for (int i = 32; i < 127; i++) c.push_back(i);
    const char32_t* extra = U"ÀÁÂÃÇÉÊÍÓÔÕÚÜàáâãçéêíóôõúü°ºª§·•–—“”…×→←↑↓─│┌┐└┘├┤┬┴┼═║╔╗╚╝█▓▒░▀▄▌▐■□▲▼►◄●○◆αβγδ½";
    for (int i = 0; extra[i]; i++) c.push_back(extra[i]);
    return c;
}
static void bake(FT_Library lib, const char* path, const char* name, int px, int cw, int ch, int base, int pad) {
    FT_Face f; if (FT_New_Face(lib, path, 0, &f)) { fprintf(stderr, "não abriu %s\n", path); exit(1); }
    FT_Set_Pixel_Sizes(f, 0, px);
    auto cs = charset(); int cols = 16, rows = ((int)cs.size() + cols - 1) / cols, W = cols * cw, H = rows * ch;
    std::vector<unsigned char> img(W * H, 0); std::vector<float> adv;
    for (size_t k = 0; k < cs.size(); k++) {
        int gi = FT_Get_Char_Index(f, cs[k]);
        if (!gi) fprintf(stderr, "%s: sem glifo U+%04X\n", name, cs[k]);
        FT_Load_Glyph(f, gi, FT_LOAD_NO_HINTING); adv.push_back(gi ? f->glyph->advance.x / 64.0f : 0);  // avanço 0: o jogo usa a letra da mono
        if (!gi) continue;
        FT_Render_Glyph(f->glyph, FT_RENDER_MODE_NORMAL);
        if (f->glyph->bitmap.width && FT_Render_Glyph(f->glyph, FT_RENDER_MODE_SDF)) fprintf(stderr, "sdf falhou %x\n", cs[k]);
        auto& b = f->glyph->bitmap; int ox = (k % cols) * cw + pad + f->glyph->bitmap_left, oy = (k / cols) * ch + base - f->glyph->bitmap_top;
        int x0 = (k % cols) * cw, y0 = (k / cols) * ch;
        for (unsigned y = 0; y < b.rows; y++) for (unsigned x = 0; x < b.width; x++) {
            int X = ox + x, Y = oy + y; if (X < x0 || Y < y0 || X >= x0 + cw || Y >= y0 + ch) continue;
            img[Y * W + X] = b.buffer[y * b.pitch + x];
        }
    }
    printf("static const int %s_cw=%d,%s_ch=%d,%s_cols=%d,%s_n=%d,%s_w=%d,%s_h=%d,%s_pad=%d,%s_base=%d,%s_px=%d;\n", name, cw, name, ch, name, cols, name, (int)cs.size(), name, W, name, H, name, pad, name, base, name, px);
    printf("static const int %s_cp[]={", name); for (int c : cs) printf("%d,", c); printf("};\nstatic const float %s_adv[]={", name);
    for (float a : adv) printf("%.3ff,", a); printf("};\nstatic const unsigned char %s_px_data[]={", name);
    for (size_t i = 0; i < img.size(); i++) { printf("%d,", img[i]); if (i % 64 == 63) printf("\n"); } printf("};\n");
}
int main(int, char** v) {
    FT_Library lib; FT_Init_FreeType(&lib); int spread = 5;
    FT_Property_Set(lib, "sdf", "spread", &spread); FT_Property_Set(lib, "bsdf", "spread", &spread);
    printf("// Gerado por tools/bake_font.cpp. JetBrains Mono e Noto Sans, licença SIL OFL 1.1.\n");
    bake(lib, v[1], "mono", 32, 32, 54, 38, 6);
    bake(lib, v[2], "disp", 44, 64, 68, 50, 6);
    bake(lib, v[3], "ui", 34, 50, 56, 39, 6);
}
