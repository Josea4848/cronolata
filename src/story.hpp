// All the text of the game.
#pragma once
#include <string>
#include "world.hpp"
enum Look_ { K_CARRO57, K_CARRO77, K_CARRO89, K_CARRO40, K_GARAGEM57, K_GARAGEM77, K_GARAGEM89, K_GARAGEM40, K_GARAGEMF, K_FOGUETE, K_GUARITA, K_GUARITA77, K_ESQUELETO1, K_ESQUELETO2, K_ENTULHO, K_PORTALAB89, K_PORTADIR, K_PORTADIR77, K_PORTADIR89, K_BLAST77, K_BLAST89, K_OFI77, K_POSTER57, K_POSTER77, K_CODIGO, K_CALEND, K_RETRATO, K_RETRATO89, K_TROFEU, K_COFRE77, K_COFRE89, K_COFRE40, K_ANEL57, K_SOMBRA89, K_FUNGOS40, K_GERADOR, K_QUADRO, K_IPE77, K_IPE89, K_IPE40, K_IPEF, K_MUDAS, K_ESTUFA77, K_ESTUFA89, K_ESTUFA40, K_LOUSA, K_CAFE, K_CRONO57, K_CRONO89, K_CRONO40, K_BAIA77, K_GRAF, K_RELOGIO77, K_MAPA, K_PLACA, K_P_ATOMO, K_P_AMANHA, K_P_SEGURA, K_P_SODA, K_LEITOR, K_MAQUETE, K_VEND, K_MURAL, K_CEREBRO, K_SOLAR, K_LAGO, K_LAREIRA, K_LAREIRA89, K_LAREIRA40, K_BUSTO, K_CABECA, K_ORGANO, K_GLOBO, K_TELESC, K_VITROLA, K_PENDULO, K_PENDULO77, K_CADEIRA, K_DISCURSO, K_FOTOS, K_LUSTRE, K_FUSIVEL57, K_FUSIVEL77, K_FUSIVEL89, K_MANO57, K_MANO89, K_MANO77, K_P_HORA, K_P_AREIA, K_P_FESTA, K_CARRO40B, K_PLANTA, K_GUICHE77, K_GUICHE89, K_GUICHEF, K_PERF77, K_PERF89, K_BOMBA57, K_BOMBA89, K_ENTULHO40, K_REGADOR, K_HOLO, K_LOOKN };
static const char* const LOOKS[K_LOOKN] = {
    "Ford Átomo 57, em exposição: bolha de acrílico e zero cinto de segurança. O reator fica embaixo do banco das crianças.",
    "Vinte anos parado na base, de tanque cheio. Esta noite, o ponteiro do reator está subindo sozinho.",
    "Só lataria. O contador Geiger faz um barulho que lembra pipoca.",
    "Virou canteiro. Alguém rega.",
    "GARAGEM DA DIRETORIA. Cinco vagas: a do diretor, a do vice e três para visitas. Nenhuma para quem trabalha.",
    "O carro do diretor, atrás da grade. Motor ligado, porta aberta, ninguém dentro. Ele nem chegou a sair da vaga.",
    "A grade empenou e não abre mais. Lá dentro, dois carros esperam os donos há cento e doze anos.",
    "As raízes soldaram a grade. Um dos carros tem ninho no volante.",
    "Grade nova, trancada. O carrinho na tomada é de quem precisar. Tem uma vaga com o seu nome, escrito a lápis.",
    "\"AO INFINITO, MAS COM NOTA FISCAL\" — placa de inauguração do foguete.",
    "Livro de visitas da guarita. Última linha: \"23h40, Dra. Vaughn entrou correndo com uma lata de biscoito\".",
    "Livro de visitas da guarita. Última linha: \"23h40, Ted saiu com uma lata de biscoito. Destino: longe\".",
    "Morreu abraçado a uma lata de biscoito que apita. No crachá: TED, OFICINA.",
    "Está de jaleco da Aurora, com uma caneta e um cartucho nas mãos. Ficou no laboratório até o fim.",
    "Toneladas de laje. Nesta época não dá para passar.",
    "Entulho do chão ao teto. O laboratório fica do outro lado, mas hoje não dá para passar por aqui.",
    "DIRETORIA. Trancada por dentro. O Dr. Fairfax não confia em ninguém, nem na maçaneta.",
    "Persiana de contenção baixada. Nem com maçarico.",
    "A porta da diretoria virou uma peça só com o batente. Ferrugem é uma cola muito boa.",
    "PORTA BLINDADA, sessenta centímetros de aço. Nenhuma maçaneta, nenhum botão, nenhuma fresta.",
    "Sessenta centímetros de aço fundidos no batente. O Clarão fechou esta porta para sempre.",
    "OFICINA: persiana de contenção baixada. Deste lado não há botão, só a marca de onde ele deveria estar.",
    "Cartaz da Cereja Atômica, torto e com cola demais.",
    "Vinte anos de sol e o cartaz nem levantou a ponta.",
    "O cartaz caiu. Alguém usava esta parede de caderno.",
    "Maio de 1957. Alguém circulou um dia com tanta força que marcou a folha de junho.",
    "Dr. Ambrose Fairfax, por Dr. Ambrose Fairfax. Aparafusado na parede, nos quatro cantos.",
    "O retrato despencou e quebrou o nariz. Na parede atrás dele, alguém fez onze riscos com um prego e assinou: T.",
    "Congresso de Cronofísica. A Dra. Iris fez o trabalho, o Dr. Fairfax fez o discurso, e o troféu ficou com o discurso.",
    "Aberto e vazio. Pela poeira, faz muito tempo.",
    "Um bloco de ferrugem em forma de cofre.",
    "Uma família de sapos mora no cofre. Melhor não incomodar.",
    "Planta do Cronotron, folha 7 de 31. Desenho da Dra. Iris, carimbo do Dr. Fairfax.",
    "O Clarão queimou uma sombra na parede. É de alguém de jaleco, com o braço esticado para a mesa do botão.",
    "Fungos que brilham no escuro. Gostam da parede porque ela ainda está morna.",
    "Turbogerador TG-3. Um adesivo diz: \"se parar de fazer barulho, corra\".",
    "O contorno de cada ferramenta, pintado na madeira. Um bilhete: \"A quem levou o alicate: a casa agradece a devolução\".",
    "Um ipê de vinte anos, em flor, alheio ao alarme.",
    "O tronco está carbonizado, mas tem um broto verde na base. Teimoso.",
    "O ipê tem quase trezentos anos e nunca ouviu um não.",
    "O ipê da Aurora. Está em todos os cartões-postais.",
    "Mudas do Jasper: samambaia, manacá, comigo-ninguém-pode e ipê, cada uma com a sua etiqueta.",
    "O sistema de irrigação disparou com o alarme. As plantas são as únicas calmas aqui.",
    "Terra seca e ferros retorcidos. Nada cresce em 2089. Quase nada.",
    "A estufa venceu. Ela agora é do tamanho do vale.",
    "Letra da Dra. Iris. Debaixo da última linha, a giz vermelho: \"NÃO APAGAR. NEM VOCÊ, FAIRFAX\".",
    "Café de 1957. Ainda quente. É a melhor coisa que você já cheirou na vida.",
    "Os três anéis já subiram e descansam nas travas amarelas. Cada um tem doze cintas, todas iguais.",
    "O que sobrou do Cronotron. O chão ainda brilha, e o seu relógio anda para trás perto dele.",
    "Os anéis viraram treliça de trepadeira. O lugar mais perigoso do mundo agora tem borboletas.",
    "A baia está vazia. Na ficha: \"CF-1 nº 001, retirada em 1957. Reposição: solicitada\". A palavra \"solicitada\" aparece onze vezes.",
    "\"O TEMPO NÃO PASSA. ELE FICA.\" Pichação recente, de no máximo cinquenta anos.",
    "23h47. O ponteiro treme, mas não avança.",
    "Rede Aurora: um pontinho vermelho na serra. Era para ser a primeira de quarenta estações.",
    "\"Aqui, em 1977, nada aconteceu.\" É a placa mais bonita que você já leu.",
    "ÁTOMO AMIGO: \"luz, calor e progresso no seu lar\". As letras miúdas listam quarenta exceções.",
    "O AMANHÃ JÁ TEM ENDEREÇO. É aqui mesmo. O foguete do cartaz é o mesmo do jardim, só que voando.",
    "Aviso da comissão de segurança. Alguém riscou o \"dever cumprido\" a lápis. Parece coisa da Dra. Iris.",
    "CEREJA ATÔMICA, \"feita na serra, com gás\". Não diz qual gás.",
    "Leitor de microfilme da recepção. A tela fica virada para quem atende.",
    "A estação inteira em miniatura. Olhando bem de perto, dá para ver uma maquete dentro da maquete.",
    "Cereja Atômica, estupidamente gelada. A máquina só aceita moedas de 1957 e não dá troco de outros anos.",
    "Mural: baile na véspera da inauguração, rifa de um relógio parado, e alguém perdeu a quarta-feira.",
    "CÉREBRO 57: quatro armários, duas fitas e menos memória do que um bilhete na geladeira.",
    "Relógio de sol. O único da estação que nunca precisou de conserto, e o único que ninguém consulta.",
    "O espelho-d'água do jardim reflete o céu da época em que você está. Tem relógio que nem isso consegue.",
    "Lareira de pedra da serra. Em cima, uma fila de prêmios de Melhor Diretor da Estação. Nunca houve outro candidato.",
    "Cinza fria. Alguém queimou aqui os prêmios de Melhor Diretor e, depois, as cadeiras.",
    "A última brasa apagou há mais de um século. Hoje quem mora aqui é uma samambaia.",
    "Dr. Ambrose Fairfax em bronze. O escultor pediu para não assinar.",
    "A cabeça do V.A.L.D.I.R. I, empalhada com algodão e jornal. O V.A.L.D.I.R. atual não entra nesta sala.",
    "Organograma da estação. Todas as setas saem do Dr. Fairfax, e quase todas voltam para ele.",
    "Globo terrestre. Abre ao meio e guarda conhaque. A geografia ficou em segundo plano.",
    "Telescópio de latão, apontado para a serra. O Dr. Fairfax desistiu das estrelas: elas não obedecem.",
    "Vitrola hi-fi. No prato, \"Grandes Discursos do Dr. Fairfax\", lado A. O lado B são os aplausos.",
    "Relógio de pêndulo, herança de família. Uma etiqueta: \"Neste ninguém mexe. Jasper: acertar os outros por ele, toda segunda\".",
    "23h47. O pêndulo parou inclinado, no meio do caminho, e não cai.",
    "As cadeiras das visitas são dez centímetros mais baixas. Alguém serrou as pernas com muito capricho.",
    "O discurso de amanhã, com fita e tudo. A Dra. Iris é citada na penúltima página, logo depois do estacionamento.",
    "Nas fotos, o Dr. Fairfax corta a fita, cumprimenta alguém muito parecido com o Dr. Fairfax, ensina o robô e explica o foguete.",
    "O lustre caiu bem em cima do tapete. Pelo menos acertou o centro.",
    "Caixa de fusível do tanque, nova em folha. A tampa está lacrada até a inauguração.",
    "O vidro do fusível está preto por dentro. A etiqueta também não escapou.",
    "Uma caixa de ferrugem com dois contatos.",
    "Três manômetros grandes, três canos, três volantes. O cheiro é de tinta fresca.",
    "Os três ponteiros grandes caíram e estão no fundo dos mostradores.",
    "Vácuo do núcleo, bombas A, B e C. Os três ponteiros não estão de acordo.",
    "\"Hora certa é a hora da casa.\" O relógio do cartaz tem o bigode do Dr. Fairfax.",
    "Areias Negras, 1953. Turistas se enterravam nessa areia para curar reumatismo. A Dra. Iris levou um balde para casa.",
    "O convite da festa de vinte anos. Alguém escreveu a lápis, embaixo: \"e quem fica de plantão?\"",
    "Só lataria e ferrugem. O contador Geiger já nem se dá ao trabalho.",
    "Planta da casa, com as salas numeradas. \"Em caso de incêndio, mantenha a calma e siga para o pátio.\"",
    "O guichê das requisições. O bloco acabou em 1971. Alguém pediu outro, em papel de pão.",
    "O guichê das requisições. Sobrou o barbante da caneta. A caneta já tinha sumido muito antes.",
    "O guichê das requisições. Hoje tudo se resolve na hora, mas mantiveram a fila, por carinho.",
    "A perfuradora de cartões do CÉREBRO 57. A gaveta de cartões em branco está vazia desde a crise do papel.",
    "A perfuradora travou no meio de um cartão. Ninguém nunca vai saber que ordem era aquela.",
    "Uma junta de borracha entre dois flanges, com plaqueta. Ainda tem cheiro de pneu novo.",
    "Dois flanges soldados pela ferrugem. Da borracha, nem o cheiro.",
    "O que sobrou da marquise. Alguém abriu passagem até a porta, pedra por pedra, e empilhou tudo por tamanho.",
    "Regador que voa, na tomada. Os outros dois estão de serviço. A plaquinha diz: \"Jasper 1, 2 e 3\".",
    "Um globo de luz, sem fio e sem manivela. Dá vontade de girar com o dedo.",
};
enum Note_ { N_TIAO, N_RECEP, N_CELULA, N_TANQUE, N_IRIS77, N_IRISLOG, N_FAIRFAX, N_CRONO, N_VALDIR40, N_PEND, N_LIVRO, N_BORNES, N_JORNAL, N_MANUAL, N_CADERNO, N_MINIST, N_COMISSAO, N_CAPELA, N_CARTA, N_RESPOSTA, N_ROBO, N_NOTES };  // the order is written to the saved game: a new paper goes at the end
inline bool isManual(int n) { for (int k : {N_CELULA, N_TANQUE, N_CRONO, N_LIVRO, N_BORNES, N_MANUAL, N_ROBO}) if (k == n) return true; return false; }  // what explains how something works; the rest are letters, notes and newspapers
struct NoteText { const char* title; const char* body; };
static const NoteText NOTES[N_NOTES] = {
    {"Bilhete do Ted (2089)", "Se você achou esta lata: não é biscoito. É a máquina da doutora Iris. Ela salta no TEMPO, mas não no ESPAÇO: você sai no mesmo lugar, em outro ano.\nEu tentei consertar o Clarão e não deu. Tenta você. - Ted"},
    {"Memorando da recepção (1957)", "A TODOS: agradeço a quem cobriu os rabiscos do Dr. Fairfax no saguão antes da festa. Ficou torto, mas ficou. Da próxima vez, dou um caderno para ele.\nO telegrama da capital confirma: vem um representante do ministério. O ministro mandou lembranças.\n- Nancy, recepção"},
    {"Folha da célula de fusão (1957)", "Massa: 9 kg. Vida útil em serviço: 20 anos. Em repouso, perde menos de meio por cento ao ano.\nGuardar em chumbo, espessura mínima de 40 mm.\nNão submeter a deslocamento temporal. A massa perde a referência e chega antes de ter saído. (Ver ata do acidente com o bule.)\nTrava da baia: alimentada pela rede da oficina, saída TRAVA."},
    {"Folha do tanque de cristal (1957)", "Meio: solução de tório a 37 graus. Taxa de crescimento: 1 mm por década. Não há como apressar. Já tentamos.\nMínimo para sustentar a fase do Cronotron: 28 mm. O cristal entregue para a inauguração tem 9. (A diretoria pede que este parágrafo não entre no discurso.)\nO meio evapora. Completar com água todo dia, até o risco. Fora d'água, o cristal para de crescer.\nO vidro não resiste a onda de choque. Blindagem: circuito 7, comando pelo painel do laboratório."},
    {"Bilhete da Dra. Iris (1977)", "Ted, guardei o cartucho de 2240. Não vou escrever onde, porque o Fairfax lê bilhete dos outros. Digamos que está na gaveta que você batizou.\nPerguntei ao Fairfax pela última semente. Ele a trancou em 57, com medo de que eu usasse. Vinte anos. Ela já teria dois milímetros.\n- I."},
    {"Registro da Dra. Iris, 23h31 (1977)", "O Fairfax ligou o Cronotron para a festa dos vinte anos. Com a célula de 1957, que nunca trocaram. Com o cristal de 1957, que não teve tempo de crescer.\nDaqui de cima já não dá para desligar. Só pela manobra de parada, lá embaixo, com tudo no lugar.\nMinha mão está tremendo demais para escrever. Gravei o resto em fita."},
    {"Leitor do Dr. Fairfax (1957)", "Três números que ninguém descobre e eu não esqueço.\nO dia em que o país vai decorar o meu nome.\nO congresso que falta na minha estante.\nO último eu nem tiro do lugar. Quem é que vai desconfiar?"},
    {"Placa do Cronotron (1957)", "CRONOTRON AURORA. Três anéis concêntricos, ALFA, BETA e GAMA, sustentam a fase do núcleo. ALFA por dentro, GAMA por fora.\nEm repouso, a máquina não gasta nada, não faz nada e não oferece risco nenhum. (A diretoria pede que esta linha seja retirada.)"},
    {"Memória do V.A.L.D.I.R. (2240)", "Dia 103.369 de espera. Reguei o carro. Conversei com as plantas. Continuo guardando a frase que preparei para quando a visita da lata verde voltar. Não vou estragar a surpresa.\nTemperatura agradável. Nenhum visitante. Amanhã eu tento de novo."},
    {"Pendências para amanhã (1957)", "Zeke, montagem.\n[x] Pintar a base, com a marca\n[x] Trocar a junta da bomba C. Ela é maior que as outras duas, a J-12 dança dentro\n[x] Subir os anéis, deixar no repouso e travar\n[  ] Pintar uma marca nos anéis. São doze cintas iguais em cada um, alguém ainda vai se perder\n[  ] Pôr nome nos bornes do bastidor. Por ora só têm cor. A tabela ficou na oficina.\n[  ] Botão vermelho das mesas: a ponta já sai no bastidor, falta emendar. Acabou o fio. O Dr. Fairfax disse que pode ficar para depois da festa.\n[  ] Achar meu alicate"},
    // Book: name and text of each plant, on alternating lines; the last line is the pencil scribble in the margin
    // One plant per line: name|text|handwritten note (may be missing). Four per double page, in alphabetical order, like the drawings T_HERBAL and T_HERB2 to 4.
    {"Plantas da Serra", "Araucária|Copa em forma de taça, lá no alto. Há pé macho e pé fêmea: sem os dois por perto, não tem pinhão. Gosta de frio.|Sombra ela dá. Pinha na cabeça também. - J.\nBromélia|Mora no galho das outras plantas sem roubar nada. Guarda água da chuva no miolo das folhas.|Na da janela mora uma perereca. Pedir licença antes de regar. - J.\nCambuci|O fruto é verde, azedo e tem forma de disco voador. A flor é branca. Boa para quintal e para licor.|\nComigo-ninguém-pode|Folha linda, seiva tóxica. Longe de crianças, cachorros e diretores curiosos. Raiz curta.|O Dr. Fairfax perguntou se dá chá. - I.\nEmbaúba|O tronco é oco e mora formiga dentro. Cresce depressa: onde a mata caiu, é das primeiras a voltar.|Encostei uma vez. Uma. - J.\nFigueira-mata-pau|Nasce no alto de outra árvore, desce a raiz até o chão e abraça a dona da casa. No fim, sobra só o abraço.|Igual a certas comissões. - I.\nIpê-amarelo|Cresce devagar e vive séculos. A raiz engrossa sem pressa nenhuma e não aceita desvio. Plante em campo aberto.|Minha tia plantou um na porta de casa. Hoje ela mora em outra. - I.\nJabuticabeira|A fruta nasce grudada no tronco. Quem planta a semente espera muitos anos pela primeira. Gosta de água.|Plantei a minha em 1951. Sigo esperando. - J.\nJequitibá-rosa|Uma das maiores árvores desta mata: passa dos quarenta metros. Antes de plantar, pense onde vai pôr a sombra.|\nJuçara|Palmeira de um tronco só. Tirou o palmito, acabou a palmeira. O fruto roxo é do sabiá e do tucano.|Quem cortar uma vai se ver comigo. - J.\nManacá-da-serra|A flor abre branca, fica rosa e termina roxa. Porte médio. Fica bem em jardim pequeno.|Três cores no mesmo pé, e sem reunião. - I.\nOrquídea|Vive nos galhos, com a raiz no ar. Não é parasita: só gosta da vista. Floresce uma vez por ano.|\nQuaresmeira|Flor roxa, na época da Quaresma. Copa redonda e raiz comportada: vai bem em calçada.|Confundem com o manacá. Todo ano. - J.\nSamambaia|Gosta de sombra e de umidade. Raiz rasa: passa a vida inteira em um vaso e não reclama.|A da recepção sou eu que rego. - J.\nSamambaiaçu|Samambaia com tronco. Cresce muito devagar. Do tronco dela se faz vaso de xaxim, o que é uma maldade.|\nTaquara|Bambu da serra. Passa uns trinta anos sem flor; quando floresce, morre e cobre o chão de semente.|Se florir, guardar o milho. Vem rato. - J."},
    {"Bornes do bastidor (1957)", "Cópia única. Não tirar da oficina. - Zeke\nAMARELO: sirene geral\nPRETO: cafeteira da diretoria\nVERDE: freio dos anéis\nAZUL: campainha do almoço\nBRANCO: luz da sala\nVERMELHO: bomba do espelho-d'água\nObs.: o Dr. Fairfax perguntou por que o vermelho não é o importante. Porque acabou o fio vermelho grosso."},
    {"Gazeta da Serra, 18 de maio de 1977", "LUZ VERDE NA SERRA DA AURORA\nMoradores de três municípios viram a noite de segunda-feira virar dia. Vidros quebraram a doze quilômetros.\nOs sismógrafos da capital registraram um único tremor, pouco antes da meia-noite.\nUm antigo vigia da estação garante que foi às 23h47, hora em que parou o relógio que ele achou no entulho. \"Os da casa sempre andaram todos juntos\", diz ele. O Observatório preferiu não comentar."},
    {"Operação do Cronotron (1977)", "PARTIDA. Ver o filme de treinamento nº 3. Não vale decorar pela metade.\nPARADA. É a partida de trás para a frente, uma alavanca por anel. Depois, os três em repouso.\nEXECUÇÃO. O console prepara. Quem executa é o botão vermelho, e ele trava a máquina do jeito que ela estiver.\nOBSERVAÇÃO. Parado não é repouso. Quem quiser saber a diferença, pergunte à montagem.\nDÚVIDAS. Chamar o Zeke."},
    {"Caderno da Dra. Iris (1953 a 1957)", "1953. A areia preta do litoral queima filme fotográfico dentro da gaveta. É o tório, disso todo mundo sabe. Mas no meio dela há um grão que não queima nada. Ele some, e volta.\n1954. Guardei o grão numa lata de biscoito para não perder. A lata sumiu da mesa por quatro segundos e voltou morna.\n1955. Testei caixa de chumbo, de vidro e de charuto. Só a de biscoito funciona. Não sei por quê, e não vou mexer.\n1956. O Fairfax arranjou verba para fazer uma do tamanho de um prédio. Falei que prédio não cabe no bolso. Ele anotou, e depois riscou."},
    {"Carta do ministério (1956)", "Ilmo. Sr. Dr. Fairfax: a verba está aprovada. Por décadas este país vendeu areia de tório a preço de areia. Está na hora de fazer alguma coisa com ela aqui mesmo.\nPedimos que a estação seja inaugurada em maio de 1957, antes do reator da capital.\nPedimos também que o senhor explique, em uma página, o que a máquina faz. A explicação anterior tinha quarenta páginas, e nenhuma dizia."},
    {"Relatório da comissão (1977, com tarjas)", "1. A célula em uso era a original. Constam onze pedidos de troca, todos devolvidos por ██████ com o despacho \"aguarda verba\".\n2. O operador confiou na lâmpada verde do vácuo. A lâmpada mostra a ordem dada à válvula. Ninguém verificou se a válvula obedeceu.\n3. O botão de emergência foi apertado onze vezes. Não estava ligado a ██████.\n4. O paradeiro da Dra. ██████ é desconhecido.\nCONCLUSÃO: ninguém teve culpa, e a culpa foi do ██████."},
    {"Recorte de jornal, 1931", "IPÊ DERRUBA CAPELA. A parede do altar da capela de Santa Rita, de pedra e com meio metro de espessura, caiu na terça-feira.\nO engenheiro culpou a chuva. O padre mostrou o ipê que o primeiro vigário plantou ao lado, há mais de duzentos anos.\nNinguém se feriu. O ipê passa bem."},
    {"Carta do Ted para a Dra. Iris", "Doutora, a lata me trouxe longe demais. Voltei e tentei onze vezes. A célula morreu na minha mão no primeiro salto. O botão não estava ligado em nada, e fio que é bom, em 77, não tinha. No fim a senhora sumiu, e eu também não estou grande coisa.\nVou deixar a lata ligada perto da portaria, apitando. Quem tiver ouvido bom vai achar.\nO seu biscoito acabou. Desculpe. - Ted"},
    {"Resposta do almoxarifado (1977)", ""},  // the text depends on what was requested: Game::reply, in src/puzzle.cpp
    {"Manual do V.A.L.D.I.R. (1957)", ""},  // the text is in MANUAL_ROBO
};

