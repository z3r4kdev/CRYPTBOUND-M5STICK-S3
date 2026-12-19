<p align="center">
  <img src="assets/banner.svg" alt="CRYPTBOUND — Souls of the Hollow Crypt" width="920">
</p>

<p align="center">
  <b>Jogo 2D de história em mundo aberto top-down para o M5StickS3</b><br>
  Uma caveirinha, uma cripta apagada e 14 almas para reacender — explore para onde quiser.
</p>

<p align="center">
  <img src="https://img.shields.io/badge/plataforma-M5StickS3-342252?style=for-the-badge" alt="Plataforma M5StickS3">
  <img src="https://img.shields.io/badge/chip-ESP32--S3-1c1232?style=for-the-badge" alt="Chip ESP32-S3">
  <img src="https://img.shields.io/badge/framework-Arduino%20%2B%20M5Unified-46385e?style=for-the-badge" alt="Arduino + M5Unified">
  <img src="https://img.shields.io/badge/vers%C3%A3o-v0.5.0-5c1218?style=for-the-badge" alt="Versão v0.5.0">
  <img src="https://img.shields.io/badge/licen%C3%A7a-MIT-2c203e?style=for-the-badge" alt="Licença MIT">
</p>

<p align="center">
  <img src="assets/gameplay.gif" alt="Vela explorando a Praça das Velas, vista de cima, com a câmera seguindo" width="560">
</p>

<p align="center">
  <i>visão de cima · mundo aberto 64×40 tiles · 10 regiões · 3 capítulos · chefe com fases · 2 finais · trilha sonora · controle pelo celular · arte 100% por código</i>
</p>

## ▶ Assista: do loading ao menu

https://github.com/user-attachments/assets/c8786667-5016-4f51-b5c7-c4bf926765a1

<p align="center">
  <img src="assets/loading.gif" alt="Loading cinematográfico do CRYPTBOUND: olhos da caveira no escuro, título surgindo, velas acendendo e barra de progresso" width="560">
</p>

O boot é uma abertura cinematográfica de ~7 segundos sincronizada com a intro
da trilha: olhos vermelhos abrindo no escuro, a caveira surgindo, o título
**CRYPTBOUND** letra a letra, velas acendendo, a Vela andando sobre a barra
de progresso e etapas reais (mundo → almas → trilha → Wi-Fi do controle),
com dicas da cripta rotativas. Sem paciência? **BtnA pula** depois de 2,6s.
Continuar, novo jogo e capítulos têm um loading curto no mesmo estilo.

## 🌎 Novidades da v0.5.0 — agora em PT-BR e English

- 🌐 **Menu de idioma**: em **Idioma/Language**, alterne entre **PT-BR** e
  **English** com BtnA. A troca é imediata, fica salva na NVS e **não apaga o
  progresso** — inclusive ao iniciar um novo jogo.
- 💬 **Jogo traduzido de ponta a ponta**: menus, ajuda, loading e dicas,
  capítulos, cutscenes, NPCs, placas, regiões, mapa, Diário da Vela, HUD,
  objetivos, avisos, tela de morte e o **controle pelo celular**.
- 🧩 **i18n extensível**: textos organizados em tabelas por idioma no
  `cryptbound.ino`, prontos para receber uma terceira língua.
- 🛟 **Save mais robusto**: idioma e máscaras de chaves/regiões/baús fora da
  faixa são saneados ao carregar; textos dos dois idiomas são medidos nos
  testes para não vazarem da tela de 240×135.

## ✨ Novidades da v0.4.0 — a grande revisão

<table>
  <tr>
    <td align="center" width="50%">
      <img src="assets/guardiao.png" alt="Luta com o Guardião: aura vermelha da investida, fantasma de sangue invocado e barra de vida" width="100%"><br>
      <sub><b>O Guardião luta de verdade</b> — investida com aviso, invocação e 3 golpes</sub>
    </td>
    <td align="center" width="50%">
      <img src="assets/diario.png" alt="Diário da Vela com almas, chaves, baús, tempo, mortes e objetivo atual" width="100%"><br>
      <sub><b>Diário da Vela</b> — progresso, estatísticas e o próximo objetivo</sub>
    </td>
  </tr>
