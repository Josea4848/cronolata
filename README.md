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

A Estação fica isolada em um vale da serra. O jardim é o mesmo nas quatro épocas: cuidado em
1957, largado em 1977, morto em 2089 e tomado pela mata em 2240.

| Jardim | Praça |
|---|---|
| ![Jardim](imagens/jardim.jpg) | ![Praça](imagens/praca.jpg) |
| **Laboratório** | **Diretoria** |
| ![Laboratório](imagens/laboratorio.jpg) | ![Diretoria](imagens/diretoria.jpg) |

Do lado de fora ficam a portaria de concreto aparente, só para pedestres, um carro em exposição na praça e, atrás da
cerca, a garagem, que se vê pela grade mas não se visita.

![Portaria](imagens/portaria.jpg)

As salas são de uma usina que também é empresa: recepção com crachás e central telefônica, separada do laboratório e
da diretoria por uma divisória de madeira e vidro, catracas e cabine de medição antes do Cronotron, espera,
exposição, laboratório, oficina e estufa. Quase tudo pode ser
examinado, e algumas coisas funcionam: televisão, ventilador, centrífuga, bico de Bunsen, chuveiro de
emergência, esmeril, torno, talha, irrigação, pêndulo e catracas. Nada disso é preciso para terminar o jogo.

| Saguão | Recepção |
|---|---|
| ![Saguão](imagens/saguao.jpg) | ![Recepção](imagens/recepcao.jpg) |
| **Exposição** | **Oficina** |
| ![Exposição](imagens/exposicao.jpg) | ![Oficina](imagens/oficina.jpg) |

As quatro plantas da bancada da estufa são as mesmas em todas as épocas. A que você leva em 1957 falta nas outras.

![Bancada da estufa em 1977](imagens/bancada.jpg)

O visual de terminal verde é só da máquina do tempo. O resto da Estação é de madeira,
esmalte e latão, no estilo dos anos 50, e os menus seguem as cores das placas.

| Crono-Lata | Quadro de força |
|---|---|
| ![Crono-Lata](imagens/crono-lata.jpg) | ![Quadro de força](imagens/quadro.jpg) |
| **Cartucho entrando na Lata** | **Corpo e sombra de quem joga** |
| ![Cartucho](imagens/cartucho.jpg) | ![Sombra](imagens/sombra.jpg) |
| **Lanterna na sala do diretor** | **Alarme de 1977** |
| ![Lanterna](imagens/lanterna.jpg) | ![Sirene](imagens/sirene.jpg) |

Saltar no tempo é trocar de canal em uma TV velha: a imagem perde o sincronismo, chia e a
outra época entra rolando, em preto e branco, até a cor travar. Leva cerca de um segundo.

![Salto](imagens/salto.jpg)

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

Teclado, mouse ou controle. O jogo percebe qual você está usando e troca as dicas na tela.
Com um controle do Xbox, as dicas mostram os botões desenhados.
Tudo na tabela pode ser trocado em Configurações > Controles, menos andar e olhar no controle.

| Ação | Teclado e mouse | Controle (nomes do Xbox) |
|---|---|---|
| Andar | WASD | analógico esquerdo |
| Olhar | mouse | analógico direito |
| Correr | Shift | L3 (vale até soltar o analógico) |
| Pular | Espaço | A |
| Usar, pegar, ler | E | X |
| Erguer a Crono-Lata | Tab | Y |
| Lanterna | F | R3 |
| Bloco de notas (escrever e desenhar) | N | VIEW |
| Saltar direto para 1957, 1977, 2089, 2240 | 1, 2, 3, 4 | direcional ↑, →, ↓, ← |
| Pausa | Esc | MENU |

| Com a Lata erguida | Teclado e mouse | Controle |
|---|---|---|
| Escolher a época | roda do mouse, ou clique no ano | direcional ↑ ↓ |
| Saltar | clique na imagem, ou de novo no ano escolhido | A |
| Mudar de página (salto, itens, diário, mapa) | clique na aba, ou botão direito | LB, RB |
| Abaixar | Esc ou Tab | B ou Y |
| Calibrar: frequência e amplitude | arraste as barras, ou teclas de andar | analógico esquerdo |
| Calibrar: fase, só em 2240 | arraste a barra, ou Espaço e Shift | LB, RB |
| Pular a animação do cartucho | E, Tab, Esc ou clique | qualquer botão, menos o direcional |