// ---------------------------------------------------------------- Recordings
// They play on the Tin while the player walks. Rule: whoever speaks tells what they saw, never what to do.
enum Tape_ { TP_IRIS54, TP_OFICINA, TP_FAIRFAX, TP_2312, TP_2331, TP_JASPER, TP_NANCY, TP_VALDIR, TP_N };
struct TapeLine { const char *who, *text; };
struct TapeText { const char* title; TapeLine l[8]; };
static const TapeText TAPES[TP_N] = {
    {"Iris, laboratório, 1954", {{"IRIS", "Três de agosto de cinquenta e quatro, teste doze. Tenho aqui uma lata de biscoito e... ainda vazia."}, {"IRIS", "Ligando. ... Ué, cadê a lata?"}, {"IRIS", "Vamos, conta os segundos. Um... dois... três... quatro."}, {"IRIS", "Voltou! E está morna, e tem... tem uma coisa aqui dentro. É um biscoito!"}, {"IRIS", "Não contar ao Fairfax. Ele vai querer fazer uma grande."}}},
    {"Iris e Ted, oficina, 1957", {{"TED", "Sabe, doutora, a senhora bem que podia ter escolhido uma caixa mais bonita."}, {"IRIS", "Para alguém roubar? Lata de biscoito ninguém rouba, Ted. No máximo, alguém abre."}, {"TED", "É justo. E a válvula, de onde veio?"}, {"IRIS", "Do rádio da minha mãe, se quer saber. Não, não mexa! Ela procura a válvula até hoje."}, {"TED", "Hum. E como é que ela... quer dizer, como é que ela sabe pra onde ir?"}, {"IRIS", "Bom... cada ano tem uma onda só dele. Sem o cartucho... aquele ano nem existe."}}},
    {"Dr. Fairfax, ditado, 1957", {{"FAIRFAX", "Bem, memorando. A Dra. Vaughn pede mais seis meses. Negado. A capital vai ligar o reator dela este ano, e eu não nasci para chegar em segundo."}, {"FAIRFAX", "Pede também que o botão vermelho seja ligado antes da festa, e eu respondi que o botão é para a fotografia."}, {"FAIRFAX", "Novo parágrafo. Acertar os relógios da estação pelo da minha sala. É herança de família."}, {"FAIRFAX", "Hum... pensando bem, risque a parte dos seis meses."}}},
    {"Sala do Cronotron, 1977, 23h12", {{"OPERADOR", "Doutor? Doutor, a célula está com dezenove por cento!"}, {"FAIRFAX", "Ora, aguentou vinte anos, aguenta uma fotografia."}, {"OPERADOR", "Sim, senhor, mas eu... o ponteiro do vácuo não me agrada!"}, {"FAIRFAX", "A lâmpada está verde?"}, {"OPERADOR", "Bom, está, sim, mas..."}, {"FAIRFAX", "Então está verde. Ligue."}}},
    {"Iris, 1977, 23h31", {{"IRIS", "Certo. São vinte e três e trinta e um pelo relógio daqui. E o Fairfax... saiu para tomar um ar."}, {"IRIS", "Olhei os anéis pelo visor. Nenhum dos três está onde o Zeke prendeu, em cinquenta e sete."}, {"IRIS", "E eu que achava feias aquelas travas amarelas. Hoje eu dava um braço por elas."}, {"IRIS", "Certo. Então... vou descer."}}},
    {"Jasper e Iris, estufa, 1957", {{"JASPER", "Sabe, planta não tem pressa, doutora. Quem tem pressa é gente."}, {"IRIS", "Hum. E os seus relógios, Jasper?"}, {"JASPER", "Ah, relógio eu acerto toda segunda, pelo da sala do doutor. Porque é o mais bonito."}, {"IRIS", "Sim, mas... ele está certo?"}, {"JASPER", "Bom... bonito ele é."}}},
    {"Nancy, portaria, 1977, 23h40", {{"NANCY", "Ei, Ted... aonde vai com essa lata de biscoito?"}, {"TED", "Longe, Nancy. O mais longe que ela for."}, {"NANCY", "Mas e... hum. Vai chover, sabia?"}, {"TED", "Vai pra casa, Nancy. Leva o Zeke, leva... leva todo mundo."}, {"NANCY", "E a... e a doutora Iris? Onde ela está?"}, {"TED", "A doutora desceu."}}},
    {"V.A.L.D.I.R., dia 74.000", {{"V.A.L.D.I.R.", "Dia setenta e quatro mil. Hoje caiu a última porta do saguão. Agora a visita nem precisa bater."}, {"V.A.L.D.I.R.", "Contei os azulejos do laboratório. Contei de novo, de trás para a frente. Deu o mesmo número. Foi um bom dia."}, {"V.A.L.D.I.R.", "Treinei a frase. São três palavras. Está ficando boa."}}},
};

