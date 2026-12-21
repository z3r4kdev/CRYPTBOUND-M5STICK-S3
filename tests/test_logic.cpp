// ============================================================
//  Testes de logica do CRYPTBOUND fora do hardware.
//  Compila o proprio cryptbound.ino com stubs das bibliotecas
//  (tests/stubs) e verifica mapa, alcancabilidade, save, trilha,
//  combate, Guardiao, baus, checkpoints, controle web e textos
//  que vazariam da tela. Nao substitui teste no aparelho.
//
//    g++ -std=c++17 -I tests/stubs tests/test_logic.cpp -o t && ./t
// ============================================================
#include <cctype>
#include <cstdio>
#include <map>
#include <queue>
#include <set>
#include <string>
#include <vector>

#include "M5Unified.h"
#include "Preferences.h"
#include "WiFi.h"

unsigned long g_fakeMs = 1000;
std::vector<TextOverflow> g_textOverflows;
std::vector<std::string> g_drawnTexts;
bool g_recordTexts = false;
long g_drawCalls = 0;
std::map<std::string, double> g_nvs;
FakeM5 M5;
FakeWiFi WiFi;

#include "../cryptbound/cryptbound.ino"

static int g_fail = 0, g_pass = 0;
#define CHECK(cond, ...)                                              \
  do {                                                                \
    if (cond) { g_pass++; }                                           \
    else { g_fail++; std::printf("  FALHOU %s:%d: ", __FILE__, __LINE__); \
           std::printf(__VA_ARGS__); std::printf("\n"); }             \
  } while (0)

static bool walkable(int tx, int ty, uint8_t keys, bool gate = false) {
  uint8_t saved = keysMask;
  bool savedGate = gateOpen;
  keysMask = keys;
  gateOpen = gate;
  bool ok = !tileSolid(tileAt(tx, ty));
  keysMask = saved;
  gateOpen = savedGate;
  return ok;
}

// BFS por tiles a partir de um ponto, com um conjunto de chaves; com
// portal = true, pisar numa fenda 'Q' leva ao reflexo dela (v0.8.0:
// (x, y) <-> (63 - x, y +- 48))
static std::set<std::pair<int, int>> reach(int sx, int sy, uint8_t keys,
                                           bool gate = false, bool portal = true) {
  std::set<std::pair<int, int>> seen;
  std::queue<std::pair<int, int>> q;
  q.push({sx, sy});
  seen.insert({sx, sy});
  const int D[4][2] = {{1, 0}, {-1, 0}, {0, 1}, {0, -1}};
  while (!q.empty()) {
    auto [x, y] = q.front();
    q.pop();
    for (auto& d : D) {
      int nx = x + d[0], ny = y + d[1];
      if (!walkable(nx, ny, keys, gate) || seen.count({nx, ny})) continue;
      seen.insert({nx, ny});
      q.push({nx, ny});
      if (portal && (keys & 1) && tileAt(nx, ny) == 'Q') {  // memoria 6 pede a chave de pedra
        int mx = MAP_W - 1 - nx, my = ny < AV_Y0 ? ny + AV_Y0 : ny - AV_Y0;
        if (!seen.count({mx, my})) {
          seen.insert({mx, my});
          q.push({mx, my});
        }
      }
    }
  }
  return seen;
}

// tile andavel vizinho (o item pode ficar num tile andavel ou colado)
static bool touchable(const std::set<std::pair<int, int>>& r, int tx, int ty) {
  if (r.count({tx, ty})) return true;
  return r.count({tx + 1, ty}) || r.count({tx - 1, ty}) ||
         r.count({tx, ty + 1}) || r.count({tx, ty - 1});
}

static void resetAll() {
  g_nvs.clear();
  language = LANG_PT;
  resetProgress();
  volumeLvl = 2;
  applyVolume();
  lives = maxLives;
  resetGhosts();
  state = ST_PLAY;
  hurtUntil = 0;
  toastUntil = 0;
  lastInputMs = g_fakeMs;   // ninguem "parado" (senao a Vela danca)
}

static void testMap() {
  std::printf("[mapa]\n");
  const std::string valid = "#.,+AtBCP^~=ofDE@bwxkSTLGQY";
  for (int y = 0; y < CRYPT_H; y++)
    CHECK((int)std::strlen(WORLD[y]) == MAP_W, "linha %d tem %zu colunas", y,
          std::strlen(WORLD[y]));
  for (int y = 0; y < MAP_H; y++) {
    for (int x = 0; x < MAP_W; x++) {
      char c = tileAt(x, y);
      CHECK(valid.find(c) != std::string::npos, "char invalido '%c' em %d,%d", c, x, y);
      if (x == 0 || y == 0 || x == MAP_W - 1 || y == MAP_H - 1)
        CHECK(c == '#' || c == 'T', "borda aberta em %d,%d", x, y);
    }
  }
  // todo tile andavel pertence a uma regiao (curRegion/nevoa do mapa)
  int orphan = 0;
  for (int y = 0; y < MAP_H; y++)
    for (int x = 0; x < MAP_W; x++)
      if (walkable(x, y, 3, true) && regionAt(x * TILE + 8, y * TILE + 8) < 0 &&
          !std::strchr("DEGo", tileAt(x, y)))  // portas e arcos ficam na divisa
        orphan++;
  CHECK(orphan == 0, "%d tiles andaveis fora de qualquer regiao", orphan);
}

static void testPlacement() {
  std::printf("[posicoes]\n");
  for (int i = 0; i < TOTAL_FLAMES; i++)
    CHECK(walkable(FLAMES[i].tx, FLAMES[i].ty, 3), "chama %d em tile solido", i);
  for (int k = 0; k < 2; k++)
    CHECK(walkable(KEY_TILE[k][0], KEY_TILE[k][1], 3), "chave %d em tile solido", k);
  for (int i = 0; i < N_CHESTS; i++)
    CHECK(walkable(CHESTS[i].tx, CHESTS[i].ty, 3), "bau %d em tile solido", i);
  for (int i = 0; i <= GUARDIAN; i++)
    CHECK(boxFree(GHOST_HOME[i][0] * TILE + 8, GHOST_HOME[i][1] * TILE + 8),
          "fantasma %d nasce dentro de parede", i);
  for (int z = 0; z < N_ZONES; z++) {
    CHECK(boxFree(ZONE_SPAWN[z][0] * TILE + 8, ZONE_SPAWN[z][1] * TILE + 8),
          "spawn do capitulo %d bloqueado", z);
    CHECK(zoneAt(ZONE_SPAWN[z][0] * TILE + 8, ZONE_SPAWN[z][1] * TILE + 8) == z,
          "spawn %d fora do capitulo", z);
  }
  for (int i = 0; i < N_NPCS; i++)
    CHECK(walkable(NPCS[i].tx, NPCS[i].ty, 3), "NPC %d em tile solido", i);
  for (int i = 0; i < N_SIGNS; i++)
    CHECK(walkable(SIGNS[i].tx, SIGNS[i].ty, 3), "placa %d em tile solido", i);
  for (int i = 0; i < N_PAGES; i++) {
    CHECK(walkable(PAGES[i].tx, PAGES[i].ty, 3), "memoria %d em tile solido", i);
    CHECK(tileAt(PAGES[i].tx, PAGES[i].ty) != '^', "memoria %d sobre espinho", i);
  }
  CHECK(tileAt(LEVER_TX, LEVER_TY) == 'L', "alavanca fora do tile L");
  // portao: fechado bloqueia, aberto deixa passar; vizinhos de cima e
  // de baixo andaveis (senao o atalho nao liga nada)
  int gx = -1, gy = -1;
  for (int y = 0; y < CRYPT_H; y++)
    for (int x = 0; x < MAP_W; x++)
      if (WORLD[y][x] == 'G') { gx = x; gy = y; }
  CHECK(gx >= 0, "mapa sem portao G");
  CHECK(!walkable(gx, gy, 3, false) && walkable(gx, gy, 3, true), "portao nao abre");
  CHECK(walkable(gx, gy - 1, 0) && walkable(gx, gy + 1, 0), "portao nao liga nada");
  // nenhum espinho no tile de uma chama/bau (seria armadilha injusta)
  for (int i = 0; i < TOTAL_FLAMES; i++)
    CHECK(tileAt(FLAMES[i].tx, FLAMES[i].ty) != '^', "chama %d sobre espinho", i);
}

static void testReachability() {
  std::printf("[alcancabilidade com progressao de chaves]\n");
  int sx = ZONE_SPAWN[0][0], sy = ZONE_SPAWN[0][1];
  auto r0 = reach(sx, sy, 0);
  CHECK(touchable(r0, KEY_TILE[0][0], KEY_TILE[0][1]),
        "chave de pedra inalcancavel sem chaves");
  CHECK(!r0.count({ZONE_SPAWN[1][0], ZONE_SPAWN[1][1]}),
        "capitulo 2 acessivel sem a chave de pedra");
  auto r1 = reach(sx, sy, 1);
  CHECK(touchable(r1, KEY_TILE[1][0], KEY_TILE[1][1]),
        "chave do silencio inalcancavel com a chave de pedra");
  CHECK(!r1.count({ZONE_SPAWN[2][0], ZONE_SPAWN[2][1]}),
        "capitulo 3 acessivel sem a chave do silencio");
  auto r2 = reach(sx, sy, 3);
  for (int i = 0; i < TOTAL_FLAMES; i++)
    CHECK(touchable(r2, FLAMES[i].tx, FLAMES[i].ty), "chama %d inalcancavel", i);
  for (int i = 0; i < N_CHESTS; i++)
    CHECK(touchable(r2, CHESTS[i].tx, CHESTS[i].ty), "bau %d inalcancavel", i);
  CHECK(touchable(r2, 60, 20), "altar inalcancavel");
  for (int i = 0; i < N_NPCS; i++)
    CHECK(touchable(r2, NPCS[i].tx, NPCS[i].ty), "NPC %d inalcancavel", i);
  for (int i = 0; i < N_SIGNS; i++)
    CHECK(touchable(r2, SIGNS[i].tx, SIGNS[i].ty), "placa %d inalcancavel", i);
  for (int i = 0; i < N_PAGES; i++)
    CHECK(touchable(r2, PAGES[i].tx, PAGES[i].ty), "memoria %d inalcancavel", i);
  // Catacumbas: so com a chave de pedra (desce pelo Poco); a alavanca
  // e alcancavel e o portao aberto liga as Catacumbas ao Cemiterio
  int cat = -1;
  for (int g = 0; g < N_REGIONS; g++)
    if (std::string(REGIONS[g].name) == "Catacumbas") cat = g;
  CHECK(cat >= 0, "regiao Catacumbas sumiu");
  auto inRegion = [&](const std::set<std::pair<int, int>>& r, int g) {
    for (auto& t : r)
      if (regionAt(t.first * TILE + 8, t.second * TILE + 8) == g) return true;
    return false;
  };
  CHECK(!inRegion(r0, cat), "Catacumbas acessiveis sem chave");
  CHECK(inRegion(r1, cat), "Catacumbas inacessiveis com a chave de pedra");
  CHECK(touchable(r1, LEVER_TX, LEVER_TY), "alavanca inalcancavel");
  auto rg = reach(sx, sy, 0, true);
  CHECK(inRegion(rg, cat), "portao aberto nao liga o Cemiterio as Catacumbas");
  for (int g = 0; g < N_REGIONS; g++) {
    bool any = false;
    for (auto& t : r2)
      if (regionAt(t.first * TILE + 8, t.second * TILE + 8) == g) { any = true; break; }
    CHECK(any, "regiao %s inalcancavel", REGIONS[g].name);
  }
  // pelo menos 8 almas alcancaveis antes da porta do silencio? (nao exigido)
  int before = 0;
  for (int i = 0; i < TOTAL_FLAMES; i++)
    if (touchable(r1, FLAMES[i].tx, FLAMES[i].ty)) before++;
  CHECK(before >= FLAMES_FOR_THRONE, "so %d almas antes do capitulo 3", before);
}

