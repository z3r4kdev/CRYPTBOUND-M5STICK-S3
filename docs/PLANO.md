# CRYPTBOUND — Plano de evolução

Jogo 2D de história em **mundo aberto top-down** (visão de cima) para M5StickS3.
Este plano é atualizado a cada entrega; a rotina diária avança **um item por
dia**, sempre com README e imagens fiéis ao firmware, sem quebrar o save de
quem já joga.

## Estado atual (v0.12.0 — 2026-12-21, PT-BR e English em tudo)

A v0.12.0 junta esta linha (v0.5 a v0.11) com o PR #3 de @z3r4kdev, que
trouxe o idioma PT-BR/English em cima da v0.4.0:

- [x] Sistema de idioma do PR #3 mantido: menu Idioma/Language, chave "lang"
  no save (padrão PT-BR), não volta no "Novo jogo", máscaras saneadas
- [x] Todo o conteúdo da v0.5 à v0.11 traduzido: roteiros, memórias, NPCs,
  placas, túmulos, baús, regiões (o Avesso ao contrário também em inglês),
  conquistas, dicas, mapa, diário, objetivos, HUD, ajuda
- [x] Controle do celular no idioma do jogo (cookie + código nas respostas)
- [x] Testes desenham todas as telas nas duas línguas: sem vazar da tela,
  sem palavra em português no inglês; capturas `en-*.png` no README
- [ ] Revisão do inglês por alguém nativo; testar no aparelho

### v0.11.0 — controle com joystick

A v0.11.0 atende ao pedido "melhore o controle Wi-Fi, coloque um joystick,
aumente os botões":

- [x] Joystick analógico flutuante (nasce onde o polegar encosta); o jogo
  recebe x/y (-100..100) e anda de 35% a 100% da velocidade conforme a força
- [x] A, B e START bem maiores (A/B de ~100 a 170 px); layout em pé e deitado
- [x] Modo 8 direções (o jeito antigo), vibração e tela cheia; escolhas
  lembradas no celular
- [x] LED/tempo de resposta, barra de força; um pedido por vez no Wi-Fi
- [x] Página antiga continua funcionando (sem eixos = só setas)
- [x] Testes do protocolo e do andar analógico; imagens do controle agora
  são capturas da página real (`scripts/gen_controller.js`)
- [ ] Testar num celular de verdade ligado ao M5StickS3 (latência real do
  Wi-Fi do aparelho, tamanho do polegar)

### v0.10.0 — conquistas e a onda do sino

A v0.10.0 atende ao pedido "faça mais melhorias":

- [x] Conquistas: 10, tela depois das memórias; saem do estado do jogo e
  ficam marcadas (chave nova "ach" no save, padrão 0); passam para o
  próximo jogo; aviso "Conquista: ..." sem atropelar outro aviso; saves
  antigos ganham o que já provam, sem aviso
- [x] Guardião com 1 de vida: onda do sino no fim de cada investida (anel
  que fere só na borda; colado no Guardião ou com o dash, passa ileso)
- [x] Passos com tom pelo chão (grama, trilha, pedra, ponte; Avesso grave)
- [x] HUD do Avesso com `dobres n/3`; fenda na legenda do mapa
- [x] Testes de tudo isso; imagens novas no README
- [ ] Trailer com capa, morcegos, conquistas e onda (precisa de novo envio
  do vídeo ao GitHub para o player)

### v0.9.0 — capa, morcegos e a noite

A v0.9.0 atende ao pedido "procure melhorias e faça", seguindo esta lista:

- [x] Capa de cinzas (dash): 4º baú nas Catacumbas; o bit do baú é a capa
  (sem chave nova no save); dash de 0,17 s sem dano (nem dos espinhos),
  esfria 0,65 s; andando + A no aparelho, B + direcional no celular
- [x] Morcego de cripta: senoide sobre o lago do Poço, nas Catacumbas e no
  Ossuário; mergulha perto da Vela; golpe/explosão espantam; volta em 25 s
- [x] Poeira caindo e bando de morcegos ao fundo (regiões a céu aberto)
- [x] A noite clareia com as almas (cantos escuros recuam, névoa morna)
- [x] fps real e pior quadro do último segundo no Diário (para medir no
  aparelho); "Como jogar" explica o dash
- [x] Testes da capa, do dash e dos morcegos; imagens novas no README
- [ ] Trailer com morcegos e dash (o player do README usa o vídeo enviado
  ao GitHub; um vídeo novo precisa ser enviado de novo)

### v0.8.0 — o mundo inverso

A v0.8.0 atende aos pedidos "seria o mundo inverso" e "faz algo sombrio no
mundo inverso":

