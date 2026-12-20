// ============================================================
//  Testes de logica do CRYPTBOUND fora do hardware.
//  Compila o proprio cryptbound.ino com stubs das bibliotecas
//  (tests/stubs) e verifica mapa, alcancabilidade, save, trilha,
//  combate, Guardiao, baus, checkpoints, controle web e textos
//  que vazariam da tela. Nao substitui teste no aparelho.
//
//    g++ -std=c++17 -I tests/stubs tests/test_logic.cpp -o t && ./t
// ============================================================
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

static bool walkable(int tx, int ty, uint8_t keys) {
  uint8_t saved = keysMask;
  keysMask = keys;
  bool ok = !tileSolid(tileAt(tx, ty));
  keysMask = saved;
  return ok;
}

// BFS por tiles a partir de um ponto, com um conjunto de chaves
static std::set<std::pair<int, int>> reach(int sx, int sy, uint8_t keys) {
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
      if (!walkable(nx, ny, keys) || seen.count({nx, ny})) continue;
      seen.insert({nx, ny});
      q.push({nx, ny});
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
}

static void testMap() {
  std::printf("[mapa]\n");
  const std::string valid = "#.,+AtBCP^~=ofDE@";
  for (int y = 0; y < MAP_H; y++) {
    CHECK((int)std::strlen(WORLD[y]) == MAP_W, "linha %d tem %zu colunas", y,
          std::strlen(WORLD[y]));
    for (int x = 0; x < MAP_W; x++) {
      char c = WORLD[y][x];
      CHECK(valid.find(c) != std::string::npos, "char invalido '%c' em %d,%d", c, x, y);
      if (x == 0 || y == 0 || x == MAP_W - 1 || y == MAP_H - 1)
        CHECK(c == '#', "borda aberta em %d,%d", x, y);
    }
  }
  // todo tile andavel pertence a uma regiao (curRegion/nevoa do mapa)
  int orphan = 0;
  for (int y = 0; y < MAP_H; y++)
    for (int x = 0; x < MAP_W; x++)
      if (walkable(x, y, 3) && regionAt(x * TILE + 8, y * TILE + 8) < 0 &&
          WORLD[y][x] != 'D' && WORLD[y][x] != 'E')  // portas ficam na divisa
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
    CHECK(zoneAt(ZONE_SPAWN[z][0] * TILE + 8) == z, "spawn %d fora do capitulo", z);
  }
  for (int i = 0; i < 3; i++) {
    CHECK(walkable(NPCS[i].tx, NPCS[i].ty, 3), "NPC %d em tile solido", i);
    CHECK(walkable(SIGNS[i].tx, SIGNS[i].ty, 3), "placa %d em tile solido", i);
  }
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
  for (int i = 0; i < 3; i++)
    CHECK(touchable(r2, NPCS[i].tx, NPCS[i].ty), "NPC %d inalcancavel", i);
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
  cpX = 410; cpY = 330; wifiOn = false; language = LANG_EN;
  saveProgress();
  resetProgress();  // novo jogo nao apaga idioma/som/Wi-Fi
  CHECK(language == LANG_EN, "resetProgress apagou o idioma");
  language = LANG_PT;
  px = py = 0; facing = DIR_DOWN; volumeLvl = 0; wifiOn = true;
  loadProgress();
  CHECK(px == 300.5f && py == 200.25f, "posicao nao voltou (%f,%f)", px, py);
  CHECK(facing == DIR_UP, "direcao nao voltou");
  CHECK(flamesMask == 0x1A5 && keysMask == 3 && visitedMask == 0x2F3, "progresso");
  CHECK(unlockedZone == 2 && finished && !finishedTrue, "capitulo/final");
  CHECK(volumeLvl == 3 && chestsMask == 5 && hasBoot && maxLives == 5, "v0.4 itens");
  CHECK(deaths == 7 && playSeconds == 4321, "estatisticas");
  CHECK(cpX == 410 && cpY == 330, "checkpoint");
  CHECK(!wifiOn, "wifi");
  CHECK(language == LANG_EN, "idioma nao persistiu");

  // save da v0.3 (ver 2): som OFF vira volume mudo; itens novos zerados
  g_nvs.clear();
  Preferences p;
  p.begin("cryptbound", false);
  p.putUChar("ver", 2); p.putFloat("posx", 100); p.putFloat("posy", 120);
  p.putUInt("flames", 3); p.putUChar("keys", 1); p.putBool("sound", false);
  p.end();
  maxLives = 5; hasBoot = true; language = LANG_EN;
  loadProgress();
  CHECK(language == LANG_PT, "save antigo sem idioma devia abrir em PT-BR");
  CHECK(volumeLvl == 0 && !soundOn, "v0.3 som OFF -> volume mudo");
  CHECK(maxLives == 3 && !hasBoot && chestsMask == 0, "v0.3 sem itens novos");
  CHECK(flamesMask == 3 && keysMask == 1 && px == 100, "v0.3 progresso mantido");

  // save corrompido: valores fora da faixa sao saneados
  g_nvs.clear();
  p.begin("cryptbound", false);
  p.putUChar("ver", 3); p.putFloat("posx", -50); p.putUChar("vol", 9);
  p.putChar("maxlives", 42); p.putUChar("facing", 7); p.putUInt("flames", 0xFFFFFFFF);
  p.putUChar("lang", 99); p.putUChar("keys", 0xFF);
  p.putUShort("visited", 0xFFFF); p.putUChar("chests", 0xFF);
  p.end();
  loadProgress();
  CHECK(px > 0 && volumeLvl <= 3 && maxLives == 3 && (uint8_t)facing <= 3,
        "save corrompido nao foi saneado");
  CHECK(flamesTotal() == TOTAL_FLAMES, "mascara de almas nao limitada");
  CHECK(language == LANG_PT, "idioma corrompido nao foi saneado");
  CHECK(keysMask == 3 && visitedMask == (uint16_t)((1u << N_REGIONS) - 1) &&
            chestsMask == (uint8_t)((1u << N_CHESTS) - 1),
        "mascaras corrompidas nao foram saneadas");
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
  CHECK(finishedTrue, "final verdadeiro com 14 almas");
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
  language = LANG_EN;
  webServer.request("/s", {{"m", "0"}, {"n", "900100"}});
  CHECK(webServer.lastBody == "en", "gamepad nao recebeu idioma EN (%s)",
        webServer.lastBody.c_str());
  webServer.request("/", {});
  CHECK(webServer.lastHeaders["Set-Cookie"].find("cb_lang=en") !=
            std::string::npos,
        "gamepad sem cookie de idioma");
  language = LANG_PT;
  webServer.request("/s", {{"m", "0"}, {"n", "900200"}});
  CHECK(webServer.lastBody == "pt", "gamepad nao voltou para PT-BR");
  wifiStop();
  CHECK(!vLeft && !vUp, "wifiStop nao soltou");
}