static void testSave() {
  std::printf("[save v3 e migracao]\n");
  resetAll();
  px = 300.5f; py = 200.25f; facing = DIR_UP;
  flamesMask = 0x1A5; keysMask = 3; visitedMask = 0x2F3; unlockedZone = 2;
  finished = true; finishedTrue = false; volumeLvl = 3; chestsMask = 5;
  hasBoot = true; maxLives = 5; deaths = 7; playSeconds = 4321;
  cpX = 410; cpY = 330; wifiOn = false; pagesMask = 0x2D; gateOpen = true;
  saveProgress();
  resetProgress(); px = py = 0; facing = DIR_DOWN; volumeLvl = 0; wifiOn = true;
  CHECK(pagesMask == 0 && !gateOpen, "resetProgress nao zerou memorias/portao");
  loadProgress();
  CHECK(px == 300.5f && py == 200.25f, "posicao nao voltou (%f,%f)", px, py);
  CHECK(facing == DIR_UP, "direcao nao voltou");
  CHECK(flamesMask == 0x1A5 && keysMask == 3 && visitedMask == 0x2F3, "progresso");
  CHECK(unlockedZone == 2 && finished && !finishedTrue, "capitulo/final");
  CHECK(volumeLvl == 3 && chestsMask == 5 && hasBoot && maxLives == 5, "v0.4 itens");
  CHECK(deaths == 7 && playSeconds == 4321, "estatisticas");
  CHECK(cpX == 410 && cpY == 330, "checkpoint");
  CHECK(!wifiOn, "wifi");
  CHECK(pagesMask == 0x2D && gateOpen, "memorias/portao (v0.5) nao voltaram");

  // save da v0.3 (ver 2): som OFF vira volume mudo; itens novos zerados
  g_nvs.clear();
  Preferences p;
  p.begin("cryptbound", false);
  p.putUChar("ver", 2); p.putFloat("posx", 100); p.putFloat("posy", 120);
  p.putUInt("flames", 3); p.putUChar("keys", 1); p.putBool("sound", false);
  p.end();
  maxLives = 5; hasBoot = true;
  loadProgress();
  CHECK(volumeLvl == 0 && !soundOn, "v0.3 som OFF -> volume mudo");
  CHECK(maxLives == 3 && !hasBoot && chestsMask == 0, "v0.3 sem itens novos");
  CHECK(flamesMask == 3 && keysMask == 1 && px == 100, "v0.3 progresso mantido");
  CHECK(pagesMask == 0 && !gateOpen, "v0.3 sem memorias/portao");

  // save corrompido: valores fora da faixa sao saneados
  g_nvs.clear();
  p.begin("cryptbound", false);
  p.putUChar("ver", 3); p.putFloat("posx", -50); p.putUChar("vol", 9);
  p.putChar("maxlives", 42); p.putUChar("facing", 7); p.putUInt("flames", 0xFFFFFFFF);
  p.putUChar("pages", 0xFF);
  p.end();
  loadProgress();
  CHECK(px > 0 && volumeLvl <= 3 && maxLives == 3 && (uint8_t)facing <= 3,
        "save corrompido nao foi saneado");
  CHECK(flamesTotal() == TOTAL_FLAMES, "mascara de almas nao limitada");
  CHECK(pagesTotal() == N_PAGES && pagesMask < (1u << N_PAGES), "mascara de memorias");
}

static void testMusicTables() {
  std::printf("[trilha]\n");
  for (int s = 0; s < SONG_COUNT; s++) {
    const SongDef& d = SONGS[s];
    for (int i = 0; i < d.count; i++) {
      CHECK(d.ev[i].voice < 6, "tema %d evento %d voz %d", s, i, d.ev[i].voice);
      CHECK(d.ev[i].step < d.loopSteps, "tema %d evento %d fora do loop", s, i);
      if (i) CHECK(d.ev[i].step >= d.ev[i - 1].step, "tema %d fora de ordem", s);
    }
  }
  for (int s = 0; s < SFX_COUNT; s++) {
    const SfxDef& d = SFXS[s];
    for (int i = 0; i < d.count; i++) {
      CHECK(d.notes[i].atMs + d.notes[i].durMs <= d.totalMs, "sfx %d nota %d", s, i);
      CHECK(d.notes[i].chan < 8, "sfx %d canal", s);
      if (i) CHECK(d.notes[i].atMs >= d.notes[i - 1].atMs, "sfx %d fora de ordem", s);
    }
  }
}

static void testCombat() {
  std::printf("[combate, mira automatica e ataque carregado]\n");
  resetAll();
  // fantasma 0 colado a ESQUERDA, Vela olhando para a DIREITA
  Ghost& g = ghosts[0];
  px = g.x + 16; py = g.y; facing = DIR_RIGHT;
  interactOrAttack();
  CHECK(!g.alive, "mira automatica nao acertou o fantasma ao lado");
  CHECK(facing == DIR_LEFT, "nao virou para o alvo");

  // ataque carregado: dois fantasmas em volta
  resetAll();
  ghosts[1].x = 200; ghosts[1].y = 200;
  ghosts[2].x = 230; ghosts[2].y = 200;
  px = 215; py = 215;
  releaseNova();
  CHECK(!ghosts[1].alive && !ghosts[2].alive, "explosao nao libertou os 2");

  // dano, empurrao e morte
  resetAll();
  px = ZONE_SPAWN[0][0] * TILE + 8; py = ZONE_SPAWN[0][1] * TILE + 8;
  int before = lives;
  hurtPlayer(px + 5, py);
  CHECK(lives == before - 1, "dano nao tirou vida");
  hurtPlayer(px + 5, py);
  CHECK(lives == before - 1, "invencibilidade pos-dano falhou");
  for (int i = 0; i < 10 && state != ST_DEAD; i++) { g_fakeMs += 1400; hurtPlayer(px, py + 5); }
  CHECK(state == ST_DEAD && deaths == 1, "morte nao registrada");
}

static void testGuardian() {
  std::printf("[Guardiao]\n");
  resetAll();
  Ghost& g = ghosts[GUARDIAN];
  curRegion = 8;
  // sem 8 almas: imune
  flamesMask = 0x7F;  // 7 almas
  for (int i = 0; i < 3; i++) { g_fakeMs += 800; damageGhost(GUARDIAN, false); }
  CHECK(g.alive && g.hp == GUARDIAN_HP, "Guardiao levou dano com 7 almas");
  // com 8 almas: 3 golpes, invoca 2 fantasmas e cai
  flamesMask = 0xFF;
  g_fakeMs += 800; damageGhost(GUARDIAN, false);
  CHECK(g.hp == 2 && ghosts[GUARDIAN + 1].alive, "1o golpe/invocacao");
  damageGhost(GUARDIAN, false);  // ainda invulneravel
  CHECK(g.hp == 2, "invulnerabilidade do Guardiao falhou");
  g_fakeMs += 800; damageGhost(GUARDIAN, false);
  CHECK(g.hp == 1 && ghosts[GUARDIAN + 2].alive, "2o golpe/invocacao");
  for (int k = GUARDIAN + 1; k < MAX_GHOST; k++)
    CHECK(boxFree(ghosts[k].x, ghosts[k].y), "invocado %d dentro de parede", k);
  g_fakeMs += 800; damageGhost(GUARDIAN, false);
  CHECK(!g.alive && !ghosts[GUARDIAN + 1].alive, "Guardiao nao caiu");

  // investida: aviso -> avanco -> cansado, sem sair do trono
  resetAll();
  curRegion = 8;
  px = g.x - 60; py = g.y;
  g.modeUntil = 0;
  bool sawWindup = false, sawDash = false, sawStun = false;
  for (int f = 0; f < 600; f++) {
    g_fakeMs += 16;
    updateGuardian(g);
    hurtUntil = g_fakeMs + 100000;  // Vela imortal no teste
    sawWindup |= g.mode == GM_WINDUP;
    sawDash |= g.mode == GM_DASH;
    sawStun |= g.mode == GM_STUN;
    CHECK(g.x >= 55 * TILE + 8 - 0.01f && g.x <= 62 * TILE + 8 + 0.01f,
          "Guardiao saiu do trono (x=%f)", g.x);
    CHECK(boxFree(g.x, g.y), "Guardiao dentro de parede");
  }
  CHECK(sawWindup && sawDash && sawStun, "padrao de investida incompleto");

  // altar: bloqueado com o Guardiao vivo, final com ele derrotado
  resetAll();
  flamesMask = 0xFF;
  px = 59 * TILE + 8; py = 21 * TILE + 8;  // perto do altar
  ghosts[GUARDIAN].x = 56 * TILE + 8; ghosts[GUARDIAN].y = 30 * TILE + 8;
  interactOrAttack();
  CHECK(state == ST_PLAY && !finished, "altar abriu com Guardiao vivo");
  ghosts[GUARDIAN].alive = false;
  interactOrAttack();
  CHECK(state == ST_CUTSCENE && finished && !finishedTrue, "final normal");
  resetAll();
  flamesMask = (1u << TOTAL_FLAMES) - 1;
  ghosts[GUARDIAN].alive = false;
  px = 59 * TILE + 8; py = 21 * TILE + 8;
  interactOrAttack();
  CHECK(finishedTrue && cutScript == &SC_OUTRO_TRUE, "final verdadeiro com 14 almas");
  resetAll();
  flamesMask = (1u << TOTAL_FLAMES) - 1;
  pagesMask = (1u << N_PAGES) - 1;
  ghosts[GUARDIAN].alive = false;
  px = 59 * TILE + 8; py = 21 * TILE + 8;
  interactOrAttack();
  CHECK(cutScript == &SC_EPILOGUE, "epilogo com as 6 memorias");
}

static void testChestsCheckpointsPickups() {
  std::printf("[baus, checkpoints e coracoes]\n");
  resetAll();
  for (int i = 0; i < N_CHESTS; i++) {
    px = CHESTS[i].tx * TILE + 8; py = CHESTS[i].ty * TILE + 8 + 14;
    if (!boxFree(px, py)) { py = CHESTS[i].ty * TILE + 8 - 14; }
    if (!boxFree(px, py)) { px = CHESTS[i].tx * TILE + 8 - 14; py = CHESTS[i].ty * TILE + 8; }
    state = ST_PLAY;
    interactOrAttack();
    CHECK(chestsMask & (1u << i), "bau %d nao abriu", i);
  }
  CHECK(maxLives == 5 && lives == 5 && hasBoot, "recompensas dos baus");

  // checkpoint: vela do Salao das Velas (13,16)
  resetAll();
  px = 13 * TILE + 8; py = 17 * TILE + 8;
  CHECK(boxFree(px, py), "posicao de teste do checkpoint bloqueada");
  checkCandles();
  CHECK(cpX == px && cpY == py && cpCandleTx == 13, "checkpoint nao marcou");
  float cx = cpX, cy = cpY;
  px = 3 * TILE + 8; py = 35 * TILE + 8;
  lives = 1; g_fakeMs += 5000; hurtPlayer(px + 3, py);
  CHECK(state == ST_DEAD, "nao morreu");
  respawn();
  CHECK(px == cx && py == cy && lives == maxLives, "nao renasceu no checkpoint");

  // coracao: cai e cura
  resetAll();
  lives = 1;
  px = 100; py = 100;
  spawnHeart(px, py);
  updatePlay();
  CHECK(lives == 2, "coracao nao curou");
}