// ---------------------------------------------------------------- Workshop drawer cabinet (4 columns by 5 rows)
const float ARRIVE_DARK = 12.95f, ARRIVE_END = 13.7f;  // arrival by car, in seconds: when the picture is dark, before the boots reach the gate, and when the game begins
enum Film_ { FM_CINE, FM_TREINO, FM_VALDIR, FM_N, FM_SAIDA = FM_N, FM_CHEGADA };  /* the way out, at the end of the game, and the arrival, at the start, do not go into the Tin's archive */  // script and shots in src/films.cpp
enum Drawer_ { DW_FUSE = 4, DW_WIRE = 8, DW_GUARDA = 16, DW_N = 20 };
struct DrawerText { const char *name, *y57, *y77; };
static const DrawerText DRAWERS[DW_N] = {
    {"PARAFUSOS", "De todos os tamanhos, menos o que se procura.", "Sobraram os tortos."},
    {"PORCAS", "Nenhuma serve nos parafusos da gaveta ao lado.", "Continuam não servindo."},
    {"ARRUELAS", "Muitas. Gaveta de arruela nunca acaba.", "Parece que aumentaram."},
    {"REBITES", "Um punhado, embrulhado em jornal de 1955.", "O jornal ainda está aqui. Os rebites, não."},
    {"FUSÍVEIS", "", "Vazia. Só ficou o papel, com as marcas dos fusíveis."},
    {"VÁLVULAS", "Falta uma. No lugar, um recibo: \"levei uma, para o rádio. I.\"", "Cacos finos de vidro."},
    {"LÂMPADAS", "Só verdes.", "Só verdes, e todas queimadas."},
    {"RELÉS", "Novos, cada um na sua caixinha.", "Tlec. Um deles ainda responde quando você fala."},
    {"FIO", "", "Um carretel sem fio nenhum."},
    {"SOLDA", "Dois rolos e uma queimadura antiga na madeira.", "Dos dois rolos, só sobrou um pingo."},
    {"FITA ISOLANTE", "Resolve quase tudo. É o que diz a tampa.", "O rolo grudou inteiro."},
    {"MOLAS", "Uma delas foge assim que você abre.", "A que fugiu não voltou."},
    {"CHAVES", "Dezesseis chaves e nenhuma etiqueta.", "Quinze chaves."},
    {"BOTÕES", "De máquina e de camisa, misturados.", "Só de camisa."},
    {"COLA", "Cola industrial, a lata grande. Já usaram bastante.", "Endureceu com o pincel dentro."},
    {"PILHAS", "Novas.", "Vazaram em cima da ficha de garantia."},
    {"NÃO SEI, MAS GUARDA", "Uma manivela, três peças de alguma coisa e um dente de leite.", "Uma manivela, três peças de alguma coisa e um dente de leite."},
    {"DO FAIRFAX", "Um pente e a conta de um palanque desmontável.", "O pente."},
    {"LIXAS", "Da fina à furiosa.", "Todas lisas."},
    {"VAZIA", "Tem um parafuso dentro.", "Agora está vazia."},
};
static const int FUSE_A[3] = {5, 15, 30};
static const char* const BORNE[6] = {"AMARELO", "PRETO", "VERDE", "AZUL", "BRANCO", "VERMELHO"};
// What the red button does in 1977 when it is wired to the wrong terminal (and to the right one, with the wrong maneuver)
static const char* const SCRAM[6] = {"A sirene, que já estava tocando, passa a tocar com convicção.", "Lá na diretoria, uma cafeteira de 1957 começa a passar café.", "", "Toca a campainha do almoço. Ninguém desce.", "As luzes da sala piscam, pedem desculpas e voltam.", "Lá fora, em plena tempestade, a bomba do espelho-d'água liga."};