- [x] O Avesso vira a cripta inteira espelhada (64×48, linhas 48..95 do
  mapa), calculada em `tileAt` a partir da cripta: portas, portão e parede
  falsa abertos; altar vira o **altar negro** (`Y`); alavanca vira ossos
- [x] 3 fendas (Ossuário, Cemitério, Praça); cada uma leva ao próprio reflexo
  `(x, y) <-> (63 - x, y ± 48)`; chegada em cima da fenda sem voltar na hora;
  testado que nenhuma fenda abre atalho na cripta
- [x] Escuridão: luz com borda suave em volta da Vela, velas negras, fendas,
  dobres e da explosão; o resto quase em breu (mesma passada da tinta)
- [x] Tiles sombrios: árvores brancas com corvos, covas abertas, anjos
  chorando sangue, velas negras, mãos de osso, marcas de unha; olhos que
  piscam no escuro; chama negra no reflexo de cada alma acesa
- [x] **O Mudo**: acorda no primeiro dobre, caça atravessando paredes,
  coração da Vela, luz encolhendo e borda vermelha; não morre, recua da
  chama cheia; some com o badalo (cena "O MUDO")
- [x] Nomes das regiões e 3 placas do Avesso ao contrário; névoa do mapa
  por reflexo de região (chave nova "avvis" no save v3)
- [x] Saves da v0.7.0 dentro do Avesso antigo voltam para um lugar andável
- [x] SFX `HEARTBEAT` e `MUDO`; imagens novas; trailer com a cena do Mudo
  (82 s)

### v0.7.0 — o Avesso

A v0.7.0 atende ao pedido "adicione portal pra outra dimensão, pense em uma
história que combinaria":

- [x] História: o último dobre do sino rachado caiu por uma fenda no
  **Avesso**, levando o badalo junto (o mesmo da Memória 6)
- [x] **Fenda do Eco** (tile `Q`) no Ossuário: dorme até a Memória 6, depois
  teletransporta nos dois sentidos (som, tremor, checkpoint e save)
- [x] Mundo passa a 64×64: linhas 48..63 são o Avesso (38×14 andável), região
  13, separado da cripta por parede — só se chega pela fenda (testado)
- [x] Câmera, mapa (moldura violeta, `D n/3`) e trilha (`SONG_AVESSO`,
  retrógrado invertido da exploração) por dimensão; filtro de cor no
  framebuffer (vermelho ↔ azul + véu violeta) com a Vela e os dobres fora do
  filtro; poeira que sobe
- [x] **Reflexos**: fantasmas-espelho (x ao contrário, y igual ao passo da
  Vela), só ativos no Avesso
- [x] 3 **dobres perdidos** e a **Sombra do Sineiro** (NPC 6), que troca os
  dobres pelo **badalo** (carga 0,65 → 0,42 s, explosão 42 → 50 px)
- [x] Terceiro final: **Final do sino** (14 almas + badalo)
- [x] Save continua v3 (chaves novas "dobres" e "badalo", padrão 0)
- [x] SFX `PORTAL` e `DOBRE`; imagens do Avesso no README; cenas do portal e
  dos Reflexos no trailer (74 s)
- [x] Testes do Avesso (alcance só pelo portal, espelho, dobres, badalo,
  save, final)

### v0.6.0 — segredos

- [x] 7 easter eggs contados no Diário (`Segredos N/7`), salvos em NVS:
  Fuligem, o gato da Biblioteca (9 carinhos enchem a vida), patinho de
  borracha no Poço, 3 lápides falantes, modo festa (segurar BtnB 3 s no
  menu: chapéus de festa e confete), a Vela dançando quando fica 12 s parada
- [x] Mensagem especial na 13ª morte
- [x] SFX novos (quack, ronronar, festa) em `scripts/gen_music.py`
- [x] Capítulo trancado mostra só o número (o título inteiro vazava da tela)
- [x] Testes dos segredos; imagens `segredo-*.png` no README (com spoiler)
- [x] Trailer com som no README (`assets/trailer.mp4`, 66 s): cenas jogadas
  pelo `loop()` do firmware em `tools/render trailer` (botões virtuais,
  piloto automático contra o Guardião), sons registrados pelo gancho
  `CB_SOUND_HOOK` (vazio no aparelho) e montagem em `scripts/gen_trailer.py`
  (o trailer inteiro também toca no README como `trailer.webp`, mudo);
  o CI roda as cenas e falha se o roteiro quebrar

### v0.5.0 — modelagem, história e mapa

A v0.5.0 atende ao pedido "melhore a modelagem, adicione mais história,
melhore o mapa":