static void testWebController() {
  std::printf("[controle web]\n");
  resetAll();
  wifiStart();
  g_fakeMs += 10;
  webServer.request("/s", {{"m", "41"}, {"n", "5000"}});  // up + right + b
  CHECK(vUp && vRight && vB && !vDown && !vA, "bitmask do estado");
  webServer.request("/s", {{"m", "0"}, {"n", "4990"}});    // pacote atrasado
  CHECK(vUp, "pacote atrasado nao foi descartado");
  webServer.request("/s", {{"m", "16"}, {"n", "5010"}});
  CHECK(vA && !vUp, "pacote novo");
  g_fakeMs += 900;
  wifiTick();
  CHECK(!vA && !vUp && !vB, "batimento: nao soltou depois de 800ms");
  webServer.request("/s", {{"m", "1"}, {"n", "1"}});   // celular recarregou?
  CHECK(!vUp, "relogio que voltou pouco foi aceito");
  webServer.request("/s", {{"m", "0"}, {"n", "900000"}});
  webServer.request("/s", {{"m", "1"}, {"n", "100"}}); // virada (>60s para tras)
  CHECK(vUp, "virada do relogio nao aceita");
  webServer.request("/input", {{"b", "left"}, {"s", "1"}});
  CHECK(vLeft, "protocolo antigo /input");
  // PR #3: a pagina do controle acompanha o idioma do jogo
  language = LANG_EN;
  webServer.request("/s", {{"m", "0"}, {"n", "900100"}});
  CHECK(webServer.lastBody == "en", "gamepad nao recebeu idioma EN (%s)",
        webServer.lastBody.c_str());
  webServer.request("/", {});
  CHECK(webServer.lastHeaders["Set-Cookie"].find("cb_lang=en") != std::string::npos,
        "gamepad sem cookie de idioma");
  language = LANG_PT;
  webServer.request("/s", {{"m", "0"}, {"n", "900200"}});
  CHECK(webServer.lastBody == "pt", "gamepad nao voltou para PT-BR");
  {
    std::string html(GAMEPAD_HTML);
    CHECK(html.find("en:{fs:'FULLSCREEN'") != std::string::npos && html.find("cb_lang=") != std::string::npos,
          "pagina sem os textos em ingles");
  }
  wifiStop();
  CHECK(!vLeft && !vUp, "wifiStop nao soltou");

  // v0.11.0: joystick analogico (&x=&y= em -100..100)
  resetAll();
  wifiStart();
  vSeq = -1;
  webServer.request("/s", {{"m", "8"}, {"n", "10"}, {"x", "50"}, {"y", "-25"}});
  CHECK(std::fabs(vAx - 0.5f) < 1e-4f && std::fabs(vAy + 0.25f) < 1e-4f && vRight,
        "eixos do joystick (%f %f)", vAx, vAy);
  webServer.request("/s", {{"m", "0"}, {"n", "11"}});   // pagina antiga: sem eixos
  CHECK(vAx == 0 && vAy == 0, "pacote sem eixos manteve o analogico");
  webServer.request("/s", {{"m", "0"}, {"n", "12"}, {"x", "900"}, {"y", "-900"}});
  CHECK(std::fabs(std::sqrt(vAx * vAx + vAy * vAy) - 1) < 1e-3f, "eixos fora da faixa nao cortados");
  webServer.request("/s", {{"m", "0"}, {"n", "13"}, {"x", "lixo"}, {"y", ""}});
  CHECK(vAx == 0 && vAy == 0, "eixo invalido");
  webServer.request("/s", {{"m", "0"}, {"n", "14"}, {"x", "70"}, {"y", "0"}});
  g_fakeMs += 900;
  wifiTick();
  CHECK(vAx == 0 && vAy == 0, "batimento nao soltou o joystick");
  // andar: pouco empurrado anda devagar, ate o fim corre; vira para o lado
  auto walk = [&](const char* x, const char* y, int frames) {
    for (int i = 0; i < MAX_GHOST; i++) ghosts[i].alive = false;
    for (int i = 0; i < N_BATS; i++) bats[i].alive = false;
    px = 23 * TILE + 8; py = 22 * TILE + 8; state = ST_PLAY;
    curRegion = regionAt(px, py); curZone = zoneAt(px, py);
    prevTileChar = tileAt((int)(px / TILE), (int)(py / TILE));
    float x0 = px, y0 = py;
    for (int f = 0; f < frames; f++) {
      static long n = 100;
      webServer.request("/s", {{"m", "0"}, {"n", std::to_string(++n)}, {"x", x}, {"y", y}});
      g_fakeMs += 16; loop();
    }
    return std::make_pair(px - x0, py - y0);
  };
  auto slow = walk("25", "0", 20);
  auto full = walk("100", "0", 20);
  CHECK(slow.first > 0.5f && full.first > slow.first * 2,
        "joystick: devagar %f x cheio %f", slow.first, full.first);
  CHECK(facing == DIR_RIGHT, "joystick nao virou a Vela");
  auto dz = walk("8", "5", 20);
  CHECK(dz.first == 0 && dz.second == 0, "zona morta andou (%f %f)", dz.first, dz.second);
  auto up = walk("0", "-100", 20);
  CHECK(up.second < -10 && facing == DIR_UP, "joystick para cima (%f)", up.second);
  auto diag = walk("70", "70", 20);
  CHECK(diag.first > 5 && diag.second > 5, "diagonal analogica (%f %f)", diag.first, diag.second);
  auto zero = walk("0", "0", 5);
  CHECK(zero.first == 0 && zero.second == 0, "joystick solto ainda anda");
  // dash pelo joystick (B + stick, sem setas): so com a capa
  chestsMask = 1u << CAPE_CHEST;
  dashUntil = dashReadyMs = 0;
  walk("40", "0", 2);
  vSeq = -1;
  webServer.request("/s", {{"m", "32"}, {"n", "1"}, {"x", "40"}, {"y", "0"}});
  g_fakeMs += 16; loop();
  CHECK(g_fakeMs < dashUntil && dashDx > 0.99f, "dash com o joystick (%f)", dashDx);
  // a pagina do controle: um joystick e botoes grandes
  std::string html(GAMEPAD_HTML);
  CHECK(html.find("id=\"zone\"") != std::string::npos && html.find("&x='") != std::string::npos,
        "pagina sem joystick");
  CHECK(html.find("data-b=\"a\"") != std::string::npos && html.find("data-b=\"b\"") != std::string::npos &&
        html.find("data-b=\"start\"") != std::string::npos, "pagina sem A/B/START");
  wifiStop();
}