Nos painéis e leitores: setas ou mouse, Enter confirma, Esc sai. No controle: direcional, A e B.

O bloco de notas tem quatro folhas, guardadas sozinhas. Abre a qualquer momento andando pela
Estação, na pausa ou direto de um bilhete aberto. Digite para escrever e arraste o mouse para
desenhar; o botão direito apaga traços. No controle dá para desenhar, mas escrever precisa do teclado.

Travou? O DIÁRIO da Lata lista objetivos e pistas, e o robô V.A.L.D.I.R. dá dicas.
O passo a passo está em [SOLUCAO.md](SOLUCAO.md) (conta tudo).

## Configurações

Ficam no menu inicial e na pausa (Esc durante o jogo). Q e E, ou LB e RB, trocam de aba.

| Aba | Opções |
|---|---|
| Vídeo | tela cheia, VSync, FPS máximo, escala de resolução, sombras, reflexos, névoa e oclusão, filtro de imagem, campo de visão, mostrar FPS |
| Jogo | sensibilidade do mouse e do controle, em barras que se arrastam; inverter eixo vertical, balanço, tremor, vibração |
| Som | volume geral, da música e dos efeitos, em barras que se arrastam com o mouse |
| Controles | teclas e botões |

O filtro de imagem põe um grão fino, linhas de monitor e um leve pontilhado sobre a cena: Desligado, Leve,
Médio (padrão) ou Forte. Ele some quando você ergue a Lata ou usa um aparelho, para não atrapalhar a leitura.

![Controles](imagens/controles.jpg)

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
| `src/gamepad.cpp` | controle: botões, analógicos, vibração |
| `src/icons.cpp` | botões do controle desenhados nas dicas |
| `src/render.cpp`, `src/shaders.hpp`, `src/bake.cpp` | gráficos |
| `src/textures.cpp`, `src/parts.cpp`, `src/props.cpp` | texturas, peças e objetos |
| `src/decor.cpp`, `src/garden.cpp` | mobília das salas; plantas, árvores e postes |
| `src/interior.cpp`, `src/benches.cpp` | objetos do saguão e do Cronotron; do laboratório, da oficina, da estufa e da diretoria |
| `src/rooms.cpp` | onde fica cada um desses objetos, em cada época; divisória da recepção e persianas |
| `src/gate.cpp` | portaria, garagem e carro em exposição |
| `src/toys.cpp`, `src/toys.hpp` | falas ao examinar e máquinas que ligam |
| `src/body.cpp` | corpo de quem joga: roupa, braços, passada e a silhueta da sombra |
| `src/hands.cpp` | mãos, com dedos que se fecham em volta do que seguram |
| `src/office.cpp` | sala do diretor: lareira, lustre, busto, globo, telescópio, vitrola e afins |
| `src/aurora.cpp` | o letreiro da Estação, com fonte própria |
| `src/audio.cpp` | sons e música, tudo sintetizado |
| `src/bot.cpp`, `tests/` | jogador automático e seus roteiros |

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
Com `--controle` no fim, joga a mesma partida só com um controle virtual.

```bash
./cronolata --teste tests/config.txt --saida saida
```
Abre as configurações pelo Esc e confere opções e troca de teclas, com teclado e mouse.

```bash
./cronolata --teste tests/controle.txt --saida saida --controle
```
Confere menus, troca de botões, pausa e telas pelo controle.

Rodam do mesmo jeito, sem `--controle`: `tests/bloco.txt` (bloco de notas), `tests/lata.txt` (mouse na tela da Lata),
`tests/fita.txt` (cartucho entrando na Lata), `tests/piso.txt` (som de passo de cada piso) e `tests/muda.txt`
(cada muda em cada época do canteiro, e saves antigos).
`tests/salas.txt` mira e usa cada objeto que se examina ou liga, nas cinco versões do lugar, e confere que ele responde.
`tests/passo.txt`, com `--controle`, confere que o pé de apoio não escorrega e que a perna sempre alcança o chão.

```bash
./cronolata --som som.wav
```
Mede todos os efeitos, ambientes e músicas e grava uma demonstração.
