// Idiomas. O texto do código é em português e serve de chave: cada idioma é uma tabela de pares (lang_en.cpp).
// Quem desenha ou mede texto já traduz sozinho; só frases montadas por pedaços precisam de tr() ou trf().
#pragma once
#include <atomic>
#include <initializer_list>
#include <string>
#include <vector>

enum Lang { LG_PT, LG_EN, LG_N };
inline const char* const LANG_NAME[LG_N] = {"Português", "English"};
struct TextPair { const char *pt, *to; };
extern const TextPair EN_TEXT[]; extern const int EN_TEXT_N;

extern std::atomic<int> lang;
const char* tr(const char* s);         // a tradução, ou o próprio s se não houver
std::string tr(const std::string& s);
std::string trf(const char* s, std::initializer_list<std::string> a);  // frase com {} no lugar de cada parte; {1}, {2}... quando a ordem muda na tradução
constexpr int WORLD_LANG = LG_EN;      // o que está escrito nos objetos do jogo: a Estação fala inglês, seja qual for o idioma dos menus
struct InTongue { int o; explicit InTongue(int l); InTongue(const InTongue&) = delete; ~InTongue(); };  // enquanto existe, esta thread traduz para l
struct Spot { float x, y, size; std::string s; };  // texto desenhado: meio da linha, topo e tamanho
struct TextLog { std::vector<Spot> v, *o; TextLog(); TextLog(const TextLog&) = delete; ~TextLog(); };  // enquanto existe, anota todo texto desenhado nesta thread
bool logging(); void logText(float x, float y, float size, const std::string& s);
struct WorldText : InTongue { WorldText(); };  // para desenhar um objeto: em inglês, ou no idioma de quem lê quando o texto está sendo colhido (read.cpp)
struct KeepText { KeepText(); ~KeepText(); };  // enquanto existe, nada é traduzido: é o que o jogador escreveu
void watchText(bool on);               // anota o que foi pedido e não tem tradução (testes)
int missingText();                     // mostra o que foi anotado; devolve quantos
