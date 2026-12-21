// ============================================================
//  Renderizador das imagens do README do CRYPTBOUND.
//
//  Compila o PROPRIO cryptbound.ino no PC com a LovyanGFX de verdade
//  (a do M5GFX) desenhando em memoria, monta cada tela mexendo no
//  estado do jogo e grava os quadros 240x135 em PPM. Assim as imagens
//  saem do mesmo codigo de desenho do firmware (tiles, bonecos, HUD,
//  fonte), sem copia a mao. Nao e foto do aparelho.
//
//  Quem chama: scripts/gen_media.py (modo "media") e
//              scripts/gen_video.py (modo "video").
//    render media <pasta>   telas, cartas das fichas e o mundo inteiro
//    render video <pasta>   quadros do loading -> menu a 24 fps
//    render trailer <pasta> cenas do trailer jogadas pelo loop() de
//                           verdade (entradas simuladas), 24 fps, com
//                           o registro de cada som que o jogo tocou
// ============================================================
#define CB_RENDER 1
#include <algorithm>
#include <cstdio>
#include <map>
#include <string>
#include <vector>

#include "M5Unified.h"
#include "Preferences.h"
#include "WiFi.h"

unsigned long g_fakeMs = 1000;
std::vector<TextOverflow> g_textOverflows;
long g_drawCalls = 0;
std::map<std::string, double> g_nvs;
FakeM5 M5;
FakeWiFi WiFi;

// trailer: cada som que o firmware manda tocar vira uma linha
// "cena ms tipo id tom" (m = tema, f = fanfarra, s = efeito)
static FILE* g_events = nullptr;
static std::string g_shotName;
static unsigned long g_shotT0 = 0;
static void trailerSound(char kind, int id, int pitch) {
  if (!g_events || g_shotName.empty()) return;
  std::fprintf(g_events, "%s %lu %c %d %d\n", g_shotName.c_str(),
               g_fakeMs - g_shotT0, kind, id, pitch);
}
#define CB_SOUND_HOOK(kind, id, pitch) trailerSound(kind, id, pitch)

#include "../../cryptbound/cryptbound.ino"

static std::string g_out;

static void dump(lgfx::LGFX_Sprite& sp, const std::string& name) {
  std::string path = g_out + "/" + name + ".ppm";
  FILE* f = std::fopen(path.c_str(), "wb");
  if (!f) { std::perror(path.c_str()); std::exit(1); }
  int w = sp.width(), h = sp.height();
  std::fprintf(f, "P6\n%d %d\n255\n", w, h);
  std::vector<unsigned char> row((size_t)w * 3);
  for (int y = 0; y < h; y++) {
    for (int x = 0; x < w; x++) {
      uint16_t c = sp.readPixel(x, y);
      int r = (c >> 11) & 31, g = (c >> 5) & 63, b = c & 31;
      row[x * 3 + 0] = (unsigned char)((r << 3) | (r >> 2));
      row[x * 3 + 1] = (unsigned char)((g << 2) | (g >> 4));
      row[x * 3 + 2] = (unsigned char)((b << 3) | (b >> 2));
    }
    std::fwrite(row.data(), 1, row.size(), f);
  }
  std::fclose(f);
}
static void shot(const std::string& name) { dump(canvas, name); }

static uint32_t firstN(int n) { return n >= 32 ? 0xFFFFFFFFu : ((1u << n) - 1); }

// estado de jogo "limpo" numa posicao, com a camera ja parada nela
static void play(float tx, float ty, Dir dir, int souls, uint8_t keys) {
  resetProgress();
  resetGhosts();
  flamesMask = firstN(souls);
  keysMask = keys;
  unlockedZone = keys == 3 ? 2 : keys;
  maxLives = 3; lives = 3; hasBoot = false;
  px = tx * TILE + 8; py = ty * TILE + 12;
  facing = dir;
  curRegion = regionAt(px, py);
  curZone = zoneAt(px, py);
  visitedMask = curRegion >= 0 ? (1u << curRegion) : 0;
  camX = px - SCR_W / 2; camY = py - SCR_H / 2;
  clampCam();
  walkingNow = false;
  toastUntil = 0; hurtUntil = 0; shakeUntil = 0; swingUntil = 0; novaUntil = 0;
  for (int i = 0; i < MAX_PART; i++) parts[i].life = 0;
  state = ST_PLAY;
  lastInputMs = g_fakeMs;   // ninguem parado: a Vela so danca quando pedimos
  partyMode = false; catPets = 0;
  gfxp = &canvas;
}
static void toastNow(const char* msg) {
  showToast(msg);
  toastUntil = millis() + 100000;
}

// ---- telas ----
struct RegionShot { const char* file; float tx, ty; Dir dir; int souls; uint8_t keys; };
static const RegionShot REGION_SHOTS[] = {
  {"regiao-cemiterio",  6, 24, DIR_RIGHT, 1, 0},
  {"regiao-tumulo",     7, 6,  DIR_UP,    2, 0},
  {"regiao-bosque",    17, 7,  DIR_UP,    3, 0},
  {"regiao-salao",     16, 24, DIR_UP,    3, 0},
  {"regiao-biblioteca", 29, 9, DIR_UP,    6, 1},
  {"regiao-praca",     33, 20, DIR_RIGHT, 6, 1},
  {"regiao-poco",      34, 31, DIR_DOWN,  7, 1},
  {"regiao-santuario", 40, 7,  DIR_UP,    8, 1},
  {"regiao-antecamara", 50, 21, DIR_RIGHT, 9, 3},
  {"regiao-trono",     57, 22, DIR_RIGHT, 10, 3},
  {"regiao-catacumbas", 4, 43, DIR_LEFT,  7, 1},
  {"regiao-ossuario",  45, 43, DIR_RIGHT, 8, 1},
};

static void renderRegions() {
  for (const RegionShot& r : REGION_SHOTS) {
    g_fakeMs = 50000;
    play(r.tx, r.ty, r.dir, r.souls, r.keys);
    toastNow(curRegion >= 0 ? REGIONS[curRegion].name : "Cripta");
    drawPlay();
    shot(r.file);
  }
}