- [x] Modelagem nova de todos os bonecos: contorno escuro, luz e sombra,
  Vela com caminhada em 4 quadros e respiração parada, fantasmas com barra
  ondulando e olhos que seguem a Vela, Guardião com coroa de joias,
  correntes e o sino rachado no peito, 5 NPCs com silhuetas próprias
- [x] Itens redesenhados (chama, chaves de pedra/ouro, página de memória) e
  tiles com volume: paredes com topo e face de tijolos, sombra no chão,
  margem de espuma na água, túmulos em 3 formatos, tochas, flores raras
- [x] Mundo de 64×48: Catacumbas e Ossuário debaixo do Poço, com alavanca que
  abre um portão-atalho para o Cemitério (salvo em NVS)
- [x] Tiles novos: ossos, teias, túmulo quebrado, caixão, estátua, tocha,
  alavanca e portão
- [x] Prólogo ilustrado (o sino rachado), 6 Memórias do Sineiro para ler e
  reler (B no diário), epílogo com o nome do Sineiro (Osmar) quando o final
  verdadeiro vem com as 6 memórias
- [x] NPCs novos: Coveiro (Cemitério) e Eco (Ossuário), com falas que mudam
- [x] Cenas curtas ao pegar cada chave, ao vencer o Guardião e na alavanca
- [x] Mapa novo: rola sozinho (48 linhas), legenda, região atual pulsando,
  memórias e chaves coloridas
- [x] Save continua v3 (chaves novas "pages" e "gate" com padrão seguro)
- [x] Imagens do README geradas pelo próprio código de desenho do firmware
  (`tools/render`: o `.ino` compilado no PC com a LovyanGFX real do M5GFX)
- [x] Testes: portão, alavanca, memórias, prólogo → capítulo 1, epílogo,
  Catacumbas só com a chave de pedra, save das memórias/portão; CI ganhou um
  job que gera as telas

### v0.4.0 — a grande revisão

A v0.4.0 atende ao pedido "melhore o jogo, faça todas as melhorias
possíveis" e adianta de uma vez vários itens da lista abaixo:

- [x] Framebuffer (M5Canvas 240×135) enviado inteiro a cada quadro: fim do
      flicker; fallback para desenho direto se faltar memória
- [x] Lógica em passo fixo de 60 Hz (até 3 passos por quadro): a velocidade
      não depende do tempo de desenho
- [x] Guardião com padrões: persegue, carrega a investida (aura vermelha +
      SFX de aviso), avança, fica tonto ao bater na parede; 3 golpes só com
      8+ almas; invoca fantasmas de sangue a cada golpe; nunca sai do trono;
      barra de vida; altar só acende com ele vencido
- [x] Ataque carregado segurando BtnA (anel de carga → explosão que liberta
      todos os fantasmas por perto); mira automática no alvo mais perto
- [x] Checkpoint de vela acesa (renasce perto, salvo em NVS)
- [x] 3 baús: 2 corações extras (vida máx. 5) e bota de osso (anda mais rápido)
- [x] Corações que caem dos fantasmas quando a Vela está ferida
- [x] Diálogos que mudam com o progresso (chaves/almas)
- [x] Final verdadeiro com as 14 almas + sino da torre
- [x] Diário da Vela (BtnB no mapa): capítulo, almas, chaves, baús, vida,
      bota, tempo de jogo, mortes, regiões e **objetivo atual**
- [x] Mapa com névoa de guerra, baús e ponto de renascer
- [x] Tela de título animada (almas subindo sobre o cemitério)
- [x] Volume em 4 níveis, bateria no HUD, tela escurece após 45s parado
- [x] Controle web: estado inteiro em bitmask com batimento (solta tudo se o
      celular cair), descarta pacotes atrasados, direcional deslizante e
      multitoque; protocolo antigo `/input` mantido
- [x] Novo jogo com confirmação; tremor de tela e flash ao levar dano;
      fantasmas não se empilham; HUD com corações cheios/vazios
- [x] Save v3 com migração (v0.1/v0.2/v0.3) e saneamento de valores corrompidos
- [x] Testes de lógica fora do hardware (`tests/`, stubs + sanitizers) no CI;
      eles acharam e corrigiram: título do loading curto dos capítulos 2/3
      vazando da tela, leitura de enum inválido do save e leitura fora do
      array de falas da cutscene
- [x] README, imagens (`guardiao.png`, `diario.png`, `bau.png`,
      `final-verdadeiro.png`, mapa com névoa, fichas) e vídeo regenerados

### v0.3.2 — controle retrô personalizado

