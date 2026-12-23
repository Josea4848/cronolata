// Todo o texto do jogo.
#pragma once
#include <string>
#include "world.hpp"
enum Look_ { K_CARRO57, K_CARRO77, K_CARRO89, K_CARRO40, K_GARAGEM57, K_GARAGEM77, K_GARAGEM89, K_GARAGEM40, K_GARAGEMF, K_FOGUETE, K_GUARITA, K_ESQUELETO1, K_ESQUELETO2, K_ENTULHO, K_PORTALAB89, K_PORTADIR, K_PORTADIR77, K_PORTADIR89, K_BLAST77, K_BLAST89, K_OFI77, K_POSTER57, K_POSTER77, K_CODIGO, K_CALEND, K_RETRATO, K_RETRATO89, K_TROFEU, K_COFRE77, K_COFRE89, K_COFRE40, K_ANEL57, K_ANEL89, K_ANEL40, K_GERADOR, K_QUADRO, K_IPE77, K_IPE89, K_IPE40, K_IPEF, K_MUDAS, K_ESTUFA77, K_ESTUFA89, K_ESTUFA40, K_LOUSA, K_CAFE, K_CRONO57, K_CRONO89, K_CRONO40, K_BAIA77, K_GRAF, K_RELOGIO77, K_MAPA, K_PLACA, K_P_ATOMO, K_P_AMANHA, K_P_SEGURA, K_P_VALDIR, K_P_GUARANA, K_LEITOR, K_MAQUETE, K_VEND, K_MURAL, K_CEREBRO, K_SOLAR, K_LAGO, K_LAREIRA, K_LAREIRA89, K_LAREIRA40, K_BUSTO, K_CABECA, K_ORGANO, K_GLOBO, K_TELESC, K_VITROLA, K_PENDULO, K_PENDULO77, K_CADEIRA, K_DISCURSO, K_FOTOS, K_LUSTRE, K_LOOKN };
static const char* const LOOKS[K_LOOKN] = {
    "Ford Átomo 57, em exposição: bolha de acrílico e zero cinto de segurança. O reator fica embaixo do banco das crianças.",
    "Vinte anos parado na base, de tanque cheio. Esta noite o mostrador do reator está subindo sozinho.",
    "Só lataria. O contador Geiger faz um barulho que lembra pipoca.",
    "Virou jardineira. Alguém rega.",
    "GARAGEM DA DIRETORIA. Cinco vagas: a do diretor, a do vice e três para visitas. Nenhuma para quem trabalha.",
    "O carro do diretor, atrás da grade. Motor ligado, porta aberta, ninguém dentro. Ele nem chegou a sair da vaga.",
    "A grade empenou e não abre mais. Lá dentro, dois carros esperam os donos há cento e doze anos.",
    "As raízes soldaram a grade. Um dos carros tem ninho no volante.",
    "Grade nova, trancada. Tem uma vaga com o seu nome, escrito a lápis.",
    "\"AO INFINITO, MAS COM NOTA FISCAL\" — placa de inauguração do foguete.",
    "Livro de visitas da guarita. Última linha: \"23h40, Dra. Valadão entrou correndo com uma lata de biscoito\".",
    "Morreu abraçado a uma lata de biscoito que apita. No crachá: TIÃO, OFICINA. Ele tentou levar a máquina para longe.",
    "Jaleco da Aurora, uma caneta e um cartucho nas mãos. Ficou no laboratório até o fim.",
    "Toneladas de laje. Nesta época não dá para passar.",
    "Entulho do chão ao teto. O laboratório fica do outro lado, mas não por aqui, não hoje.",
    "DIRETORIA. Trancada por dentro. O Dr. Ferraz não confia em ninguém, nem na maçaneta.",
    "Persiana de contenção baixada. Nem com maçarico.",
    "A porta da diretoria virou uma peça só com o batente. Ferrugem é uma cola muito boa.",
    "PORTA BLINDADA. \"Em caso de contenção, abre somente POR DENTRO.\" Se ao menos desse para já estar lá dentro...",
    "Sessenta centímetros de aço fundidos no batente. O Clarão fechou esta porta para sempre.",
    "OFICINA: persiana de contenção baixada. O botão de abrir fica do lado de dentro. Ótimo projeto.",
    "Guaraná Atômico, colado com cola industrial. Tem alguma coisa escrita na parede por trás, mas o cartaz só sai com o tempo.",
    "O cartaz segue firme depois de vinte anos. Essa cola é boa mesmo. Só mais um século e ele cai.",
    "O cartaz caiu. O Dr. Ferraz usava a parede de caderno: contas, lembretes, uma gravata. Ele também desenhava mal, mas dá para reconhecer uma chave.",
    "Maio de 1957. O dia 17 está circulado: INAUGURAÇÃO.",
    "Dr. Anselmo Ferraz, por Dr. Anselmo Ferraz. O quadro está aparafusado na parede. Quem aparafusa um quadro?",
    "O retrato despencou. Alguém riscou o reboco com um prego e escondeu tudo atrás do próprio rosto. O tempo apagou metade. De perto, com luz, ainda se lê.",
    "\"42º Congresso de Cronofísica\". O diretor ganhou mesmo. A Dra. Íris fez o trabalho e ele fez o discurso.",
    "O cofre está aberto e vazio. Quem pegou o conteúdo chegou antes. Vinte anos antes.",
    "Um bloco de ferrugem em forma de cofre.",
    "Uma família de sapos mora no cofre. Melhor não incomodar.",
    "Planta do Cronotron. Anel ALFA: o ponteiro marca a posição de repouso, como num relógio.",
    "O Clarão queimou a sombra do anel BETA na parede, congelada na posição em que ele parou.",
    "Fungos luminosos cresceram onde o anel GAMA encostou. O desenho ficou perfeito, ponteiro e tudo.",
    "Turbogerador TG-3. Um adesivo diz: \"se parar de fazer barulho, corra\".",
    "Desenhos de circuito e um bilhete: \"Tião, a trava da célula só solta com o quadro de força ligado. Assinado: Tião\".",
    "Um ipê de vinte anos, florido em pleno alarme. Alguém plantou isto aqui em 1957.",
    "O tronco está carbonizado, mas tem um broto verde na base. Teimoso.",
    "O ipê tem quase trezentos anos. As raízes derrubaram a parede da diretoria sem pressa nenhuma.",
    "O ipê da Aurora. Está em todos os cartões-postais.",
    "Mudas do seu Jurandir: samambaia, manacá, comigo-ninguém-pode e ipê. Quem quiser saber a diferença, que leia o livro.",
    "O sistema de irrigação disparou com o alarme. As plantas são as únicas calmas aqui.",
    "Terra seca e ferros retorcidos. Nada cresce em 2089. Quase nada.",
    "A estufa venceu. Ela agora é do tamanho do vale.",
    "\"cristal: 1 mm por década (!!)\". Para um cristal adulto, alguém teria de esperar uns 280 anos.",
    "Café de 1957. Ainda quente. É a melhor coisa que você já cheirou na vida.",
    "O Cronotron em montagem: base, trilhos e muita fita amarela. Inaugura amanhã, funciona daqui a vinte anos.",
    "O que sobrou do Cronotron. O chão ainda brilha, e o seu relógio anda para trás perto dele.",
    "Os anéis viraram treliça de trepadeira. O lugar mais perigoso do mundo agora tem borboletas.",
    "A baia da célula está vazia e a trava, derretida. Só havia uma célula, a de 1957.",
    "\"O TEMPO NÃO PASSA. ELE FICA.\" Pichação recente, de no máximo cinquenta anos.",
    "23h47. O ponteiro treme, mas não avança. Enquanto a Lata estiver ligada, este minuto não acaba.",
    "Rede Aurora: um pontinho vermelho na serra. Era para ser a primeira de quarenta estações.",
    "\"Aqui, em 1977, nada aconteceu.\" É a placa mais bonita que você já leu.",
    "ÁTOMO AMIGO: \"luz, calor e progresso no seu lar\". A letrinha embaixo lista quarenta exceções.",
    "O AMANHÃ JÁ TEM ENDEREÇO. É aqui mesmo. O foguete do cartaz é o mesmo do jardim, só que voando.",
    "NÃO SALTE NO TEMPO SEM CAPACETE. Aviso da CIPA. Você olha para a Lata. A Lata não vem com capacete.",
    "V.A.L.D.I.R. sorrindo em litogravura. \"Pergunte! Ele adora ajudar.\" Ele adora mesmo.",
    "GUARANÁ ATÔMICO, \"agora com 3% mais isótopos\". Ninguém pediu os outros 97%.",
    "Leitor de microfilme da recepção. A tela fica virada para quem atende: dá para passar por trás do balcão.",
    "A estação inteira em miniatura. Olhando bem de perto, dá para ver uma maquete dentro da maquete.",
    "Guaraná Atômico, estupidamente gelado. Só aceita moeda de 1957 e não devolve troco de outros anos.",
    "Mural: baile na véspera da inauguração, rifa de um relógio parado, e alguém perdeu a quarta-feira.",
    "CÉREBRO 57: quatro armários, duas fitas e menos memória do que um bilhete na geladeira.",
    "Relógio de sol. O único da estação que nunca precisou de conserto, e o único que ninguém consulta.",
    "O espelho-d'água do jardim. Reflete o céu da época em que você está, o que já é mais do que muito relógio faz.",
    "Lareira de pedra da serra. Em cima, uma fila de prêmios de Melhor Diretor da Estação. Nunca houve outro candidato.",
    "Cinza fria. Alguém queimou aqui os prêmios de Melhor Diretor e, depois, as cadeiras.",
    "A última brasa apagou há mais de um século. Hoje quem mora aqui é uma samambaia.",
    "Dr. Anselmo Ferraz em bronze. O escultor pediu para não assinar.",
    "A cabeça do V.A.L.D.I.R. I, empalhada com algodão e jornal. O V.A.L.D.I.R. atual não entra nesta sala.",
    "Organograma da estação. Todas as setas saem do Dr. Ferraz, e quase todas voltam para ele.",
    "Globo terrestre. Abre ao meio e guarda conhaque. A geografia ficou em segundo plano.",
    "Telescópio de latão, apontado para a serra. O Dr. Ferraz desistiu das estrelas: elas não obedecem.",
    "Vitrola hi-fi. No prato, \"Grandes Discursos do Dr. Ferraz\", lado A. O lado B são os aplausos.",
    "Relógio de pêndulo, cinco minutos atrasado. Os outros relógios da estação foram acertados por ele.",
    "23h47. O pêndulo parou inclinado, no meio do caminho, e não cai.",
    "As cadeiras das visitas são dez centímetros mais baixas. Alguém serrou as pernas com muito capricho.",
    "O discurso de amanhã, com fita e tudo. A Dra. Íris é citada na penúltima página, logo depois do estacionamento.",
    "Dr. Ferraz corta a fita, cumprimenta alguém muito parecido com o Dr. Ferraz, ensina o robô e explica o foguete.",
    "O lustre caiu bem em cima do tapete. Pelo menos acertou o centro.",
};
enum Note_ { N_TIAO, N_RECEP, N_CELULA, N_TANQUE, N_IRIS77, N_IRISLOG, N_FERRAZ, N_CRONO, N_VALDIR40, N_CAPS, N_LIVRO, N_NOTES };
struct NoteText { const char* title; const char* body; };
static const NoteText NOTES[N_NOTES] = {
    {"Bilhete do Tião (2089)", "Se você achou esta lata: não é biscoito. É a máquina da doutora Íris. Ela salta no TEMPO, mas não no ESPAÇO: você sai no mesmo lugar, em outro ano. Porta fechada hoje pode estar aberta em 1957. Parede de ontem pode não existir amanhã.\nEu tentei consertar o Clarão e não deu. Tenta você. - Tião"},
    {"Memorando da recepção (1957)", "A TODOS: o Dr. Ferraz esqueceu DE NOVO o código do laboratório e escreveu na parede do saguão, ao lado da porta. Mandei colar um cartaz de guaraná por cima. Quem precisar do código, pergunte à Dra. Íris. Quem arrancar o cartaz, paga o cartaz.\n- Neide, recepção"},
    {"Manual da célula de fusão (1957)", "CÉLULA DE FUSÃO CF-1. Peso: 9 kg. Massa instável.\nATENÇÃO: a célula NÃO PODE atravessar um salto temporal nas suas mãos. Se ela precisa chegar a outra época, que espere quieta dentro de CHUMBO, do jeito antigo: um dia por vez.\nLiberação da trava: ligar o QUADRO DE FORÇA da oficina."},
    {"Tanque de crescimento (1957)", "Coloque a SEMENTE DE CRISTAL no tanque. Crescimento: 1 mm por década. Um CRISTAL DE FASE adulto leva perto de 280 anos.\nO tanque aguenta quase tudo, menos uma explosão. Para isso existe a BLINDAGEM, comandada pelo painel do laboratório."},
    {"Bilhete da Dra. Íris (1977)", "Tião, escondi aqui o cartucho de 2240. Se a contenção falhar, o único cristal grande o bastante vai estar lá na frente, no futuro. A única semente está no cofre do Ferraz, na diretoria.\nEle nunca deixou ninguém entrar. Se um dia aquela parede cair, eu dou uma festa. - Í."},
    {"Registro da Dra. Íris, 23h31 (1977)", "Ferraz ligou o Cronotron antes da hora. Os anéis perderam o ponto e às 23h47 tudo vai pelos ares. Para estabilizar eu preciso de três coisas que não tenho:\n1. CÉLULA DE FUSÃO nova, de 1957.\n2. CRISTAL DE FASE adulto. Só no futuro.\n3. As posições dos três ANÉIS. Cada uma ficou registrada na sala do Cronotron numa época: ALFA em 1957, BETA em 2089, GAMA em 2240."},
    {"Leitor do Dr. Ferraz (1957)", "COMBINAÇÃO DO COFRE (para eu não esquecer):\n1º número: o dia da INAUGURAÇÃO. Está no calendário.\n2º número: o do CONGRESSO que ainda vou ganhar. A Íris garante que ganho antes de 1977.\n3º número: gravei na parede ATRÁS DE MIM MESMO. Só cai se eu cair."},
    {"Placa do Cronotron (1957)", "CRONOTRON AURORA. Três anéis concêntricos, ALFA, BETA e GAMA, mantêm a fase do núcleo. Fora de posição, o núcleo perde a noção do tempo. O tempo, por sua vez, perde a paciência."},
    {"Memória do V.A.L.D.I.R. (2240)", "Dia 103.369 de espera. Reguei o carro. Conversei com as plantas. Continuo guardando a frase que preparei para quando a visita da lata verde voltar. Não vou estragar a surpresa.\nTemperatura agradável. Nenhum visitante. Amanhã eu tento de novo."},
    {"Cápsula do tempo", "CÁPSULA DO TEMPO DA ESTAÇÃO AURORA. Chumbo de 40 mm. O que entrar aqui em 1957 chega ao futuro do jeito antigo: esperando."},
    // Livro: nome e texto de cada planta, em linhas alternadas; a última linha é o rabisco a lápis na margem
    {"Plantas da Serra", "Samambaia\nGosta de sombra e de umidade. Raiz rasa: passa a vida inteira em um vaso e não reclama.\nManacá-da-serra\nA flor abre branca, fica rosa e termina roxa. Porte médio e raiz comportada: pode morar perto de casa.\nComigo-ninguém-pode\nFolha linda, seiva tóxica. Longe de crianças, cachorros e diretores curiosos. Raiz curta.\nIpê-amarelo\nCresce devagar e vive séculos. A raiz engrossa sem pressa e empurra o que houver no caminho: calçada, muro, alicerce. Plante em campo aberto.\nParede também? - Í."},
};