static void renderGameplay() {
  // praca, andando
  g_fakeMs = 61000;
  play(33, 20, DIR_RIGHT, 6, 1);
  walkingNow = true;
  toastNow("Praca das Velas");
  drawPlay();
  shot("gameplay");

  // luta com o Guardiao: aura da investida, 1 fantasma de sangue,
  // barra de vida 2/3 e a vela do trono como ponto de renascer
  g_fakeMs = 72000;
  play(55, 22, DIR_RIGHT, 10, 3);
  maxLives = 4; lives = 3; hasBoot = true; chestsMask = 3;
  Ghost& g = ghosts[GUARDIAN];
  g.x = 58 * TILE + 8; g.y = 21 * TILE + 8;
  g.mode = GM_WINDUP; g.hp = 2;
  Ghost& s = ghosts[GUARDIAN + 1];
  s.alive = true; s.x = 58 * TILE + 8 - 30; s.y = 23 * TILE + 8;
  cpCandleTx = 61; cpCandleTy = 19; cpX = 60 * TILE; cpY = 19 * TILE;
  camX = 57 * TILE + 8 - SCR_W / 2; camY = 21 * TILE + 8 - SCR_H / 2; clampCam();
  toastNow("O Guardiao chama os mortos!");
  drawPlay();
  shot("guardiao");

  // bau aberto no Bosque Secreto
  g_fakeMs = 83000;
  play(20, 9, DIR_UP, 4, 0);
  maxLives = 4; lives = 4; chestsMask = 1;
  camX = 18 * TILE + 8 - SCR_W / 2; camY = 8 * TILE + 8 - SCR_H / 2; clampCam();
  toastNow(CHESTS[0].msg);
  drawPlay();
  shot("bau");

  // memoria do Sineiro: a leitura abre na hora em que a Vela pega
  g_fakeMs = 94000;
  play(12, 33.4f, DIR_DOWN, 5, 0);
  openDialog(PAGES[0].title, PAGES[0].lines, 4, C_BONE_D, -2);
  dialogLine = 1;
  pagesMask = 1;
  drawPlay(); drawCurrentDialog();
  shot("memoria");

  // alavanca das catacumbas puxada: o portao do atalho sobe
  g_fakeMs = 105000;
  play(2, 43, DIR_LEFT, 7, 1);
  gateOpen = true;
  openScriptDialog(SC_LEVER, C_BONE_D);
  drawPlay(); drawCurrentDialog();
  shot("alavanca");

  // Eco no Ossuario
  g_fakeMs = 116000;
  play(46, 43, DIR_RIGHT, 8, 1);
  openDialog(NPCS[4].name, npcLines(4), 4, C_FLAME, 8);
  drawPlay(); drawCurrentDialog();
  shot("eco");
}

// segredos (easter eggs)
static void renderEggs() {
  // Fuligem acordado na Biblioteca
  g_fakeMs = 130000;
  play(32, 3, DIR_RIGHT, 6, 1);
  catPets = 4;
  toastNow("Fuligem ronrona... 4/9");
  camX = 31 * TILE - SCR_W / 2; camY = 4 * TILE - SCR_H / 2; clampCam();
  drawPlay();
  shot("segredo-gato");
  // patinho no Poco, Vela na ponte
  g_fakeMs = 141000;
  play(30, 31.6f, DIR_UP, 7, 1);
  eggsMask = 1u << EGG_CAT;
  toastNow("Segredo 2/7: QUACK. Ele te julga.");
  drawPlay();
  shot("segredo-patinho");
  // lapide falante no Cemiterio
  g_fakeMs = 152000;
  play(5.4f, 22.1f, DIR_LEFT, 2, 0);
  camY -= 10; clampCam();
  openDialog(TOMBS[0].title, TOMBS[0].lines, 4, C_BONE_D, -4);
  dialogLine = 0;
  drawPlay(); drawCurrentDialog();
  shot("segredo-lapide");
  // modo festa: no menu e na praca
  resetProgress();
  partyMode = true;
  g_fakeMs = 163000;
  state = ST_MENU; stateMs = g_fakeMs - 3600; menuSel = 0;
  drawMenu();
  shot("segredo-festa-menu");
  g_fakeMs = 174000;
  play(33, 20, DIR_RIGHT, 6, 1);
  partyMode = true;
  ghosts[2].x = 31 * TILE; ghosts[2].y = 21 * TILE;
  ghosts[3].x = 37 * TILE; ghosts[3].y = 19 * TILE + 4;
  drawPlay();
  shot("segredo-festa");
  partyMode = false;
  // a Vela dancando sozinha no Salao das Velas
  g_fakeMs = 185000;
  play(16, 19, DIR_DOWN, 3, 0);
  lastInputMs = g_fakeMs - DANCE_AFTER_MS - 5000;
  drawPlay();
  shot("segredo-danca");
}

// ---- v0.9.0: capa de cinzas, morcegos e a noite que clareia ----
static void renderV09() {
  // a capa: bau aberto nas Catacumbas
  g_fakeMs = 930000;
  play(28.7f, 44.1f, DIR_RIGHT, 8, 1);
  chestsMask = 1u << CAPE_CHEST;
  toastNow(CHESTS[CAPE_CHEST].msg);
  drawPlay();
  shot("capa");
  // o dash por cima dos espinhos do Cemiterio
  g_fakeMs = 931000;
  play(6.6f, 19.2f, DIR_RIGHT, 8, 1);
  chestsMask = 1u << CAPE_CHEST;
  for (int i = 0; i < MAX_GHOST; i++) ghosts[i].alive = false;
  dashUntil = g_fakeMs + 120; dashDx = 1; dashDy = 0; dashReadyMs = dashUntil + DASH_COOL_MS;
  px = 8.3f * TILE + 8;
  drawPlay();
  shot("dash");
  dashUntil = dashReadyMs = 0;
  // morcegos sobre o lago do Poco
  g_fakeMs = 932000;
  play(34, 31.6f, DIR_DOWN, 8, 1);
  bats[0].x = 30 * TILE; bats[0].ph = 1.0f;
  bats[1].x = 38 * TILE; bats[1].ph = 3.5f;
  for (int k = 0; k < 2; k++) {
    bats[k].y = BATS[k].y * TILE + 8 + sinf(bats[k].ph) * 10.0f;
  }
  toastNow("Poco das Almas");
  drawPlay();
  shot("morcegos");
  // a mesma noite com 1 alma e com as 14 (borda escura x nevoa morna)
  g_fakeMs = 933000;
  play(5, 24.6f, DIR_DOWN, 1, 0);
  drawPlay();
  shot("noite-1");
  g_fakeMs = 933000;
  play(5, 24.6f, DIR_DOWN, 14, 0);
  drawPlay();
  shot("noite-14");
  resetProgress();
}

// ---- v0.12.0: o jogo em ingles (idioma do PR #3, agora no jogo todo) ----
static void playAv(float ctx, float cty, Dir dir, int souls);
static void renderEnglish() {
  language = LANG_EN;
  // menu com o item de idioma selecionado
  resetProgress();
  g_fakeMs = 950000;
  state = ST_MENU; stateMs = g_fakeMs - 3600; menuSel = 5;
  flamesMask = firstN(5); keysMask = 1;
  drawMenu();
  shot("en-menu");
  // conversa com o Bibliotecario, depois da chave do silencio
  g_fakeMs = 951000;
  play(30, 10.2f, DIR_RIGHT, 6, 3);
  for (int i = 0; i < MAX_GHOST; i++) ghosts[i].alive = false;
  openDialog(NPCS_EN[1].title, npcLines(1), 4, C_FLAME, 2);
  dialogLine = 2;
  drawPlay();
  drawCurrentDialog();
  shot("en-dialogo");
  // diario no meio do jogo
  g_fakeMs = 952000;
  play(33, 20, DIR_RIGHT, 5, 1);
  maxLives = 4; chestsMask = 1; pagesMask = 0x3; deaths = 2; playSeconds = 23 * 60 + 41;
  curZone = 1;
  drawDiary();
  shot("en-diario");
  // conquistas
  g_fakeMs = 953000;
  play(23, 22, DIR_DOWN, 9, 1);
  pagesMask = 0x0F; chestsMask = 0x7; eggsMask = 0x1F; avVisitedMask = 0x1F;
  achMask = 0; achRefresh(false); achMask |= 1u << 6;
  drawAchievements();
  shot("en-conquistas");
  achMask = 0;
  // o Avesso: nome ao contrario em ingles e a busca dos dobres
  g_fakeMs = 954000;
  playAv(22, 21.6f, DIR_LEFT, 8);
  dobresMask = 1;
  char nm[24];
  avName(curAvRegion, nm, sizeof(nm));
  toastNow(nm);
  drawPlay();
  shot("en-avesso");
  resetProgress();
  language = LANG_PT;
}

