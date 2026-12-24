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

O livro da bancada, "Plantas da Serra", tem dezesseis espécies em ordem alfabética. As páginas viram com as setas, a roda
ou um clique; no controle, com LB e RB.

![Livro de plantas](imagens/livro.jpg)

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

## Os puzzles e a história

O jogo não tem lista de objetivos nem dá dicas. O único aviso vem no fim, quando só falta uma conversa. Na noite de 16 de maio de 1977 muita coisa falhou ao mesmo tempo, e cabe a
você descobrir o quê, por quê e em que época dá para consertar. A maior parte pode ser feita em qualquer ordem.

O que se sabe do acidente está espalhado em papéis, cartazes, oito fitas de rolo e três filmes. Nem todo mundo conta a mesma
versão, e nem todo instrumento diz a verdade. Tudo que você lê, ouve ou assiste fica no ARQUIVO da Lata para consultar depois.

| Cinejornal de 1957 | Arquivo da Lata |
|---|---|
| ![Cinejornal](imagens/cinejornal.jpg) | ![Arquivo](imagens/arquivo.jpg) |
| **Mesa de comando do Cronotron** | **Memória do V.A.L.D.I.R.** |
| ![Mesa de comando](imagens/console.jpg) | ![Memória](imagens/memoria.jpg) |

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

O jogo está em português e em inglês. Na primeira vez ele segue o idioma do sistema; depois, troque em
Configurações > Jogo > Idioma, até no meio da partida. Para abrir direto em um deles: `./cronolata --idioma en` ou `--idioma pt`.

O idioma vale para menus, dicas, falas e legendas. O mundo fala sempre inglês: letreiro, placas, cartazes, papéis, livros, painéis
e a tela da Crono-Lata. Para ler qualquer um deles no seu idioma, em letra comum, use o **Ler** (R, ou LT no controle). Ele abre um
quadro preto por cima do objeto e vale também para quem joga em inglês e só quer uma letra mais fácil.

![Ler aberto sobre o livro de plantas](imagens/ler.jpg)

## Controles

Teclado, mouse ou controle. O jogo percebe qual você está usando e troca as dicas na tela.
Com um controle do Xbox, as dicas mostram os botões desenhados.
Tudo na tabela pode ser trocado em Configurações > Controles, menos andar e olhar no controle.

| Ação | Teclado e mouse | Controle (nomes do Xbox) |
|---|---|---|
| Andar | WASD | analógico esquerdo |
| Olhar | mouse | analógico direito |
| Correr | Shift | L3 (vale até soltar o analógico) |
| Usar, pegar, abrir | E | X |
| Ler no seu idioma, em letra comum | R, ou o botão Ler na tela | LT |
| Erguer a Crono-Lata | Tab | Y |
| Lanterna | F | R3 |
| Bloco de notas (escrever e desenhar) | N | VIEW |
| Saltar direto para 1957, 1977, 2089, 2240 | 1, 2, 3, 4 | direcional ↑, →, ↓, ← |
| Pausa | Esc | MENU |

| Com a Lata erguida | Teclado e mouse | Controle |
|---|---|---|
| Escolher a época | roda do mouse, ou clique no ano | direcional ↑ ↓ |
| Saltar | clique na imagem, ou de novo no ano escolhido | A |
| Mudar de página (salto, itens, arquivo, mapa) | clique na aba, ou botão direito | LB, RB |
| Nos itens: percorrer a lista | roda, setas ou clique | direcional ↑ ↓ |
| No arquivo: escolher, abrir | roda ou setas, clique ou Enter | direcional ↑ ↓, A |
| Abaixar | Esc ou Tab | B ou Y |
| Calibrar: frequência e amplitude | arraste as barras, ou teclas de andar | analógico esquerdo |
| Calibrar: fase, só em 2240 | arraste a barra, ou Espaço e Shift | LB, RB |
| Pular a animação do cartucho | E, Tab, Esc ou clique | qualquer botão, menos o direcional |

Com o Ler aberto: roda, setas ou analógico rolam o texto; ← e →, ou LB e RB, viram a página do livro; R, E, Esc, um clique ou B fecham
só o quadro, e o objeto continua aberto.

Sair do jogo e começar um novo jogo por cima de um salvo pedem confirmação em um quadro na tela. Cancelar já vem marcado.

Nos painéis e leitores: setas ou mouse, Enter confirma, Esc sai. No controle: direcional, A e B.
A saída do cartão perfurado pode ser pulada com E, Enter, Esc, um clique, A ou B. Um filme só fecha com Esc, o botão
direito do mouse, B ou MENU. Os mesmos botões pulam a saída da câmera e os créditos no fim do jogo.

O que você carrega aparece em uma barra embaixo da tela, sem precisar erguer a Lata.

![Barra de itens](imagens/itens.jpg)

O bloco de notas tem quatro folhas, guardadas sozinhas. Abre a qualquer momento andando pela
Estação, na pausa ou direto de um bilhete aberto. Digite para escrever e arraste o mouse para
desenhar; o botão direito apaga traços. No controle dá para desenhar, mas escrever precisa do teclado.