// ---------------------------------------------------------------- V.A.L.D.I.R.: conversation, not advice. One line at a time, round and round.
static const char* const VALDIR_SAY[4][6] = {
    {"Meu relógio interno discorda dos relógios da parede. Reclamei na manutenção. Concluíram que o errado sou eu.", "Toda manhã alguém me põe um cartão furado, e eu cumpro. O de hoje manda regar o pátio. No pátio só tem o carro. Reguei o carro.", "O Dr. Fairfax pediu que eu aprendesse a aplaudir. Já sei aplaudir. Só falta a ocasião.", "A Dra. Iris vive de café e biscoito. Nunca vejo a lata chegar. Quando olho, ela já está em cima da mesa.", "O Jasper diz que sou como as plantas dele: fico parado e presto atenção.", "O Zeke diz que amanhã pinta os anéis. Ele diz isso desde abril."},
    {"O Dr. Fairfax saiu para tomar um ar às 23h18. Já deve ter tomado bastante.", "Faz tempo que ninguém troca o meu cartão. Continuo cumprindo o último, sem reclamar. Aliás, onde se reclama?", "O painel grande da sala do Cronotron é obra do Zeke. Vidro, lâmpada e boa vontade. Só acende o que está inteiro.", "A Dra. Iris desceu e pediu que eu não fosse atrás. Foi a pior ordem que já me deram.", "Estou gravando tudo com o meu olho bom. Um dia alguém vai querer ver.", "Os relógios da parede dizem uma coisa e eu digo outra. Hoje isso está me incomodando mais do que de costume."},
    {"Bzzt... gravei tudo... mas não consigo... mostrar... falta... sol...", "Bzzt... o Ted... passou aqui... várias vezes... sempre... mais velho...", "Bzzt... ainda cumpro... o cartão... de manhã... cedinho...", "Bzzt... esta noite... ventou... dentro de mim...", "Bzzt... ainda sei... a frase...", "Bzzt..."},
    {"Agora o sol bate aqui o dia inteiro. Bateria cheia. Cento e cinquenta anos atrás eu teria dado um olho por isso. Dei, aliás.", "O último cartão que recebi é de 1957. Diz \"todo dia\". Não diz até quando.", "Os vaga-lumes acendem às seis e onze. São mais pontuais do que qualquer relógio que já houve aqui.", "Ninguém me perguntou nada em duzentos anos. Fiquei com muita resposta guardada.", "Os sapos do cofre têm nome. O maior é o Doutor.", "Se você encontrar a Dra. Iris, diga que eu não fui atrás. Diga também que me arrependi."}};