// ---------- idiomas (PR #3, ampliado na v0.12.0) ----------
static void pressA();
static bool asciiOnly(const char* t) {
  for (const unsigned char* p = (const unsigned char*)t; *p; p++)
    if (*p >= 128) return false;
  return true;
}
// palavras que so existem em portugues: no modo English nenhuma pode
// aparecer na tela (pega texto que ficou sem traducao)
static const char* const PT_WORDS[] = {
  "de", "voce", "nao", "alma", "almas", "chave", "chaves", "fantasma",
  "fantasmas", "capitulo", "capitulos", "guardiao", "memoria", "memorias",
  "dica", "vida", "tempo", "mortes", "ao", "da", "das", "dos", "segure",
  "volta", "conquista", "conquistas", "segredo", "segredos", "mapa",
  "diario", "avesso", "dobre", "dobres", "mudo", "sombra", "sineiro", "bau",
  "baus", "cripta", "com", "para", "uma", "um", "sem", "esta", "aqui",
  "abre", "anda", "trancada", "acesa", "regioes", "objetivo", "proxima",
  "feito", "comecar", "continuar", "jogar", "idioma", "celular", "rede",
  "festa", "pedra", "silencio", "fenda", "reflexo", "badalo", "morcego",
};
static std::string ptWordIn(const std::string& text) {
  std::string w;
  auto check = [&](std::string& cur) -> bool {
    for (auto& c : cur) c = (char)std::tolower((unsigned char)c);
    for (const char* p : PT_WORDS) if (cur == p) return true;
    cur.clear();
    return false;
  };
  for (char c : text) {
    if (std::isalpha((unsigned char)c)) { w += c; continue; }
    if (!w.empty() && check(w)) return w;
  }
  if (!w.empty() && check(w)) return w;
  return "";
}
static void checkLine(const char* t, size_t maxLen, const char* what, int i, int l) {
  CHECK(t && asciiOnly(t) && std::strlen(t) <= maxLen, "%s %d/%d (%s): %s", what, i, l,
        LANG_NAMES[language], t ? t : "(nulo)");
  if (t && isEn()) {
    std::string w = ptWordIn(t);
    CHECK(w.empty(), "%s %d/%d sem traducao (\"%s\"): %s", what, i, l, w.c_str(), t);
  }
}
static void drawAllScreens() {
  unlockedZone = 0; finishedTrue = false;
  for (int i = 0; i < MENU_ITEMS; i++) { menuSel = (uint8_t)i; drawMenu(); }
  newGameArmUntil = g_fakeMs + 1000; menuSel = 1; drawMenu(); newGameArmUntil = 0;
  partyMode = true; drawMenu(); partyMode = false;
  drawHelp(); drawChapters();
  unlockedZone = 2; drawChapters();
  loadingBoot = true;
  for (int st = 0; st < 5; st++) {
    loadingStage = (uint8_t)st;
    loadingStartMs = g_fakeMs - (unsigned long)(st * 1500 + 100);
    drawLoading();
  }
  for (int k = 0; k < N_TIPS * 2 + 2; k++) {   // todas as dicas e o "pula"
    loadingStartMs = g_fakeMs - 2700 - (unsigned long)k * 2400;
    drawLoading();
  }
  loadingBoot = false; loadingStartMs = g_fakeMs;
  beginLoading(false, ST_PLAY, zoneTitle(1)); drawLoading();
  const Script* all[] = {&SC_PROLOGUE, &INTRO[0], &INTRO[1], &INTRO[2], &SC_OUTRO,
                         &SC_OUTRO_TRUE, &SC_EPILOGUE, &SC_OUTRO_BELL, &SC_KEY0,
                         &SC_KEY1, &SC_GUARDIAN, &SC_LEVER, &SC_PORTAL, &SC_MUDO,
                         &SC_BADALO};
  for (const Script* sc : all)
    for (int l = 0; l < sc->n; l++) {
      cutScript = sc; cutLine = (uint8_t)l; drawCutscene();
      drawDialogBox(scriptTitle(*sc), scriptLines(*sc)[l], C_GOLD);
    }
  // dialogos pelo mesmo caminho do jogo (openDialog + caixa)
  for (int i = 0; i < N_NPCS; i++)
    for (int after = 0; after < 2; after++) {
      const char* const* ls = after ? TR(NPC_AFTER[i], NPC_AFTER_EN[i])
                                    : TR(NPCS[i].lines, NPCS_EN[i].lines);
      for (int l = 0; l < 4; l++) drawDialogBox(TR(NPCS[i].name, NPCS_EN[i].title), ls[l], C_FLAME);
    }
  for (int i = 0; i < N_SIGNS; i++)
    for (int l = 0; l < 4; l++)
      drawDialogBox(TR(SIGNS[i].title, SIGNS_EN[i].title), TR(SIGNS[i].lines, SIGNS_EN[i].lines)[l], C_GOLD);
  for (int i = 0; i < 3; i++)
    for (int l = 0; l < 4; l++)
      drawDialogBox(TR(TOMBS[i].title, TOMBS_EN[i].title), TR(TOMBS[i].lines, TOMBS_EN[i].lines)[l], C_BONE_D);
  for (int i = 0; i < N_PAGES; i++) {
    for (int l = 0; l < 4; l++)
      drawDialogBox(TR(PAGES[i].title, PAGES_EN[i].title), TR(PAGES[i].lines, PAGES_EN[i].lines)[l], C_BONE_D);
    pagesMask = (uint8_t)((1u << (i + 1)) - 1); pageView = (uint8_t)i; drawPages();
  }
  pagesMask = 0; drawPages();
  // jogo: HUD, mapa, diario com cada objetivo, conquistas, morte
  state = ST_PLAY;
  px = 23 * TILE + 8; py = 22 * TILE + 8; curRegion = regionAt(px, py);
  camX = px - SCR_W / 2; camY = py - SCR_H / 2;
  drawPlay(); drawMap(); drawDiary();
  struct { uint8_t keys, zone; uint32_t flames; bool fin, tru, guard; } OBJ[] = {
    {0, 0, 0, false, false, true}, {1, 0, 0, false, false, true},
    {1, 1, 0, false, false, true}, {3, 2, 1, false, false, true},
    {3, 2, 0xFF, false, false, true}, {3, 2, 0xFF, false, false, false},
    {3, 2, 0xFF, true, false, false}, {3, 2, 0x3FFF, true, true, false}};
  for (auto& o : OBJ) {
    keysMask = o.keys; unlockedZone = o.zone; flamesMask = o.flames;
    finished = o.fin; finishedTrue = o.tru; ghosts[GUARDIAN].alive = o.guard;
    drawDiary();
  }
  ghosts[GUARDIAN].alive = true;
  // Avesso: HUD, mapa, nomes ao contrario e os tres objetivos de la
  px = (MAP_W - 1 - 23) * TILE + 8; py = (22 + AV_Y0) * TILE + 8;
  curAvRegion = avRegionAt(px, py);
  camX = px - SCR_W / 2; camY = py - SCR_H / 2;
  for (int d = 0; d <= N_DOBRES; d++) {
    dobresMask = (uint8_t)((1u << d) - 1); drawPlay(); drawDiary();
  }
  drawMap(); dobresMask = 0;
  // luta com o Guardiao (barra embaixo)
  px = 57 * TILE + 8; py = 21 * TILE + 8; curRegion = 8;
  camX = px - SCR_W / 2; camY = py - SCR_H / 2; drawPlay();
  for (int m = 0; m < 2; m++) {
    achMask = m ? (uint16_t)((1u << N_ACH) - 1) : 0; drawAchievements();
  }
  achMask = 0;
  for (int d : {0, 1, 13}) {
    deaths = (uint16_t)d; cpX = d == 1 ? 100 : -1;
    drawMessage(TR("A chama apagou...", "The flame died..."), deathSub(), C_BLOOD);
  }
  deaths = 0; cpX = -1;
  for (int i = 0; i < N_CHESTS; i++) { showToast(chestMsg(i)); drawPlay(); }
  for (int i = 0; i < N_ACH; i++) {   // aviso de cada conquista
    achPending = (uint16_t)(1u << i); toastUntil = 0; achAnnounce(); drawPlay();
  }
}
static void testI18n() {
  std::printf("[idiomas PT-BR/English]\n");
  CHECK(sanitizeLang(-1) == LANG_PT && sanitizeLang(0) == LANG_PT &&
            sanitizeLang(1) == LANG_EN && sanitizeLang(99) == LANG_PT,
        "saneamento de idioma");
  // save: o idioma fica, o novo jogo nao apaga, save antigo abre em PT
  resetAll();
  language = LANG_EN;
  saveProgress();
  resetProgress();
  CHECK(language == LANG_EN, "resetProgress apagou o idioma");
  language = LANG_PT;
  loadProgress();
  CHECK(language == LANG_EN, "idioma nao persistiu");
  g_nvs.erase("cryptbound/lang");
  loadProgress();
  CHECK(language == LANG_PT, "save sem idioma devia abrir em PT-BR");
  g_nvs["cryptbound/lang"] = 99;
  loadProgress();
  CHECK(language == LANG_PT, "idioma corrompido nao foi saneado");
  // save corrompido: mascaras cortadas
  g_nvs["cryptbound/keys"] = 0xFF; g_nvs["cryptbound/visited"] = 0xFFFF;
  g_nvs["cryptbound/chests"] = 0xFF;
  loadProgress();
  CHECK(keysMask == 3 && visitedMask == (uint16_t)((1u << N_REGIONS) - 1) &&
            chestsMask == (uint8_t)((1u << N_CHESTS) - 1),
        "mascaras corrompidas nao foram saneadas");
  // menu: o item de idioma troca na hora e salva
  resetAll();
  setup();
  state = ST_MENU; menuSel = 5;
  pressA();
  CHECK(language == LANG_EN && g_nvs["cryptbound/lang"] == LANG_EN, "menu nao trocou para EN");
  state = ST_MENU; menuSel = 5;
  pressA();
  CHECK(language == LANG_PT, "menu nao voltou para PT-BR");

  // tabelas: ASCII, curtas e (em ingles) sem portugues
  for (int lang = 0; lang < N_LANGS; lang++) {
    language = (uint8_t)lang;
    for (int i = 0; i < N_REGIONS; i++) checkLine(regionName(i), 24, "regiao", i, 0);
    for (int z = 0; z < N_ZONES; z++) checkLine(zoneTitle(z), 36, "capitulo", z, 0);
    for (int i = 0; i < N_NPCS; i++)
      for (int l = 0; l < 4; l++) {
        checkLine(npcProgressed(i) ? nullptr : TR(NPCS[i].lines[l], NPCS_EN[i].lines[l]), 38, "NPC", i, l);
        checkLine(TR(NPC_AFTER[i][l], NPC_AFTER_EN[i][l]), 38, "NPC depois", i, l);
      }
    for (int i = 0; i < N_SIGNS; i++)
      for (int l = 0; l < 4; l++)
        checkLine(TR(SIGNS[i].lines[l], SIGNS_EN[i].lines[l]), 38, "placa", i, l);
    for (int i = 0; i < 3; i++)
      for (int l = 0; l < 4; l++)
        checkLine(TR(TOMBS[i].lines[l], TOMBS_EN[i].lines[l]), 38, "lapide", i, l);
    for (int i = 0; i < N_PAGES; i++)
      for (int l = 0; l < 4; l++)
        checkLine(TR(PAGES[i].lines[l], PAGES_EN[i].lines[l]), 38, "memoria", i, l);
    for (int i = 0; i < N_CHESTS; i++) checkLine(chestMsg(i), sizeof(toast) - 1, "bau", i, 0);
    for (int i = 0; i < N_TIPS; i++)
      checkLine(TR(LOADING_TIPS, LOADING_TIPS_EN)[i], 40, "dica", i, 0);
    for (int i = 0; i < N_ACH; i++) checkLine(achName(i), 16, "conquista", i, 0);
  }
  language = LANG_PT;
  CHECK(std::string(regionName(3)) == "Cemiterio", "regiao PT-BR");
  language = LANG_EN;
  CHECK(std::string(regionName(3)) == "Cemetery", "regiao EN");
  CHECK(std::string(npcLines(1)[0]).rfind("LIBRARIAN", 0) == 0, "NPC EN");
  char nm[24];
  avName(3, nm, sizeof(nm));
  CHECK(std::string(nm) == "Yretemec", "nome do reflexo em ingles (%s)", nm);

  // desenha tudo nos dois idiomas: nada vaza; em ingles, nada em portugues
  for (int lang = 0; lang < N_LANGS; lang++) {
    resetAll();
    language = (uint8_t)lang;
    g_textOverflows.clear(); g_drawnTexts.clear();
    g_recordTexts = true;
    drawAllScreens();
    g_recordTexts = false;
    std::set<std::string> uniq;
    for (auto& o : g_textOverflows) uniq.insert(o.text);
    for (auto& t : uniq) std::printf("  texto vaza da tela (%s): \"%s\"\n", LANG_NAMES[lang], t.c_str());
    CHECK(uniq.empty(), "%zu textos vazam da tela em %s", uniq.size(), LANG_NAMES[lang]);
    if (lang == LANG_EN) {
      std::set<std::string> pt;
      for (auto& t : g_drawnTexts) if (!ptWordIn(t).empty()) pt.insert(t);
      for (auto& t : pt) std::printf("  sem traducao: \"%s\"\n", t.c_str());
      CHECK(pt.empty(), "%zu textos em portugues no modo English", pt.size());
      CHECK(g_drawnTexts.size() > 300, "poucas telas desenhadas (%zu)", g_drawnTexts.size());
    }
  }
  language = LANG_PT;
}

// roda o loop() inteiro com entradas pseudo-aleatorias: nada pode
// travar, a Vela nunca entra em parede e todo texto cabe na tela
static void testSimulation() {
  std::printf("[simulacao do loop inteiro]\n");
  resetAll();
  g_textOverflows.clear();
  setup();
  uint32_t rng = 12345;
  auto rnd = [&]() { rng = rng * 1103515245u + 12345u; return (rng >> 16) & 0x7FFF; };
  int states[16] = {0};
  for (int f = 0; f < 60000; f++) {
    if (f % 9 == 0) {
      int r = rnd() % 100;
      M5.BtnA.pressed = r < 22;
      M5.BtnB.pressed = r > 45;
      vUp = rnd() % 5 == 0; vDown = rnd() % 5 == 0;
      vLeft = rnd() % 5 == 0; vRight = rnd() % 5 == 0;
      vStart = rnd() % 97 == 0;
      vLastMs = g_fakeMs;
    }
    if (f == 45000) {  // ultimo quarto em ingles: nada pode sair em portugues
      language = LANG_EN; toastUntil = 0;
      g_drawnTexts.clear(); g_recordTexts = true;
    }
    if (f == 30000) {  // segunda metade: tudo liberado, capitulo 3
      flamesMask = 0xFFF; keysMask = 3; unlockedZone = 2;
      px = ZONE_SPAWN[2][0] * TILE + 8; py = ZONE_SPAWN[2][1] * TILE + 8;
    }
    loop();
    states[state]++;
    if (state == ST_PLAY) {
      CHECK(boxFree(px, py), "Vela dentro de parede em %f,%f (quadro %d)", px, py, f);
      if (!boxFree(px, py)) break;
    }
  }
  g_recordTexts = false;
  {
    std::set<std::string> pt;
    for (auto& t : g_drawnTexts) if (!ptWordIn(t).empty()) pt.insert(t);
    for (auto& t : pt) std::printf("  sem traducao (simulacao): \"%s\"\n", t.c_str());
    CHECK(pt.empty(), "%zu textos em portugues jogando em English", pt.size());
  }
  language = LANG_PT;
  int visited = 0;
  for (int s : states) if (s) visited++;
  CHECK(states[ST_PLAY] > 1000, "simulacao quase nao jogou (%d)", states[ST_PLAY]);
  std::printf("  estados visitados: %d; quadros jogando: %d\n", visited, states[ST_PLAY]);
  // desenha cada tela uma vez para medir os textos
  state = ST_PLAY; drawPlay(); drawMenu(); drawHelp(); drawChapters(); drawMap();
  drawDiary(); cutLine = 0; cutIsOutro = false; drawCutscene(); cutIsOutro = true; drawCutscene();
  finishedTrue = true; drawCutscene(); drawDiary();
  for (int i = 0; i < N_NPCS; i++)
    for (int l = 0; l < 4; l++) {
      drawDialogBox(NPCS[i].name, NPCS[i].lines[l], C_FLAME);
      drawDialogBox(NPCS[i].name, NPC_AFTER[i][l], C_FLAME);
    }
  for (int i = 0; i < N_SIGNS; i++)
    for (int l = 0; l < 4; l++) drawDialogBox(SIGNS[i].title, SIGNS[i].lines[l], C_GOLD);
  for (int i = 0; i < 3; i++)
    for (int l = 0; l < 4; l++) drawDialogBox(TOMBS[i].title, TOMBS[i].lines[l], C_BONE_D);
  // avisos dos segredos (o mais longo: "Segredo 7/7: ...") e a 13a morte
  const char* eggMsgs[] = {"Fuligem gostou de voce!", "QUACK. Ele te julga.",
                           "Lapide falante", "A Vela danca sozinha",
                           "Fuligem ronrona alto", "Fuligem ronrona... 8/9"};
  for (const char* m : eggMsgs) {
    char b[44];
    snprintf(b, sizeof(b), "Segredo 7/7: %s", m);
    showToast(b); drawPlay();
    CHECK(std::strlen(b) < 43, "aviso de segredo cortado: %s", b);
  }
  deaths = 13; state = ST_DEAD; drawMessage("A chama apagou...", deathSub(), C_BLOOD);
  partyMode = true; drawMenu(); drawPlay(); partyMode = false;
  lastInputMs = 0; state = ST_PLAY; drawPlay();  // Vela dancando
  for (int i = 0; i < N_PAGES; i++) {
    for (int l = 0; l < 4; l++) drawDialogBox(PAGES[i].title, PAGES[i].lines[l], C_BONE_D);
    pagesMask = (1u << (i + 1)) - 1; pageView = i; drawPages();
  }
  pagesMask = 0; drawPages(); drawMap();
  const Script* all[] = {&SC_PROLOGUE, &INTRO[0], &INTRO[1], &INTRO[2], &SC_OUTRO,
                         &SC_OUTRO_TRUE, &SC_EPILOGUE, &SC_KEY0, &SC_KEY1,
                         &SC_GUARDIAN, &SC_LEVER};
  for (const Script* sc : all) {
    CHECK(sc->n > 0 && sc->lines, "cena vazia: %s", sc->title);
    for (int l = 0; l < sc->n; l++) {
      CHECK(sc->lines[l] != nullptr, "linha nula em %s", sc->title);
      cutScript = sc; cutLine = l; drawCutscene();
      drawDialogBox(sc->title, sc->lines[l], C_GOLD);
    }
  }
  // mapa rolando: Vela no topo e no fundo do mundo
  py = 2 * TILE; drawMap();
  py = (MAP_H - 2) * TILE; drawMap();
  for (int i = 0; i < N_CHESTS; i++) { showToast(CHESTS[i].msg); drawPlay(); }
  std::set<std::string> uniq;
  for (auto& o : g_textOverflows) uniq.insert(o.text);
  for (auto& t : uniq) std::printf("  texto vaza da tela: \"%s\"\n", t.c_str());
  CHECK(uniq.empty(), "%zu textos vazam da tela", uniq.size());
  CHECK(canvas.pushes > 1000, "framebuffer nao foi usado (%ld)", canvas.pushes);
}