// ---- v0.10.0: conquistas, onda do sino, HUD do Avesso ----
static void playAv(float ctx, float cty, Dir dir, int souls);
static void renderV10() {
  // a onda do sino: Guardiao com 1 de vida, tonto depois da investida
  g_fakeMs = 940000;
  play(55, 22, DIR_RIGHT, 14, 3);
  chestsMask = 0xF; maxLives = 4; lives = 3; hasBoot = true;
  for (int i = 0; i < MAX_GHOST; i++) if (i != GUARDIAN) ghosts[i].alive = false;
  Ghost& g = ghosts[GUARDIAN];
  g.x = 58 * TILE + 8; g.y = 22 * TILE + 8;
  g.hp = 1; g.mode = GM_STUN; g.modeUntil = g_fakeMs + 400;
  px = 58 * TILE + 8 - 12; py = 22 * TILE + 12;
  ringOn = true; ringStartMs = g_fakeMs - 300; ringX = g.x; ringY = g.y;
  camX = 57 * TILE + 8 - SCR_W / 2; camY = 21 * TILE + 8 - SCR_H / 2; clampCam();
  drawPlay();
  shot("onda-do-sino");
  ringOn = false;
  // conquistas: um jogo pela metade
  g_fakeMs = 941000;
  play(23, 22, DIR_DOWN, 9, 1);
  pagesMask = 0x0F; chestsMask = 0x7; eggsMask = 0x1F; avVisitedMask = 0x1F;
  achMask = 0; achRefresh(false);
  achMask |= 1u << 6;   // ja venceu o Guardiao uma vez (jogo anterior)
  state = ST_ACHIEV;
  drawAchievements();
  shot("conquistas");
  achMask = 0;
  // aviso de conquista em jogo
  g_fakeMs = 942000;
  play(23, 22, DIR_DOWN, 1, 0);
  toastNow("Conquista: Primeira chama");
  drawPlay();
  shot("conquista-aviso");
  // HUD do Avesso: dobres 1/3
  g_fakeMs = 943000;
  playAv(22, 21.6f, DIR_LEFT, 8);
  dobresMask = 1;
  drawPlay();
  shot("avesso-hud");
  resetProgress();
}

// ---- o Avesso (v0.7.0; v0.8.0: o mundo inverso, escuro) ----
static void tintBuf(uint16_t* p, int n) {   // so a tinta, sem a escuridao
  for (int i = 0; i < n; i++) {
    uint16_t v = avTint((uint16_t)((p[i] >> 8) | (p[i] << 8)));
    p[i] = (uint16_t)((v >> 8) | (v << 8));
  }
}
// posicao no Avesso a partir de um tile da cripta (o reflexo dele)
static void playAv(float ctx, float cty, Dir dir, int souls) {
  play(MAP_W - 1 - ctx, cty + AV_Y0, dir, souls, 1);
  pagesMask = 1u << PORTAL_PAGE;
  visitedMask |= 1u << REGION_AVESSO;
  curAvRegion = avRegionAt(px, py);
  if (curAvRegion >= 0) avVisitedMask |= 1u << curAvRegion;
}
static void renderAvesso() {
  // a fenda dormindo e aberta, no Ossuario
  g_fakeMs = 910000;
  play(55, 44, DIR_RIGHT, 8, 1);
  drawPlay();
  shot("fenda-dormindo");
  g_fakeMs = 911000;
  play(55, 44, DIR_RIGHT, 8, 1);
  pagesMask = 1u << PORTAL_PAGE;
  toastNow("Ossuario");
  drawPlay();
  shot("fenda");
  // chegando no Avesso: o reflexo do Ossuario, escuro (cena por cima)
  g_fakeMs = 912000;
  playAv(56, 44.2f, DIR_LEFT, 8);
  openScriptDialog(SC_PORTAL, RGB565(150, 90, 210));
  dialogLine = 2;
  drawPlay();
  drawCurrentDialog();
  shot("avesso-chegada");
  // o reflexo da praca: escuro, chamas negras, Reflexo e olhos no breu
  g_fakeMs = 913000;
  playAv(27, 21.6f, DIR_LEFT, 8);
  ghosts[ECO_FIRST].x = (MAP_W - 1 - 29) * TILE; ghosts[ECO_FIRST].y = (22 + AV_Y0) * TILE + 6;
  {
    char nm[24];
    avName(7, nm, sizeof(nm));
    toastNow(nm);
  }
  drawPlay();
  shot("avesso");
  // o Mudo chegando: a luz encolhe e a borda sangra
  g_fakeMs = 914000 - 914000 % 560;   // fase da borda acesa
  playAv(20, 33.6f, DIR_RIGHT, 8);
  dobresMask = 1;
  mudoOn = true; mudoGoneUntil = 0; mudoStunUntil = 0;
  mudoX = px - 30; mudoY = py + 4;
  drawPlay();
  shot("avesso-mudo");
  // reflexo do santuario: um dobre perdido no escuro
  g_fakeMs = 915000;
  playAv(40, 7.6f, DIR_UP, 8);
  dobresMask = 1;
  mudoOn = false;
  toastNow("Dobre perdido 1/3");
  drawPlay();
  shot("avesso-dobre");
  // a placa do Avesso, escrita ao contrario
  g_fakeMs = 916000;
  playAv(5, 20.6f, DIR_UP, 8);
  openDialog(SIGNS[N_SIGNS - 3].title, SIGNS[N_SIGNS - 3].lines, 4, C_GOLD, 0);
  dialogLine = 1;
  drawPlay();
  drawCurrentDialog();
  shot("avesso-placa");
  // a Sombra no altar negro devolve o badalo
  g_fakeMs = 917000;
  playAv(57.2f, 19.6f, DIR_LEFT, 8);
  dobresMask = 7;
  for (int i = ECO_FIRST; i < MAX_GHOST; i++) ghosts[i].alive = false;
  openScriptDialog(SC_BADALO, C_GOLD);
  dialogLine = 1;
  drawPlay();
  drawCurrentDialog();
  shot("avesso-sombra");
  // mapa do Avesso: a cripta espelhada, com a nevoa dos reflexos
  g_fakeMs = 918000;
  playAv(36, 25, DIR_UP, 8);
  avVisitedMask = (1u << 7) | (1u << 6) | (1u << 11) | (1u << 10) | (1u << 5);
  dobresMask = 1;
  state = ST_MAP;
  drawMap();
  shot("mapa-avesso");
  state = ST_PLAY;
  resetProgress();
}