</table>

- 🖥️ **Sem flicker**: tudo é desenhado num framebuffer e enviado de uma vez; a lógica
  roda em passo fixo de 60 Hz (a velocidade não muda se um quadro pesar)
- 👑 **Guardião com fases**: persegue, **brilha em vermelho e avança** como um touro
  (saia da frente!), bate na parede e fica **tonto** — a hora de golpear. Leva 3 golpes
  (só com 8+ almas) e **invoca fantasmas de sangue** a cada golpe. O altar só acende
  depois de vencê-lo
- 🔥 **Ataque carregado**: segure **BtnA**, a chama junta em volta da Vela; solte com o
  anel cheio e ela **explode** libertando todos os fantasmas por perto
- 🎯 **Mira automática**: BtnA vira a Vela sozinha para o NPC, placa, baú ou fantasma
  mais perto — jogar só com 2 botões ficou bem mais gostoso
- 🕯️ **Checkpoints**: chegar perto de uma vela acesa marca o ponto onde você renasce
- 🎁 **3 baús escondidos**: dois **corações extras** (vida máxima até 5) e a
  **bota de osso** (anda mais rápido); fantasmas às vezes **deixam cair corações**
- 💬 **NPCs que reagem**: Anciã, Bibliotecário e Ferreiro mudam a fala conforme
  chaves e almas
- 🌅 **Final verdadeiro** com as 14 almas: o sino da torre volta a tocar
- 🗺️ **Mapa com névoa de guerra** (regiões não visitadas ficam no escuro), baús e ponto
  de renascer; **BtnB no mapa abre o Diário da Vela** (tempo de jogo, mortes, objetivo)
- 🔊 **Volume em 4 níveis**, 🔋 **bateria no HUD**, 🌙 **tela escurece** após 45s parado
  (economiza bateria; o primeiro toque só acorda)
- 📱 **Controle web mais robusto**: o celular manda o estado inteiro com "batimento" — se a
  rede cair, o jogo **solta tudo sozinho** (nunca mais a Vela andando sem parar); o
  direcional agora é **deslizante** (arraste o dedo para trocar de direção) e multitoque
- 🛟 **Novo jogo pede confirmação** (não apaga o save sem querer); save v3 **migra** o
  progresso das versões antigas
- 🧪 **Testes fora do hardware** (`tests/`): mapa, alcançabilidade de tudo com as chaves,
  save/migração, trilha, combate, Guardião, baús, checkpoints, controle web, 60 mil
  quadros de simulação e textos que vazariam da tela — rodam no CI com AddressSanitizer

> 🕯️ As imagens deste README são renderizadas a partir do mesmo mapa e do mesmo desenho
> que o firmware faz na tela (`scripts/gen_media.py` lê o mundo direto do `cryptbound.ino`).
> Não são fotos do aparelho.

<p align="center"><img src="assets/divisor.svg" alt="" width="760"></p>

## 📱 Como usar o controle pelo celular (Wi-Fi)

O M5StickS3 sobe a própria rede Wi-Fi e o celular vira um **controle retrô personalizado**
— carcaça de portátil antigo da cripta, telinha LCD com a caveirinha, cruz clássica
(diagonais nos cantos), A/B redondos e SELECT/START em pílula. É rapidinho:

1. **Ligue o jogo** e espere chegar no menu
2. No menu, deixe **WiFi controle: ON** (se estiver OFF, selecione e aperte **BtnA** —
   a tela de ajuda abre sozinha mostrando os próximos passos)
3. No celular, abra o Wi-Fi e conecte na rede **CRYPTBOUND-CTRL** — **não tem senha**
4. A página do controle **abre sozinha** (portal cativo). Se não abrir, abra o
   navegador e acesse **http://192.168.4.1**
5. **Jogue pelo celular**: direcional para explorar (arraste o dedo para trocar de
   direção), **A** interage/ataca (segure para carregar), **B** anda na direção que a
   Vela olha e **START/MAPA** abre o mapa do mundo