static void testEggs() {
  std::printf("[segredos: gato, patinho, lapides, modo festa, danca]\n");
  auto r = reach(ZONE_SPAWN[0][0], ZONE_SPAWN[0][1], 3, true);
  // o gato fica num tile andavel e alcancavel; lapides sao 't' alcancaveis
  CHECK(walkable(CAT_TX, CAT_TY, 3) && touchable(r, CAT_TX, CAT_TY), "gato inalcancavel");
  for (int i = 0; i < 3; i++) {
    CHECK(tileAt(TOMBS[i].tx, TOMBS[i].ty) == 't', "lapide %d fora de um tumulo", i);
    CHECK(touchable(r, TOMBS[i].tx, TOMBS[i].ty), "lapide %d inalcancavel", i);
  }
  // o patinho nunca sai da agua, em nenhum momento da deriva
  bool dry = false;
  for (unsigned long t = 0; t < 20000; t += 37) {
    g_fakeMs = 100000 + t;
    float dx, dy;
    duckPos(dx, dy);
    for (int ox = -6; ox <= 6; ox += 12)
      for (int oy = -4; oy <= 4; oy += 8)
        if (tileAt((int)((dx + ox) / TILE), (int)((dy + oy) / TILE)) != '~') dry = true;
  }
  CHECK(!dry, "patinho saiu da agua");

  // gato: 9 carinhos enchem a vida e contam o segredo
  resetAll();
  lives = 1;
  px = CAT_TX * TILE + 8; py = (CAT_TY + 1) * TILE + 10; facing = DIR_UP;
  CHECK(boxFree(px, py), "posicao de teste do gato bloqueada");
  for (int k = 0; k < CAT_PETS - 1; k++) { state = ST_PLAY; interactOrAttack(); }
  CHECK(!(eggsMask & (1u << EGG_CAT)) && lives == 1, "gato contou antes dos 9");
  interactOrAttack();
  CHECK((eggsMask & (1u << EGG_CAT)) && lives == maxLives, "9 carinhos falharam");
  CHECK(eggsTotal() == 1 && g_nvs["cryptbound/eggs"] == 1, "segredo do gato nao salvou");

  // patinho: da ponte do Poco, olhando para cima
  resetAll();
  bool quack = false;
  for (int k = 0; k < 40 && !quack; k++) {
    g_fakeMs += 500;
    float dx, dy;
    duckPos(dx, dy);
    px = dx; py = 32 * TILE + 8; facing = DIR_UP;
    if (!boxFree(px, py)) continue;
    state = ST_PLAY;
    interactOrAttack();
    quack = eggsMask & (1u << EGG_DUCK);
  }
  CHECK(quack, "patinho nao respondeu da ponte");

  // lapides: dialogo e um segredo cada
  resetAll();
  for (int i = 0; i < 3; i++) {
    px = TOMBS[i].tx * TILE + 8; py = (TOMBS[i].ty + 1) * TILE + 10; facing = DIR_UP;
    CHECK(boxFree(px, py), "posicao de teste da lapide %d bloqueada", i);
    state = ST_PLAY;
    interactOrAttack();
    CHECK(state == ST_DIALOG && dlgLines == TOMBS[i].lines, "lapide %d nao falou", i);
    CHECK(eggsMask & (1u << (EGG_TOMB0 + i)), "lapide %d nao contou", i);
  }

  // modo festa: segurar B 3s no menu liga, de novo desliga; menu nao anda
  resetAll();
  setup();
  state = ST_MENU; menuSel = 2;
  M5.BtnB.pressed = true;
  for (int f = 0; f < 240; f++) { g_fakeMs += 16; loop(); }
  M5.BtnB.pressed = false;
  g_fakeMs += 16; loop();
  CHECK(partyMode && (eggsMask & (1u << EGG_PARTY)), "modo festa nao ligou");
  CHECK(menuSel == 2, "segurar B mudou a opcao do menu (%d)", menuSel);
  CHECK(g_nvs["cryptbound/party"] == 1, "modo festa nao salvou");
  M5.BtnB.pressed = true;
  for (int f = 0; f < 240; f++) { g_fakeMs += 16; loop(); }
  M5.BtnB.pressed = false;
  g_fakeMs += 16; loop();
  CHECK(!partyMode, "modo festa nao desligou");
  resetProgress();
  CHECK(eggsMask == 0, "novo jogo nao zerou os segredos");

  // danca: 12s parada no jogo
  resetAll();
  placeAtZone(0);
  state = ST_PLAY;
  lastInputMs = g_fakeMs;
  updatePlay();
  CHECK(!velaDancing(), "danca cedo demais");
  g_fakeMs += DANCE_AFTER_MS + 10;
  updatePlay();
  CHECK(velaDancing() && (eggsMask & (1u << EGG_DANCE)), "a Vela nao dancou");

  // 13a morte
  deaths = 13;
  CHECK(std::strstr(deathSub(), "nome") != nullptr, "mensagem da 13a morte");
  deaths = 2;
  CHECK(std::strstr(deathSub(), "nome") == nullptr, "mensagem de morte normal");
}

static void pressA() {
  g_fakeMs += 300; M5.BtnA.pressed = true; loop();
  g_fakeMs += 20; M5.BtnA.pressed = false; loop();
}