static void renderGif() {
  // Vela atravessando a praca (leste, depois norte)
  int f = 0;
  char name[32];
  for (int i = 0; i < 34; i++, f++) {
    float tx = i < 20 ? 26 + i * 0.45f : 35;
    float ty = i < 20 ? 20 : 20 - (i - 19) * 0.45f;
    g_fakeMs = 200000 + f * 110;
    play(tx, ty, i < 20 ? DIR_RIGHT : DIR_UP, 6, 1);
    walkingNow = true;
    drawPlay();
    std::snprintf(name, sizeof(name), "gif_%03d", f);
    shot(name);
  }
}

static void renderMenus() {
  resetProgress();
  g_fakeMs = 300000;
  state = ST_MENU; stateMs = g_fakeMs - 3600; menuSel = 0;
  drawMenu();
  shot("menu");
  drawHelp();
  shot("ajuda");
  unlockedZone = 1; chapterSel = 0;
  g_fakeMs = 310000;
  drawChapters();
  shot("capitulos");
  // loading de boot
  unsigned long t0 = 400000;
  g_fakeMs = t0;
  beginLoading(true, ST_MENU, "CRYPTBOUND");
  g_fakeMs = t0 + 5600; drawLoading(); shot("loading");
  char name[32];
  for (int t = 0, f = 0; t <= 7200; t += 300, f++) {
    g_fakeMs = t0 + t; drawLoading();
    std::snprintf(name, sizeof(name), "loading_%03d", f);
    shot(name);
  }
}

static void renderCutscenes() {
  struct C { const char* file; const Script* sc; uint8_t line; uint8_t zone; bool outro; };
  const C list[] = {
    {"prologo",            &SC_PROLOGUE,   2, 0, false},
    {"prologo-sino",       &SC_PROLOGUE,   4, 0, false},
    {"dialogo",            &INTRO[0],      0, 0, false},
    {"cutscene-cap2",      &INTRO[1],      0, 1, false},
    {"cutscene-cap3",      &INTRO[2],      0, 2, false},
    {"final",              &SC_OUTRO,      0, 2, true},
    {"final-verdadeiro",   &SC_OUTRO_TRUE, 0, 2, true},
    {"final-sino",         &SC_OUTRO_BELL, 2, 2, true},
    {"epilogo",            &SC_EPILOGUE,   3, 2, true},
  };
  for (const C& c : list) {
    resetProgress();
    g_fakeMs = 500000;
    curZone = c.zone;
    finishedTrue = c.sc != &SC_OUTRO;
    startCutscene(c.sc, c.outro);
    cutPrologue = c.sc == &SC_PROLOGUE;
    cutLine = c.line;
    stateMs = g_fakeMs - 2000;
    gfxp = &canvas;
    drawCutscene();
    shot(c.file);
  }
}

static void renderMapDiary() {
  // meio do jogo: capitulo 2, 6 regioes vistas, Vela na praca
  g_fakeMs = 600000;
  play(33, 20, DIR_RIGHT, 0, 1);
  flamesMask = 0;
  const int got[] = {0, 1, 3, 5, 7};
  for (int i : got) flamesMask |= 1u << i;
  const char* seen[] = {"Cemiterio", "Tumulo Secreto", "Salao das Velas",
                        "Praca das Velas", "Biblioteca Morta", "Poco das Almas"};
  visitedMask = 0;
  for (const char* n : seen)
    for (int r = 0; r < N_REGIONS; r++)
      if (!std::strcmp(REGIONS[r].name, n)) visitedMask |= 1u << r;
  chestsMask = 1; maxLives = 4; lives = 4;
  pagesMask = 0x3;
  cpCandleTx = 13; cpCandleTy = 16; cpX = 13 * TILE + 8; cpY = 17 * TILE + 8;
  deaths = 2; playSeconds = 23 * 60 + 41;
  curZone = 1;
  drawMap();
  shot("mapa");
  // mapa la embaixo, nas catacumbas (rolou sozinho)
  px = 6 * TILE + 8; py = 43 * TILE + 8;
  curRegion = regionAt(px, py);
  visitedMask |= 1u << curRegion;
  drawMap();
  shot("mapa-catacumbas");
  px = 33 * TILE + 8; py = 20 * TILE + 12; curRegion = regionAt(px, py);
  drawDiary();
  shot("diario");
  pagesMask = 0x0B;  // 3 memorias lidas
  pageView = 3;
  drawPages();
  shot("memorias");
}

