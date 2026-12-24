# Guia do código

Para jogar, veja o [README](../README.md). Este guia é para quem vai mexer no jogo.

## A ideia central

O cenário de cada época é calculado do zero a partir de duas coisas: a época e o `State`.

```
buildEra(época, State) -> malha, colisão, luzes, interações, telas, partículas
```

O `State` (em `src/world.hpp`) é tudo o que o jogador já mudou, e é só isso que vai para o save.
Por isso uma ação em 1957 aparece em 2240 sem código especial: o construtor de 2240 olha
`s.bed` e `s.bedEra` (qual muda está no canteiro e desde quando) e decide se existe um ipê.

O caminho de uma ação:

1. `Game::findTarget` acha a interação na mira.
2. `Game::use` muda o `State` e chama `changed()`.
3. `changed()` compara a `signature()` de cada época, reconstrói só as que mudaram e salva.
4. A luz indireta da época reconstruída é recalculada em segundo plano.

O que se move (portas, anéis, robô, a Lata) não entra na malha da época. São peças de
`src/parts.cpp`, posicionadas a cada quadro em `Game::dynList`.

## Onde mexer

| Quero mudar | Lugar |
|---|---|
| Textos, bilhetes, falas | `src/story.hpp` |
| Livro de plantas | texto em `N_LIVRO` (`src/story.hpp`), uma linha por espécie: `nome\|texto\|bilhete à mão`. Página em `Game::drawBook` e virada em `Game::turnPage` (`src/ui.cpp`). Desenhos em `herb` (`src/textures.cpp`), na mesma ordem, quatro por textura (`T_HERBAL`, `T_HERB2` a `T_HERB4`). Quem acrescentar uma folha muda `BOOK_PAGES` |
| Textos dos painéis e leitores | `src/ui.cpp` |
| Traduções | `src/lang_en.cpp`; veja [Idiomas](#idiomas) |
| Paredes, portas e peças dos puzzles | a função de cada sala, em `src/world.cpp` |
| Mobília e tralha das salas | `Build::furnish`, em `src/world.cpp`; os modelos estão em `src/props.cpp` e `src/decor.cpp` |
| Objetos de cada sala | `Build::dress`, em `src/rooms.cpp` (lugar e época); os modelos estão em `src/interior.cpp` e `src/benches.cpp` |
| Portaria, garagem e carro da praça | `Build::gatehouse`, `Build::garage` e `Build::carShow`, em `src/gate.cpp`; textos `K_GUARITA`, `K_GARAGEM*` e `K_CARRO*`, em `src/story.hpp` |
| Divisória entre a recepção e as áreas da usina | `Build::controlled`, com `screenWall` (trecho) e `screenGate` (passagem), em `src/rooms.cpp`. Dois trechos vão até a parede e cercam a entrada do Cronotron: sem eles, dá para chegar lá sem passar pela catraca |
| Persianas do saguão | `Build::blinds`, em `src/rooms.cpp` |
| Catracas do Cronotron | lugar em `TRI_X` e `TRI_Z` (`src/toys.hpp`), que valem para o modelo, a colisão e o giro |
| Madeira | `M_WOOD` nos móveis: só o veio, que acompanha o giro da peça (o ângulo vai em `Vtx::uv`). `M_PLANK` no piso: tábuas com fresta, pela posição no mundo. Desenhados em `src/shaders.hpp` |
| Anéis do Cronotron | `Props::ringBody` (`src/parts.cpp`) faz o corpo de cada anel, com doze cintas iguais. Nada no anel diz qual é a posição certa: isso é o risco de tinta (`P_RISCO`, e `P_RISCOB` na base) que conta |
| Concreto aparente | material `M_BOARD` (`src/mesh.hpp`), desenhado em `src/shaders.hpp`: tábuas da forma, manchas e, nas ruínas, ferragem à mostra |
| O que se lê ao examinar um objeto | tabela `GAGS`, em `src/toys.cpp` |
| Máquinas que ligam | `TOYS`, em `src/toys.hpp`, e `Game::useToy`, `toyStep`, `toyItems`, `toyLights` e `toyParticles`, em `src/toys.cpp` |
| Terreno, estrada e mata | `landY`, `roadZ` e `Build::ground`, em `src/world.cpp` |
| Jardim | `BEDS` (canteiros) e `Build::garden`, em `src/world.cpp`; as plantas estão em `src/garden.cpp` |
| Sala do diretor | `Build::diretoria` (paredes, teto, papel de parede) e `Build::furnish` (móveis), em `src/world.cpp`; os modelos estão em `src/office.cpp` |
| Letreiro e fonte da Estação | `src/aurora.cpp` |
| Placas das salas | `Build::signAt`, em `src/world.cpp` |
| Filtro de imagem | tabela `LV` em `Renderer::finish` (`src/render.cpp`) e `uFilt` em `FS_FINAL` (`src/shaders.hpp`) |
| Céu, sol, névoa e cor de uma época | `eraLook`, em `src/world.cpp` |
| Cartazes e placas | `src/textures.cpp` |
| Quadros com gente | `paintPortrait` (retrato do Dr. Ferraz) e `paintPhoto` (as quatro fotos), em `src/portraits.cpp`. A pessoa é um `Man`: lugar, para onde o corpo e a cabeça viram, onde fica cada punho e o sorriso. `man`, `valdir` e `rocket` são os modelos; `shoot` ilumina a cena; depois ela vira pincelada ou papel sépia. A moldura do retrato é `Props::giltFrame` |
| Porta da diretoria | eixo, altura e cor das dobradiças em `HINGE*` (`src/world.hpp`); a metade fixa está em `src/world.cpp` e a que gira é a peça `P_HINGE` |
| Cofre | os discos ficam em `State::disco` e são salvos ao sair. Quem gira o terceiro vê uma mancha de ferrugem, deixada pelo ponteiro, no número certo (`ST_SAFE`, em `Game::drawStation`): sem ela, perderia a pista |
| Regras dos puzzles | `Game::use`, em `src/game.cpp`, e `stationKey`, em `src/ui.cpp`; os do Cronotron em `src/puzzle.cpp` |
| A parada final | `src/rings.cpp`: `pullLever` (freio), `turnRing` (posição), `stepRings` (movimento e julgamento) e `pressButton`. A posição certa é `RING_SOL`, em `src/textures.hpp`. `State::stops` conta os anéis parados, de fora para dentro |
| Mesa de comando | `ctl` (lugar de cada controle), `consoleKey`, `consoleHover` e `consoleBoard`, em `src/rings.cpp`. Seta só muda `cursor`; valor só muda em `ok` |
| Freio, tinta e fiação | modelos em `src/brakes.cpp`: sapatas, hastes, risco, latas, painel grande, conduíte do botão e cabo verde |
| Painel do circuito de parada | `Game::circuit` (o que acende), em `src/rings.cpp`; desenho em `Props::stopBoard` e `boardPiece` (`src/brakes.cpp`); placas em `T_ANNUN` |
| Gaveteiro, bornes e fusíveis | `DRAWERS`, `BORNE`, `SCRAM` e `FUSE_A`, em `src/story.hpp`; telas em `Game::drawNewStation` |
| Fitas de áudio | falas em `TAPES` (`src/story.hpp`), lugar em `TAPE_AT` (`src/archive.hpp`), tom de voz por personagem em `Game::say` |
| Filmes | planos em `FILMS` (`src/films.cpp`), lugar em `FILM_AT` (`src/archive.hpp`), película em `uFilm` (`src/shaders.hpp`) |
| Arquivo da Lata | `Game::archive` e `Game::openEntry`, em `src/films.cpp` |
| Conversa do V.A.L.D.I.R. | `VALDIR_SAY`, em `src/story.hpp`. São histórias, nunca conselhos |
| Sons, ambientes e músicas | `src/audio.cpp` |
| Teclas, botões e valores padrão | `Config`, em `src/game.hpp`, e `Config::defaults`, em `src/game.cpp` |
| Controle | `src/gamepad.cpp` |
| Corpo, passada e sombra de quem joga | `src/body.cpp` |
| Mãos e o jeito de segurar cada objeto | `src/hands.cpp` |
| Alavanca da porta blindada | caixa em `Props::doorLever`, braço em `P_LEVER`; `Game::animate` desce o braço (`AN_LEVER`) e só então solta a porta (`AN_BLAST`) |
| Portas | posição de cada uma em `Game::dynList` (`src/game.cpp`). Nenhuma entra na parede: a blindada e as de correr andam na frente dela (trilhos em `Build::core` e `Build::slideTrack`), as de enrolar somem na caixa (`Build::rollBox`, uma régua por peça, `P_SLAT`) e a da diretoria gira na face de dentro. Folha nova: some meia parede (0,15 m), o batente (0,035 m) e o puxador antes de escolher o plano |
| Requisição de material | listas `MATERIAL`, `SETOR` e `CARIMBO` e o formato de `State::pedido` em `src/story.hpp`; tela em `Game::drawForm`, respostas em `Game::reply`, junta em `Game::usePump` (`src/puzzle.cpp`); guichê em `Props::formDesk` (`src/archive.cpp`) |
| Cartões do V.A.L.D.I.R. | tarefas em `TASK`, salas em `ROOMS` e regra em `cardOk`, tudo em `src/story.hpp`; tela em `Game::drawPunch`; a saída do cartão é `Game::punchStep` (tempos e sons) mais a peça `P_CARD` em `Game::puzzleItems`; entrega em `Game::talkValdir`. O efeito de cada cartão é lido de `State::prog` (tanque: `State::wet`; carro: `Build::carShow`) |
| Manual do V.A.L.D.I.R. | texto em `MANUAL_ROBO` (`src/story.hpp`), uma página por item, com a marcação explicada ali. A lista de tarefas sai de `TASK`. Tela em `Game::drawManual`; figuras `T_ROBO_FIG` e `T_ROBO_CAPA`; o livreto no chão é `Props::robotManual`. Todo papel com páginas entra em `Game::bookPages` |
| Fim do jogo | caminho da câmera na tabela `SAIDA` (`src/films.cpp`): instante, posição e para onde olha. Objetivo na tela em `Game::goal`. Duração dos créditos em `CRED_T` (`src/game.hpp`) e texto em `Game::drawCredits` |
| Relógios que andam e rádio de 1957 | `CLOCK_AT` em `src/archive.hpp`, `Game::clockMin` e `Game::turnDial` em `src/puzzle.cpp`. O atraso de cinco minutos vale em todo lugar: relógios, rádio e filme |
| Repouso dos anéis | `RING_SOL`, em `src/textures.hpp`. O risco pintado em 1957 se quebra e se junta sozinho a partir dele. `pullLever` nunca deixa um anel parar por sorte na posição certa |
| Itens nos bolsos | `Game::pockets` (`src/ui.cpp`) monta a lista, para a aba ITENS da Lata (`Game::itm` é a linha escolhida, `Game::wheel` anda por ela) e para a barra embaixo da tela (`Game::itemBar`). Item novo: um nome em `Item` (`src/game.hpp`) e um desenho em `itemIcon` |
| Legendas e vozes | `Audio::voice` devolve quanto a fala dura e `captionLines` (`src/panel.hpp`) solta as letras nesse tempo. Para calar alguém, use `Game::quiet`, que corta a legenda e a voz juntas. Limpar só `lines` deixa a voz sozinha |
| Animação do cartucho | tempos `CART_*` em `src/game.hpp`, `Game::insertCart` e `Game::viewModel` em `src/game.cpp`, tela em `Game::drawLata` |
| Raios de 1977 | `Game::storm`, em `src/game.cpp` (quando e onde), e `bolt`, em `src/shaders.hpp` (o desenho) |
| Buraco do ipê em 2240 | `Build::breach`, em `src/world.cpp` |
| Canteiro e mudas | `State::plant` em `src/world.hpp` (o que cada muda vira em cada época), `Game::useBed` em `src/game.cpp` (plantar, trocar, arrancar), `Build::bedPlant` em `src/world.cpp` (as plantas crescidas) e textos `BED_*` em `src/story.hpp` |
| Bancada da estufa | as mudas de 1957 são `Props::seedling`, as das outras épocas são `Props::potted`, em `src/garden.cpp`; `Game::dynList` põe os vasos e tira a planta que foi levada |
| Rabiscos à mão nas paredes | `hand`, em `src/textures.cpp` |

## Acrescentar um puzzle

1. Crie o campo no `State`, com comentário dizendo o que cada valor significa.
2. Inclua o campo na lista `ST_I` (inteiros) ou `ST_F` (decimais), em `src/game.cpp`. É ela que
   o save grava e lê.
3. Em `Game::signature`, inclua o campo nas épocas cujo cenário depende dele. Se faltar
   aqui, o cenário não é refeito e a mudança não aparece.
4. Em `src/world.cpp`, desenhe o resultado e registre a interação com `act(...)`.
   Se for uma ação nova, acrescente-a ao enum `Act`.
5. Trate a ação em `Game::use`.
6. Espalhe as pistas: pelo menos duas, em épocas e formas diferentes (papel, fita, filme, objeto). Nenhuma diz o que fazer.
7. Se a parada passar a depender do puzzle novo, ponha uma peça no painel grande (`BoardPiece`, em `src/world.hpp`) e acenda-a em `Game::circuit`.
8. Acrescente os passos em `tests/partida.txt`, inclusive a tentativa errada, e rode o teste.
9. Acrescente os textos novos em `src/lang_en.cpp` e rode `python3 tests/textos.py`.
10. Atualize `SOLUCAO.md`.

Os puzzles seguem quatro regras, tiradas de jogos parecidos:

- **O jogo não avisa.** Não há lista de objetivos (a única exceção é a conversa final, depois da vitória), e nenhum aparelho diz que falta algo. Quem joga vê o sintoma e deduz a causa.
- **Erro custa pouco.** Fusível queimado se pega outro, fio se muda de borne, braço que apanha volta sozinho. Nada trava a partida.
- **Resposta em conjunto.** A parada final só é julgada quando o botão é apertado, e cada erro falha de um jeito diferente (braço mole, pancada, recusa ou clique),
  não o valor certo. Assim não vale tentar um controle por vez.
- **A pista tem motivo para existir.** Ela está ali porque alguém trabalhou naquele lugar, e não para ajudar quem joga. Ninguém escreve a resposta na parede.
  A posição dos anéis só aparece quando o próprio jogador a marca, em 1957; a ordem das alavancas se vê no braço que bate. Antes de pôr uma pista, pergunte por que aquela pessoa a deixaria ali.

Prefira puzzles em que quem joga **muda o passado e vê o resultado**, como a requisição e o cartão do V.A.L.D.I.R. A resposta errada também muda o mundo, e o mundo
conta o que deu errado. E deixe pelo menos dois caminhos abertos ao mesmo tempo: o mapa do que depende do quê está em `SOLUCAO.md`.

## Acrescentar um papel para ler

1. Ponha o nome em `Note_` e o texto em `NOTES`, em `src/story.hpp`, sempre no fim: o save guarda a
   posição. Cabem 31 papéis em `s.notes`.
2. Coloque-o na sala com `note(...)` ou, se tiver modelo próprio, com `act(A_NOTE, id, ...)`. Os da história ficam todos
   em `Build::archive` (`src/archive.cpp`).
3. Papel conta o que alguém viu ou pensou. Não dá instrução a quem joga.

## Acrescentar uma fita ou um filme

- **Fita:** nome em `Tape_` e falas em `TAPES` (`src/story.hpp`, até oito por fita), lugar em `TAPE_AT` (`src/archive.hpp`). O gravador,
  os carretéis e a entrada no arquivo da Lata vêm sozinhos.
- **Filme:** nome em `Film_` e uma lista de planos em `FILMS` (`src/films.cpp`). Cada plano diz de onde a câmera sai, aonde chega, para
  onde olha, quanto dura e a legenda. O plano tem de durar mais que a fala (até 3,3 s). Só Esc, B ou o botão direito fecham o filme. Os planos são rodados no próprio cenário da época, no estado em que estiver a partida. Para
  escolher enquadramento, use `filme`, `plano` e `foto` no jogador automático.

## Acrescentar um objeto a uma sala

1. Escreva o modelo como um método de `Props`: origem no chão, frente para +z.
2. Coloque-o na função da sala, em `src/rooms.cpp`. `keep(id)` decide se ele ainda existe nas ruínas e `tilt(id)` entorta
   quadros; o mesmo `id` dá o mesmo resultado em 2089 e 2240.
3. Registre a colisão com `solid(...)` e confira que o caminho ficou livre: rode `tests/partida.txt`. As caixas de colisão
   são sempre retas: um objeto grande na diagonal precisa de `solidRing(...)`, que segue o contorno com caixas pequenas e preenche o miolo. O jogador
   sobe sozinho degraus de até 46 cm e não pula.
   Uma caixa só deixaria uma barreira invisível em volta dele. Uma forma curva pede faixas estreitas, como as do balcão da
   recepção, em `src/world.cpp`. Um objeto redondo usa `colR(base, raio, altura)`, como o reator: quem anda encosta no
   disco e desliza pela curva. Confira com `rodear`, em `tests/colisao.txt`.
4. Não ponha luzes novas dentro do prédio: o limite é de 24 por época e 1977 já usa 21. Use brilho
   próprio (`emis`), que entra na luz indireta.

Nas ruínas, `stands()` diz se a parede ainda existe naquele ponto e `roofed()`, se ainda há teto. Consulte os dois
antes de pendurar algo, senão o objeto flutua em 2089 e 2240.

### Fazer o objeto responder

- **Só examinar:** crie um `G_` em `src/toys.hpp`, uma linha em `GAGS` com as falas de cada época e chame `gag(...)`
  onde o objeto é colocado. As falas se alternam a cada uso. Não ponha resposta de puzzle nelas.
- **Ligar e desligar:** crie um `TOY_`, chame `toy(...)` e trate o liga e desliga em `Game::useToy`. A parte que gira ou
  desce é uma peça `P_` de `src/parts.cpp`, posicionada em `Game::toyItems`.

O estado das máquinas não vai para o save. Na mira, elas perdem para as interações dos puzzles.
Depois, rode `tests/salas.txt`: ele falha se algum objeto não puder ser mirado ou não tiver fala.

## Acrescentar uma opção

1. Crie o campo em `Config` (`src/game.hpp`) e inclua-o na lista `CFG`, em `src/game.cpp`.
2. Em `src/ui.cpp`, acrescente a opção em `SetId`, `FIELD` e `SET_NAME`, na mesma posição, e
   coloque-a em uma aba de `SET_TAB`.
3. Trate a mudança em `Game::adjust` e, se o valor não for Ligado/Desligado, em `Game::setValue`.

Os volumes e as sensibilidades são barras arrastáveis: `isBar` diz quais opções usam a barra, e `Game::dragBar`
muda o valor durante o arraste. Pelas setas, o volume anda de um em um; com o direcional
preso sobre uma barra (`Game::onBar`), a repetição é mais rápida. O "Voltar" não faz parte da lista da aba:
`Game::drawBack` o desenha no mesmo lugar nas quatro.

A mudança vale na hora, mas quem grava é a resposta à pergunta de saída. Ao abrir a tela, `cfg0` guarda uma cópia; `leaveCfg` compara as duas
e, se diferem, pergunta; `revertCfg` desfaz. Uma opção que precisa de mais que `applyGfx` e `applySound` para valer tem de ser tratada também
em `revertCfg`. Use `storeCfg` no lugar de `cfg.save`: dentro da tela ele não grava nada. Fechar a janela sem responder mantém o que estava salvo.

## Perguntar antes de fazer

`askOpen(ASK_...)` abre um quadro por cima do menu; `askText` diz o título, o aviso e os dois botões, e `askPick` faz o que foi escolhido, em
`src/ui.cpp`. Pergunta nova: um valor no enum de `src/game.hpp` e um caso em cada uma das duas. A resposta marcada ao abrir é sempre a que não
faz perder nada. ESC fecha a pergunta sem responder (`askPick(-1)`), e `setMode` também a fecha. Nos roteiros, `conferir pergunta` e `conferir resposta` (0 sim, 1 não). `conferir salvo_sombra 2` lê o
valor que está no arquivo de configurações; o nome depois de `salvo_` é o mesmo dos outros `conferir`.

## Idiomas

O texto em português, escrito onde é usado, é também a chave da tradução. `src/lang_en.cpp` é uma lista de pares:
o texto do código e o inglês. Quem desenha ou mede letras (`Canvas::text`, `Draw2D::text`, `textWidth`, `wrapText` e o letreiro)
já traduz sozinho.

**Texto novo ou mudado:** escreva em português no código, ponha o par em `src/lang_en.cpp` e rode `python3 tests/textos.py`. Ele
acusa texto sem par, par sem uso, par repetido e número diferente de `{}`, de `|` ou de linhas.

- Frase com partes que variam usa `trf("Plantar muda de {}", {nome})`. As partes também são traduzidas. Se a ordem muda no outro
  idioma, a tradução usa `{1}`, `{2}`. Não some pedaços de frase com `+`: a ordem das palavras muda de um idioma para o outro.
- Os rótulos das interações continuam em português por dentro. É por eles que `usar` e `rotulo` procuram, em qualquer idioma.
- O que o jogador escreveu fica dentro de um `KeepText`, que desliga a tradução.
- Nos cartazes e nas placas, uma tradução mais comprida é apertada até caber na largura do original. Isso vale para as letras de título
  (`fontDisp`). Nas miúdas, prefira uma tradução mais curta.
- Senhas, números e símbolos são os mesmos nos dois idiomas, para um puzzle não mudar de resposta. As palavras do Painel Valadão são
  sempre as inglesas, com sete letras.
- Nomes próprios ficam: Aurora, Valadão, Tião, V.A.L.D.I.R.

**O mundo fala inglês.** O que está escrito em um objeto usa `WORLD_LANG`, seja qual for o idioma dos menus. Quem desenha um objeto abre um
escopo: `InTongue` nas texturas e na malha (`makeTextures`, `buildEra`, `buildPart`), `WorldText` em papéis, painéis, tela da Lata e cartões
dos filmes. Dica de tecla e aviso, mesmo desenhados em cima de um painel, são o jogo falando: ficam em um `InTongue mine(lang)`. Por isso
trocar de idioma (`Game::setLang`) não refaz textura nem época.

**Ler** (`src/read.cpp`). `Game::readable` diz o que há para ler: papel, painel, tela da Lata ou placa. O texto não é escrito duas vezes:
`readFill` desenha o mesmo objeto de novo no idioma do jogo, com um `TextLog` aberto, que anota cada texto e onde ele ficou. `rowsOf` junta o
que está na mesma altura em uma linha. Papéis e livros usam direto o texto da nota.

- Placa ou cartaz novo já funciona, se for um `decal` com `M_DECAL`: `MeshB::decal` guarda o lugar dele em `EraWorld::signs`, e só ficam os que
  têm palavra. Número solto não conta, para o Ler não entregar uma senha riscada na parede.
- Conjunto de plaquetas que se lê de uma vez: acrescente um `Sign` do tamanho do conjunto, como em `Props::stopBoard`.
- Aparelho novo: desenhe dicas e avisos só quando `logging()` for falso, senão eles aparecem no quadro.

**Idioma novo:** acrescente-o em `Lang` e `LANG_NAME` (`src/lang.hpp`), crie a tabela ao lado de `src/lang_en.cpp` e escolha-a em
`find` (`src/lang.cpp`). As fontes embutidas só têm as letras do português e do inglês: outros acentos e o alfabeto russo pedem uma nova
rodada de `tools/bake_font.cpp`.

## Entrada

Teclado e mouse chegam por `Game::key` e `Game::mouseButton`; o controle, por `Game::joyEvent`.
Uma ação com tecla própria é um `Bind`: tem uma tecla em `Config::bind` e um botão em `Config::joy`.

- Nos menus e aparelhos o controle vira tecla: direcional são as setas, A é Enter, B é Esc.
  Por isso uma tela nova que funciona com setas, Enter e Esc já funciona no controle.
- `joyOn` diz qual foi o último usado. Dicas na tela usam `keyName(B_...)` para ações e
  `hintText("[SETAS] ... [ENTER] ...")` para telas, e os dois trocam o texto sozinhos.
- Os botões seguem a marca do controle, em `joyLabel`: desenho para Xbox e marcas desconhecidas, nome para
  PlayStation e Switch. Direcional e analógicos são desenhados em todas.
- Um botão desenhado é uma letra a mais no texto: `icon(IC_A) + " saltar"`. O desenho está em `Draw2D::button`
  (`src/icons.cpp`). Na tela da Lata ele sai na cor do texto. `keyTag` põe colchetes só quando é nome.

## Acrescentar uma época

O jogo tem quatro épocas para visitar e uma quinta, `EFIM`, que é o futuro consertado.
A parada certa leva a `EFIM`. Lá o jogo segue uma ordem só: objetivo na tela, conversa com o V.A.L.D.I.R., o filme `FM_SAIDA`, créditos sobre a última vista e menu. Depois disso, "Continuar" volta ao saguão de `EFIM`, antes da conversa.

1. `src/world.hpp`: enum `Era` e a tabela `ERA_YEAR`.
2. `src/world.cpp`: um caso em `eraLook` e as diferenças de cenário em `buildEra`.
3. `src/ui.cpp`: `ERA_SUB`, a ordem em `ORD`, os textos de `RECEP` e os laços que hoje contam
   até 4 na tela da Lata, que tem espaço para quatro anos.
4. `src/game.hpp` e `src/game.cpp`: a tecla de salto rápido (`B_E1` a `B_E4`), quando a época
   fica disponível e, se ela precisar de cartucho, a calibragem em `waveGoal`.
5. `src/audio.hpp` e `src/audio.cpp`: uma faixa no enum `Track` e um ambiente. Os vetores
   `amb` e `la` têm cinco posições fixas.

Ao carregar, `Game::load` confere se quem joga não ficou dentro de um objeto que mudou de lugar desde o save e, se ficou, usa o ponto livre mais perto na mesma sala.

O save guarda a época como número. Pôr a nova no meio do enum muda o significado dos saves antigos.

## Gráficos

| Etapa | O que faz |
|---|---|
| Luz indireta (`src/bake.cpp`) | traça raios na CPU e guarda a luz em uma grade de sondas |
| Geometria e sombras | sol com mapa de até 4096, lâmpadas com sombra em cubo |
| Iluminação | materiais, reflexos em tela, névoa com volume |
| Acabamento | antisserrilhado temporal, brilho, exposição automática, cor da época |
| Salto | troca de canal de TV analógica, com falhas de fita VHS |

O salto é a função `channel`, em `src/game.cpp`. Ela recebe o tempo desde o início e devolve quatro
forças: `stat` (chiado), `sync` (imagem inclinada e rasgada), `roll` (quadro rolando) e `tape` (cor
atrasada, fantasma e faixas de VHS). O desenho está em `FS_FINAL`. A época muda em `TV_CUT`, escondida
pelo chiado; por isso o chiado precisa estar no máximo nesse instante. O som é `S_CHANNEL`.

As opções de sombras, reflexos, névoa e oclusão entram por `Renderer::setQuality`.

### Sombra queimada na parede

A sombra de 2089, na sala do Cronotron, não é um decalque: decalque tem borda dura e fica atrás ou na frente da tinta.
`Look::burn` guarda o centro dela e a camada `T_BURN`, e o shader de geometria (`FS_GEO`) escurece a própria parede, com
faixa, reboco e tudo. Em `burnFigure`, em `src/textures.cpp`, o alfa é o quanto escurece, já com a penumbra, e o vermelho
é o clarão desbotado em volta. Só a parede de `x` igual ao do centro, com folga de 3 cm, recebe a sombra.

### Painéis de aparelho

Mostrador, luz, chave e carretel são peças, não desenho. Em `src/decor.cpp`: `gauge` faz um mostrador, `pilot` uma
luz-piloto, `dialPanel` o painel de seis mostradores e `brainPanel` a frente do Cérebro 57. Só a escala e o nome vêm de
textura (`T_DIALS`, com nove escalas, e `T_COMPUTER`). O brilho `em` igual a 0 apaga as luzes, e `old` tira mostradores,
vidros e carretéis nas ruínas.

### Corpo de quem joga

Fica em `src/body.cpp` e tem duas partes:

- `Game::stepBody` cuida da passada. O pé de apoio fica preso ao chão do mundo (`Foot`) e o outro vai até o próximo
  apoio. `stride` dá o tamanho do passo para cada velocidade. Quem muda o personagem de lugar de uma vez põe
  `bodyOk = false`, para os pés irem junto.
- `Game::poseBody` veste o corpo. As botas são peças prontas (`buildBoot`). Casaco, calça e mangas são panos
  refeitos a cada quadro por `Sew` e enviados por `GpuMesh::stream`. Casaco e calça só são refeitos quando se olha
  para baixo.

O braço é uma curva só (`Arm`), do ombro ao punho. Ela termina no eixo da mão, então a manga nunca se separa da luva.
Olhando para a frente, o cotovelo acompanha a câmera. Olhando para baixo, ele volta para o corpo (`carry`),
menos com a Lata erguida ou no encaixe do cartucho. Em qualquer caso, o pulso dobra no máximo uns 40 graus.
O campo de visão achata a mão (`viewBasis`), e a manga recebe o mesmo achatamento (`Sew::squash`).

As mãos ficam em `src/hands.cpp`. Cada pose (`HandPose`) é um campo de distância transformado em malha ao abrir o jogo.
Os dedos fecham até encostar no objeto. Para uma pose nova, descreva em `grasp` o objeto (`solid`), a posição do punho
(`at`) e onde o polegar encosta (`thumb`). As falanges do polegar são ovais (`oval`), com a unha para longe do objeto. Quem desenha a mão multiplica a matriz do objeto por `handAt(pose)`.

O corpo fica atrás dos olhos (`bodyBack`), um pouco mais quando o campo de visão é maior. A cabeça só existe para as
fotos por fora do comando `vista`.

A sombra de quem joga não usa mapa. `Game::poseBody` monta o corpo com até 20 cápsulas e `bodyVis`, em `FS_LIGHT`,
testa cada ponto contra elas na direção da luz. Vale para o sol e para as cinco lâmpadas que mais iluminam o corpo.
`DynItem::own` marca o que é de quem joga: 1 para as pernas, que só recebem sombra do tronco para cima, e 2 para as
mãos e a Lata, que não recebem nenhuma.

### Luzes especiais

- **Sirenes** (`Build::siren`): `cosO` abaixo de -1,2 diz a `lightAtt` que a luz clareia em volta e é mais forte
  para onde o refletor aponta. A cúpula que gira é `P_BEACON`. A grade é `P_GUARD`, sem sombra, para não riscar as paredes.
- **Lanterna** (`Light::lamp`): `lampBeam` desenha o facho, com miolo forte e borda suave. `Renderer::lampShadow` refaz o
  mapa de sombra dela a cada quadro, só enquanto está acesa. `Game::lampStep` ergue a mão, aperta o botão e só então
  acende. Também atrasa o facho em relação ao olhar e mede a distância do alvo, para enfraquecer de perto.
  `Game::lampLights` põe uma luz fraca no ponto atingido, que faz o papel da luz rebatida.

O filtro de imagem fica em `FS_FINAL`, depois da correção de cor. Blocos e linhas têm sempre um número
inteiro de pixels, para não formar ondas na tela. `FrameFx::fine` vai a 1 quando há algo para ler e tira
os blocos e o pontilhado.

Os shaders ficam todos em `src/shaders.hpp`. Um erro neles aparece no terminal ao abrir o jogo.

## Desempenho

O alvo é não passar de 5,5 ms por quadro em 1920x1080, o tempo de um monitor de 180 Hz.

- `MeshData::split` divide a época em pedaços, maiores longe da Estação, e `Renderer::drawChunks` só
  desenha os que aparecem na tela.
- As sombras das lâmpadas só são refeitas perto do que se mexeu (`EraGpu::moved`).
- Quando o estado muda, a época é remontada em outra thread (`Game::make`) e enviada à placa em partes
  (`Game::pumpBuild`). A luz indireta usa menos threads enquanto alguém joga (`gentle`).
- `Renderer::pace` impede a placa de acumular quadros e `Pace` (`src/pace.hpp`) alisa o tempo entre eles.
  Sem isso o jogo engasga com o FPS solto, mesmo com média alta.

Para medir, use `perfil`, `cadencia`, `percurso` e `refazer` no jogador automático.

## Estilo

Retrofuturismo dos anos 50: formas simples e arredondadas, cores de placa esmaltada, desgaste
conforme a época. Não busca fotorrealismo.

- **Tela verde é só na Crono-Lata.** Ela desenha em `d0`, com `Draw2D::term` ligado, e é a única
  que passa pelo filtro de tubo em `src/shaders.hpp`.
- Os aparelhos da Estação são desenhados em `Game::drawStation`, com papel, esmalte e latão.
  `Game::drawFaces` pinta os mesmos painéis parados, para quem olha de longe, sempre que o estado muda.
- Um aparelho novo precisa de um `ST_`, de uma textura `T_I_` e de uma linha em `drawFaces`.
- Superfícies curvas, como a lataria do carro, usam `Props::skin`: uma função que devolve o ponto
  para cada (u, v). Se a peça sair preta, o lado está invertido: troque `flip`.
- Tronco, galho e raiz usam `MeshB::limb`, um tubo contínuo que afina. Cilindros empilhados deixam fresta nas emendas.
- Depois de mexer em um modelo, fotografe de perto com o comando `retrato` do jogador automático.

## Som

Não há arquivos de áudio. `makeFx`, `makeAmb` e `makeTracks` geram tudo ao abrir. Cada efeito
tem quatro variações, para passos seguidos não soarem iguais.

O passo segue o piso exato debaixo do pé: `floorAt`, no fim de `src/world.cpp`, devolve linóleo, cerâmica,
madeira, tapete, metal, concreto, pedra, terra ou grama, e diz se há entulho ou folhas por cima.
`Game::footfall` toca o som. `Game::stepPh` conta os passos e comanda o som, o balanço da câmera e os pés,
então os três andam juntos. Quem mudar um piso em `buildEra` precisa mudar `floorAt` também.

O passo na cerâmica tem gerador próprio, `tileStep`: ruído filtrado, sem nota afinada, com calcanhar, sola rolando, ponta
e o eco curto da sala. `TILE_SHOES` guarda quatro opções e `TILE_PICK` diz qual o jogo usa; `./cronolata --passos PASTA`
grava as quatro para comparar.

Depois de mexer em sons, rode `./cronolata --som som.wav`. O comando avisa se algo ficou mudo
ou estourado e grava uma amostra para ouvir.

## Jogador automático

`--teste ROTEIRO` joga sem janela e sem som. Ele anda com as teclas, desvia da colisão real e mira
antes de usar, então pega porta trancada, objeto fora de alcance e puzzle sem saída.
Termina dizendo quantos comandos deram certo e quantos falharam.

| Comando | Efeito |
|---|---|
| `novo`, `continuar` | começa ou carrega a partida |
| `ir x z tolerância` | anda até o ponto |
| `barrado x z` | anda em linha reta por três segundos e falha se chegar ao ponto |
| `longe x z r` | falha se o jogador estiver a menos de `r` metros do ponto |
| `rodear x z raio` | anda contra um objeto redondo de 32 lados, reto e de través; falha se o jogador parar antes de encostar ou entrar nele |
| `segurar botão segundos` | com `--controle`, mantém um botão apertado |
| `olhar x y z` | mira em um ponto |
| `usar texto` | usa a interação cujo rótulo contém o texto |
| `rotulo texto` | falha se o rótulo que aparece na mira não contiver o texto |
| `mexer ano` | mira e usa cada objeto que se examina ou liga naquela época; falha se algum não responder |
| `saltar ano`, `saltar_nao ano` | salta, ou confere que o salto é recusado |
| `tecla A B ...` | aperta teclas |
| `clicar x y` | clica em um ponto da tela, com 1080 de altura |
| `modo nome` | abre `menu`, `pausa`, `config`, `teclas`, `bloco`, `creditos` ou `play` |
| `botao A B ...` | aperta botões do controle: `A B X Y LB RB LT RT L3 R3 VIEW MENU CIMA BAIXO ESQ DIR` |
| `eixo número valor segundos` | segura um analógico (0 e 1 esquerdo, 2 e 3 direito); com segundos negativos, não solta |
| `conectar`, `desconectar` | liga ou tira o controle virtual |
| `erguer`, `calibrar`, `baixar` | mexe na Lata; os dois primeiros esperam o cartucho terminar de entrar |
| `hackear`, `circuito`, `aneis a b c` | resolve o puzzle da tela aberta |
| `alavancas k…`, `aneis a b c` | na mesa de comando, só com as setas e o ENTER: puxa as alavancas nessa ordem (1 ALFA, 2 BETA, 3 GAMA) e gira os anéis já parados até essas posições |
| `requisicao m s c`, `cartao t s` | preenche e manda a requisição (material, setor e carimbo, pela posição nas listas, a partir de 0); perfura e retira o cartão (tarefa e sala, em número); com mais uma palavra no fim, não espera a animação |
| `gaveta n`, `borne n` | abre a gaveta n (de 0 a 19) ou liga o fio no borne n (de 1 a 6) |
| `filme n`, `plano n segundos` | abre um filme e vai direto a um plano, para fotografar |
| `mirar ano` | lista as interações daquela época que não têm lugar de onde usar |
| `conferir campo valor` | falha se o campo (do `State` ou da interface) não tiver esse valor; `parede` diz se a da diretoria está inteira em 2240; `icone` é o botão desenhado em "Usar" (-1 no teclado); `bolsos` é quantos itens a barra mostra; `perfurando` diz se o cartão ainda está saindo; `vaso1` a `vaso4` dizem se a planta está na bancada da estufa |
| `estado campo valor ...` | força um estado, para testar um trecho |
| `gravado campo valor ...` | escreve o save à mão, para testar com `continuar` um save de versão antiga |
| `foto nome` | grava uma imagem na pasta de saída |
| `piso ano x z nome` | confere qual piso o jogo reconhece naquele ponto |
| `raio` | adianta o relógio até o próximo raio forte de 1977 |
| `corpo ano x z giro distância giro inclinação nome` | fotografa por fora o corpo de quem joga, parado |
| `vista distância giro inclinação nome` | fotografa por fora o corpo como está naquele instante, andando ou parado |
| `idioma en`, `idioma pt` | troca de idioma; `conferir idioma n` diz qual está valendo (0 português, 1 inglês) |
| `trecho texto` | falha se o Ler não estiver aberto com esse texto; `leitura` escreve tudo o que ele mostra. `conferir lendo` e `conferir placa` dizem se ele está aberto e se há placa no meio da tela |
| `campo n` | muda o campo de visão |
| `pes mm` | falha se, desde o último `pes`, o pé de apoio escorregou ou a perna ficou curta mais que isso |
| `retrato ano x y z distância giro inclinação abertura nome` | fotografa um modelo de perto, sem mão nem interface |
| `lata x y [clique]` | leva o ponteiro do mouse a um ponto da tela da Lata (640 x 480); `arrastar x y` no lugar de `clique` segura e leva |
| `lata ondas` | calibra arrastando as barras com o mouse |
| `filtro n` | troca o filtro de imagem, de 0 a 3 |
| `medir` | mede o tempo por quadro |
| `perfil` | mede cada etapa do desenho |
| `cadencia n` | mede o intervalo entre n quadros, como o jogador sente |
| `percurso x z x z ...` | anda em linha reta pelos pontos e aponta o pior quadro e o lugar dele |
| `refazer ano` | remonta uma época em segundo plano e mede o pior quadro |
| `mapa ano` | lista as caixas de colisão (`C`) e as interações (`A`) da época |

Com `--controle`, o SDL cria um controle virtual e o jogador automático anda, mira a Lata, resolve os
painéis e salta por ele. `tecla` com setas, Enter, Esc e números também vira botão.

Os roteiros rodam em português. Com `--idioma en` no fim, rodam em inglês, e o teste falha se aparecer texto sem tradução.

O teste usa a pasta de saída para os saves, então não toca na partida de quem joga.

## Fontes

`src/font_data.inc` é gerado por `tools/bake_font.cpp` a partir de três fontes:

| Fonte | Função | Onde aparece |
|---|---|---|
| JetBrains Mono Bold | `fontMono` | só na tela da Crono-Lata |
| Noto Sans Black | `fontDisp` | títulos e placas |
| Noto Sans Medium | `fontUi` | menus, legendas, papéis e painéis |

Letra que falta em uma fonte, como as setas, vem da JetBrains Mono.
A licença está em [licencas/OFL-fontes.txt](../licencas/OFL-fontes.txt).