// v0.7.0: o portal para o Avesso, os Reflexos, os dobres e o badalo
static void testAvesso() {
  std::printf("[o Avesso: mundo inverso, fendas, Mudo, dobres, badalo]\n");
  int av = REGION_AVESSO;
  CHECK(std::string(REGIONS[av].name) == "O Avesso", "REGION_AVESSO aponta errado");
  // v0.8.0: o Avesso e a cripta espelhada (com as trocas do avesso)
  for (int y = 0; y < CRYPT_H; y++)
    for (int x = 0; x < MAP_W; x++) {
      char c = WORLD[y][x], m = tileAt(MAP_W - 1 - x, y + AV_Y0);
      char want = (c == 'D' || c == 'E' || c == 'G') ? 'o' : c == 'f' ? '.'
                : c == 'L' ? 'b' : c == '@' ? 'Y' : c;
      CHECK(m == want, "Avesso nao espelha (%d,%d): '%c' vs '%c'", x, y, c, m);
    }
  for (int y = AV_Y0; y < MAP_H; y++)
    for (int x = 0; x < MAP_W; x++)
      CHECK(regionAt(x * TILE + 8, y * TILE + 8) == av || !walkable(x, y, 3, true),
            "tile do Avesso fora da regiao (%d,%d)", x, y);
  // fendas: tile Q na cripta e no reflexo, nas regioes certas
  int nq = 0;
  for (int y = 0; y < CRYPT_H; y++)
    for (int x = 0; x < MAP_W; x++) if (WORLD[y][x] == 'Q') nq++;
  CHECK(nq == N_PORTALS, "%d fendas na cripta (esperado %d)", nq, N_PORTALS);
  const int wantReg[N_PORTALS] = {11, 3, 7};   // Ossuario, Cemiterio, Praca
  for (int k = 0; k < N_PORTALS; k++) {
    int tx = PORTAL_TILE[k][0], ty = PORTAL_TILE[k][1];
    CHECK(tileAt(tx, ty) == 'Q' && tileAt(MAP_W - 1 - tx, ty + AV_Y0) == 'Q',
          "fenda %d sem reflexo", k);
    CHECK(regionAt(tx * TILE + 8, ty * TILE + 8) == wantReg[k], "fenda %d na regiao errada", k);
  }
  // a cripta e o Avesso nao se tocam a pe: so pela fenda
  for (int x = 0; x < MAP_W; x++)
    CHECK(tileSolid(tileAt(x, CRYPT_H - 1)) && tileSolid(tileAt(x, AV_Y0)),
          "cripta aberta para o Avesso em %d", x);
  auto noPortal = reach(ZONE_SPAWN[0][0], ZONE_SPAWN[0][1], 3, true, false);
  bool leak = false;
  for (auto& t : noPortal) if (t.second >= AV_Y0) leak = true;
  CHECK(!leak, "o Avesso e alcancavel sem a fenda");
  // o Avesso nao fura a ordem das chaves: so com a chave de pedra (para
  // chegar a memoria 6), e nenhuma fenda cai alem da porta do silencio
  auto r1 = reach(ZONE_SPAWN[0][0], ZONE_SPAWN[0][1], 1, false);
  auto r1np = reach(ZONE_SPAWN[0][0], ZONE_SPAWN[0][1], 1, false, false);
  for (auto& t : r1)
    if (t.second < AV_Y0)
      CHECK(r1np.count(t), "a fenda abre caminho na cripta ate (%d,%d)", t.first, t.second);
  auto r = reach(ZONE_SPAWN[0][0], ZONE_SPAWN[0][1], 3, true);
  for (int i = 0; i < N_DOBRES; i++) {
    int tx = DOBRE_TILE[i][0], ty = DOBRE_TILE[i][1];
    CHECK(walkable(tx, ty, 3) && touchable(r, tx, ty), "dobre %d inalcancavel", i);
    CHECK(tileAt(tx, ty) != '^', "dobre %d sobre espinho", i);
    CHECK(regionAt(tx * TILE + 8, ty * TILE + 8) == av, "dobre %d fora do Avesso", i);
  }
  for (int i = 0; i < N_ECOS; i++)
    CHECK(boxFree(ECO_HOME[i][0] * TILE + 8, ECO_HOME[i][1] * TILE + 8) &&
          regionAt(ECO_HOME[i][0] * TILE + 8, ECO_HOME[i][1] * TILE + 8) == av,
          "Reflexo %d nasce fora do Avesso/na parede", i);
  for (int k = 0; k < 4; k++)
    CHECK(MUDO_LAIR[k][1] >= AV_Y0 && MUDO_LAIR[k][1] < MAP_H, "toca do Mudo %d fora", k);
  const NpcDef& sb = NPCS[N_NPCS - 1];
  CHECK(regionAt(sb.tx * TILE + 8, sb.ty * TILE + 8) == av, "Sombra fora do Avesso");
  CHECK(touchable(r, sb.tx, sb.ty), "Sombra inalcancavel");
  CHECK(tileAt(sb.tx - 1, sb.ty) == 'Y', "a Sombra nao esta no altar negro");
  for (int i = N_SIGNS - 3; i < N_SIGNS; i++)
    CHECK(SIGNS[i].ty >= AV_Y0 && touchable(r, SIGNS[i].tx, SIGNS[i].ty),
          "placa do Avesso %d fora/inalcancavel", i);
  // nomes ao contrario
  char nm[24];
  avName(3, nm, sizeof(nm));
  CHECK(std::string(nm) == "Oiretimec", "nome avesso errado: '%s'", nm);
  CHECK(avRegionAt((MAP_W - 1 - 5) * TILE + 8, (20 + AV_Y0) * TILE + 8) == 3,
        "reflexo do Cemiterio nao reconhecido");

  // fenda dormindo: sem a memoria 6 a Vela fica na cripta
  resetAll();
  setup();
  resetAll();
  float ax = (PORTAL_TILE[0][0] - 1) * TILE + 8, ay = PORTAL_TILE[0][1] * TILE + 10;
  auto walkDir = [&](int frames, bool right) {
    for (int f = 0; f < frames && state == ST_PLAY; f++) {
      (right ? vRight : vLeft) = true; vLastMs = g_fakeMs;
      updatePlay();
      g_fakeMs += 16;
    }
    vRight = vLeft = false;
  };
  px = ax; py = ay; prevTileChar = '.';
  curRegion = regionAt(px, py); curZone = zoneAt(px, py);
  visitedMask = 0xFFF;   // tudo da cripta ja visto
  walkDir(30, true);
  CHECK(!inAvesso(), "a fenda abriu sem a memoria 6");
  CHECK(std::string(toast).find("fenda dorme") != std::string::npos,
        "fenda fechada sem aviso: '%s'", toast);
  // com a memoria 6: atravessa para o reflexo, cena, tema, camera presa
  resetAll();
  pagesMask = 1u << PORTAL_PAGE;
  px = ax; py = ay; prevTileChar = '.';
  curRegion = regionAt(px, py); curZone = zoneAt(px, py);
  visitedMask = 0xFFF;
  walkDir(30, true);
  CHECK(inAvesso(), "a fenda nao levou ao Avesso");
  CHECK((int)(px / TILE) == MAP_W - 1 - PORTAL_TILE[0][0] &&
        (int)(py / TILE) == PORTAL_TILE[0][1] + AV_Y0, "a fenda nao levou ao reflexo");
  CHECK(state == ST_DIALOG && dlgLines == SC_PORTAL.lines, "sem a cena do portal");
  CHECK(visitedMask & (1u << av), "Avesso nao marcado como visitado");
  CHECK(desiredSong() == SONG_AVESSO, "tema do Avesso nao toca");
  CHECK(cpX > 0 && cpY >= AV_Y0 * TILE && tileAt((int)(cpX / TILE), (int)(cpY / TILE)) != 'Q',
        "ponto de renascer na cripta ou em cima da fenda");
  CHECK(g_nvs["cryptbound/posy"] >= AV_Y0 * TILE, "posicao no Avesso nao salvou");
  for (int f = 0; f < 120; f++) followCam();
  CHECK(camY >= AV_Y0 * TILE && camY + SCR_H <= MAP_H * TILE,
        "camera do Avesso mostra a cripta (%.0f,%.0f)", camX, camY);
  {  // a Vela chega virada para o lado espelhado
    float spx = px, spy = py;
    Dir sf = facing;
    px = PORTAL_TILE[1][0] * TILE + 8; py = PORTAL_TILE[1][1] * TILE + 10;
    facing = DIR_RIGHT;
    usePortal();
    CHECK(facing == DIR_LEFT && inAvesso(), "a Vela nao chegou espelhada");
    CHECK(prevTileChar == 'Q', "a fenda vai devolver na hora");
    px = spx; py = spy; facing = sf;
  }
  // ficar em cima da fenda nao devolve; sair e voltar devolve
  state = ST_PLAY;
  updatePlay();
  CHECK(inAvesso(), "a fenda devolveu sem a Vela sair dela");
  walkDir(16, false);
  CHECK(inAvesso() && tileAt((int)(px / TILE), (int)(py / TILE)) != 'Q', "nao saiu da fenda");
  walkDir(16, true);
  CHECK(!inAvesso() && regionAt(px, py) == 11, "a fenda de volta nao levou ao Ossuario");
  // reflexo de regiao: nome ao contrario no aviso, nevoa do mapa
  resetAll();
  pagesMask = 1u << PORTAL_PAGE;
  visitedMask = 0xFFF | (1u << av);
  px = (MAP_W - 1 - 23) * TILE + 8; py = (20 + AV_Y0) * TILE + 8;   // reflexo da praca
  curRegion = regionAt(px, py); curAvRegion = 3; curZone = zoneAt(px, py);
  prevTileChar = tileAt((int)(px / TILE), (int)(py / TILE));
  updatePlay();
  CHECK(curAvRegion == 7 && (avVisitedMask & (1u << 7)), "reflexo da Praca nao marcado");
  CHECK(std::string(toast) == "Salev sad acarp", "aviso avesso: '%s'", toast);
  CHECK(g_nvs["cryptbound/avvis"] == (1u << 7), "avvis nao salvou");
  CHECK(tileSeen((MAP_W - 1 - 30) * TILE / TILE, 25 + AV_Y0) &&
        !tileSeen(MAP_W - 1 - 50, 20 + AV_Y0), "nevoa do Avesso errada");
  drawPlay();   // escuridao + tinta no framebuffer (ASan confere os limites)
  state = ST_MAP; drawMap(); drawDiary(); state = ST_PLAY;

  // Reflexo: anda espelhado (x ao contrario, y igual) e so no Avesso
  Ghost& e = ghosts[ECO_FIRST];
  CHECK(e.alive, "Reflexo nao nasceu");
  float ex = e.x, ey = e.y;
  stepDx = 1.0f; stepDy = 1.0f;
  for (int k = 0; k < 5; k++) updateEco(e);
  CHECK(e.x < ex && e.y > ey, "Reflexo nao espelhou (%.1f,%.1f)", e.x - ex, e.y - ey);
  stepDx = stepDy = 0;
  float sx0 = e.x;
  float spy = py;
  py = 20 * TILE;   // de volta a cripta: o Reflexo congela
  stepDx = 2.0f;
  updateEco(e);
  CHECK(e.x == sx0, "Reflexo se mexeu fora do Avesso");
  stepDx = 0;
  py = spy;

  // o Mudo: dorme ate o primeiro dobre; depois caca, fere e some
  CHECK(!mudoActive(), "o Mudo acordou sem dobres");
  for (int i = 0; i < MAX_GHOST; i++) ghosts[i].alive = false;
  state = ST_PLAY;
  px = DOBRE_TILE[0][0] * TILE + 8; py = DOBRE_TILE[0][1] * TILE + 10;
  prevTileChar = tileAt((int)(px / TILE), (int)(py / TILE));
  curRegion = regionAt(px, py); curZone = zoneAt(px, py);
  curAvRegion = avRegionAt(px, py);
  updatePlay();
  CHECK(dobresMask == 1, "primeiro dobre nao foi pego");
  CHECK(state == ST_DIALOG && dlgLines == SC_MUDO.lines, "o Mudo nao se apresentou");
  CHECK(mudoActive(), "o Mudo nao acordou");
  state = ST_PLAY;
  updateMudo();
  CHECK(mudoOn && mudoY >= AV_Y0 * TILE, "o Mudo nao nasceu no Avesso");
  float d0 = dist2(px, py, mudoX, mudoY);
  for (int k = 0; k < 4; k++) CHECK(dist2(px, py, MUDO_LAIR[k][0] * TILE + 8,
                                          MUDO_LAIR[k][1] * TILE + 12) <= d0 + 1,
                                    "o Mudo nao nasceu na toca mais longe");
  g_fakeMs += 3000;
  updateMudo();
  CHECK(dist2(px, py, mudoX, mudoY) < d0, "o Mudo nao anda ate a Vela");
  // atravessa parede: anda reto mesmo com parede no meio
  mudoX = px + 40; mudoY = py;
  float mx0 = mudoX;
  updateMudo();
  CHECK(mudoX < mx0, "o Mudo parou");
  // golpe comum: so treme; explosao: empurra e para
  mudoX = px + 10; mudoY = py - 2; facing = DIR_RIGHT;
  hurtUntil = g_fakeMs + 5000;
  hitMudo(px + 14, py, false);
  CHECK(g_fakeMs < mudoStunUntil && dist2(px, py, mudoX, mudoY) < 15 * 15, "golpe empurrou o Mudo");
  hitMudo(px, py, true);
  CHECK(dist2(px, py, mudoX, mudoY) > 50 * 50 && mudoStunUntil > g_fakeMs + 2000,
        "a explosao nao empurrou o Mudo");
  // encostar fere e ele some para longe
  mudoStunUntil = 0; hurtUntil = 0;
  int lv = lives;
  mudoX = px + 3; mudoY = py;
  updateMudo();
  CHECK(lives == lv - 1, "o Mudo nao fere");
  CHECK(mudoGoneUntil > g_fakeMs && dist2(px, py, mudoX, mudoY) > 100 * 100,
        "o Mudo nao sumiu depois de ferir");
  CHECK(mudoFear() == 0, "medo com o Mudo sumido");
  g_fakeMs += 5000;
  mudoX = px + 30; mudoY = py;
  CHECK(mudoFear() > 0.5f, "sem medo perto do Mudo");
  drawPlay();   // com o Mudo na tela, borda sangrando
  // fora do Avesso ele nao existe
  float spy2 = py;
  py = 20 * TILE;
  CHECK(!mudoActive() && mudoFear() == 0, "o Mudo saiu do Avesso");
  py = spy2;
  lives = maxLives; hurtUntil = 0;

  // dobres + Sombra: sem os 3, so conversa; com os 3, badalo
  for (int i = 0; i < MAX_GHOST; i++) ghosts[i].alive = false;
  px = sb.tx * TILE + 8 + 18; py = sb.ty * TILE + 12; facing = DIR_LEFT;
  CHECK(boxFree(px, py), "posicao de teste da Sombra bloqueada");
  state = ST_PLAY;
  interactOrAttack();
  CHECK(state == ST_DIALOG && dlgLines == NPCS[N_NPCS - 1].lines && !hasBadalo,
        "Sombra sem dobres nao falou ou deu o badalo");
  CHECK(chargeMs() == CHARGE_MS, "carga mudou sem o badalo");
  for (int i = 1; i < N_DOBRES; i++) {
    float sx = px, sy = py;
    state = ST_PLAY;
    px = DOBRE_TILE[i][0] * TILE + 8; py = DOBRE_TILE[i][1] * TILE + 10;
    prevTileChar = tileAt((int)(px / TILE), (int)(py / TILE));
    curRegion = regionAt(px, py); curZone = zoneAt(px, py);
    curAvRegion = avRegionAt(px, py);
    updatePlay();
    CHECK(dobresMask & (1u << i), "dobre %d nao foi pego", i);
    px = sx; py = sy;
  }
  CHECK(dobresTotal() == N_DOBRES && g_nvs["cryptbound/dobres"] == 7, "dobres nao salvaram");
  state = ST_PLAY;
  interactOrAttack();
  CHECK(hasBadalo && state == ST_DIALOG && dlgLines == SC_BADALO.lines, "badalo nao veio");
  CHECK(g_nvs["cryptbound/badalo"] == 1, "badalo nao salvou");
  CHECK(chargeMs() == CHARGE_BADALO_MS && chargeMs() < CHARGE_MS, "badalo nao acelera a carga");
  CHECK(!mudoActive(), "o Mudo continua depois do badalo");
  state = ST_PLAY;
  interactOrAttack();
  CHECK(dlgLines == NPC_AFTER[N_NPCS - 1], "Sombra nao reage ao badalo");
  // carregado de volta
  uint8_t dm = dobresMask;
  uint16_t avm = avVisitedMask;
  dobresMask = 0; hasBadalo = false; avVisitedMask = 0;
  loadProgress();
  CHECK(dobresMask == dm && hasBadalo && avVisitedMask == avm, "load perdeu o Avesso");
  // save da v0.7.0 dentro do Avesso pequeno (agora parede): volta ao inicio
  g_nvs["cryptbound/posx"] = 1 * TILE + 8;   // canto que era chao e agora e parede
  g_nvs["cryptbound/posy"] = 49 * TILE + 8;
  loadProgress();
  CHECK(boxFree(px, py), "save antigo deixou a Vela na parede");
  // final: com o badalo, o sino toca inteiro
  flamesMask = (1u << TOTAL_FLAMES) - 1;
  ghosts[GUARDIAN].alive = false;
  px = 60 * TILE + 8; py = 21 * TILE + 8; facing = DIR_UP;
  state = ST_PLAY;
  interactOrAttack();
  CHECK(state == ST_CUTSCENE && cutScript == &SC_OUTRO_BELL, "final do sino nao veio");
  // o altar negro nao acende final nenhum
  state = ST_PLAY; finished = false;
  px = 2 * TILE + 8; py = (21 + AV_Y0) * TILE + 8; facing = DIR_UP;
  interactOrAttack();
  CHECK(state != ST_CUTSCENE, "o altar negro acendeu um final");
  resetProgress();
  CHECK(dobresMask == 0 && !hasBadalo && avVisitedMask == 0, "novo jogo nao zerou o Avesso");
}