// ---------------------------------------------------------------- Garden bed and seedlings (indices: Muda and era)
static const char* const MUDA_NAME[MU_N] = {"", "ipê", "samambaia", "manacá", "comigo-ninguém-pode"};
static const int BENCH[4] = {MU_DUMB, MU_FERN, MU_IPE, MU_MANACA};  // order of the pots on the greenhouse bench
static const char* const MUDA_TAKE[MU_N] = {"", "Na etiqueta: \"ipê-amarelo\". Por enquanto, cabe no bolso.", "Na etiqueta: \"samambaia\". Leve, macia e sem ambição nenhuma.", "Na etiqueta: \"manacá-da-serra\". Já tem flores de três cores.", "Na etiqueta: \"comigo-ninguém-pode\". Melhor lavar as mãos depois."};
static const char* const BED_EMPTY[4] = {"Canteiro novo, terra adubada. Ainda não escolheram o que plantar.", "Vinte anos e ninguém escolheu. Terra seca e uma bituca.", "O canteiro do saguão, só poeira. Ninguém nunca plantou nada aqui.", "O canteiro do saguão. O mato entrou pelo teto, mas aqui ninguém plantou nada."};
static const char* const BED_PUT[4] = {"Plantado. Ficou bonito. Agora é ver o que o tempo faz.", "Plantado, com o alarme tocando e vinte anos de atraso.", "Terra seca e nenhuma chuva à vista. Plantado mesmo assim.", "Plantado. Agora é só esperar uns trezentos anos."};
// Planted in 1957, seen in 1977, 2089 and 2240
static const char* const BED_GROWN[MU_N][3] = {{"", "", ""}, {"", "", ""},
    {"Samambaias enormes e felizes.", "O Clarão secou as samambaias.", "As samambaias voltaram e tomaram o canteiro. Mais do que isso, não quiseram."},
    {"Um manacá florido: branco, rosa e roxo no mesmo galho.", "Um manacá seco.", "O manacá rebrotou e floresce todo ano, sem nunca passar do canteiro."},
    {"As comigo-ninguém-pode dobraram de tamanho.", "As comigo-ninguém-pode passaram pelo Clarão como quem passa por uma garoa.", "Folhas do tamanho de um guarda-chuva. Com elas, realmente, ninguém pôde."}};