Travou? Releia o ARQUIVO da Lata: quase sempre a resposta está em dois lugares diferentes, e às vezes eles discordam.
O passo a passo está em [SOLUCAO.md](SOLUCAO.md) (conta tudo).

## Configurações

Ficam no menu inicial e na pausa (Esc durante o jogo). Toda mudança vale na hora; ao sair da tela, o jogo pergunta se é para salvar
ou descartar, e descartar volta ao que era antes. Q e E, ou LB e RB, trocam de aba.

| Aba | Opções |
|---|---|
| Vídeo | tela cheia, VSync, FPS máximo, escala de resolução, sombras, reflexos, névoa e oclusão, filtro de imagem, campo de visão, mostrar FPS |
| Jogo | idioma; sensibilidade do mouse e do controle, em barras que se arrastam; inverter eixo vertical, balanço, tremor, vibração |
| Som | volume geral, da música e dos efeitos, em barras que se arrastam com o mouse; pelas setas, muda de um em um, e segurar continua |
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
| `src/game.cpp` | regras, movimento, saltos |
| `src/puzzle.cpp`, `src/panel.hpp` | aparelhos e puzzles: gaveteiro, bornes, fusível, vácuo, requisição, cartões e relógios |
| `src/rings.cpp`, `src/brakes.cpp` | a parada do Cronotron: anéis, freio, risco de tinta, mesa de comando, painel grande e botão vermelho; os modelos deles |
| `src/films.cpp` | fitas de áudio, roteiro dos filmes e o arquivo da Lata |
| `src/archive.cpp`, `src/archive.hpp` | onde ficam papéis, fitas e projetores; os modelos deles |
| `src/ui.cpp` | tela da Lata, painéis da Estação, menus, bloco de notas |
| `src/read.cpp` | o Ler: acha a placa no meio da tela, colhe o texto do objeto e desenha o quadro |
| `src/lang.cpp`, `src/lang_en.cpp` | idiomas: a busca da tradução e a tabela do inglês |
| `src/gamepad.cpp` | controle: botões, analógicos, vibração |
| `src/icons.cpp` | botões do controle desenhados nas dicas |
| `src/render.cpp`, `src/shaders.hpp`, `src/bake.cpp` | gráficos |
| `src/textures.cpp`, `src/parts.cpp`, `src/props.cpp` | texturas, peças e objetos |
| `src/portraits.cpp` | o retrato do diretor e as fotos da parede: figuras em volume, iluminadas e transformadas em pintura ou fotografia |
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
(cada muda em cada época do canteiro, as páginas do livro de plantas e saves antigos).
`tests/salas.txt` mira e usa cada objeto que se examina ou liga, nas cinco versões do lugar, e confere que ele responde e que o cano da oficina barra a passagem.
`tests/arquivo.txt` abre papéis, fitas e filmes pelo arquivo da Lata, usa os painéis novos com o mouse e carrega um save antigo.
`tests/ordem.txt` joga em outra ordem (2240 antes de 1977, com os dois cartuchos de uma vez) e erra de propósito.
`tests/parada.txt` percorre a mesa de comando com as setas, conferindo que nenhum valor muda sem o ENTER, e provoca cada erro da parada.
`tests/guiche.txt` faz todos os pedidos possíveis no guichê da recepção, testa as juntas erradas e usa os dois painéis com o mouse.
`tests/final.txt` joga só o fim, com e sem `--controle`: objetivo, conversa, câmera saindo da usina, créditos e volta ao menu.
`tests/passo.txt`, com `--controle`, confere que o pé de apoio não escorrega e que a perna sempre alcança o chão.
`tests/carro.txt`, com `--controle`, corre contra o carro da praça, de seis lados e em cada época, e confere que ninguém entra nele.
`tests/colisao.txt` anda contra o reator, o tanque do laboratório e a estátua do foguete, de 32 lados e em cada época, e confere que não há barreira invisível em volta.
`tests/menu.txt` confere as perguntas de sair e de novo jogo, com teclado e mouse, e que cancelar não apaga nada.
`tests/idioma.txt` troca de idioma no meio da partida e confere que o bloco de notas não é traduzido.
`tests/ler.txt` abre o Ler em livro, manual, placa, painel, gaveteiro, requisição e Lata, nos dois idiomas, com teclas e com o botão da tela.

Qualquer roteiro roda em inglês com `--idioma en` no fim. Ele falha se algum texto aparecer sem tradução.

```bash
python3 tests/textos.py
```
Confere, sem abrir o jogo, se todo texto do código tem tradução e se nenhuma ficou sobrando.

```bash
./cronolata --som som.wav
```
Mede todos os efeitos, ambientes e músicas e grava uma demonstração.

```bash
./cronolata --passos saida
```
Grava as quatro opções de passo no azulejo, uma por arquivo, para comparar de ouvido.