// mundo inteiro com os tiles de verdade (64x48 tiles = 1024x768)
static void renderWorld() {
  lgfx::LGFX_Sprite big;
  big.setColorDepth(16);
  if (!big.createSprite(MAP_W * TILE, CRYPT_H * TILE)) { std::puts("sem RAM"); std::exit(1); }
  resetProgress();
  resetGhosts();
  g_fakeMs = 700000;
  gfxp = &big;
  for (int ty = 0; ty < CRYPT_H; ty++)
    for (int tx = 0; tx < MAP_W; tx++) drawTile(tx, ty, tx * TILE, ty * TILE);
  for (int i = 0; i < TOTAL_FLAMES; i++)
    drawFlameSoul(FLAMES[i].tx * TILE + 8, FLAMES[i].ty * TILE + 10, i * 1.7f);
  for (int k = 0; k < 2; k++) drawKeyItem(KEY_TILE[k][0] * TILE + 8, KEY_TILE[k][1] * TILE + 10, k);
  for (int i = 0; i < N_CHESTS; i++) drawChest(CHESTS[i].tx * TILE + 8, CHESTS[i].ty * TILE + 13, false);
  for (int i = 0; i < N_PAGES; i++) drawPageItem(PAGES[i].tx * TILE + 8, PAGES[i].ty * TILE + 10, (float)i);
  for (int i = 0; i < N_SIGNS; i++) drawSignPost(SIGNS[i].tx * TILE + 8, SIGNS[i].ty * TILE + 14);
  for (int i = 0; i < N_NPCS; i++)
    if (NPCS[i].ty < CRYPT_H) drawNpcTop(NPCS[i].tx * TILE + 8, NPCS[i].ty * TILE + 14, (uint8_t)i);
  for (int i = 0; i <= GUARDIAN; i++)
    drawGhostTop((int)ghosts[i].x, (int)ghosts[i].y, ghosts[i].guardian, i * 2.1f);
  drawVela(ZONE_SPAWN[0][0] * TILE + 8, ZONE_SPAWN[0][1] * TILE + 12, DIR_RIGHT, false, false);
  // nome das regioes, no canto de cada uma
  big.setTextSize(1);
  big.setTextDatum(top_left);
  for (int r = 0; r < N_REGIONS; r++) {
    if (r == REGION_AVESSO) continue;           // tem imagem propria
    int x = REGIONS[r].x0 * TILE + 3, y = REGIONS[r].y0 * TILE + 3;
    if (r == 3) y = 31 * TILE + 3;              // Cemiterio: embaixo
    if (r == 7) y = 13 * TILE + 3;              // Praca: no gramado
    if (r == 9) y = 13 * TILE + 3;              // Antecamara
    if (r == 6) { x = 22 * TILE + 3; y = 37 * TILE + 3; }
    int w = big.textWidth(REGIONS[r].name);
    big.fillRoundRect(x - 2, y - 2, w + 5, 12, 3, RGB565(6, 7, 8));
    big.setTextColor(C_GOLD);
    big.drawString(REGIONS[r].name, x, y);
  }
  dump(big, "mundo-completo");
  gfxp = &canvas;

  // o Avesso inteiro (v0.8.0: a cripta espelhada), so com a tinta: sem a
  // escuridao, para dar para ver o mapa (no jogo, so a luz da Vela)
  lgfx::LGFX_Sprite av;
  av.setColorDepth(16);
  const int AH = MAP_H - AV_Y0;
  if (!av.createSprite(MAP_W * TILE, AH * TILE)) { std::puts("sem RAM"); std::exit(1); }
  pagesMask = 1u << PORTAL_PAGE;
  flamesMask = firstN(TOTAL_FLAMES);
  gfxp = &av;
  for (int ty = AV_Y0; ty < MAP_H; ty++)
    for (int tx = 0; tx < MAP_W; tx++) drawTile(tx, ty, tx * TILE, (ty - AV_Y0) * TILE);
  for (int i = 0; i < N_SIGNS; i++)
    if (SIGNS[i].ty >= AV_Y0) drawSignPost(SIGNS[i].tx * TILE + 8, (SIGNS[i].ty - AV_Y0) * TILE + 14);
  const NpcDef& sb = NPCS[N_NPCS - 1];
  drawNpcTop(sb.tx * TILE + 8, (sb.ty - AV_Y0) * TILE + 14, N_NPCS - 1);
  for (int i = ECO_FIRST; i < MAX_GHOST; i++)
    drawGhostTop((int)ghosts[i].x, (int)ghosts[i].y - AV_Y0 * TILE, false, i * 2.1f, 4);
  drawMudoBody(MUDO_LAIR[1][0] * TILE + 8, (MUDO_LAIR[1][1] - AV_Y0) * TILE + 12, false);
  tintBuf((uint16_t*)av.getBuffer(), MAP_W * TILE * AH * TILE);
  drawMudoEyes(MUDO_LAIR[1][0] * TILE + 8, (MUDO_LAIR[1][1] - AV_Y0) * TILE + 12, false);
  for (int i = 0; i < TOTAL_FLAMES; i++)
    drawBlackFlame((MAP_W - 1 - FLAMES[i].tx) * TILE + 8, FLAMES[i].ty * TILE + 12, i * 1.3f);
  for (int i = 0; i < N_DOBRES; i++)
    drawDobreItem(DOBRE_TILE[i][0] * TILE + 8, (DOBRE_TILE[i][1] - AV_Y0) * TILE + 10, i * 1.9f);
  drawVela((MAP_W - 1 - PORTAL_TILE[0][0] - 1) * TILE + 8, PORTAL_TILE[0][1] * TILE + 10,
           DIR_LEFT, false, false);
  av.setTextSize(1);
  av.setTextDatum(top_left);
  for (int r = 0; r < REGION_AVESSO; r++) {   // os nomes ao contrario
    char nm[24];
    avName((int8_t)r, nm, sizeof(nm));
    int x0 = REGIONS[r].x0 * TILE + 3, y = REGIONS[r].y0 * TILE + 3;
    if (r == 3) y = 31 * TILE + 3;
    if (r == 7) y = 13 * TILE + 3;
    if (r == 9) y = 13 * TILE + 3;
    if (r == 6) { x0 = 22 * TILE + 3; y = 37 * TILE + 3; }
    int w = av.textWidth(nm);
    int x = MAP_W * TILE - x0 - w;   // espelhado: o canto vira o outro canto
    av.fillRoundRect(x - 2, y - 2, w + 5, 12, 3, RGB565(6, 7, 8));
    av.setTextColor(RGB565(200, 170, 240));
    av.drawString(nm, x, y);
  }
  dump(av, "mundo-avesso");
  resetProgress();
  gfxp = &canvas;
}