<table>
  <tr>
    <td align="center" width="55%">
      <img src="assets/controle-celular.png" alt="Controle retrô do CRYPTBOUND no celular: carcaça de portátil antigo, tela LCD com caveirinha, cruz, A, B, SELECT e START" width="100%"><br>
      <sub><b>No celular</b> — o controle retrô que abre ao conectar na rede do jogo (vire o celular de lado!)</sub>
    </td>
    <td align="center" width="45%">
      <img src="assets/ajuda.png" alt="Tela Como jogar no M5StickS3, com o passo a passo do controle pelo celular" width="100%"><br>
      <sub><b>No aparelho</b> — menu → <b>Como jogar</b> mostra o passo a passo na telinha</sub>
    </td>
  </tr>
</table>

> ⚠️ **Avisos rápidos**
> - Nessa rede **não tem internet** — é normal: ela serve só para o controle.
> - O Android pode avisar que a rede está "sem internet" e perguntar se quer
>   continuar conectado: toque em **manter/conectar mesmo assim**.
> - **Nenhum dado é coletado**: a página só envia os botões apertados.
> - Saiu da rede ou bloqueou a tela? O jogo **solta todos os botões** sozinho em menos
>   de 1 segundo — a Vela nunca fica andando presa.
> - **Funciona sem celular**: os botões físicos BtnA/BtnB fazem tudo
>   (veja [Controles](#-controles--só-2-botões) mais abaixo).

## 📖 A história

A caveirinha **Vela** acorda num cemitério onde o **Guardião do Silêncio** apagou todas as almas.

Não há fase nem caminho único: o mundo é aberto e você explora na ordem que quiser.
Reacenda as **14 chamas das almas** escondidas pelas regiões, encontre as **duas chaves** —
a de pedra e a do silêncio —, converse com os mortos que ainda restam, leia as placas,
vença o **Guardião** e leve pelo menos **8 almas** ao altar do trono, a leste.
Com **todas as 14**, o final é outro: o **final verdadeiro**.

> *“VELA: As almas da cripta apagaram. Todas elas. Vou reacender cada chama. Uma por uma.”*

<table>
  <tr>
    <td align="center" width="50%">
      <img src="assets/dialogo.png" alt="Cutscene do capítulo 1 — O Despertar" width="100%"><br>
      <sub><b>Capítulo 1 — O Despertar</b></sub>
    </td>
    <td align="center" width="50%">
      <img src="assets/cutscene-cap2.png" alt="Cutscene do capítulo 2 — Além da Porta de Pedra" width="100%"><br>
      <sub><b>Capítulo 2 — Além da Porta de Pedra</b></sub>
    </td>
  </tr>
  <tr>
    <td align="center" width="50%">
      <img src="assets/cutscene-cap3.png" alt="Cutscene do capítulo 3 — O Guardião" width="100%"><br>
      <sub><b>Capítulo 3 — O Guardião</b></sub>
    </td>
    <td align="center" width="50%">
      <img src="assets/final.png" alt="Tela final — as almas voltam a dançar" width="100%"><br>
      <sub><b>Final — “Boa noite, Guardião.”</b></sub>
    </td>
  </tr>
  <tr>
    <td align="center" width="50%">
      <img src="assets/final-verdadeiro.png" alt="Final verdadeiro — o sino da torre volta a tocar" width="100%"><br>
      <sub><b>Final verdadeiro</b> — 14 almas, o sino da torre</sub>
    </td>
    <td align="center" width="50%">
      <img src="assets/bau.png" alt="Baú aberto no Bosque Secreto: coração extra" width="100%"><br>
      <sub><b>Baú no Bosque Secreto</b> — coração extra</sub>
    </td>
  </tr>
</table>

<p align="center"><img src="assets/divisor.svg" alt="" width="760"></p>

## 🗺️ O mundo — aberto, de verdade

Um mapa contínuo de **64×40 tiles (1024×640 px)**, visto de cima, com câmera que segue
a Vela com scroll suave. Nada de andar só para frente: norte, sul, leste, oeste e diagonais
(no celular), colisão com paredes, árvores, túmulos, estantes, pilares e a água do Poço.

<p align="center">
  <img src="assets/mundo-completo.png" alt="O mundo inteiro do CRYPTBOUND: 64x40 tiles, regiões, portas, lago e altar" width="860">
</p>

- **10 regiões** interligadas sem telas de fase: Cemitério, Túmulo Secreto, Bosque Secreto,
  Salão das Velas, Biblioteca Morta, Praça das Velas, Poço das Almas, Santuário,
  Antecâmara e Trono do Guardião
- **Segredos**: um bosque escondido ao norte do Salão e uma **parede falsa** no Túmulo
- **Portas trancadas** no caminho: a de pedra e a do silêncio pedem a chave certa
- **Fantasma vagueando** por cada região — eles perseguem devagar quando você chega perto
  (e não se empilham mais uns sobre os outros)
- **Mapa do mundo** (segurar A+B) com **névoa de guerra**: chamas restantes e baús só
  aparecem nas regiões já exploradas; BtnB abre o **Diário da Vela**
- **Save automático** em NVS: posição exata, direção, almas, chaves, baús, itens, vida
  máxima, checkpoint, regiões visitadas, capítulo, finais, tempo de jogo, mortes, volume,
  Wi-Fi e idioma (saves das versões antigas migram mantendo o progresso)

<table>
  <tr>
    <td align="center" width="50%">
      <img src="assets/mapa.png" alt="Mapa do mundo dentro do jogo, com névoa nas regiões não visitadas" width="100%"><br>
      <sub><b>Mapa no jogo</b> — névoa de guerra, chamas, baús, ponto de renascer e a Vela piscando</sub>
    </td>
    <td align="center" width="50%">
      <img src="assets/capitulos.png" alt="Tela de seleção de capítulos" width="100%"><br>
      <sub><b>Seleção de capítulos</b> — atalho para cada zona já liberada</sub>
    </td>
  </tr>
</table>

### 🏰 As regiões

<table>
  <tr>
    <td align="center" width="33%">
      <img src="assets/regiao-cemiterio.png" alt="Cemitério, onde a Vela acorda" width="100%"><br>
      <sub><b>Cemitério</b> — onde tudo começa</sub>
    </td>
    <td align="center" width="33%">
      <img src="assets/regiao-tumulo.png" alt="Túmulo Secreto, onde dorme a chave de pedra" width="100%"><br>
      <sub><b>Túmulo Secreto</b> 🔑 chave de pedra</sub>
    </td>
    <td align="center" width="33%">
      <img src="assets/regiao-bosque.png" alt="Bosque Secreto, ao norte do Salão" width="100%"><br>
      <sub><b>Bosque Secreto</b> 🌲 segredo</sub>
    </td>
  </tr>
  <tr>
    <td align="center" width="33%">
      <img src="assets/regiao-salao.png" alt="Salão das Velas e a Vela Anciã" width="100%"><br>
      <sub><b>Salão das Velas</b> 👵</sub>
    </td>
    <td align="center" width="33%">
      <img src="assets/regiao-biblioteca.png" alt="Biblioteca Morta e o Bibliotecário" width="100%"><br>
      <sub><b>Biblioteca Morta</b> 📚</sub>
    </td>
    <td align="center" width="33%">
      <img src="assets/regiao-praca.png" alt="Praça das Velas" width="100%"><br>
      <sub><b>Praça das Velas</b></sub>
    </td>
  </tr>
  <tr>
    <td align="center" width="33%">
      <img src="assets/regiao-poco.png" alt="Poço das Almas, lago com ponte" width="100%"><br>
      <sub><b>Poço das Almas</b> 🌉 ponte sobre o lago</sub>
    </td>
    <td align="center" width="33%">
      <img src="assets/regiao-santuario.png" alt="Santuário, onde está a chave do silêncio" width="100%"><br>
      <sub><b>Santuário</b> 🔑 chave do silêncio</sub>
    </td>
    <td align="center" width="33%">
      <img src="assets/regiao-antecamara.png" alt="Antecâmara e o Ferreiro de Ossos" width="100%"><br>
      <sub><b>Antecâmara</b> 🔨</sub>
    </td>
  </tr>
  <tr>
    <td align="center" width="33%">
      <img src="assets/regiao-trono.png" alt="Trono do Guardião" width="100%"><br>
      <sub><b>Trono do Guardião</b> 👑</sub>
    </td>
    <td align="center" width="33%">
      <img src="assets/gameplay.png" alt="Vela explorando a Praça das Velas" width="100%"><br>
      <sub><b>Explorando</b> — câmera seguindo a Vela</sub>
    </td>
    <td align="center" width="33%">
      <img src="assets/guardiao.png" alt="Vela lutando com o Guardião diante do altar" width="100%"><br>
      <sub><b>A luta</b> 👑 vença o Guardião e leve 8+ almas ao altar</sub>
    </td>
  </tr>
</table>

<p align="center"><img src="assets/divisor.svg" alt="" width="760"></p>

## 👻 Personagens

<p align="center">
  <img src="assets/personagens.png" alt="Ficha de personagens top-down: Vela nas direções, Fantasma, Guardião, Vela Anciã, Bibliotecário e Ferreiro de Ossos" width="820">
</p>

| Personagem | Quem é |
|---|---|
| 🕯️ **Vela** | A caveirinha protagonista, animada nas 4 direções, com a chaminha acesa sobre a cabeça |
| 👑 **Guardião do Silêncio** | O fantasma coroado que apagou as almas e guarda o altar do trono. Brilha em vermelho antes de avançar, fica tonto ao bater na parede e leva 3 golpes (só com 8+ almas) |
| 👵 **Vela Anciã** | Espera no Salão das Velas; sabe onde dorme a chave de pedra |
| 📚 **Bibliotecário** | Guarda a Biblioteca Morta e conhece o segredo do Santuário |
| 🔨 **Ferreiro de Ossos** | Espera na Antecâmara e sabe do que o Guardião tem medo |
| 👻 **Fantasmas famintos** | Vagueiam pelas regiões e perseguem devagar — ataque com a chama (BtnA) para libertá-los; às vezes deixam um coração |
| 🩸 **Fantasmas de sangue** | Invocados pelo Guardião a cada golpe que ele sofre; mais rápidos e insistentes |

## 🔑 Itens e segredos

<p align="center">
  <img src="assets/itens.png" alt="Ficha de itens: chama da alma, chaves, porta trancada, altar, espinhos, baú, coração e vela acesa" width="820">
</p>

- **14 chamas das almas** escondidas pelo mundo — atrás de árvores, numa ilha do Poço,
  depois da parede falsa...
- **Chave de pedra** no Túmulo Secreto (noroeste), **chave do silêncio** no Santuário (nordeste)
- **Placas** pelo caminho contam a história e apontam direções — chegue perto e aperte BtnA
- **Altar do trono**: vença o Guardião, leve **8+ almas** e interaja para acender o final
  (com as **14**, o final verdadeiro)
- **3 baús**: dois **corações extras** (vida máxima 3 → 5) e a **bota de osso** (anda mais rápido)
- **Corações** que os fantasmas às vezes deixam cair quando você está ferida
- **Velas acesas** pelo caminho marcam o **ponto de renascer** (halo âmbar pulsando)
- **Espinhos** e fantasmas custam vidas — você renasce na última vela acesa
  (ou na entrada do capítulo, se ainda não acendeu nenhuma)

<p align="center"><img src="assets/divisor.svg" alt="" width="760"></p>

## 🎮 Controles — só 2 botões!

<p align="center">
  <img src="assets/menu.png" alt="Menu principal do CRYPTBOUND sobre o cemitério top-down" width="480">
</p>

| Ação | Como |
|---|---|
| 🔄 Virar 90° | **Toque no BtnB** (gira no sentido horário; a setinha mostra a direção) |
| 🚶 Andar | **Segurar BtnB** — a Vela anda na direção que olha |
| 💬 Interagir | **BtnA** perto de NPC, placa, baú ou altar (a Vela **mira sozinha** no alvo mais perto) |
| 🔥 Atacar | **BtnA** com um fantasma perto (golpe de chama) |
| 💥 Ataque carregado | **Segure BtnA** até o anel encher e **solte**: explosão de chama em volta |
| 🗺️ Abrir o mapa | **Segurar BtnA + BtnB** · no mapa, **BtnB** abre o **Diário da Vela** |
| ↕️ Trocar opção no menu | **BtnB** · confirmar com **BtnA** (Novo jogo pede um 2º BtnA para apagar o save) |
| ❓ Ver como jogar | Menu → **Como jogar** (passo a passo do celular e dos botões na tela) |
| 🌎 Trocar a língua | Menu → **Idioma/Language** · BtnA alterna **PT-BR ↔ English** na hora |

## 📱 Controle pelo celular — detalhes

O passo a passo completo está logo no começo deste README, em
[Como usar o controle pelo celular](#-como-usar-o-controle-pelo-celular-wi-fi),
e também na telinha do aparelho (menu → **Como jogar**). Resumo dos botões do gamepad:

| No celular | O que faz |
|---|---|
| 🕹️ **Direcional** | Explora em 8 direções, com diagonais — arraste o dedo para trocar de direção sem soltar |
| 🅰️ **A** | Interage (NPC/placa/baú/altar) ou ataca com a chama; segure para carregar |
| 🅱️ **B** | Anda na direção que a Vela olha |
| 🗺️ **START** | Abre o mapa do mundo (e volta ao jogo) |
| 📳 **SELECT** | Liga/desliga a vibração do toque |
| 💀 **Tela do controle** | Mostra o status (conectado / sem conexão) e o último botão apertado |

Por baixo, a página manda o **estado inteiro** do controle num único número e repete a
cada 180 ms enquanto algo estiver apertado; sem notícia do celular por 800 ms, o jogo
solta tudo. Pacotes atrasados são descartados. O menu mostra **Celular conectado!**
quando o controle está falando com o jogo.

A página do controle acompanha o idioma escolhido no menu do jogo.
Dá pra ligar/desligar no menu (**WiFi controle: ON/OFF**) — ao ligar, a tela de ajuda
abre automaticamente com a rede e os passos. Com o Wi-Fi ligado, o rodapé do menu
também mostra a rede (**CRYPTBOUND-CTRL**) para conectar.

## 🎵 Som — trilha de respeito

Sequenciador próprio não-bloqueante com **órgão, baixo, arpejo, sino/caixa de
música e pad** simultâneos no speaker do M5StickS3. Tudo original, em ré menor,
composto em `scripts/gen_music.py` (fonte única das notas):

| Tema | Quando toca |
|---|---|
| 🌑 **Intro do loading** | abertura cinematográfica, sincronizada com os olhos/velas |
| 🕯️ **Tema do menu** | menu e capítulos — intro de sino + tema + variação, ~62s de loop |
| 🗺️ **Exploração** | no mundo, ambiente dark esparso que ganha camadas a cada capítulo |
| 👑 **Tensão do Guardião** | perto do trono/Guardião: pedal em ré, coração e trítono distante |
| 📖 **Cutscene** | caixa de música sombria nos diálogos de capítulo |
| 🌅 **Final** | amanhecer em ré maior ao acender o altar |
| ✨ **Fanfarras** | alma reacendida, chave, segredo descoberto, capítulo novo, morte e **Guardião vencido** (ré menor → ré maior) |

E SFX em sequências no mesmo padrão: passos alternados, virar, ataque de chama,
fantasma libertado, dano, diálogo (tom muda por personagem/linha), placa, porta
trancada rangendo, porta abrindo com a chave, altar negado, mapa e menu — e, na v0.4.0,
baú, coração, chama carregada, explosão, aviso da investida do Guardião, vela acesa
(checkpoint) e o **sino da torre** do final verdadeiro.
As trocas de tema acontecem na fronteira do compasso, sem cortar a frase.
**Volume** no menu em 4 níveis: mudo, baixo, médio e alto.

## 📚 Capítulos

| Capítulo | Regiões |
|---|---|
| **1 · O Despertar** | Cemitério, Túmulo Secreto, Bosque Secreto e Salão das Velas |
| **2 · Além da Porta de Pedra** | Praça das Velas, Biblioteca Morta, Poço das Almas e Santuário |
| **3 · O Guardião** | Antecâmara e Trono do Guardião |

<p align="center"><img src="assets/divisor.svg" alt="" width="760"></p>

## 🚀 Como compilar e gravar

Pré-requisitos: placa **M5StickS3** no Arduino IDE (ou `arduino-cli`), core **ESP32** e
biblioteca **M5Unified** (que traz a M5GFX).

```bash
arduino-cli core install esp32:esp32 \
  --additional-urls https://raw.githubusercontent.com/espressif/arduino-esp32/gh-pages/package_esp32_index.json
arduino-cli lib install M5Unified M5GFX
arduino-cli compile --fqbn "esp32:esp32:esp32s3:PSRAM=opi,FlashSize=8M,PartitionScheme=default_8MB,CDCOnBoot=cdc,USBMode=default" \
  cryptbound/cryptbound.ino
arduino-cli upload -p <PORTA> --fqbn "esp32:esp32:esp32s3:PSRAM=opi,FlashSize=8M,PartitionScheme=default_8MB,CDCOnBoot=cdc,USBMode=default" \
  cryptbound/cryptbound.ino
```

No Arduino IDE: abra `cryptbound/cryptbound.ino`, selecione a placa M5StickS3 e grave normalmente.
O CI do GitHub compila o jogo a cada push para pegar quebras sem precisar do aparelho.

### 🧪 Testes fora do hardware

```bash
g++ -std=c++17 -Wall -Wextra -fsanitize=address,undefined \
  -I tests/stubs tests/test_logic.cpp -o test_logic && ./test_logic
```

Compila o próprio `cryptbound.ino` com stubs das bibliotecas (`tests/stubs/`) e verifica:
mapa e bordas, todo item/NPC/baú em tile andável, **alcançabilidade** de cada chama, baú,
região e do altar seguindo a ordem das chaves, save v3 e migração de saves antigos
(e saves corrompidos), ordem das tabelas da trilha, combate e mira automática, ataque
carregado, as fases do Guardião (sem nunca sair do trono), baús, checkpoints, corações,
o protocolo do controle web (batimento, pacotes atrasados, idioma), a
persistência/saneamento do idioma e ~60 mil quadros do `loop()`
com entradas aleatórias — além de medir **todo texto desenhado** para pegar frases que
vazariam da tela de 240×135 — nos dois idiomas. Roda no CI com AddressSanitizer/UBSan.
CI verde não é teste no aparelho: brilho, som e desempenho reais só no M5StickS3.

## 🗂️ Estrutura do projeto

```
cryptbound/
├── cryptbound/
│   └── cryptbound.ino    o jogo inteiro (mundo aberto top-down, história, som, arte, portal)
├── assets/               banner, divisor, screenshots, GIFs e vídeo loading→menu
├── scripts/
│   ├── gen_media.py      renderiza as imagens lendo o mapa do firmware
│   ├── gen_music.py      compõe a trilha (tabelas do firmware + preview em áudio)
│   └── gen_video.py      vídeo fiel do loading até o menu, com som
├── tests/
│   ├── test_logic.cpp    testes de lógica fora do hardware (inclui o próprio .ino)
│   └── stubs/            M5Unified/Preferences/WiFi/WebServer de mentira para o PC
├── docs/
│   └── PLANO.md          plano de evolução diária
└── .github/workflows/    CI: testes (g++ + sanitizers) e compilação (arduino-cli + M5Unified)
```

## 🗺️ Roadmap

Veja [docs/PLANO.md](docs/PLANO.md) — o jogo evolui um pouco todo dia: novas regiões,
chefe com padrões de ataque, itens, conquistas e mais história.

<p align="center"><img src="assets/divisor.svg" alt="" width="760"></p>

## 📄 Licença

MIT. História, personagens, mundo, música e arte são originais deste projeto.

<p align="center">
  <i>🕯️ Reacenda cada chama. Uma por uma. 💀</i>
</p>