// v0.9.0: capa de cinzas (dash), morcegos de cripta e a noite que clareia
static void pressB() {
  g_fakeMs += 300; M5.BtnB.pressed = true; loop();
  g_fakeMs += 20; M5.BtnB.pressed = false; loop();
}

// v0.10.0: conquistas, onda do sino do Guardiao, passos por chao, HUD do Avesso
static void testV10() {
  std::printf("[conquistas, onda do sino, passos e HUD do Avesso]\n");
  // --- conquistas ---
  resetAll();
  achMask = 0; achPending = 0;
  achRefresh(true);
  CHECK(achMask == 0, "conquista sem fazer nada (%x)", achMask);
  flamesMask = 1;
  achRefresh(true);
  CHECK(achMask == 1 && achPending == 1, "primeira chama");
  showToast("outro aviso");
  achAnnounce();
  CHECK(achPending == 1, "conquista atropelou outro aviso");
  toastUntil = 0;
  achAnnounce();
  CHECK(achPending == 0 && std::strcmp(toast, "Conquista: Primeira chama") == 0,
        "aviso da conquista: %s", toast);
  CHECK(g_nvs["cryptbound/ach"] == 1, "conquista nao salvou");
  resetProgress();   // novo jogo: conquistas ficam
  CHECK(achMask == 1, "novo jogo apagou conquistas");
  achMask = 0;
  loadProgress();
  CHECK(achMask == 1, "conquistas nao voltaram do save");
  // save antigo (sem a chave "ach") de quem terminou sem morrer: ganha tudo
  // que o estado prova, sem aviso
  resetAll();
  flamesMask = (1u << TOTAL_FLAMES) - 1; finished = finishedTrue = true;
  hasBadalo = true; deaths = 0; playSeconds = 30 * 60; chestsMask = 0xF;
  saveProgress();
  g_nvs.erase("cryptbound/ach");
  achMask = 0; achPending = 0;
  loadProgress();
  CHECK(achMask == ((1u << 0) | (1u << 1) | (1u << 3) | (1u << 6) | (1u << 7) |
                    (1u << 8) | (1u << 9)) && achPending == 0,
        "conquistas do save antigo (%x, pendentes %x)", achMask, achPending);
  deaths = 4; playSeconds = 99999;
  achRefresh(true);
  CHECK((achMask & (1u << 8)) && (achMask & (1u << 9)), "morrer depois tirou conquista");
  // demorou ou morreu: sem as conquistas de corrida/sem morrer
  resetAll();
  achMask = 0;
  finished = true; deaths = 1; playSeconds = ACH_FAST_SEC;
  achRefresh(false);
  CHECK(!(achMask & (1u << 8)) && !(achMask & (1u << 9)), "corrida/sem morrer de graca");
  // Avesso inteiro: todos os reflexos existem e sao alcancaveis
  avVisitedMask = (1u << REGION_AVESSO) - 2;
  achRefresh(false);
  CHECK(!(achMask & (1u << 5)), "avesso inteiro com 11");
  avVisitedMask = (1u << REGION_AVESSO) - 1;
  achRefresh(false);
  CHECK(achMask & (1u << 5), "avesso inteiro");
  {
    auto r = reach(ZONE_SPAWN[0][0], ZONE_SPAWN[0][1], 3, true);
    uint16_t seen = 0;
    for (auto& t : r) {
      int8_t a = avRegionAt(t.first * TILE + 8, t.second * TILE + 8);
      if (a >= 0) seen |= (1u << a);
    }
    CHECK(seen == (1u << REGION_AVESSO) - 1, "reflexos alcancaveis: %x", seen);
  }
  // final pelo altar marca as conquistas e avisa so de volta ao jogo
  resetAll();
  achMask = 0; achPending = 0;
  flamesMask = (1u << TOTAL_FLAMES) - 1;
  ghosts[GUARDIAN].alive = false;
  px = 59 * TILE + 8; py = 21 * TILE + 8;
  interactOrAttack();
  CHECK(state == ST_CUTSCENE && (achMask & (1u << 6)) && (achMask & (1u << 8)) &&
        (achMask & (1u << 9)) && achPending, "final sem conquistas (%x)", achMask);
  toastUntil = 0;
  achAnnounce();
  CHECK(achPending && toastUntil == 0, "aviso durante a cena");
  // tela: B depois da ultima memoria -> conquistas -> mapa
  resetAll();
  for (int i = 0; i < MAX_GHOST; i++) ghosts[i].alive = false;
  state = ST_PAGES; pagesMask = 0;
  pressB();
  CHECK(state == ST_ACHIEV, "memorias -> conquistas (%d)", state);
  pressB();
  CHECK(state == ST_MAP, "conquistas -> mapa (%d)", state);
  state = ST_ACHIEV;
  px = 23 * TILE + 8; py = 22 * TILE + 8;   // praca, longe de cenas
  curRegion = regionAt(px, py); curZone = zoneAt(px, py);
  pressA();
  CHECK(state == ST_PLAY, "A nas conquistas volta ao jogo (%d)", state);
  // textos: nome e dica nunca se encostam (6 px por letra)
  for (int m = 0; m < 2; m++) {
    achMask = m ? 0 : (1u << N_ACH) - 1;
    flamesMask = 0; pagesMask = 0;
    for (int i = 0; i < N_ACH; i++) {
      char h[24];
      achHint(i, h, sizeof(h));
      const char* right = (achMask & (1u << i)) ? "feito" : h;
      int nameEnd = 25 + (int)std::strlen(ACH_NAME[i]) * 6;
      int hintStart = 226 - (int)std::strlen(right) * 6;
      CHECK(nameEnd + 4 <= hintStart, "conquista %d: texto encosta (%s | %s)", i,
            ACH_NAME[i], right);
    }
    g_textOverflows.clear();
    drawAchievements();
    CHECK(g_textOverflows.empty(), "tela de conquistas vaza");
  }
  flamesMask = 0x1FFF; pagesMask = 0x1F; eggsMask = 0x3F; avVisitedMask = 0x7FF;
  for (int i = 0; i < N_ACH; i++) {   // dicas com numeros grandes
    char h[24];
    achHint(i, h, sizeof(h));
    CHECK(25 + (int)std::strlen(ACH_NAME[i]) * 6 + 4 <= 226 - (int)std::strlen(h) * 6,
          "dica longa demais: %s", h);
  }

  // --- onda do sino ---
  resetAll();
  Ghost& g = ghosts[GUARDIAN];
  curRegion = 8;
  for (int i = 0; i < MAX_GHOST; i++) if (i != GUARDIAN) ghosts[i].alive = false;
  g.hp = 2; g.mode = GM_DASH; g.modeUntil = g_fakeMs;
  g.dvx = g.dvy = 0;
  px = g.x - 40; py = g.y;
  g_fakeMs += 1; updateGuardian(g);
  CHECK(g.mode == GM_STUN && !ringOn, "onda com 2 de vida");
  g.hp = 1; g.mode = GM_DASH; g.modeUntil = g_fakeMs;
  g_fakeMs += 1; updateGuardian(g);
  CHECK(ringOn && curSfx == SFX_RING, "sem onda com 1 de vida");
  // perto do Guardiao (dentro do anel): nada
  px = g.x - 10; py = g.y;
  bool hurtIn = false;
  for (int f = 0; f < 60 && ringOn; f++) {   // (depois o Guardiao acorda)
    g_fakeMs += 16; int l = lives; updateGuardian(g); hurtIn |= lives < l;
    px = g.x - 10; py = g.y;
  }
  CHECK(!hurtIn, "onda machucou quem estava dentro");
  CHECK(!ringOn, "onda nao acabou");
  // longe (mas dentro do alcance): a borda pega
  resetAll(); curRegion = 8;
  for (int i = 0; i < MAX_GHOST; i++) if (i != GUARDIAN) ghosts[i].alive = false;
  g.hp = 1; g.mode = GM_DASH; g.modeUntil = g_fakeMs; g.dvx = g.dvy = 0;
  px = g.x - 45; py = g.y;
  if (!boxFree(px, py)) px = g.x + 45;
  g_fakeMs += 1; updateGuardian(g);
  int l0 = lives;
  for (int f = 0; f < 60 && lives == l0; f++) { g_fakeMs += 16; updateGuardian(g); }
  CHECK(lives == l0 - 1, "onda nao pegou quem fugiu");
  // com o dash, atravessa
  resetAll(); curRegion = 8;
  for (int i = 0; i < MAX_GHOST; i++) if (i != GUARDIAN) ghosts[i].alive = false;
  g.hp = 1; g.mode = GM_DASH; g.modeUntil = g_fakeMs; g.dvx = g.dvy = 0;
  px = g.x - 45; py = g.y;
  if (!boxFree(px, py)) px = g.x + 45;
  g_fakeMs += 1; updateGuardian(g);
  l0 = lives;
  for (int f = 0; f < 60; f++) {
    g_fakeMs += 16;
    dashUntil = g_fakeMs + 100;
    updateGuardian(g);
  }
  CHECK(lives == l0, "dash nao atravessou a onda");
  dashUntil = 0;
  // desenha a onda e some quando o Guardiao cai
  ringOn = true; ringStartMs = g_fakeMs; ringX = g.x; ringY = g.y;
  px = g.x; py = g.y + 20; camX = px - SCR_W / 2; camY = py - SCR_H / 2;
  drawPlay();
  resetGhosts();
  CHECK(!ringOn, "resetGhosts nao limpou a onda");

  // --- passos por chao ---
  resetAll();
  auto pitchAt = [&](char want) -> int {
    for (int y = 0; y < CRYPT_H; y++)
      for (int x = 0; x < MAP_W; x++)
        if (tileAt(x, y) == want) { px = x * TILE + 8; py = y * TILE + 8; return stepPitch(); }
    return 99;
  };
  int pg = pitchAt(','), pt = pitchAt('+'), pb = pitchAt('=');
  CHECK(pg != 99 && pt != 99 && pb != 99, "chaos nao achados");
  CHECK(pg < pt && pt < pb, "grama < trilha < ponte (%d %d %d)", pg, pt, pb);
  px = 23 * TILE + 8; py = 22 * TILE + 8;   // gramado da praca
  int over = stepPitch();
  px = (MAP_W - 1 - 23) * TILE + 8; py = (22 + AV_Y0) * TILE + 8;   // reflexo dele
  CHECK(inAvesso() && stepPitch() < over, "Avesso nao soa mais grave");
  // andando, o passo sai com o tom do chao
  resetAll();
  for (int i = 0; i < MAX_GHOST; i++) ghosts[i].alive = false;
  for (int i = 0; i < N_BATS; i++) bats[i].alive = false;
  px = 23 * TILE + 8; py = 22 * TILE + 8;
  curRegion = regionAt(px, py); curZone = zoneAt(px, py);
  prevTileChar = tileAt((int)(px / TILE), (int)(py / TILE));
  bool stepHeard = false;
  for (int f = 0; f < 40; f++) {
    vRight = true; vLastMs = g_fakeMs;
    g_fakeMs += 16; loop();
    if (curSfx == SFX_STEP_A || curSfx == SFX_STEP_B) {
      stepHeard = true;
      CHECK(sfxPitch == stepPitch(), "passo com tom errado (%d vs %d)", sfxPitch, stepPitch());
    }
  }
  vRight = false;
  CHECK(stepHeard, "nenhum passo ouvido");

  // --- HUD do Avesso ---
  resetAll();
  px = (MAP_W - 1 - 23) * TILE + 8; py = (22 + AV_Y0) * TILE + 8;
  camX = px - SCR_W / 2; camY = py - SCR_H / 2;
  g_textOverflows.clear();
  dobresMask = 1; drawPlay();
  hasBadalo = true; drawPlay();
  CHECK(g_textOverflows.empty(), "HUD do Avesso vaza");
}