A v0.3.2 redesenha a página do portal cativo como um **controle retrô
personalizado** do CRYPTBOUND, a pedido do Raphael ("controle
personalizado, algo retro"):

- [x] Carcaça de console portátil antigo (sem marca/logo) em pedra/osso
      dark: parafusos, LEDs POWER/LINK, alto-falante em fendas e canto
      arredondado assimétrico
- [x] Tela LCD decorativa central com caveirinha, velas tremulantes,
      título, status da conexão e último botão apertado (scanlines)
- [x] D-pad em cruz clássico com diagonais nos cantos, A vermelho-sangue
      e B âmbar redondos inclinados, SELECT/START em pílula inclinada
      (SELECT liga/desliga a vibração), feedback visual de pressionado
      e vibração no toque (`navigator.vibrate`)
- [x] Paisagem pensada para segurar como controle; página leve inline
      no firmware (sem CDN, nenhum dado coletado), mesmo protocolo
      `/input` (8 direções/A/B/START); funciona sem celular igual
- [x] `assets/controle-celular.png` refeito fiel ao novo visual

### v0.3.1 — controle pelo celular explicado

A v0.3.1 resolve a reclamação de que não havia explicação de como usar o
controle pelo celular (o passo a passo existia, mas enterrado no README):

- [x] README com seção "📱 Como usar o controle pelo celular (Wi-Fi)" logo
      após o vídeo/banner: passo a passo numerado (ligar → WiFi controle ON
      → rede CRYPTBOUND-CTRL sem senha → portal abre sozinho ou
      http://192.168.4.1 → jogar), avisos (sem internet é normal, Android
      pode pedir "manter conectado", nenhum dado coletado, funciona sem
      celular) e imagens do gamepad + da tela de ajuda
- [x] Jogo com tela **Como jogar** no menu (passo a passo do celular e dos
      botões na própria telinha); ligar o WiFi controle abre a ajuda
      automaticamente; `assets/ajuda.png` e `assets/menu.png` regenerados
- [x] Seção detalhada do controle enxuta (tabela de botões), sem duplicar o
      passo a passo; player do vídeo preservado

### v0.3.0 — trilha de respeito + loading

A v0.3.0 trouxe a trilha sonora completa e o loading cinematográfico,
a pedido do Raphael ("trilha sonora de respeito", "loading de respeito",
"vídeo com player integrado do loading até o menu, com os sons"):

- [x] Sequenciador musical próprio não-bloqueante (millis), 6 vozes/canais
      do M5.Speaker: órgão, baixo, arpejo, sino/caixa de música, pad, pulso
- [x] Tema do menu em ré menor (~62s: intro de sino + tema + variação),
      exploração esparsa com camadas por capítulo, tensão do Guardião
      (pedal + coração + trítono), cutscene em caixa de música, final em
      ré maior e intro sincronizada do loading
- [x] Fanfarras (alma, chave, segredo, capítulo, morte) por cima do tema,
      com retomada; trocas de tema na fronteira do compasso
- [x] SFX em sequências: passos, virar, ataque, dano, diálogo com tom por
      personagem/linha, placa, portas (trancada/abrir), altar, mapa, menu
- [x] Loading de boot cinematográfico (~7,2s, BtnA pula após 2,6s): olhos
      no escuro, título letra a letra, velas, Vela andando na barra, etapas
      reais (mundo/almas/trilha/Wi-Fi) e dicas rotativas; loading curto em
      continuar/novo jogo/capítulo
- [x] `scripts/gen_music.py` como fonte única das notas: gera as tabelas do
      firmware e o preview em áudio sintetizado (não é gravação do aparelho)
- [x] `assets/loading.png`/`loading.gif` no README e vídeo
      `assets/loading-menu.mp4` (loading → menu com navegação e som) para
      player embutido via anexo do GitHub

### v0.2.1 — cenário dark

A v0.2.1 trocou a paleta roxa por um visual bem mais dark/macabro, a pedido
do Raphael: pedra carvão, cinzas, musgo morto, azul-noite dessaturado na
água/almas, vermelho-sangue só em detalhes e luz de vela âmbar como
contraste. Cenário com textura de pedra (rejunte, rachaduras, manchas),
musgo nas paredes/túmulos, árvores mortas com galhos secos, halo âmbar nas
velas, vinheta e névoa rasteira nas bordas da tela. Gameplay, mapa e
controles intactos; imagens/banner/GIF regenerados na nova paleta.

### v0.2.0 — reformulação top-down

A v0.1.0 era plataforma lateral (salas ligadas, andar para frente e pular).
A pedido do Raphael, o jogo foi refeito como exploração top-down estilo
Zelda/Pokémon clássicos:

- [x] Mundo aberto contínuo de 64×40 tiles (1024×640 px), câmera suave seguindo a Vela
- [x] 10 regiões interligadas sem telas de fase: Cemitério, Túmulo Secreto,
      Bosque Secreto, Salão das Velas, Biblioteca Morta, Praça das Velas,
      Poço das Almas (lago + ponte + ilha), Santuário, Antecâmara, Trono
- [x] Andar em 4 direções (botões) e 8 com diagonais (celular); colisão com
      paredes, árvores, túmulos, estantes, pilares, velas e água
- [x] Bonecos animados nas 4 direções desenhados por código (Vela, NPCs)
- [x] 14 chamas escondidas (incl. parede falsa e ilha), 2 chaves, 2 portas
      trancadas, placas legíveis, segredos
- [x] 3 NPCs com diálogos de dica; cutscenes por capítulo + final no altar (8+ almas)
- [x] Fantasmas que vagueiam e perseguem devagar; ataque com a chama (BtnA);
      Guardião no trono; espinhos; 3 vidas; partículas
- [x] Mapa do mundo (A+B) com terreno, chamas de regiões exploradas, chaves e posição
- [x] Save em NVS com posição/direção; migração do save v0.1 (mantém almas/chaves)
- [x] Controle pelo celular: AP CRYPTBOUND-CTRL + portal cativo com gamepad web
      (direcional 8 direções + A/B + START), sem coletar dados; botões físicos
      funcionam 100% sem Wi-Fi (toque no BtnB gira 90°, segurar anda, BtnA interage/ataca)
- [x] Trilha original em ré menor no menu/mapa/cutscenes + SFX sintetizados
- [x] README elegante com banner, GIF top-down e screenshots de todas as regiões,
      gerados por `scripts/gen_media.py` lendo o mapa do firmware
- [x] CI de compilação no GitHub Actions (arduino-cli + M5Unified)

## Próximas entregas (ordem sugerida)

### Mundo e exploração
- [x] Região nova ao sul do Poço (catacumbas) com atalho destravável — v0.5.0
- [x] Item permanente: bota de osso (anda mais rápido) — v0.4.0
- [x] Capa de cinzas (dash) — v0.9.0
- [x] Baús com recompensas (vida extra, bota) — v0.4.0
- [x] Dia/noite suave conforme as almas reacendidas — v0.9.0

### História e personagens
- [x] Diálogos que mudam conforme o progresso (NPCs reagem às chaves/almas) — v0.4.0
- [x] Cutscene curta ao pegar cada chave — v0.5.0
- [x] Prólogo, memórias do Sineiro e epílogo — v0.5.0
- [x] Final alternativo com as 14 almas (final verdadeiro) — v0.4.0
- [x] Diário da Vela: resumo, estatísticas e objetivo atual — v0.4.0

### Gameplay
- [x] Guardião com padrões: investida, invocação de fantasmas, fases — v0.4.0
- [x] Fase final do Guardião: onda do sino — v0.10.0
- [x] Conquistas (ficam entre jogos) — v0.10.0
- [x] Inimigo novo: morcego de cripta (voa em senoide sobre a água) — v0.9.0
- [x] Checkpoint de vela acesa (respawn perto) — v0.4.0
- [x] Ataque carregado segurando BtnA — v0.4.0

### Áudio e visual
- [x] Tema por zona (exploração ganha camadas nos capítulos 2 e 3 — v0.3.0)
- [x] Sino da torre no final verdadeiro — v0.4.0
- [x] Poeira ambiente e morcegos ao fundo das regiões — v0.9.0
- [x] Tela de título animada (almas subindo sobre o cemitério) — v0.4.0

### Qualidade
- [x] Testes de lógica fora do hardware (harness com stubs) — v0.4.0
- [ ] Balanceamento no aparelho: velocidade dos fantasmas, investida do Guardião
- [ ] Medir fps real do framebuffer no M5StickS3 (SPI) e ajustar se preciso
  (v0.9.0: o Diário já mostra o fps medido; falta alguém ler no aparelho)
- [x] Versão do save com migração (não apagar progresso em updates) — v0.4.0

## Regras do projeto

- História, personagens, mundo, música e arte **originais**; nada de assets de terceiros.
- Exploração top-down de mundo aberto é o formato do jogo; controles sempre
  em 2 botões + celular opcional; documentar qualquer mudança no README.
- README e imagens sempre fiéis ao firmware (regenerar com `scripts/gen_media.py`,
  que desenha as telas com o próprio código do `.ino` via `tools/render`).
- Verificação sem hardware declarada com honestidade; CI verde não é teste no aparelho.
