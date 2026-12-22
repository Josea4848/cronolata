# CRONOLATA

Puzzle 3D em primeira pessoa. Um lugar só, a Estação Aurora, visto em quatro épocas.
Você acha uma lata de biscoito com tela verde que salta no tempo. O que falta em uma
época está em outra, e o que você muda no passado aparece no futuro.

![Menu](imagens/menu.jpg)

| 1957 | 1977 |
|---|---|
| ![1957](imagens/1957.jpg) | ![1977](imagens/1977.jpg) |
| **2089** | **2240** |
| ![2089](imagens/2089.jpg) | ![2240](imagens/2240.jpg) |

O visual de terminal verde é só da máquina do tempo. O resto da Estação é de madeira,
esmalte e latão, no estilo dos anos 50, e os menus seguem as cores das placas.

| Crono-Lata | Quadro de força |
|---|---|
| ![Crono-Lata](imagens/crono-lata.jpg) | ![Quadro de força](imagens/quadro.jpg) |

## Montar e jogar

Precisa de um compilador C++20, CMake 3.20+, SDL3 e uma placa com OpenGL 4.5.

```bash
cmake -S . -B build
```
```bash
cmake --build build -j
```
```bash
./cronolata
```

Abre em tela cheia. Para abrir em janela: `./cronolata --janela`. F11 alterna.

## Controles

Todos os da primeira parte podem ser trocados em Configurações > Controles.

| Ação | Tecla |
|---|---|
| Andar, correr, pular | WASD, Shift, Espaço |
| Usar, pegar, ler | E |
| Erguer a Crono-Lata | Tab |
| Lanterna | F |
| Bloco de notas (escrever e desenhar) | N |
| Saltar direto para 1957, 1977, 2089, 2240 | 1, 2, 3, 4 |

Com a Lata erguida: a roda escolhe a época, o clique esquerdo salta e o direito muda de
página (salto, itens, diário, mapa). Nos painéis e leitores: setas ou mouse, Enter confirma, Esc sai.
Para calibrar um cartucho, use as teclas de andar até as duas ondas ficarem iguais; em 2240
a fase vai em Espaço e Shift.

Travou? O DIÁRIO da Lata lista objetivos e pistas, e o robô V.A.L.D.I.R. dá dicas.
O passo a passo está em [SOLUCAO.md](SOLUCAO.md) (conta tudo).

## Onde ficam os dados

O progresso salva sozinho em `~/.local/share/cronolata/`: `save.txt`, `config.txt` e
`notas.txt` (o bloco de notas).

## Código

| Arquivo | O que faz |
|---|---|
| `src/world.cpp` | constrói o lugar em cada época, a partir do estado do jogo |
| `src/story.hpp` | todos os textos, papéis e falas |
| `src/game.cpp` | regras, movimento, saltos, dicas |
| `src/ui.cpp` | tela da Lata, painéis da Estação, menus, bloco de notas |
| `src/render.cpp`, `src/shaders.hpp`, `src/bake.cpp` | gráficos |
| `src/textures.cpp`, `src/parts.cpp`, `src/props.cpp` | texturas, peças e objetos |
| `src/audio.cpp` | sons e música, tudo sintetizado |
| `src/bot.cpp`, `tests/partida.txt` | jogador automático |

Como tudo se encaixa, e como criar puzzles e épocas: [docs/GUIA-DO-CODIGO.md](docs/GUIA-DO-CODIGO.md).

Modelos, texturas, sons e música são gerados por código. As únicas fontes de terceiros são
JetBrains Mono e Noto Sans, embutidas em `src/font_data.inc`, sob a
[SIL OFL 1.1](licencas/OFL-fontes.txt).

## Testes

Nenhum abre janela nem toca som.

```bash
mkdir -p saida && ./cronolata --tamanho 1280 720 --teste tests/partida.txt --saida saida
```
Joga do início aos créditos com teclas e colisão de verdade e grava uma foto por etapa.

```bash
./cronolata --som som.wav
```
Mede todos os efeitos, ambientes e músicas e grava uma demonstração.