// cartas das fichas: 56x56 com fundo do cartao
static lgfx::LGFX_Sprite* g_card = nullptr;
static void cardBegin() {
  g_card->fillScreen(RGB565(16, 18, 18));
  gfxp = g_card;
}
static void cardTiles(int tx, int ty) {  // tile + vizinhos em volta
  for (int dy = -1; dy <= 1; dy++)
    for (int dx = -1; dx <= 1; dx++)
      drawTile(tx + dx, ty + dy, 4 + (dx + 1) * 16, 4 + (dy + 1) * 16);
}
static void renderCards() {
  lgfx::LGFX_Sprite card;
  card.setColorDepth(16);
  card.createSprite(56, 56);
  g_card = &card;
  resetProgress();
  resetGhosts();
  g_fakeMs = 800000;
  struct K { const char* name; void (*fn)(); };
  const K cards[] = {
    {"vela", [] { drawVela(12, 46, DIR_DOWN, false, false); drawVela(28, 46, DIR_UP, false, false);
                  drawVela(44, 46, DIR_RIGHT, false, false); }},
    {"vela-andando", [] { g_fakeMs = 800110; drawVela(18, 46, DIR_RIGHT, true, false);
                          g_fakeMs = 800330; drawVela(38, 46, DIR_LEFT, true, false); g_fakeMs = 800000; }},
    {"fantasma", [] { drawGhostTop(28, 42, false, 0.0f, 0, 1); }},
    {"guardiao", [] { drawGhostTop(28, 44, true, 0.0f); }},
    {"investida", [] { drawGhostTop(28, 44, true, 0.0f, 1); }},
    {"atordoado", [] { drawGhostTop(28, 46, true, 0.0f, 2); }},
    {"sangue", [] { drawGhostTop(28, 42, false, 1.0f, 3, -1); }},
    {"ancia", [] { drawNpcTop(26, 48, 0); }},
    {"bibliotecario", [] { drawNpcTop(28, 48, 1); }},
    {"ferreiro", [] { drawNpcTop(24, 48, 2); }},
    {"coveiro", [] { drawNpcTop(30, 48, 3); }},
    {"eco", [] { drawNpcTop(26, 46, 4); }},
    {"alma", [] { drawFlameSoul(28, 38, 0.0f); }},
    {"chave-pedra", [] { drawKeyItem(26, 36, 0); }},
    {"chave-silencio", [] { drawKeyItem(26, 36, 1); }},
    {"memoria", [] { drawPageItem(28, 36, 0.0f); }},
    {"gato", [] { drawCat(30, 38, true); }},
    {"patinho", [] { gfx.fillRect(4, 20, 48, 28, C_WATER); drawDuck(28, 34); }},
    {"porta", [] { keysMask = 0; cardTiles(21, 20); }},
    {"altar", [] { cardTiles(60, 20); }},
    {"espinhos", [] { cardTiles(8, 19); }},
    {"bau", [] { drawChest(28, 40, false); }},
    {"morcego", [] { g_fakeMs = 800000; drawBat(20, 28, 46, 0.0f); g_fakeMs = 800090; drawBat(40, 22, 46, 0.0f);
                     g_fakeMs = 800000; }},
    {"capa", [] { gfx.fillTriangle(16, 48, 40, 48, 28, 12, RGB565(150, 146, 140));
                  gfx.fillTriangle(22, 48, 40, 48, 28, 12, RGB565(110, 106, 100));
                  gfx.drawFastHLine(22, 15, 13, C_BONE_D);
                  for (int k = 0; k < 6; k++) gfx.drawPixel(18 + k * 4, 50 + (k % 2), RGB565(90, 86, 80)); }},
    {"coracao", [] { drawHeart(22, 30, true); drawHeart(34, 30, false); }},
    {"vela-acesa", [] { cardTiles(13, 16); gfx.drawCircle(28, 25, 10, RGB565(120, 82, 30)); }},
    {"alavanca", [] { gateOpen = false; cardTiles(1, 43); }},
    {"portao", [] { gateOpen = false; cardTiles(10, 39); }},
    {"tumulos", [] { cardTiles(6, 32); }},
    {"catacumba", [] { cardTiles(2, 41); }},
    {"estatua", [] { cardTiles(44, 42); }},
    // v0.7.0: o Avesso (com a mesma tinta da tela)
    {"reflexo", [] { gfx.fillRect(0, 0, 56, 56, C_FLOOR); drawGhostTop(28, 44, false, 0.0f, 4, 1);
                     tintBuf((uint16_t*)g_card->getBuffer(), 56 * 56); }},
    {"sombra", [] { gfx.fillRect(0, 0, 56, 56, C_FLOOR); drawNpcTop(26, 50, N_NPCS - 1);
                    tintBuf((uint16_t*)g_card->getBuffer(), 56 * 56); }},
    // v0.8.0: o mundo inverso
    {"mudo", [] { gfx.fillRect(0, 0, 56, 56, C_FLOOR); drawMudoBody(28, 52, false);
                  tintBuf((uint16_t*)g_card->getBuffer(), 56 * 56); drawMudoEyes(28, 52, false); }},
    {"vela-negra", [] { cardTiles(MAP_W - 1 - 13, 16 + AV_Y0);
                        tintBuf((uint16_t*)g_card->getBuffer(), 56 * 56); }},
    {"altar-negro", [] { cardTiles(MAP_W - 1 - 60, 20 + AV_Y0);
                         tintBuf((uint16_t*)g_card->getBuffer(), 56 * 56); }},
    {"cova", [] { cardTiles(MAP_W - 1 - 6, 32 + AV_Y0);
                  tintBuf((uint16_t*)g_card->getBuffer(), 56 * 56); }},
    {"chama-negra", [] { gfx.fillRect(0, 0, 56, 56, C_FLOOR);
                         tintBuf((uint16_t*)g_card->getBuffer(), 56 * 56); drawBlackFlame(28, 40, 0.0f); }},
    {"dobre", [] { drawDobreItem(28, 36, 0.0f); }},
    {"portal", [] { pagesMask = 1u << PORTAL_PAGE; cardTiles(57, 44); pagesMask = 0; }},
  };
  for (const K& k : cards) {
    cardBegin();
    k.fn();
    dump(card, std::string("card_") + k.name);
  }
  gfxp = &canvas;
  g_card = nullptr;
}

// ---- video: loading de boot (7,2 s) -> menu (11 s), 24 fps ----
static void renderVideo() {
  const int FPS = 24;
  const float LOAD_S = 7.2f, MENU_S = 11.0f;
  const struct { float t; uint8_t sel; } NAV[] = {{2, 1}, {4, 2}, {6, 3}, {8, 2}};
  int n = (int)((LOAD_S + MENU_S) * FPS);
  unsigned long t0 = 1000000;
  resetProgress();
  gfxp = &canvas;
  g_fakeMs = t0;
  beginLoading(true, ST_MENU, "CRYPTBOUND");
  char name[32];
  for (int i = 0; i < n; i++) {
    float t = (float)i / FPS;
    g_fakeMs = t0 + (unsigned long)(t * 1000);
    if (t < LOAD_S) {
      drawLoading();
    } else {
      float mt = t - LOAD_S;
      if (state != ST_MENU) { state = ST_MENU; stateMs = g_fakeMs; }
      menuSel = 0;
      for (auto& nv : NAV) if (mt >= nv.t) menuSel = nv.sel;
      drawMenu();
    }
    std::snprintf(name, sizeof(name), "v_%04d", i);
    shot(name);
  }
}

// ============================================================
//  Trailer: cenas curtas jogadas pelo proprio loop() do firmware.
//  As entradas entram pelos botoes virtuais do controle do celular
//  (vUp/vA/...), o tempo anda pelo delay() do proprio loop (16 ms por
//  volta) e um quadro sai a cada 1/24 s. Os cartazes, a trilha e a
//  montagem ficam no scripts/gen_trailer.py.
// ============================================================
struct Pad { bool u = false, d = false, l = false, r = false, a = false, b = false; };
static FILE* g_manifest = nullptr;
static int g_frame = 0;
static double g_nextFrame = 0;
static const double TRAILER_FPS = 24.0;
static bool g_trailerFail = false;   // roteiro quebrou (CI acusa)