static const char* const BED_LATE77 = "Um graveto queimado. A muda foi plantada no dia do acidente e não passou da primeira noite.";
static const char* const BED_TOUGH77 = "A comigo-ninguém-pode sobreviveu ao acidente. Ninguém se surpreendeu.";
static const char* const BED_LATE89 = "Um graveto seco. Muda nenhuma vinga na terra de 2089.";

// ---------------------------------------------------------------- Material requisition: sent in 1957, answered by 1977
static const char* const MATERIAL[6] = {"Junta J-10", "Junta J-12", "Junta J-14", "Junta J-16", "Café em pó, 1 kg", "Clipes, 1 caixa"};
// s.pedido: 0 nothing; otherwise 1 + item, plus PED_PEGO once the parcel has been opened. Only signed requisitions leave the counter, and everything goes to the workshop.
enum { PED_PEGO = 512 };
const float FORM_Y = 206, FORM_DY = 130;  // rows of the form, on a face of 832 x 624 (Game::drawForm)
inline int pedMat(int p) { return (p - 1) % 8; }
inline bool pedOk(int p) { return p && pedMat(p) < 4; }  // a gasket: the parcel reached the workshop
inline bool pedPego(int p) { return p && ((p - 1) & PED_PEGO); }

// ---------------------------------------------------------------- V.A.L.D.I.R.'s cards: one row of holes for the task, another for the room (8 4 2 1)
static const char* const TASK[8][2] = {{"", ""}, {"Encerar", "Encerei"}, {"Arejar", "Arejei"}, {"Vigiar", "Vigiei"}, {"Espanar", "Espanei"}, {"Varrer", "Varri"}, {"Regar", "Reguei"}, {"Enfeitar", "Enfeitei"}};  // the number is the one in the manual; Water has to stay 6 (State::wet and saved games)
static const char* const ROOMS[8] = {"", "o saguão", "o laboratório", "a oficina", "a diretoria", "a estufa", "o pátio", "a sala do Cronotron"};  // the numbers are those of the floor plan on the lobby wall (T_PLANTA)
inline const char* taskSay(int code) { const int t = code >> 4; return t >= 1 && t <= 7 ? TASK[t][0] : nullptr; }
inline const char* taskDid(int code) { return TASK[code >> 4 & 7][1]; }
inline bool cardOk(int code) { const int r = code & 15; return taskSay(code) && r >= 1 && r <= 7; }
// V.A.L.D.I.R.'s manual, one page per text. Start of the line: '#' title, '!' figure (R robot, C card, T list of TASK), '~' in pencil, "n|" numbered item.
static const char* const MANUAL_ROBO[4] = {
    "#1. Apresentação\nParabéns. A sua repartição acaba de receber um V.A.L.D.I.R.: Veículo Autônomo de Limpeza, Diplomacia, Inspeção e Recepção. A jardinagem veio depois e não coube no nome.\nPesa 140 quilos e anda a passo de visita. Recarrega ao sol, de preferência perto de uma janela. Com a bateria cheia, não precisa de mais nada. Nem de companhia, embora prefira.\nConversa com qualquer pessoa. Nos primeiros dias fala pouco. Aproveite.\nTem relógio próprio e não deixa ninguém acertar.\n~Quem deixou isto no chão da oficina de novo? - Nancy",
    "#2. Conheça o seu V.A.L.D.I.R.\n!R\n1|Antena. Não pendurar chapéu.\n2|Olhos. Enxergam no escuro e gravam o que veem.\n3|Braços. Levantam trinta quilos ou um regador cheio.\n4|Leitor de cartões. Manter longe de café.\n5|Rodas. Não sobem escada. Ele já foi avisado e tenta mesmo assim.",
    "#3. O cartão de ordens\nO V.A.L.D.I.R. cumpre um cartão por vez, todo dia, até receber outro. Não pergunta por quê.\n!C\nCada fileira é um número em código binário. Casa furada vale um, casa sem furo vale zero. Lê-se da esquerda para a direita.\nO cartão é furado na perfuradora do laboratório e entregue a ele em mãos.",
    "#4. Tarefas e salas\n!T\nPara a sala, use o número que está na planta da casa, na parede do saguão.\nCartão com número que não existe não estraga o aparelho. Ele guarda de lembrança.\n~A tarefa 7 ele faz sem cartão, todo fim de ano. Ninguém pediu. - Zeke"};
