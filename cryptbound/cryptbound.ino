// ============================================================
//  CRYPTBOUND - Souls of the Hollow Crypt  (v0.12.0)
//  Jogo 2D modo historia, VISAO DE CIMA (top-down) e MUNDO
//  ABERTO exploravel, para o M5StickS3 (240x135, 2 botoes).
//
//  A caveirinha Vela acorda num cemiterio onde o Guardiao do
//  Silencio apagou todas as almas. Explore um mapa continuo
//  de 64x40 tiles (1024x640 px) com camera que segue a Vela:
//  cemiterio, tumulo secreto, bosque, salao das velas,
//  biblioteca morta, praca das velas, poco das almas,
//  santuario, antecamara e o trono. Sem telas de fase: anda
//  para onde quiser, fuca segredos, conversa com os mortos,
//  acha as 2 chaves e reacende as 14 chamas das almas.
//
//  Controles fisicos (2 botoes):
//    Toque no BtnB ...... virar 90 graus (sentido horario)
//    Segurar BtnB ....... andar na direcao que a Vela olha
//    BtnA ............... interagir (NPC/placa/altar) ou
//                         atacar com a chama (fantasma)
//    Segurar A+B ........ abrir o mapa do mundo
//    Nos dialogos ....... BtnA avanca
//  Controle pelo celular (AP CRYPTBOUND-CTRL, portal cativo):
//    pagina em formato de controle retro personalizado
//    (carcaca de portatil antigo, LCD, joystick analogico
//    flutuante, A/B grandes, START . MAPA);
//    joystick anda em qualquer direcao (pouca forca = devagar),
//    A interage/ataca, B volta/dash, START abre o mapa;
//    botoes de tela cheia, modo 8 direcoes e vibracao.
//    Sem celular/Wi-Fi, os botoes fisicos fazem tudo.
//    No menu, "Como jogar" mostra o passo a passo na tela
//    (e ligar o WiFi controle abre essa ajuda automaticamente).
//
//  Trilha original de respeito (v0.3.0): sequenciador proprio
//  nao-bloqueante com orgao/baixo/arpejo/sino/pad — tema do
//  menu (~62s), exploracao por capitulo, tensao do Guardiao,
//  cutscene, final, fanfarras e SFX em sequencias. Loading
//  cinematografico sincronizado com a intro. Arte, historia,
//  personagens 100% originais, desenhados por codigo.
//  Save em NVS: posicao, direcao, almas, chaves, regioes
//  visitadas, zona liberada, som e Wi-Fi.
//
//  v0.4.0 (grande revisao): framebuffer sem flicker e 60 fps
//  estaveis; Guardiao com 3 fases (investida + invocacao);
//  ataque carregado (segurar BtnA); mira automatica para o
//  alvo mais perto; checkpoints nas velas; 3 baus (coracao
//  extra e bota de osso); coracoes que caem dos fantasmas;
//  NPCs que reagem ao progresso; final verdadeiro com as 14
//  almas; Diario da Vela com objetivo atual; mapa com nevoa
//  de guerra; volume em 4 niveis; bateria no HUD; brilho que
//  economiza quando parado; controle web com "batimento"
//  (nunca fica preso andando) e direcional deslizante.
//
//  v0.5.0 (modelagem, historia e mapa): bonecos com contorno,
//  luz e sombra, caminhada em 4 quadros e olhos que seguem a
//  Vela; paredes com volume, margem da agua e tiles novos;
//  mundo 64x48 com Catacumbas e Ossuario, alavanca e portao-
//  atalho; prologo, 6 Memorias do Sineiro, cenas nas chaves,
//  Coveiro e Eco, epilogo; mapa que rola com legenda.
//
//  v0.6.0 (segredos): 7 easter eggs contados no Diario (gato,
//  patinho, lapides falantes, modo festa, a Vela dancando).
//  v0.7.0 (o Avesso): a Fenda do Eco no Ossuario abre um portal para
//  outra dimensao, o lado de dentro do sino rachado. La ficam os 3
//  dobres perdidos, os Reflexos (fantasmas que andam espelhados) e a
//  Sombra do Sineiro, que devolve o badalo. Com ele a carga da chama
//  fica mais rapida e o final verdadeiro ganha o sino inteiro.
//  v0.8.0 (o mundo inverso): o Avesso vira a cripta inteira espelhada
//  (leste <-> oeste), escura, com luz so em volta da Vela e das velas
//  negras. O que e trancado em cima esta aberto embaixo. Tres fendas
//  ligam cada lugar ao seu reflexo; placas e nomes do Avesso se leem ao
//  contrario; olhos piscam no escuro; e o Mudo, tudo o que o sino nao
//  disse, caca a Vela atravessando paredes depois do primeiro dobre.
//  v0.9.0: capa de cinzas (dash: andando + BtnA, ou BtnB com o
//  direcional), morcegos de cripta em senoide sobre a agua e nas
//  Catacumbas, poeira e morcegos ao fundo, a noite clareia conforme
//  as almas voltam, e o Diario mostra o fps medido no aparelho.
//  v0.10.0: 10 conquistas (ficam entre jogos), a onda do sino do
//  Guardiao com 1 de vida, passos com o tom do chao e o HUD do Avesso.
//  v0.11.0: controle do celular com joystick analogico flutuante (anda
//  devagar com pouca forca), botoes A/B/START grandes, modo 8 direcoes,
//  tela cheia, LED de conexao e um pedido por vez no Wi-Fi.
// ============================================================

#include <M5Unified.h>
#include <Preferences.h>
#include <WiFi.h>
#include <DNSServer.h>
#include <WebServer.h>
#include <math.h>
#include <string.h>

// ---------- Tipos (antes de qualquer funcao: licao do .ino) ----------
enum GameState {
  ST_LOADING, ST_MENU, ST_HELP, ST_CHAPTERS, ST_CUTSCENE, ST_PLAY, ST_MAP,
  ST_DIALOG, ST_DEAD, ST_DIARY, ST_PAGES, ST_ACHIEV
};
enum Dir { DIR_DOWN = 0, DIR_LEFT = 1, DIR_UP = 2, DIR_RIGHT = 3 };

// ---------- Idiomas / i18n (PR #3; v0.12.0 cobre o jogo inteiro) ----------
// PT-BR e o idioma original; English e a primeira traducao. Textos
// curtos usam TR("pt", "en") no proprio lugar; falas e placas tem uma
// tabela _EN paralela com a mesma forma. Tudo em ASCII (sem acentos),
// como a fonte do jogo espera. Para outra lingua: um valor em Lang, o
// nome em LANG_NAMES/LANG_CODES e as tabelas/TR correspondentes.
// O Arduino gera prototipos de todas as funcoes antes da primeira delas
// (sanitizeLang, logo abaixo). Os tipos usados nas assinaturas precisam
// existir ali, por isso sao declarados antes (o mesmo cuidado do PR #3).
struct MEvent; struct SongDef; struct SfxNote; struct SfxDef; struct Particle;
struct FlameDef; struct NpcDef; struct SignDef; struct Ghost; struct ChestDef;
struct Pickup; struct Region; struct Script; struct TextEn; struct PageDef;
struct BatDef; struct Bat; struct AvLight;
enum Lang { LANG_PT = 0, LANG_EN = 1, N_LANGS = 2 };
static uint8_t language = LANG_PT;
static uint8_t sanitizeLang(int v) {
  return (v >= 0 && v < N_LANGS) ? (uint8_t)v : (uint8_t)LANG_PT;
}
static const char* LANG_NAMES[N_LANGS] = {"PT-BR", "English"};
static const char* LANG_CODES[N_LANGS] = {"pt", "en"};
static bool isEn() { return sanitizeLang(language) == LANG_EN; }
#define TR(pt, en) (isEn() ? (en) : (pt))

struct MEvent   { uint16_t step; uint8_t midi; uint8_t dur; uint8_t voice; };
struct SongDef  { const MEvent* ev; uint16_t count; uint16_t stepMs;
                  uint16_t loopSteps; bool loop; };
struct SfxNote  { uint16_t atMs; uint16_t freq; uint16_t durMs; uint8_t chan; };
struct SfxDef   { const SfxNote* notes; uint8_t count; uint16_t totalMs; };
struct Particle { float x, y, vx, vy; uint16_t col; uint8_t life; };
struct FlameDef { int8_t tx, ty; };
struct NpcDef   { int8_t tx, ty; const char* name; const char* lines[4]; };
struct SignDef  { int8_t tx, ty; const char* title; const char* lines[4]; };
struct Ghost    { float x, y, hx, hy; int8_t dir; bool alive, guardian;
                  unsigned long nextTurnMs;
                  // Guardiao (v0.4.0): vida, modo e investida
                  int8_t hp; uint8_t mode; float dvx, dvy;
                  unsigned long modeUntil, invulnUntil; };
struct ChestDef { int8_t tx, ty; uint8_t reward; const char* msg; };
struct Pickup   { float x, y; unsigned long until; bool active; };
struct Region   { const char* name; int8_t x0, y0, x1, y1; uint8_t zone; };

// ---------- Constantes ----------
static const int SCR_W = 240;
static const int SCR_H = 135;
static const int TILE = 16;
static const int MAP_W = 64;
static const int MAP_H = 96;   // v0.8.0: linhas 48..95 = o Avesso
static const int CRYPT_H = 48; // a cripta (v0.5.0: +Catacumbas e Ossuario)
static const int AV_Y0 = 48;   // primeira linha do Avesso (a cripta espelhada)
static const int WORLD_W = MAP_W * TILE;   // 1024
static const int WORLD_H = MAP_H * TILE;   // 1536
static const int N_ZONES = 3;
static const int N_REGIONS = 13;
static const int TOTAL_FLAMES = 14;
static const int FLAMES_FOR_THRONE = 8;
static const int MAX_GHOST = 16;   // 10 errantes + Guardiao + 2 invocados + 3 Reflexos
static const int GUARDIAN = 10;    // indice do Guardiao em ghosts[]
static const int N_WANDER = 10;
static const int ECO_FIRST = 13;   // Reflexos do Avesso (v0.7.0)
static const int N_ECOS = 3;
static const int N_NPCS = 6;      // v0.7.0: +Sombra do Sineiro
static const int N_SIGNS = 8;      // v0.8.0: +3 placas do Avesso
static const int N_PAGES = 6;      // memorias do Sineiro (v0.5.0)
static const int MAX_PART = 48;
static const int MAX_PICKUP = 4;
static const int N_CHESTS = 4;   // v0.9.0: +capa de cinzas
static const int MAX_LIVES = 5;
static const float WALK_V = 1.55f;
static const float BOOT_V = 1.95f;          // com a bota de osso
static const int GUARDIAN_HP = 3;
static const unsigned long FRAME_MS = 16;   // ~60 fps
static const unsigned long DIM_AFTER_MS = 45000;
// modos do Guardiao
enum { GM_FLOAT = 0, GM_WINDUP = 1, GM_DASH = 2, GM_STUN = 3 };
// recompensas dos baus
enum { RW_HEART = 0, RW_BOOT = 1, RW_CAPE = 2 };

#define RGB565(r, g, b) \
  ((uint16_t)(((r) & 0xF8) << 8 | ((g) & 0xFC) << 3 | ((b) >> 3)))
static const uint16_t C_BLACK  = RGB565(5, 6, 7);
static const uint16_t C_BONE   = RGB565(226, 218, 196);
static const uint16_t C_BONE_D = RGB565(132, 128, 116);
static const uint16_t C_BLOOD  = RGB565(128, 18, 24);
static const uint16_t C_EYE    = RGB565(230, 42, 36);
static const uint16_t C_FLAME  = RGB565(105, 168, 176);
static const uint16_t C_FLAME2 = RGB565(242, 166, 62);
static const uint16_t C_GHOST  = RGB565(128, 146, 152);
static const uint16_t C_MUTED  = RGB565(126, 126, 118);
static const uint16_t C_GOLD   = RGB565(198, 154, 66);
static const uint16_t C_CLOAK  = RGB565(23, 28, 27);
static const uint16_t C_GRASS  = RGB565(24, 37, 29);
static const uint16_t C_GRASS2 = RGB565(21, 34, 27);
static const uint16_t C_FLOOR  = RGB565(31, 32, 35);
static const uint16_t C_FLOOR2 = RGB565(28, 29, 32);
static const uint16_t C_PATH   = RGB565(54, 46, 39);
static const uint16_t C_WALL   = RGB565(49, 51, 55);
static const uint16_t C_WALL_D = RGB565(18, 19, 22);
static const uint16_t C_WATER  = RGB565(10, 25, 35);
static const uint16_t C_WATER2 = RGB565(24, 52, 62);
static const uint16_t C_TREE   = RGB565(17, 33, 26);
static const uint16_t C_TREE2  = RGB565(27, 47, 35);
static const uint16_t C_TRUNK  = RGB565(46, 35, 28);

// ---------- O mundo (64x48 tiles, continuo, sem fases) ----------
//  # parede   . piso da cripta   , grama do cemiterio   + caminho
//  A arvore   t tumulo   B estante   C vela   P pilar   ^ espinhos
//  ~ agua     = ponte    o arco aberto   f parede falsa (segredo)
//  D porta da chave de pedra   E porta da chave do silencio   @ altar
//  v0.5.0: b ossos no chao   w teia   x lapide quebrada   k caixao
//          S estatua   T tocha na parede   L alavanca
//          G portao do atalho (abre com a alavanca das catacumbas)
//  v0.7.0: Q fenda (portal para o Avesso)
//  v0.8.0: o Avesso (linhas 48..95) nao esta escrito aqui: e esta mesma
//  cripta lida de tras para frente (ver tileAt), com Y = altar negro
static const char* WORLD[CRYPT_H] = {
  "#################################################T########T#####",
  "#,,,,,,,,,,,,,#,,,,,,#w............w#w.......#........#........#",
  "#,............#,,,,,,#..............#........#........#........#",
  "#,............#,A,,,,#..............#........#........#........#",
  "#,............#,A,,,,#..BBBB.BBB.BB.#.C....C.#........#........#",
  "#,##f##.......#,,,,,,#..............#........#........#........#",
  "#,..........w.#,,,,A,#..............#.C....C.#........T...A....#",
  "#,............#,,,,,,#..............#........#........#........#",
  "#,............#,,,,,,#..BBBB.BBB.BB.#.C....C.T..A.....#........#",
  "#,.k..k..k....#,A,,,,#..............#........#........#........#",
  "#,......b.....#,,,,A,#......b.......#.C....C.#..P...P.#..P.....#",
  "#,...........w#,,,,,,#..............#.......w#........#........#",
  "#######o#######......########o##########o#####........#........#",
  "#,,,,,,+,,,#######o###,,,,,,,+,,,,,,,,,,+,,,,#........#........#",
  "#,,,,,,+,,,#w.......w#,,,,,,,+,,,,,,,,,,+,,,,#.....w..T........#",
  "#,,A,,,+,,,#.........#,,,,,,,+,,,,,,,,,,+,,,,#...t....#........#",
  "#,,,,,,+,A,#.C.....C.#,,A,,,,+,,,,,,,,Q,+,A,,#........#.S......#",
  "#,,,,A,+,,,#......t..#,,,,,x,+,,,,,,,,,,+,,,,#........#........#",
  "#,,,,,,+,b,#.........#,,,t,,,+,,,,,,,,,,+,,,,#........#........#",
  "#,,,,,,+^^,#.C.....C.#,,,,,,,+,,,,,,,,,,+,,,,#........o.....C..#",
  "#,+++++++++++++++++++D+++++++++++++++++++++++E++++++++++++++@++#",
  "#,,,,,,,,,,#.........#,,,,,,,,,,,,+,,,,,,,,,,#........o.....C..#",
  "#,,,t,,,,,,o.........#,,,,,,,,,,,,+,,,,,,,,,,#........#........#",
  "#,,,,,,,,,,#.........#,,,,,,,,,S,,+,,S,,,t,,,#........#........#",
  "#,,,,,,,,,,#.........#,,,,A,,,,,,,+,,,,,,,,,,#....^^..#.S......#",
  "#,,,,,,,,,,#.C.....C.#,,,,,,,,^^,,+,b,,,,,,A,#........#........#",
  "#,,A,,,,Q,,#.........#,,,,,,,,,,,,+,,,,^,,,,,#........T........#",
  "#,,,,,,,t,,#...b.....#............+.........w#.b....t.#........#",
  "#,,,,S,,,,,#.C.t...C.#.....~~~~~~~=~~~~~~~...#........#........#",
  "#,,,,,,,,,,#.........#.....~~~~~~.=.~~~~~~...#........#........#",
  "#,b,,,A,,,,#.........#.....~~~~~~.=.~~~~~~...T..P...P.#..P.....#",
  "#,,,,,,,,,,,,,,,,,,,,#.....~~~~~~.=.~~~~~~...#........#........#",
  "#,,t,,t,,,,,,t,,t,,,,#.....===============...#....A...#........#",
  "#,,,,,,,,,t,,,,,,,b,,#.....~~~~~~~=~~~~~~~...#........#........#",
  "#,,,,t,,,,,,,,,,,A,,,#..A..~~~~~~~=~~~~~~~...#........T.....A..#",
  "#,,,,,,,b,,,,,,,,,,,,#.....~~~~~~~=~~~~~~~...#........#........#",
  "#,,,x,,,,,,,,,x,,,,,,#.....~~~~~~~=~~~~~~~...#........#........#",
  "#,,,,,,,,,,,b,,,,,,,,#...b...................#........#........#",
  "#,,,,,,,,,,,,,,,,,,,,#w......................#........#........#",
  "##########G#################T###########o#########T#############",
  "##k###k##...##k###k###k###k###k####w.....................x....w#",
  "#w....P.....P.....P.....P.....P.w.#..x.........b...............#",
  "#......b..............b...........#.........S.......S..........#",
  "#L................................o........................b...#",
  "#..............b.............b....#...b..................Q.....#",
  "#w.P.....P.....P.....P.....P....wP#.........S.......Sb.........#",
  "####k###k###k###k###k###k###k###k##.x......b......x..........xw#",
  "#############################################T#########T########",
};

static const Region REGIONS[N_REGIONS] = {
  // nome                x0  y0  x1  y1 zona   (ordem = prioridade)
  {"Tumulo Secreto",      1,  1, 13, 11, 0},
  {"Bosque Secreto",     15,  1, 20, 12, 0},
  {"Salao das Velas",    11, 13, 20, 30, 0},
  {"Cemiterio",           1,  1, 20, 38, 0},
  {"Biblioteca Morta",   22,  1, 35, 11, 1},
  {"Santuario",          37,  1, 44, 11, 1},
  {"Poco das Almas",     22, 27, 44, 38, 1},
  {"Praca das Velas",    22,  1, 44, 38, 1},
  {"Trono do Guardiao",  55,  1, 62, 38, 2},
  {"Antecamara",         46,  1, 62, 38, 2},
  // v0.5.0: debaixo do poco (pertencem ao capitulo 2)
  {"Catacumbas",          1, 39, 34, 46, 1},
  {"Ossuario",           35, 39, 62, 46, 1},
  // v0.7.0: a outra dimensao (capitulo 2, como o Ossuario de onde se entra);
  // v0.8.0: a cripta inteira espelhada, das linhas 48 a 95
  {"O Avesso",            0, 48, 63, 95, 1},
};
static const int REGION_AVESSO = 12;
static const char* const REGION_NAME_EN[N_REGIONS] = {
  "Secret Tomb", "Secret Grove", "Hall of Candles", "Cemetery",
  "Dead Library", "Sanctuary", "Soul Well", "Candle Square",
  "Guardian Throne", "Antechamber", "Catacombs", "Ossuary",
  "The Inverse",
};
static const char* regionName(int i) {
  if (i < 0 || i >= N_REGIONS) return TR("Cripta", "Crypt");
  return TR(REGIONS[i].name, REGION_NAME_EN[i]);
}
static const char* ZONE_TITLE[N_ZONES] = {
  "Capitulo 1 - O Despertar",
  "Capitulo 2 - Alem da Porta de Pedra",
  "Capitulo 3 - O Guardiao",
};
static const char* ZONE_TITLE_EN[N_ZONES] = {
  "Chapter 1 - The Awakening",
  "Chapter 2 - Past the Stone Door",
  "Chapter 3 - The Guardian",
};
static const char* zoneTitle(int i) {
  if (i < 0) i = 0;
  if (i >= N_ZONES) i = N_ZONES - 1;
  return TR(ZONE_TITLE[i], ZONE_TITLE_EN[i]);
}
// ponto de entrada de cada capitulo (tile)
static const int8_t ZONE_SPAWN[N_ZONES][2] = {{3, 20}, {23, 20}, {47, 20}};

// ---------- Historia (v0.5.0): cenas com numero variavel de falas ----------
// cada cena tem a versao em ingles com o mesmo numero de falas
// (NOME_EN ao lado de NOME; o static_assert do SCRIPT confere)
struct Script {
  const char* title; const char* titleEn;
  const char* const* lines; const char* const* linesEn; uint8_t n;
};
#define SCRIPT(title, titleEn, arr) {title, titleEn, arr, arr##_EN, \
  (uint8_t)(sizeof(arr) / sizeof(arr[0]))}
#define SAME_LEN(arr) static_assert(sizeof(arr) == sizeof(arr##_EN), \
  #arr ": traducao com outro numero de falas")
static const char* scriptTitle(const Script& sc) { return TR(sc.title, sc.titleEn); }
static const char* const* scriptLines(const Script& sc) { return TR(sc.lines, sc.linesEn); }

static const char* const PROLOGUE[] = {
  "Antes, a cripta cantava.",
  "Mil velas e um sino de bronze",
  "guardavam o sono dos mortos.",
  "Ate a noite em que o sino rachou",
  "e o seu dobre virou um lamento.",
  "O Sineiro apagou cada alma...",
  "...menos uma pequena chama.",
};
static const char* const PROLOGUE_EN[] = {
  "Once, the crypt used to sing.",
  "A thousand candles and a bronze bell",
  "kept watch over the sleeping dead.",
  "Until the night the bell cracked",
  "and its toll became a wail.",
  "The Bellringer snuffed every soul...",
  "...but one small flame.",
};
SAME_LEN(PROLOGUE);
static const char* const INTRO0[] = {
  "VELA: ...onde estou?",
  "VELA: As almas da cripta",
  "apagaram. Todas elas.",
  "VELA: Mas eu ainda queimo.",
  "VELA: Vou reacender cada",
  "chama. Uma por uma.",
};
static const char* const INTRO0_EN[] = {
  "VELA: ...where am I?",
  "VELA: The souls of the crypt",
  "went out. All of them.",
  "VELA: But I still burn.",
  "VELA: I will relight every",
  "flame. One by one.",
};
SAME_LEN(INTRO0);
static const char* const INTRO1[] = {
  "VELA: Alem da porta de pedra...",
  "VELA: A praca das velas.",
  "Antes, mil chamas dancavam aqui.",
  "VELA: Agora so restam",
  "fantasmas famintos...",
  "VELA: Quem fez isso com voces?",
};
static const char* const INTRO1_EN[] = {
  "VELA: Past the stone door...",
  "VELA: The candle square.",
  "A thousand flames danced here.",
  "VELA: Now only hungry",
  "ghosts remain...",
  "VELA: Who did this to you?",
};
SAME_LEN(INTRO1);
static const char* const INTRO2[] = {
  "GUARDIAO: Quem ousa acender",
  "luz na minha cripta?",
  "VELA: Eu. E nao vou apagar.",
  "GUARDIAO: Ninguem lembra do sino.",
  "Ninguem lembra de mim.",
  "GUARDIAO: Entao atravesse",
  "o meu silencio, caveirinha.",
};
static const char* const INTRO2_EN[] = {
  "GUARDIAN: Who dares light",
  "a flame in my crypt?",
  "VELA: I do. I will not go out.",
  "GUARDIAN: No one recalls the bell.",
  "No one remembers me.",
  "GUARDIAN: Then cross",
  "my silence, little skull.",
};
SAME_LEN(INTRO2);
static const char* const OUTRO[] = {
  "VELA: A ultima chama...",
  "VELA: ...acendeu.",
  "As almas voltam a dancar",
  "pela cripta inteira.",
  "VELA: Boa noite, Guardiao.",
};
static const char* const OUTRO_EN[] = {
  "VELA: The last flame...",
  "VELA: ...is lit.",
  "The souls dance again",
  "through the whole crypt.",
  "VELA: Good night, Guardian.",
};
SAME_LEN(OUTRO);
// final verdadeiro: as 14 almas acesas
static const char* const OUTRO_TRUE[] = {
  "VELA: Catorze chamas...",
  "VELA: ...todas acesas.",
  "O sino da torre volta a tocar",
  "e a cripta inteira amanhece.",
  "GUARDIAO: ...obrigado, Vela.",
};
static const char* const OUTRO_TRUE_EN[] = {
  "VELA: Fourteen flames...",
  "VELA: ...all of them lit.",
  "The tower bell tolls again",
  "and the whole crypt dawns.",
  "GUARDIAN: ...thank you, Vela.",
};
SAME_LEN(OUTRO_TRUE);
// final verdadeiro + as 6 memorias lidas: o epilogo do Sineiro
static const char* const OUTRO_EPILOGUE[] = {
  "VELA: Catorze chamas...",
  "VELA: ...todas acesas.",
  "O sino da torre volta a tocar",
  "e a cripta inteira amanhece.",
  "OSMAR: Eu so queria silencio...",
  "VELA: Agora eles cantam de novo.",
  "OSMAR: Entao... posso descansar?",
  "VELA: Pode. Boa noite, Sineiro.",
};
static const char* const OUTRO_EPILOGUE_EN[] = {
  "VELA: Fourteen flames...",
  "VELA: ...all of them lit.",
  "The tower bell tolls again",
  "and the whole crypt dawns.",
  "OSMAR: I only wanted silence...",
  "VELA: Now they sing again.",
  "OSMAR: So... may I rest now?",
  "VELA: You may. Good night, Ringer.",
};
SAME_LEN(OUTRO_EPILOGUE);
static const Script INTRO[N_ZONES] = {
  SCRIPT("Capitulo 1 - O Despertar", "Chapter 1 - The Awakening", INTRO0),
  SCRIPT("Capitulo 2 - Alem da Porta de Pedra", "Chapter 2 - Past the Stone Door", INTRO1),
  SCRIPT("Capitulo 3 - O Guardiao", "Chapter 3 - The Guardian", INTRO2),
};
static const Script SC_PROLOGUE = SCRIPT("Prologo - O Sino Rachado", "Prologue - The Cracked Bell", PROLOGUE);
static const Script SC_OUTRO = SCRIPT("Final", "Ending", OUTRO);
static const Script SC_OUTRO_TRUE = SCRIPT("Final verdadeiro", "True ending", OUTRO_TRUE);
static const Script SC_EPILOGUE = SCRIPT("Final verdadeiro", "True ending", OUTRO_EPILOGUE);
// v0.7.0: final verdadeiro com o badalo de volta: o sino toca inteiro
static const char* const OUTRO_BELL[] = {
  "VELA: Catorze chamas...",
  "VELA: ...e o badalo de volta.",
  "O sino da torre toca inteiro,",
  "sem racha e sem lamento.",
  "No Avesso, a Sombra escuta",
  "e volta a ser so o Osmar.",
  "OSMAR: Obrigado, pequena Vela.",
  "VELA: Boa noite, Sineiro.",
};
static const char* const OUTRO_BELL_EN[] = {
  "VELA: Fourteen flames...",
  "VELA: ...and the clapper is back.",
  "The tower bell rings whole,",
  "no crack and no wail.",
  "In the Inverse, the Shadow listens",
  "and becomes just Osmar again.",
  "OSMAR: Thank you, little Vela.",
  "VELA: Good night, Bellringer.",
};
SAME_LEN(OUTRO_BELL);
static const Script SC_OUTRO_BELL = SCRIPT("Final do sino", "The bell ending", OUTRO_BELL);

// pequenas cenas no meio do jogo (caixa de dialogo)
static const char* const TALE_KEY0[] = {
  "VELA: Uma chave de pedra.",
  "Fria como a mao de alguem",
  "que esperou muito tempo.",
  "VELA: A porta a leste, entao.",
};
static const char* const TALE_KEY0_EN[] = {
  "VELA: A stone key.",
  "Cold as the hand of someone",
  "who waited a very long time.",
  "VELA: The east door, then.",
};
SAME_LEN(TALE_KEY0);
static const char* const TALE_KEY1[] = {
  "VELA: A chave do silencio...",
  "Ela nao faz barulho nenhum.",
  "Nem quando cai no chao.",
  "VELA: O trono fica a leste.",
};
static const char* const TALE_KEY1_EN[] = {
  "VELA: The silence key...",
  "It makes no sound at all.",
  "Not even when it hits the floor.",
  "VELA: The throne lies east.",
};
SAME_LEN(TALE_KEY1);
static const char* const TALE_GUARDIAN[] = {
  "GUARDIAO: Basta... basta.",
  "Eu so queria que dormissem.",
  "VELA: Elas nao dormiam. Choravam.",
  "GUARDIAO: ...entao acenda o altar.",
};
static const char* const TALE_GUARDIAN_EN[] = {
  "GUARDIAN: Enough... enough.",
  "I only wanted them to sleep.",
  "VELA: They weren't asleep. They wept.",
  "GUARDIAN: ...then light the altar.",
};
SAME_LEN(TALE_GUARDIAN);
static const char* const TALE_LEVER[] = {
  "VELA: Uma alavanca enferrujada.",
  "*CRAAANK*",
  "Um portao range la em cima:",
  "o atalho para o cemiterio abriu.",
};
static const char* const TALE_LEVER_EN[] = {
  "VELA: A rusty lever.",
  "*CRAAANK*",
  "A gate creaks up above:",
  "the cemetery shortcut is open.",
};
SAME_LEN(TALE_LEVER);
static const Script SC_KEY0 = SCRIPT("CHAVE DE PEDRA", "STONE KEY", TALE_KEY0);
static const Script SC_KEY1 = SCRIPT("CHAVE DO SILENCIO", "SILENCE KEY", TALE_KEY1);
static const Script SC_GUARDIAN = SCRIPT("O GUARDIAO", "THE GUARDIAN", TALE_GUARDIAN);
static const Script SC_LEVER = SCRIPT("ALAVANCA", "LEVER", TALE_LEVER);

// ---------- O Avesso (v0.7.0): a dimensao do outro lado do sino ----------
// Quando o raio rachou o sino, o dobre nao morreu: caiu por uma fenda
// para o Avesso, uma cripta do lado de dentro do som, onde a luz e
// escura e o silencio grita. O badalo da memoria 6 caiu junto. La vive
// a Sombra do Sineiro: o pedaco de Osmar que escolheu calar o sino.
// v0.8.0: o Avesso e a propria cripta vista de dentro do espelho, sem
// nenhuma chama: o leste virou oeste, as velas sao negras, as covas
// estao abertas. E tudo o que o sino nao disse ganhou corpo: o Mudo.
static const char* const TALE_PORTAL[] = {
  "VELA: A fenda... respira.",
  "E a cripta. Mas do avesso:",
  "o leste virou oeste,",
  "as velas sao negras, e escuro.",
  "ECO: ...os dobres calados caem...",
  "VELA: E o badalo caiu junto.",
  "VELA: Tres dobres. Vou acha-los.",
};
static const char* const TALE_PORTAL_EN[] = {
  "VELA: The rift... is breathing.",
  "It's the crypt. But inside out:",
  "east became west,",
  "the candles are black, it's dark.",
  "ECHO: ...the hushed tolls fall...",
  "VELA: And the clapper fell too.",
  "VELA: Three tolls. I'll find them.",
};
SAME_LEN(TALE_PORTAL);
static const char* const TALE_MUDO[] = {
  "VELA: Tem alguem ali no escuro.",
  "Sem boca. Sem rosto. Sem som.",
  "ECO: ...tudo o que o sino calou...",
  "...virou ele... o Mudo...",
  "VELA: Minha chama nao o apaga.",
  "Mas cheia, ela o empurra.",
  "VELA: Nao pare de andar.",
};
static const char* const TALE_MUDO_EN[] = {
  "VELA: Someone is there in the dark.",
  "No mouth. No face. No sound.",
  "ECHO: ...all the bell kept quiet...",
  "...became him... the Mute...",
  "VELA: My flame can't put him out.",
  "But charged, it pushes him back.",
  "VELA: Don't stop moving.",
};
SAME_LEN(TALE_MUDO);
static const char* const TALE_BADALO[] = {
  "SOMBRA: Voce trouxe os dobres.",
  "Eu sou o silencio que Osmar fez.",
  "Guardei o badalo para ninguem",
  "mais tocar o sino rachado.",
  "VELA: Toque inteiro, entao.",
  "SOMBRA: ...leve. E me perdoe.",
  "SOMBRA: Ouca. O Mudo parou.",
};
static const char* const TALE_BADALO_EN[] = {
  "SHADOW: You brought the tolls.",
  "I am the silence Osmar made.",
  "I kept the clapper so no one",
  "would ring the cracked bell again.",
  "VELA: Then let it ring whole.",
  "SHADOW: ...take it. Forgive me.",
  "SHADOW: Listen. The Mute stopped.",
};
SAME_LEN(TALE_BADALO);
static const Script SC_PORTAL = SCRIPT("O AVESSO", "THE INVERSE", TALE_PORTAL);
static const Script SC_MUDO = SCRIPT("O MUDO", "THE MUTE", TALE_MUDO);
static const Script SC_BADALO = SCRIPT("O BADALO", "THE CLAPPER", TALE_BADALO);
// fendas (tiles 'Q' da cripta): 0 = Fenda do Eco (Ossuario), 1 =
// Cemiterio, 2 = Praca. Cada uma leva ao proprio reflexo no Avesso,
// (x, y) <-> (63 - x, y + 48), e o reflexo tambem e uma fenda.
static const int N_PORTALS = 3;
static const int8_t PORTAL_TILE[N_PORTALS][2] = {{57, 44}, {8, 26}, {38, 16}};
static const int PORTAL_PAGE = 5;       // abrem depois da memoria 6 (o badalo)
// dobres perdidos: sons do sino que cairam no Avesso (nos reflexos do
// tumulo da chave de pedra, do santuario e da alavanca)
static const int N_DOBRES = 3;
static const int8_t DOBRE_TILE[N_DOBRES][2] = {{53, 51}, {23, 51}, {62, 91}};
// Reflexos: fantasmas que andam espelhados (lado oposto ao da Vela)
static const int8_t ECO_HOME[N_ECOS][2] = {{37, 70}, {29, 83}, {43, 91}};
// o Mudo (v0.8.0): acorda com o primeiro dobre e caca a Vela pelo
// Avesso atravessando paredes; nao morre, a chama cheia o empurra
static const int8_t MUDO_LAIR[4][2] = {{2, 50}, {61, 50}, {2, 93}, {61, 93}};
static const float MUDO_V = 0.72f, MUDO_V_FAR = 1.35f;   // longe da tela, corre
static const unsigned long CHARGE_MS = 650, CHARGE_BADALO_MS = 420;

// alavanca das catacumbas (tile 'L')
static const int8_t LEVER_TX = 1, LEVER_TY = 43;

// ---------- Segredos (v0.6.0): easter eggs ----------
// 7 segredos contados no Diario. Nenhum e necessario para terminar.
static const int N_EGGS = 7;
enum EggId { EGG_CAT, EGG_DUCK, EGG_TOMB0, EGG_TOMB1, EGG_TOMB2,
             EGG_PARTY, EGG_DANCE };
static const int8_t CAT_TX = 34, CAT_TY = 2;   // Fuligem, na Biblioteca
static const int CAT_PETS = 9;                 // nove vidas, nove carinhos
// patinho de borracha: boia no lago oeste do Poco (centro em px)
static const float DUCK_CX = 29.5f * 16 + 8, DUCK_CY = 30 * 16 + 8;
static const unsigned long DANCE_AFTER_MS = 12000;  // Vela parada danca
static const unsigned long PARTY_HOLD_MS = 3000;    // segurar B no menu
// lapides falantes (tiles 't' do mapa)
static const SignDef TOMBS[3] = {
  {4, 22, "LAPIDE",
   {"\"Aqui jaz Bartolomeu, que disse:",
    "'e so um fantasminha,",
    "ele nao morde.'\"",
    "(Mordia.)"}},
  {13, 32, "LAPIDE",
   {"\"Aqui jaz o ultimo bug",
    "que travava a Vela.",
    "Que nunca mais acorde.\"",
    "- assinado: os testes"}},
  {41, 23, "LAPIDE",
   {"\"Aqui jaz ninguem.",
    "Esta lapide so queria",
    "fazer parte da turma.\"",
    ":)"}},
};
// a mesma forma em ingles: titulo + 4 linhas (placas, lapides, paginas, NPCs)
struct TextEn { const char* title; const char* lines[4]; };
static const TextEn TOMBS_EN[3] = {
  {"GRAVESTONE",
   {"\"Here lies Bartholomew, who said:",
    "'it's just a little ghost,",
    "it doesn't bite.'\"",
    "(It bit.)"}},
  {"GRAVESTONE",
   {"\"Here lies the last bug",
    "that used to freeze Vela.",
    "May it never wake again.\"",
    "- signed: the tests"}},
  {"GRAVESTONE",
   {"\"Here lies no one.",
    "This stone just wanted",
    "to be part of the gang.\"",
    ":)"}},
};
// memorias do Sineiro: paginas espalhadas pelo mundo (lore em ordem)
struct PageDef { int8_t tx, ty; const char* title; const char* lines[4]; };
static const PageDef PAGES[N_PAGES] = {
  {12, 34, "MEMORIA 1/6 - A FESTA",
   {"Toda lua nova a cripta acendia",
    "mil velas, e o sino de bronze",
    "dobrava para os mortos dormirem.",
    "- Osmar, o Sineiro"}},
  {23, 6, "MEMORIA 2/6 - O SINO",
   {"Fundi o sino com o bronze dos",
    "caixoes antigos. Ele canta grave.",
    "Quando dobra, os mortos sorriem.",
    "So eu posso toca-lo."}},
  {43, 2, "MEMORIA 3/6 - A TEMPESTADE",
   {"Um raio partiu o sino ao meio.",
    "O dobre virou um grito rachado",
    "e as almas acordaram chorando.",
    "Nao consigo fazer o sino parar."}},
  {50, 6, "MEMORIA 4/6 - O SILENCIO",
   {"Calei o sino com a minha voz.",
    "Apaguei as chamas uma a uma,",
    "para que ninguem mais sofresse.",
    "Agora sou so o Guardiao."}},
  {20, 45, "MEMORIA 5/6 - A ULTIMA CHAMA",
   {"Uma chama eu nao tive coragem",
    "de apagar: a caveirinha Vela.",
    "Se um dia ela acordar, talvez",
    "o sino possa cantar de novo."}},
  {60, 41, "MEMORIA 6/6 - O BADALO",
   {"Escondi o badalo rachado aqui,",
    "entre os ossos dos sineiros.",
    "Sem ele o sino nunca mais toca.",
    "...ou toca, se as 14 voltarem."}},
};
static const TextEn PAGES_EN[N_PAGES] = {
  {"MEMORY 1/6 - THE FEAST",
   {"Every new moon the crypt lit",
    "a thousand candles, and the bell",
    "tolled so the dead could sleep.",
    "- Osmar, the Bellringer"}},
  {"MEMORY 2/6 - THE BELL",
   {"I cast the bell from the bronze",
    "of old coffins. It sings low.",
    "When it tolls, the dead smile.",
    "Only I may ring it."}},
  {"MEMORY 3/6 - THE STORM",
   {"Lightning split the bell in two.",
    "The toll became a cracked scream",
    "and the souls woke up weeping.",
    "I cannot make the bell stop."}},
  {"MEMORY 4/6 - THE SILENCE",
   {"I hushed the bell with my voice.",
    "I put out the flames one by one,",
    "so no one would suffer anymore.",
    "Now I am only the Guardian."}},
  {"MEMORY 5/6 - THE LAST FLAME",
   {"One flame I could not bring",
    "myself to snuff: little Vela.",
    "If she ever wakes, perhaps",
    "the bell can sing once more."}},
  {"MEMORY 6/6 - THE CLAPPER",
   {"I hid the cracked clapper here,",
    "among the bones of the ringers.",
    "Without it the bell never rings.",
    "...or it does, if the 14 return."}},
};

// 14 chamas das almas (id = indice, p/ save)
static const FlameDef FLAMES[TOTAL_FLAMES] = {
  {3, 35}, {9, 14}, {18, 3}, {3, 2}, {17, 36},          // capitulo 1
  {24, 14}, {34, 30}, {29, 6}, {42, 35}, {40, 10}, {43, 14},  // capitulo 2
  {49, 35}, {58, 4}, {61, 36},                          // capitulo 3
};
// chaves: 0 = pedra (tumulo), 1 = silencio (santuario)
static const int8_t KEY_TILE[2][2] = {{10, 3}, {40, 3}};

static const NpcDef NPCS[N_NPCS] = {
  {16, 22, "VELA ANCIA",
   {"VELA ANCIA: Pequena Vela...",
    "A chave de pedra dorme no",
    "tumulo, a noroeste daqui.",
    "E dizem que ha um bosque ao norte..."}},
  {31, 10, "BIBLIOTECARIO",
   {"BIBLIOTECARIO: Shhh...",
    "O Santuario, a nordeste, guarda",
    "a chave do silencio.",
    "E junte almas. Muitas almas."}},
  {50, 18, "FERREIRO DE OSSOS",
   {"FERREIRO: O Guardiao teme",
    "chamas acesas, garota.",
    "Leve 8 almas ao altar do trono,",
    "a leste, e ele nao te apaga."}},
  // v0.5.0
  {6, 23, "COVEIRO",
   {"COVEIRO: Cavo ha cem anos, menina.",
    "O Sineiro tocava, eu cobria.",
    "Desde que o sino calou...",
    "ninguem mais quer ser enterrado."}},
  {48, 43, "ECO",
   {"ECO: ...uma por uma... por uma...",
    "...o badalo... entre os ossos...",
    "...a alavanca... a oeste...",
    "...o portao... o portao..."}},
  // v0.7.0; v0.8.0: ao lado do altar negro, no reflexo do trono
  {4, 68, "SOMBRA DO SINEIRO",
   {"SOMBRA: Shhh. Ele te ouve.",
    "Tres dobres cairam no Avesso.",
    "Traga os tres antes que o Mudo",
    "apague a sua chama."}},
};
static const TextEn NPCS_EN[N_NPCS] = {
  {"ELDER VELA",
   {"ELDER VELA: Little Vela...",
    "The stone key sleeps in the",
    "tomb, northwest of here.",
    "They say a grove lies north..."}},
  {"LIBRARIAN",
   {"LIBRARIAN: Shhh...",
    "The Sanctuary, to the northeast,",
    "guards the silence key.",
    "And gather souls. Many souls."}},
  {"BONE SMITH",
   {"SMITH: The Guardian fears",
    "lit flames, girl.",
    "Bring 8 souls to the throne altar,",
    "east, and he cannot snuff you."}},
  {"GRAVEDIGGER",
   {"DIGGER: I've dug for a hundred years.",
    "The Ringer rang, I covered.",
    "Since the bell went quiet...",
    "no one wants to be buried."}},
  {"ECHO",
   {"ECHO: ...one by one... by one...",
    "...the clapper... among bones...",
    "...the lever... to the west...",
    "...the gate... the gate..."}},
  {"BELLRINGER'S SHADOW",
   {"SHADOW: Shhh. He can hear you.",
    "Three tolls fell into the Inverse.",
    "Bring all three before the Mute",
    "snuffs out your flame."}},
};
static const SignDef SIGNS[N_SIGNS] = {
  {5, 19, "PLACA DO CEMITERIO",
   {"\"Aqui dormem os que",
    "ainda esperam uma chama.\"",
    "BtnB gira, segurar anda.",
    "BtnA conversa e ataca."}},
  {23, 19, "PLACA DA PRACA",
   {"\"Praca das Velas.",
    "Biblioteca ao norte,",
    "Poco das Almas ao sul,",
    "Santuario a nordeste.\""}},
  {47, 19, "PLACA DA ANTECAMARA",
   {"\"Silencio alem desta porta.",
    "O Guardiao nao dorme.",
    "Traga almas ao altar,",
    "ou nao traga nada.\""}},
  // v0.5.0
  {39, 37, "DEGRAUS DO POCO",
   {"\"Desca se tiver coragem.",
    "Abaixo do poco dormem",
    "os sineiros antigos.\"",
    "Ossuario e Catacumbas."}},
  {36, 41, "PLACA DO OSSUARIO",
   {"\"Aqui jazem os sineiros",
    "que tocaram antes de Osmar.\"",
    "Uma alavanca a oeste abre",
    "o portao do cemiterio."}},
  // v0.8.0: placas do Avesso (o titulo se le ao contrario)
  {58, 67, "OIRETIMEC",
   {"\"Aqui dormem os que",
    "nunca foram acesos.\"",
    "As letras estao do",
    "lado errado da pedra."}},
  {40, 67, "ACARP",
   {"\"Cada vela acesa la em cima",
    "e uma vela negra aqui.\"",
    "Algo anda sem fazer som.",
    "Nao pare de andar."}},
  {27, 89, "OIRAUSSO",
   {"\"O sino calou um grito.",
    "O grito ficou com fome.\"",
    "Nao deixe que ele",
    "encoste na sua chama."}},
};
// placas do Avesso: o titulo e o nome ao contrario, como em PT-BR
static const TextEn SIGNS_EN[N_SIGNS] = {
  {"CEMETERY SIGN",
   {"\"Here sleep those who",
    "still wait for a flame.\"",
    "BtnB turns, hold to walk.",
    "BtnA talks and attacks."}},
  {"SQUARE SIGN",
   {"\"Candle Square.",
    "Library to the north,",
    "Soul Well to the south,",
    "Sanctuary to the northeast.\""}},
  {"ANTECHAMBER SIGN",
   {"\"Silence past this door.",
    "The Guardian does not sleep.",
    "Bring souls to the altar,",
    "or bring nothing at all.\""}},
  {"WELL STEPS",
   {"\"Go down if you dare.",
    "Below the well sleep",
    "the bellringers of old.\"",
    "Ossuary and Catacombs."}},
  {"OSSUARY SIGN",
   {"\"Here lie the ringers",
    "who rang before Osmar.\"",
    "A lever to the west opens",
    "the cemetery gate."}},
  {"YRETEMEC",
   {"\"Here sleep those who",
    "were never lit.\"",
    "The letters are on the",
    "wrong side of the stone."}},
  {"ERAUQS",
   {"\"Each candle lit up above",
    "is a black candle down here.\"",
    "Something walks without a sound.",
    "Don't stop moving."}},
  {"YRAUSSO",
   {"\"The bell hushed a scream.",
    "The scream grew hungry.\"",
    "Don't let it",
    "touch your flame."}},
};
// NPCs reagem ao progresso (v0.4.0): falas depois da chave/almas
static const char* NPC_AFTER[N_NPCS][4] = {
  {"VELA ANCIA: A chave de pedra!",
   "A porta a leste do caminho",
   "agora te obedece, pequena.",
   "Cuidado com os fantasmas da praca."},
  {"BIBLIOTECARIO: A chave do silencio...",
   "A porta fica a leste da praca.",
   "Segure BtnA para juntar a chama",
   "e solte: ela queima em volta. Shhh."},
  {"FERREIRO: Sinto o calor das almas!",
   "Golpeie o Guardiao tres vezes.",
   "Quando ele brilhar, saia da frente:",
   "ele avanca como um touro."},
  {"COVEIRO: Abriu o portao de baixo?",
   "La embaixo dormem os sineiros.",
   "O Eco so repete o que ja foi dito.",
   "Ate o que ninguem quis ouvir."},
  {"ECO: ...seis memorias... seis...",
   "...a fenda... respira...",
   "...do outro lado... avesso...",
   "...o sino... canta de novo..."},
  {"SOMBRA: O badalo e seu agora.",
   "O Mudo dorme. A chama junta",
   "mais depressa. Acenda as 14",
   "e o sino toca inteiro."},
};
static const char* const NPC_AFTER_EN[N_NPCS][4] = {
  {"ELDER VELA: The stone key!",
   "The door east of the path",
   "obeys you now, little one.",
   "Beware the square ghosts."},
  {"LIBRARIAN: The silence key...",
   "The door lies east of the square.",
   "Hold BtnA to gather the flame,",
   "release: it burns around. Shhh."},
  {"SMITH: I feel the souls' warmth!",
   "Strike the Guardian three times.",
   "When he glows, step aside:",
   "he charges like a bull."},
  {"DIGGER: Opened the lower gate?",
   "The bellringers sleep down there.",
   "The Echo only repeats what's said.",
   "Even what no one wanted to hear."},
  {"ECHO: ...six memories... six...",
   "...the rift... breathes...",
   "...the other side... inverse...",
   "...the bell... sings again..."},
  {"SHADOW: The clapper is yours now.",
   "The Mute sleeps. Your flame",
   "gathers faster. Light all 14",
   "and the bell rings whole."},
};
// baus (v0.4.0): abrem com BtnA; recompensa permanente
static const ChestDef CHESTS[N_CHESTS] = {
  {20, 7,  RW_HEART, "Coracao extra! Vida maxima +1"},
  {19, 37, RW_BOOT,  "Bota de osso! Voce anda mais rapido"},
  {53, 37, RW_HEART, "Coracao extra! Vida maxima +1"},
  // v0.9.0: o ultimo bau (indice 3) guarda a capa; o bit dele no save
  // e a propria capa (nenhuma chave nova)
  {30, 44, RW_CAPE,  "Capa de cinzas! Andando + A: dash"},
};
static const char* const CHEST_MSG_EN[N_CHESTS] = {
  "Extra heart! Max health +1",
  "Bone boot! You walk faster",
  "Extra heart! Max health +1",
  "Ash cape! Walking + A: dash",
};
static const char* chestMsg(int i) { return TR(CHESTS[i].msg, CHEST_MSG_EN[i]); }
static const int CAPE_CHEST = 3;
// dash da capa (v0.9.0): rapido, curto, sem dano; depois esfria um pouco
static const unsigned long DASH_MS = 170, DASH_COOL_MS = 650;
static const float DASH_V = 4.2f;
// morcegos de cripta (v0.9.0): vao e voltam em senoide; nao ligam para
// agua nem parede baixa; um golpe derruba, voltam depois de um tempo
static const int N_BATS = 4;
struct BatDef { int8_t x0, x1, y; };
static const BatDef BATS[N_BATS] = {
  {27, 41, 29}, {27, 41, 35},   // sobre o lago do Poco
  {4, 31, 42},                  // nas Catacumbas
  {36, 61, 41},                 // no Ossuario
};
static const unsigned long BAT_RESPAWN_MS = 25000;
// fantasmas: tile de origem (10 errantes; o 11o e o Guardiao, no trono;
// os 2 ultimos sao invocados pelo Guardiao e nascem perto dele)
static const int8_t GHOST_HOME[N_WANDER + 1][2] = {
  {17, 25}, {7, 31}, {26, 22}, {39, 18}, {34, 35},
  {41, 6}, {50, 28}, {58, 28}, {20, 43}, {55, 44},
  {58, 20},
};

// ---------- Framebuffer (v0.4.0) ----------
// Tudo e desenhado num sprite de 240x135 e enviado de uma vez no fim
// do quadro: acabou o flicker/tearing de redesenhar direto na tela.
// Se faltar memoria para o sprite, cai no desenho direto (como antes).
static M5Canvas canvas(&M5.Display);
static lgfx::LovyanGFX* gfxp = &M5.Display;
static bool useCanvas = false;
#define gfx (*gfxp)

// ---------- Estado ----------
static Preferences prefs;
static GameState state = ST_MENU;
static uint8_t menuSel = 0, chapterSel = 0;
static const uint8_t MENU_ITEMS = 7;   // ... volume, idioma, WiFi
static uint8_t unlockedZone = 0;
static bool finished = false, soundOn = true, wifiOn = true;
static bool finishedTrue = false;  // final verdadeiro (14 almas)
static uint8_t volumeLvl = 2;      // 0 = mudo, 1..3
static uint8_t chestsMask = 0;
static bool hasBoot = false;
static int8_t maxLives = 3;
static uint16_t deaths = 0;
static uint32_t playSeconds = 0;   // tempo de jogo (salvo)
static unsigned long playAccumMs = 0;
static float cpX = -1, cpY = -1;   // checkpoint (vela acesa)
static int8_t cpCandleTx = -1, cpCandleTy = -1;
static uint32_t flamesMask = 0;
static uint8_t keysMask = 0;
static uint16_t visitedMask = 0;   // bit por regiao
static uint8_t cutLine = 0;
static bool cutIsOutro = false;
static const Script* cutScript = nullptr;   // cena em exibicao
static bool cutPrologue = false;            // prologo antes do capitulo 1
static uint8_t pagesMask = 0;               // memorias do Sineiro lidas
static bool gateOpen = false;               // atalho catacumbas -> cemiterio
static uint8_t eggsMask = 0;                // segredos achados (v0.6.0)
static bool partyMode = false;              // modo festa (segredo do menu)
static uint8_t catPets = 0;                 // carinhos no Fuligem
static unsigned long menuBHoldMs = 0;       // segurando B no menu
static bool menuBHoldDone = false;
static uint8_t dobresMask = 0;              // dobres achados no Avesso (v0.7.0)
static bool hasBadalo = false;              // badalo devolvido pela Sombra
static float stepDx = 0, stepDy = 0;        // passo da Vela (os Reflexos espelham)
static bool inAvesso();                     // (definida junto do mapa)
static bool boxFree(float cx, float cy);
static void hitMudo(float fromX, float fromY, bool nova);
static bool hitBats(float fx, float fy, float r);
static uint16_t avVisitedMask = 0;          // reflexos ja visitados (v0.8.0)
// Conquistas (v0.10.0): ficam entre jogos (o "novo jogo" nao apaga)
static const int N_ACH = 10;
static uint16_t achMask = 0;                // conquistas ja feitas (salvo)
static uint16_t achPending = 0;             // feitas, esperando o aviso
static void achRefresh(bool announce);
// onda do sino (v0.10.0): o Guardiao ferido no fim da investida
static unsigned long ringStartMs = 0;
static float ringX = 0, ringY = 0;
static bool ringOn = false;
static const float RING_R0 = 18, RING_V = 0.07f, RING_MAX_R = 62, RING_BAND = 4;
static float ringRadius(unsigned long now) {
  return RING_R0 + (float)(now - ringStartMs) * RING_V;
}
static int8_t curAvRegion = -1;             // reflexo onde a Vela esta
// o Mudo (v0.8.0): nao e um fantasma comum, tem estado proprio
static float mudoX = -1, mudoY = -1;
static bool mudoOn = false;                 // ja apareceu desde que a Vela chegou
static unsigned long mudoStunUntil = 0, mudoGoneUntil = 0, mudoBeatMs = 0;
// v0.9.0
static unsigned long dashUntil = 0, dashReadyMs = 0;
static float dashDx = 0, dashDy = 0;
struct Bat { float x, y, dir, ph; bool alive; unsigned long respawnAt; };
static Bat bats[N_BATS];
static uint16_t fpsShown = 0, frameWorkMs = 0;   // medidos no aparelho
static bool hasCape() { return chestsMask & (1u << CAPE_CHEST); }
// dialogo generico (NPC, placa, memoria, cenas curtas)
static const char* dlgTitle = nullptr;
static const char* const* dlgLines = nullptr;
static uint8_t dlgCount = 0;
static uint16_t dlgAccent = 0;
static int8_t dlgPitch = 0;
static uint8_t dialogLine = 0;
static unsigned long stateMs = 0;
static char toast[44] = "";
static unsigned long toastUntil = 0;
// loading cinematografico (boot longo / transicoes curtas)
static bool loadingBoot = true;
static unsigned long loadingStartMs = 0;
static uint8_t loadingStage = 0;
static GameState loadingDest = ST_MENU;
static const char* loadingTitle = "CRYPTBOUND";

// Jogador (posicao em px do mundo, centro do boneco)
static float px, py;
static Dir facing = DIR_RIGHT;
static int8_t lives = 3;
static Pickup pickups[MAX_PICKUP];
static unsigned long shakeUntil = 0;
static unsigned long aDownMs = 0;     // ataque carregado
static bool aCharging = false;
static unsigned long novaUntil = 0;
static float novaX = 0, novaY = 0;
static unsigned long lastInputMs = 0; // brilho economico
static bool dimmed = false;
static unsigned long lastFrameMs = 0;
static unsigned long guardianMsgMs = 0;
static float camX = 0, camY = 0;
static bool walkingNow = false;
static unsigned long hurtUntil = 0, swingUntil = 0, bothHeldSince = 0;
static unsigned long bDownMs = 0;
static bool bWasHeld = false;
static int8_t curRegion = -1;
static uint8_t curZone = 0;
static Ghost ghosts[MAX_GHOST];
static Particle parts[MAX_PART];

// ---------- Controle pelo celular (AP + portal cativo) ----------
// O jogo sobe a rede CRYPTBOUND-CTRL e serve um gamepad web retro personalizado
// (carcaca de portatil antigo da cripta, tela LCD decorativa).
// Nenhum dado e coletado: a pagina so envia botoes apertados.
// Sem celular/Wi-Fi, os botoes fisicos funcionam igual.
static DNSServer dnsServer;
static WebServer webServer(80);
static bool wifiRunning = false;
static bool vLeft=false, vRight=false, vUp=false, vDown=false;
static bool vA=false, vB=false, vStart=false;
// joystick analogico do celular (v0.11.0): -1..1, zero quando parado
// ou quando a pagina e antiga (so manda as setas)
static float vAx = 0, vAy = 0;
static const float STICK_DEAD = 0.12f;   // zona morta (a pagina ja tem 0,15)
static bool heldA=false, heldB=false;          // fisico + celular
static bool inA=false, inB=false;              // bordas de subida
static bool prevHeldA=false, prevHeldB=false;
static bool prevVUp=false, prevVDown=false, prevVStart=false;
static bool inUp=false, inDown=false, inStart=false;

static const char GAMEPAD_HTML[] PROGMEM = R"HTML(
<!DOCTYPE html><html lang="pt-BR"><head><meta charset="utf-8">
<meta name="viewport" content="width=device-width,initial-scale=1,maximum-scale=1,user-scalable=no,viewport-fit=cover">
<meta name="theme-color" content="#070808"><meta name="mobile-web-app-capable" content="yes"><meta name="apple-mobile-web-app-capable" content="yes">
<title>CRYPTBOUND - Controle</title><style>
*{box-sizing:border-box;-webkit-tap-highlight-color:transparent;user-select:none;-webkit-user-select:none;-webkit-touch-callout:none}
html,body{height:100%;margin:0}
body{padding:max(6px,env(safe-area-inset-top)) max(6px,env(safe-area-inset-right)) max(6px,env(safe-area-inset-bottom)) max(6px,env(safe-area-inset-left));
background:radial-gradient(600px 300px at 50% -60px,#2a2118,#070808 60%),#070808;
color:#e2dac4;font-family:"Courier New",ui-monospace,monospace;overflow:hidden;touch-action:none;
--stick:clamp(160px,50vmin,290px);--btn:clamp(100px,30vmin,170px)}
/* ===== carcaca do portatil antigo (pedra/osso da cripta) ===== */
.console{position:relative;height:100%;display:flex;flex-direction:column;
background:linear-gradient(160deg,#3a3c38,#242622 55%,#191b19);
border:3px solid #0c0d0c;border-radius:24px 24px 56px 24px;padding:10px 16px 8px;
box-shadow:inset 0 2px 0 #5a5c54,inset 0 -6px 14px #000c,0 18px 44px #000d}
.screw{position:absolute;width:12px;height:12px;border-radius:50%;
background:radial-gradient(circle at 35% 30%,#9a9c92,#3c3e3a 70%);box-shadow:inset 0 0 3px #000}
.screw:after{content:"";position:absolute;left:1px;right:1px;top:5px;height:2px;background:#141514;transform:rotate(38deg)}
.s1{top:8px;left:9px}.s2{top:8px;right:9px}.s3{bottom:8px;left:9px}.s4{bottom:20px;right:12px}
.top{display:flex;align-items:center;gap:8px;margin:0 12px 4px;flex-wrap:wrap}
.led{width:10px;height:10px;border-radius:50%;background:#5a2a20}
.led.ok{background:#4fd18b;box-shadow:0 0 9px #4fd18b}
.led.bad{background:#e62a24;box-shadow:0 0 9px #e62a24;animation:blink .6s steps(2) infinite}
@keyframes blink{50%{opacity:.3}}
#ping{font-size:11px;letter-spacing:1px;color:#a9a695;min-width:72px}
.top b{font-size:12px;letter-spacing:3px;color:#e2dac4;text-shadow:2px 2px 0 #000}
.tools{margin-left:auto;display:flex;gap:6px}
.tool{font:inherit;font-size:11px;letter-spacing:1px;color:#e2dac4;padding:7px 10px;min-height:34px;
border-radius:10px;border:2px solid #0c0d0c;background:linear-gradient(#4a4c46,#22241f);box-shadow:0 3px 0 #000}
.tool:active,.tool.on{transform:translateY(2px);box-shadow:0 1px 0 #000;background:#5c1218}
/* ===== tres colunas: joystick | tela + start | A/B ===== */
.main{flex:1;display:grid;grid-template-columns:1fr auto 1fr;align-items:center;gap:8px;min-height:0}
.zone{position:relative;height:100%;min-height:calc(var(--stick) + 30px);touch-action:none;border-radius:18px}
.zone label,.abwrap>label{position:absolute;bottom:2px;left:0;right:0;text-align:center;font-size:10px;letter-spacing:2px;color:#7e7e76;pointer-events:none}
.base{position:absolute;width:var(--stick);height:var(--stick);left:50%;top:50%;margin:calc(var(--stick)/-2) 0 0 calc(var(--stick)/-2);
border-radius:50%;background:radial-gradient(circle,#1b1c1a 0 55%,#121312 56% 66%,#262823 67%);
border:3px solid #0c0d0c;box-shadow:inset 0 4px 10px #000,0 3px 0 #4c4e48;pointer-events:none;transition:left .12s,top .12s}
.zone.held .base{transition:none}
.ar{position:absolute;color:#56584e;font-size:calc(var(--stick)*.09);font-style:normal;line-height:1}
.ar.u{top:7%;left:50%;transform:translateX(-50%)}.ar.d{bottom:7%;left:50%;transform:translateX(-50%)}
.ar.l{left:7%;top:50%;transform:translateY(-50%)}.ar.r{right:7%;top:50%;transform:translateY(-50%)}
.ar.on{color:#f2a63e;text-shadow:0 0 8px #f2a63e}
.knob{position:absolute;width:44%;height:44%;left:28%;top:28%;border-radius:50%;
background:radial-gradient(circle at 36% 30%,#6a6c62,#33352f 55%,#1a1b19);border:3px solid #0c0d0c;
box-shadow:0 6px 0 #000,inset 0 2px 0 #8a8c80}
.knob:after{content:"";position:absolute;inset:28%;border-radius:50%;background:repeating-radial-gradient(circle,#2a2c27 0 2px,#3b3d37 2px 4px)}
.zone.held .knob{background:radial-gradient(circle at 36% 30%,#a0464a,#5c1218 60%,#2b0608)}
.mid{display:flex;flex-direction:column;align-items:center;gap:10px;min-width:0}
.bezel{width:min(380px,34vw);background:linear-gradient(#101211,#050606);border:3px solid #000;
border-radius:14px 14px 28px 14px;padding:8px 10px 6px;box-shadow:inset 0 0 0 2px #2e302c,0 3px 0 #45473f}
.lcd{position:relative;text-align:center;padding:8px 6px 7px;overflow:hidden;
background:radial-gradient(320px 130px at 50% 0,#1d2b26,#0a1512 70%);border:2px solid #000;box-shadow:inset 0 0 26px #000}
.lcd:after{content:"";position:absolute;inset:0;pointer-events:none;background:repeating-linear-gradient(0deg,#0000 0 3px,#0005 3px 4px)}
.lcd h1{margin:0;font-size:clamp(16px,3.6vw,30px);letter-spacing:4px;color:#f2a63e;text-shadow:3px 3px 0 #5c1218,0 0 14px #f2a63e66}
.lcd p{margin:2px 0 0;font-size:10px;letter-spacing:2px;color:#9fd8c9}
#status{margin-top:5px;font-size:12px;letter-spacing:1px;color:#e2dac4;min-height:15px;white-space:nowrap;overflow:hidden;text-overflow:ellipsis}
.vec{height:6px;margin:5px auto 0;width:80%;background:#050a08;border:1px solid #000;position:relative}
.vec i{position:absolute;left:0;top:0;bottom:0;width:0;background:linear-gradient(90deg,#9fd8c9,#f2a63e)}
.btn{cursor:pointer;touch-action:none;display:flex;align-items:center;justify-content:center}
.start{padding:0 22px;white-space:nowrap;height:50px;border-radius:99px;font-size:14px;letter-spacing:2px;color:#e2dac4;
background:linear-gradient(#4a4c46,#22241f);border:2px solid #0c0d0c;box-shadow:0 5px 0 #000,inset 0 1px 0 #77796e}
.start.on{transform:translateY(4px);box-shadow:0 1px 0 #000;background:#5c1218}
.abwrap{position:relative;height:100%;min-height:calc(var(--btn)*1.8 + 30px);touch-action:none}
.round{position:absolute;width:var(--btn);height:var(--btn);border-radius:50%;font-size:calc(var(--btn)*.36);font-weight:bold;color:#fff3df;
border:3px solid #0c0d0c;text-shadow:2px 2px 0 #0008;flex-direction:column;line-height:1}
.round small{font-size:10px;letter-spacing:1px;font-weight:normal;margin-top:4px;opacity:.85}
#a{right:4%;top:calc(50% - var(--btn)*.95);background:radial-gradient(circle at 34% 28%,#e0654a,#8f1d1d 62%,#5c1218);box-shadow:0 7px 0 #2b0608,inset 0 3px 5px #fff7}
#b{right:calc(4% + var(--btn)*.95);top:calc(50% - var(--btn)*.15);background:radial-gradient(circle at 34% 28%,#ffc46b,#c47a1e 62%,#7a4a0d);box-shadow:0 7px 0 #33200a,inset 0 3px 5px #fff7}
.round.on{transform:translateY(6px);box-shadow:0 1px 0 #000,inset 0 4px 10px #000a;filter:brightness(1.35)}
.foot{margin-top:2px;text-align:center;font-size:10px;letter-spacing:1px;color:#8b8d80}
@media (orientation:portrait){
 .main{grid-template-columns:1fr 1fr;grid-template-rows:auto 1fr;grid-template-areas:"mid mid" "zone ab"}
 .mid{grid-area:mid}.zone{grid-area:zone}.abwrap{grid-area:ab}.bezel{width:min(420px,88vw)}
 .zone,.abwrap{align-self:stretch;height:auto}
 .base{top:calc(100% - var(--stick)*.5 - 46px)}
 #b{right:calc(4% + var(--btn)*.72);top:auto;bottom:40px}#a{top:auto;bottom:calc(var(--btn)*.85 + 40px)}
 body{--stick:clamp(140px,42vw,250px);--btn:clamp(84px,23vw,130px)}}
@media (max-height:430px){.foot{display:none}.lcd p{display:none}.lcd h1{font-size:18px}.top{margin-bottom:2px}}
</style></head><body>
<div class="console">
<i class="screw s1"></i><i class="screw s2"></i><i class="screw s3"></i><i class="screw s4"></i>
<div class="top"><i class="led" id="led"></i><span id="ping">LINK ...</span><b>CRYPTBOUND</b>
<div class="tools"><button class="tool" id="fs" data-i="fs">TELA CHEIA</button><button class="tool" id="mode">ANALOGICO</button><button class="tool" id="vib">VIBRA ON</button></div></div>
<div class="main">
<div class="zone" id="zone"><div class="base" id="base"><i class="ar u">&#9650;</i><i class="ar d">&#9660;</i><i class="ar l">&#9664;</i><i class="ar r">&#9654;</i><div class="knob" id="knob"></div></div>
<label data-i="zone">JOYSTICK - TOQUE EM QUALQUER PONTO DESTE LADO</label></div>
<div class="mid">
<div class="bezel"><div class="lcd"><h1>CRYPTBOUND</h1><p>SOULS OF THE HOLLOW CRYPT</p>
<div id="status">CONECTANDO...</div><div class="vec"><i id="vec"></i></div></div></div>
<div class="btn start" data-b="start" data-i="start">START &#183; MAPA</div>
</div>
<div class="abwrap">
<div class="btn round" id="b" data-b="b">B<small data-i="b">DASH/VOLTA</small></div>
<div class="btn round" id="a" data-b="a">A<small data-i="a">ACAO</small></div>
<label data-i="hold">SEGURE A PARA CARREGAR</label></div>
</div>
<div class="foot" data-i="foot">empurre pouco o joystick para andar devagar - B + joystick: dash (com a capa) - START mapa</div>
</div>
<script>
// Protocolo: /s?m=<bits>&n=<carimbo>[&x=<-100..100>&y=<-100..100>].
// Um pedido por vez (sem fila no Wi-Fi do jogo): mudou durante o envio,
// manda de novo ao terminar. Repete a cada 150ms enquanto algo esta
// apertado; parado, um batimento a cada 1,5s. Se a pagina dormir ou
// o celular sair da rede, o jogo solta tudo sozinho (800ms).
var LS=window.localStorage||{},vib=LS.cbVib!=='0',analog=LS.cbMode!=='cruz';
var st=document.getElementById('status'),led=document.getElementById('led'),pg=document.getElementById('ping');
var bits=0,ax=0,ay=0,last=0,busy=false,dirty=false,ok=null,rtt=0;
var B={up:1,down:2,left:4,right:8,a:16,b:32,start:64};
// textos da pagina nos dois idiomas; o jogo diz qual (cookie e resposta do /s)
var T={pt:{fs:'TELA CHEIA',zone:'JOYSTICK - TOQUE EM QUALQUER PONTO DESTE LADO',start:'START &#183; MAPA',
 b:'DASH/VOLTA',a:'ACAO',hold:'SEGURE A PARA CARREGAR',
 foot:'empurre pouco o joystick para andar devagar - B + joystick: dash (com a capa) - START mapa',
 analog:'ANALOGICO',digi:'8 DIRECOES',vib:'VIBRA ',on:'ON',off:'OFF',conn:'CONECTADO',connecting:'CONECTANDO...',
 no:'SEM CONEXAO - VOLTE A REDE CRYPTBOUND-CTRL',mAn:'JOYSTICK ANALOGICO: PASSO PELA FORCA',
 mDi:'8 DIRECOES: SEMPRE CORRE',vOn:'VIBRACAO LIGADA',vOff:'VIBRACAO DESLIGADA',
 names:{up:'CIMA',down:'BAIXO',left:'ESQUERDA',right:'DIREITA',a:'A - ACAO',b:'B - DASH/VOLTA',start:'START - MAPA'}},
 en:{fs:'FULLSCREEN',zone:'JOYSTICK - TOUCH ANYWHERE ON THIS SIDE',start:'START &#183; MAP',
 b:'DASH/BACK',a:'ACTION',hold:'HOLD A TO CHARGE',
 foot:'push the stick a little to walk slowly - B + stick: dash (with the cape) - START map',
 analog:'ANALOG',digi:'8 WAYS',vib:'BUZZ ',on:'ON',off:'OFF',conn:'CONNECTED',connecting:'CONNECTING...',
 no:'NO LINK - REJOIN THE CRYPTBOUND-CTRL NETWORK',mAn:'ANALOG STICK: SPEED BY PUSH',
 mDi:'8 WAYS: ALWAYS RUNS',vOn:'VIBRATION ON',vOff:'VIBRATION OFF',
 names:{up:'UP',down:'DOWN',left:'LEFT',right:'RIGHT',a:'A - ACTION',b:'B - DASH/BACK',start:'START - MAP'}}};
var lang=(document.cookie.match(/cb_lang=(en|pt)/)||[])[1]||'pt',names=T[lang].names;
function applyLang(code){if(!T[code])return;lang=code;names=T[code].names;
 document.documentElement.lang=code==='en'?'en':'pt-BR';
 document.querySelectorAll('[data-i]').forEach(function(el){el.innerHTML=T[code][el.dataset.i];});
 ['conn','connecting','no'].forEach(function(k){if(st.textContent===T.pt[k]||st.textContent===T.en[k])st.textContent=T[code][k];});
 if(window.tools)tools();}
function setOk(v){if(v===ok)return;ok=v;led.className='led '+(v?'ok':'bad');
 if(!v)st.textContent=T[lang].no;else if(st.textContent===T.pt.no||st.textContent===T.en.no||st.textContent===T[lang].connecting)st.textContent=T[lang].conn;}
function send(){if(busy){dirty=true;return;}busy=true;dirty=false;var t0=Date.now();last=t0;
 var q='/s?m='+bits+'&n='+(t0%1000000000)+(analog?'&x='+ax+'&y='+ay:'');
 var done=function(good){busy=false;if(good){rtt=Date.now()-t0;pg.textContent='LINK '+rtt+'ms';}setOk(good);if(dirty)send();};
 var ctl=window.AbortController?new AbortController():null;if(ctl)setTimeout(function(){ctl.abort();},1500);
 fetch(q,{cache:'no-store',signal:ctl?ctl.signal:undefined}).then(function(r){
  return r.text().then(function(code){code=(code||'').trim();if(code!==lang&&T[code])applyLang(code);done(true);});},
  function(){done(false);});}
setInterval(function(){var n=Date.now();if(busy&&n-last>2000)busy=false;if(bits||ax||ay||n-last>1500)send();},150);
function buzz(ms){if(vib&&navigator.vibrate)navigator.vibrate(ms||14);}
function setBit(k,on){var o=bits;if(on)bits|=B[k];else bits&=~B[k];return bits!==o;}
// ===== joystick flutuante: nasce onde o dedo encosta (lado esquerdo) =====
var zone=document.getElementById('zone'),base=document.getElementById('base'),knob=document.getElementById('knob');
var arrows={up:base.querySelector('.u'),down:base.querySelector('.d'),left:base.querySelector('.l'),right:base.querySelector('.r')};
var vecBar=document.getElementById('vec'),sid=null,ox=0,oy=0,sect='';
var SECT={'0':['right'],'1':['down','right'],'2':['down'],'3':['down','left'],'4':['left'],
 '-4':['left'],'-3':['up','left'],'-2':['up'],'-1':['up','right']};
var DEAD=0.15,DIGI=0.42;   // zona morta do analogico; limiar das setas (menus)
function stick(x,y){   // x,y em -1..1 (ja limitado ao circulo)
 var mag=Math.sqrt(x*x+y*y),d=mag>=DIGI?SECT[String(Math.round(Math.atan2(y,x)*4/Math.PI))]:[];
 var ch=false;['up','down','left','right'].forEach(function(k){var on=d.indexOf(k)>=0;ch=setBit(k,on)||ch;arrows[k].classList.toggle('on',on);});
 var nx=0,ny=0;if(analog&&mag>DEAD){nx=Math.round(x*100);ny=Math.round(y*100);}
 if(nx!==ax||ny!==ay){ax=nx;ay=ny;ch=true;}
 vecBar.style.width=Math.round((mag>DEAD?mag:0)*100)+'%';
 var key=d.join();if(key!==sect){if(key){buzz(8);st.textContent=d.map(function(k){return names[k];}).join(' + ');}sect=key;}
 if(ch)send();}
function place(cx,cy){var r=zone.getBoundingClientRect(),h=base.offsetWidth/2;
 cx=r.width>2*h?Math.max(r.left+h,Math.min(r.right-h,cx)):r.left+r.width/2;
 cy=r.height>2*h?Math.max(r.top+h,Math.min(r.bottom-h,cy)):r.top+r.height/2;
 base.style.left=(cx-r.left)+'px';base.style.top=(cy-r.top)+'px';ox=cx;oy=cy;}
function move(e){var R=base.offsetWidth*0.36,dx=e.clientX-ox,dy=e.clientY-oy,l=Math.sqrt(dx*dx+dy*dy);
 if(l>R){dx*=R/l;dy*=R/l;}knob.style.transform='translate('+dx+'px,'+dy+'px)';
 var sx=dx/R,sy=dy/R;if(!analog){var m=Math.sqrt(sx*sx+sy*sy);if(m>=DIGI){sx/=m;sy/=m;}}stick(sx,sy);}
zone.addEventListener('pointerdown',function(e){e.preventDefault();if(sid!==null)return;sid=e.pointerId;
 try{zone.setPointerCapture(sid);}catch(_){}zone.classList.add('held');place(e.clientX,e.clientY);move(e);});
zone.addEventListener('pointermove',function(e){if(e.pointerId===sid){e.preventDefault();move(e);}});
['pointerup','pointercancel','lostpointercapture'].forEach(function(t){zone.addEventListener(t,function(e){
 if(e.pointerId!==sid)return;sid=null;zone.classList.remove('held');knob.style.transform='';
 base.style.left='';base.style.top='';stick(0,0);});});
// ===== A / B / START: cada botao segue o proprio dedo (multitoque) =====
document.querySelectorAll('[data-b]').forEach(function(el){
 var k=el.dataset.b,id=null;
 el.addEventListener('pointerdown',function(e){e.preventDefault();if(id!==null)return;id=e.pointerId;
  try{el.setPointerCapture(id);}catch(_){}el.classList.add('on');buzz(18);if(setBit(k,true))send();st.textContent=names[k];});
 ['pointerup','pointercancel','lostpointercapture'].forEach(function(t){el.addEventListener(t,function(e){
  if(e.pointerId!==id)return;id=null;el.classList.remove('on');if(setBit(k,false))send();});});
});
document.addEventListener('contextmenu',function(e){e.preventDefault();});
document.addEventListener('visibilitychange',function(){if(document.hidden){bits=0;ax=ay=0;send();}});
// ===== ferramentas =====
var bm=document.getElementById('mode'),bv=document.getElementById('vib'),bf=document.getElementById('fs');
function tools(){var t=T[lang];bm.textContent=analog?t.analog:t.digi;bv.textContent=t.vib+(vib?t.on:t.off);}
bm.onclick=function(){analog=!analog;LS.cbMode=analog?'':'cruz';tools();stick(0,0);
 st.textContent=analog?T[lang].mAn:T[lang].mDi;buzz();};
bv.onclick=function(){vib=!vib;LS.cbVib=vib?'1':'0';tools();st.textContent=vib?T[lang].vOn:T[lang].vOff;buzz();};
var de=document.documentElement;
if(!(de.requestFullscreen||de.webkitRequestFullscreen))bf.style.display='none';
bf.onclick=function(){var f=de.requestFullscreen||de.webkitRequestFullscreen;
 if(document.fullscreenElement||document.webkitFullscreenElement){(document.exitFullscreen||document.webkitExitFullscreen).call(document);return;}
 try{var p=f.call(de);if(p&&p.then)p.then(function(){if(screen.orientation&&screen.orientation.lock)screen.orientation.lock('landscape').catch(function(){});},function(){});}catch(_){}};
window.tools=tools;applyLang(lang);st.textContent=T[lang].connecting;tools();send();
</script></body></html>)HTML";

static unsigned long vLastMs = 0;   // ultimo pacote do celular
static long vSeq = -1;
static bool vLinked = false;        // celular mandou algo recentemente
static void releaseVirtual() {
  vLeft = vRight = vUp = vDown = vA = vB = vStart = false;
  vAx = vAy = 0;
}
// le um eixo -100..100 do pedido; fora disso, corta
static float stickAxis(const char* k) {
  String v = webServer.arg(k);
  if (v.length() == 0) return 0;
  long n = v.toInt();
  if (n > 100) n = 100;
  if (n < -100) n = -100;
  return n / 100.0f;
}
// /s?m=<bitmask>&n=<carimbo>: estado inteiro do controle (v0.4.0)
// v0.11.0: &x=..&y=.. (-100..100) com o joystick analogico
static void handleState() {
  long n = webServer.arg("n").toInt();
  long m = webServer.arg("m").toInt();
  // descarta pacote atrasado; aceita se o relogio do celular "virou"
  if (vSeq < 0 || n >= vSeq || vSeq - n > 60000) {
    vSeq = n;
    vUp = m & 1; vDown = m & 2; vLeft = m & 4; vRight = m & 8;
    vA = m & 16; vB = m & 32; vStart = m & 64;
    vAx = stickAxis("x"); vAy = stickAxis("y");
    float l = sqrtf(vAx * vAx + vAy * vAy);
    if (l > 1) { vAx /= l; vAy /= l; }   // nunca mais rapido que o maximo
  }
  vLastMs = millis();
  vLinked = true;
  webServer.sendHeader("Cache-Control", "no-store");
  // a resposta e o idioma do jogo: a pagina troca os textos sozinha (PR #3)
  webServer.send(200, "text/plain", LANG_CODES[sanitizeLang(language)]);
}
// protocolo antigo (v0.2-v0.3): um botao por pedido; mantido para
// paginas que ficaram abertas no celular durante a atualizacao
static void handleInput() {
  String b = webServer.arg("b");
  bool s = webServer.arg("s") == "1";
  if (b == "left") vLeft = s;
  else if (b == "right") vRight = s;
  else if (b == "up") vUp = s;
  else if (b == "down") vDown = s;
  else if (b == "a") vA = s;
  else if (b == "b") vB = s;
  else if (b == "start") vStart = s;
  vLastMs = millis();
  vLinked = true;
  webServer.send(200, "text/plain", LANG_CODES[sanitizeLang(language)]);
}
static void handleRoot() {
  // cookie p/ a pagina ja abrir no idioma do jogo; /s mantem atualizado
  char cookie[40];
  snprintf(cookie, sizeof(cookie), "cb_lang=%s; Path=/; SameSite=Lax",
           LANG_CODES[sanitizeLang(language)]);
  webServer.sendHeader("Set-Cookie", cookie);
  webServer.sendHeader("Cache-Control", "no-store");
  webServer.send_P(200, "text/html", GAMEPAD_HTML);
}
static void handleNotFound() {  // portal cativo: tudo cai no controle
  webServer.sendHeader("Location", "http://192.168.4.1/", true);
  webServer.send(302, "text/plain", "");
}
static void wifiStart() {
  if (wifiRunning) return;
  WiFi.mode(WIFI_AP);
  WiFi.softAP("CRYPTBOUND-CTRL");
  dnsServer.start(53, "*", WiFi.softAPIP());
  webServer.on("/", handleRoot);
  webServer.on("/s", handleState);
  webServer.on("/input", handleInput);
  webServer.onNotFound(handleNotFound);
  webServer.begin();
  wifiRunning = true;
}
static void wifiStop() {
  if (!wifiRunning) return;
  webServer.stop();
  dnsServer.stop();
  WiFi.softAPdisconnect(true);
  WiFi.mode(WIFI_OFF);
  wifiRunning = false;
  vLinked = false;
  releaseVirtual();
}
static void wifiTick() {
  if (!wifiRunning) return;
  dnsServer.processNextRequest();
  webServer.handleClient();
  // batimento: sem noticia do celular por 800ms, solta tudo
  // (nunca fica andando sozinho se o celular sair da rede)
  if (millis() - vLastMs > 800) releaseVirtual();
  if (millis() - vLastMs > 4000) vLinked = false;
}
static void pollInput() {
  heldA = M5.BtnA.isPressed() || vA;
  heldB = M5.BtnB.isPressed() || vB;
  inA = heldA && !prevHeldA;
  inB = heldB && !prevHeldB;
  inUp = vUp && !prevVUp;
  inDown = vDown && !prevVDown;
  inStart = vStart && !prevVStart;
  prevHeldA = heldA; prevHeldB = heldB;
  prevVUp = vUp; prevVDown = vDown; prevVStart = vStart;
}

// ---------- Audio: sequenciador da trilha (v0.3.0) ----------
// Tabelas geradas por scripts/gen_music.py (fonte unica das notas).
// Vozes/canais do M5.Speaker: 0 orgao, 1 SFX, 2 baixo, 3 arpejo,
// 4 sino/caixa de musica, 5 pad, 6 SFX camada. Nada bloqueia:
// musicTick()/sfxTick() so disparam notas vencidas a cada loop.
// [MUSIC-TABLES-BEGIN] gerado por scripts/gen_music.py — nao editar a mao
enum SongId { SONG_NONE = -1, SONG_LOADING, SONG_MENU, SONG_EXPLORE0, SONG_EXPLORE1, SONG_EXPLORE2, SONG_TENSION, SONG_CUTSCENE, SONG_ENDING, SONG_AVESSO, SONG_FAN_SOUL, SONG_FAN_KEY, SONG_FAN_SECRET, SONG_FAN_CHAPTER, SONG_FAN_DEATH, SONG_FAN_BOSS, SONG_COUNT };
static const MEvent EV_LOADING[] = {
  {0,50,16,1},{0,57,16,4},{0,74,4,3},{4,77,4,3},{4,86,3,3},{8,81,3,0},
  {8,89,3,3},{11,79,1,0},{12,62,4,0},{12,65,4,2},{12,69,4,4},{12,77,2,0},
  {12,93,3,3},{14,76,2,0},
};
static const MEvent EV_MENU[] = {
  {0,50,8,1},{0,62,2,2},{0,69,8,4},{0,74,4,3},{2,65,2,2},{4,69,2,2},
  {4,77,4,3},{6,65,2,2},{8,50,8,1},{8,62,2,2},{8,69,8,4},{8,81,6,3},
  {10,65,2,2},{12,69,2,2},{14,65,2,2},{14,79,2,3},{16,46,8,1},{16,58,2,2},
  {16,65,8,4},{16,77,4,3},{18,62,2,2},{20,65,2,2},{20,76,4,3},{22,62,2,2},
  {24,45,8,1},{24,57,2,2},{24,64,8,4},{24,76,4,3},{26,61,2,2},{28,64,2,2},
  {28,73,4,3},{30,61,2,2},{32,50,7,1},{32,62,1,2},{32,69,8,4},{32,74,2,0},
  {32,81,4,3},{33,65,1,2},{34,69,1,2},{34,77,2,0},{35,65,1,2},{36,57,3,1},
  {36,62,1,2},{36,81,4,0},{37,65,1,2},{38,69,1,2},{39,65,1,2},{40,46,7,1},
  {40,58,1,2},{40,65,8,4},{40,70,2,0},{41,62,1,2},{42,65,1,2},{42,74,2,0},
  {43,62,1,2},{44,53,3,1},{44,58,1,2},{44,77,4,0},{45,62,1,2},{46,65,1,2},
  {47,62,1,2},{48,53,1,2},{48,53,7,1},{48,60,8,4},{48,81,3,0},{49,57,1,2},
  {50,60,1,2},{51,57,1,2},{51,79,1,0},{52,53,1,2},{52,60,3,1},{52,77,2,0},
  {53,57,1,2},{54,60,1,2},{54,76,2,0},{55,57,1,2},{56,45,7,1},{56,57,1,2},
  {56,64,8,4},{56,76,4,0},{57,61,1,2},{58,64,1,2},{59,61,1,2},{60,52,3,1},
  {60,57,1,2},{60,73,4,0},{61,61,1,2},{62,64,1,2},{63,61,1,2},{64,43,7,1},
  {64,55,1,2},{64,62,8,4},{64,74,2,0},{64,81,4,3},{65,58,1,2},{66,62,1,2},
  {66,79,2,0},{67,58,1,2},{68,50,3,1},{68,55,1,2},{68,82,4,0},{69,58,1,2},
  {70,62,1,2},{71,58,1,2},{72,50,7,1},{72,62,1,2},{72,69,8,4},{72,81,3,0},
  {73,65,1,2},{74,69,1,2},{75,65,1,2},{75,79,1,0},{76,57,3,1},{76,62,1,2},
  {76,77,2,0},{77,65,1,2},{78,69,1,2},{78,76,2,0},{79,65,1,2},{80,46,7,1},
  {80,58,1,2},{80,65,8,4},{80,77,4,0},{81,62,1,2},{82,65,1,2},{83,62,1,2},
  {84,53,3,1},{84,58,1,2},{84,74,4,0},{85,62,1,2},{86,65,1,2},{87,62,1,2},
  {88,45,7,1},{88,57,1,2},{88,64,8,4},{88,73,6,0},{89,61,1,2},{90,64,1,2},
  {91,61,1,2},{92,52,3,1},{92,57,1,2},{93,61,1,2},{94,64,1,2},{95,61,1,2},
  {95,74,1,0},{96,50,7,1},{96,62,1,2},{96,69,8,4},{96,86,2,0},{96,86,4,3},
  {97,65,1,2},{98,69,1,2},{98,84,2,0},{99,65,1,2},{100,57,3,1},{100,62,1,2},
  {100,81,4,0},{101,65,1,2},{102,69,1,2},{103,65,1,2},{104,46,7,1},{104,58,1,2},
  {104,65,8,4},{104,82,4,0},{105,62,1,2},{106,65,1,2},{107,62,1,2},{108,53,3,1},
  {108,58,1,2},{108,81,2,0},{109,62,1,2},{110,65,1,2},{110,79,2,0},{111,62,1,2},
  {112,43,7,1},{112,55,1,2},{112,62,8,4},{112,79,2,0},{113,58,1,2},{114,62,1,2},
  {114,82,2,0},{115,58,1,2},{116,50,3,1},{116,55,1,2},{116,86,4,0},{117,58,1,2},
  {118,62,1,2},{119,58,1,2},{120,45,7,1},{120,57,1,2},{120,64,8,4},{120,81,4,0},
  {121,61,1,2},{122,64,1,2},{123,61,1,2},{124,52,3,1},{124,57,1,2},{124,85,4,0},
  {125,61,1,2},{126,64,1,2},{127,61,1,2},{128,50,7,1},{128,62,1,2},{128,69,8,4},
  {128,77,2,0},{128,86,4,3},{129,65,1,2},{130,69,1,2},{130,81,2,0},{131,65,1,2},
  {132,57,3,1},{132,62,1,2},{132,86,4,0},{133,65,1,2},{134,69,1,2},{135,65,1,2},
  {136,53,1,2},{136,53,7,1},{136,60,8,4},{136,84,4,0},{137,57,1,2},{138,60,1,2},
  {139,57,1,2},{140,53,1,2},{140,60,3,1},{140,81,4,0},{141,57,1,2},{142,60,1,2},
  {143,57,1,2},{144,46,7,1},{144,58,1,2},{144,65,8,4},{144,82,3,0},{145,62,1,2},
  {146,65,1,2},{147,62,1,2},{147,81,1,0},{148,53,3,1},{148,58,1,2},{148,79,2,0},
  {149,62,1,2},{150,65,1,2},{150,77,2,0},{151,62,1,2},{152,45,7,1},{152,57,1,2},
  {152,64,8,4},{152,76,4,0},{153,61,1,2},{154,64,1,2},{155,61,1,2},{156,52,3,1},
  {156,57,1,2},{156,73,3,0},{157,61,1,2},{158,64,1,2},{159,61,1,2},{159,74,1,0},
};
static const MEvent EV_EXPLORE0[] = {
  {0,50,8,1},{0,57,8,4},{0,74,8,3},{8,50,8,1},{8,57,8,4},{16,46,8,1},
  {16,53,8,4},{16,77,6,3},{22,76,2,3},{24,48,8,4},{24,53,8,1},{32,50,8,1},
  {32,57,8,4},{32,81,4,3},{36,79,4,3},{40,43,8,1},{40,50,8,4},{48,46,8,1},
  {48,53,8,4},{48,77,4,3},{52,76,4,3},{56,45,8,1},{56,52,8,4},{64,50,8,1},
  {64,57,8,4},{64,74,8,3},{72,50,8,1},{72,57,8,4},{80,46,8,1},{80,53,8,4},
  {80,70,4,3},{84,74,4,3},{88,48,8,4},{88,53,8,1},{96,43,8,1},{96,50,8,4},
  {96,69,4,3},{100,73,4,3},{104,50,8,1},{104,57,8,4},{112,46,8,1},{112,53,8,4},
  {112,74,6,3},{118,77,2,3},{120,45,8,1},{120,52,8,4},
};
static const MEvent EV_EXPLORE1[] = {
  {0,50,8,1},{0,57,8,4},{0,65,2,2},{0,74,8,3},{4,57,4,1},{4,65,2,2},
  {8,50,8,1},{8,57,8,4},{8,65,2,2},{12,57,4,1},{12,65,2,2},{16,46,8,1},
  {16,53,8,4},{16,62,2,2},{16,77,6,3},{20,53,4,1},{20,62,2,2},{22,76,2,3},
  {24,48,8,4},{24,53,8,1},{24,57,2,2},{28,57,2,2},{28,60,4,1},{32,50,8,1},
  {32,57,8,4},{32,65,2,2},{32,81,4,3},{36,57,4,1},{36,65,2,2},{36,79,4,3},
  {40,43,8,1},{40,50,8,4},{40,58,2,2},{44,50,4,1},{44,58,2,2},{48,46,8,1},
  {48,53,8,4},{48,62,2,2},{48,77,4,3},{52,53,4,1},{52,62,2,2},{52,76,4,3},
  {56,45,8,1},{56,52,8,4},{56,61,2,2},{60,52,4,1},{60,61,2,2},{64,50,8,1},
  {64,57,8,4},{64,65,2,2},{64,74,8,3},{68,57,4,1},{68,65,2,2},{72,50,8,1},
  {72,57,8,4},{72,65,2,2},{76,57,4,1},{76,65,2,2},{80,46,8,1},{80,53,8,4},
  {80,62,2,2},{80,70,4,3},{84,53,4,1},{84,62,2,2},{84,74,4,3},{88,48,8,4},
  {88,53,8,1},{88,57,2,2},{92,57,2,2},{92,60,4,1},{96,43,8,1},{96,50,8,4},
  {96,58,2,2},{96,69,4,3},{100,50,4,1},{100,58,2,2},{100,73,4,3},{104,50,8,1},
  {104,57,8,4},{104,65,2,2},{108,57,4,1},{108,65,2,2},{112,46,8,1},{112,53,8,4},
  {112,62,2,2},{112,74,6,3},{116,53,4,1},{116,62,2,2},{118,77,2,3},{120,45,8,1},
  {120,52,8,4},{120,61,2,2},{124,52,4,1},{124,61,2,2},
};
static const MEvent EV_EXPLORE2[] = {
  {0,50,8,1},{0,57,8,4},{0,62,1,2},{0,62,8,0},{0,74,8,3},{2,69,1,2},
  {3,65,1,2},{4,57,4,1},{6,69,1,2},{8,50,8,1},{8,57,8,4},{8,62,1,2},
  {10,69,1,2},{11,65,1,2},{12,57,4,1},{14,69,1,2},{16,46,8,1},{16,53,8,4},
  {16,58,1,2},{16,65,6,0},{16,77,6,3},{18,65,1,2},{19,62,1,2},{20,53,4,1},
  {22,64,2,0},{22,65,1,2},{22,76,2,3},{24,48,8,4},{24,53,1,2},{24,53,8,1},
  {26,60,1,2},{27,57,1,2},{28,60,4,1},{30,60,1,2},{32,50,8,1},{32,57,8,4},
  {32,62,1,2},{32,69,4,0},{32,81,4,3},{34,69,1,2},{35,65,1,2},{36,57,4,1},
  {36,67,4,0},{36,79,4,3},{38,69,1,2},{40,43,8,1},{40,50,8,4},{40,55,1,2},
  {42,62,1,2},{43,58,1,2},{44,50,4,1},{46,62,1,2},{48,46,8,1},{48,53,8,4},
  {48,58,1,2},{48,65,4,0},{48,77,4,3},{50,65,1,2},{51,62,1,2},{52,53,4,1},
  {52,64,4,0},{52,76,4,3},{54,65,1,2},{56,45,8,1},{56,52,8,4},{56,57,1,2},
  {58,64,1,2},{59,61,1,2},{60,52,4,1},{62,64,1,2},{64,50,8,1},{64,57,8,4},
  {64,62,1,2},{64,62,8,0},{64,74,8,3},{66,69,1,2},{67,65,1,2},{68,57,4,1},
  {70,69,1,2},{72,50,8,1},{72,57,8,4},{72,62,1,2},{74,69,1,2},{75,65,1,2},
  {76,57,4,1},{78,69,1,2},{80,46,8,1},{80,53,8,4},{80,58,1,2},{80,58,4,0},
  {80,70,4,3},{82,65,1,2},{83,62,1,2},{84,53,4,1},{84,62,4,0},{84,74,4,3},
  {86,65,1,2},{88,48,8,4},{88,53,1,2},{88,53,8,1},{90,60,1,2},{91,57,1,2},
  {92,60,4,1},{94,60,1,2},{96,43,8,1},{96,50,8,4},{96,55,1,2},{96,57,4,0},
  {96,69,4,3},{98,62,1,2},{99,58,1,2},{100,50,4,1},{100,61,4,0},{100,73,4,3},
  {102,62,1,2},{104,50,8,1},{104,57,8,4},{104,62,1,2},{106,69,1,2},{107,65,1,2},
  {108,57,4,1},{110,69,1,2},{112,46,8,1},{112,53,8,4},{112,58,1,2},{112,62,6,0},
  {112,74,6,3},{114,65,1,2},{115,62,1,2},{116,53,4,1},{118,65,1,2},{118,65,2,0},
  {118,77,2,3},{120,45,8,1},{120,52,8,4},{120,57,1,2},{122,64,1,2},{123,61,1,2},
  {124,52,4,1},{126,64,1,2},
};
static const MEvent EV_TENSION[] = {
  {0,38,2,5},{0,50,1,1},{1,50,1,1},{2,50,1,1},{3,38,1,5},{3,50,1,1},
  {4,50,1,1},{5,50,1,1},{6,51,1,1},{7,50,1,1},{8,38,2,5},{8,50,1,1},
  {8,75,4,0},{9,50,1,1},{10,50,1,1},{11,38,1,5},{11,50,1,1},{12,50,1,1},
  {12,68,4,3},{12,74,4,0},{13,50,1,1},{14,51,1,1},{15,50,1,1},{16,38,2,5},
  {16,50,1,1},{17,50,1,1},{18,50,1,1},{19,38,1,5},{19,50,1,1},{20,50,1,1},
  {21,50,1,1},{22,51,1,1},{23,50,1,1},{24,38,2,5},{24,50,1,1},{24,68,4,0},
  {25,50,1,1},{26,50,1,1},{27,38,1,5},{27,50,1,1},{28,50,1,1},{28,67,4,0},
  {28,68,4,3},{29,50,1,1},{30,51,1,1},{31,50,1,1},{32,38,2,5},{32,50,1,1},
  {33,50,1,1},{34,50,1,1},{35,38,1,5},{35,50,1,1},{36,50,1,1},{37,50,1,1},
  {38,51,1,1},{39,50,1,1},{40,38,2,5},{40,50,1,1},{40,73,4,0},{41,50,1,1},
  {42,50,1,1},{43,38,1,5},{43,50,1,1},{44,50,1,1},{44,68,4,3},{44,75,4,0},
  {45,50,1,1},{46,51,1,1},{47,50,1,1},{48,38,2,5},{48,50,1,1},{49,50,1,1},
  {50,50,1,1},{51,38,1,5},{51,50,1,1},{52,50,1,1},{53,50,1,1},{54,51,1,1},
  {55,50,1,1},{56,38,2,5},{56,50,1,1},{56,74,8,0},{57,50,1,1},{58,50,1,1},
  {59,38,1,5},{59,50,1,1},{60,50,1,1},{60,68,4,3},{61,50,1,1},{62,51,1,1},
  {63,50,1,1},
};
static const MEvent EV_CUTSCENE[] = {
  {0,50,8,1},{0,74,1,3},{0,74,4,3},{1,77,1,3},{2,81,1,3},{3,77,1,3},
  {4,77,4,3},{4,81,1,3},{5,77,1,3},{6,74,1,3},{7,77,1,3},{8,70,1,3},
  {9,74,1,3},{10,77,1,3},{11,74,1,3},{12,77,1,3},{13,74,1,3},{14,70,1,3},
  {15,74,1,3},{16,53,8,1},{16,65,1,3},{16,81,4,3},{17,69,1,3},{18,72,1,3},
  {19,69,1,3},{20,72,1,3},{20,79,4,3},{21,69,1,3},{22,65,1,3},{23,69,1,3},
  {24,69,1,3},{25,73,1,3},{26,76,1,3},{27,73,1,3},{28,76,1,3},{29,73,1,3},
  {30,69,1,3},{31,73,1,3},{32,50,8,1},{32,74,1,3},{32,77,4,3},{33,77,1,3},
  {34,81,1,3},{35,77,1,3},{36,76,4,3},{36,81,1,3},{37,77,1,3},{38,74,1,3},
  {39,77,1,3},{40,67,1,3},{41,70,1,3},{42,74,1,3},{43,70,1,3},{44,74,1,3},
  {45,70,1,3},{46,67,1,3},{47,70,1,3},{48,46,8,1},{48,70,1,3},{48,76,4,3},
  {49,74,1,3},{50,77,1,3},{51,74,1,3},{52,73,4,3},{52,77,1,3},{53,74,1,3},
  {54,70,1,3},{55,74,1,3},{56,69,1,3},{57,73,1,3},{58,76,1,3},{59,73,1,3},
  {60,76,1,3},{61,73,1,3},{62,69,1,3},{63,73,1,3},
};
static const MEvent EV_ENDING[] = {
  {0,50,7,1},{0,62,1,2},{0,69,8,4},{0,78,2,0},{1,66,1,2},{2,69,1,2},
  {2,81,2,0},{3,66,1,2},{4,57,3,1},{4,62,1,2},{4,86,4,0},{5,66,1,2},
  {6,69,1,2},{7,66,1,2},{8,47,7,1},{8,59,1,2},{8,66,8,4},{8,85,4,0},
  {9,62,1,2},{10,66,1,2},{11,62,1,2},{12,54,3,1},{12,59,1,2},{12,83,4,0},
  {13,62,1,2},{14,66,1,2},{15,62,1,2},{16,43,7,1},{16,55,1,2},{16,62,8,4},
  {16,81,2,0},{17,59,1,2},{18,62,1,2},{18,79,2,0},{19,59,1,2},{20,50,3,1},
  {20,55,1,2},{20,78,4,0},{21,59,1,2},{22,62,1,2},{23,59,1,2},{24,45,7,1},
  {24,57,1,2},{24,64,8,4},{24,76,6,0},{25,61,1,2},{26,64,1,2},{27,61,1,2},
  {28,52,3,1},{28,57,1,2},{29,61,1,2},{30,64,1,2},{30,78,2,0},{31,61,1,2},
  {32,50,7,1},{32,62,1,2},{32,69,8,4},{32,78,2,0},{33,66,1,2},{34,69,1,2},
  {34,81,2,0},{35,66,1,2},{36,57,3,1},{36,62,1,2},{36,86,4,0},{37,66,1,2},
  {38,69,1,2},{39,66,1,2},{40,47,7,1},{40,59,1,2},{40,66,8,4},{40,85,4,0},
  {41,62,1,2},{42,66,1,2},{43,62,1,2},{44,54,3,1},{44,59,1,2},{44,83,4,0},
  {45,62,1,2},{46,66,1,2},{47,62,1,2},{48,52,1,2},{48,52,7,1},{48,59,8,4},
  {48,81,4,0},{49,55,1,2},{50,59,1,2},{51,55,1,2},{52,52,1,2},{52,59,3,1},
  {52,79,4,0},{53,55,1,2},{54,59,1,2},{55,55,1,2},{56,45,7,1},{56,57,1,2},
  {56,64,8,4},{56,78,4,0},{57,61,1,2},{58,64,1,2},{59,61,1,2},{60,52,3,1},
  {60,57,1,2},{60,76,4,0},{61,61,1,2},{62,64,1,2},{63,61,1,2},{64,43,7,1},
  {64,55,2,2},{64,62,8,4},{64,74,4,3},{66,59,2,2},{68,62,2,2},{68,78,4,3},
  {70,59,2,2},{72,45,7,1},{72,57,2,2},{72,64,8,4},{72,76,4,3},{74,61,2,2},
  {76,64,2,2},{76,73,4,3},{78,61,2,2},{80,50,7,1},{80,62,2,2},{80,69,8,4},
  {80,74,8,3},{82,66,2,2},{84,69,2,2},{86,66,2,2},{88,50,7,1},{88,62,2,2},
  {88,69,8,4},{88,86,8,3},{90,66,2,2},{92,69,2,2},{94,66,2,2},
};
static const MEvent EV_AVESSO[] = {
  {0,45,8,1},{0,52,8,4},{0,61,2,2},{4,52,4,1},{4,61,2,2},{8,46,8,1},
  {8,47,2,5},{8,53,8,4},{8,62,2,2},{8,71,2,3},{10,50,6,5},{10,74,6,3},
  {12,53,4,1},{12,62,2,2},{16,50,8,1},{16,57,8,4},{16,65,2,2},{20,57,4,1},
  {20,65,2,2},{24,43,8,1},{24,50,8,4},{24,51,4,5},{24,58,2,2},{24,75,4,3},
  {28,50,4,1},{28,55,4,5},{28,58,2,2},{28,79,4,3},{32,48,8,4},{32,53,8,1},
  {32,57,2,2},{36,57,2,2},{36,60,4,1},{40,46,8,1},{40,50,4,5},{40,53,8,4},
  {40,62,2,2},{40,74,4,3},{44,53,4,1},{44,54,4,5},{44,62,2,2},{44,78,4,3},
  {48,50,8,1},{48,57,8,4},{48,65,2,2},{52,57,4,1},{52,65,2,2},{56,50,8,1},
  {56,50,8,5},{56,57,8,4},{56,65,2,2},{56,74,8,3},{60,57,4,1},{60,65,2,2},
  {64,45,8,1},{64,52,8,4},{64,61,2,2},{68,52,4,1},{68,61,2,2},{72,46,8,1},
  {72,48,4,5},{72,53,8,4},{72,62,2,2},{72,72,4,3},{76,47,4,5},{76,53,4,1},
  {76,62,2,2},{76,71,4,3},{80,43,8,1},{80,50,8,4},{80,58,2,2},{84,50,4,1},
  {84,58,2,2},{88,45,4,5},{88,50,8,1},{88,57,8,4},{88,65,2,2},{88,69,4,3},
  {92,43,4,5},{92,57,4,1},{92,65,2,2},{92,67,4,3},{96,48,8,4},{96,53,8,1},
  {96,57,2,2},{100,57,2,2},{100,60,4,1},{104,46,8,1},{104,48,2,5},{104,53,8,4},
  {104,62,2,2},{104,72,2,3},{106,47,6,5},{106,71,6,3},{108,53,4,1},{108,62,2,2},
  {112,50,8,1},{112,57,8,4},{112,65,2,2},{116,57,4,1},{116,65,2,2},{120,50,8,1},
  {120,50,8,5},{120,57,8,4},{120,65,2,2},{120,74,8,3},{124,57,4,1},{124,65,2,2},
};
static const MEvent EV_FAN_SOUL[] = {
  {0,50,8,1},{0,74,3,2},{0,81,3,3},{2,77,3,2},{2,86,5,3},{4,81,4,2},
};
static const MEvent EV_FAN_KEY[] = {
  {0,50,8,1},{0,74,2,0},{2,77,2,0},{4,81,2,0},{6,86,8,0},{6,89,8,3},
  {8,50,6,1},{8,57,6,4},
};
static const MEvent EV_FAN_SECRET[] = {
  {0,50,16,1},{0,74,4,3},{4,68,4,3},{8,69,4,3},{12,74,4,3},
};
static const MEvent EV_FAN_CHAPTER[] = {
  {0,50,8,1},{0,62,8,0},{0,65,8,2},{4,74,4,3},{8,57,8,1},{8,61,8,0},
  {8,64,8,2},{12,69,4,3},
};
static const MEvent EV_FAN_DEATH[] = {
  {0,50,16,1},{0,74,4,0},{4,73,4,0},{8,70,4,0},{12,69,4,0},
};
static const MEvent EV_FAN_BOSS[] = {
  {0,50,8,1},{0,62,4,0},{0,65,4,2},{4,57,4,1},{4,64,4,0},{4,67,4,2},
  {8,50,8,1},{8,66,8,0},{8,69,8,2},{8,86,8,3},
};
static const SongDef SONGS[SONG_COUNT] = {
  {EV_LOADING, 14, 400, 16, false},  // LOADING
  {EV_MENU, 258, 390, 160, true},  // MENU
  {EV_EXPLORE0, 46, 430, 128, true},  // EXPLORE0
  {EV_EXPLORE1, 94, 415, 128, true},  // EXPLORE1
  {EV_EXPLORE2, 140, 400, 128, true},  // EXPLORE2
  {EV_TENSION, 91, 240, 64, true},  // TENSION
  {EV_CUTSCENE, 76, 460, 64, true},  // CUTSCENE
  {EV_ENDING, 137, 360, 96, true},  // ENDING
  {EV_AVESSO, 108, 450, 128, true},  // AVESSO
  {EV_FAN_SOUL, 6, 150, 8, false},  // FAN_SOUL
  {EV_FAN_KEY, 8, 160, 14, false},  // FAN_KEY
  {EV_FAN_SECRET, 5, 220, 16, false},  // FAN_SECRET
  {EV_FAN_CHAPTER, 8, 220, 16, false},  // FAN_CHAPTER
  {EV_FAN_DEATH, 5, 320, 16, false},  // FAN_DEATH
  {EV_FAN_BOSS, 10, 180, 16, false},  // FAN_BOSS
};
enum SfxId { SFX_STEP_A, SFX_STEP_B, SFX_TURN, SFX_MENU_MOVE, SFX_MENU_OK, SFX_MENU_BACK, SFX_LOCKED, SFX_ATTACK, SFX_GHOST_FREED, SFX_GUARDIAN_HIT, SFX_HURT, SFX_DIALOG, SFX_SIGN, SFX_DOOR_LOCKED, SFX_DOOR_OPEN, SFX_ALTAR_DENIED, SFX_MAP, SFX_CANDLE, SFX_CHEST, SFX_HEART, SFX_CHARGE, SFX_NOVA, SFX_BOSS_WINDUP, SFX_BELL, SFX_CONFIRM_WIPE, SFX_QUACK, SFX_PURR, SFX_PARTY, SFX_PORTAL, SFX_DOBRE, SFX_HEARTBEAT, SFX_MUDO, SFX_DASH, SFX_BAT, SFX_RING, SFX_COUNT };
static const SfxNote SFXN_STEP_A[] = {{0,147,45,1}};
static const SfxNote SFXN_STEP_B[] = {{0,131,45,1}};
static const SfxNote SFXN_TURN[] = {{0,440,35,1},{35,587,45,1}};
static const SfxNote SFXN_MENU_MOVE[] = {{0,440,40,1}};
static const SfxNote SFXN_MENU_OK[] = {{0,587,60,1},{60,880,90,1}};
static const SfxNote SFXN_MENU_BACK[] = {{0,440,50,1},{50,294,80,1}};
static const SfxNote SFXN_LOCKED[] = {{0,147,90,1},{90,131,130,1}};
static const SfxNote SFXN_ATTACK[] = {{0,1175,30,1},{30,880,30,1},{60,698,50,1}};
static const SfxNote SFXN_GHOST_FREED[] = {{0,1175,70,1},{60,880,70,6},{120,698,120,1}};
static const SfxNote SFXN_GUARDIAN_HIT[] = {{0,156,140,1},{0,208,140,6}};
static const SfxNote SFXN_HURT[] = {{0,220,90,1},{80,156,160,1}};
static const SfxNote SFXN_DIALOG[] = {{0,698,45,1}};
static const SfxNote SFXN_SIGN[] = {{0,587,55,1},{55,698,70,1}};
static const SfxNote SFXN_DOOR_LOCKED[] = {{0,73,110,1},{130,73,110,1}};
static const SfxNote SFXN_DOOR_OPEN[] = {{0,147,120,1},{110,156,120,1},{220,165,160,1},{360,220,140,6}};
static const SfxNote SFXN_ALTAR_DENIED[] = {{0,220,140,1},{140,156,220,1}};
static const SfxNote SFXN_MAP[] = {{0,698,60,1},{60,587,90,1}};
static const SfxNote SFXN_CANDLE[] = {{0,1175,120,1},{90,1760,160,6}};
static const SfxNote SFXN_CHEST[] = {{0,294,80,1},{70,349,80,1},{140,440,80,1},{210,587,200,6},{210,698,200,1}};
static const SfxNote SFXN_HEART[] = {{0,880,60,1},{60,1175,110,6}};
static const SfxNote SFXN_CHARGE[] = {{0,587,50,1},{50,698,50,1},{100,880,50,1},{150,1175,120,6}};
static const SfxNote SFXN_NOVA[] = {{0,1175,40,1},{30,880,40,6},{60,698,50,1},{100,587,60,6},{150,440,120,1}};
static const SfxNote SFXN_BOSS_WINDUP[] = {{0,73,160,1},{0,104,160,6},{180,73,200,1},{180,104,200,6}};
static const SfxNote SFXN_BELL[] = {{0,294,900,6},{0,440,900,1},{1000,294,900,6},{1000,370,900,1},{2000,294,1200,6},{2000,440,1200,1}};
static const SfxNote SFXN_CONFIRM_WIPE[] = {{0,294,80,1},{100,294,80,1}};
static const SfxNote SFXN_QUACK[] = {{0,932,40,1},{40,698,90,1},{40,466,90,6}};
static const SfxNote SFXN_PURR[] = {{0,147,90,1},{110,147,90,1},{220,165,120,1}};
static const SfxNote SFXN_PARTY[] = {{0,587,60,1},{60,740,60,1},{120,880,60,1},{180,1175,160,6},{180,1480,160,1}};
static const SfxNote SFXN_PORTAL[] = {{0,1175,70,1},{60,831,70,6},{120,587,70,1},{180,415,70,6},{240,294,260,1},{240,1175,260,6}};
static const SfxNote SFXN_DOBRE[] = {{0,294,500,6},{0,440,500,1},{40,587,380,1}};
static const SfxNote SFXN_HEARTBEAT[] = {{0,73,70,1},{150,73,90,1}};
static const SfxNote SFXN_MUDO[] = {{0,104,420,1},{0,110,420,6},{200,73,500,1}};
static const SfxNote SFXN_DASH[] = {{0,440,30,1},{25,587,30,1},{50,880,60,6}};
static const SfxNote SFXN_BAT[] = {{0,1319,30,1},{40,1047,30,1},{80,784,60,6}};
static const SfxNote SFXN_RING[] = {{0,147,380,6},{0,220,300,1},{60,294,260,1}};
static const SfxDef SFXS[SFX_COUNT] = {
  {SFXN_STEP_A, 1, 45},  // STEP_A
  {SFXN_STEP_B, 1, 45},  // STEP_B
  {SFXN_TURN, 2, 80},  // TURN
  {SFXN_MENU_MOVE, 1, 40},  // MENU_MOVE
  {SFXN_MENU_OK, 2, 150},  // MENU_OK
  {SFXN_MENU_BACK, 2, 130},  // MENU_BACK
  {SFXN_LOCKED, 2, 220},  // LOCKED
  {SFXN_ATTACK, 3, 110},  // ATTACK
  {SFXN_GHOST_FREED, 3, 240},  // GHOST_FREED
  {SFXN_GUARDIAN_HIT, 2, 140},  // GUARDIAN_HIT
  {SFXN_HURT, 2, 240},  // HURT
  {SFXN_DIALOG, 1, 45},  // DIALOG
  {SFXN_SIGN, 2, 125},  // SIGN
  {SFXN_DOOR_LOCKED, 2, 240},  // DOOR_LOCKED
  {SFXN_DOOR_OPEN, 4, 500},  // DOOR_OPEN
  {SFXN_ALTAR_DENIED, 2, 360},  // ALTAR_DENIED
  {SFXN_MAP, 2, 150},  // MAP
  {SFXN_CANDLE, 2, 250},  // CANDLE
  {SFXN_CHEST, 5, 410},  // CHEST
  {SFXN_HEART, 2, 170},  // HEART
  {SFXN_CHARGE, 4, 270},  // CHARGE
  {SFXN_NOVA, 5, 270},  // NOVA
  {SFXN_BOSS_WINDUP, 4, 380},  // BOSS_WINDUP
  {SFXN_BELL, 6, 3200},  // BELL
  {SFXN_CONFIRM_WIPE, 2, 180},  // CONFIRM_WIPE
  {SFXN_QUACK, 3, 130},  // QUACK
  {SFXN_PURR, 3, 340},  // PURR
  {SFXN_PARTY, 5, 340},  // PARTY
  {SFXN_PORTAL, 6, 500},  // PORTAL
  {SFXN_DOBRE, 3, 500},  // DOBRE
  {SFXN_HEARTBEAT, 2, 240},  // HEARTBEAT
  {SFXN_MUDO, 3, 700},  // MUDO
  {SFXN_DASH, 3, 110},  // DASH
  {SFXN_BAT, 3, 140},  // BAT
  {SFXN_RING, 3, 380},  // RING
};
// [MUSIC-TABLES-END]

static const uint8_t VOICE_CHAN[6] = {0, 2, 3, 4, 5, 6};  // pulso -> canal 6
static int8_t curSong = SONG_NONE;
static unsigned long songStartMs = 0;
static uint16_t songNextEv = 0;
static uint32_t curSongLoop = 0;
static int8_t fanSong = SONG_NONE;              // fanfarra por cima
static unsigned long fanStartMs = 0;
static uint16_t fanNextEv = 0;
static int8_t curSfx = -1;
static unsigned long sfxStartMs = 0;
static uint8_t sfxNextNote = 0;
static int8_t sfxPitch = 0;                     // semitons (dialogo)
static unsigned long lastStepSfxMs = 0;
static char prevTileChar = 0;
static bool stepSfxAlt = false;

static float midiFreq(uint8_t midi) {
  return 440.0f * powf(2.0f, ((float)midi - 69.0f) / 12.0f);
}
static void playEvent(const SongDef& song, const MEvent& e) {
  uint16_t durMs = (uint16_t)(e.dur * song.stepMs);
  if (e.voice == 3) durMs = (uint16_t)(durMs * 1.6f);       // sino ressoa
  else if (e.voice != 5) durMs = (uint16_t)(durMs * 0.96f); // respiro
  M5.Speaker.tone(midiFreq(e.midi), durMs, VOICE_CHAN[e.voice], true);
}
// dispara eventos vencidos de um tema; retorna false se tema 1x acabou
static bool tickSong(int8_t id, unsigned long startMs, uint16_t& nextEv) {
  const SongDef& song = SONGS[id];
  unsigned long elapsed = millis() - startMs;
  uint32_t stepNow = elapsed / song.stepMs;
  if (song.loop) {
    uint32_t loopIdx = stepNow / song.loopSteps;
    uint32_t stepInLoop = stepNow % song.loopSteps;
    // eventos do loop atual ainda nao disparados (e os que ficaram
    // para tras na virada do loop, no maximo 1 passo de atraso)
    while (nextEv < song.count && song.ev[nextEv].step <= stepInLoop)
      playEvent(song, song.ev[nextEv++]);
    if (nextEv >= song.count && loopIdx != curSongLoop) {
      curSongLoop = loopIdx;  // virou o loop: recomeca os eventos
      nextEv = 0;
    }
    return true;
  }
  while (nextEv < song.count && song.ev[nextEv].step <= stepNow)
    playEvent(song, song.ev[nextEv++]);
  return stepNow < song.loopSteps;
}
// gancho do renderizador do trailer (tools/render anota cada som com o
// tempo do jogo); no aparelho nao existe e o compilador some com ele
#ifndef CB_SOUND_HOOK
#define CB_SOUND_HOOK(kind, id, pitch) ((void)0)
#endif
static void startSong(int8_t id) {
  if (id == curSong) return;
  CB_SOUND_HOOK('m', id, 0);
  curSong = id;
  songStartMs = millis();
  songNextEv = 0;
  curSongLoop = 0;
}
static void playFanfare(int8_t id) {
  if (!soundOn) return;
  CB_SOUND_HOOK('f', id, 0);
  fanSong = id;
  fanStartMs = millis();
  fanNextEv = 0;
}
static void sfxPlay(int8_t id, int8_t pitch = 0) {
  if (!soundOn) return;
  CB_SOUND_HOOK('s', id, pitch);
  curSfx = id;
  sfxStartMs = millis();
  sfxNextNote = 0;
  sfxPitch = pitch;
}
static void sfxTick() {
  if (!soundOn || curSfx < 0) return;
  const SfxDef& def = SFXS[curSfx];
  unsigned long elapsed = millis() - sfxStartMs;
  while (sfxNextNote < def.count && def.notes[sfxNextNote].atMs <= elapsed) {
    const SfxNote& n = def.notes[sfxNextNote++];
    float f = n.freq * powf(2.0f, sfxPitch / 12.0f);
    M5.Speaker.tone(f, n.durMs, n.chan, true);
  }
  if (elapsed > (unsigned long)def.totalMs + 60) curSfx = -1;
}
// qual tema toca agora (loading/menu/exploracao/tensao/cutscene/final)
static int8_t desiredSong() {
  switch (state) {
    case ST_LOADING: return loadingBoot ? (int8_t)SONG_LOADING : curSong;
    case ST_MENU: case ST_HELP: case ST_CHAPTERS: return SONG_MENU;
    case ST_CUTSCENE: return cutIsOutro ? SONG_ENDING : SONG_CUTSCENE;
    case ST_DEAD: return SONG_NONE;
    default: break;  // PLAY / MAP / DIALOG / DIARIO: mundo
  }
  if (inAvesso()) return SONG_AVESSO;   // v0.7.0: o tema espelhado
  Ghost& g = ghosts[GUARDIAN];
  bool nearGuardian = g.alive && (curRegion == 8 ||
      (px - g.x) * (px - g.x) + (py - g.y) * (py - g.y) < 220.0f * 220.0f);
  if (nearGuardian) return SONG_TENSION;
  return curZone == 0 ? SONG_EXPLORE0
       : curZone == 1 ? SONG_EXPLORE1 : SONG_EXPLORE2;
}
static void musicTick() {
  sfxTick();
  if (!soundOn) return;
  int8_t want = desiredSong();
  if (want != curSong) {
    // troca na fronteira do compasso (sem cortar a frase), exceto
    // entradas cinematograficas (loading/menu/cutscene/final/morte)
    bool immediate = want == SONG_LOADING || want == SONG_MENU ||
                     want == SONG_CUTSCENE || want == SONG_ENDING ||
                     want == SONG_NONE || curSong == SONG_NONE ||
                     curSong == SONG_LOADING;
    bool atBar = true;
    if (curSong >= 0 && SONGS[curSong].loop) {
      uint32_t stepNow = (millis() - songStartMs) / SONGS[curSong].stepMs;
      atBar = (stepNow % 8) == 0;
    }
    if (immediate || atBar) {
      if (want == SONG_NONE) { CB_SOUND_HOOK('m', -1, 0); M5.Speaker.stop(); curSong = SONG_NONE; }
      else startSong(want);
    }
  }
  if (fanSong >= 0) {  // fanfarra tem prioridade; tema retoma depois
    if (!tickSong(fanSong, fanStartMs, fanNextEv)) fanSong = SONG_NONE;
    return;
  }
  if (curSong >= 0 && !tickSong(curSong, songStartMs, songNextEv))
    curSong = SONG_NONE;  // tema 1x (loading) acabou; proximo assume
}

// ---------- Save (v0.4.0 = ver 3; migra v0.1/v0.2/v0.3) ----------
static const uint8_t VOLUME_TABLE[4] = {0, 70, 150, 230};
static void applyVolume() {
  soundOn = volumeLvl > 0;
  M5.Speaker.setVolume(VOLUME_TABLE[volumeLvl & 3]);
}
static void saveProgress() {
  prefs.begin("cryptbound", false);
  prefs.putUChar("ver", 3);
  prefs.putFloat("posx", px);
  prefs.putFloat("posy", py);
  prefs.putUChar("facing", (uint8_t)facing);
  prefs.putUChar("zone", unlockedZone);
  prefs.putUInt("flames", flamesMask);
  prefs.putUChar("keys", keysMask);
  prefs.putUShort("visited", visitedMask);
  prefs.putBool("finished", finished);
  prefs.putBool("sound", soundOn);   // mantido p/ downgrade
  prefs.putBool("wifi", wifiOn);
  // v0.4.0
  prefs.putUChar("vol", volumeLvl);
  prefs.putUChar("chests", chestsMask);
  prefs.putBool("boot", hasBoot);
  prefs.putChar("maxlives", maxLives);
  prefs.putUShort("deaths", deaths);
  prefs.putUInt("playsec", playSeconds);
  prefs.putFloat("cpx", cpX);
  prefs.putFloat("cpy", cpY);
  prefs.putBool("truend", finishedTrue);
  // v0.5.0 (mesma versao 3: chaves novas tem padrao seguro)
  prefs.putUChar("pages", pagesMask);
  prefs.putUChar("eggs", eggsMask);
  prefs.putBool("party", partyMode);
  prefs.putBool("gate", gateOpen);
  // v0.7.0
  prefs.putUChar("dobres", dobresMask);
  prefs.putBool("badalo", hasBadalo);
  // v0.8.0
  prefs.putUShort("avvis", avVisitedMask);
  // v0.10.0
  prefs.putUShort("ach", achMask);
  // idioma (PR #3): fora do progresso, o "novo jogo" nao apaga
  prefs.putUChar("lang", sanitizeLang(language));
  prefs.end();
}
static void loadProgress() {
  prefs.begin("cryptbound", true);
  uint8_t ver = prefs.getUChar("ver", 0);
  unlockedZone = prefs.getUChar("zone", 0);
  flamesMask = prefs.getUInt("flames", 0);
  keysMask = prefs.getUChar("keys", 0);
  finished = prefs.getBool("finished", false);
  soundOn = prefs.getBool("sound", true);
  wifiOn = prefs.getBool("wifi", true);
  language = sanitizeLang(prefs.getUChar("lang", LANG_PT));
  if (ver >= 2) {
    px = prefs.getFloat("posx", 0);
    py = prefs.getFloat("posy", 0);
    uint8_t f = prefs.getUChar("facing", DIR_RIGHT);
    facing = f <= 3 ? (Dir)f : DIR_RIGHT;
    visitedMask = prefs.getUShort("visited", 0);
  } else {  // save da v0.1 (salas): mantem almas/chaves, nasce no cemiterio
    px = py = 0;
    facing = DIR_RIGHT;
    visitedMask = 0;
  }
  if (ver >= 3) {
    volumeLvl = prefs.getUChar("vol", 2);
    chestsMask = prefs.getUChar("chests", 0);
    hasBoot = prefs.getBool("boot", false);
    maxLives = prefs.getChar("maxlives", 3);
    deaths = prefs.getUShort("deaths", 0);
    playSeconds = prefs.getUInt("playsec", 0);
    cpX = prefs.getFloat("cpx", -1);
    cpY = prefs.getFloat("cpy", -1);
    finishedTrue = prefs.getBool("truend", false);
    pagesMask = prefs.getUChar("pages", 0) & ((1u << N_PAGES) - 1);
    gateOpen = prefs.getBool("gate", false);
    eggsMask = prefs.getUChar("eggs", 0) & ((1u << N_EGGS) - 1);
    partyMode = prefs.getBool("party", false);
    dobresMask = prefs.getUChar("dobres", 0) & ((1u << N_DOBRES) - 1);
    hasBadalo = prefs.getBool("badalo", false);
    avVisitedMask = prefs.getUShort("avvis", 0) & ((1u << REGION_AVESSO) - 1);
    achMask = prefs.getUShort("ach", 0) & ((1u << N_ACH) - 1);
  } else {  // v0.3 ou antes: o som ON/OFF vira volume medio/mudo
    volumeLvl = soundOn ? 2 : 0;
    chestsMask = 0; hasBoot = false; maxLives = 3;
    deaths = 0; playSeconds = 0; cpX = cpY = -1; finishedTrue = false;
    pagesMask = 0; gateOpen = false; eggsMask = 0; partyMode = false;
    dobresMask = 0; hasBadalo = false; avVisitedMask = 0;
    achMask = 0;
  }
  prefs.end();
  if (unlockedZone >= N_ZONES) unlockedZone = N_ZONES - 1;
  if (volumeLvl > 3) volumeLvl = 2;
  if (maxLives < 3 || maxLives > MAX_LIVES) maxLives = 3;
  flamesMask &= (1u << TOTAL_FLAMES) - 1;
  // mascaras fora da faixa (save corrompido; PR #3) sao cortadas
  keysMask &= 3;
  visitedMask &= (uint16_t)((1u << N_REGIONS) - 1);
  chestsMask &= (uint8_t)((1u << N_CHESTS) - 1);
  achPending = 0;
  achRefresh(false);  // saves antigos ganham o que ja fizeram, sem aviso
  if (px < TILE || px > WORLD_W - TILE || py < TILE || py > WORLD_H - TILE) {
    px = ZONE_SPAWN[0][0] * TILE + TILE / 2;
    py = ZONE_SPAWN[0][1] * TILE + TILE / 2;
  }
  if (cpX < TILE || cpX > WORLD_W - TILE || cpY < TILE || cpY > WORLD_H - TILE)
    cpX = cpY = -1;
  // v0.8.0: o Avesso mudou de forma; quem salvou dentro de uma parede
  // (o Avesso pequeno da v0.7.0) volta para um lugar que anda
  if (!boxFree(px, py)) {
    px = ZONE_SPAWN[0][0] * TILE + TILE / 2;
    py = ZONE_SPAWN[0][1] * TILE + TILE / 2;
  }
  if (cpX > 0 && !boxFree(cpX, cpY)) cpX = cpY = -1;
}
static void resetProgress() {  // novo jogo: zera tudo menos som/Wi-Fi
  flamesMask = 0; keysMask = 0; visitedMask = 0;
  unlockedZone = 0; finished = false; finishedTrue = false;
  chestsMask = 0; hasBoot = false; maxLives = 3;
  deaths = 0; playSeconds = 0; playAccumMs = 0;
  cpX = cpY = -1; cpCandleTx = cpCandleTy = -1;
  pagesMask = 0; gateOpen = false;
  eggsMask = 0; catPets = 0;   // o modo festa fica (e uma preferencia)
  dobresMask = 0; hasBadalo = false;
  avVisitedMask = 0; curAvRegion = -1; mudoOn = false;
}
static int pagesTotal() {
  int n = 0;
  for (int i = 0; i < N_PAGES; i++) if (pagesMask & (1u << i)) n++;
  return n;
}
static int eggsTotal() {
  int n = 0;
  for (int i = 0; i < N_EGGS; i++) if (eggsMask & (1u << i)) n++;
  return n;
}
static void duckPos(float& x, float& y) {  // deriva devagar no lago
  x = DUCK_CX + sinf(millis() / 1700.0f) * 20.0f;
  y = DUCK_CY + sinf(millis() / 1100.0f) * 6.0f;
}
// abre a caixa de dialogo com um bloco de falas (NPC, placa, memoria...)
static void openDialog(const char* title, const char* const* lines,
                       uint8_t n, uint16_t accent, int8_t pitch) {
  dlgTitle = title; dlgLines = lines; dlgCount = n;
  dlgAccent = accent; dlgPitch = pitch;
  dialogLine = 0;
  state = ST_DIALOG;
  stateMs = millis();
}
static void openScriptDialog(const Script& sc, uint16_t accent) {
  openDialog(scriptTitle(sc), scriptLines(sc), sc.n, accent, 3);
}
// cena de corte (tela cheia, com cenario)
static void startCutscene(const Script* sc, bool outro) {
  cutScript = sc;
  cutIsOutro = outro;
  cutLine = 0;
  state = ST_CUTSCENE;
  stateMs = millis();
}
static int flamesTotal() {
  int n = 0;
  for (int i = 0; i < TOTAL_FLAMES; i++) if (flamesMask & (1u << i)) n++;
  return n;
}
static void showToast(const char* msg) {
  strncpy(toast, msg, sizeof(toast) - 1);
  toast[sizeof(toast) - 1] = 0;
  toastUntil = millis() + 2400;
}
// segredo achado: fanfarra na 1a vez, salva e mostra o aviso
static void findEgg(int id, const char* msg) {
  if (!(eggsMask & (1u << id))) {
    eggsMask |= (1u << id);
    playFanfare(SONG_FAN_SECRET);
    saveProgress();
    char buf[44];
    snprintf(buf, sizeof(buf), TR("Segredo %d/%d: %s", "Secret %d/%d: %s"), eggsTotal(), N_EGGS, msg);
    showToast(buf);
  } else {
    showToast(msg);
  }
}

// ---------- O Avesso (v0.7.0): ajudantes ----------
static bool inAvesso() { return py >= AV_Y0 * TILE; }
static bool portalOpen() { return pagesMask & (1u << PORTAL_PAGE); }
static int dobresTotal() {
  int n = 0;
  for (int i = 0; i < N_DOBRES; i++) if (dobresMask & (1u << i)) n++;
  return n;
}
static unsigned long chargeMs() { return hasBadalo ? CHARGE_BADALO_MS : CHARGE_MS; }
// o Mudo existe enquanto a Vela esta no Avesso com algum dobre e sem o badalo
static bool mudoActive() { return inAvesso() && dobresMask != 0 && !hasBadalo; }
static bool mudoVisible() { return mudoActive() && mudoOn && millis() >= mudoGoneUntil; }
// medo (0..1): quanto mais perto o Mudo, menor a luz e mais forte o coracao
static float mudoFear() {
  if (!mudoVisible()) return 0;
  float dx = mudoX - px, dy = mudoY - py;
  float d = sqrtf(dx * dx + dy * dy);
  float f = 1.0f - d / 130.0f;
  return f < 0 ? 0 : (f > 1 ? 1 : f);
}

// ---------- Mundo: tiles, colisao, regioes ----------
// v0.8.0: o Avesso e a cripta espelhada (coluna x vira 63 - x). O que e
// trancado em cima esta aberto embaixo (portas, portao, parede falsa);
// o altar vira o altar negro ('Y'); a alavanca e so ossos.
static char tileAt(int tx, int ty) {
  if (tx < 0 || ty < 0 || tx >= MAP_W || ty >= MAP_H) return '#';
  if (ty < CRYPT_H) return WORLD[ty][tx];
  char c = WORLD[ty - AV_Y0][MAP_W - 1 - tx];
  switch (c) {
    case 'D': case 'E': case 'G': return 'o';
    case 'f': return '.';
    case 'L': return 'b';
    case '@': return 'Y';
    default: return c;
  }
}
static bool tileSolid(char c) {
  switch (c) {
    case '#': case 'A': case 't': case 'B': case 'C':
    case 'P': case '~': case '@': case 'Y':
      return true;
    case 'x': case 'k': case 'S': case 'T': case 'L':
      return true;
    case 'D': return !(keysMask & 1);   // porta da chave de pedra
    case 'E': return !(keysMask & 2);   // porta da chave do silencio
    case 'G': return !gateOpen;         // portao do atalho
    default: return false;              // . , + = o f ^ b w andam
  }
}
// caixa de colisao do boneco: 10x8 px nos "pes" (visao de cima)
static bool boxFree(float cx, float cy) {
  const float hw = 5.0f, hh = 4.0f;
  int tx0 = (int)((cx - hw) / TILE), tx1 = (int)((cx + hw - 0.01f) / TILE);
  int ty0 = (int)((cy - hh) / TILE), ty1 = (int)((cy + hh - 0.01f) / TILE);
  for (int ty = ty0; ty <= ty1; ty++)
    for (int tx = tx0; tx <= tx1; tx++)
      if (tileSolid(tileAt(tx, ty))) return false;
  return true;
}
static int8_t regionAt(float wx, float wy) {
  int tx = (int)(wx / TILE), ty = (int)(wy / TILE);
  for (int i = 0; i < N_REGIONS; i++)
    if (tx >= REGIONS[i].x0 && tx <= REGIONS[i].x1 &&
        ty >= REGIONS[i].y0 && ty <= REGIONS[i].y1)
      return (int8_t)i;
  return -1;
}
// v0.8.0: no Avesso, cada lugar e o reflexo de uma regiao da cripta
static int8_t avRegionAt(float wx, float wy) {
  if (wy < AV_Y0 * TILE) return -1;
  int8_t r = regionAt(WORLD_W - wx, wy - AV_Y0 * TILE);
  return r < REGION_AVESSO ? r : -1;
}
// o nome do reflexo e o nome da regiao ao contrario ("Oiretimec")
static void avName(int8_t r, char* out, size_t n) {
  const char* nm = regionName(r >= 0 ? r : REGION_AVESSO);
  size_t len = strlen(nm);
  if (len >= n) len = n - 1;
  for (size_t i = 0; i < len; i++) {
    char c = nm[len - 1 - i];
    if (c >= 'A' && c <= 'Z') c = (char)(c - 'A' + 'a');
    out[i] = c;
  }
  out[len] = 0;
  if (len && out[0] >= 'a' && out[0] <= 'z') out[0] = (char)(out[0] - 'a' + 'A');
}
// capitulo do lugar: pela regiao (Catacumbas sao do capitulo 2 mesmo a
// oeste); fora de regiao (portas na divisa), pela coluna
static uint8_t zoneAt(float wx, float wy) {
  int8_t r = regionAt(wx, wy);
  if (r >= 0) return REGIONS[r].zone;
  int tx = (int)(wx / TILE);
  return tx < 21 ? 0 : (tx < 45 ? 1 : 2);
}
static void resetGhosts() {
  for (int i = 0; i < MAX_GHOST; i++) {
    Ghost& g = ghosts[i];
    int h = i <= GUARDIAN ? i : GUARDIAN;  // invocados nascem no trono
    bool eco = i >= ECO_FIRST;             // Reflexos moram no Avesso
    g.hx = g.x = (eco ? ECO_HOME[i - ECO_FIRST][0] : GHOST_HOME[h][0]) * TILE + TILE / 2;
    g.hy = g.y = (eco ? ECO_HOME[i - ECO_FIRST][1] : GHOST_HOME[h][1]) * TILE + TILE / 2;
    g.dir = DIR_DOWN;
    g.alive = i <= GUARDIAN || eco;
    g.guardian = (i == GUARDIAN);
    g.nextTurnMs = millis() + 600 + i * 370;
    g.hp = g.guardian ? GUARDIAN_HP : 1;
    g.mode = GM_FLOAT;
    g.dvx = g.dvy = 0;
    g.modeUntil = millis() + 2500;
    g.invulnUntil = 0;
  }
  for (int i = 0; i < MAX_PICKUP; i++) pickups[i].active = false;
  for (int i = 0; i < N_BATS; i++) {   // morcegos (v0.9.0)
    Bat& b = bats[i];
    b.x = (BATS[i].x0 + (BATS[i].x1 - BATS[i].x0) * (i % 2 ? 0.7f : 0.3f)) * TILE + 8;
    b.y = BATS[i].y * TILE + 8;
    b.dir = i % 2 ? -1.0f : 1.0f;
    b.ph = i * 1.7f;
    b.alive = true;
    b.respawnAt = 0;
  }
  ringOn = false;
}
static void placeAtZone(uint8_t z) {
  px = ZONE_SPAWN[z][0] * TILE + TILE / 2;
  py = ZONE_SPAWN[z][1] * TILE + TILE / 2;
  facing = DIR_RIGHT;
  curZone = z;
  curRegion = regionAt(px, py);
  if (curRegion >= 0) visitedMask |= (1u << curRegion);
  camX = px - SCR_W / 2;
  camY = py - SCR_H / 2;
}
static void startZone(uint8_t z, bool withCutscene) {
  lives = maxLives;
  cpX = cpY = -1; cpCandleTx = cpCandleTy = -1;
  resetGhosts();
  placeAtZone(z);
  if (z > unlockedZone) unlockedZone = z;
  saveProgress();
  cutPrologue = false;
  if (withCutscene) startCutscene(&INTRO[z], false);
  else { state = ST_PLAY; stateMs = millis(); }
}

// ---------- Particulas (coordenadas do mundo) ----------
static void burst(float x, float y, uint16_t col, int n) {
  int added = 0;
  for (int i = 0; i < MAX_PART && added < n; i++) {
    if (parts[i].life > 0) continue;
    float a = added * 2.4f;
    parts[i] = {x, y, cosf(a) * 1.1f, sinf(a) * 1.1f - 0.5f, col, 22};
    added++;
  }
}
static void updateParticles() {
  for (int i = 0; i < MAX_PART; i++) {
    if (!parts[i].life) continue;
    parts[i].life--;
    parts[i].x += parts[i].vx;
    parts[i].y += parts[i].vy;
    int sx = (int)parts[i].x - (int)camX;
    int sy = (int)parts[i].y - (int)camY;
    if (sx >= 0 && sx < SCR_W && sy >= 0 && sy < SCR_H)
      gfx.fillCircle(sx, sy, 1, parts[i].col);
  }
}

// ---------- Arte por codigo: tiles top-down ----------
static uint16_t hash2(int x, int y) {
  uint16_t h = (uint16_t)(x * 374761393u + y * 668265263u);
  h = (h ^ (h >> 13)) * 1274126177u;
  return h ^ (h >> 16);
}

static const uint16_t C_OUTLINE = RGB565(2, 3, 3);
static uint16_t darken(uint16_t c) {   // ~75% do brilho
  return ((c >> 1) & 0x7BEF) + ((c >> 2) & 0x39E7);
}
static uint16_t lighten(uint16_t c) {  // aproxima 1/3 do branco
  int r = (c >> 11) & 31, g = (c >> 5) & 63, b = c & 31;
  r += (31 - r) / 3; g += (63 - g) / 3; b += (31 - b) / 3;
  return (uint16_t)((r << 11) | (g << 5) | b);
}

static bool isWallTile(char c) { return c == '#' || c == 'f' || c == 'T'; }
static bool isGrassTile(char c) { return c == ',' || c == 'A' || c == 't'; }
// tiles de decoracao herdam o chao dos vizinhos (grama ou pedra)
static bool grassAround(int tx, int ty) {
  return isGrassTile(tileAt(tx - 1, ty)) || isGrassTile(tileAt(tx + 1, ty)) ||
         isGrassTile(tileAt(tx, ty - 1)) || isGrassTile(tileAt(tx, ty + 1));
}

// parede com volume: se ha parede embaixo, vemos o topo (telhado de
// pedra); se nao, vemos a face de tijolos com uma tampa por cima.
static void drawWallTile(int tx, int ty, int sx, int sy, uint16_t h, bool alt) {
  bool below = isWallTile(tileAt(tx, ty + 1));
  if (below) {  // topo da parede: laje escura com juntas
    gfx.fillRect(sx, sy, TILE, TILE, RGB565(36, 38, 41));
    gfx.drawFastHLine(sx, sy + 7, TILE, RGB565(26, 27, 30));
    gfx.drawFastVLine(sx + (alt ? 5 : 10), sy, 7, RGB565(26, 27, 30));
    gfx.drawFastVLine(sx + (alt ? 12 : 3), sy + 8, 8, RGB565(26, 27, 30));
    if (h % 5 == 0) gfx.drawPixel(sx + 2 + h % 11, sy + 3, RGB565(56, 58, 60));
    if (!isWallTile(tileAt(tx - 1, ty)))
      gfx.drawFastVLine(sx, sy, TILE, RGB565(64, 67, 70));
    if (!isWallTile(tileAt(tx + 1, ty)))
      gfx.drawFastVLine(sx + 15, sy, TILE, RGB565(14, 15, 17));
    return;
  }
  // tampa (topo visto de cima) + face de tijolos
  gfx.fillRect(sx, sy, TILE, 5, RGB565(40, 42, 45));
  gfx.drawFastHLine(sx, sy, TILE, RGB565(70, 73, 76));
  gfx.drawFastHLine(sx, sy + 4, TILE, RGB565(84, 88, 90));
  gfx.fillRect(sx, sy + 5, TILE, 11, C_WALL);
  gfx.drawFastHLine(sx, sy + 9, TILE, C_WALL_D);
  gfx.drawFastHLine(sx, sy + 13, TILE, C_WALL_D);
  gfx.drawFastVLine(sx + (alt ? 4 : 11), sy + 5, 4, C_WALL_D);
  gfx.drawFastVLine(sx + (alt ? 11 : 4), sy + 10, 3, C_WALL_D);
  gfx.drawFastHLine(sx, sy + 15, TILE, RGB565(10, 11, 12));
  gfx.drawFastHLine(sx + 1, sy + 6, 3, RGB565(66, 69, 72));  // luz no tijolo
  if (h % 4 == 0)  // musgo escorrendo
    gfx.drawFastVLine(sx + 2 + (h >> 3) % 11, sy + 5, 5, RGB565(24, 38, 29));
  if (h % 8 == 0)
    gfx.drawLine(sx + 3, sy + 13, sx + 7, sy + 9, RGB565(24, 25, 28));
}

// ---------- O Avesso (v0.8.0): a versao sombria dos tiles ----------
// Cores escritas "pre-tinta": o pos-processo troca vermelho <-> azul,
// entao o que e azul aqui vira sangue na tela, e o laranja vira frio.
static const uint16_t AV_BLOODTEAR = RGB565(26, 18, 150);   // vira vermelho
static const uint16_t AV_VIOLET = RGB565(220, 96, 150);     // vira violeta
static bool drawAvessoTile(char c, int tx, int ty, int sx, int sy, uint16_t h) {
  switch (c) {
    case 'A':  // arvore branca e seca: so galhos, como dedos
      gfx.fillEllipse(sx + 9, sy + 14, 6, 2, RGB565(8, 10, 12));
      gfx.fillRect(sx + 7, sy + 6, 3, 10, RGB565(186, 180, 168));
      gfx.drawFastVLine(sx + 9, sy + 6, 10, RGB565(120, 116, 108));
      gfx.drawLine(sx + 8, sy + 8, sx + 2, sy + 1, RGB565(186, 180, 168));
      gfx.drawLine(sx + 8, sy + 7, sx + 14, sy + 0, RGB565(186, 180, 168));
      gfx.drawLine(sx + 8, sy + 6, sx + 8, sy - 2, RGB565(150, 146, 136));
      gfx.drawLine(sx + 4, sy + 4, sx + 1, sy + 5, RGB565(150, 146, 136));
      gfx.drawLine(sx + 12, sy + 3, sx + 15, sy + 4, RGB565(150, 146, 136));
      gfx.drawLine(sx + 8, sy + 11, sx + 13, sy + 9, RGB565(150, 146, 136));
      if (h % 3 == 0) {  // um corvo parado no galho
        gfx.fillRect(sx + 12, sy, 3, 2, C_OUTLINE);
        gfx.drawPixel(sx + 15, sy, RGB565(40, 40, 200));
      }
      return true;
    case 't': {  // cova aberta: buraco, terra revirada e a lapide caida
      gfx.fillEllipse(sx + 8, sy + 9, 6, 5, RGB565(40, 30, 24));
      gfx.fillEllipse(sx + 8, sy + 9, 5, 4, C_OUTLINE);
      gfx.fillEllipse(sx + 8, sy + 11, 4, 2, RGB565(6, 5, 8));
      gfx.fillTriangle(sx + 1, sy + 15, sx + 6, sy + 15, sx + 3, sy + 11,
                       RGB565(56, 42, 32));
      gfx.fillRect(sx + 10, sy + 1, 6, 3, RGB565(84, 88, 86));   // lapide tombada
      gfx.drawFastHLine(sx + 10, sy + 3, 6, RGB565(50, 54, 52));
      if (h & 1) {  // ossos de dedo na borda
        gfx.drawFastVLine(sx + 5, sy + 6, 3, C_BONE);
        gfx.drawFastVLine(sx + 7, sy + 5, 3, C_BONE);
      }
      return true;
    }
    case 'C': {  // vela negra: cera preta e chama violeta fria
      int fl = (millis() / 150 + tx * 3 + ty) % 2;
      gfx.fillEllipse(sx + 8, sy + 9, 6 + fl, 4, RGB565(40, 18, 38));
      gfx.fillRect(sx + 5, sy + 13, 6, 2, RGB565(30, 28, 34));
      gfx.fillRect(sx + 6, sy + 6, 4, 7, RGB565(18, 16, 22));
      gfx.drawFastVLine(sx + 9, sy + 7, 6, RGB565(44, 40, 52));
      gfx.fillTriangle(sx + 6, sy + 6, sx + 10, sy + 6, sx + 8, sy - fl, AV_VIOLET);
      gfx.drawPixel(sx + 8, sy + 4, RGB565(250, 220, 250));
      return true;
    }
    case 'S': {  // anjo de pedra chorando sangue, de costas
      const uint16_t st = RGB565(96, 100, 98), sd = RGB565(58, 62, 60);
      gfx.fillEllipse(sx + 8, sy + 15, 7, 1, RGB565(10, 12, 12));
      gfx.fillRect(sx + 3, sy + 11, 10, 4, sd);
      gfx.fillTriangle(sx + 1, sy + 1, sx + 6, sy + 5, sx + 4, sy + 11, sd);
      gfx.fillTriangle(sx + 15, sy + 1, sx + 10, sy + 5, sx + 12, sy + 11, sd);
      gfx.fillTriangle(sx + 5, sy + 11, sx + 11, sy + 11, sx + 8, sy + 3, st);
      gfx.fillCircle(sx + 8, sy + 3, 2, st);
      gfx.drawFastVLine(sx + 7, sy + 4, 8, AV_BLOODTEAR);
      gfx.drawFastVLine(sx + 9, sy + 5, 6, AV_BLOODTEAR);
      gfx.fillRect(sx + 6, sy + 13, 5, 2, AV_BLOODTEAR);   // poca aos pes
      return true;
    }
    case 'Y': {  // altar negro: pedra preta e um sino rachado sem badalo
      int fl = (millis() / 300) % 2;
      gfx.fillRect(sx, sy, TILE, TILE, RGB565(12, 10, 14));
      gfx.drawRect(sx, sy, TILE, TILE, AV_VIOLET);
      gfx.drawRect(sx + 1, sy + 1, TILE - 2, TILE - 2, RGB565(60, 30, 50));
      gfx.fillTriangle(sx + 4, sy + 12, sx + 12, sy + 12, sx + 8, sy + 3, RGB565(30, 26, 34));
      gfx.fillCircle(sx + 8, sy + 5, 2, RGB565(30, 26, 34));
      gfx.drawLine(sx + 7, sy + 5, sx + 9, sy + 11, AV_VIOLET);   // a rachadura
      if (fl) gfx.drawPixel(sx + 8, sy + 8, RGB565(250, 220, 250));
      return true;
    }
    case ',':  // maos de osso saindo da terra (raras)
      if (h % 23 == 0) {
        int hx = sx + 4 + (h >> 4) % 7, hy = sy + 12;
        gfx.fillRect(hx, hy - 2, 5, 3, C_BONE_D);
        for (int f = 0; f < 4; f++)
          gfx.drawFastVLine(hx + f + (f > 1), hy - 6 + (f == 0 || f == 3), 4 - (f == 3), C_BONE);
      }
      return false;
    case '.': case '+':  // marcas de unha no chao
      if (h % 13 == 0) {
        int ux = sx + 3 + (h >> 5) % 6, uy = sy + 3 + (h >> 8) % 6;
        for (int f = 0; f < 3; f++)
          gfx.drawLine(ux + f * 2, uy, ux + f * 2 + 3, uy + 6, RGB565(10, 10, 12));
      }
      return false;
    default:
      return false;
  }
}

static void drawTile(int tx, int ty, int sx, int sy) {
  char c = tileAt(tx, ty);
  uint16_t h = hash2(tx, ty);
  bool alt = ((tx + ty) & 1) != 0;
  if (isWallTile(c)) {
    drawWallTile(tx, ty, sx, sy, h, alt);
    if (c == 'T') {  // tocha na parede: brilho ambar tremendo
      int fl = (millis() / 110 + tx) % 3;
      gfx.fillCircle(sx + 8, sy + 7, 5 + (fl == 1), RGB565(70, 50, 22));
      gfx.fillRect(sx + 7, sy + 8, 3, 6, C_TRUNK);
      gfx.fillRect(sx + 6, sy + 7, 5, 2, RGB565(90, 90, 92));
      gfx.fillTriangle(sx + 5, sy + 7, sx + 11, sy + 7,
                       sx + 8 + (fl == 2) - (fl == 0), sy - 1 - (fl == 1), C_FLAME2);
      gfx.fillTriangle(sx + 7, sy + 7, sx + 9, sy + 7, sx + 8, sy + 3,
                       RGB565(255, 236, 170));
    }
    return;
  }
  // tiles de decoracao usam o chao dos vizinhos
  bool deco = c == 'b' || c == 'w' || c == 'x' || c == 'k' || c == 'S' ||
              c == 'L' || c == 'G';
  bool grass = isGrassTile(c) || (deco && grassAround(tx, ty));
  uint16_t base = grass ? (alt ? C_GRASS : C_GRASS2)
                        : (alt ? C_FLOOR : C_FLOOR2);
  if (c == '+') base = C_PATH;
  if (c == '~') base = alt ? C_WATER : RGB565(8, 20, 30);
  gfx.fillRect(sx, sy, TILE, TILE, base);
  // textura do chao: rejunte de pedra, manchas e graos (hash = estavel)
  if (!grass && c != '+' && c != '~' && c != '=') {
    gfx.drawFastHLine(sx, sy + 15, TILE, RGB565(14, 15, 17));
    gfx.drawFastVLine(sx + (alt ? 7 : 15), sy, TILE, RGB565(20, 21, 24));
    if (h % 4 == 0)
      gfx.fillRect(sx + 2 + (h >> 3) % 10, sy + 3 + (h >> 6) % 9,
                   3, 2, RGB565(38, 39, 42));
    if (h % 7 == 0)  // musgo morto entre as pedras
      gfx.drawFastHLine(sx + 2 + (h >> 5) % 9, sy + 13, 4, RGB565(24, 38, 29));
  }
  if (grass) {
    if (h % 3 == 0)  // terra revirada
      gfx.fillEllipse(sx + 4 + (h >> 3) % 8, sy + 5 + (h >> 6) % 8,
                      3, 1, RGB565(34, 28, 22));
    if (h % 9 == 0)  // pedrinha / osso esquecido
      gfx.drawFastHLine(sx + 3 + (h >> 4) % 9, sy + 11, 3, C_BONE_D);
  }
  // sombra que a parede de cima joga no chao (da profundidade)
  if (c != '~' && isWallTile(tileAt(tx, ty - 1))) {
    gfx.fillRect(sx, sy, TILE, 3, RGB565(12, 13, 15));
    for (int i = (ty & 1); i < TILE; i += 2) gfx.drawPixel(sx + i, sy + 3, RGB565(12, 13, 15));
  }
  if (ty >= AV_Y0 && drawAvessoTile(c, tx, ty, sx, sy, h)) return;
  switch (c) {
    case ',':  // tufos secos, galhos caidos e flores palidas raras
      if (h % 3 == 0) {
        int gx = sx + 3 + (h % 9), gy = sy + 5 + (h >> 4) % 8;
        gfx.drawFastVLine(gx, gy, 4, C_TREE2);
        gfx.drawFastVLine(gx + 3, gy + 1, 3, C_TREE2);
        gfx.drawPixel(gx + 1, gy - 1, RGB565(52, 58, 40));
      }
      if (h % 11 == 0)
        gfx.drawLine(sx + 2, sy + 13, sx + 9, sy + 10, C_TRUNK);
      if (h % 23 == 0) {
        int fx = sx + 4 + (h >> 7) % 8, fy = sy + 4 + (h >> 9) % 6;
        gfx.drawFastVLine(fx, fy + 1, 3, C_TREE2);
        gfx.drawPixel(fx - 1, fy, RGB565(170, 160, 190));
        gfx.drawPixel(fx + 1, fy, RGB565(170, 160, 190));
        gfx.drawPixel(fx, fy - 1, RGB565(170, 160, 190));
        gfx.drawPixel(fx, fy, C_GOLD);
      }
      break;
    case '.':  // rachaduras na pedra
      if (h % 5 == 0) {
        gfx.drawLine(sx + 3, sy + 11, sx + 8, sy + 7, C_WALL_D);
        gfx.drawLine(sx + 8, sy + 7, sx + 11, sy + 9, C_WALL_D);
      }
      break;
    case '+':  // caminho de terra escura com pedrinhas
      if (tileAt(tx, ty - 1) != '+')
        gfx.drawFastHLine(sx, sy, TILE, RGB565(44, 38, 32));
      if (tileAt(tx, ty + 1) != '+')
        gfx.drawFastHLine(sx, sy + 15, TILE, RGB565(44, 38, 32));
      if (tileAt(tx - 1, ty) != '+')
        gfx.drawFastVLine(sx, sy, TILE, RGB565(44, 38, 32));
      if (tileAt(tx + 1, ty) != '+')
        gfx.drawFastVLine(sx + 15, sy, TILE, RGB565(44, 38, 32));
      gfx.fillCircle(sx + 4 + (h % 8), sy + 4 + (h >> 3) % 8, 1,
                     RGB565(88, 78, 66));
      if (h % 4 == 0)
        gfx.fillCircle(sx + 3 + (h >> 5) % 10, sy + 10, 1, RGB565(40, 34, 28));
      break;
    case '=':  // ponte de madeira apodrecida sobre o poco
      gfx.fillRect(sx, sy, TILE, TILE, RGB565(72, 54, 38));
      for (int i = 0; i < 4; i++)
        gfx.drawFastHLine(sx, sy + 3 + i * 4, TILE, RGB565(45, 34, 26));
      gfx.drawFastVLine(sx, sy, TILE, RGB565(36, 27, 20));
      gfx.drawFastVLine(sx + 15, sy, TILE, RGB565(36, 27, 20));
      gfx.drawPixel(sx + 3, sy + 1 + (h % 3) * 4, RGB565(110, 108, 100));  // prego
      gfx.drawPixel(sx + 12, sy + 5 + (h % 2) * 4, RGB565(110, 108, 100));
      gfx.drawPixel(sx + 2 + (h % 11), sy + 7, RGB565(30, 38, 28));
      break;
    case '~': {  // agua negra, reflexo frio e espuma na margem
      int ph = (millis() / 420 + tx + ty) % 2;
      gfx.drawFastHLine(sx + 2 + ph * 3, sy + 6, 6, C_WATER2);
      gfx.drawFastHLine(sx + 7 - ph * 3, sy + 11, 6, C_WATER2);
      if (h % 6 == 0)
        gfx.drawPixel(sx + 4 + (h >> 3) % 8, sy + 8, RGB565(70, 96, 102));
      const uint16_t edge = RGB565(16, 22, 24), foam = RGB565(78, 100, 104);
      if (tileAt(tx, ty - 1) != '~' && tileAt(tx, ty - 1) != '=') {
        gfx.fillRect(sx, sy, TILE, 3, edge);  // margem de terra molhada
        for (int i = ph; i < TILE; i += 3) gfx.drawPixel(sx + i, sy + 3, foam);
      }
      if (tileAt(tx, ty + 1) != '~' && tileAt(tx, ty + 1) != '=')
        for (int i = 1 - ph; i < TILE; i += 3) gfx.drawPixel(sx + i, sy + 15, foam);
      if (tileAt(tx - 1, ty) != '~' && tileAt(tx - 1, ty) != '=')
        for (int i = ph; i < TILE; i += 3) gfx.drawPixel(sx, sy + i, foam);
      if (tileAt(tx + 1, ty) != '~' && tileAt(tx + 1, ty) != '=')
        for (int i = 1 - ph; i < TILE; i += 3) gfx.drawPixel(sx + 15, sy + i, foam);
      break;
    }
    case 'A':  // arvore morta: copa negra e galhos secos
      gfx.fillEllipse(sx + 9, sy + 14, 7, 2, RGB565(8, 13, 10));
      gfx.fillRect(sx + 7, sy + 9, 3, 7, C_TRUNK);
      gfx.drawFastVLine(sx + 9, sy + 9, 7, RGB565(30, 23, 18));
      gfx.drawLine(sx + 8, sy + 13, sx + 3, sy + 15, C_TRUNK);
      gfx.drawLine(sx + 9, sy + 13, sx + 14, sy + 15, C_TRUNK);
      gfx.fillCircle(sx + 8, sy + 7, 8, RGB565(8, 16, 12));
      gfx.fillCircle(sx + 8, sy + 7, 7, C_TREE);
      gfx.fillCircle(sx + 5, sy + 5, 4, C_TREE2);
      gfx.fillCircle(sx + 11, sy + 9, 4, RGB565(13, 26, 20));
      gfx.drawPixel(sx + 4, sy + 3, RGB565(44, 66, 50));
      gfx.drawLine(sx + 8, sy + 8, sx + 2, sy + 1, RGB565(30, 24, 20));
      gfx.drawLine(sx + 8, sy + 7, sx + 14, sy + 2, RGB565(30, 24, 20));
      gfx.drawLine(sx + 8, sy + 6, sx + 9, sy, RGB565(30, 24, 20));
      if (h % 4 == 0) gfx.drawPixel(sx + 10, sy + 4, C_BLOOD);
      break;
    case 't': {  // tumulo de pedra gasta: 3 formatos
      gfx.fillEllipse(sx + 8, sy + 14, 6, 2, RGB565(10, 17, 14));
      const uint16_t st = RGB565(94, 98, 96), sd = RGB565(62, 66, 64);
      int kind = h % 3;
      if (kind == 0) {  // lapide arredondada
        gfx.fillRoundRect(sx + 2, sy + 1, 12, 14, 5, C_OUTLINE);
        gfx.fillRoundRect(sx + 3, sy + 2, 10, 12, 4, st);
        gfx.fillRect(sx + 10, sy + 4, 3, 10, sd);
        gfx.drawFastHLine(sx + 5, sy + 6, 5, C_WALL_D);
        gfx.drawFastHLine(sx + 5, sy + 8, 4, C_WALL_D);
      } else if (kind == 1) {  // cruz
        gfx.fillRect(sx + 6, sy + 1, 5, 14, C_OUTLINE);
        gfx.fillRect(sx + 2, sy + 4, 13, 5, C_OUTLINE);
        gfx.fillRect(sx + 7, sy + 2, 3, 12, st);
        gfx.fillRect(sx + 3, sy + 5, 11, 3, st);
        gfx.drawFastVLine(sx + 9, sy + 2, 12, sd);
      } else {  // obelisco
        gfx.fillTriangle(sx + 4, sy + 14, sx + 12, sy + 14, sx + 8, sy, C_OUTLINE);
        gfx.fillTriangle(sx + 5, sy + 13, sx + 11, sy + 13, sx + 8, sy + 2, st);
        gfx.fillTriangle(sx + 8, sy + 13, sx + 11, sy + 13, sx + 8, sy + 2, sd);
        gfx.fillRect(sx + 3, sy + 12, 11, 3, sd);
      }
      gfx.drawLine(sx + 4, sy + 12, sx + 7, sy + 9, RGB565(52, 56, 54));
      gfx.drawFastHLine(sx + 3, sy + 14, 5, RGB565(24, 38, 29));
      break;
    }
    case 'B':  // estante escura da biblioteca
      gfx.fillRect(sx, sy, TILE, TILE, C_OUTLINE);
      gfx.fillRect(sx + 1, sy + 1, 14, 14, RGB565(48, 36, 28));
      gfx.drawFastHLine(sx + 1, sy + 1, 14, RGB565(70, 54, 40));
      gfx.drawFastHLine(sx + 1, sy + 8, 14, RGB565(28, 21, 17));
      for (int i = 0; i < 4; i++) {
        static const uint16_t bookCol[4] = {
          RGB565(96, 34, 34), RGB565(38, 58, 72),
          RGB565(42, 78, 54), RGB565(128, 98, 52)};
        int tall = (h >> i) & 1;
        gfx.fillRect(sx + 3 + i * 3, sy + 3 + tall, 2, 5 - tall, bookCol[(h + i) % 4]);
        gfx.fillRect(sx + 3 + i * 3, sy + 9, 2, 5, bookCol[(h + i + 2) % 4]);
      }
      break;
    case 'C': {  // vela: halo ambar e o unico calor do cenario
      int fl = (millis() / 130 + tx * 3 + ty) % 2;
      gfx.fillEllipse(sx + 8, sy + 9, 7 + fl, 5, RGB565(52, 38, 18));
      gfx.fillEllipse(sx + 8, sy + 9, 4, 3, RGB565(84, 58, 24));
      gfx.fillRect(sx + 5, sy + 13, 6, 2, C_BONE_D);   // cera escorrida
      gfx.fillRect(sx + 6, sy + 7, 4, 6, C_BONE);
      gfx.fillRect(sx + 9, sy + 8, 1, 5, C_BONE_D);
      gfx.fillTriangle(sx + 6, sy + 7, sx + 10, sy + 7, sx + 8, sy + 1 - fl,
                       C_FLAME2);
      gfx.fillCircle(sx + 8, sy + 5, 1, RGB565(255, 236, 170));
      break;
    }
    case 'P':  // pilar de pedra rachado
      gfx.fillEllipse(sx + 9, sy + 14, 6, 2, C_WALL_D);
      gfx.fillRect(sx + 3, sy + 1, 10, 14, C_OUTLINE);
      gfx.fillRect(sx + 4, sy + 2, 8, 12, RGB565(72, 76, 74));
      gfx.fillRect(sx + 9, sy + 2, 3, 12, RGB565(48, 51, 50));
      gfx.drawFastVLine(sx + 5, sy + 4, 8, RGB565(96, 100, 98));
      gfx.fillRect(sx + 3, sy + 1, 10, 3, C_BONE_D);
      gfx.fillRect(sx + 3, sy + 12, 10, 3, C_BONE_D);
      gfx.drawFastHLine(sx + 3, sy + 1, 10, C_BONE);
      gfx.drawLine(sx + 6, sy + 5, sx + 8, sy + 9, RGB565(40, 43, 42));
      break;
    case '^':  // espinhos de osso
      gfx.fillEllipse(sx + 8, sy + 14, 7, 2, RGB565(12, 13, 14));
      for (int i = 0; i < 3; i++) {
        gfx.fillTriangle(sx + 1 + i * 5, sy + 14, sx + 6 + i * 5, sy + 14,
                         sx + 3 + i * 5, sy + 4, C_BONE_D);
        gfx.drawLine(sx + 3 + i * 5, sy + 4, sx + 2 + i * 5, sy + 13, C_BONE);
        gfx.drawPixel(sx + 3 + i * 5, sy + 5, C_BLOOD);
      }
      break;
    case 'o':  // arco aberto de pedra
      gfx.fillRect(sx, sy, 3, TILE, C_WALL);
      gfx.fillRect(sx + 13, sy, 3, TILE, C_WALL);
      gfx.fillRect(sx, sy, TILE, 4, C_WALL);
      gfx.fillTriangle(sx + 3, sy + 4, sx + 6, sy + 4, sx + 3, sy + 7, C_WALL);
      gfx.fillTriangle(sx + 10, sy + 4, sx + 13, sy + 4, sx + 13, sy + 7, C_WALL);
      gfx.drawFastHLine(sx, sy, TILE, RGB565(84, 88, 90));
      gfx.drawFastVLine(sx + 2, sy + 4, TILE - 4, C_WALL_D);
      gfx.drawFastVLine(sx + 13, sy + 4, TILE - 4, RGB565(70, 73, 76));
      gfx.fillRect(sx + 7, sy, 2, 3, C_BONE_D);  // pedra-chave
      gfx.drawFastVLine(sx + 1, sy + 6, 6, RGB565(24, 38, 29));
      break;
    case 'D': case 'E': {  // portas trancadas (abrem com a chave)
      bool open = !tileSolid(c);
      gfx.fillRect(sx, sy, TILE, TILE, C_WALL_D);
      if (open) {
        gfx.fillRect(sx + 3, sy, 10, TILE, C_FLOOR2);
        gfx.fillRect(sx + 1, sy, 2, TILE, RGB565(52, 40, 30));  // folhas abertas
        gfx.fillRect(sx + 13, sy, 2, TILE, RGB565(52, 40, 30));
      } else {
        gfx.fillRect(sx + 2, sy + 1, 12, 15, RGB565(52, 40, 30));
        for (int i = 0; i < 3; i++)
          gfx.drawFastVLine(sx + 5 + i * 3, sy + 1, 15, RGB565(34, 26, 20));
        gfx.fillRect(sx + 2, sy + 4, 12, 2, RGB565(64, 66, 68));  // ferragens
        gfx.fillRect(sx + 2, sy + 11, 12, 2, RGB565(64, 66, 68));
        gfx.drawRect(sx + 2, sy + 1, 12, 15, c == 'D' ? C_BONE_D : C_GOLD);
        gfx.fillCircle(sx + 8, sy + 8, 2, c == 'D' ? C_BONE_D : C_GOLD);
        gfx.drawFastVLine(sx + 8, sy + 9, 3, C_BLACK);
      }
      break;
    }
    case '@': {  // altar do trono: o fogo que espera a Vela
      int fl = (millis() / 150) % 2;
      gfx.fillRect(sx, sy, TILE, TILE, RGB565(29, 29, 31));
      gfx.drawRect(sx, sy, TILE, TILE, C_GOLD);
      gfx.drawRect(sx + 1, sy + 1, TILE - 2, TILE - 2, darken(C_GOLD));
      gfx.fillEllipse(sx + 8, sy + 9, 6, 5, RGB565(42, 34, 20));
      gfx.fillEllipse(sx + 8, sy + 8 - fl, 4, 5, C_FLAME);
      gfx.fillEllipse(sx + 8, sy + 10, 2, 3, C_BONE);
      break;
    }
    case 'b':  // ossos espalhados (andaveis)
      gfx.drawLine(sx + 3, sy + 4 + h % 4, sx + 9, sy + 8 + h % 4, C_BONE_D);
      gfx.fillCircle(sx + 3, sy + 4 + h % 4, 1, C_BONE);
      gfx.fillCircle(sx + 9, sy + 8 + h % 4, 1, C_BONE);
      gfx.fillCircle(sx + 11, sy + 4, 2, C_BONE_D);  // cranio pequeno
      gfx.drawPixel(sx + 10, sy + 4, C_BLACK);
      gfx.drawPixel(sx + 12, sy + 4, C_BLACK);
      if (h & 1) gfx.drawLine(sx + 4, sy + 13, sx + 12, sy + 12, C_BONE_D);
      break;
    case 'w': {  // teia no canto, com uma aranha de vez em quando
      const uint16_t wc = RGB565(96, 100, 102);
      bool right = (h & 1);
      int cx = right ? sx + 15 : sx, s = right ? -1 : 1;
      for (int i = 0; i < 4; i++)
        gfx.drawLine(cx, sy, cx + s * (3 + i * 4), sy + 14 - i * 4, wc);
      for (int r = 4; r <= 12; r += 4)
        gfx.drawLine(cx + s * r, sy, cx, sy + r, wc);
      if ((millis() / 900 + h) % 4 == 0)
        gfx.fillCircle(cx + s * 6, sy + 6, 1, C_BLACK);
      break;
    }
    case 'x':  // tumulo quebrado: tampa rachada e torta
      gfx.fillEllipse(sx + 8, sy + 14, 7, 2, RGB565(10, 12, 12));
      gfx.fillRect(sx + 1, sy + 3, 14, 11, C_OUTLINE);
      gfx.fillRect(sx + 2, sy + 4, 12, 9, RGB565(80, 84, 82));
      gfx.fillRect(sx + 3, sy + 6, 10, 5, RGB565(12, 12, 14));  // buraco
      gfx.fillTriangle(sx + 1, sy + 2, sx + 9, sy + 1, sx + 3, sy + 8,
                       RGB565(104, 108, 106));  // pedaco da tampa
      gfx.drawLine(sx + 2, sy + 3, sx + 8, sy + 2, C_BONE_D);
      gfx.drawPixel(sx + 10, sy + 8, C_BONE_D);
      break;
    case 'k': {  // caixao de madeira
      const uint16_t wd = RGB565(66, 46, 32), wdd = RGB565(42, 30, 22);
      gfx.fillEllipse(sx + 8, sy + 15, 6, 1, RGB565(10, 12, 12));
      gfx.fillTriangle(sx + 4, sy + 1, sx + 12, sy + 1, sx + 8, sy - 1, C_OUTLINE);
      gfx.fillRect(sx + 3, sy + 1, 10, 14, C_OUTLINE);
      gfx.fillRect(sx + 4, sy + 2, 8, 12, wd);
      gfx.fillRect(sx + 10, sy + 2, 2, 12, wdd);
      gfx.drawFastHLine(sx + 4, sy + 5, 8, wdd);
      gfx.drawFastVLine(sx + 8, sy + 6, 5, C_BONE_D);  // cruz na tampa
      gfx.drawFastHLine(sx + 6, sy + 8, 5, C_BONE_D);
      break;
    }
    case 'S': {  // estatua de anjo de pedra, sem rosto
      const uint16_t st = RGB565(104, 108, 106), sd = RGB565(66, 70, 68);
      gfx.fillEllipse(sx + 8, sy + 15, 7, 1, RGB565(10, 12, 12));
      gfx.fillRect(sx + 3, sy + 11, 10, 4, sd);              // pedestal
      gfx.drawFastHLine(sx + 3, sy + 11, 10, st);
      gfx.fillTriangle(sx + 1, sy + 3, sx + 6, sy + 5, sx + 4, sy + 10, sd);  // asas
      gfx.fillTriangle(sx + 15, sy + 3, sx + 10, sy + 5, sx + 12, sy + 10, sd);
      gfx.fillTriangle(sx + 5, sy + 11, sx + 11, sy + 11, sx + 8, sy + 3, st);
      gfx.fillTriangle(sx + 8, sy + 11, sx + 11, sy + 11, sx + 8, sy + 3, sd);
      gfx.fillCircle(sx + 8, sy + 3, 2, st);
      gfx.drawPixel(sx + 7, sy + 4, C_BLOOD);  // lagrima vermelha
      gfx.drawPixel(sx + 7, sy + 6, C_BLOOD);
      break;
    }
    case 'L': {  // alavanca de ferro (a haste muda com o portao)
      gfx.fillEllipse(sx + 8, sy + 14, 6, 2, RGB565(10, 12, 12));
      gfx.fillRect(sx + 3, sy + 10, 10, 5, C_OUTLINE);
      gfx.fillRect(sx + 4, sy + 11, 8, 3, RGB565(70, 72, 74));
      int tipX = gateOpen ? sx + 13 : sx + 3;
      gfx.drawLine(sx + 8, sy + 11, tipX, sy + 3, C_OUTLINE);
      gfx.drawLine(sx + 7, sy + 11, tipX - 1, sy + 3, RGB565(120, 122, 124));
      gfx.fillCircle(tipX, sy + 3, 2, gateOpen ? C_GOLD : C_BLOOD);
      break;
    }
    case 'Q': {  // Fenda do Eco (v0.7.0): portal girando ou rachadura dormindo
      bool open = ty >= AV_Y0 || portalOpen();
      int cx = sx + 8, cy = sy + 9;
      gfx.fillEllipse(cx, cy, 8, 6, C_OUTLINE);                 // anel de pedra
      gfx.drawEllipse(cx, cy, 8, 6, RGB565(84, 78, 96));
      if (!open) {  // dormindo: so uma trinca com um brilho fraco
        gfx.drawLine(cx - 4, cy - 2, cx - 1, cy + 1, RGB565(60, 40, 80));
        gfx.drawLine(cx - 1, cy + 1, cx + 2, cy - 1, RGB565(60, 40, 80));
        gfx.drawLine(cx + 2, cy - 1, cx + 5, cy + 2, RGB565(60, 40, 80));
        if ((millis() / 600 + tx) % 3 == 0) gfx.drawPixel(cx, cy, RGB565(150, 90, 210));
        break;
      }
      static const uint16_t RING[3] = {RGB565(150, 90, 210), RGB565(80, 200, 210),
                                       RGB565(46, 24, 70)};
      int ph = (int)(millis() / 140);
      for (int k = 0; k < 3; k++)
        gfx.fillEllipse(cx, cy, 6 - k * 2, 4 - k, RING[(k + ph) % 3]);
      gfx.fillCircle(cx, cy, 1, RGB565(236, 240, 250));
      float a = millis() / 220.0f;
      for (int k = 0; k < 3; k++) {  // faiscas girando em volta
        float b = a + k * 2.094f;
        gfx.drawPixel(cx + (int)(cosf(b) * 9), cy + (int)(sinf(b) * 6),
                      RGB565(200, 170, 240));
      }
      gfx.drawFastVLine(cx, sy - 4 + (ph % 4), 3, RGB565(120, 80, 180));  // fio de luz
      break;
    }
    case 'G': {  // portao de grades: baixado ou recolhido no alto
      gfx.fillRect(sx, sy, 2, TILE, C_WALL);
      gfx.fillRect(sx + 14, sy, 2, TILE, C_WALL);
      gfx.fillRect(sx, sy, TILE, 3, C_WALL_D);
      int len = gateOpen ? 3 : TILE - 1;
      for (int i = 0; i < 4; i++)
        gfx.fillRect(sx + 3 + i * 3, sy + 1, 2, len, RGB565(80, 82, 86));
      if (!gateOpen) {
        gfx.drawFastHLine(sx + 2, sy + 6, 12, RGB565(56, 58, 62));
        gfx.drawFastHLine(sx + 2, sy + 11, 12, RGB565(56, 58, 62));
        for (int i = 0; i < 4; i++)
          gfx.drawPixel(sx + 3 + i * 3, sy + 15, C_BONE_D);  // pontas
      }
      break;
    }
  }
}

// Vinheta + nevoa baixa nas bordas: a cripta engole as beiradas da
// tela, mas o centro (onde a Vela anda) continua legivel.
static void drawAtmosphere() {
  const uint16_t ink = RGB565(3, 4, 4);
  gfx.fillRect(0, 0, SCR_W, 3, ink);
  gfx.fillRect(0, SCR_H - 3, SCR_W, 3, ink);
  gfx.fillRect(0, 0, 3, SCR_H, ink);
  gfx.fillRect(SCR_W - 3, 0, 3, SCR_H, ink);
  gfx.fillTriangle(0, 0, 26, 0, 0, 18, ink);
  gfx.fillTriangle(SCR_W, 0, SCR_W - 26, 0, SCR_W, 18, ink);
  gfx.fillTriangle(0, SCR_H, 26, SCR_H, 0, SCR_H - 18, ink);
  gfx.fillTriangle(SCR_W, SCR_H, SCR_W - 26, SCR_H,
                          SCR_W, SCR_H - 18, ink);
  // pontilhado de escuridao avancando das bordas (dither barato)
  for (int x = 0; x < SCR_W; x += 2) {
    if ((x / 2) % 2 == 0) {
      gfx.drawPixel(x, 4, ink);
      gfx.drawPixel(x + 1, SCR_H - 5, ink);
    }
    if ((x / 2) % 3 == 0) {
      gfx.drawPixel(x, 6, ink);
      gfx.drawPixel(x + 1, SCR_H - 7, ink);
    }
  }
  for (int y = 0; y < SCR_H; y += 2) {
    if ((y / 2) % 2 == 0) {
      gfx.drawPixel(4, y, ink);
      gfx.drawPixel(SCR_W - 5, y + 1, ink);
    }
    if ((y / 2) % 3 == 0) {
      gfx.drawPixel(6, y, ink);
      gfx.drawPixel(SCR_W - 7, y + 1, ink);
    }
  }
  // v0.9.0: a noite clareia conforme as almas voltam. Com poucas almas
  // a escuridao avanca mais das bordas; com todas, quase nao ha
  int souls = flamesTotal();
  int dark = inAvesso() ? 0 : TOTAL_FLAMES - souls;    // 0..14
  // cantos: quanto menos almas, mais a escuridao come a tela
  int cs = 26 + dark * 34 / TOTAL_FLAMES, solid = cs * 2 / 3;
  if (dark) {
    gfx.fillTriangle(0, 0, solid, 0, 0, solid * 2 / 3, ink);
    gfx.fillTriangle(SCR_W, 0, SCR_W - solid, 0, SCR_W, solid * 2 / 3, ink);
    gfx.fillTriangle(0, SCR_H, solid, SCR_H, 0, SCR_H - solid * 2 / 3, ink);
    gfx.fillTriangle(SCR_W, SCR_H, SCR_W - solid, SCR_H, SCR_W, SCR_H - solid * 2 / 3, ink);
    for (int d = solid; d < cs; d += 2) {   // borda pontilhada do canto
      int step = 2 + (d - solid) / 4;
      for (int t = 0; t <= d; t += step) {
        int x = t, y = (d - t) * 2 / 3;
        gfx.drawPixel(x, y, ink);
        gfx.drawPixel(SCR_W - 1 - x, y, ink);
        gfx.drawPixel(x, SCR_H - 1 - y, ink);
        gfx.drawPixel(SCR_W - 1 - x, SCR_H - 1 - y, ink);
      }
    }
  }
  int bands = dark * 6 / TOTAL_FLAMES;
  for (int k = 0; k < bands; k++) {
    int in = 8 + k * 2, step = k + 2;
    for (int x = in; x < SCR_W - in; x += step) {
      gfx.drawPixel(x, in, ink);
      gfx.drawPixel(SCR_W - 1 - x, SCR_H - 1 - in, ink);
    }
    for (int y = in; y < SCR_H - in; y += step) {
      gfx.drawPixel(in, y, ink);
      gfx.drawPixel(SCR_W - 1 - in, SCR_H - 1 - y, ink);
    }
  }
  // nevoa rasteira derivando devagar junto ao chao das bordas; fria no
  // comeco, morna (cor de amanhecer) quando as almas voltam
  int warm = souls * 16 / TOTAL_FLAMES;   // 0..16
  uint16_t mist = RGB565(38 + warm * 2, 42 + warm / 2, 42 - warm);
  uint16_t mist2 = RGB565(30 + warm * 2, 34 + warm / 2, 34 - warm);
  int drift = (millis() / 160) % 48;
  for (int i = 0; i < 5; i++) {
    int fx = (i * 53 + drift) % (SCR_W + 40) - 20;
    int fy = (i % 2 == 0) ? SCR_H - 10 - (i * 3) % 8 : 8 + (i * 5) % 8;
    gfx.fillEllipse(fx, fy, 14, 2, mist);
    gfx.fillEllipse(fx + 8, fy + 2, 9, 1, mist2);
  }
}
// v0.9.0: poeira caindo devagar no ar da cripta
static void drawDust() {
  for (int k = 0; k < 9; k++) {
    int t = (int)((millis() / 70 + k * 41) % (SCR_H + 20));
    int x = (k * 61 + 17 + (int)(sinf(millis() / 900.0f + k * 1.3f) * 5)) % SCR_W;
    int y = t - 10;
    gfx.drawPixel(x, y, k % 3 ? RGB565(70, 70, 66) : RGB565(120, 116, 104));
  }
}
// morcego de cripta: asas batendo, olhinhos vermelhos e sombra no chao
static void drawBat(int x, int y, int groundY, float seed) {
  bool up = ((int)(millis() / 90 + seed * 7)) % 2;
  gfx.fillEllipse(x, groundY, 5, 1, RGB565(6, 7, 8));
  const uint16_t wing = RGB565(104, 78, 98), body = RGB565(52, 38, 50);
  if (up) {
    gfx.fillTriangle(x - 1, y, x - 9, y - 6, x - 6, y + 1, wing);
    gfx.fillTriangle(x + 1, y, x + 9, y - 6, x + 6, y + 1, wing);
  } else {
    gfx.fillTriangle(x - 1, y, x - 9, y + 4, x - 5, y + 2, wing);
    gfx.fillTriangle(x + 1, y, x + 9, y + 4, x + 5, y + 2, wing);
  }
  gfx.fillEllipse(x, y, 2, 3, body);
  gfx.drawPixel(x - 1, y - 3, body);   // orelhas
  gfx.drawPixel(x + 1, y - 3, body);
  gfx.drawPixel(x - 1, y - 1, C_EYE);
  gfx.drawPixel(x + 1, y - 1, C_EYE);
}
// morcegos ao fundo: um bando pequeno cruza o alto da tela de vez em
// quando nas regioes a ceu aberto (Tumulo, Bosque, Cemiterio, Praca)
static void drawSkyBats() {
  if (curRegion != 0 && curRegion != 1 && curRegion != 3 && curRegion != 7) return;
  unsigned long cyc = millis() % 14000;
  if (cyc > 3200) return;
  int bx = -20 + (int)(cyc * (SCR_W + 50) / 3200);
  for (int k = 0; k < 3; k++) {
    int x = bx - k * 13, y = 24 + k * 6 + (int)(sinf(cyc / 120.0f + k) * 2);
    int w = ((cyc / 110 + k) % 2) ? 3 : 2;
    gfx.drawLine(x - w, y - (w - 1), x, y, RGB565(16, 14, 18));
    gfx.drawLine(x, y, x + w, y - (w - 1), RGB565(16, 14, 18));
  }
}

static void drawWorld() {
  int tx0 = (int)(camX / TILE) - 1, ty0 = (int)(camY / TILE) - 1;
  int tx1 = tx0 + SCR_W / TILE + 3, ty1 = ty0 + SCR_H / TILE + 3;
  for (int ty = ty0; ty <= ty1; ty++)
    for (int tx = tx0; tx <= tx1; tx++)
      drawTile(tx, ty, tx * TILE - (int)camX, ty * TILE - (int)camY);
  drawAtmosphere();
}

// ---------- Bonecos top-down (v0.5.0: modelagem nova) ----------
// (x, y) = centro dos pes na tela. Todo boneco tem contorno escuro,
// luz vindo de cima/esquerda (brilho) e sombra embaixo/direita.
static void drawSkullHead(int x, int y, Dir dir, uint16_t bone,
                          uint16_t eyeCol, bool flameTop) {
  uint16_t shade = darken(bone);
  gfx.fillEllipse(x, y, 7, 7, C_OUTLINE);          // contorno
  gfx.fillEllipse(x, y, 6, 6, bone);
  gfx.fillEllipse(x + 2, y + 2, 4, 4, shade);      // sombra crescente
  gfx.fillEllipse(x + 1, y + 1, 4, 4, bone);
  gfx.drawPixel(x - 3, y - 4, lighten(bone));      // brilho do cranio
  gfx.drawPixel(x - 2, y - 4, lighten(bone));
  if (dir == DIR_DOWN) {
    gfx.fillRect(x - 4, y + 4, 9, 4, C_OUTLINE);   // mandibula
    gfx.fillRect(x - 3, y + 4, 7, 3, bone);
    for (int i = 0; i < 3; i++)
      gfx.drawFastVLine(x - 2 + i * 2, y + 5, 2, shade);
    gfx.fillEllipse(x - 3, y + 1, 2, 2, C_BLACK);  // orbitas
    gfx.fillEllipse(x + 3, y + 1, 2, 2, C_BLACK);
    gfx.drawPixel(x - 3, y + 1, eyeCol);           // brasas nos olhos
    gfx.drawPixel(x + 3, y + 1, eyeCol);
    gfx.drawPixel(x - 4, y, lighten(eyeCol));
    gfx.drawPixel(x + 2, y, lighten(eyeCol));
    gfx.fillTriangle(x - 1, y + 4, x + 1, y + 4, x, y + 2, C_BLACK);  // nariz
  } else if (dir == DIR_UP) {
    gfx.drawLine(x + 1, y - 5, x - 1, y - 1, shade);  // rachaduras da nuca
    gfx.drawLine(x - 1, y - 1, x + 2, y + 2, shade);
    gfx.fillRect(x - 3, y + 5, 7, 2, shade);
  } else {  // perfil
    int s = (dir == DIR_RIGHT) ? 1 : -1;
    gfx.fillEllipse(x - s * 3, y, 2, 4, shade);     // nuca na sombra
    gfx.fillRect(x + (s > 0 ? -1 : -5), y + 4, 7, 4, C_OUTLINE);
    gfx.fillRect(x + (s > 0 ? 0 : -4), y + 4, 5, 3, bone);
    gfx.drawFastVLine(x + s * 2, y + 5, 2, shade);
    gfx.fillEllipse(x + s * 3, y + 1, 2, 2, C_BLACK);
    gfx.drawPixel(x + s * 3, y + 1, eyeCol);
    gfx.drawPixel(x + s * 6, y + 3, C_BLACK);       // nariz
  }
  if (flameTop) {  // a chaminha: brilho, chama ambar e nucleo claro
    int fl = (millis() / 100) % 3;
    gfx.drawCircle(x, y - 10, 6 + (fl == 1), RGB565(60, 42, 18));
    gfx.fillCircle(x, y - 7, 2, C_FLAME2);
    gfx.fillTriangle(x - 3, y - 6, x + 3, y - 6,
                     x + (fl == 2) - (fl == 0), y - 14 - (fl == 1), C_FLAME2);
    gfx.fillTriangle(x - 1, y - 6, x + 1, y - 6, x, y - 10,
                     RGB565(255, 236, 170));
    if ((millis() / 180) % 4 == 0) gfx.drawPixel(x + 1, y - 17, C_FLAME2);
  }
}

static void drawVela(int x, int y, Dir dir, bool walking, bool hurt) {
  // caminhada em 4 quadros; parada, respira devagar
  int ph = walking ? (int)((millis() / 110) % 4) : 0;
  int bob = walking ? (ph & 1) : (int)((millis() / 700) % 2);
  int sway = walking ? (ph == 1 ? 1 : ph == 3 ? -1 : 0) : 0;
  uint16_t bone = hurt ? C_BLOOD : C_BONE;
  const uint16_t cloakHi = RGB565(48, 60, 56), cloakSh = RGB565(12, 15, 15);
  gfx.fillEllipse(x, y + 1, 7, 2, RGB565(6, 7, 8));      // sombra no chao
  // pezinhos de osso alternando
  gfx.fillRect(x - 4, y - 1 - (walking && ph == 1), 3, 2, C_BONE_D);
  gfx.fillRect(x + 2, y - 1 - (walking && ph == 3), 3, 2, C_BONE_D);
  // manto com contorno, dobras e barra esfarrapada
  gfx.fillTriangle(x - 8 + sway, y + 1, x + 8 - sway, y + 1, x, y - 10 - bob,
                   C_OUTLINE);
  gfx.fillTriangle(x - 7 + sway, y, x + 7 - sway, y, x, y - 9 - bob, C_CLOAK);
  gfx.fillEllipse(x, y - 7 - bob, 6, 3, C_OUTLINE);
  gfx.fillEllipse(x, y - 7 - bob, 5, 2, C_CLOAK);
  gfx.drawLine(x - 2, y - 7 - bob, x - 5 + sway, y - 1, cloakHi);  // luz
  gfx.drawLine(x + 2, y - 6 - bob, x + 3 - sway, y - 1, cloakSh);  // dobra
  for (int i = 0; i < 4; i++)  // barra rasgada
    gfx.fillTriangle(x - 6 + i * 4 + sway, y, x - 3 + i * 4 + sway, y,
                     x - 5 + i * 4 + sway, y + 2, C_CLOAK);
  // maozinhas de osso balancando
  int arm = walking ? (ph == 1 ? 1 : ph == 3 ? -1 : 0) : 0;
  if (dir != DIR_UP) {
    gfx.fillCircle(x - 6 + sway, y - 4 - bob + arm, 1, bone);
    gfx.fillCircle(x + 6 - sway, y - 4 - bob - arm, 1, bone);
  }
  if (dir == DIR_UP) {  // capuz cobre a nuca
    gfx.fillEllipse(x, y - 12 - bob, 8, 6, C_OUTLINE);
    gfx.fillEllipse(x, y - 12 - bob, 7, 5, RGB565(36, 43, 41));
    gfx.drawArc(x, y - 12 - bob, 6, 5, 200, 300, cloakHi);
  }
  drawSkullHead(x, y - 13 - bob, dir, bone, C_EYE, true);
  // setinha da direcao (ajuda no controle de 2 botoes)
  int ax = x, ay = y;
  if (dir == DIR_DOWN) ay += 6;
  else if (dir == DIR_UP) ay -= 25;
  else if (dir == DIR_LEFT) ax -= 11;
  else ax += 11;
  gfx.fillCircle(ax, ay, 1, C_FLAME2);
}

// fx: 0 normal, 1 Guardiao carregando a investida (brilho vermelho),
//     2 atordoado (estrelinhas), 3 fantasma invocado (tom de sangue)
// look: -1/0/1, para onde os olhos olham (seguem a Vela)
static void drawGhostTop(int x, int y, bool guardian, float seed,
                         uint8_t fx = 0, int look = 0) {
  int wave = (int)(sinf(millis() / 260.0f + seed) * 2.0f);
  if (fx == 2) wave = 0;
  y += wave - 6;
  uint16_t body = guardian ? RGB565(49, 53, 58)
                : fx == 3 ? RGB565(122, 92, 96)
                : fx == 4 ? RGB565(178, 190, 198) : C_GHOST;   // Reflexo: espelho
  uint16_t hi = lighten(body), sh = darken(body);
  int r = guardian ? 11 : 8;
  if (fx == 1) {  // aura da investida: o aviso para sair da frente
    int pulse = (millis() / 70) % 2;
    gfx.fillEllipse(x, y + 2, r + 5 + pulse, r + 6 + pulse, RGB565(70, 12, 14));
    gfx.drawEllipse(x, y + 2, r + 7 + pulse, r + 8 + pulse, C_EYE);
  }
  // sombra no chao; o Reflexo e do avesso: a sombra fica em cima
  gfx.fillEllipse(x, fx == 4 ? y - r - 6 - wave : y + r + 6 - wave, r - 2, 2,
                  RGB565(6, 7, 8));
  if (guardian) {  // correntes arrastando
    for (int k = 0; k < 4; k++) {
      uint16_t cc = (k & 1) ? C_BONE_D : C_MUTED;
      gfx.drawPixel(x - r - 1 - k, y + 3 + k * 2, cc);
      gfx.drawPixel(x + r + 1 + k, y + 3 + k * 2, cc);
    }
  }
  // contorno, corpo, sombra lateral e brilho
  gfx.fillEllipse(x, y, r + 1, r + 2, C_OUTLINE);
  gfx.fillRect(x - r - 1, y, r * 2 + 3, r - 1, C_OUTLINE);
  gfx.fillEllipse(x, y, r, r + 1, body);
  gfx.fillRect(x - r, y, r * 2 + 1, r - 2, body);
  gfx.fillRect(x + r / 2 + 1, y, r / 2, r - 2, sh);
  gfx.fillEllipse(x + r / 2, y - 1, r / 3, r - 2, sh);
  gfx.fillEllipse(x - r / 3, y - r / 2, r / 3 + 1, r / 4 + 1, hi);
  // barra ondulando (4 pontas que se mexem)
  float ph = millis() / 140.0f + seed;
  for (int i = 0; i < 4; i++) {
    int bx0 = x - r + i * (r / 2), bx1 = bx0 + r / 2 + 1;
    int tip = bx0 + r / 4 + (int)(sinf(ph + i * 1.3f) * 1.6f);
    gfx.fillTriangle(bx0 - 1, y + r - 3, bx1, y + r - 3, tip, y + r + 4,
                     C_OUTLINE);
    gfx.fillTriangle(bx0, y + r - 3, bx1 - 1, y + r - 3, tip, y + r + 3,
                     i == 3 ? sh : body);
  }
  if (fx == 4) {  // vidro de espelho: dois riscos de brilho e a trinca
    gfx.drawLine(x - r + 2, y + 2, x - 2, y - r + 2, RGB565(236, 244, 248));
    gfx.drawLine(x - r + 4, y + 4, x, y - r + 4, RGB565(214, 226, 232));
    gfx.drawLine(x + 2, y - r + 1, x + 4, y + 2, RGB565(96, 104, 112));
    gfx.drawLine(x + 4, y + 2, x + 2, y + 6, RGB565(96, 104, 112));
  }
  // olhos ocos que seguem a Vela (o Reflexo olha para o lado oposto)
  int ex = r / 2;
  if (fx == 4) look = -look;
  gfx.fillEllipse(x - ex + look, y - 1, 2, 3, C_BLACK);
  gfx.fillEllipse(x + ex + look, y - 1, 2, 3, C_BLACK);
  if (guardian || fx == 3) {
    gfx.drawCircle(x - ex + look, y - 1, 3, RGB565(70, 14, 14));
    gfx.drawCircle(x + ex + look, y - 1, 3, RGB565(70, 14, 14));
    gfx.fillCircle(x - ex + look, y - 1, 1, C_EYE);
    gfx.fillCircle(x + ex + look, y - 1, 1, C_EYE);
  } else {
    gfx.drawPixel(x - ex + look, y - 2, RGB565(200, 230, 235));
    gfx.drawPixel(x + ex + look, y - 2, RGB565(200, 230, 235));
  }
  // boca em "o" que respira
  gfx.fillEllipse(x + look, y + 4, 2, 2 + (int)((millis() / 300 + (int)seed) % 2),
                  C_BLACK);
  if (guardian) {
    // coroa com joias de sangue
    uint16_t gd = darken(C_GOLD);
    gfx.fillRect(x - 7, y - r - 2, 15, 3, C_GOLD);
    gfx.drawFastHLine(x - 7, y - r, 15, gd);
    gfx.fillTriangle(x - 7, y - r - 1, x - 3, y - r - 1, x - 5, y - r - 8, C_GOLD);
    gfx.fillTriangle(x - 2, y - r - 1, x + 2, y - r - 1, x, y - r - 10, C_GOLD);
    gfx.fillTriangle(x + 3, y - r - 1, x + 7, y - r - 1, x + 5, y - r - 8, C_GOLD);
    gfx.drawLine(x + 1, y - r - 9, x + 2, y - r - 2, gd);
    gfx.fillCircle(x, y - r - 3, 1, C_EYE);
    gfx.drawPixel(x - 5, y - r - 2, C_EYE);
    gfx.drawPixel(x + 5, y - r - 2, C_EYE);
    // o sino rachado no peito: ele foi o Sineiro
    gfx.fillTriangle(x - 3, y + 8, x + 3, y + 8, x, y + 3, C_GOLD);
    gfx.drawFastHLine(x - 3, y + 8, 7, gd);
    gfx.drawLine(x, y + 4, x + 1, y + 7, C_BLACK);
  }
  if (partyMode && !guardian) {  // segredo: chapeuzinho de festa
    static const uint16_t HAT[3] = {RGB565(200, 60, 120), RGB565(70, 150, 210),
                                    RGB565(230, 200, 60)};
    uint16_t hc = HAT[(int)(seed * 3) % 3];
    int hx = x + 2, hy = y - r - 1;
    gfx.fillTriangle(hx - 5, hy + 2, hx + 5, hy + 2, hx + 1, hy - 9, C_OUTLINE);
    gfx.fillTriangle(hx - 4, hy + 1, hx + 4, hy + 1, hx + 1, hy - 8, hc);
    gfx.drawLine(hx - 2, hy - 2, hx + 3, hy - 4, C_BONE);   // listra
    gfx.fillCircle(hx + 1, hy - 9, 1, C_BONE);              // pompom
  }
  if (fx == 3 && (millis() / 200 + (int)seed) % 3 == 0)  // gotas de sangue
    gfx.drawPixel(x - 3, y + r + 5, C_BLOOD);
  if (fx == 2) {  // atordoado: estrelinhas girando
    for (int i = 0; i < 3; i++) {
      float a = millis() / 160.0f + i * 2.094f;
      gfx.fillCircle(x + (int)(cosf(a) * 10), y - r - 4 + (int)(sinf(a) * 3),
                     1, C_GOLD);
    }
  }
}

// corpo de manto dos NPCs (contorno, luz e dobra)
static void drawRobe(int x, int y, uint16_t robe, int w, int h) {
  gfx.fillEllipse(x, y + 1, w, 2, RGB565(6, 7, 8));
  gfx.fillTriangle(x - w - 1, y + 1, x + w + 1, y + 1, x, y - h - 1, C_OUTLINE);
  gfx.fillTriangle(x - w, y, x + w, y, x, y - h, robe);
  gfx.fillEllipse(x, y - h + 3, w - 1, 3, C_OUTLINE);
  gfx.fillEllipse(x, y - h + 3, w - 2, 2, robe);
  gfx.drawLine(x - 2, y - h + 3, x - w + 2, y - 1, lighten(robe));
  gfx.drawLine(x + 2, y - h + 4, x + w - 3, y - 1, darken(robe));
}

static void drawNpcTop(int x, int y, uint8_t idx) {
  switch (idx) {
    case 0: {  // Vela Ancia: corcunda, xale, vela na cabeca e bengala
      drawRobe(x, y, RGB565(62, 44, 32), 7, 8);
      gfx.fillEllipse(x, y - 7, 7, 3, RGB565(110, 72, 48));   // xale
      gfx.drawFastHLine(x - 5, y - 6, 10, RGB565(76, 50, 34));
      drawSkullHead(x + 1, y - 12, DIR_DOWN, C_BONE_D, C_FLAME, false);
      gfx.fillRect(x, y - 23, 3, 5, C_BONE);                  // toco de vela
      int fl = (millis() / 120) % 2;
      gfx.fillTriangle(x, y - 23, x + 2, y - 23, x + 1, y - 28 - fl, C_FLAME2);
      gfx.drawLine(x + 8, y + 1, x + 7, y - 9, C_TRUNK);       // bengala
      gfx.drawPixel(x + 6, y - 10, C_TRUNK);
      gfx.drawPixel(x + 5, y - 9, C_TRUNK);
      gfx.fillCircle(x + 7, y - 5, 1, C_BONE_D);               // mao
      break;
    }
    case 1: {  // Bibliotecario: alto, oculos redondos e livro aberto
      drawRobe(x, y, RGB565(34, 48, 56), 7, 10);
      drawSkullHead(x, y - 14, DIR_DOWN, C_BONE_D, C_FLAME, false);
      gfx.drawCircle(x - 3, y - 13, 2, C_GOLD);                // oculos
      gfx.drawCircle(x + 3, y - 13, 2, C_GOLD);
      gfx.drawPixel(x, y - 13, C_GOLD);
      gfx.fillRect(x - 5, y - 7, 11, 6, C_OUTLINE);            // livro
      gfx.fillRect(x - 4, y - 6, 4, 4, RGB565(214, 202, 170));
      gfx.fillRect(x + 1, y - 6, 4, 4, RGB565(214, 202, 170));
      gfx.drawFastVLine(x, y - 7, 6, RGB565(92, 32, 32));
      gfx.drawFastHLine(x - 3, y - 5, 2, C_MUTED);
      gfx.drawFastHLine(x + 2, y - 4, 2, C_MUTED);
      break;
    }
    case 2: {  // Ferreiro de Ossos: largo, avental e martelo
      drawRobe(x, y, RGB565(50, 36, 30), 8, 8);
      gfx.fillRect(x - 3, y - 7, 7, 7, RGB565(90, 60, 36));     // avental
      gfx.drawFastHLine(x - 3, y - 7, 7, RGB565(120, 84, 52));
      drawSkullHead(x, y - 12, DIR_DOWN, C_BONE_D, C_FLAME, false);
      gfx.drawLine(x + 7, y + 1, x + 10, y - 8, C_TRUNK);       // cabo
      gfx.fillRect(x + 7, y - 12, 7, 4, C_OUTLINE);             // cabeca
      gfx.fillRect(x + 8, y - 11, 5, 2, RGB565(120, 124, 122));
      gfx.drawPixel(x + 9, y - 11, C_BONE);
      if ((millis() / 250) % 2) gfx.drawPixel(x - 7, y - 3, C_FLAME2);  // fagulha
      break;
    }
    case 3: {  // Coveiro: chapeu de aba larga e pa
      drawRobe(x, y, RGB565(40, 46, 40), 7, 8);
      gfx.drawLine(x - 8, y + 1, x - 8, y - 13, C_TRUNK);      // cabo da pa
      gfx.fillRect(x - 10, y - 2, 5, 4, RGB565(96, 100, 98));   // lamina
      gfx.drawFastHLine(x - 10, y - 2, 5, C_BONE_D);
      drawSkullHead(x, y - 12, DIR_DOWN, C_BONE_D, C_FLAME, false);
      gfx.fillEllipse(x, y - 17, 10, 3, C_OUTLINE);             // aba
      gfx.fillEllipse(x, y - 17, 9, 2, RGB565(30, 26, 22));
      gfx.fillRect(x - 4, y - 22, 9, 5, RGB565(30, 26, 22));    // copa
      gfx.drawFastHLine(x - 4, y - 18, 9, C_BLOOD);             // fita
      gfx.fillCircle(x - 6, y - 5, 1, C_BONE_D);                // mao
      break;
    }
    case 5: {  // Sombra do Sineiro (v0.7.0): manto alto, sem rosto, a corda do sino
      int sway = (int)(sinf(millis() / 520.0f) * 1.5f);
      gfx.drawLine(x + 8, y - 34, x + 8, y - 6, RGB565(116, 88, 54));   // corda
      gfx.fillCircle(x + 8, y - 5, 1, RGB565(150, 116, 72));            // no
      drawRobe(x, y, RGB565(28, 24, 38), 8, 16);
      gfx.fillEllipse(x + sway, y - 18, 6, 6, C_OUTLINE);               // capuz
      gfx.fillEllipse(x + sway, y - 18, 5, 5, RGB565(22, 19, 30));
      gfx.fillEllipse(x + sway, y - 17, 3, 3, C_BLACK);                 // rosto vazio
      uint16_t eye = hasBadalo ? C_GOLD : RGB565(224, 232, 240);
      gfx.drawPixel(x - 1 + sway, y - 17, eye);
      gfx.drawPixel(x + 2 + sway, y - 17, eye);
      gfx.fillCircle(x + 6, y - 10, 1, C_BONE_D);                       // mao na corda
      if (!hasBadalo) {  // o badalo balancando na outra mao
        int sw = (int)(sinf(millis() / 300.0f) * 2.0f);
        gfx.drawLine(x - 6, y - 9, x - 7 + sw, y - 3, C_MUTED);
        gfx.fillCircle(x - 7 + sw, y - 2, 2, C_OUTLINE);
        gfx.fillCircle(x - 7 + sw, y - 2, 1, C_GOLD);
        gfx.fillCircle(x - 6, y - 9, 1, C_BONE_D);
      }
      break;
    }
    default: {  // Eco: fantasminha translucido segurando um sininho
      int wave = (int)(sinf(millis() / 300.0f) * 2.0f);
      int gy = y - 9 + wave;
      const uint16_t pale = RGB565(150, 170, 176);
      gfx.fillEllipse(x, y + 2, 4, 1, RGB565(6, 7, 8));
      gfx.fillEllipse(x, gy, 6, 7, pale);
      gfx.fillRect(x - 6, gy, 13, 5, pale);
      for (int i = 0; i < 3; i++)
        gfx.fillTriangle(x - 6 + i * 4, gy + 5, x - 2 + i * 4, gy + 5,
                         x - 4 + i * 4 + (int)(sinf(millis() / 150.0f + i) * 1.5f),
                         gy + 9, pale);
      // translucidez: pontilhado escuro por cima do corpo
      for (int py2 = gy - 6; py2 < gy + 6; py2 += 2)
        for (int px2 = x - 5 + ((py2 / 2) & 1); px2 < x + 6; px2 += 2)
          gfx.drawPixel(px2, py2, RGB565(92, 108, 114));
      gfx.fillEllipse(x - 2, gy - 1, 1, 2, C_BLACK);
      gfx.fillEllipse(x + 2, gy - 1, 1, 2, C_BLACK);
      gfx.fillCircle(x, gy + 3, 1, C_BLACK);
      gfx.fillTriangle(x + 6, gy + 4, x + 10, gy + 4, x + 8, gy, C_GOLD);  // sininho
      gfx.drawPixel(x + 8, gy + 5, darken(C_GOLD));
      break;
    }
  }
}

static void drawFlameSoul(int x, int y, float seed) {
  int bob = (int)(sinf(millis() / 280.0f + seed) * 2.0f);
  int fl = (int)((millis() / 120 + (int)seed) % 3) - 1;
  gfx.fillEllipse(x, y + 6, 4, 1, RGB565(6, 7, 8));
  gfx.drawCircle(x, y - 4 + bob, 7, RGB565(26, 46, 52));          // brilho
  gfx.fillEllipse(x, y - 3 + bob, 5, 6, C_OUTLINE);
  gfx.fillEllipse(x, y - 3 + bob, 4, 5, C_FLAME);
  gfx.fillTriangle(x - 3, y - 5 + bob, x + 3, y - 5 + bob, x + fl, y - 13 + bob,
                   C_FLAME);
  gfx.fillEllipse(x, y - 2 + bob, 2, 3, RGB565(170, 220, 226));
  gfx.fillEllipse(x, y - 1 + bob, 1, 1, C_BONE);
  float a = millis() / 300.0f + seed;  // duas faiscas orbitando
  gfx.drawPixel(x + (int)(cosf(a) * 7), y - 4 + bob + (int)(sinf(a) * 3), C_FLAME);
  gfx.drawPixel(x - (int)(cosf(a) * 7), y - 4 + bob - (int)(sinf(a) * 3),
                RGB565(170, 220, 226));
}

// chave: k = 0 pedra (osso), 1 silencio (ouro)
static void drawKeyItem(int x, int y, int k = 1) {
  int bob = (int)(sinf(millis() / 300.0f) * 2.0f);
  uint16_t c = k == 0 ? C_BONE_D : C_GOLD, cd = darken(c);
  gfx.fillEllipse(x, y + 5, 5, 1, RGB565(6, 7, 8));
  y += bob - 4;
  gfx.drawCircle(x - 4, y, 4, C_OUTLINE);
  gfx.drawCircle(x - 4, y, 3, c);
  gfx.drawCircle(x - 4, y, 2, cd);
  gfx.fillRect(x, y - 1, 10, 3, C_OUTLINE);
  gfx.drawFastHLine(x, y, 9, c);
  gfx.fillRect(x + 5, y + 1, 2, 3, c);
  gfx.fillRect(x + 8, y + 1, 2, 4, c);
  if ((millis() / 350) % 4 == 0) gfx.drawPixel(x - 6, y - 2, C_BONE);  // brilho
}

// dobre perdido (v0.7.0): um sininho de bronze com ondas de som
static void drawDobreItem(int x, int y, float seed) {
  int bob = (int)(sinf(millis() / 260.0f + seed) * 2.0f);
  gfx.fillEllipse(x, y + 6, 4, 1, RGB565(6, 7, 8));
  y += bob - 4;
  int w = (int)((millis() / 90 + (int)(seed * 7)) % 12);    // onda saindo
  gfx.drawCircle(x, y, 6 + w / 2, w < 6 ? RGB565(150, 116, 60) : RGB565(80, 62, 34));
  gfx.fillTriangle(x - 6, y + 4, x + 6, y + 4, x, y - 7, C_OUTLINE);
  gfx.fillTriangle(x - 5, y + 3, x + 5, y + 3, x, y - 6, C_GOLD);
  gfx.fillRect(x - 6, y + 3, 13, 2, darken(C_GOLD));
  gfx.drawLine(x - 2, y - 3, x - 3, y + 2, lighten(C_GOLD));   // brilho
  gfx.fillCircle(x, y + 6, 1, C_BONE_D);                        // badalinho
  gfx.fillCircle(x, y - 7, 1, C_OUTLINE);
}

// segredo: Fuligem, o gato preto que dorme na Biblioteca
static void drawCat(int x, int y, bool awake) {
  const uint16_t fur = RGB565(20, 20, 24), furHi = RGB565(52, 52, 60);
  gfx.fillEllipse(x, y + 1, 8, 2, RGB565(6, 7, 8));
  int breath = (int)((millis() / 600) % 2);
  gfx.fillEllipse(x, y - 3, 8, 4 + breath, C_OUTLINE);       // corpo enrolado
  gfx.fillEllipse(x, y - 3, 7, 3 + breath, fur);
  gfx.drawArc(x, y - 3, 6, 5, 200, 300, furHi);
  gfx.drawLine(x + 6, y - 1, x + 2, y + 1, fur);              // rabo em volta
  gfx.drawLine(x + 2, y + 1, x - 4, y, fur);
  int hx = x - 5, hy = y - 6;
  gfx.fillCircle(hx, hy, 4, C_OUTLINE);                       // cabeca
  gfx.fillCircle(hx, hy, 3, fur);
  gfx.fillTriangle(hx - 4, hy - 1, hx - 2, hy - 3, hx - 4, hy - 6, fur);  // orelhas
  gfx.fillTriangle(hx + 1, hy - 3, hx + 3, hy - 1, hx + 3, hy - 6, fur);
  gfx.drawPixel(hx - 3, hy - 4, RGB565(120, 60, 70));
  if (awake) {  // olhos amarelos piscando devagar
    bool blink = (millis() / 150) % 20 == 0;
    uint16_t ey = blink ? fur : RGB565(230, 200, 60);
    gfx.drawPixel(hx - 1, hy, ey);
    gfx.drawPixel(hx + 2, hy, ey);
  } else {      // dormindo: olhinhos fechados e "z" subindo
    gfx.drawFastHLine(hx - 2, hy, 2, C_BONE_D);
    gfx.drawFastHLine(hx + 1, hy, 2, C_BONE_D);
    int zt = (int)((millis() / 400) % 6);
    if (hy - 7 - zt * 2 < 4 || hx < 10 || hx > SCR_W - 4) return;  // fora da tela
    gfx.setTextDatum(middle_center);
    gfx.setTextSize(1);
    gfx.setTextColor(C_BONE_D);
    gfx.drawString("z", hx - 4 - zt / 2, hy - 7 - zt * 2);
  }
}

// segredo: patinho de borracha boiando no Poco
static void drawDuck(int x, int y) {
  int bob = (int)((millis() / 500) % 2);
  y += bob;
  gfx.drawEllipse(x, y + 3, 8, 2, RGB565(70, 96, 102));       // ondinha
  gfx.fillEllipse(x, y, 6, 4, C_OUTLINE);
  gfx.fillEllipse(x, y, 5, 3, RGB565(236, 196, 52));          // corpo
  gfx.fillEllipse(x + 3, y + 1, 2, 2, RGB565(200, 160, 36));
  gfx.fillCircle(x - 3, y - 4, 3, C_OUTLINE);
  gfx.fillCircle(x - 3, y - 4, 2, RGB565(236, 196, 52));      // cabeca
  gfx.fillTriangle(x - 8, y - 3, x - 5, y - 5, x - 5, y - 2,
                   RGB565(230, 120, 40));                     // bico
  gfx.drawPixel(x - 3, y - 5, C_BLACK);                       // olho
}

// memoria do Sineiro: pergaminho enrolado com fita vermelha
static void drawPageItem(int x, int y, float seed) {
  int bob = (int)(sinf(millis() / 320.0f + seed) * 2.0f);
  int pulse = (int)((millis() / 260) % 3);
  gfx.fillEllipse(x, y + 5, 5, 1, RGB565(6, 7, 8));
  gfx.drawEllipse(x, y - 3 + bob, 9 + pulse, 6 + pulse, RGB565(54, 48, 34));
  gfx.fillRect(x - 6, y - 7 + bob, 13, 8, C_OUTLINE);
  gfx.fillRect(x - 5, y - 6 + bob, 11, 6, RGB565(196, 180, 140));
  gfx.fillCircle(x - 6, y - 3 + bob, 2, RGB565(150, 136, 104));
  gfx.fillCircle(x + 6, y - 3 + bob, 2, RGB565(150, 136, 104));
  gfx.drawFastHLine(x - 3, y - 5 + bob, 6, RGB565(110, 90, 60));
  gfx.drawFastHLine(x - 3, y - 3 + bob, 5, RGB565(110, 90, 60));
  gfx.drawFastVLine(x + 1, y - 7 + bob, 9, C_BLOOD);
  gfx.drawPixel(x + 2, y + 2 + bob, C_BLOOD);
  if ((millis() / 400 + (int)seed) % 3 == 0) gfx.drawPixel(x - 4, y - 9 + bob, C_BONE);
}

static void drawSignPost(int x, int y) {
  gfx.fillRect(x - 1, y - 8, 3, 9, C_TRUNK);
  gfx.fillRoundRect(x - 7, y - 15, 14, 8, 2, RGB565(72, 54, 38));
  gfx.drawFastHLine(x - 5, y - 12, 10, C_BONE);
  gfx.drawFastHLine(x - 5, y - 9, 7, C_BONE_D);
}

// bau de madeira podre com ferragens (x, y = base); aberto = vazio
static void drawChest(int x, int y, bool open) {
  gfx.fillEllipse(x, y + 1, 8, 2, RGB565(6, 7, 8));
  gfx.fillRect(x - 7, y - 8, 14, 9, RGB565(72, 50, 32));
  gfx.drawFastHLine(x - 7, y - 4, 14, RGB565(44, 30, 20));
  gfx.drawRect(x - 7, y - 8, 14, 9, RGB565(36, 25, 18));
  if (open) {
    gfx.fillRect(x - 7, y - 13, 14, 4, RGB565(56, 40, 26));
    gfx.fillRect(x - 5, y - 7, 10, 2, RGB565(18, 13, 10));
  } else {
    gfx.fillRoundRect(x - 7, y - 12, 14, 5, 2, RGB565(86, 60, 38));
    gfx.drawFastVLine(x - 4, y - 12, 13, C_GOLD);
    gfx.drawFastVLine(x + 3, y - 12, 13, C_GOLD);
    gfx.fillRect(x - 1, y - 7, 3, 3, C_GOLD);
    if ((millis() / 400) % 4 == 0)  // brilho que chama a atencao
      gfx.drawPixel(x + 5, y - 11, C_BONE);
  }
}

// coracao (HUD e coracao que cai dos fantasmas)
static void drawHeart(int x, int y, bool full) {
  uint16_t c = full ? C_BLOOD : RGB565(40, 22, 24);
  gfx.fillCircle(x - 2, y - 1, 2, c);
  gfx.fillCircle(x + 2, y - 1, 2, c);
  gfx.fillTriangle(x - 4, y, x + 4, y, x, y + 4, c);
  if (full) gfx.drawPixel(x - 2, y - 2, RGB565(220, 120, 110));
}

// bateria no canto do HUD (le o PMIC a cada 5s, nao a cada quadro)
static int32_t batteryPct = -1;
static unsigned long batteryReadMs = 0;
static void drawBattery(int x, int y) {
  if (millis() - batteryReadMs > 5000 || batteryReadMs == 0) {
    batteryReadMs = millis() | 1;
    batteryPct = M5.Power.getBatteryLevel();
  }
  if (batteryPct < 0 || batteryPct > 100) return;  // sem leitura
  uint16_t c = batteryPct > 50 ? C_FLAME : batteryPct > 20 ? C_GOLD : C_EYE;
  if (batteryPct <= 10 && (millis() / 400) % 2) c = C_BLOOD;
  gfx.drawRect(x, y, 14, 7, C_BONE_D);
  gfx.fillRect(x + 14, y + 2, 2, 3, C_BONE_D);
  int w = (int)(batteryPct * 12 / 100);
  if (w > 0) gfx.fillRect(x + 1, y + 1, w, 5, c);
}

// ---------- Telas ----------
static void clampCam() {
  // cada dimensao tem a sua borda: da cripta nao se ve o Avesso
  // (e vice-versa), mesmo estando no mesmo mapa de tiles
  bool av = inAvesso();
  float x1 = WORLD_W - SCR_W;
  float y0 = av ? AV_Y0 * TILE : 0;
  float y1 = (av ? MAP_H * TILE : CRYPT_H * TILE) - SCR_H;
  if (camX > x1) camX = x1;
  if (camX < 0) camX = 0;
  if (camY > y1) camY = y1;
  if (camY < y0) camY = y0;
}
static void followCam() {
  float tx = px - SCR_W / 2, ty = py - SCR_H / 2;
  camX += (tx - camX) * 0.18f;   // scroll suave
  camY += (ty - camY) * 0.18f;
  clampCam();
}

static unsigned long newGameArmUntil = 0;  // confirmacao de apagar o save
static bool hasProgress() {
  return flamesMask || keysMask || visitedMask > 1 || unlockedZone > 0 ||
         chestsMask || pagesMask;
}
// almas subindo sobre o cemiterio (tela de titulo animada)
static void drawRisingSouls() {
  for (int i = 0; i < 10; i++) {
    unsigned long t = millis() + (unsigned long)i * 1370UL;
    int life = (int)(t % 5200UL);
    int y = SCR_H + 6 - life * (SCR_H + 20) / 5200;
    int x = (i * 47 + 13) % SCR_W + (int)(sinf(t / 600.0f + i) * 6);
    uint16_t c = i % 3 == 0 ? C_GOLD : C_FLAME;
    gfx.fillCircle(x, y, life > 4000 ? 1 : 2, c);
    if (life < 4000) gfx.drawPixel(x, y + 3, C_BONE_D);
  }
}
static void drawMenu() {
  // fundo: o cemiterio visto de cima, camera passeando devagar
  camX = 20 + (millis() / 90) % 120;
  camY = 250;
  clampCam();
  drawWorld();
  drawRisingSouls();
  drawVela(52, 96, DIR_RIGHT, false, false);
  drawGhostTop(204, 66, false, 1.0f);
  drawFlameSoul(168, 104, 3.0f);
  drawFlameSoul(88, 66, 5.0f);
  gfx.setTextDatum(middle_center);
  gfx.setTextSize(3);
  gfx.setTextColor(C_BLACK);
  gfx.drawString("CRYPTBOUND", 121, 25);
  gfx.setTextColor(finishedTrue ? C_GOLD : C_BONE);
  gfx.drawString("CRYPTBOUND", 120, 24);
  gfx.setTextSize(1);
  gfx.setTextColor(C_FLAME);
  if (partyMode) {  // segredo: o subtitulo pisca em cores de festa
    static const uint16_t PC[3] = {RGB565(200, 60, 120), RGB565(70, 150, 210),
                                   RGB565(230, 200, 60)};
    gfx.setTextColor(PC[(millis() / 250) % 3]);
    gfx.drawString(TR("~ modo festa ~", "~ party mode ~"), 120, 40);
  } else {
    gfx.drawString("Souls of the Hollow Crypt", 120, 40);
  }
  gfx.fillRoundRect(58, 48, 124, 78, 7, RGB565(6, 7, 8));
  gfx.drawRoundRect(58, 48, 124, 78, 7, RGB565(58, 60, 58));
  static const char* VOL_NAMES[N_LANGS][4] = {
    {"mudo", "baixo", "medio", "alto"}, {"mute", "low", "medium", "high"}};
  for (int i = 0; i < MENU_ITEMS; i++) {
    int y = 55 + i * 10;
    bool sel = (menuSel == i);
    if (sel) gfx.fillRoundRect(62, y - 5, 116, 10, 4, RGB565(62, 17, 21));
    gfx.setTextColor(sel ? C_BONE : C_MUTED);
    char buf[28];
    switch (i) {
      case 0:
        if (hasProgress())
          snprintf(buf, sizeof(buf), TR("Continuar  %d/%d", "Continue  %d/%d"),
                   flamesTotal(), TOTAL_FLAMES);
        else snprintf(buf, sizeof(buf), "%s", TR("Comecar", "Start"));
        break;
      case 1:
        if (millis() < newGameArmUntil) {
          gfx.setTextColor(C_EYE);
          snprintf(buf, sizeof(buf), "%s", TR("Apagar save? A", "Erase save? A"));
        } else snprintf(buf, sizeof(buf), "%s", TR("Novo jogo", "New game"));
        break;
      case 2: snprintf(buf, sizeof(buf), "%s", TR("Capitulos", "Chapters")); break;
      case 3: snprintf(buf, sizeof(buf), "%s", TR("Como jogar", "How to play")); break;
      case 4: snprintf(buf, sizeof(buf), "Volume: %s", VOL_NAMES[sanitizeLang(language)][volumeLvl & 3]); break;
      case 5: snprintf(buf, sizeof(buf), TR("Idioma: %s", "Language: %s"),
                       LANG_NAMES[sanitizeLang(language)]); break;
      default: snprintf(buf, sizeof(buf), TR("WiFi controle: %s", "WiFi controller: %s"),
                        wifiOn ? "ON" : "OFF");
    }
    gfx.drawString(buf, 120, y);
  }
  gfx.fillRoundRect(SCR_W - 22, 2, 20, 11, 3, RGB565(6, 7, 8));
  drawBattery(SCR_W - 20, 4);
  gfx.setTextColor(C_BONE);
  if (wifiRunning)
    gfx.drawString(vLinked ? TR("Celular conectado!", "Phone connected!")
                           : TR("Celular: rede CRYPTBOUND-CTRL", "Phone: CRYPTBOUND-CTRL net"),
                   120, 130);
  else
    gfx.drawString(TR("BtnB troca   BtnA confirma", "BtnB change   BtnA confirm"), 120, 130);
}

// ---------- Ajuda: como jogar / controle pelo celular (v0.3.1) ----------
// Passo a passo na propria telinha: item "Como jogar" do menu e
// abertura automatica ao ligar o WiFi controle.
static void drawHelp() {
  camX = 20 + (millis() / 90) % 120;
  camY = 250;
  clampCam();
  drawWorld();
  gfx.fillRoundRect(6, 4, 228, 127, 8, RGB565(6, 7, 8));
  gfx.drawRoundRect(6, 4, 228, 127, 8, RGB565(58, 60, 58));
  gfx.setTextDatum(middle_center);
  gfx.setTextSize(2);
  gfx.setTextColor(C_BONE);
  gfx.drawString(TR("COMO JOGAR", "HOW TO PLAY"), 120, 15);
  gfx.setTextSize(1);
  struct { const char* t; const char* en; uint16_t c; } lines[] = {
    {"PELO CELULAR (WiFi)", "BY PHONE (WiFi)", C_FLAME2},
    {"1. Menu: WiFi controle ON", "1. Menu: WiFi controller ON", C_BONE},
    {"2. No celular, conecte na rede", "2. On your phone, join the", C_BONE},
    {"CRYPTBOUND-CTRL (sem senha)", "CRYPTBOUND-CTRL (no password)", C_GOLD},
    {"3. O portal abre sozinho;", "3. The portal opens by itself;", C_BONE},
    {"se nao abrir: 192.168.4.1", "if not: open 192.168.4.1", C_BONE},
    {"Joystick: pouco anda, tudo corre", "Stick: push a bit walks, full runs", C_MUTED},
    {"A age (segure: carrega) B+stick dash", "A acts (hold: charge) B+stick dash", C_MUTED},
    {"START abre o mapa e o diario", "START opens map and diary", C_MUTED},
    {"SEM CELULAR: B gira/anda, +A dash", "NO PHONE: B turns/walks, +A dash", C_FLAME},
    {"A age/ataca (mira sozinho) A+B mapa", "A acts/attacks (auto-aim) A+B map", C_FLAME},
    {"BtnA volta ao menu", "BtnA returns to menu", C_BONE_D},
  };
  for (int i = 0; i < 12; i++) {
    gfx.setTextColor(lines[i].c);
    gfx.drawString(TR(lines[i].t, lines[i].en), 120, 30 + i * 8 + (i > 0 ? 2 : 0));
  }
}

// ---------- Loading cinematografico (v0.3.0) ----------
// Boot (~7,2s, pulavel com BtnA apos 2,6s): olhos no escuro, titulo
// surgindo, velas acendendo, Vela andando sobre a barra, etapas reais
// (mundo/almas/som/Wi-Fi executadas ao cruzar cada limiar) e dicas,
// sincronizado com a intro SONG_LOADING. Transicoes: versao curta.
static const char* LOADING_TIPS[] = {
  "Dica: segurar A+B abre o mapa do mundo",
  "Dica: o Tumulo Secreto tem parede falsa",
  "Dica: com 8 almas o Guardiao sente dor",
  "Dica: joystick do celular anda devagar",
  "Dica: placas contam a historia",
  "Dica: segure e solte BtnA: explosao!",
  "Dica: voce renasce na ultima vela acesa",
  "Dica: ha 4 baus escondidos pela cripta",
  "Dica: no mapa, BtnB abre o Diario",
  "Dica: 14 almas = final verdadeiro",
  "Dica: ache as 6 memorias do Sineiro",
  "Dica: uma alavanca abre um atalho",
};
static const char* LOADING_TIPS_EN[] = {
  "Tip: hold A+B to open the world map",
  "Tip: false wall in the Secret Tomb",
  "Tip: 8 souls make the Guardian bleed",
  "Tip: the phone stick walks slowly",
  "Tip: signs tell the crypt's story",
  "Tip: hold and release BtnA: explosion!",
  "Tip: you respawn at the last candle",
  "Tip: 4 chests hide across the crypt",
  "Tip: on the map, BtnB opens the Diary",
  "Tip: 14 souls = the true ending",
  "Tip: find the Bellringer's 6 memories",
  "Tip: a lever opens a shortcut",
};
SAME_LEN(LOADING_TIPS);
static const int N_TIPS = sizeof(LOADING_TIPS) / sizeof(LOADING_TIPS[0]);
static uint16_t lerpCol(uint16_t a, uint16_t b, float t) {
  if (t < 0) t = 0;
  if (t > 1) t = 1;
  int ar = (a >> 11) & 31, ag = (a >> 5) & 63, ab = a & 31;
  int br = (b >> 11) & 31, bg = (b >> 5) & 63, bb = b & 31;
  return (uint16_t)(((int)(ar + (br - ar) * t) << 11) |
                    ((int)(ag + (bg - ag) * t) << 5) |
                    (int)(ab + (bb - ab) * t));
}
static void beginLoading(bool boot, GameState dest, const char* title) {
  loadingBoot = boot;
  loadingDest = dest;
  loadingTitle = title;
  loadingStage = 0;
  loadingStartMs = millis();
  state = ST_LOADING;
  stateMs = millis();
}
static void loadingStageExec(uint8_t stage) {
  if (!loadingBoot) return;             // transicao: so apresentacao
  if (stage == 1) {                     // mundo
    resetGhosts();
    camX = px - SCR_W / 2; camY = py - SCR_H / 2; clampCam();
  } else if (stage == 2) {              // almas / posicao salva
    curZone = zoneAt(px, py);
    curRegion = regionAt(px, py);
    chapterSel = unlockedZone;
  } else if (stage == 4) {              // Wi-Fi / controle pelo celular
    if (wifiOn) wifiStart();
  }
  // etapa 3 = som: a intro ja esta tocando (SONG_LOADING)
}
static void finishLoading() {
  while (loadingStage < 5) loadingStageExec(++loadingStage);
  state = loadingDest;
  stateMs = millis();
}
static void updateLoading() {
  unsigned long dur = loadingBoot ? 7200 : 1700;
  unsigned long elapsed = millis() - loadingStartMs;
  float p = (float)elapsed / (float)dur;
  uint8_t stage = p < 0.18f ? 0 : p < 0.42f ? 1 : p < 0.66f ? 2
                : p < 0.86f ? 3 : 4;
  while (loadingStage < stage) loadingStageExec(++loadingStage);
  if (elapsed >= dur) { finishLoading(); return; }
  if (inA && elapsed > (loadingBoot ? 2600UL : 700UL)) finishLoading();
}
static void drawCandleLit(int x, int y, bool lit) {
  if (lit) {
    gfx.fillEllipse(x, y - 8, 10, 7, RGB565(38, 28, 14));
    gfx.fillEllipse(x, y - 8, 6, 4, RGB565(64, 44, 18));
  }
  gfx.fillRect(x - 3, y - 4, 7, 12, lit ? C_BONE : C_BONE_D);
  if (lit) {
    int flick = (millis() / 110 + x) % 2;
    gfx.fillTriangle(x - 3, y - 4, x + 3, y - 4, x, y - 13 - flick,
                            C_FLAME2);
    gfx.fillCircle(x, y - 7, 1, C_BONE);
  }
}
static void drawLoading() {
  unsigned long dur = loadingBoot ? 7200 : 1700;
  unsigned long elapsed = millis() - loadingStartMs;
  float p = (float)elapsed / (float)dur;
  if (p > 1) p = 1;
  gfx.fillScreen(RGB565(3, 4, 4));
  // almas vagando no escuro
  for (int i = 0; i < 14; i++) {
    int sx = (i * 61 + (int)(elapsed / 90) * (1 + i % 3)) % SCR_W;
    int sy = 8 + (i * 37) % 92 + (int)(sinf(elapsed / 700.0f + i) * 3);
    gfx.fillCircle(sx, sy, 1, i % 3 ? C_FLAME : C_GOLD);
  }
  gfx.fillEllipse(60, 132, 70, 6, RGB565(30, 34, 34));   // nevoa
  gfx.fillEllipse(186, 130, 64, 5, RGB565(38, 42, 42));
  gfx.setTextDatum(middle_center);
  if (loadingBoot) {
    // caveira surgindo do escuro; olhos abrem primeiro
    float boneT = (elapsed - 700) / 1900.0f;
    uint16_t bone = lerpCol(RGB565(10, 11, 11), C_BONE, boneT);
    int cx = 120, cy = 36;
    gfx.fillEllipse(cx, cy, 19, 18, bone);
    gfx.fillRect(cx - 11, cy + 13, 22, 9, bone);
    for (int i = 0; i < 4; i++)
      gfx.drawFastVLine(cx - 7 + i * 5, cy + 15, 6, C_BONE_D);
    float eyeT = elapsed / 1200.0f; if (eyeT > 1) eyeT = 1;
    int eyeH = 1 + (int)(eyeT * 5);
    for (int e = -1; e <= 1; e += 2) {
      gfx.fillEllipse(cx + e * 8, cy + 2, 5, eyeH, C_BLACK);
      if (elapsed > 350) {
        gfx.fillCircle(cx + e * 8, cy + 2, 2, C_EYE);
        gfx.fillCircle(cx + e * 8, cy + 2, 4, RGB565(70, 14, 14));
        gfx.fillCircle(cx + e * 8, cy + 2, 2, C_EYE);
      }
    }
    gfx.fillTriangle(cx - 3, cy + 8, cx + 3, cy + 8, cx, cy + 13,
                            C_BLACK);
    if (elapsed > 2600) {  // chama da Vela acende
      int flick = (millis() / 110) % 2;
      gfx.fillTriangle(cx - 5, cy - 18, cx + 5, cy - 18,
                              cx, cy - 30 - flick, C_FLAME2);
      gfx.fillCircle(cx, cy - 21, 2, C_BONE);
    }
    // titulo surgindo letra a letra
    int letters = elapsed < 1400 ? 0 : (int)((elapsed - 1400) / 220) + 1;
    if (letters > 10) letters = 10;
    char title[11];
    strncpy(title, "CRYPTBOUND", letters);
    title[letters] = 0;
    gfx.setTextSize(3);
    gfx.setTextColor(C_BLACK);
    gfx.drawString(title, 121, 71);
    gfx.setTextColor(lerpCol(C_BONE_D, C_BONE, boneT));
    gfx.drawString(title, 120, 70);
    gfx.setTextSize(1);
    if (elapsed > 3400) {
      gfx.setTextColor(C_FLAME);
      gfx.drawString("Souls of the Hollow Crypt", 120, 86);
    }
    drawCandleLit(26, 92, p > 0.35f);
    drawCandleLit(214, 92, p > 0.55f);
    drawCandleLit(48, 100, p > 0.72f);
    drawCandleLit(192, 100, p > 0.86f);
  } else {
    // titulos longos (capitulos 2 e 3) nao cabem no tamanho 2
    gfx.setTextSize(2);
    if (gfx.textWidth(loadingTitle) > 228) gfx.setTextSize(1);
    gfx.setTextColor(C_BONE);
    gfx.drawString(loadingTitle, 120, 44);
    gfx.setTextSize(1);
    gfx.setTextColor(C_FLAME);
    gfx.drawString(TR("a cripta se abre...", "the crypt opens..."), 120, 64);
    drawCandleLit(36, 92, p > 0.3f);
    drawCandleLit(204, 92, p > 0.6f);
  }
  // etapa atual + porcentagem
  static const char* STAGES[N_LANGS][5] = {
    {"abrindo os olhos...", "carregando o mundo...",
     "contando as almas...", "afinando a trilha...",
     "subindo o Wi-Fi do controle..."},
    {"opening your eyes...", "loading the world...",
     "counting the souls...", "tuning the soundtrack...",
     "starting the controller Wi-Fi..."}};
  gfx.setTextSize(1);
  gfx.setTextDatum(middle_center);
  gfx.setTextColor(C_MUTED);
  gfx.drawString(loadingBoot ? STAGES[sanitizeLang(language)][loadingStage]
                             : TR("preparando a cripta...", "preparing the crypt..."), 120, 100);
  // barra elegante + Vela andando sobre ela
  gfx.fillRoundRect(24, 108, 192, 7, 3, RGB565(16, 18, 18));
  gfx.drawRoundRect(24, 108, 192, 7, 3, RGB565(58, 60, 58));
  int fillW = (int)(188 * p);
  if (fillW > 0)
    gfx.fillRoundRect(26, 110, fillW, 3, 2, C_FLAME2);
  drawVela(28 + (int)(184 * p), 107, DIR_RIGHT, true, false);
  char pct[8];
  snprintf(pct, sizeof(pct), "%d%%", (int)(p * 100));
  gfx.setTextDatum(middle_right);
  gfx.setTextColor(C_GOLD);
  gfx.drawString(pct, 216, 100);
  gfx.setTextDatum(middle_center);
  // dica rotativa / como pular
  gfx.setTextDatum(middle_center);
  gfx.setTextColor(C_BONE_D);
  if (loadingBoot && elapsed > 2600 && (elapsed / 2400) % 2 == 1)
    gfx.drawString(TR("BtnA pula o loading", "BtnA skips loading"), 120, 121);
  else {
    unsigned long tip = (loadingStartMs / 977 + elapsed / 2400) % N_TIPS;
    gfx.drawString(isEn() ? LOADING_TIPS_EN[tip] : LOADING_TIPS[tip], 120, 121);
  }
}

static void drawChapters() {
  camX = 20; camY = 250; clampCam();
  drawWorld();
  gfx.fillRoundRect(16, 12, 208, 104, 8, RGB565(6, 7, 8));
  gfx.drawRoundRect(16, 12, 208, 104, 8, RGB565(58, 60, 58));
  gfx.setTextDatum(middle_center);
  gfx.setTextSize(2);
  gfx.setTextColor(C_BONE);
  gfx.drawString(TR("Capitulos", "Chapters"), 120, 28);
  gfx.setTextSize(1);
  for (int i = 0; i < N_ZONES; i++) {
    int y = 56 + i * 22;
    bool sel = (chapterSel == i);
    bool locked = i > unlockedZone;
    if (sel) gfx.fillRoundRect(24, y - 9, 192, 18, 5, RGB565(62, 17, 21));
    gfx.setTextColor(locked ? RGB565(82, 82, 78) : (sel ? C_BONE : C_MUTED));
    char buf[52];
    // trancado: so o numero (o titulo inteiro + aviso nao cabe na tela)
    if (locked) snprintf(buf, sizeof(buf), TR("Capitulo %d  [trancado]", "Chapter %d  [locked]"), i + 1);
    else snprintf(buf, sizeof(buf), "%s", zoneTitle(i));
    gfx.drawString(buf, 120, y);
  }
  gfx.setTextColor(C_BONE);
  gfx.drawString(TR("BtnB troca   BtnA joga", "BtnB change   BtnA play"), 120, 128);
}

static void drawDialogBox(const char* title, const char* line, uint16_t accent) {
  gfx.fillRoundRect(12, 94, 216, 36, 6, RGB565(6, 7, 8));
  gfx.drawRoundRect(12, 94, 216, 36, 6, accent);
  gfx.setTextDatum(middle_center);
  gfx.setTextSize(1);
  if (title) {
    gfx.setTextColor(C_GOLD);
    gfx.drawString(title, 120, 102);
  }
  gfx.setTextColor(C_BONE);
  gfx.drawString(line, 120, title ? 114 : 108);
  gfx.setTextColor(C_MUTED);
  gfx.drawString("BtnA >", 216, 124);
}

// prologo: torre do sino contra o ceu, o sino rachando e as almas
// se apagando; na ultima fala, so a chaminha da Vela continua acesa
static void drawPrologueArt(uint8_t line) {
  gfx.fillScreen(RGB565(4, 5, 7));
  for (int i = 0; i < 26; i++) {  // estrelas piscando
    int sx = (i * 89 + 17) % SCR_W, sy = (i * 37 + 5) % 70;
    if ((millis() / 400 + i) % 5) gfx.drawPixel(sx, sy, RGB565(90, 96, 104));
  }
  gfx.fillCircle(204, 22, 11, RGB565(201, 194, 170));  // lua minguante
  gfx.fillCircle(198, 18, 10, RGB565(4, 5, 7));
  // colinas e lapides em silhueta
  gfx.fillEllipse(60, 104, 110, 26, RGB565(12, 15, 13));
  gfx.fillEllipse(200, 108, 100, 22, RGB565(10, 12, 11));
  for (int i = 0; i < 6; i++) {
    int tx = 14 + i * 38, ty = 86 + (i % 2) * 4;
    gfx.fillRoundRect(tx, ty, 9, 12, 4, RGB565(18, 21, 20));
  }
  // torre do sino
  const uint16_t stone = RGB565(24, 26, 29), dark = RGB565(14, 15, 17);
  gfx.fillRect(100, 26, 40, 66, stone);
  gfx.fillTriangle(96, 28, 144, 28, 120, 6, dark);
  gfx.fillRect(108, 34, 24, 24, dark);       // vao do sino
  gfx.drawFastVLine(120, 6, 4, C_BONE_D);    // cruz no topo
  gfx.drawFastHLine(118, 7, 5, C_BONE_D);
  for (int y = 62; y < 92; y += 6) gfx.drawFastHLine(100, y, 40, dark);
  // o sino balancando (para depois de rachar)
  float sw = line < 3 ? sinf(millis() / 260.0f) * 0.45f
                      : sinf(millis() / 90.0f) * 0.08f;
  int bx = 120 + (int)(sinf(sw) * 6), by = 38;
  uint16_t bronze = RGB565(170, 120, 52), bronzeD = RGB565(110, 74, 30);
  gfx.drawLine(120, 34, bx, by, C_BONE_D);
  gfx.fillTriangle(bx - 9, by + 16, bx + 9, by + 16, bx, by, bronze);
  gfx.fillEllipse(bx, by + 6, 6, 7, bronze);
  gfx.fillRect(bx - 9, by + 15, 19, 3, bronzeD);
  gfx.fillCircle(bx + (int)(sw * 8), by + 19, 2, bronzeD);  // badalo
  gfx.drawFastVLine(bx - 3, by + 4, 9, RGB565(220, 170, 90));  // brilho
  if (line >= 3) {  // a rachadura
    gfx.drawLine(bx + 1, by + 2, bx - 2, by + 8, C_BLACK);
    gfx.drawLine(bx - 2, by + 8, bx + 3, by + 12, C_BLACK);
    gfx.drawLine(bx + 3, by + 12, bx, by + 17, C_BLACK);
    if (line == 3 || line == 4) {  // o lamento: ondas saindo do sino
      int r = (millis() / 40) % 30;
      gfx.drawCircle(bx, by + 10, 12 + r, RGB565(70, 20, 22));
      gfx.drawCircle(bx, by + 10, 4 + r / 2, RGB565(110, 28, 30));
    }
  }
  // almas: dancando (0-2), agitadas (3-4), apagando (5), so a Vela (6)
  for (int i = 0; i < 9; i++) {
    float a = millis() / 700.0f + i * 0.7f;
    int sx = 18 + i * 25 + (int)(sinf(a) * 4);
    int sy = 78 - (int)(fabsf(sinf(a * 0.7f)) * 10) - (i % 3) * 4;
    if (line >= 3 && line <= 4) sx += (int)(sinf(millis() / 50.0f + i) * 2);
    if (line >= 5) {
      if (line == 6) continue;
      gfx.fillCircle(sx, sy, 1, RGB565(40, 46, 50));  // fumaca
      continue;
    }
    gfx.fillEllipse(sx, sy, 2, 3, C_FLAME);
    gfx.drawPixel(sx, sy + 1, C_BONE);
  }
  if (line == 6) {  // a ultima chama
    int fl = (millis() / 110) % 2;
    gfx.drawCircle(60, 82, 9 + fl, RGB565(80, 56, 22));
    gfx.fillTriangle(57, 84, 63, 84, 60, 73 - fl, C_FLAME2);
    gfx.fillTriangle(59, 84, 61, 84, 60, 78, RGB565(255, 236, 170));
  }
}

static void drawCurrentDialog() {
  if (!dlgLines || dlgCount == 0) return;
  uint8_t l = dialogLine < dlgCount ? dialogLine : dlgCount - 1;
  drawDialogBox(dlgTitle, dlgLines[l], dlgAccent);
}

static void drawCutscene() {
  if (!cutScript) cutScript = &INTRO[curZone];
  if (cutLine >= cutScript->n) cutLine = cutScript->n - 1;  // blindagem
  bool prologue = cutScript == &SC_PROLOGUE;
  if (prologue) {
    drawPrologueArt(cutLine);
  } else {
    uint8_t z = cutIsOutro ? 2 : curZone;
    camX = ZONE_SPAWN[z][0] * TILE - 60;
    camY = ZONE_SPAWN[z][1] * TILE - 70;
    clampCam();
    drawWorld();
    drawVela(48, 88, DIR_RIGHT, false, false);
    if (z == 2 && !cutIsOutro) drawGhostTop(194, 76, true, 0.0f);
    else drawGhostTop(194, 70, false, 2.0f);
    drawFlameSoul(120, 88, 1.0f);
    if (cutIsOutro) {  // almas voltando a dancar pela cripta
      int n = finishedTrue ? 9 : 5;
      for (int i = 0; i < n; i++) {
        float a = millis() / 900.0f + i * 6.283f / n;
        drawFlameSoul(120 + (int)(cosf(a) * 70), 58 + (int)(sinf(a) * 22),
                      (float)i);
      }
    }
  }
  gfx.setTextDatum(middle_center);
  gfx.setTextSize(1);
  gfx.setTextColor(C_GOLD);
  gfx.drawString(scriptTitle(*cutScript), 120, prologue ? 120 : 14);
  if (prologue) {  // texto do prologo, sem caixa: narracao
    gfx.fillRect(0, 96, SCR_W, 18, RGB565(4, 5, 7));
    gfx.setTextColor(C_BONE);
    gfx.drawString(scriptLines(*cutScript)[cutLine], 120, 105);
    gfx.setTextColor(C_MUTED);
    gfx.setTextDatum(middle_right);
    gfx.drawString("BtnA >", 236, 130);
    return;
  }
  drawDialogBox(nullptr, scriptLines(*cutScript)[cutLine], C_FLAME);
  // progresso da cena (pontinhos)
  for (int i = 0; i < cutScript->n; i++)
    gfx.fillCircle(120 - cutScript->n * 3 + i * 6 + 3, 90, 1,
                   i <= cutLine ? C_FLAME2 : C_BONE_D);
}

static uint16_t avTint(uint16_t v);
static uint16_t minimapCol(char c) {
  switch (c) {
    case '#': case 'f': return C_WALL;
    case 'T': return RGB565(150, 104, 44);
    case ',': return C_GRASS;
    case '+': return C_PATH;
    case '~': return C_WATER;
    case '=': return RGB565(72, 54, 38);
    case 'A': return C_TREE;
    case 't': case 'x': case 'S': case 'P': return RGB565(70, 74, 72);
    case 'k': return RGB565(66, 46, 32);
    case 'b': return RGB565(60, 58, 52);
    case 'B': return RGB565(48, 36, 28);
    case 'C': return RGB565(120, 90, 40);
    case 'D': case 'E': case 'G': return tileSolid(c) ? C_BLOOD : C_GOLD;
    case 'L': return gateOpen ? C_GOLD : C_BLOOD;
    case '@': return C_GOLD;
    case 'Q': return portalOpen() ? RGB565(150, 90, 210) : C_MUTED;
    case 'Y': return RGB565(90, 54, 120);   // altar negro
    default: return C_FLOOR;
  }
}
// Mapa (v0.5.0): 3 px por tile; o mundo tem 48 linhas, entao o mapa
// rola sozinho para manter a Vela no centro. Legenda na coluna direita.
static const int MAP_S = 3, MAP_OX = 3, MAP_OY = 14, MAP_ROWS = 36;
// v0.7.0: o mapa mostra so a dimensao onde a Vela esta
static int mapRowLo() { return inAvesso() ? AV_Y0 : 0; }
static int mapRowHi() { return inAvesso() ? MAP_H : CRYPT_H; }
static int mapRows() {
  int n = mapRowHi() - mapRowLo();
  return n < MAP_ROWS ? n : MAP_ROWS;
}
static int mapTopRow() {
  int lo = mapRowLo(), hi = mapRowHi(), rows = mapRows();
  int top = (int)(py / TILE) - rows / 2;
  if (top > hi - rows) top = hi - rows;
  if (top < lo) top = lo;
  return top;
}
static bool tileSeen(int tx, int ty) {
  if (ty >= AV_Y0) {  // Avesso: nevoa por reflexo de regiao
    int8_t a = avRegionAt(tx * TILE + 8, ty * TILE + 8);
    return a < 0 || (avVisitedMask & (1u << a));
  }
  int8_t r = regionAt(tx * TILE + 8, ty * TILE + 8);
  return r < 0 || (visitedMask & (1u << r));
}
static void drawMap() {
  gfx.fillScreen(RGB565(7, 8, 9));
  gfx.setTextDatum(middle_center);
  gfx.setTextSize(1);
  gfx.setTextColor(C_BONE);
  const bool av = inAvesso();
  gfx.drawString(av ? TR("Mapa - O Avesso", "Map - The Inverse")
                    : TR("Mapa do Mundo - Cripta", "World Map - The Crypt"), 98, 7);
  const int s = MAP_S, rows = mapRows(), cols = MAP_W;
  const int ox = MAP_OX + (MAP_W - cols) * s / 2;
  const int oy = MAP_OY + (MAP_ROWS - rows) * s / 2;
  const int top = mapTopRow();
  // y na tela de uma linha do mundo (pode cair fora: quem chama confere)
  auto my = [&](int ty) { return oy + (ty - top) * s; };
  auto inView = [&](int ty) { return ty >= top && ty < top + rows; };
  // moldura (violeta no Avesso)
  gfx.drawRect(ox - 2, oy - 2, cols * s + 4, rows * s + 4,
               av ? RGB565(90, 54, 120) : RGB565(60, 50, 34));
  // nevoa de guerra: regioes nunca visitadas ficam no escuro
  for (int ty = top; ty < top + rows; ty++)
    for (int tx = 0; tx < cols; tx++) {
      char c = tileAt(tx, ty);
      uint16_t col = minimapCol(c);
      if (c != '#' && !tileSeen(tx, ty))
        col = ((tx + ty) & 1) ? RGB565(16, 17, 19) : RGB565(13, 14, 16);
      else if (av) col = avTint(col);   // o mapa do Avesso tambem e do avesso
      gfx.fillRect(ox + tx * s, my(ty), s, s, col);
    }
  // regiao atual com contorno pulsando (no Avesso, o reflexo dela)
  int8_t outl = av ? curAvRegion : curRegion;
  if (outl >= 0) {
    Region R = REGIONS[outl];
    if (av) {
      int8_t x0 = R.x0;
      R.x0 = (int8_t)(MAP_W - 1 - R.x1); R.x1 = (int8_t)(MAP_W - 1 - x0);
      R.y0 = (int8_t)(R.y0 + AV_Y0); R.y1 = (int8_t)(R.y1 + AV_Y0);
    }
    int y0 = R.y0 < top ? top : R.y0;
    int y1 = R.y1 >= top + rows ? top + rows - 1 : R.y1;
    if (y1 >= y0)
      gfx.drawRect(ox + R.x0 * s - 1, my(y0) - 1, (R.x1 - R.x0 + 1) * s + 2,
                   (y1 - y0 + 1) * s + 2,
                   (millis() / 400) % 2 ? C_FLAME2 : RGB565(120, 84, 34));
  }
  // chamas restantes, baus, memorias e chaves (so onde ja explorou)
  for (int i = 0; i < TOTAL_FLAMES; i++) {
    if (flamesMask & (1u << i)) continue;
    if (!inView(FLAMES[i].ty) || !tileSeen(FLAMES[i].tx, FLAMES[i].ty)) continue;
    gfx.fillCircle(ox + FLAMES[i].tx * s + 1, my(FLAMES[i].ty) + 1, 1, C_FLAME);
  }
  for (int i = 0; i < N_CHESTS; i++) {
    if (chestsMask & (1u << i)) continue;
    if (!inView(CHESTS[i].ty) || !tileSeen(CHESTS[i].tx, CHESTS[i].ty)) continue;
    gfx.fillRect(ox + CHESTS[i].tx * s, my(CHESTS[i].ty), 3, 3, RGB565(150, 100, 50));
  }
  for (int i = 0; i < N_PAGES; i++) {
    if (pagesMask & (1u << i)) continue;
    if (!inView(PAGES[i].ty) || !tileSeen(PAGES[i].tx, PAGES[i].ty)) continue;
    gfx.fillRect(ox + PAGES[i].tx * s, my(PAGES[i].ty), 3, 3, RGB565(196, 180, 140));
    gfx.drawPixel(ox + PAGES[i].tx * s + 1, my(PAGES[i].ty) + 1, C_BLOOD);
  }
  for (int k = 0; k < 2; k++) {
    if ((keysMask & (1u << k)) || !inView(KEY_TILE[k][1])) continue;
    gfx.fillCircle(ox + KEY_TILE[k][0] * s + 1, my(KEY_TILE[k][1]) + 1, 2,
                   k == 0 ? C_BONE_D : C_GOLD);
  }
  for (int i = 0; i < N_DOBRES; i++) {  // dobres perdidos (Avesso)
    if ((dobresMask & (1u << i)) || !inView(DOBRE_TILE[i][1])) continue;
    gfx.fillCircle(ox + DOBRE_TILE[i][0] * s + 1, my(DOBRE_TILE[i][1]) + 1, 1, C_GOLD);
  }
  if (cpX > 0 && inView((int)(cpY / TILE)))  // ponto de renascer
    gfx.drawCircle(ox + (int)(cpX / TILE) * s + 1, my((int)(cpY / TILE)) + 1, 2,
                   C_FLAME2);
  // Vela piscando
  if ((millis() / 300) % 2 == 0)
    gfx.fillCircle(ox + (int)(px / TILE) * s + 1, my((int)(py / TILE)) + 1, 2, C_EYE);
  // setas: ha mais mapa acima/abaixo
  gfx.fillTriangle(222, 114, 230, 114, 226, 109,
                   top > mapRowLo() ? C_BONE : RGB565(30, 30, 30));
  gfx.fillTriangle(222, 117, 230, 117, 226, 122,
                   top + rows < mapRowHi() ? C_BONE : RGB565(30, 30, 30));
  // legenda
  const int lx = 202;
  gfx.setTextDatum(middle_left);
  gfx.setTextColor(C_MUTED);
  gfx.fillCircle(lx, 18, 1, C_FLAME);                 gfx.drawString(TR("alma", "soul"), lx + 6, 18);
  gfx.fillCircle(lx, 28, 2, C_GOLD);                  gfx.drawString(TR("chave", "key"), lx + 6, 28);
  gfx.fillRect(lx - 1, 37, 3, 3, RGB565(150, 100, 50)); gfx.drawString(TR("bau", "chest"), lx + 6, 38);
  gfx.fillRect(lx - 1, 47, 3, 3, RGB565(196, 180, 140)); gfx.drawString(TR("memo", "memo"), lx + 6, 48);
  gfx.drawCircle(lx, 58, 2, C_FLAME2);                gfx.drawString(TR("vela", "light"), lx + 6, 58);
  gfx.fillRect(lx - 1, 67, 3, 3, RGB565(150, 90, 210)); gfx.drawString(TR("fenda", "rift"), lx + 6, 68);
  gfx.fillCircle(lx, 78, 2, C_EYE);                   gfx.drawString(TR("voce", "you"), lx + 6, 78);
  char buf[64];
  gfx.setTextDatum(middle_center);
  gfx.setTextColor(C_FLAME);
  snprintf(buf, sizeof(buf), "%d/%d", flamesTotal(), TOTAL_FLAMES);
  gfx.drawString(buf, 218, 92);
  gfx.setTextColor(RGB565(196, 180, 140));
  if (av) snprintf(buf, sizeof(buf), "D %d/%d", dobresTotal(), N_DOBRES);
  else snprintf(buf, sizeof(buf), "M %d/%d", pagesTotal(), N_PAGES);
  gfx.drawString(buf, 218, 102);
  char rn[24];
  if (av) avName(curAvRegion, rn, sizeof(rn));
  else snprintf(rn, sizeof(rn), "%s", regionName(curRegion));
  snprintf(buf, sizeof(buf), TR("%s   A volta  B diario", "%s   A back  B diary"), rn);
  gfx.setTextColor(C_GOLD);
  gfx.drawString(buf, 120, 129);
}

// ---------- Diario da Vela (v0.4.0): resumo, objetivo e estatisticas ----------
static void objectiveText(const char*& l1, const char*& l2);
static int chestsTotal();
static void drawDiary() {
  char buf0[20];
  gfx.fillScreen(RGB565(10, 9, 8));
  // pagina de pergaminho escuro
  gfx.fillRoundRect(6, 4, 228, 127, 6, RGB565(30, 26, 21));
  gfx.drawRoundRect(6, 4, 228, 127, 6, RGB565(92, 74, 46));
  gfx.drawFastHLine(14, 22, 212, RGB565(72, 58, 38));
  gfx.setTextDatum(middle_center);
  gfx.setTextSize(1);
  gfx.setTextColor(C_GOLD);
  gfx.drawString(TR("~ Diario da Vela ~", "~ Vela's Diary ~"), 120, 13);
  if (fpsShown) {  // v0.9.0: desempenho medido no aparelho (ultimo segundo jogando)
    snprintf(buf0, sizeof(buf0), "%ufps %ums", (unsigned)fpsShown, (unsigned)frameWorkMs);
    gfx.setTextDatum(middle_right);
    gfx.setTextColor(C_MUTED);
    gfx.drawString(buf0, 228, 13);
    gfx.setTextDatum(middle_center);
  }
  gfx.setTextDatum(middle_left);
  char buf[48];
  gfx.setTextColor(C_BONE);
  gfx.drawString(zoneTitle(curZone), 14, 30);
  snprintf(buf, sizeof(buf), TR("Almas %d/%d   Chaves %d/2   Baus %d/%d",
                                "Souls %d/%d   Keys %d/2   Chests %d/%d"),
           flamesTotal(), TOTAL_FLAMES,
           (keysMask & 1) + ((keysMask >> 1) & 1), chestsTotal(), N_CHESTS);
  gfx.setTextColor(C_FLAME);
  gfx.drawString(buf, 14, 42);
  snprintf(buf, sizeof(buf), TR("Vida %d  %s%s%s  Segredos %d/%d", "Life %d  %s%s%s  Secrets %d/%d"),
           maxLives, hasBoot ? TR("bota", "boot") : "", hasBoot && hasCape() ? " " : "",
           hasCape() ? TR("capa", "cape") : (hasBoot ? "" : TR("sem itens", "no items")),
           eggsTotal(), N_EGGS);
  gfx.setTextColor(C_BONE_D);
  gfx.drawString(buf, 14, 53);
  uint32_t t = playSeconds;
  snprintf(buf, sizeof(buf), TR("Tempo %lu:%02lu:%02lu   Mortes %u", "Time %lu:%02lu:%02lu   Deaths %u"),
           (unsigned long)(t / 3600), (unsigned long)((t / 60) % 60),
           (unsigned long)(t % 60), (unsigned)deaths);
  gfx.drawString(buf, 14, 64);
  int regs = 0;
  for (int i = 0; i < N_REGIONS; i++) if (visitedMask & (1u << i)) regs++;
  snprintf(buf, sizeof(buf), TR("Regioes %d/%d Memorias %d/%d Dobres %d/%d",
                                "Regions %d/%d Memories %d/%d Tolls %d/%d"), regs,
           N_REGIONS, pagesTotal(), N_PAGES, dobresTotal(), N_DOBRES);
  gfx.drawString(buf, 14, 75);
  gfx.drawFastHLine(14, 84, 212, RGB565(72, 58, 38));
  const char *l1, *l2;
  objectiveText(l1, l2);
  gfx.setTextColor(C_FLAME2);
  gfx.drawString(TR("Objetivo:", "Objective:"), 14, 93);
  gfx.setTextColor(C_BONE);
  gfx.drawString(l1, 14, 104);
  gfx.drawString(l2, 14, 114);
  gfx.setTextDatum(middle_center);
  gfx.setTextColor(C_MUTED);
  gfx.drawString(finishedTrue ? TR("* final verdadeiro * A volta B memorias",
                                 "* true ending *  A back  B memories")
                              : TR("A volta ao jogo   B memorias", "A back to game   B memories"), 120, 125);
}

// ---------- Memorias do Sineiro (v0.5.0): folhear as paginas lidas ----------
static uint8_t pageView = 0;   // indice da memoria em exibicao
static int nextReadPage(int from) {  // proxima pagina lida a partir de 'from'
  for (int i = from; i < N_PAGES; i++) if (pagesMask & (1u << i)) return i;
  return -1;
}
static void drawPages() {
  gfx.fillScreen(RGB565(10, 9, 8));
  gfx.fillRoundRect(6, 4, 228, 127, 6, RGB565(36, 31, 24));
  gfx.drawRoundRect(6, 4, 228, 127, 6, RGB565(92, 74, 46));
  gfx.setTextDatum(middle_center);
  gfx.setTextSize(1);
  gfx.setTextColor(C_GOLD);
  gfx.drawString(TR("~ Memorias do Sineiro ~", "~ The Bellringer's Memories ~"), 120, 13);
  // fileira de 6 paginas: lidas (pergaminho) / nao achadas (sombra)
  for (int i = 0; i < N_PAGES; i++) {
    int bx = 54 + i * 23, by = 24;
    bool got = pagesMask & (1u << i);
    uint16_t c = got ? RGB565(196, 180, 140) : RGB565(48, 42, 34);
    gfx.fillRect(bx, by, 14, 10, c);
    gfx.fillCircle(bx, by + 5, 2, got ? C_BONE_D : RGB565(40, 35, 28));
    gfx.fillCircle(bx + 14, by + 5, 2, got ? C_BONE_D : RGB565(40, 35, 28));
    if (got) gfx.drawFastVLine(bx + 7, by, 10, C_BLOOD);
    if (got && i == pageView) gfx.drawRect(bx - 3, by - 2, 21, 14, C_FLAME2);
  }
  if (!pagesMask) {
    gfx.setTextColor(C_BONE_D);
    gfx.drawString(TR("Nenhuma memoria encontrada.", "No memories found yet."), 120, 62);
    gfx.drawString(TR("Paginas antigas brilham pelo", "Old pages glow across the"), 120, 76);
    gfx.drawString(TR("chao da cripta. Procure!", "crypt floor. Go look!"), 120, 88);
  } else {
    const PageDef& pg = PAGES[pageView];
    gfx.setTextColor(C_FLAME2);
    const TextEn& pe = PAGES_EN[pageView];
    gfx.drawString(TR(pg.title, pe.title), 120, 46);
    gfx.setTextColor(C_BONE);
    for (int l = 0; l < 4; l++) gfx.drawString(TR(pg.lines[l], pe.lines[l]), 120, 62 + l * 12);
  }
  gfx.setTextColor(C_MUTED);
  gfx.drawString(TR("A volta ao jogo   B proxima", "A back to game   B next"), 120, 124);
}

static int chestsTotal() {
  int n = 0;
  for (int i = 0; i < N_CHESTS; i++) if (chestsMask & (1u << i)) n++;
  return n;
}

// ---------- Conquistas (v0.10.0) ----------
// Todas saem do estado do jogo; o que ja foi feito fica marcado em
// achMask, entao morrer depois ou comecar de novo nao tira nada.
static const uint32_t ACH_FAST_SEC = 40 * 60;   // corrida: menos de 40 min
static const char* const ACH_NAME[N_ACH] = {
  "Primeira chama", "Todas as almas", "Seis memorias", "Quatro baus",
  "Sete segredos", "Avesso inteiro", "Guardiao vencido", "O sino inteiro",
  "Sem morrer", "Corrida da vela",
};
static const char* const ACH_NAME_EN[N_ACH] = {
  "First flame", "Every soul", "Six memories", "Four chests",
  "Seven secrets", "Whole Inverse", "Guardian beaten", "The whole bell",
  "Deathless", "Candle race",
};
static const char* achName(int i) { return TR(ACH_NAME[i], ACH_NAME_EN[i]); }
static int avVisitedTotal() {
  int n = 0;
  for (int i = 0; i < REGION_AVESSO; i++) if (avVisitedMask & (1u << i)) n++;
  return n;
}
static bool achCheck(int i) {
  switch (i) {
    case 0: return flamesTotal() >= 1;
    case 1: return flamesTotal() >= TOTAL_FLAMES;
    case 2: return pagesTotal() >= N_PAGES;
    case 3: return chestsTotal() >= N_CHESTS;
    case 4: return eggsTotal() >= N_EGGS;
    case 5: return avVisitedTotal() >= REGION_AVESSO;
    case 6: return finished;
    case 7: return finishedTrue && hasBadalo;
    // mortes e tempo so crescem: se ja terminou com 0 mortes / pouco
    // tempo, foi assim no momento do final
    case 8: return finished && deaths == 0;
    case 9: return finished && playSeconds < ACH_FAST_SEC;
  }
  return false;
}
// o que falta, em poucas letras (ate 16 caracteres)
static void achHint(int i, char* out, size_t n) {
  switch (i) {
    case 0: snprintf(out, n, "%s", TR("liberte 1 alma", "free 1 soul")); break;
    case 1: snprintf(out, n, TR("almas %d/%d", "souls %d/%d"), flamesTotal(), TOTAL_FLAMES); break;
    case 2: snprintf(out, n, TR("memorias %d/%d", "memories %d/%d"), pagesTotal(), N_PAGES); break;
    case 3: snprintf(out, n, TR("baus %d/%d", "chests %d/%d"), chestsTotal(), N_CHESTS); break;
    case 4: snprintf(out, n, TR("segredos %d/%d", "secrets %d/%d"), eggsTotal(), N_EGGS); break;
    case 5: snprintf(out, n, TR("reflexos %d/%d", "mirrors %d/%d"), avVisitedTotal(), REGION_AVESSO); break;
    case 6: snprintf(out, n, "%s", TR("chegue ao altar", "reach the altar")); break;
    case 7: snprintf(out, n, "%s", TR("14 almas + badalo", "14 souls + clapper")); break;
    case 8: snprintf(out, n, "%s", TR("final, 0 mortes", "end, 0 deaths")); break;
    default: snprintf(out, n, "%s", TR("final em 40 min", "end in 40 min")); break;
  }
}
static int achTotal() {
  int n = 0;
  for (int i = 0; i < N_ACH; i++) if (achMask & (1u << i)) n++;
  return n;
}
static void achRefresh(bool announce) {
  for (int i = 0; i < N_ACH; i++) {
    uint16_t b = (uint16_t)(1u << i);
    if (!(achMask & b) && achCheck(i)) {
      achMask |= b;
      if (announce) achPending |= b;
    }
  }
}
// avisa uma conquista nova por vez, sem atropelar outro aviso
static void achAnnounce() {
  if (!achPending || millis() < toastUntil || state != ST_PLAY) return;
  for (int i = 0; i < N_ACH; i++) {
    if (!(achPending & (1u << i))) continue;
    achPending &= (uint16_t)~(1u << i);
    char buf[40];
    snprintf(buf, sizeof(buf), TR("Conquista: %s", "Achievement: %s"), achName(i));
    showToast(buf);
    sfxPlay(SFX_CHEST, 5);
    saveProgress();
    return;
  }
}
static void drawAchievements() {
  gfx.fillScreen(RGB565(10, 9, 8));
  gfx.fillRoundRect(6, 4, 228, 127, 6, RGB565(28, 24, 30));
  gfx.drawRoundRect(6, 4, 228, 127, 6, RGB565(110, 84, 46));
  gfx.setTextDatum(middle_center);
  gfx.setTextSize(1);
  gfx.setTextColor(C_GOLD);
  gfx.drawString(TR("~ Conquistas ~", "~ Achievements ~"), 120, 13);
  char buf[24];
  snprintf(buf, sizeof(buf), "%d/%d", achTotal(), N_ACH);
  gfx.setTextDatum(middle_right);
  gfx.setTextColor(C_FLAME);
  gfx.drawString(buf, 228, 13);
  gfx.drawFastHLine(14, 21, 212, RGB565(72, 58, 38));
  for (int i = 0; i < N_ACH; i++) {
    int y = 27 + i * 9;
    bool done = achMask & (1u << i);
    if (done) {  // chaminha acesa
      gfx.fillCircle(17, y, 3, C_FLAME);
      gfx.fillCircle(17, y + 1, 1, C_GOLD);
    } else {
      gfx.drawCircle(17, y, 3, RGB565(70, 64, 60));
    }
    gfx.setTextDatum(middle_left);
    gfx.setTextColor(done ? C_BONE : RGB565(120, 112, 104));
    gfx.drawString(achName(i), 25, y);
    gfx.setTextDatum(middle_right);
    if (done) {
      gfx.setTextColor(C_GOLD);
      gfx.drawString(TR("feito", "done"), 226, y);
    } else {
      achHint(i, buf, sizeof(buf));
      gfx.setTextColor(C_MUTED);
      gfx.drawString(buf, 226, y);
    }
  }
  gfx.setTextDatum(middle_center);
  gfx.setTextColor(C_MUTED);
  gfx.drawString(TR("A volta ao jogo   B mapa", "A back to game   B map"), 120, 124);
}
static bool guardianFightOn() {
  const Ghost& g = ghosts[GUARDIAN];
  return g.alive && curRegion == 8;
}

// ---------- O Avesso (v0.7.0): a outra dimensao na tela ----------
// Pos-processo no framebuffer: troca vermelho <-> azul e puxa o verde
// para baixo, com um veu violeta. Chama laranja vira azul, alma azul
// vira brasa, pedra cinza vira roxo: tudo do avesso. ~32 mil pixels,
// uma vez por quadro, so dentro do Avesso. O sprite guarda RGB565 com
// os bytes trocados (como o painel recebe).
static uint16_t avTint(uint16_t v) {
  uint16_t r = v >> 11, g = (v >> 5) & 63, b = v & 31;
  uint16_t nr = b + 3, ng = (uint16_t)((g * 5) >> 3), nb = r + 6;
  if (nr > 31) nr = 31;
  if (nb > 31) nb = 31;
  return (uint16_t)(nr << 11 | ng << 5 | nb);
}
// v0.8.0: o Avesso e escuro. Cada luz (a Vela, velas negras, fendas,
// dobres, a explosao da chama) clareia um circulo com borda suave; o
// resto fica quase em breu. Mesma passada da tinta, linha por linha.
struct AvLight { int16_t x, y, r0, r1; };
static const int MAX_AV_LIGHTS = 10;
static AvLight avLights[MAX_AV_LIGHTS];
static int nAvLights = 0;
static const uint8_t AV_AMBIENT = 34;   // de 255: o breu ainda deixa ver vultos
static void addAvLight(int x, int y, int r0, int r1) {
  if (nAvLights >= MAX_AV_LIGHTS) return;
  if (x < -r1 || x > SCR_W + r1 || y < -r1 || y > SCR_H + r1) return;
  avLights[nAvLights++] = {(int16_t)x, (int16_t)y, (int16_t)r0, (int16_t)r1};
}
// brilho (0..255) que as luzes dao ao ponto (x, y) da tela
static int avLightAt(int x, int y) {
  int best = AV_AMBIENT;
  for (int k = 0; k < nAvLights; k++) {
    const AvLight& L = avLights[k];
    int dx = x - L.x, dy = y - L.y, d2 = dx * dx + dy * dy;
    int r02 = L.r0 * L.r0, r12 = L.r1 * L.r1;
    if (d2 >= r12) continue;
    int v = d2 <= r02 ? 255
          : 255 - (d2 - r02) * (255 - AV_AMBIENT) / (r12 - r02);
    if (v > best) best = v;
  }
  return best;
}
static void darkTintBuffer(uint16_t* p) {
  uint8_t row[SCR_W];
  for (int y = 0; y < SCR_H; y++) {
    memset(row, AV_AMBIENT, sizeof(row));
    for (int k = 0; k < nAvLights; k++) {
      const AvLight& L = avLights[k];
      int dy = y - L.y, dy2 = dy * dy, r12 = L.r1 * L.r1, r02 = L.r0 * L.r0;
      if (dy2 >= r12) continue;
      int span = r12 - r02 > 0 ? r12 - r02 : 1;
      // (d2 - r02) <= span, entao o produto cabe em 32 bits (sem int64,
      // que e lento no ESP32)
      int inv = ((255 - AV_AMBIENT) << 16) / span;
      int x0 = L.x - L.r1, x1 = L.x + L.r1;
      if (x0 < 0) x0 = 0;
      if (x1 > SCR_W - 1) x1 = SCR_W - 1;
      for (int x = x0; x <= x1; x++) {
        int dx = x - L.x, d2 = dx * dx + dy2;
        if (d2 >= r12) continue;
        int v = d2 <= r02 ? 255 : 255 - (((d2 - r02) * inv) >> 16);
        if (v > row[x]) row[x] = (uint8_t)v;
      }
    }
    uint16_t* q = p + y * SCR_W;
    for (int x = 0; x < SCR_W; x++) {
      uint16_t v = avTint((uint16_t)((q[x] >> 8) | (q[x] << 8)));
      unsigned l = row[x];
      if (l < 255) {
        unsigned r = ((v >> 11) * l) >> 8, g = (((v >> 5) & 63) * l) >> 8,
                 b = ((v & 31) * l) >> 8;
        v = (uint16_t)(r << 11 | g << 5 | b);
      }
      q[x] = (uint16_t)((v >> 8) | (v << 8));
    }
  }
}
static void tintAvesso() {
  if (!useCanvas) return;
  uint16_t* p = (uint16_t*)canvas.getBuffer();
  if (p) darkTintBuffer(p);
}
// o Mudo: alto, curvado, sem boca, bracos compridos ate os joelhos.
// Desenhado antes da escuridao (longe da luz e so um vulto)...
static void drawMudoBody(int x, int y, bool stunned) {
  int sway = stunned ? ((millis() / 40) % 3) - 1 : (int)(sinf(millis() / 420.0f) * 2);
  const uint16_t robe = RGB565(74, 62, 92), robeD = RGB565(42, 34, 56);
  gfx.fillEllipse(x, y + 1, 9, 3, RGB565(4, 4, 6));
  gfx.fillTriangle(x - 8, y, x + 8, y, x + sway, y - 28, C_OUTLINE);
  gfx.fillTriangle(x - 7, y - 1, x + 7, y - 1, x + sway, y - 27, robe);
  gfx.fillTriangle(x, y - 1, x + 7, y - 1, x + sway, y - 27, robeD);
  for (int i = -7; i <= 7; i += 2)  // barra rasgada
    gfx.drawFastVLine(x + i, y - 1, 2 + ((i + 9) % 3), robeD);
  // bracos compridos e dedos finos
  gfx.drawLine(x - 4 + sway, y - 20, x - 9, y - 6, robeD);
  gfx.drawLine(x + 4 + sway, y - 20, x + 9, y - 6, robeD);
  for (int f = -1; f <= 1; f++) {
    gfx.drawLine(x - 9, y - 6, x - 10 + f, y - 2, RGB565(120, 112, 104));
    gfx.drawLine(x + 9, y - 6, x + 10 + f, y - 2, RGB565(120, 112, 104));
  }
  // cabeca lisa, sem rosto, inclinada
  gfx.fillEllipse(x + sway, y - 30, 5, 6, C_OUTLINE);
  gfx.fillEllipse(x + sway, y - 30, 4, 5, RGB565(206, 198, 214));
  gfx.fillEllipse(x + sway + 1, y - 29, 3, 4, RGB565(150, 142, 160));
}
// ...e os olhos depois dela: dois pontos palidos que aparecem no breu
static void drawMudoEyes(int x, int y, bool stunned) {
  if (stunned) return;
  int sway = (int)(sinf(millis() / 420.0f) * 2);
  bool blink = (millis() / 90) % 37 == 0;
  if (blink) return;
  gfx.fillRect(x + sway - 3, y - 31, 2, 1, RGB565(236, 232, 220));
  gfx.fillRect(x + sway + 1, y - 31, 2, 1, RGB565(236, 232, 220));
}
// olhos no escuro: pares que piscam onde a luz nao chega (e somem perto)
static void drawAvessoEyes() {
  int tx0 = (int)(camX / TILE), ty0 = (int)(camY / TILE);
  for (int ty = ty0; ty <= ty0 + SCR_H / TILE + 1; ty++)
    for (int tx = tx0; tx <= tx0 + SCR_W / TILE + 1; tx++) {
      uint16_t h = hash2(tx * 7 + 3, ty * 5 + 1);
      if (h % 17 != 0) continue;
      char c = tileAt(tx, ty);
      if (c != '#' && c != 'A' && c != 'B' && c != '.' && c != ',') continue;
      int sx = tx * TILE + 4 + (h >> 4) % 8 - (int)camX;
      int sy = ty * TILE + 4 + (h >> 7) % 8 - (int)camY;
      if (sx < 6 || sx > SCR_W - 8 || sy < 6 || sy > SCR_H - 8) continue;
      if (avLightAt(sx, sy) > AV_AMBIENT + 8) continue;   // a luz espanta
      unsigned long t = millis() / 100 + (h >> 3);
      if (t % 53 < 6) continue;                            // piscando
      uint16_t ec = (h & 1) ? RGB565(150, 24, 20) : RGB565(170, 150, 60);
      gfx.drawPixel(sx, sy, ec);
      gfx.drawPixel(sx + 3, sy, ec);
    }
}
// chama negra: cada alma acesa la em cima projeta uma sombra de chama aqui
static void drawBlackFlame(int x, int y, float seed) {
  float t = millis() / 260.0f + seed;
  int sw = (int)(sinf(t) * 1.5f);
  gfx.fillTriangle(x - 4, y, x + 4, y, x + sw, y - 10, RGB565(60, 30, 80));
  gfx.fillTriangle(x - 3, y, x + 3, y, x + sw, y - 8, C_OUTLINE);
  gfx.drawPixel(x + sw, y - 11, RGB565(150, 90, 210));
}
// poeira do Avesso: cai para cima, devagar
static void drawAvessoMotes() {
  for (int k = 0; k < 10; k++) {
    int t = (int)((millis() / 45 + k * 37) % (SCR_H + 20));
    int x = (k * 53 + (int)(sinf(millis() / 700.0f + k) * 6)) % SCR_W;
    int y = SCR_H + 10 - t;
    gfx.drawPixel(x, y, k % 3 ? RGB565(150, 150, 170) : RGB565(240, 240, 250));
    if (k % 4 == 0) gfx.drawPixel(x, y + 1, RGB565(90, 90, 110));
  }
}

static bool velaDancing() {  // segredo: parada 12s, a Vela danca sozinha
  return state == ST_PLAY && millis() - lastInputMs > DANCE_AFTER_MS;
}
static void drawPlay() {
  followCam();
  // tremor de tela ao levar dano (so desloca a camera neste quadro)
  float baseCX = camX, baseCY = camY;
  if (millis() < shakeUntil) {
    camX += (float)((int)((millis() / 33) % 3) - 1) * 2.0f;
    camY += (float)((int)((millis() / 47) % 3) - 1) * 2.0f;
  }
  drawWorld();
  // vela do checkpoint: halo extra pulsando
  if (cpCandleTx >= 0) {
    int sx = cpCandleTx * TILE + 8 - (int)camX;
    int sy = cpCandleTy * TILE + 5 - (int)camY;
    if (sx > -20 && sx < SCR_W + 20 && sy > -20 && sy < SCR_H + 20) {
      int pr = 9 + (int)((millis() / 180) % 3);
      gfx.drawCircle(sx, sy, pr, RGB565(120, 82, 30));
    }
  }
  // itens no chao
  for (int i = 0; i < TOTAL_FLAMES; i++) {
    if (flamesMask & (1u << i)) continue;
    int sx = FLAMES[i].tx * TILE + 8 - (int)camX;
    int sy = FLAMES[i].ty * TILE + 10 - (int)camY;
    if (sx > -12 && sx < SCR_W + 12 && sy > -16 && sy < SCR_H + 12)
      drawFlameSoul(sx, sy, (float)i * 1.7f);
  }
  for (int k = 0; k < 2; k++) {
    if (keysMask & (1u << k)) continue;
    int sx = KEY_TILE[k][0] * TILE + 8 - (int)camX;
    int sy = KEY_TILE[k][1] * TILE + 10 - (int)camY;
    if (sx > -16 && sx < SCR_W + 16 && sy > -16 && sy < SCR_H + 16)
      drawKeyItem(sx, sy, k);
  }
  for (int i = 0; i < N_CHESTS; i++) {
    int sx = CHESTS[i].tx * TILE + 8 - (int)camX;
    int sy = CHESTS[i].ty * TILE + 13 - (int)camY;
    if (sx > -16 && sx < SCR_W + 16 && sy > -20 && sy < SCR_H + 16)
      drawChest(sx, sy, chestsMask & (1u << i));
  }
  for (int i = 0; i < MAX_PICKUP; i++) {
    if (!pickups[i].active) continue;
    long left = (long)(pickups[i].until - millis());
    if (left < 1500 && (millis() / 100) % 2) continue;  // pisca sumindo
    int bob = (int)(sinf(millis() / 200.0f + i) * 2.0f);
    drawHeart((int)pickups[i].x - (int)camX,
              (int)pickups[i].y - (int)camY - 4 + bob, true);
  }
  for (int i = 0; i < N_PAGES; i++) {  // memorias no chao
    if (pagesMask & (1u << i)) continue;
    int sx = PAGES[i].tx * TILE + 8 - (int)camX;
    int sy = PAGES[i].ty * TILE + 10 - (int)camY;
    if (sx > -16 && sx < SCR_W + 16 && sy > -16 && sy < SCR_H + 16)
      drawPageItem(sx, sy, (float)i);
  }
  for (int i = 0; i < N_SIGNS; i++) {
    int sx = SIGNS[i].tx * TILE + 8 - (int)camX;
    int sy = SIGNS[i].ty * TILE + 14 - (int)camY;
    if (sx > -16 && sx < SCR_W + 16 && sy > -20 && sy < SCR_H + 16)
      drawSignPost(sx, sy);
  }
  {  // segredos: Fuligem e o patinho
    int sx = CAT_TX * TILE + 8 - (int)camX, sy = CAT_TY * TILE + 12 - (int)camY;
    if (sx > -20 && sx < SCR_W + 20 && sy > -24 && sy < SCR_H + 16)
      drawCat(sx, sy, catPets > 0);
    float dx, dy;
    duckPos(dx, dy);
    sx = (int)dx - (int)camX; sy = (int)dy - (int)camY;
    if (sx > -16 && sx < SCR_W + 16 && sy > -16 && sy < SCR_H + 16)
      drawDuck(sx, sy);
  }
  // entidades ordenadas por Y (quem esta mais ao sul desenha por cima)
  struct Ent { uint8_t kind; int8_t idx; float y; };
  Ent ents[1 + N_NPCS + MAX_GHOST];
  int n = 0;
  ents[n++] = {0, 0, py};
  for (int i = 0; i < N_NPCS; i++)
    ents[n++] = {1, (int8_t)i, (float)(NPCS[i].ty * TILE + 14)};
  for (int i = 0; i < MAX_GHOST; i++)
    if (ghosts[i].alive) ents[n++] = {2, (int8_t)i, ghosts[i].y};
  for (int i = 1; i < n; i++) {
    Ent e = ents[i];
    int j = i - 1;
    while (j >= 0 && ents[j].y > e.y) { ents[j + 1] = ents[j]; j--; }
    ents[j + 1] = e;
  }
  bool hurt = millis() < hurtUntil;
  bool av = inAvesso();
  auto drawVelaNow = [&]() {
    if (hurt && (millis() / 90) % 2 != 0) return;
    bool dance = velaDancing();
    Dir d = dance ? (Dir)((millis() / 260) % 4) : facing;
    int vx0 = (int)px - (int)camX, vy0 = (int)py - (int)camY;
    drawVela(vx0, vy0 - (dance && (millis() / 130) % 2 ? 2 : 0), d,
             walkingNow || dance, hurt);
    if (dance) {  // notinhas musicais subindo
      for (int k = 0; k < 2; k++) {
        int t = (int)((millis() / 60 + k * 14) % 28);
        int nx = vx0 + (k ? 9 : -10) + (int)(sinf(t / 4.0f) * 2);
        int ny = vy0 - 24 - t;
        gfx.fillCircle(nx, ny, 1, C_GOLD);
        gfx.drawFastVLine(nx + 1, ny - 5, 5, C_GOLD);
        gfx.drawPixel(nx + 2, ny - 5, C_GOLD);
      }
    }
  };
  for (int i = 0; i < n; i++) {
    if (ents[i].kind == 0) {
      if (!av) drawVelaNow();   // no Avesso ela vem depois da tinta
    } else if (ents[i].kind == 1) {
      int sx = NPCS[ents[i].idx].tx * TILE + 8 - (int)camX;
      int sy = NPCS[ents[i].idx].ty * TILE + 14 - (int)camY;
      if (sx > -20 && sx < SCR_W + 20 && sy > -24 && sy < SCR_H + 20)
        drawNpcTop(sx, sy, (uint8_t)ents[i].idx);
    } else {
      Ghost& g = ghosts[ents[i].idx];
      int sx = (int)g.x - (int)camX, sy = (int)g.y - (int)camY;
      if (millis() < g.invulnUntil && (millis() / 60) % 2) continue;
      uint8_t fx = 0;
      if (g.guardian && g.mode == GM_WINDUP) fx = 1;
      else if (g.guardian && g.mode == GM_STUN) fx = 2;
      else if (ents[i].idx > GUARDIAN && ents[i].idx < ECO_FIRST) fx = 3;
      else if (ents[i].idx >= ECO_FIRST) fx = 4;   // Reflexo: espelhado
      if (sx > -24 && sx < SCR_W + 24 && sy > -28 && sy < SCR_H + 24)
        drawGhostTop(sx, sy, g.guardian, (float)ents[i].idx * 2.1f, fx,
                     px < g.x - 6 ? -1 : px > g.x + 6 ? 1 : 0);
    }
  }
  if (!av) {   // v0.9.0: morcegos de cripta, poeira e o bando ao fundo
    for (int i = 0; i < N_BATS; i++) {
      if (!bats[i].alive) continue;
      int sx = (int)bats[i].x - (int)camX, sy = (int)bats[i].y - (int)camY;
      if (sx > -14 && sx < SCR_W + 14 && sy > -14 && sy < SCR_H + 24)
        drawBat(sx, sy, BATS[i].y * TILE + 14 - (int)camY, (float)i);
    }
    drawDust();
    drawSkyBats();
    if (ringOn && ghosts[GUARDIAN].alive) {  // v0.10.0: a onda do sino
      float r = ringRadius(millis());
      if (r <= RING_MAX_R) {
        int cx = (int)ringX - (int)camX, cy = (int)ringY - (int)camY;
        uint8_t k = (uint8_t)(220 - (r - RING_R0) * 2.6f);   // apaga ao crescer
        gfx.drawCircle(cx, cy, (int)r, RGB565(k, k * 3 / 4, k / 3));
        gfx.drawCircle(cx, cy, (int)r - 1, RGB565(k, k * 3 / 4, k / 3));
        gfx.drawCircle(cx, cy, (int)r - 3, RGB565(k / 2, k / 3, k / 6));
        if (r > RING_R0 + 8)
          gfx.drawCircle(cx, cy, (int)r - 9, RGB565(k / 3, k / 4, k / 8));
      }
    }
  }
  if (av) {
    // o Avesso: o cenario e os seus moradores ganham as cores do lado
    // de dentro do sino; a Vela e os dobres sao do nosso mundo e ficam
    // com as cores de verdade (desenhados depois da tinta)
    // v0.8.0: e escuro. O Mudo e so um vulto ate a luz chegar nele
    bool mudoVis = mudoVisible();
    bool mudoStun = millis() < mudoStunUntil;
    int mx = (int)mudoX - (int)camX, my = (int)mudoY - (int)camY;
    if (mudoVis) drawMudoBody(mx, my, mudoStun);
    drawAvessoMotes();
    nAvLights = 0;
    float fear = mudoFear();
    int vlx = (int)px - (int)camX, vly = (int)py - (int)camY - 8;
    addAvLight(vlx, vly, 22 + (int)((millis() / 120) % 3), (int)(84 - fear * 30));
    if (millis() < novaUntil)
      addAvLight((int)novaX - (int)camX, (int)novaY - (int)camY - 8, 34, 70);
    {  // velas negras e fendas tambem dao um pouco de luz
      int tx0 = (int)(camX / TILE) - 1, ty0 = (int)(camY / TILE) - 1;
      for (int ty = ty0; ty <= ty0 + SCR_H / TILE + 2; ty++)
        for (int tx = tx0; tx <= tx0 + SCR_W / TILE + 2; tx++) {
          char c = tileAt(tx, ty);
          int sx = tx * TILE + 8 - (int)camX, sy = ty * TILE - (int)camY;
          if (c == 'C') addAvLight(sx, sy + 4, 3, 30);
          else if (c == 'Q') addAvLight(sx, sy + 9, 5, 38);
        }
    }
    for (int i = 0; i < N_DOBRES; i++)
      if (!(dobresMask & (1u << i)))
        addAvLight(DOBRE_TILE[i][0] * TILE + 8 - (int)camX,
                   DOBRE_TILE[i][1] * TILE + 4 - (int)camY, 4, 30);
    tintAvesso();
    drawAvessoEyes();
    for (int i = 0; i < TOTAL_FLAMES; i++) {  // a sombra de cada alma acesa
      if (!(flamesMask & (1u << i))) continue;
      int sx = (MAP_W - 1 - FLAMES[i].tx) * TILE + 8 - (int)camX;
      int sy = (FLAMES[i].ty + AV_Y0) * TILE + 12 - (int)camY;
      if (sx > -12 && sx < SCR_W + 12 && sy > -16 && sy < SCR_H + 12)
        drawBlackFlame(sx, sy, (float)i * 1.3f);
    }
    for (int i = 0; i < N_DOBRES; i++) {
      if (dobresMask & (1u << i)) continue;
      int sx = DOBRE_TILE[i][0] * TILE + 8 - (int)camX;
      int sy = DOBRE_TILE[i][1] * TILE + 10 - (int)camY;
      if (sx > -16 && sx < SCR_W + 16 && sy > -16 && sy < SCR_H + 16)
        drawDobreItem(sx, sy, (float)i * 1.9f);
    }
    if (mudoVis) drawMudoEyes(mx, my, mudoStun);
    drawVelaNow();
    if (fear > 0.55f && (millis() / 280) % 2 == 0) {  // a borda sangra
      uint16_t bc = RGB565(110, 10, 14);
      int w = 2 + (int)((fear - 0.55f) * 10);
      gfx.fillRect(0, 0, SCR_W, w, bc);
      gfx.fillRect(0, SCR_H - w, SCR_W, w, bc);
      gfx.fillRect(0, 0, w, SCR_H, bc);
      gfx.fillRect(SCR_W - w, 0, w, SCR_H, bc);
    }
  }
  int vx = (int)px - (int)camX, vy = (int)py - (int)camY;
  // capa de cinzas: rastro de cinza atras da Vela no dash
  if (millis() < dashUntil) {
    for (int k = 1; k <= 3; k++) {
      int tx = vx - (int)(dashDx * k * 7), ty = vy - 8 - (int)(dashDy * k * 7);
      gfx.fillCircle(tx, ty, 4 - k, RGB565(96 - k * 14, 92 - k * 14, 88 - k * 14));
    }
  }
  // arco do ataque com a chama
  if (millis() < swingUntil) {
    int sy = vy - 8;
    int dx = facing == DIR_LEFT ? -14 : facing == DIR_RIGHT ? 14 : 0;
    int dy = facing == DIR_UP ? -14 : facing == DIR_DOWN ? 12 : 0;
    gfx.fillCircle(vx + dx, sy + dy, 5, C_FLAME2);
    gfx.fillCircle(vx + dx, sy + dy, 2, C_BONE);
  }
  // ataque carregado: anel juntando chama em volta da Vela
  if (aCharging && heldA && !heldB) {
    unsigned long held = millis() - aDownMs;
    if (held > 220) {
      unsigned long need = chargeMs();
      bool full = held >= need;
      int r = full ? 15 : 6 + (int)((held - 220) * 9 / (need - 220));
      uint16_t c = full ? ((millis() / 80) % 2 ? C_FLAME2 : C_BONE) : C_FLAME2;
      gfx.drawCircle(vx, vy - 8, r, c);
      for (int k = 0; k < 4; k++) {
        float a = millis() / 120.0f + k * 1.571f;
        gfx.fillCircle(vx + (int)(cosf(a) * r), vy - 8 + (int)(sinf(a) * r),
                       1, C_BONE);
      }
    }
  }
  // explosao da chama (ataque carregado solto)
  if (millis() < novaUntil) {
    int nx = (int)novaX - (int)camX, ny = (int)novaY - (int)camY - 8;
    int r = 40 - (int)((novaUntil - millis()) * 30 / 320);
    gfx.drawCircle(nx, ny, r, C_FLAME2);
    gfx.drawCircle(nx, ny, r - 2, C_GOLD);
    gfx.drawCircle(nx, ny, r - 5, RGB565(120, 70, 24));
  }
  updateParticles();
  camX = baseCX; camY = baseCY;
  // flash vermelho no primeiro instante do dano
  if (hurt && hurtUntil - millis() > 1150) {
    gfx.drawRect(0, 0, SCR_W, SCR_H, C_BLOOD);
    gfx.drawRect(1, 1, SCR_W - 2, SCR_H - 2, C_BLOOD);
  }
  // HUD: coracoes (cheios/vazios), almas, chaves, bota, bateria
  int hudW = 8 + maxLives * 10 + 78 + (keysMask ? 16 : 0) + (hasBoot ? 10 : 0) +
             (hasCape() ? 10 : 0) + (hasBadalo ? 9 : 0);
  gfx.fillRoundRect(2, 2, hudW, 14, 4, RGB565(6, 7, 8));
  for (int i = 0; i < maxLives; i++)
    drawHeart(10 + i * 10, 8, i < lives);
  int hx = 8 + maxLives * 10 + 2;
  gfx.setTextDatum(middle_left);
  gfx.setTextSize(1);
  char buf[40];
  snprintf(buf, sizeof(buf), TR("almas %d/%d", "souls %d/%d"), flamesTotal(), TOTAL_FLAMES);
  gfx.setTextColor(C_FLAME);
  gfx.drawString(buf, hx, 9);
  hx += 76;
  if (keysMask) {  // chavinhas
    for (int k = 0; k < 2; k++) {
      if (!(keysMask & (1u << k))) continue;
      gfx.drawCircle(hx + 2, 7, 2, k == 0 ? C_BONE_D : C_GOLD);
      gfx.drawFastHLine(hx + 4, 7, 4, k == 0 ? C_BONE_D : C_GOLD);
      gfx.drawFastVLine(hx + 7, 7, 3, k == 0 ? C_BONE_D : C_GOLD);
      hx += 8;
    }
  }
  if (hasBoot) {  // bota de osso
    gfx.fillRect(hx + 1, 4, 3, 6, C_BONE);
    gfx.fillRect(hx + 1, 9, 6, 2, C_BONE);
    hx += 10;
  }
  if (hasCape()) {  // capa de cinzas (v0.9.0): acesa quando o dash esta pronto
    uint16_t cc = millis() >= dashReadyMs ? RGB565(150, 146, 140) : RGB565(70, 68, 66);
    gfx.fillTriangle(hx + 1, 12, hx + 7, 12, hx + 4, 3, cc);
    gfx.drawFastHLine(hx + 2, 4, 5, C_BONE_D);
    hx += 10;
  }
  if (hasBadalo) {  // badalo do sino (v0.7.0)
    gfx.drawFastVLine(hx + 3, 3, 5, C_MUTED);
    gfx.fillCircle(hx + 3, 9, 2, C_GOLD);
  }
  if (inAvesso() && !hasBadalo) {  // v0.10.0: a busca do Avesso a vista
    snprintf(buf, sizeof(buf), TR("dobres %d/%d", "tolls %d/%d"), dobresTotal(), N_DOBRES);
    gfx.fillRoundRect(2, 17, 72, 11, 3, RGB565(6, 7, 8));
    gfx.drawCircle(9, 22, 3, RGB565(150, 90, 210));
    gfx.drawPixel(9, 22, C_GOLD);
    gfx.setTextColor(RGB565(196, 170, 230));
    gfx.drawString(buf, 15, 23);
  }
  gfx.fillRoundRect(SCR_W - 22, 2, 20, 11, 3, RGB565(6, 7, 8));
  drawBattery(SCR_W - 20, 4);
  // barra de vida do Guardiao na luta
  if (guardianFightOn()) {
    const Ghost& g = ghosts[GUARDIAN];
    bool canHurt = flamesTotal() >= FLAMES_FOR_THRONE;
    gfx.fillRoundRect(50, SCR_H - 14, 140, 11, 3, RGB565(6, 7, 8));
    gfx.setTextDatum(middle_left);
    gfx.setTextColor(C_GOLD);
    gfx.drawString(TR("GUARDIAO", "GUARDIAN"), 54, SCR_H - 8);
    for (int i = 0; i < GUARDIAN_HP; i++) {
      int bx = 108 + i * 26;
      gfx.drawRect(bx, SCR_H - 12, 24, 7, C_BONE_D);
      if (i < g.hp)
        gfx.fillRect(bx + 1, SCR_H - 11, 22, 5, canHurt ? C_BLOOD : C_MUTED);
    }
  }
  if (millis() < toastUntil) {
    gfx.setTextDatum(middle_center);
    int tw = gfx.textWidth(toast) + 12;
    if (tw > 232) tw = 232;
    gfx.fillRoundRect(120 - tw / 2, 18, tw, 14, 4, RGB565(6, 7, 8));
    gfx.drawRoundRect(120 - tw / 2, 18, tw, 14, 4, RGB565(48, 40, 26));
    gfx.setTextColor(C_GOLD);
    gfx.drawString(toast, 120, 25);
  }
}

static const char* deathSub() {
  if (deaths == 13) return TR("A cripta ja sabe o seu nome.", "The crypt knows your name now.");  // segredo
  return cpX > 0 ? TR("Voce renasce na ultima vela.", "You respawn at the last candle.")
                 : TR("Mas a cripta espera voce.", "But the crypt waits for you.");
}
static void drawMessage(const char* title, const char* sub, uint16_t col) {
  camX = px - SCR_W / 2; camY = py - SCR_H / 2; clampCam();
  drawWorld();
  drawVela(120, 78, DIR_DOWN, false, false);
  gfx.setTextDatum(middle_center);
  gfx.setTextSize(2);
  gfx.setTextColor(C_BLACK);
  gfx.drawString(title, 121, 31);
  gfx.setTextColor(col);
  gfx.drawString(title, 120, 30);
  gfx.setTextSize(1);
  gfx.setTextColor(C_BONE);
  gfx.drawString(sub, 120, 98);
  gfx.drawString(TR("BtnA continua", "BtnA continue"), 120, 118);
}

// ---------- Logica ----------
static float dist2(float ax, float ay, float bx, float by) {
  float dx = ax - bx, dy = ay - by;
  return dx * dx + dy * dy;
}
static void facingVec(float& dx, float& dy) {
  dx = facing == DIR_LEFT ? -1 : facing == DIR_RIGHT ? 1 : 0;
  dy = facing == DIR_UP ? -1 : facing == DIR_DOWN ? 1 : 0;
}
static void faceToward(float tx, float ty) {
  float dx = tx - px, dy = ty - py;
  if (fabsf(dx) > fabsf(dy)) facing = dx > 0 ? DIR_RIGHT : DIR_LEFT;
  else facing = dy > 0 ? DIR_DOWN : DIR_UP;
}

static void respawn() {
  lives = maxLives;
  resetGhosts();
  mudoOn = false;   // o Mudo volta para o canto dele
  if (cpX > 0) {  // checkpoint: renasce na ultima vela acesa
    px = cpX; py = cpY;
    curZone = zoneAt(px, py);
    curRegion = regionAt(px, py);
    camX = px - SCR_W / 2; camY = py - SCR_H / 2; clampCam();
  } else {
    placeAtZone(curZone);
  }
  hurtUntil = millis() + 1100;  // respiro ao renascer (pisca, sem dano)
  state = ST_PLAY;
  saveProgress();
}

static void hurtPlayer(float fromX, float fromY) {
  if (millis() < hurtUntil || millis() < dashUntil) return;   // o dash atravessa
  lives--;
  hurtUntil = millis() + 1300;
  shakeUntil = millis() + 260;
  aCharging = false;
  sfxPlay(SFX_HURT);
  burst(px, py - 8, C_BLOOD, 6);
  // empurrao para longe do perigo
  float dx = px - fromX, dy = py - fromY;
  float len = sqrtf(dx * dx + dy * dy);
  if (len < 0.1f) { dx = 0; dy = 1; len = 1; }
  float nx = px + dx / len * 14, ny = py + dy / len * 14;
  if (boxFree(nx, py)) px = nx;
  if (boxFree(px, ny)) py = ny;
  if (lives <= 0) {
    deaths++;
    state = ST_DEAD;
    stateMs = millis();
    playFanfare(SONG_FAN_DEATH);
  }
}

static void spawnHeart(float x, float y) {
  for (int i = 0; i < MAX_PICKUP; i++) {
    if (pickups[i].active) continue;
    pickups[i] = {x, y, millis() + 9000, true};
    return;
  }
}

// Guardiao (v0.4.0): leva dano so com 8+ almas; 3 golpes; invoca
// fantasmas ao perder vida. Fantasma comum: um golpe liberta.
static void damageGhost(int i, bool fromNova) {
  Ghost& g = ghosts[i];
  if (!g.alive || millis() < g.invulnUntil) return;
  if (g.guardian) {
    if (flamesTotal() < FLAMES_FOR_THRONE) {
      if (millis() - guardianMsgMs > 1500) {
        guardianMsgMs = millis();
        char buf[44];
        snprintf(buf, sizeof(buf), TR("Imune! Precisa de %d almas (tem %d)", "Immune! Needs %d souls (has %d)"),
                 FLAMES_FOR_THRONE, flamesTotal());
        showToast(buf);
      }
      sfxPlay(SFX_GUARDIAN_HIT);
      burst(g.x, g.y - 8, C_GHOST, 5);
      g.invulnUntil = millis() + 400;
      return;
    }
    g.hp--;
    g.invulnUntil = millis() + 700;
    shakeUntil = millis() + 200;
    sfxPlay(SFX_GUARDIAN_HIT);
    burst(g.x, g.y - 8, C_EYE, 8);
    // empurrao para longe da Vela e fica atordoado
    float dx = g.x - px, dy = g.y - py;
    float len = sqrtf(dx * dx + dy * dy);
    if (len > 0.1f) {
      float nx = g.x + dx / len * 18, ny = g.y + dy / len * 18;
      if (boxFree(nx, g.y)) g.x = nx;
      if (boxFree(g.x, ny)) g.y = ny;
    }
    g.mode = GM_STUN;
    g.modeUntil = millis() + 900;
    if (g.hp <= 0) {
      g.alive = false;
      burst(g.x, g.y - 8, C_GOLD, 16);
      burst(g.x, g.y - 8, C_GHOST, 12);
      playFanfare(SONG_FAN_BOSS);
      showToast(TR("O Guardiao recuou! O altar espera", "Guardian fell back! Altar waits"));
      for (int k = GUARDIAN + 1; k < ECO_FIRST; k++) ghosts[k].alive = false;
      openScriptDialog(SC_GUARDIAN, C_GOLD);  // ele finalmente fala
    } else {
      // invoca um fantasma de sangue a cada golpe sofrido
      int k = GUARDIAN + (GUARDIAN_HP - g.hp);
      if (k < ECO_FIRST) {
        Ghost& m = ghosts[k];
        m.x = m.hx = g.x + (k % 2 ? -26 : 26);
        m.y = m.hy = g.y + 10;
        if (!boxFree(m.x, m.y)) { m.x = m.hx = g.x; m.y = m.hy = g.y + 20; }
        m.alive = true; m.hp = 1; m.dir = DIR_DOWN;
        m.invulnUntil = millis() + 500;
        burst(m.x, m.y - 8, C_BLOOD, 8);
      }
      showToast(g.hp == 2 ? TR("O Guardiao chama os mortos!", "The Guardian calls the dead!")
                          : TR("Mais um golpe!", "One more hit!"));
    }
    return;
  }
  g.alive = false;
  sfxPlay(SFX_GHOST_FREED);
  burst(g.x, g.y - 8, C_GHOST, 10);
  if (partyMode) {  // segredo: confete
    burst(g.x - 4, g.y - 12, RGB565(200, 60, 120), 5);
    burst(g.x + 4, g.y - 12, RGB565(70, 150, 210), 5);
    burst(g.x, g.y - 16, RGB565(230, 200, 60), 5);
  }
  if (!fromNova) showToast(i >= ECO_FIRST ? TR("Reflexo desfeito!", "Mirror undone!")
                                    : TR("Fantasma libertado!", "Ghost set free!"));
  // as vezes deixa um coracao quando a Vela esta ferida
  if (lives < maxLives && ((millis() / 16 + i) % 3) == 0)
    spawnHeart(g.x, g.y);
}

// alvo mais perto para a mira automatica (NPC, placa, bau, fantasma)
static bool nearestTarget(float& tx, float& ty) {
  float best = 26.0f * 26.0f;
  bool found = false;
  auto consider = [&](float x, float y) {
    float d = dist2(px, py, x, y);
    if (d < best) { best = d; tx = x; ty = y; found = true; }
  };
  for (int i = 0; i < N_NPCS; i++)
    consider(NPCS[i].tx * TILE + 8, NPCS[i].ty * TILE + 12);
  for (int i = 0; i < N_SIGNS; i++)
    consider(SIGNS[i].tx * TILE + 8, SIGNS[i].ty * TILE + 12);
  if (!gateOpen) consider(LEVER_TX * TILE + 8, LEVER_TY * TILE + 8);
  for (int i = 0; i < 3; i++) consider(TOMBS[i].tx * TILE + 8, TOMBS[i].ty * TILE + 8);
  consider(CAT_TX * TILE + 8, CAT_TY * TILE + 10);
  {
    float dx, dy;
    duckPos(dx, dy);
    consider(dx, dy);
  }
  for (int i = 0; i < N_CHESTS; i++)
    if (!(chestsMask & (1u << i)))
      consider(CHESTS[i].tx * TILE + 8, CHESTS[i].ty * TILE + 10);
  for (int i = 0; i < MAX_GHOST; i++)
    if (ghosts[i].alive) consider(ghosts[i].x, ghosts[i].y);
  for (int i = 0; i < N_BATS; i++)
    if (bats[i].alive) consider(bats[i].x, bats[i].y + 8);
  return found;
}

static bool npcProgressed(int i) {
  if (i == 0) return keysMask & 1;
  if (i == 1) return keysMask & 2;
  if (i == 2) return flamesTotal() >= FLAMES_FOR_THRONE;
  if (i == 3) return gateOpen;
  if (i == 5) return hasBadalo;
  return pagesTotal() >= N_PAGES;
}
static const char* const* npcLines(int i) {
  if (isEn()) return npcProgressed(i) ? NPC_AFTER_EN[i] : NPCS_EN[i].lines;
  return npcProgressed(i) ? NPC_AFTER[i] : NPCS[i].lines;
}

static void openChest(int i) {
  chestsMask |= (1u << i);
  const ChestDef& c = CHESTS[i];
  if (c.reward == RW_HEART) {
    if (maxLives < MAX_LIVES) maxLives++;
    lives = maxLives;
  } else if (c.reward == RW_BOOT) {
    hasBoot = true;
  }   // RW_CAPE: o bit do bau ja e a capa (hasCape)
  sfxPlay(SFX_CHEST);
  burst(c.tx * TILE + 8, c.ty * TILE + 4, C_GOLD, 12);
  showToast(chestMsg(i));
  saveProgress();
}

// BtnA: mira no alvo mais perto, depois interage se houver algo na
// frente; senao, ataca. Retorna true se interagiu (sem ataque).
static bool interactOrAttack() {
  float tx, ty;
  if (nearestTarget(tx, ty)) faceToward(tx, ty);
  float fx, fy;
  facingVec(fx, fy);
  float frontX = px + fx * 14, frontY = py + fy * 14;
  // Sombra do Sineiro (v0.7.0): com os 3 dobres, devolve o badalo
  {
    const NpcDef& sb = NPCS[N_NPCS - 1];
    float nx = sb.tx * TILE + 8, ny = sb.ty * TILE + 12;
    if (!hasBadalo && dobresTotal() >= N_DOBRES &&
        (dist2(frontX, frontY, nx, ny) < 20 * 20 || dist2(px, py, nx, ny) < 16 * 16)) {
      hasBadalo = true;
      playFanfare(SONG_FAN_KEY);
      burst(nx, ny - 14, C_GOLD, 14);
      showToast(TR("Badalo do sino! A chama carrega rapido", "Bell clapper! Flame charges faster"));
      saveProgress();
      openScriptDialog(SC_BADALO, C_GOLD);
      return true;
    }
  }
  // NPCs
  for (int i = 0; i < N_NPCS; i++) {
    float nx = NPCS[i].tx * TILE + 8, ny = NPCS[i].ty * TILE + 12;
    if (dist2(frontX, frontY, nx, ny) < 20 * 20 ||
        dist2(px, py, nx, ny) < 16 * 16) {
      openDialog(TR(NPCS[i].name, NPCS_EN[i].title), npcLines(i), 4, C_FLAME, (int8_t)(i * 2));
      sfxPlay(SFX_DIALOG, (int8_t)(i * 2));
      return true;
    }
  }
  // placas
  for (int i = 0; i < N_SIGNS; i++) {
    float nx = SIGNS[i].tx * TILE + 8, ny = SIGNS[i].ty * TILE + 12;
    if (dist2(frontX, frontY, nx, ny) < 20 * 20) {
      openDialog(TR(SIGNS[i].title, SIGNS_EN[i].title), TR(SIGNS[i].lines, SIGNS_EN[i].lines), 4, C_GOLD, 0);
      sfxPlay(SFX_SIGN);
      return true;
    }
  }
  // segredos: lapides falantes, o gato e o patinho
  for (int i = 0; i < 3; i++) {
    float nx = TOMBS[i].tx * TILE + 8, ny = TOMBS[i].ty * TILE + 8;
    if (dist2(frontX, frontY, nx, ny) < 16 * 16) {
      openDialog(TR(TOMBS[i].title, TOMBS_EN[i].title), TR(TOMBS[i].lines, TOMBS_EN[i].lines), 4, C_BONE_D, -4);
      sfxPlay(SFX_SIGN);
      findEgg(EGG_TOMB0 + i, TR("Lapide falante", "Talking grave"));
      return true;
    }
  }
  {
    float cx = CAT_TX * TILE + 8, cy = CAT_TY * TILE + 10;
    if (dist2(frontX, frontY, cx, cy) < 18 * 18 || dist2(px, py, cx, cy) < 16 * 16) {
      sfxPlay(SFX_PURR);
      burst(cx - 4, cy - 10, C_BLOOD, 3);  // coracaozinho
      if (catPets < CAT_PETS) catPets++;
      if (catPets == CAT_PETS && !(eggsMask & (1u << EGG_CAT))) {
        lives = maxLives;                  // nove carinhos: vida cheia
        findEgg(EGG_CAT, TR("Fuligem gostou de voce!", "Soot likes you!"));
      } else if (catPets >= CAT_PETS) {
        showToast(TR("Fuligem ronrona alto", "Soot purrs loudly"));
      } else {
        char buf[32];
        snprintf(buf, sizeof(buf), TR("Fuligem ronrona... %d/%d", "Soot purrs... %d/%d"), catPets, CAT_PETS);
        showToast(buf);
      }
      return true;
    }
  }
  {
    float dx, dy;
    duckPos(dx, dy);
    if (dist2(frontX, frontY, dx, dy) < 24 * 24 || dist2(px, py, dx, dy) < 34 * 34) {
      sfxPlay(SFX_QUACK);
      burst(dx, dy - 4, RGB565(70, 96, 102), 6);
      findEgg(EGG_DUCK, TR("QUACK. Ele te julga.", "QUACK. It judges you."));
      return true;
    }
  }
  // alavanca das catacumbas: abre o atalho para o cemiterio
  {
    float lx = LEVER_TX * TILE + 8, ly = LEVER_TY * TILE + 8;
    if (dist2(frontX, frontY, lx, ly) < 18 * 18 ||
        dist2(px, py, lx, ly) < 20 * 20) {
      if (!gateOpen) {
        gateOpen = true;
        sfxPlay(SFX_DOOR_OPEN);
        shakeUntil = millis() + 300;
        burst(lx, ly - 4, C_BONE_D, 8);
        saveProgress();
        openScriptDialog(SC_LEVER, C_BONE_D);
      } else {
        showToast(TR("A alavanca ja esta puxada", "The lever is already pulled"));
        sfxPlay(SFX_LOCKED);
      }
      return true;
    }
  }
  // baus
  for (int i = 0; i < N_CHESTS; i++) {
    if (chestsMask & (1u << i)) continue;
    float cx = CHESTS[i].tx * TILE + 8, cy = CHESTS[i].ty * TILE + 10;
    if (dist2(frontX, frontY, cx, cy) < 18 * 18 ||
        dist2(px, py, cx, cy) < 16 * 16) {
      openChest(i);
      return true;
    }
  }
  // altar do trono (com o Guardiao vivo, BtnA continua sendo ataque)
  float ax = 60 * TILE + 8, ay = 20 * TILE + 8;
  bool guardianNear = ghosts[GUARDIAN].alive &&
      dist2(px, py, ghosts[GUARDIAN].x, ghosts[GUARDIAN].y) < 60 * 60;
  if (dist2(px, py, ax, ay) < 30 * 30 && !guardianNear) {
    if (flamesTotal() < FLAMES_FOR_THRONE) {
      char buf[44];
      snprintf(buf, sizeof(buf), TR("O altar pede %d almas (voce: %d)", "The altar asks %d souls (you: %d)"),
               FLAMES_FOR_THRONE, flamesTotal());
      showToast(buf);
      sfxPlay(SFX_ALTAR_DENIED);
    } else if (ghosts[GUARDIAN].alive) {
      showToast(TR("O Guardiao protege o altar!", "The Guardian guards the altar!"));
      sfxPlay(SFX_ALTAR_DENIED);
    } else {
      finished = true;
      if (flamesTotal() >= TOTAL_FLAMES) finishedTrue = true;
      achRefresh(true);   // avisadas na volta ao jogo
      saveProgress();
      // tema do final assume (desiredSong); 14 almas = final verdadeiro,
      // e com as 6 memorias o Sineiro ganha o epilogo
      // e com o badalo devolvido (v0.7.0) o sino toca inteiro
      startCutscene(!finishedTrue ? &SC_OUTRO
                    : hasBadalo ? &SC_OUTRO_BELL
                    : pagesTotal() >= N_PAGES ? &SC_EPILOGUE : &SC_OUTRO_TRUE,
                    true);
      if (finishedTrue) sfxPlay(SFX_BELL);  // o sino da torre
      return true;
    }
    return true;
  }
  // ataque com a chama
  swingUntil = millis() + 180;
  sfxPlay(SFX_ATTACK);
  for (int i = 0; i < MAX_GHOST; i++) {
    if (!ghosts[i].alive) continue;
    float gx = ghosts[i].x, gy = ghosts[i].y;
    float reach = ghosts[i].guardian ? 30 : 26;
    if (dist2(frontX, frontY - 6, gx, gy - 6) < reach * reach)
      damageGhost(i, false);
  }
  hitMudo(frontX, frontY, false);
  if (hitBats(frontX, frontY - 8, 18)) showToast(TR("Morcego espantado!", "Bat scared off!"));
  return false;
}

// ataque carregado: explosao de chama em volta da Vela
static void releaseNova() {
  novaX = px; novaY = py;
  novaUntil = millis() + 320;
  sfxPlay(SFX_NOVA);
  burst(px, py - 8, C_FLAME2, 14);
  int freed = 0;
  for (int i = 0; i < MAX_GHOST; i++) {
    if (!ghosts[i].alive) continue;
    float nr = hasBadalo ? 50.0f : 42.0f;   // o badalo faz a chama ir mais longe
    if (dist2(px, py - 6, ghosts[i].x, ghosts[i].y - 6) < nr * nr) {
      bool wasAlive = ghosts[i].alive && !ghosts[i].guardian;
      damageGhost(i, true);
      if (wasAlive && !ghosts[i].alive) freed++;
    }
  }
  hitMudo(px, py, true);
  hitBats(px, py - 8, hasBadalo ? 54.0f : 46.0f);
  if (freed > 1) {
    char buf[44];
    snprintf(buf, sizeof(buf), TR("%d fantasmas libertados!", "%d ghosts set free!"), freed);
    showToast(buf);
  } else if (freed == 1) {
    showToast(TR("Fantasma libertado!", "Ghost set free!"));
  }
}

// passos (v0.10.0): o chao muda o som. Grama abafa, ponte de madeira
// estala mais agudo, pedra da cripta ecoa; no Avesso tudo soa mais grave
static int8_t stepPitch() {
  char c = tileAt((int)(px / TILE), (int)(py / TILE));
  int8_t p = 0;
  switch (c) {
    case ',': p = -3; break;           // grama
    case '+': p = 0; break;            // trilha
    case '=': p = 5; break;            // ponte
    case 'b': case 'B': p = -1; break; // lajes e tumbas
    default: p = 2; break;             // pedra da cripta e da vila
  }
  if (inAvesso()) p -= 6;
  return p;
}
// onda do sino (v0.10.0): com 1 de vida, cada investida termina num
// toque surdo do sino que se espalha em anel
static void startRing(const Ghost& g) {
  if (g.hp != 1) return;
  ringOn = true;
  ringStartMs = millis();
  ringX = g.x; ringY = g.y;
  sfxPlay(SFX_RING);
}
static void updateGuardian(Ghost& g) {
  unsigned long now = millis();
  float d2 = dist2(px, py, g.x, g.y);
  bool engaged = curRegion == 8 && d2 < 150 * 150;
  float vx = 0, vy = 0;
  switch (g.mode) {
    case GM_FLOAT:
      if (engaged) {  // persegue devagar
        float len = sqrtf(d2);
        if (len > 4) { vx = (px - g.x) / len * 0.55f; vy = (py - g.y) / len * 0.55f; }
        if (now >= g.modeUntil && d2 < 120 * 120) {
          g.mode = GM_WINDUP;            // carrega a investida (aviso)
          g.modeUntil = now + 650;
          float l = len > 0.1f ? len : 1;
          g.dvx = (px - g.x) / l * 3.1f;
          g.dvy = (py - g.y) / l * 3.1f;
          sfxPlay(SFX_BOSS_WINDUP);
        }
      } else if (dist2(g.x, g.y, g.hx, g.hy) > 4) {  // volta ao trono
        float len = sqrtf(dist2(g.x, g.y, g.hx, g.hy));
        vx = (g.hx - g.x) / len * 0.55f;
        vy = (g.hy - g.y) / len * 0.55f;
        g.modeUntil = now + 1500;
      }
      break;
    case GM_WINDUP:
      if (now >= g.modeUntil) { g.mode = GM_DASH; g.modeUntil = now + 430; }
      break;
    case GM_DASH:
      vx = g.dvx; vy = g.dvy;
      if (now >= g.modeUntil) {
        g.mode = GM_STUN; g.modeUntil = now + 650;
        startRing(g);
      }
      break;
    case GM_STUN:  // cansado: a janela para golpear
      if (now >= g.modeUntil) {
        g.mode = GM_FLOAT;
        g.modeUntil = now + (g.hp >= 3 ? 2400 : g.hp == 2 ? 1900 : 1400);
      }
      break;
  }
  bool hitWall = false;
  if (boxFree(g.x + vx, g.y)) g.x += vx; else hitWall = true;
  if (boxFree(g.x, g.y + vy)) g.y += vy; else hitWall = true;
  // nunca sai do salao do trono
  const float minX = 55 * TILE + 8, maxX = 62 * TILE + 8;
  if (g.x < minX) { g.x = minX; hitWall = true; }
  if (g.x > maxX) { g.x = maxX; hitWall = true; }
  if (g.mode == GM_DASH && hitWall) {  // bateu na parede: tonto
    g.mode = GM_STUN;
    g.modeUntil = now + 1000;
    shakeUntil = now + 160;
    sfxPlay(SFX_GUARDIAN_HIT);
    startRing(g);
  }
  if (d2 < 15 * 15 && g.mode != GM_STUN) hurtPlayer(g.x, g.y);
  // a onda so machuca na borda: quem ficou perto do Guardiao esta
  // dentro dela; quem fugiu leva, a nao ser que atravesse com o dash
  if (ringOn) {
    float r = ringRadius(now);
    if (r > RING_MAX_R) ringOn = false;
    else if (fabsf(sqrtf(dist2(px, py, ringX, ringY)) - r) < RING_BAND)
      hurtPlayer(ringX, ringY);
  }
}

// Reflexo (v0.7.0): nao persegue; anda o passo da Vela espelhado
// (para cima quando ela sobe, para a esquerda quando ela vai a direita).
// Parada, ele volta devagar para casa. So existe dentro do Avesso.
static void updateEco(Ghost& g) {
  if (!inAvesso()) return;
  float vx = -stepDx * 0.9f, vy = stepDy * 0.9f;
  if (stepDx == 0 && stepDy == 0) {
    float d = sqrtf(dist2(g.x, g.y, g.hx, g.hy));
    if (d > 3) { vx = (g.hx - g.x) / d * 0.35f; vy = (g.hy - g.y) / d * 0.35f; }
  }
  if (boxFree(g.x + vx, g.y)) g.x += vx;
  if (boxFree(g.x, g.y + vy)) g.y += vy;
  if (dist2(px, py, g.x, g.y) < 13 * 13 && millis() >= g.invulnUntil)
    hurtPlayer(g.x, g.y);
}

// o Mudo (v0.8.0): nasce no canto do Avesso mais longe da Vela e anda
// reto ate ela, atravessando paredes. Fora da tela ele corre. Encostar
// tira 1 vida e ele some por uns segundos. Golpe comum so o faz tremer;
// a chama cheia (explosao) o empurra e o deixa parado.
static void spawnMudo() {
  float best = -1;
  for (int k = 0; k < 4; k++) {
    float x = MUDO_LAIR[k][0] * TILE + 8, y = MUDO_LAIR[k][1] * TILE + 12;
    float d = dist2(px, py, x, y);
    if (d > best) { best = d; mudoX = x; mudoY = y; }
  }
  mudoOn = true;
}
static void updateMudo() {
  if (!mudoActive()) { mudoOn = false; return; }
  unsigned long now = millis();
  if (!mudoOn) { spawnMudo(); mudoGoneUntil = now + 2500; return; }
  if (now < mudoGoneUntil) return;
  float fear = mudoFear();
  if (fear > 0.05f && now >= mudoBeatMs) {   // o coracao da Vela
    sfxPlay(SFX_HEARTBEAT);
    mudoBeatMs = now + 1150 - (unsigned long)(fear * 750);
  }
  if (now < mudoStunUntil) return;
  float dx = px - mudoX, dy = py - mudoY;
  float d = sqrtf(dx * dx + dy * dy);
  bool onScreen = fabsf(dx) < SCR_W / 2 + 24 && fabsf(dy) < SCR_H / 2 + 36;
  float v = onScreen ? MUDO_V : MUDO_V_FAR;
  if (d > 1) { mudoX += dx / d * v; mudoY += dy / d * v; }
  if (d < 12 && now >= hurtUntil) {
    hurtPlayer(mudoX, mudoY);
    sfxPlay(SFX_MUDO);
    burst(mudoX, mudoY - 20, RGB565(60, 30, 80), 10);
    spawnMudo();
    mudoGoneUntil = now + 4500;
  }
}
// morcegos de cripta (v0.9.0): vao e voltam na faixa deles, subindo e
// descendo em senoide; perto da Vela mergulham um pouco na direcao dela
static void updateBats() {
  unsigned long now = millis();
  for (int i = 0; i < N_BATS; i++) {
    Bat& b = bats[i];
    const BatDef& D = BATS[i];
    if (!b.alive) {   // volta quando a Vela esta longe
      if (now >= b.respawnAt && dist2(px, py, b.x, b.y) > 170 * 170) {
        b.alive = true;
        b.x = (D.x0 + (D.x1 - D.x0) * 0.5f) * TILE + 8;
      }
      continue;
    }
    b.x += b.dir * 0.95f;
    if (b.x < D.x0 * TILE + 8) { b.x = D.x0 * TILE + 8; b.dir = 1; }
    if (b.x > D.x1 * TILE + 8) { b.x = D.x1 * TILE + 8; b.dir = -1; }
    b.ph += 0.085f;
    float yc = D.y * TILE + 8;
    float d2 = dist2(px, py - 8, b.x, yc);
    if (d2 < 56 * 56) yc += (py - 8 - yc) * 0.55f;   // mergulho
    b.y = yc + sinf(b.ph) * 10.0f;
    if (state == ST_PLAY && dist2(px, py - 8, b.x, b.y) < 10 * 10) hurtPlayer(b.x, b.y);
  }
}
static bool hitBats(float fx, float fy, float r) {
  bool any = false;
  for (int i = 0; i < N_BATS; i++) {
    Bat& b = bats[i];
    if (!b.alive || dist2(fx, fy, b.x, b.y) > r * r) continue;
    b.alive = false;
    b.respawnAt = millis() + BAT_RESPAWN_MS;
    burst(b.x, b.y, RGB565(70, 56, 66), 7);
    sfxPlay(SFX_BAT);
    any = true;
  }
  return any;
}

// o golpe chegou no Mudo? (explosao = empurra e para; golpe = treme)
static void hitMudo(float fromX, float fromY, bool nova) {
  if (!mudoVisible()) return;
  float reach = nova ? (hasBadalo ? 50.0f : 42.0f) + 10 : 26.0f;
  if (dist2(fromX, fromY - 6, mudoX, mudoY - 14) > reach * reach) return;
  if (nova) {
    float dx = mudoX - px, dy = mudoY - py, d = sqrtf(dx * dx + dy * dy);
    if (d < 1) { dx = 0; dy = -1; d = 1; }
    mudoX += dx / d * 56; mudoY += dy / d * 56;
    mudoStunUntil = millis() + 2600;
    showToast(TR("O Mudo recua da chama!", "The Mute backs off the flame!"));
  } else {
    mudoStunUntil = millis() + 500;
    showToast(TR("O Mudo nao sente o golpe", "The Mute doesn't feel the hit"));
  }
  sfxPlay(SFX_MUDO);
}

static void updateGhosts() {
  unsigned long now = millis();
  for (int i = 0; i < MAX_GHOST; i++) {
    Ghost& g = ghosts[i];
    if (!g.alive) continue;
    if (g.guardian) { updateGuardian(g); continue; }
    if (i >= ECO_FIRST) { updateEco(g); continue; }
    float d2 = dist2(px, py, g.x, g.y);
    float vx = 0, vy = 0;
    bool summoned = i > GUARDIAN;   // (Reflexos ja sairam acima)
    float speed = summoned ? 0.6f : 0.42f;
    float chase = summoned ? 120.0f : 62.0f;
    if (d2 < chase * chase && d2 > 4) {  // persegue devagar quando perto
      float len = sqrtf(d2);
      vx = (px - g.x) / len * speed;
      vy = (py - g.y) / len * speed;
    } else {  // vagueia em volta de casa
      if (now >= g.nextTurnMs) {
        g.dir = (int8_t)((g.dir + 1 + (now / 700 + i) % 3) % 4);
        g.nextTurnMs = now + 1100 + ((now + i * 613) % 900);
      }
      if (dist2(g.x, g.y, g.hx, g.hy) > 52 * 52) {  // volta pra casa
        float len = sqrtf(dist2(g.x, g.y, g.hx, g.hy));
        vx = (g.hx - g.x) / len * speed;
        vy = (g.hy - g.y) / len * speed;
      } else {
        vx = g.dir == DIR_LEFT ? -speed : g.dir == DIR_RIGHT ? speed : 0;
        vy = g.dir == DIR_UP ? -speed : g.dir == DIR_DOWN ? speed : 0;
      }
    }
    // fantasmas nao se empilham: afasta do vizinho mais perto
    for (int k = 0; k < MAX_GHOST; k++) {
      if (k == i || !ghosts[k].alive) continue;
      float dd = dist2(g.x, g.y, ghosts[k].x, ghosts[k].y);
      if (dd < 12 * 12 && dd > 0.01f) {
        float l = sqrtf(dd);
        vx += (g.x - ghosts[k].x) / l * 0.3f;
        vy += (g.y - ghosts[k].y) / l * 0.3f;
      }
    }
    if (boxFree(g.x + vx, g.y)) g.x += vx;
    else g.nextTurnMs = 0;
    if (boxFree(g.x, g.y + vy)) g.y += vy;
    else g.nextTurnMs = 0;
    if (d2 < 13 * 13 && now >= g.invulnUntil) hurtPlayer(g.x, g.y);
  }
}

// checkpoint: chegar perto de uma vela acesa ('C') marca o renascimento
static void checkCandles() {
  int ptx = (int)(px / TILE), pty = (int)(py / TILE);
  for (int ty = pty - 1; ty <= pty + 1; ty++)
    for (int tx = ptx - 1; tx <= ptx + 1; tx++) {
      if (tileAt(tx, ty) != 'C') continue;
      if (tx == cpCandleTx && ty == cpCandleTy) return;
      if (dist2(px, py, tx * TILE + 8, ty * TILE + 8) > 22 * 22) continue;
      cpCandleTx = tx; cpCandleTy = ty;
      cpX = px; cpY = py;
      sfxPlay(SFX_CANDLE);
      burst(tx * TILE + 8, ty * TILE + 2, C_FLAME2, 8);
      showToast(TR("Vela acesa: ponto de renascer", "Candle lit: respawn point"));
      saveProgress();
      return;
    }
}

// atravessa a fenda: cada fenda leva ao proprio reflexo, (x, y) <->
// (63 - x, y +- 48). A Vela chega em cima da outra fenda (que so leva
// de volta quando ela sai e pisa de novo), virada para o lado espelhado,
// com a camera ja la e o ponto de renascer ao lado da fenda.
static void usePortal() {
  bool fromCrypt = !inAvesso();
  if (fromCrypt && !portalOpen()) {
    if (millis() > toastUntil) {
      showToast(TR("A fenda dorme. Leia a memoria 6", "The rift sleeps. Read memory 6"));
      sfxPlay(SFX_LOCKED);
    }
    return;
  }
  int tx = (int)(px / TILE), ty = (int)(py / TILE);
  px = (MAP_W - 1 - tx) * TILE + 8;
  py = (fromCrypt ? ty + AV_Y0 : ty - AV_Y0) * TILE + 10;
  if (facing == DIR_LEFT) facing = DIR_RIGHT;
  else if (facing == DIR_RIGHT) facing = DIR_LEFT;
  stepDx = stepDy = 0;
  aCharging = false;
  prevTileChar = 'Q';
  if (fromCrypt) mudoOn = false;   // o Mudo nasce longe, depois
  camX = px - SCR_W / 2; camY = py - SCR_H / 2; clampCam();
  cpX = px; cpY = py; cpCandleTx = cpCandleTy = -1;   // renasce deste lado
  static const int8_t NB[4][2] = {{1, 0}, {-1, 0}, {0, 1}, {0, -1}};
  for (int k = 0; k < 4; k++)   // ...mas ao lado da fenda, nao em cima
    if (boxFree(px + NB[k][0] * TILE, py + NB[k][1] * TILE) &&
        tileAt((int)(px / TILE) + NB[k][0], (int)(py / TILE) + NB[k][1]) != 'Q') {
      cpX = px + NB[k][0] * TILE; cpY = py + NB[k][1] * TILE;
      break;
    }
  sfxPlay(SFX_PORTAL);
  burst(px - 16, py - 8, RGB565(150, 90, 210), 12);
  burst(px, py - 8, RGB565(80, 200, 210), 8);
  shakeUntil = millis() + 260;
  saveProgress();
}

static void updatePlay() {
  // segredo: parada tempo bastante, a Vela danca sozinha
  if (velaDancing() && !(eggsMask & (1u << EGG_DANCE)))
    findEgg(EGG_DANCE, TR("A Vela danca sozinha", "Vela dances on her own"));
  // mapa: START no celular ou segurar A+B
  if (inStart) { state = ST_MAP; sfxPlay(SFX_MAP); return; }
  if (heldA && heldB) {
    aCharging = false;
    if (!bothHeldSince) bothHeldSince = millis();
    if (millis() - bothHeldSince > 550) {
      bothHeldSince = 0;
      state = ST_MAP;
      sfxPlay(SFX_MAP);
      return;
    }
  } else bothHeldSince = 0;

  // BtnB: toque gira 90 graus; segurar anda na direcao que olha
  if (inB) { bDownMs = millis(); bWasHeld = true; }
  if (bWasHeld && !heldB) {
    if (millis() - bDownMs < 220 && !heldA) {
      facing = (Dir)((facing + 3) % 4);  // DOWN->RIGHT->UP->LEFT (horario)
      sfxPlay(SFX_TURN);
    }
    bWasHeld = false;
  }

  float mx = 0, my = 0;
  float stickMag = sqrtf(vAx * vAx + vAy * vAy);
  if (stickMag > STICK_DEAD) {  // joystick analogico (v0.11.0): empurrar
    // pouco anda devagar (35%), empurrar ate o fim corre o normal
    float k = (stickMag - STICK_DEAD) / (0.85f - STICK_DEAD);
    if (k > 1) k = 1;
    float sp = 0.35f + 0.65f * k;
    mx = vAx / stickMag * sp;
    my = vAy / stickMag * sp;
    if (fabsf(vAx) > fabsf(vAy)) facing = vAx > 0 ? DIR_RIGHT : DIR_LEFT;
    else facing = vAy > 0 ? DIR_DOWN : DIR_UP;
  } else if (vLeft || vRight || vUp || vDown) {  // direcional do celular
    mx = (vRight ? 1 : 0) - (vLeft ? 1 : 0);
    my = (vDown ? 1 : 0) - (vUp ? 1 : 0);
    if (mx && my) { mx *= 0.7071f; my *= 0.7071f; }
    if (fabsf(mx) > fabsf(my)) facing = mx > 0 ? DIR_RIGHT : DIR_LEFT;
    else if (my) facing = my > 0 ? DIR_DOWN : DIR_UP;
  } else if (heldB && !heldA && millis() - bDownMs >= 160) {
    facingVec(mx, my);
  }
  walkingNow = (mx != 0 || my != 0);
  float speed = hasBoot ? BOOT_V : WALK_V;
  if (aCharging && heldA) speed *= 0.6f;  // carregando anda devagar
  if (walkingNow && millis() - lastStepSfxMs > (hasBoot ? 220UL : 270UL)) {
    lastStepSfxMs = millis();
    stepSfxAlt = !stepSfxAlt;
    sfxPlay(stepSfxAlt ? SFX_STEP_A : SFX_STEP_B, stepPitch());
  }
  float stepOx = px, stepOy = py;
  // capa de cinzas (v0.9.0): dash curto na direcao do passo, sem dano
  bool phoneDir = vLeft || vRight || vUp || vDown || stickMag > STICK_DEAD;
  bool wantDash = (inA && heldB && millis() - bDownMs > 300) ||   // andando + A
                  (inB && phoneDir);                              // celular: B + direcional
  if (wantDash && hasCape() && millis() >= dashReadyMs && millis() >= dashUntil) {
    if (walkingNow) { dashDx = mx; dashDy = my; } else facingVec(dashDx, dashDy);
    float l = sqrtf(dashDx * dashDx + dashDy * dashDy);
    if (l > 0.01f) { dashDx /= l; dashDy /= l; }
    dashUntil = millis() + DASH_MS;
    dashReadyMs = dashUntil + DASH_COOL_MS;
    if (inB) bWasHeld = false;   // nao vira um "toque" de girar
    aCharging = false;
    sfxPlay(SFX_DASH);
    burst(px, py - 4, RGB565(110, 106, 100), 6);
  }
  if (millis() < dashUntil) {   // durante o dash o passo normal nao conta
    walkingNow = true;
    float nx = px + dashDx * DASH_V, ny = py + dashDy * DASH_V;
    if (boxFree(nx, py)) px = nx;
    if (boxFree(px, ny)) py = ny;
    if ((millis() / 16) % 2) burst(px - dashDx * 6, py - 2, RGB565(90, 86, 80), 1);
  } else if (walkingNow) {
    float nx = px + mx * speed, ny = py + my * speed;
    bool moved = false;
    if (boxFree(nx, py)) { px = nx; moved = true; }
    if (boxFree(px, ny)) { py = ny; moved = true; }
    if (!moved) {  // bateu: porta trancada merece aviso
      int tx = (int)((px + mx * 12) / TILE);
      int ty = (int)((py + my * 12) / TILE);
      char c = tileAt(tx, ty);
      if ((c == 'D' || c == 'E') && millis() > toastUntil) {
        showToast(c == 'D' ? TR("Trancada: ache a chave de pedra", "Locked: find the stone key")
                           : TR("Trancada: ache a chave do silencio", "Locked: find the silence key"));
        sfxPlay(SFX_DOOR_LOCKED);
      }
    }
  }

  stepDx = px - stepOx; stepDy = py - stepOy;   // os Reflexos espelham isso

  // BtnA: toque ataca/interage; segurar carrega; soltar cheio explode
  if (inA && !(heldB && millis() - bDownMs > 300) && millis() >= dashUntil) {
    bool talked = interactOrAttack();
    aDownMs = millis();
    aCharging = !talked && state == ST_PLAY;
  }
  if (state != ST_PLAY) { aCharging = false; return; }
  if (aCharging) {
    unsigned long held = millis() - aDownMs;
    static bool chargeSfxDone = false;
    if (held < chargeMs()) chargeSfxDone = false;
    else if (!chargeSfxDone) { chargeSfxDone = true; sfxPlay(SFX_CHARGE); }
    if (!heldA) {
      aCharging = false;
      if (held >= chargeMs()) releaseNova();
    }
  }
  if (state != ST_PLAY) return;  // a explosao pode ter vencido o Guardiao

  // espinhos (o dash passa por cima)
  if (millis() >= dashUntil && tileAt((int)(px / TILE), (int)(py / TILE)) == '^')
    hurtPlayer(px, py + 10);
  if (state != ST_PLAY) return;

  // chamas das almas
  for (int i = 0; i < TOTAL_FLAMES; i++) {
    if (flamesMask & (1u << i)) continue;
    float fx = FLAMES[i].tx * TILE + 8, fy = FLAMES[i].ty * TILE + 10;
    if (dist2(px, py, fx, fy) < 13 * 13) {
      flamesMask |= (1u << i);
      burst(fx, fy - 6, C_FLAME, 9);
      playFanfare(SONG_FAN_SOUL);
      char buf[44];
      int t = flamesTotal();
      if (t == FLAMES_FOR_THRONE)
        snprintf(buf, sizeof(buf), TR("%d almas! O Guardiao ja sente medo", "%d souls! The Guardian fears you"), t);
      else if (t == TOTAL_FLAMES)
        snprintf(buf, sizeof(buf), TR("Todas as %d almas! Va ao altar", "All %d souls! Go to the altar"), t);
      else
        snprintf(buf, sizeof(buf), TR("Alma reacendida! %d/%d", "Soul relit! %d/%d"), t, TOTAL_FLAMES);
      showToast(buf);
      saveProgress();
    }
  }
  // chaves
  for (int k = 0; k < 2; k++) {
    if (keysMask & (1u << k)) continue;
    float kx = KEY_TILE[k][0] * TILE + 8, ky = KEY_TILE[k][1] * TILE + 10;
    if (dist2(px, py, kx, ky) < 14 * 14) {
      keysMask |= (1u << k);
      playFanfare(SONG_FAN_KEY);
      burst(kx, ky - 6, C_GOLD, 11);
      showToast(k == 0 ? TR("Chave de pedra! A porta a leste abre", "Stone key! The east door opens")
                       : TR("Chave do silencio! O trono espera", "Silence key! The throne awaits"));
      saveProgress();
      openScriptDialog(k == 0 ? SC_KEY0 : SC_KEY1, C_GOLD);
      return;
    }
  }
  // memorias do Sineiro: pagina no chao abre a leitura na hora
  for (int i = 0; i < N_PAGES; i++) {
    if (pagesMask & (1u << i)) continue;
    float qx = PAGES[i].tx * TILE + 8, qy = PAGES[i].ty * TILE + 10;
    if (dist2(px, py, qx, qy) < 13 * 13) {
      pagesMask |= (1u << i);
      sfxPlay(SFX_SIGN);
      burst(qx, qy - 6, C_BONE, 8);
      char buf[44];
      snprintf(buf, sizeof(buf), TR("Memoria do Sineiro %d/%d", "Bellringer memory %d/%d"), pagesTotal(), N_PAGES);
      showToast(buf);
      saveProgress();
      openDialog(TR(PAGES[i].title, PAGES_EN[i].title), TR(PAGES[i].lines, PAGES_EN[i].lines), 4, C_BONE_D, -2);
      return;
    }
  }
  // coracoes deixados pelos fantasmas
  for (int i = 0; i < MAX_PICKUP; i++) {
    if (!pickups[i].active) continue;
    if ((long)(millis() - pickups[i].until) > 0) { pickups[i].active = false; continue; }
    if (dist2(px, py, pickups[i].x, pickups[i].y) < 12 * 12 && lives < maxLives) {
      pickups[i].active = false;
      lives++;
      sfxPlay(SFX_HEART);
      burst(pickups[i].x, pickups[i].y - 6, C_BLOOD, 6);
    }
  }

  checkCandles();

  // porta que abre com a chave: rangido ao atravessar
  char nowTile = tileAt((int)(px / TILE), (int)(py / TILE));
  if ((nowTile == 'D' || nowTile == 'E') && prevTileChar != nowTile)
    sfxPlay(SFX_DOOR_OPEN);
  // portal (v0.7.0): pisar na fenda leva para a outra dimensao
  if (nowTile == 'Q' && prevTileChar != 'Q') {
    prevTileChar = nowTile;
    usePortal();
    return;
  }
  prevTileChar = nowTile;
  // dobres perdidos do Avesso: cada um toca um pedaco do sino
  for (int i = 0; i < N_DOBRES; i++) {
    if (dobresMask & (1u << i)) continue;
    float qx = DOBRE_TILE[i][0] * TILE + 8, qy = DOBRE_TILE[i][1] * TILE + 10;
    if (dist2(px, py, qx, qy) < 13 * 13) {
      dobresMask |= (1u << i);
      sfxPlay(SFX_DOBRE, (int8_t)(i * 4));
      burst(qx, qy - 6, C_GOLD, 10);
      char buf[44];
      int n = dobresTotal();
      if (n == N_DOBRES) snprintf(buf, sizeof(buf), TR("Os %d dobres! Leve a Sombra", "All %d tolls! Take them to the Shadow"), n);
      else snprintf(buf, sizeof(buf), TR("Dobre perdido %d/%d", "Lost toll %d/%d"), n, N_DOBRES);
      showToast(buf);
      saveProgress();
      if (n == 1 && !hasBadalo) {  // o primeiro dobre acorda o Mudo
        mudoOn = false;
        sfxPlay(SFX_MUDO);
        openScriptDialog(SC_MUDO, RGB565(150, 140, 160));
        return;
      }
    }
  }

  updateGhosts();
  updateMudo();
  updateBats();
  if (state != ST_PLAY) return;

  // regiao / capitulo novos
  int8_t r = regionAt(px, py);
  if (r >= 0 && r != curRegion) {
    curRegion = r;
    if (!(visitedMask & (1u << r))) {
      visitedMask |= (1u << r);
      saveProgress();
      if (r == 0 || r == 1) playFanfare(SONG_FAN_SECRET);  // segredo!
      if (r == REGION_AVESSO) {  // primeira travessia: a cena do portal
        showToast(regionName(r));
        playFanfare(SONG_FAN_CHAPTER);
        openScriptDialog(SC_PORTAL, RGB565(150, 90, 210));
        return;
      }
    }
    showToast(regionName(r));
  }
  // v0.8.0: os reflexos das regioes, com o nome ao contrario
  int8_t ar = avRegionAt(px, py);
  if (ar >= 0 && ar != curAvRegion) {
    bool quiet = curAvRegion < 0;   // acabou de chegar: o aviso e "O Avesso"
    curAvRegion = ar;
    if (!(avVisitedMask & (1u << ar))) { avVisitedMask |= (1u << ar); saveProgress(); }
    if (!quiet) {
      char nm[24];
      avName(ar, nm, sizeof(nm));
      showToast(nm);
    }
  } else if (ar < 0 && !inAvesso()) {
    curAvRegion = -1;
  }
  uint8_t z = zoneAt(px, py);
  if (z != curZone) {
    bool novo = z > curZone && z > unlockedZone;
    curZone = z;
    if (z > unlockedZone) unlockedZone = z;
    saveProgress();
    if (novo) {  // entrou num capitulo novo: cutscene
      startCutscene(&INTRO[z], false);
      playFanfare(SONG_FAN_CHAPTER);
    }
  }
}

// objetivo atual (Diario da Vela): duas linhas curtas
static void objectiveText(const char*& l1, const char*& l2) {
  int t = flamesTotal();
  // cada objetivo: {l1, l2} em PT-BR e em ingles
  static const char* const OBJ[N_LANGS][12][2] = {
    {{"Ache os 3 dobres perdidos:", "tumulo, santuario, alavanca."},
     {"Ache os dobres. O Mudo caca:", "segure A e solte para empurra-lo."},
     {"Leve os dobres a Sombra,", "no altar negro (oeste)."},
     {"A cripta dorme em paz.", "Obrigado por jogar!"},
     {"Final verdadeiro: reacenda", "as 14 almas e volte ao altar."},
     {"Ache a chave de pedra no", "Tumulo Secreto (noroeste)."},
     {"Abra a porta de pedra, a", "leste no caminho do cemiterio."},
     {"Ache a chave do silencio no", "Santuario (nordeste da praca)."},
     {"Reacenda almas: o Guardiao", "so cai com 8 chamas acesas."},
     {"Derrote o Guardiao no trono:", "fuja da investida e golpeie."},
     {"Leve as almas ao altar", "do trono, a leste."},
     {"", ""}},
    {{"Find the 3 lost tolls: tomb,", "sanctuary and lever mirrors."},
     {"Find the tolls. The Mute hunts:", "hold A and release to push."},
     {"Take the tolls to the Shadow", "at the black altar (west)."},
     {"The crypt sleeps in peace.", "Thanks for playing!"},
     {"True ending: relight all", "14 souls and return to the altar."},
     {"Find the stone key in the", "Secret Tomb (northwest)."},
     {"Open the stone door, east", "along the cemetery path."},
     {"Find the silence key in the", "Sanctuary (northeast of square)."},
     {"Relight souls: the Guardian", "falls only with 8 flames lit."},
     {"Defeat the Guardian: dodge", "his charge and strike back."},
     {"Take the souls to the altar", "by the throne, to the east."},
     {"", ""}},
  };
  int k;
  if (inAvesso() && !hasBadalo)  // v0.7.0: do outro lado da fenda
    k = dobresMask == 0 ? 0 : dobresTotal() < N_DOBRES ? 1 : 2;
  else if (finishedTrue) k = 3;
  else if (finished) k = 4;
  else if (!(keysMask & 1)) k = 5;
  else if (unlockedZone < 1) k = 6;
  else if (!(keysMask & 2)) k = 7;
  else if (t < FLAMES_FOR_THRONE) k = 8;
  else if (ghosts[GUARDIAN].alive) k = 9;
  else k = 10;
  l1 = OBJ[sanitizeLang(language)][k][0];
  l2 = OBJ[sanitizeLang(language)][k][1];
}

// ---------- Setup / loop ----------
static uint8_t baseBrightness = 128;
// economia de bateria: escurece a tela depois de 45s sem toque;
// o primeiro toque so acorda (nao conta como comando)
static void powerSaveTick() {
  bool any = heldA || heldB || vUp || vDown || vLeft || vRight || vStart ||
             vAx != 0 || vAy != 0;
  if (any) {
    if (dimmed) {
      dimmed = false;
      M5.Display.setBrightness(baseBrightness);
      inA = inB = inUp = inDown = inStart = false;  // engole o toque
      prevHeldA = heldA; prevHeldB = heldB;
      bWasHeld = false; aCharging = false;
    }
    lastInputMs = millis();
  } else if (!dimmed && state != ST_LOADING && state != ST_CUTSCENE &&
             millis() - lastInputMs > DIM_AFTER_MS) {
    dimmed = true;
    M5.Display.setBrightness(baseBrightness / 5 + 4);
  }
}

static void beginFrame() { if (useCanvas) gfxp = &canvas; }
static void endFrame() {
  if (useCanvas) canvas.pushSprite(0, 0);
}

void setup() {
  auto cfg = M5.config();
  M5.begin(cfg);
  M5.Display.setRotation(1);
  baseBrightness = M5.Display.getBrightness();
  if (baseBrightness < 40) baseBrightness = 128;
  // framebuffer: RAM interna (64 KB, envio mais rapido por DMA), depois
  // PSRAM; sem memoria nenhuma, volta ao desenho direto na tela
  canvas.setColorDepth(16);
  canvas.setPsram(false);
  useCanvas = canvas.createSprite(SCR_W, SCR_H) != nullptr;
  if (!useCanvas) {
    canvas.setPsram(true);
    useCanvas = canvas.createSprite(SCR_W, SCR_H) != nullptr;
  }
  gfxp = useCanvas ? (lgfx::LovyanGFX*)&canvas : (lgfx::LovyanGFX*)&M5.Display;
  M5.Speaker.begin();
  memset(parts, 0, sizeof(parts));
  loadProgress();
  applyVolume();
  resetGhosts();
  curZone = zoneAt(px, py);
  curRegion = regionAt(px, py);
  camX = px - SCR_W / 2;
  camY = py - SCR_H / 2;
  clampCam();
  chapterSel = unlockedZone;
  lastInputMs = millis();
  lastFrameMs = millis();
  beginLoading(true, ST_MENU, "CRYPTBOUND");
}

static void continueGame() {
  lives = maxLives;
  resetGhosts();
  curZone = zoneAt(px, py);
  curRegion = regionAt(px, py);
  camX = px - SCR_W / 2; camY = py - SCR_H / 2; clampCam();
  showToast(regionName(curRegion));
  beginLoading(false, ST_PLAY, TR("Continuando", "Continuing"));
}
static void newGame() {
  resetProgress();
  startZone(0, true);
  cutPrologue = true;               // prologo antes do capitulo 1
  cutScript = &SC_PROLOGUE;
  beginLoading(false, ST_CUTSCENE, TR("Prologo", "Prologue"));
}

void loop() {
  M5.update();
  wifiTick();
  pollInput();
  powerSaveTick();
  musicTick();
  beginFrame();

  switch (state) {
    case ST_LOADING:
      updateLoading();
      // na troca, ja desenha o destino (sem quadro vazio/errado)
      if (state == ST_LOADING) drawLoading();
      else if (state == ST_PLAY) drawPlay();
      else if (state == ST_CUTSCENE) drawCutscene();
      else drawMenu();
      break;

    case ST_MENU:
      // segredo: segurar BtnB 3s no menu liga/desliga o modo festa
      if (heldB) {
        if (!menuBHoldMs) menuBHoldMs = millis();
        if (!menuBHoldDone && millis() - menuBHoldMs >= PARTY_HOLD_MS) {
          menuBHoldDone = true;
          partyMode = !partyMode;
          menuSel = (menuSel + MENU_ITEMS - 1) % MENU_ITEMS;   // desfaz o passo do toque em B
          eggsMask |= (1u << EGG_PARTY);
          sfxPlay(SFX_PARTY);
          saveProgress();
        }
      } else {
        menuBHoldMs = 0;
        menuBHoldDone = false;
      }
      if (inB || inDown) { menuSel = (menuSel + 1) % MENU_ITEMS; sfxPlay(SFX_MENU_MOVE); newGameArmUntil = 0; }
      if (inUp) { menuSel = (menuSel + MENU_ITEMS - 1) % MENU_ITEMS; sfxPlay(SFX_MENU_MOVE); newGameArmUntil = 0; }
      if (inA) {
        if (menuSel == 0) {  // continuar de onde parou (posicao salva)
          sfxPlay(SFX_MENU_OK);
          if (hasProgress()) continueGame(); else newGame();
        } else if (menuSel == 1) {  // novo jogo zera o save (pede confirmacao)
          if (!hasProgress() || millis() < newGameArmUntil) {
            sfxPlay(SFX_MENU_OK);
            newGameArmUntil = 0;
            newGame();
          } else {
            newGameArmUntil = millis() + 2500;
            sfxPlay(SFX_CONFIRM_WIPE);
          }
        } else if (menuSel == 2) {
          sfxPlay(SFX_MENU_OK);
          chapterSel = unlockedZone;
          state = ST_CHAPTERS;
        } else if (menuSel == 3) {  // ajuda na tela
          sfxPlay(SFX_MENU_OK);
          state = ST_HELP;
        } else if (menuSel == 4) {  // volume: mudo -> baixo -> medio -> alto
          volumeLvl = (volumeLvl + 1) & 3;
          applyVolume();
          saveProgress();
          if (!soundOn) {
            M5.Speaker.stop();
            fanSong = SONG_NONE; curSfx = -1; curSong = SONG_NONE;
          } else {
            if (curSong == SONG_NONE) startSong(SONG_MENU);
            sfxPlay(SFX_MENU_OK);
          }
        } else if (menuSel == 5) {  // idioma: troca na hora, sem apagar nada
          language = sanitizeLang(language + 1 >= N_LANGS ? 0 : language + 1);
          saveProgress();
          sfxPlay(SFX_MENU_OK);
        } else {
          sfxPlay(SFX_MENU_OK);
          wifiOn = !wifiOn;
          saveProgress();
          if (wifiOn) { wifiStart(); state = ST_HELP; }  // mostra como conectar
          else wifiStop();
        }
      }
      if (state == ST_MENU) drawMenu();
      else if (state == ST_LOADING) drawLoading();
      else if (state == ST_HELP) drawHelp();
      else drawChapters();
      break;

    case ST_HELP:
      if (inA || inB || inStart) { sfxPlay(SFX_MENU_BACK); state = ST_MENU; }
      drawHelp();
      break;

    case ST_CHAPTERS:
      if (inB || inDown) { chapterSel = (chapterSel + 1) % N_ZONES; sfxPlay(SFX_MENU_MOVE); }
      if (inUp) { chapterSel = (chapterSel + N_ZONES - 1) % N_ZONES; sfxPlay(SFX_MENU_MOVE); }
      if (inStart) { sfxPlay(SFX_MENU_BACK); state = ST_MENU; drawMenu(); break; }
      if (inA) {
        if (chapterSel <= unlockedZone) { sfxPlay(SFX_MENU_OK); startZone(chapterSel, true); beginLoading(false, ST_CUTSCENE, zoneTitle(chapterSel)); }
        else sfxPlay(SFX_LOCKED);
      }
      if (state == ST_LOADING) drawLoading(); else drawChapters();
      break;

    case ST_CUTSCENE:
      if (inA && millis() - stateMs > 250) {
        sfxPlay(SFX_DIALOG, (int8_t)cutLine);
        if (++cutLine >= (cutScript ? cutScript->n : 1)) {
          if (cutPrologue) {          // prologo -> capitulo 1
            cutPrologue = false;
            startCutscene(&INTRO[0], false);
          } else {
            state = cutIsOutro ? ST_MENU : ST_PLAY;
            stateMs = millis();
            if (cutIsOutro) menuSel = 0;
          }
        }
      }
      if (state == ST_CUTSCENE) drawCutscene();
      else if (state == ST_MENU) drawMenu();
      else drawPlay();
      break;

    case ST_DIALOG:
      if (inA && millis() - stateMs > 200) {
        sfxPlay(SFX_DIALOG, (int8_t)(dlgPitch + dialogLine * 2));
        if (++dialogLine >= dlgCount) { state = ST_PLAY; aCharging = false; }
      }
      drawPlay();
      if (state == ST_DIALOG) drawCurrentDialog();
      break;

    case ST_MAP:
      if (inA || inStart) { sfxPlay(SFX_MAP); state = ST_PLAY; aCharging = false; }
      else if (inB) { sfxPlay(SFX_SIGN); state = ST_DIARY; }
      if (state == ST_MAP) drawMap(); else if (state == ST_DIARY) drawDiary(); else drawPlay();
      break;

    case ST_DIARY:
      if (inA || inStart) { sfxPlay(SFX_MAP); state = ST_PLAY; aCharging = false; }
      else if (inB) {
        sfxPlay(SFX_SIGN);
        int f = nextReadPage(0);
        pageView = f >= 0 ? (uint8_t)f : 0;
        state = ST_PAGES;
      }
      if (state == ST_DIARY) drawDiary(); else if (state == ST_PAGES) drawPages(); else drawPlay();
      break;

    case ST_PAGES:
      if (inA || inStart) { sfxPlay(SFX_MAP); state = ST_PLAY; aCharging = false; }
      else if (inB) {  // proxima memoria lida; depois da ultima, as conquistas
        int nx = pagesMask ? nextReadPage(pageView + 1) : -1;
        if (nx >= 0) { pageView = (uint8_t)nx; sfxPlay(SFX_DIALOG, -2); }
        else { sfxPlay(SFX_SIGN); state = ST_ACHIEV; }
      }
      if (state == ST_PAGES) drawPages(); else if (state == ST_ACHIEV) drawAchievements(); else drawPlay();
      break;

    case ST_ACHIEV:  // v0.10.0
      if (inA || inStart) { sfxPlay(SFX_MAP); state = ST_PLAY; aCharging = false; }
      else if (inB) { sfxPlay(SFX_MAP); state = ST_MAP; }
      if (state == ST_ACHIEV) drawAchievements(); else if (state == ST_MAP) drawMap(); else drawPlay();
      break;

    case ST_PLAY: {
      // logica em passo fixo de 60 Hz: a velocidade do jogo nao depende
      // de quanto o quadro demorou para desenhar (ate 3 passos por quadro)
      static unsigned long simMs = 0;
      unsigned long now = millis();
      if (simMs == 0 || now - simMs > 200) simMs = now - FRAME_MS;
      int steps = 0;
      while (now - simMs >= FRAME_MS && steps < 3 && state == ST_PLAY) {
        simMs += FRAME_MS;
        updatePlay();
        steps++;
        inA = inB = inUp = inDown = inStart = false;  // bordas so 1x
        playAccumMs += FRAME_MS;
      }
      if (now - simMs > 100) simMs = now;  // muito atrasado: nao recupera
      while (playAccumMs >= 1000) {
        playAccumMs -= 1000;
        playSeconds++;
        if (playSeconds % 120 == 0) saveProgress();  // tempo salvo a cada 2 min
        achRefresh(true);
      }
      achAnnounce();
      if (state == ST_MAP) drawMap();
      else if (state == ST_DEAD)
        drawMessage(TR("A chama apagou...", "The flame died..."), deathSub(), C_BLOOD);
      else if (state == ST_CUTSCENE) drawCutscene();
      else drawPlay();
      if (state == ST_DIALOG) drawCurrentDialog();
      break;
    }

    case ST_DEAD:
      drawMessage(TR("A chama apagou...", "The flame died..."), deathSub(), C_BLOOD);
      if (inA && millis() - stateMs > 600) respawn();
      break;
  }
  endFrame();
  // ritmo de ~60 fps: dorme so o que sobrou do quadro
  unsigned long spent = millis() - lastFrameMs;
  {  // v0.9.0: mede o fps real jogando (aparece no Diario)
    static unsigned long fpsT0 = 0;
    static uint16_t fpsN = 0, workMax = 0;
    if (state == ST_PLAY) {
      fpsN++;
      if (spent > workMax) workMax = (uint16_t)spent;
    }
    if (millis() - fpsT0 >= 1000) {
      if (fpsN > 10) { fpsShown = fpsN; frameWorkMs = workMax; }
      fpsT0 = millis(); fpsN = 0; workMax = 0;
    }
  }
  if (spent < FRAME_MS) delay(FRAME_MS - spent);
  else delay(1);  // cede a CPU ao Wi-Fi mesmo em quadro pesado
  lastFrameMs = millis();
}