static void shotBegin(const char* name) {
  g_fakeMs += 20000;          // cenas separadas no tempo do jogo
  g_shotName = name;
  g_shotT0 = g_fakeMs;
  g_frame = 0;
  g_nextFrame = (double)g_fakeMs;
  curSong = SONG_NONE; fanSong = SONG_NONE; curSfx = -1;
  vUp = vDown = vLeft = vRight = vA = vB = vStart = false;
  prevHeldA = prevHeldB = heldA = heldB = false;
  aCharging = false; bWasHeld = false; dimmed = false;
  gfxp = &canvas;
}
static void shotEnd() {
  std::fprintf(g_manifest, "%s %d\n", g_shotName.c_str(), g_frame);
  std::fflush(g_events);
  g_shotName.clear();
}
static void tick(const Pad& p) {
  vUp = p.u; vDown = p.d; vLeft = p.l; vRight = p.r; vA = p.a; vB = p.b;
  vLastMs = g_fakeMs;          // "celular" sempre ligado
  loop();
  while ((double)g_fakeMs >= g_nextFrame) {
    char name[64];
    std::snprintf(name, sizeof(name), "%s_%04d", g_shotName.c_str(), g_frame++);
    shot(name);
    g_nextFrame += 1000.0 / TRAILER_FPS;
  }
}
static double shotT() { return (g_fakeMs - g_shotT0) / 1000.0; }
// roda a cena por 'secs' segundos perguntando ao controle o que apertar
template <class F> static void runFor(double secs, F ctl) {
  unsigned long end = g_shotT0 + (unsigned long)(secs * 1000);
  while (g_fakeMs < end) tick(ctl(shotT()));
}
// direcional para chegar num ponto (pixels); folga de 2 px
static Pad toward(float x, float y, float dead = 2) {
  Pad p;
  if (x > px + dead) p.r = true; else if (x < px - dead) p.l = true;
  if (y > py + dead) p.d = true; else if (y < py - dead) p.u = true;
  return p;
}
static float tcx(float tx) { return tx * TILE + 8; }
static float tcy(float ty) { return ty * TILE + 12; }
static bool pulse(double t, double at, double len = 0.1) { return t >= at && t < at + len; }

// caminho por pontos (tiles); depois do ultimo, fica parado
struct Way { float tx, ty; };
template <size_t N> static Pad followPath(const Way (&w)[N], size_t& k) {
  while (k < N && fabsf(px - tcx(w[k].tx)) <= 2 && fabsf(py - tcy(w[k].ty)) <= 2) k++;
  if (k >= N) return Pad();
  return toward(tcx(w[k].tx), tcy(w[k].ty));
}

static void ghostAt(int i, float tx, float ty) {
  Ghost& g = ghosts[i];
  g.alive = true; g.hp = 1;
  g.x = g.hx = tcx(tx); g.y = g.hy = ty * TILE + 8;
  g.invulnUntil = 0; g.nextTurnMs = 0;
}

// --- as cenas ---
static void trailerPrologue() {
  shotBegin("prologo");
  resetProgress();
  startZone(0, true);
  cutPrologue = true;
  startCutscene(&SC_PROLOGUE, false);
  runFor(5.6, [](double t) {
    Pad p; p.a = pulse(t, 2.7); return p;
  });
  shotEnd();
}
static void trailerCemetery() {
  shotBegin("cemiterio");
  play(2, 21, DIR_RIGHT, 0, 1);
  static const Way w[] = {{6, 21}, {7, 19}, {7, 16}};
  size_t k = 0;
  runFor(3.2, [&](double) { return followPath(w, k); });
  shotEnd();
}
static void trailerWalk(const char* name, float tx, float ty, Dir d, int souls,
                        uint8_t keys, float gx, float gy, double secs) {
  shotBegin(name);
  play(tx, ty, d, souls, keys);
  runFor(secs, [&](double) { return toward(tcx(gx), tcy(gy)); });
  shotEnd();
}
static void trailerKey() {
  shotBegin("chave");
  play(40, 7, DIR_UP, 8, 1);
  runFor(2.6, [](double) { return toward(tcx(40), tcy(3)); });
  shotEnd();
}
static void trailerSoul() {
  shotBegin("alma");
  play(28, 14, DIR_LEFT, 5, 1);
  runFor(2.4, [](double) { return toward(tcx(24), tcy(14)); });
  shotEnd();
}
static void setupGhostFight() {
  play(16, 24, DIR_RIGHT, 6, 1);
  maxLives = 5; lives = 5;
  for (int i = 0; i < MAX_GHOST; i++) ghosts[i].alive = false;
  ghostAt(0, 17.3f, 23.9f);   // perto: cai no primeiro golpe
  ghostAt(1, 13.0f, 23.2f);   // os outros chegam durante a carga
  ghostAt(2, 19.3f, 23.0f);
  ghostAt(3, 17.0f, 26.9f);
}
static void trailerGhosts() {
  shotBegin("fantasmas");
  setupGhostFight();
  runFor(2.5, [](double t) {
    Pad p;
    p.a = pulse(t, 0.2) || (t >= 0.42 && t < 1.14);   // golpe, depois carrega
    return p;
  });
  shotEnd();
}
// o Avesso (v0.7.0): entra pela fenda do Ossuario...
static void trailerPortal() {
  shotBegin("portal");
  play(54, 44, DIR_RIGHT, 9, 1);
  for (int i = 0; i < GUARDIAN; i++) ghosts[i].alive = false;   // so a fenda
  pagesMask = 1u << PORTAL_PAGE;
  visitedMask = 0x7FF;
  runFor(3.0, [](double t) {
    Pad p;
    if (!inAvesso()) p = toward(tcx(57), tcy(44), 1);
    p.a = pulse(t, 2.2);
    return p;
  });
  shotEnd();
}
// ...e anda pelo reflexo da praca, no escuro: o Reflexo vem ao contrario
static void trailerMirror() {
  shotBegin("avesso");
  play(MAP_W - 1 - 41, 22 + AV_Y0, DIR_RIGHT, 9, 1);
  pagesMask = 1u << PORTAL_PAGE;
  visitedMask = 0x1FFF;
  avVisitedMask = 0xFFF;
  maxLives = 5; lives = 5;
  ghosts[ECO_FIRST + 1].alive = ghosts[ECO_FIRST + 2].alive = false;
  Ghost& e = ghosts[ECO_FIRST];
  e.x = e.hx = tcx(MAP_W - 1 - 31); e.y = e.hy = (22 + AV_Y0) * TILE + 10;
  static double lastA;
  lastA = -1;
  runFor(3.0, [&](double t) {
    Pad p;
    float d = sqrtf(dist2(px, py, e.x, e.y));
    if (t < 0.4) return p;                         // parado: ele tambem
    if (e.alive && d > 22) p.r = true;             // direita: ele vem pela esquerda
    else if (e.alive && t - lastA > 0.3) { p.a = true; lastA = t; }
    return p;
  });
  shotEnd();
}
// o Mudo: so os olhos no breu, o coracao acelera, e a chama cheia o empurra
static void trailerMudo() {
  shotBegin("mudo");
  play(MAP_W - 1 - 30, 22 + AV_Y0, DIR_LEFT, 9, 1);
  pagesMask = 1u << PORTAL_PAGE;
  visitedMask = 0x1FFF;
  avVisitedMask = 0xFFF;
  maxLives = 5; lives = 5;
  dobresMask = 1;
  for (int i = ECO_FIRST; i < MAX_GHOST; i++) ghosts[i].alive = false;
  mudoOn = true; mudoGoneUntil = 0; mudoStunUntil = 0; mudoBeatMs = 0;
  mudoX = px - 118; mudoY = py + 2;
  static bool released;
  released = false;
  runFor(5.6, [&](double t) {
    Pad p;
    float d = sqrtf(dist2(px, py, mudoX, mudoY));
    if (t > 0.6 && !released) {
      if (d > 34) p.a = true;                      // junta a chama esperando
      else released = true;                        // solta: explosao
    }
    return p;
  });
  if (!released || g_fakeMs > mudoStunUntil + 3000) {
    std::fprintf(stderr, "trailer: o Mudo nao foi empurrado\n");
    g_trailerFail = true;
  }
  shotEnd();
}