static void testCapeBats() {
  std::printf("[capa de cinzas, dash e morcegos]\n");
  // a capa esta num bau das Catacumbas (precisa da chave de pedra)
  CHECK(CHESTS[CAPE_CHEST].reward == RW_CAPE, "bau da capa errado");
  auto r0 = reach(ZONE_SPAWN[0][0], ZONE_SPAWN[0][1], 0);
  auto r1 = reach(ZONE_SPAWN[0][0], ZONE_SPAWN[0][1], 1);
  CHECK(!touchable(r0, CHESTS[CAPE_CHEST].tx, CHESTS[CAPE_CHEST].ty) &&
        touchable(r1, CHESTS[CAPE_CHEST].tx, CHESTS[CAPE_CHEST].ty),
        "capa alcancavel sem a chave ou inalcancavel com ela");
  resetAll();
  for (int i = 0; i < MAX_GHOST; i++) ghosts[i].alive = false;
  CHECK(!hasCape(), "capa no comeco");
  px = CHESTS[CAPE_CHEST].tx * TILE + 8; py = CHESTS[CAPE_CHEST].ty * TILE + 8 - 14;
  if (!boxFree(px, py)) py = CHESTS[CAPE_CHEST].ty * TILE + 8 + 14;
  state = ST_PLAY;
  interactOrAttack();
  CHECK(hasCape() && g_nvs["cryptbound/chests"] == (1u << CAPE_CHEST), "capa nao veio/salvou");
  chestsMask = 0;
  loadProgress();
  CHECK(hasCape(), "capa nao voltou do save");

  // dash pelo celular: direcional + B. Anda rapido e nao leva dano
  auto open = [&](float x, float y) {
    px = x; py = y; state = ST_PLAY; prevTileChar = tileAt((int)(px / TILE), (int)(py / TILE));
    curRegion = regionAt(px, py); curZone = zoneAt(px, py);
    dashUntil = dashReadyMs = 0; hurtUntil = 0;
  };
  for (int i = 0; i < N_BATS; i++) bats[i].alive = false;
  open(23 * TILE + 8, 22 * TILE + 8);   // gramado da praca
  float x0 = px;
  vRight = true; vLastMs = g_fakeMs; inB = true;
  updatePlay(); inB = false;
  CHECK(g_fakeMs < dashUntil, "dash nao comecou");
  for (int f = 0; f < 10; f++) { g_fakeMs += 16; updatePlay(); }
  vRight = false;
  CHECK(px - x0 > 40, "dash andou pouco: %.1f", px - x0);
  // invencivel durante o dash
  open(23 * TILE + 8, 22 * TILE + 8);
  vRight = true; inB = true; updatePlay(); inB = false; vRight = false;
  int lv = lives;
  hurtPlayer(px + 3, py);
  CHECK(lives == lv, "dash levou dano");
  // esfria: nao da para emendar
  g_fakeMs += DASH_MS + 20;
  vRight = true; inB = true; updatePlay(); inB = false; vRight = false;
  CHECK(g_fakeMs >= dashUntil, "dash emendou sem esfriar");
  g_fakeMs += DASH_COOL_MS + 20;
  // no aparelho: andando (B segurado) + A
  open(23 * TILE + 8, 22 * TILE + 8);
  facing = DIR_RIGHT;
  heldB = true; bDownMs = g_fakeMs - 400; bWasHeld = true;
  inA = true; heldA = true;
  updatePlay();
  inA = false; heldA = false; heldB = false; bWasHeld = false;
  CHECK(g_fakeMs < dashUntil && !aCharging, "andando + A nao deu dash");
  // espinhos: o dash passa por cima
  open(8 * TILE + 8, 19 * TILE + 8);
  CHECK(tileAt(8, 19) == '^' || tileAt(8, 19) == ',', "tile de teste dos espinhos mudou");
  dashUntil = g_fakeMs + 200; dashDx = 0; dashDy = 0;
  lv = lives;
  px = 8 * TILE + 8; py = 19 * TILE + 8;
  updatePlay();
  CHECK(lives == lv, "espinho feriu no dash");
  // sem a capa, nada de dash
  chestsMask = 0;
  open(23 * TILE + 8, 22 * TILE + 8);
  vRight = true; inB = true; updatePlay(); inB = false; vRight = false;
  CHECK(g_fakeMs >= dashUntil, "dash sem a capa");

  // morcegos: dentro da faixa, em senoide, ferem, caem com o golpe, voltam
  resetAll();
  for (int i = 0; i < MAX_GHOST; i++) ghosts[i].alive = false;
  px = 3 * TILE + 8; py = 20 * TILE + 8;   // longe de todos
  for (int i = 0; i < N_BATS; i++) {
    CHECK(bats[i].alive, "morcego %d nao nasceu", i);
    CHECK(regionAt(BATS[i].x0 * TILE + 8, BATS[i].y * TILE + 8) >= 0 &&
          regionAt(BATS[i].x1 * TILE + 8, BATS[i].y * TILE + 8) >= 0, "morcego %d fora do mapa", i);
  }
  float ymin = 1e9f, ymax = -1e9f;
  for (int f = 0; f < 900; f++) {
    updateBats();
    for (int i = 0; i < N_BATS; i++) {
      CHECK(bats[i].x >= BATS[i].x0 * TILE + 8 && bats[i].x <= BATS[i].x1 * TILE + 8,
            "morcego %d saiu da faixa", i);
    }
    ymin = std::min(ymin, bats[0].y); ymax = std::max(ymax, bats[0].y);
  }
  CHECK(ymax - ymin > 15, "morcego nao faz senoide (%.1f)", ymax - ymin);
  Bat& b = bats[2];
  hurtUntil = 0; lv = lives;
  px = b.x; py = b.y + 8;
  updateBats();
  CHECK(lives == lv - 1, "morcego nao feriu");
  // golpe: a mira vira para o morcego e ele cai
  hurtUntil = g_fakeMs + 5000;
  b.x = px - 18; b.y = py - 8; b.dir = 0;
  state = ST_PLAY; facing = DIR_RIGHT;
  interactOrAttack();
  CHECK(!b.alive && facing == DIR_LEFT, "golpe nao derrubou o morcego (mira)");
  g_fakeMs += BAT_RESPAWN_MS + 10;
  updateBats();
  CHECK(!b.alive, "morcego voltou com a Vela perto");
  px = 60 * TILE; py = 20 * TILE;
  updateBats();
  CHECK(b.alive, "morcego nao voltou");
  // explosao derruba tambem
  b.x = px + 20; b.y = py - 10;
  releaseNova();
  CHECK(!b.alive, "explosao nao derrubou o morcego");
  // desenho: noite escura sem almas e clara com todas; FPS no diario
  flamesMask = 0; drawPlay();
  flamesMask = (1u << TOTAL_FLAMES) - 1; drawPlay();
  fpsShown = 58; frameWorkMs = 14;
  state = ST_DIARY; drawDiary(); state = ST_PLAY;
}

static void testStory() {
  std::printf("[historia: prologo, memorias, alavanca e conversas]\n");
  resetAll();
  // novo jogo: prologo -> abertura do capitulo 1 -> jogando
  newGame();
  for (int f = 0; f < 400 && state == ST_LOADING; f++) { g_fakeMs += 16; loop(); }
  CHECK(state == ST_CUTSCENE && cutScript == &SC_PROLOGUE, "novo jogo sem prologo");
  int guard = 0;
  while (state == ST_CUTSCENE && cutScript == &SC_PROLOGUE && guard++ < 50) {
    pressA();
  }
  CHECK(state == ST_CUTSCENE && cutScript == &INTRO[0], "prologo nao levou ao capitulo 1");
  guard = 0;
  while (state == ST_CUTSCENE && guard++ < 50) { pressA(); }
  CHECK(state == ST_PLAY, "abertura do capitulo 1 nao terminou");

  // memoria: andar por cima pega, salva e abre a leitura
  for (int i = 0; i < N_PAGES; i++) {
    resetAll();
    pagesMask = 0;
    px = PAGES[i].tx * TILE + 8; py = PAGES[i].ty * TILE + 10;
    updatePlay();
    CHECK(pagesMask == (1u << i), "memoria %d nao foi pega", i);
    CHECK(state == ST_DIALOG && dlgLines == PAGES[i].lines, "memoria %d nao abriu", i);
    CHECK(g_nvs.count("cryptbound/pages"), "memoria %d nao salvou", i);
  }

  // alavanca: abre o portao, salva e conta a cena; 2a vez so avisa
  resetAll();
  px = (LEVER_TX + 1) * TILE + 8; py = LEVER_TY * TILE + 8; facing = DIR_LEFT;
  CHECK(boxFree(px, py), "posicao de teste da alavanca bloqueada");
  interactOrAttack();
  CHECK(gateOpen && state == ST_DIALOG && dlgLines == SC_LEVER.lines, "alavanca falhou");
  state = ST_PLAY;
  interactOrAttack();
  CHECK(gateOpen && state == ST_PLAY, "alavanca puxada de novo abriu dialogo");

  // conversa avanca linha a linha e volta ao jogo
  resetAll();
  placeAtZone(0);
  openScriptDialog(SC_KEY0, C_GOLD);
  CHECK(state == ST_DIALOG && dlgCount == SC_KEY0.n, "dialogo da chave");
  guard = 0;
  while (state == ST_DIALOG && guard++ < 50) { pressA(); }
  CHECK(state == ST_PLAY, "dialogo nao fechou (estado %d, linha %d/%d)", state,
        dialogLine, dlgCount);

  // falas "depois": Coveiro com portao aberto, Eco com as 6 memorias
  for (int i = 0; i < N_NPCS; i++) {
    const char* const* l = npcLines(i);
    CHECK(l != nullptr, "NPC %d sem falas", i);
  }
}

int main() {
  testMap();
  testPlacement();
  testReachability();
  testSave();
  testMusicTables();
  testCombat();
  testGuardian();
  testChestsCheckpointsPickups();
  testWebController();
  testStory();
  testEggs();
  testAvesso();
  testCapeBats();
  testV10();
  testI18n();
  testSimulation();
  std::printf("\n%d verificacoes ok, %d falhas\n", g_pass, g_fail);
  return g_fail ? 1 : 0;
}