static bool asciiOnly(const char* t) {
  for (const unsigned char* p = (const unsigned char*)t; *p; p++)
    if (*p >= 128) return false;
  return true;
}
static void testI18n() {
  std::printf("[idiomas PT-BR/English]\n");
  CHECK(sanitizeLang(-1) == LANG_PT && sanitizeLang(0) == LANG_PT &&
            sanitizeLang(1) == LANG_EN && sanitizeLang(99) == LANG_PT,
        "saneamento de idioma");
  // tabelas completas, ASCII e dentro dos buffers de tela/toast
  for (int lang = 0; lang < N_LANGS; lang++) {
    language = (uint8_t)lang;
    for (int i = 0; i < N_REGIONS; i++)
      CHECK(asciiOnly(regionName(i)) && std::strlen(regionName(i)) <= 24,
            "regiao %d idioma %d", i, lang);
    for (int z = 0; z < N_ZONES; z++) {
      CHECK(asciiOnly(zoneTitle(z)) && std::strlen(zoneTitle(z)) <= 36,
            "capitulo %d idioma %d", z, lang);
      for (int l = 0; l < 5; l++)
        CHECK(asciiOnly(introLine(z, l)) && std::strlen(introLine(z, l)) <= 38,
              "intro %d/%d idioma %d", z, l, lang);
    }
    for (int l = 0; l < 5; l++) {
      CHECK(asciiOnly(outroLine(false, l)) && std::strlen(outroLine(false, l)) <= 38,
            "final %d idioma %d", l, lang);
      CHECK(asciiOnly(outroLine(true, l)) && std::strlen(outroLine(true, l)) <= 38,
            "final verdadeiro %d idioma %d", l, lang);
    }
    for (int i = 0; i < 3; i++) {
      CHECK(asciiOnly(npcName(i)) && asciiOnly(signTitle(i)), "nomes idioma %d", lang);
      for (int l = 0; l < 4; l++) {
        CHECK(asciiOnly(npcBaseLine(i, l)) && std::strlen(npcBaseLine(i, l)) <= 38,
              "NPC %d/%d idioma %d", i, l, lang);
        CHECK(asciiOnly(npcAfterLine(i, l)) && std::strlen(npcAfterLine(i, l)) <= 38,
              "NPC depois %d/%d idioma %d", i, l, lang);
        CHECK(asciiOnly(signLine(i, l)) && std::strlen(signLine(i, l)) <= 38,
              "placa %d/%d idioma %d", i, l, lang);
      }
    }
    for (int i = 0; i < N_CHESTS; i++)
      CHECK(asciiOnly(chestMsg(i)) && std::strlen(chestMsg(i)) < sizeof(toast),
            "bau %d idioma %d", i, lang);
    for (int i = 0; i < 12; i++)
      CHECK(asciiOnly(HELP_LINES[lang][i]) && std::strlen(HELP_LINES[lang][i]) <= 38,
            "ajuda %d idioma %d", i, lang);
    for (int i = 0; i < N_TIPS; i++)
      CHECK(asciiOnly(TIPS_I18N[lang][i]) && std::strlen(TIPS_I18N[lang][i]) <= 40,
            "dica %d idioma %d: %s", i, lang, TIPS_I18N[lang][i]);
    for (int i = 0; i < 5; i++)
      CHECK(asciiOnly(LOADING_STAGES[lang][i]), "loading %d idioma %d", i, lang);
    for (int i = 0; i < 7; i++)
      for (int l = 0; l < 2; l++)
        CHECK(asciiOnly(OBJECTIVES[lang][i][l]) &&
                  std::strlen(OBJECTIVES[lang][i][l]) <= 37,
              "objetivo %d/%d idioma %d", i, l, lang);
    const char* toasts[] = {ui().guardianRetreated, ui().guardianCalls,
        ui().oneMoreHit, ui().ghostFreed, ui().guardianProtects,
        ui().candleCheckpoint, ui().lockedStone, ui().lockedSilence,
        ui().keyStone, ui().keySilence};
    for (const char* t : toasts)
      CHECK(asciiOnly(t) && std::strlen(t) < sizeof(toast),
            "toast idioma %d: %s", lang, t);
  }
  language = LANG_PT;
  CHECK(std::string(regionName(3)) == "Cemiterio", "regiao PT-BR");
  language = LANG_EN;
  CHECK(std::string(regionName(3)) == "Cemetery", "regiao EN");
  CHECK(std::string(ui().chapters) == "Chapters", "menu EN");
  CHECK(std::string(npcName(1)) == "LIBRARIAN", "NPC EN");

  // desenha as telas nos dois idiomas: nenhum texto pode vazar
  resetAll();
  g_textOverflows.clear();
  setup();
  for (int lang = 0; lang < N_LANGS; lang++) {
    language = (uint8_t)lang;
    unlockedZone = 0; finishedTrue = false;
    for (int i = 0; i < 7; i++) { menuSel = (uint8_t)i; drawMenu(); }
    drawHelp(); drawChapters();
    unlockedZone = 2; drawChapters();
    loadingBoot = true;
    for (int st = 0; st < 5; st++) {
      loadingStage = (uint8_t)st;
      loadingStartMs = g_fakeMs - (unsigned long)(st * 1500 + 100);
      drawLoading();
    }
    loadingBoot = false; loadingStartMs = g_fakeMs;
    beginLoading(false, ST_PLAY, zoneTitle(1)); drawLoading();
    for (int z = 0; z < N_ZONES; z++) {
      curZone = (uint8_t)z; cutIsOutro = false;
      for (int l = 0; l < 5; l++) { cutLine = (uint8_t)l; drawCutscene(); }
    }
    cutIsOutro = true; finishedTrue = false;
    for (int l = 0; l < 5; l++) { cutLine = (uint8_t)l; drawCutscene(); }
    finishedTrue = true;
    for (int l = 0; l < 5; l++) { cutLine = (uint8_t)l; drawCutscene(); }
    state = ST_PLAY; curRegion = 8; drawPlay(); drawMap(); drawDiary();
    finishedTrue = false; drawDiary();
    for (int i = 0; i < 3; i++)
      for (int l = 0; l < 4; l++) {
        drawDialogBox(npcName(i), npcBaseLine(i, l), C_FLAME);
        drawDialogBox(npcName(i), npcAfterLine(i, l), C_FLAME);
        drawDialogBox(signTitle(i), signLine(i, l), C_GOLD);
      }
    for (int i = 0; i < N_CHESTS; i++) { showToast(chestMsg(i)); drawPlay(); }
    drawMessage(ui().deathTitle, ui().deathCheckpoint, C_BLOOD);
    drawMessage(ui().deathTitle, ui().deathCrypt, C_BLOOD);
  }
  std::set<std::string> uniq;
  for (auto& o : g_textOverflows) uniq.insert(o.text);
  for (auto& t : uniq) std::printf("  texto vaza da tela: \"%s\"\n", t.c_str());
  CHECK(uniq.empty(), "%zu textos vazam da tela nos idiomas", uniq.size());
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
  int visited = 0;
  for (int s : states) if (s) visited++;
  CHECK(states[ST_PLAY] > 1000, "simulacao quase nao jogou (%d)", states[ST_PLAY]);
  std::printf("  estados visitados: %d; quadros jogando: %d\n", visited, states[ST_PLAY]);
  // desenha cada tela uma vez para medir os textos
  state = ST_PLAY; drawPlay(); drawMenu(); drawHelp(); drawChapters(); drawMap();
  drawDiary(); cutLine = 0; cutIsOutro = false; drawCutscene(); cutIsOutro = true; drawCutscene();
  finishedTrue = true; drawCutscene(); drawDiary();
  for (int i = 0; i < 3; i++)
    for (int l = 0; l < 4; l++) {
      drawDialogBox(NPCS[i].name, NPCS[i].lines[l], C_FLAME);
      drawDialogBox(NPCS[i].name, NPC_AFTER[i][l], C_FLAME);
      drawDialogBox(SIGNS[i].title, SIGNS[i].lines[l], C_GOLD);
    }
  for (int i = 0; i < N_CHESTS; i++) { showToast(CHESTS[i].msg); drawPlay(); }
  std::set<std::string> uniq;
  for (auto& o : g_textOverflows) uniq.insert(o.text);
  for (auto& t : uniq) std::printf("  texto vaza da tela: \"%s\"\n", t.c_str());
  CHECK(uniq.empty(), "%zu textos vazam da tela", uniq.size());
  CHECK(canvas.pushes > 1000, "framebuffer nao foi usado (%ld)", canvas.pushes);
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
  testI18n();
  testSimulation();
  std::printf("\n%d verificacoes ok, %d falhas\n", g_pass, g_fail);
  return g_fail ? 1 : 0;
}
