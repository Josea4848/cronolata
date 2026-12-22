# Guia do código

Para jogar, veja o [README](../README.md). Este guia é para quem vai mexer no jogo.

## A ideia central

O cenário de cada época é calculado do zero a partir de duas coisas: a época e o `State`.

```
buildEra(época, State) -> malha, colisão, luzes, interações, telas, partículas
```

O `State` (em `src/world.hpp`) é tudo o que o jogador já mudou, e é só isso que vai para o save.
Por isso uma ação em 1957 aparece em 2240 sem código especial: o construtor de 2240 olha
`s.sapling` e decide se existe um ipê.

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
| Textos dos painéis e leitores | `src/ui.cpp` |
| Salas e objetos do cenário | `src/world.cpp` (móveis reutilizáveis em `src/props.cpp`) |
| Céu, sol, névoa e cor de uma época | `eraLook`, em `src/world.cpp` |
| Cartazes e placas | `src/textures.cpp` |
| Regras dos puzzles | `Game::use`, em `src/game.cpp`, e `stationKey`, em `src/ui.cpp` |
| Objetivos do diário e dicas do robô | `Game::tasks` e `Game::hint`, em `src/game.cpp` |
| Sons, ambientes e músicas | `src/audio.cpp` |
| Teclas e opções padrão | `Config`, em `src/game.hpp`, e `src/ui.cpp` |

## Acrescentar um puzzle

1. Crie o campo no `State`, com comentário dizendo o que cada valor significa.
2. Inclua o campo na lista `ST_I` (inteiros) ou `ST_F` (decimais), em `src/game.cpp`. É ela que
   o save grava e lê.
3. Em `Game::signature`, inclua o campo nas épocas cujo cenário depende dele. Se faltar
   aqui, o cenário não é refeito e a mudança não aparece.
4. Em `src/world.cpp`, desenhe o resultado e registre a interação com `act(...)`.
   Se for uma ação nova, acrescente-a ao enum `Act`.
5. Trate a ação em `Game::use`.
6. Acrescente o objetivo em `Game::tasks` e a dica em `Game::hint`.
7. Acrescente os passos em `tests/partida.txt` e rode o teste.

## Acrescentar uma época

O jogo tem quatro épocas para visitar e uma quinta, `EFIM`, que é o futuro consertado.

1. `src/world.hpp`: enum `Era` e a tabela `ERA_YEAR`.
2. `src/world.cpp`: um caso em `eraLook` e as diferenças de cenário em `buildEra`.
3. `src/ui.cpp`: `ERA_SUB`, a ordem em `ORD`, os textos de `RECEP` e os laços que hoje contam
   até 4 na tela da Lata, que tem espaço para quatro anos.
4. `src/game.hpp` e `src/game.cpp`: a tecla de salto rápido (`B_E1` a `B_E4`), quando a época
   fica disponível e, se ela precisar de cartucho, a calibragem em `waveGoal`.
5. `src/audio.hpp` e `src/audio.cpp`: uma faixa no enum `Track` e um ambiente. Os vetores
   `amb` e `la` têm cinco posições fixas.

O save guarda a época como número. Pôr a nova no meio do enum muda o significado dos saves antigos.

## Gráficos

| Etapa | O que faz |
|---|---|
| Luz indireta (`src/bake.cpp`) | traça raios na CPU e guarda a luz em uma grade de sondas |
| Geometria e sombras | sol com mapa de 4096, lâmpadas com sombra em cubo |
| Iluminação | materiais, reflexos em tela, névoa com volume |
| Acabamento | antisserrilhado temporal, brilho, exposição automática, cor da época |
| Salto | esfera que troca uma época pela outra, com chiado e imagem rolando |

Os shaders ficam todos em `src/shaders.hpp`. Um erro neles aparece no terminal ao abrir o jogo.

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
- Depois de mexer em um modelo, fotografe de perto com o comando `retrato` do jogador automático.

## Som

Não há arquivos de áudio. `makeFx`, `makeAmb` e `makeTracks` geram tudo ao abrir. Cada efeito
tem quatro variações, para passos seguidos não soarem iguais. O passo é escolhido em
`src/game.cpp` conforme a sala e a época: azulejo, madeira, metal, terra, mato ou entulho.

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
| `olhar x y z` | mira em um ponto |
| `usar texto` | usa a interação cujo rótulo contém o texto |
| `saltar ano`, `saltar_nao ano` | salta, ou confere que o salto é recusado |
| `tecla A B ...` | aperta teclas |
| `erguer`, `calibrar`, `baixar` | mexe na Lata |
| `hackear`, `circuito`, `aneis a b c` | resolve o puzzle da tela aberta |
| `conferir campo valor` | falha se o `State` não tiver esse valor |
| `estado campo valor ...` | força um estado, para testar um trecho |
| `foto nome` | grava uma imagem na pasta de saída |
| `retrato ano x y z distância giro inclinação abertura nome` | fotografa um modelo de perto, sem mão nem interface |
| `medir` | mede o tempo por quadro |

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