// ---------------------------------------------------------------- Canteiro e mudas (índices: Muda e época)
static const char* const MUDA_NAME[MU_N] = {"", "ipê", "samambaia", "manacá", "comigo-ninguém-pode"};
static const int BENCH[4] = {MU_DUMB, MU_FERN, MU_IPE, MU_MANACA};  // ordem dos vasos na bancada da estufa
static const char* const MUDA_TAKE[MU_N] = {"", "Uma etiqueta de barbante: \"ipê-amarelo\". Por enquanto cabe no bolso.", "Uma etiqueta de barbante: \"samambaia\". Leve, macia e sem ambição nenhuma.", "Uma etiqueta de barbante: \"manacá-da-serra\". Já tem flor de três cores.", "Uma etiqueta de barbante: \"comigo-ninguém-pode\". Melhor lavar as mãos depois."};
static const char* const BED_EMPTY[4] = {"Canteiro vazio, terra adubada, encostado na parede da diretoria. Ainda não escolheram o que plantar.", "Vinte anos depois e ninguém plantou nada. Terra seca com a placa ainda de pé.", "O canteiro do saguão, só poeira. Ninguém nunca plantou nada aqui.", "O canteiro do saguão. O mato entrou pelo teto, mas aqui ninguém plantou nada."};
static const char* const BED_PUT[4] = {"Plantado. Ficou bonito. Agora é ver o que o tempo faz.", "Plantado, com o alarme tocando e vinte anos de atraso.", "Terra seca e nenhuma chuva à vista. Plantado mesmo assim.", "Plantado. Agora é só esperar uns trezentos anos."};
// Plantado em 1957, visto em 1977, 2089 e 2240
static const char* const BED_GROWN[MU_N][3] = {{"", "", ""}, {"", "", ""},
    {"Samambaias enormes e felizes. A raiz não passa de um palmo: a parede nem sabe que elas existem.", "O Clarão secou as samambaias. A parede ao lado continua de pé.", "As samambaias voltaram e tomaram o canteiro. A parede da diretoria segue inteira, sem uma rachadura."},
    {"Um manacá florido: branco, rosa e roxo no mesmo galho. Raiz comportada, como dizia o livro.", "Um manacá seco. Nem morto ele incomodou a parede.", "O manacá rebrotou e floresce todo ano. A parede da diretoria segue inteira atrás dele."},
    {"As comigo-ninguém-pode dobraram de tamanho. Com a parede, elas não mexeram.", "As comigo-ninguém-pode passaram pelo Clarão como quem passa por uma garoa. A parede também.", "Folhas do tamanho de um guarda-chuva. Com elas ninguém pôde. Com a parede, nem elas."}};
static const char* const BED_LATE77 = "Um graveto queimado. A muda foi plantada no dia do acidente e não passou da primeira noite.";
static const char* const BED_TOUGH77 = "A comigo-ninguém-pode sobreviveu ao acidente. A parede da diretoria também.";
static const char* const BED_LATE89 = "Um graveto seco. A terra de 2089 não segura muda nenhuma.";