// Guardiao: foge da investida, golpeia quando ele fica tonto
static void trailerGuardian() {
  shotBegin("guardiao");
  play(56, 22, DIR_RIGHT, 10, 3);
  maxLives = 5; lives = 5; hasBoot = true;
  cpCandleTx = 61; cpCandleTy = 19; cpX = 60 * TILE; cpY = 19 * TILE;
  for (int i = 0; i < GUARDIAN; i++) ghosts[i].alive = false;  // so o trono
  ghosts[GUARDIAN].modeUntil = g_fakeMs + 900;
  unsigned long deadAt = 0;
  double lastA = 0;
  const double LIMIT = 16.0;
  unsigned long end = g_shotT0 + (unsigned long)(LIMIT * 1000);
  // a Vela fica dentro do salao do trono
  auto keepIn = [](float x, float y) {
    x = std::min(std::max(x, 56.0f * TILE + 8), 62.0f * TILE + 8);
    y = std::min(std::max(y, 17.0f * TILE + 12), 26.0f * TILE + 12);
    return toward(x, y, 1.0f);
  };
  while (g_fakeMs < end) {
    Ghost& g = ghosts[GUARDIAN];
    double t = shotT();
    Pad p;
    if (state == ST_DIALOG) {
      // fala do Guardiao: deixa ler a primeira linha
    } else if (g.alive) {
      float dx = px - g.x, dy = py - g.y;
      float d = sqrtf(dx * dx + dy * dy) + 0.01f;
      if (g.mode == GM_WINDUP || g.mode == GM_DASH) {
        // sai de lado da linha da investida
        float l = sqrtf(g.dvx * g.dvx + g.dvy * g.dvy) + 0.01f;
        float sx = -g.dvy / l, sy = g.dvx / l;
        if (sx * dx + sy * dy < 0) { sx = -sx; sy = -sy; }
        p = keepIn(px + sx * 30, py + sy * 30);
      } else if (g.mode == GM_STUN) {
        if (d > 26) p = toward(g.x, g.y + 4, 3);
        else if (t - lastA > 0.3) { p.a = true; lastA = t; }
      } else if (d < 48) {
        p = keepIn(px + dx / d * 30, py + dy / d * 30);
      } else if (d > 70) {
        p = toward(g.x, g.y, 4);
      }
    }
    tick(p);
    if (!g.alive && !deadAt) deadAt = g_fakeMs;
    if (deadAt && g_fakeMs - deadAt > 2000) break;
  }
  if (ghosts[GUARDIAN].alive) g_trailerFail = true;
  std::fprintf(stderr, "guardiao: %s em %.1fs, vidas %d\n",
               ghosts[GUARDIAN].alive ? "VIVO" : "vencido", shotT(), lives);
  shotEnd();
}
static void trailerPage() {
  shotBegin("memoria");
  play(15, 34, DIR_LEFT, 4, 0);
  runFor(2.6, [](double) { return toward(tcx(12), tcy(34)); });
  shotEnd();
}
static void trailerCat() {
  shotBegin("gato");
  play(34, 3.4f, DIR_UP, 6, 1);
  runFor(3.2, [](double t) {
    Pad p;
    for (int i = 0; i < 10; i++) if (pulse(t, 0.2 + i * 0.26)) p.a = true;
    return p;
  });
  shotEnd();
}
static void trailerDuck() {
  shotBegin("pato");
  play(27, 32, DIR_RIGHT, 7, 1);
  runFor(2.4, [](double t) {
    Pad p;
    if (t < 0.4) p = toward(tcx(29.4f), tcy(32));
    p.a = pulse(t, 0.7);
    return p;
  });
  shotEnd();
}
static void trailerParty() {
  shotBegin("festa");
  setupGhostFight();
  partyMode = true;
  runFor(2.1, [](double t) { Pad p; p.a = t >= 0.2 && t < 0.92; return p; });
  partyMode = false;
  shotEnd();
}
static void trailerDance() {
  shotBegin("danca");
  play(33, 20, DIR_DOWN, 6, 1);
  lastInputMs = g_fakeMs - DANCE_AFTER_MS + 200;
  runFor(2.2, [](double) { return Pad(); });
  shotEnd();
}
static void trailerEnding() {
  shotBegin("final");
  resetProgress();
  curZone = 2;
  finished = true; finishedTrue = true; hasBadalo = true;
  startCutscene(&SC_OUTRO_BELL, true);
  runFor(5.0, [](double t) { Pad p; p.a = pulse(t, 2.5); return p; });
  shotEnd();
}
static void trailerMenu() {
  shotBegin("menu");
  resetProgress();
  state = ST_MENU; stateMs = g_fakeMs; menuSel = 0;
  runFor(3.0, [](double) { return Pad(); });
  shotEnd();
}
static void renderTrailer() {
  g_manifest = std::fopen((g_out + "/manifest.txt").c_str(), "w");
  g_events = std::fopen((g_out + "/events.txt").c_str(), "w");
  if (!g_manifest || !g_events) { std::perror("trailer"); std::exit(1); }
  trailerPrologue();
  trailerCemetery();
  trailerWalk("biblioteca", 28, 10, DIR_UP, 6, 1, 28, 5, 1.8);
  trailerWalk("ponte", 27, 32, DIR_RIGHT, 7, 1, 37, 32, 1.8);
  trailerWalk("catacumbas", 3, 43, DIR_RIGHT, 7, 1, 14, 43, 1.8);
  trailerKey();
  trailerSoul();
  trailerGhosts();
  trailerPortal();
  trailerMirror();
  trailerMudo();
  trailerGuardian();
  trailerPage();
  trailerCat();
  trailerDuck();
  trailerParty();
  trailerDance();
  trailerEnding();
  trailerMenu();
  std::fclose(g_manifest);
  std::fclose(g_events);
  g_events = nullptr;
}

int main(int argc, char** argv) {
  if (argc < 3) { std::fprintf(stderr, "uso: render media|video|trailer <pasta>\n"); return 2; }
  g_out = argv[2];
  setup();   // cria o framebuffer como no aparelho
  gfxp = &canvas;
  std::string mode = argv[1];
  if (mode == "video") {
    renderVideo();
  } else if (mode == "trailer") {
    renderTrailer();
    if (g_trailerFail) { std::fprintf(stderr, "trailer: roteiro falhou\n"); return 1; }
  } else {
    renderRegions();
    renderGameplay();
    renderEggs();
    renderAvesso();
    renderV09();
    renderV10();
    renderEnglish();
    renderGif();
    renderMenus();
    renderCutscenes();
    renderMapDiary();
    renderWorld();
    renderCards();
  }
  return 0;
}
