<p align="center">
  <img src="assets/banner.svg" alt="CRYPTBOUND — Souls of the Hollow Crypt" width="920">
</p>

https://github.com/user-attachments/assets/30e63c04-58db-4bb7-a7c0-4beb3100227f

<p align="center">
  <sub>🎬 trailer com som (82 s), jogado pelo próprio firmware. Não abriu o player?
  <a href="assets/trailer.mp4?raw=true">baixe o MP4</a> ou veja a
  <a href="assets/trailer.webp">versão animada sem som</a></sub>
</p>

<p align="center">
  <b>Jogo 2D de história em mundo aberto top-down para o M5StickS3</b><br>
  Uma caveirinha, uma cripta apagada e 14 almas para reacender — explore para onde quiser.
</p>

<p align="center">
  <img src="https://img.shields.io/badge/plataforma-M5StickS3-342252?style=for-the-badge" alt="Plataforma M5StickS3">
  <img src="https://img.shields.io/badge/chip-ESP32--S3-1c1232?style=for-the-badge" alt="Chip ESP32-S3">
  <img src="https://img.shields.io/badge/framework-Arduino%20%2B%20M5Unified-46385e?style=for-the-badge" alt="Arduino + M5Unified">
  <img src="https://img.shields.io/badge/vers%C3%A3o-v0.12.0-5c1218?style=for-the-badge" alt="Versão v0.12.0">
  <img src="https://img.shields.io/badge/licen%C3%A7a-MIT-2c203e?style=for-the-badge" alt="Licença MIT">
</p>

<p align="center">
  <img src="assets/gameplay.gif" alt="Vela explorando a Praça das Velas, vista de cima, com a câmera seguindo" width="560">
</p>

<p align="center">
  <i>visão de cima · mundo aberto 64×48 tiles + o mundo inverso · 13 regiões · 3 capítulos · chefe com fases · 6 memórias · 7 segredos · 3 dobres perdidos · 3 finais + epílogo · trilha sonora · PT-BR e English · controle pelo celular · arte 100% por código</i>
</p>

## 🎬 Como o trailer foi feito

O trailer passa pelo prólogo, pelo mundo aberto (Biblioteca, ponte do Poço,
Catacumbas, a chave do silêncio), por uma alma reacendida, pela explosão de
chama libertando fantasmas, pela fenda que leva ao **mundo inverso** (no
escuro, com um Reflexo e o **Mudo**, empurrado pela chama cheia), pela luta com
o **Guardião do Silêncio**, por alguns segredos (memória do Sineiro, Fuligem,
patinho, modo festa, a dança da Vela) e termina no final do sino.

Ele **não foi editado à mão**: cada cena é *jogada* pelo próprio firmware.
`tools/render` compila o `cryptbound.ino` no PC com a LovyanGFX de verdade,
aperta os botões virtuais do controle do celular e deixa o `loop()` do jogo
correr no tempo dele. Na luta com o Guardião um piloto automático desvia da
investida e golpeia quando ele fica tonto; contra o Mudo, a Vela junta a chama
e só solta quando ele chega perto. Cada som que o firmware manda tocar
(passos, golpes, fanfarras, quack, ronronar, sino…) fica registrado com o tempo
exato e vira áudio com as mesmas notas de `scripts/gen_music.py`. Os cartazes
entre as cenas, os temas de fundo e a mixagem vêm de
[`scripts/gen_trailer.py`](scripts/gen_trailer.py). **Não é gravação do
aparelho**: no M5StickS3 o som sai do buzzer/alto-falante pequeno, bem mais
simples que esta mixagem.

> Para regenerar: `python3 scripts/gen_trailer.py` (precisa de ffmpeg, numpy,
> pillow e do M5GFX, como o `gen_media.py`).

## ▶ Assista: do loading ao menu

https://github.com/user-attachments/assets/c8786667-5016-4f51-b5c7-c4bf926765a1

> O vídeo acima é de uma versão anterior; o da v0.5.0, gerado das telas do firmware, está em
> [`assets/loading-menu.mp4`](assets/loading-menu.mp4).

<p align="center">
  <img src="assets/loading.gif" alt="Loading cinematográfico do CRYPTBOUND: olhos da caveira no escuro, título surgindo, velas acendendo e barra de progresso" width="560">
</p>

O boot é uma abertura cinematográfica de ~7 segundos sincronizada com a intro
da trilha: olhos vermelhos abrindo no escuro, a caveira surgindo, o título
**CRYPTBOUND** letra a letra, velas acendendo, a Vela andando sobre a barra
de progresso e etapas reais (mundo → almas → trilha → Wi-Fi do controle),
com dicas da cripta rotativas. Sem paciência? **BtnA pula** depois de 2,6s.
Continuar, novo jogo e capítulos têm um loading curto no mesmo estilo.

## 🌎 Novidade da v0.12.0 — o jogo inteiro em PT-BR e English

O menu de idioma chegou com o [PR #3](https://github.com/raphntc/cryptbound-m5stick-s3/pull/3)
de **@z3r4kdev** (lá chamado de v0.5.0), feito em cima da v0.4.0. Enquanto isso, esta branch
já tinha andado da v0.5 até a v0.11. A v0.12.0 junta as duas linhas: fica o sistema de
idioma do PR #3, e **todo o conteúdo que veio depois** também foi traduzido para o inglês.

- 🌐 **Menu → Idioma/Language**: BtnA alterna **PT-BR ↔ English** na hora. Fica salvo e
  **não apaga o progresso** (nem o "Novo jogo" volta o idioma)
- 📜 **Tudo traduzido**: prólogo, capítulos, finais e epílogo, memórias, NPCs, placas,
  túmulos, baús, conquistas, segredos, dicas do loading, mapa, diário, objetivos, HUD e a
  tela de ajuda. As traduções do PR #3 foram aproveitadas onde o texto ainda existia
- 🪞 **O Avesso também ao contrário em inglês**: "Cemetery" vira **Yretemec**
- 📱 **O controle do celular acompanha o idioma** do jogo (textos, status e botões)
- 🧪 **Os testes desenham todas as telas nas duas línguas**: nenhum texto pode vazar da
  tela e nenhuma palavra em português pode aparecer no modo English

<table>
  <tr>
    <td align="center" width="50%"><img src="assets/en-menu.png" alt="Menu em inglês com a opção Language: English selecionada" width="100%"><br><sub>Menu com <b>Language: English</b></sub></td>
    <td align="center" width="50%"><img src="assets/en-dialogo.png" alt="Diálogo em inglês com o Bibliotecário (LIBRARIAN)" width="100%"><br><sub>O Bibliotecário, em inglês</sub></td>
  </tr>
  <tr>
    <td align="center"><img src="assets/en-diario.png" alt="Diário da Vela em inglês com capítulo, contadores e objetivo" width="100%"><br><sub>Vela's Diary</sub></td>
    <td align="center"><img src="assets/en-conquistas.png" alt="Tela de conquistas em inglês" width="100%"><br><sub>Achievements</sub></td>
  </tr>
  <tr>
    <td align="center" colspan="2"><img src="assets/en-avesso.png" alt="O Avesso em inglês, com o nome da região escrito ao contrário e o contador de dobres" width="50%"><br><sub>O Avesso: o nome da região de trás para frente, em inglês</sub></td>
  </tr>
</table>

> O texto em inglês do conteúdo da v0.5 à v0.11 foi escrito agora, nesta fusão. Como o resto,
> ele foi conferido nos testes e no renderizador, **não no aparelho**.

## 🕹️ Da v0.11.0 — controle do celular com joystick

O controle Wi-Fi foi refeito:

- 🕹️ **Joystick analógico** no lugar da cruz. Ele é **flutuante**: nasce onde o polegar
  encosta, em qualquer ponto do lado esquerdo da tela, então não precisa mirar.
  **Empurrar pouco anda devagar** (a partir de 35% da velocidade) e **empurrar até o fim
  corre** normal. A Vela vira para o lado que você aponta. Nos menus, o joystick funciona
  como setas
- 🔴 **Botões bem maiores**: A e B crescem com a tela (de ~100 a 170 px), e o
  **START · MAPA** virou um botão largo no centro
- 🎚️ **Modo 8 direções**: um toque em `ANALOGICO` troca para o jeito antigo (sempre
  velocidade cheia, só 8 direções). O celular lembra a escolha, e a da vibração também
- ⛶ **Tela cheia** com um toque (o navegador também tenta travar em paisagem, onde
  permitido)
- 📶 **Conexão à vista**: o LED do topo fica verde ou pisca vermelho, e mostra o tempo de
  resposta (`LINK 23ms`). A tela do controle mostra a direção e uma barra com a força do
  joystick
- ⚡ **Mais leve para o Wi-Fi do jogo**: só um pedido por vez (nada de fila), com envio
  imediato quando algo muda. O batimento continua: se o celular sair da rede, o jogo solta
  tudo em 0,8 s
- 📱 **Em pé ou deitado**: em pé, o joystick e o A/B ficam embaixo, perto dos polegares
- Funciona com a página antiga ainda aberta: sem os eixos novos, o jogo usa só as setas

<table>
  <tr>
    <td align="center" width="68%">
      <img src="assets/controle-celular.png" alt="Controle do celular deitado: joystick analógico à esquerda, tela LCD com a direção e a força, START · MAPA no centro, botões A e B grandes à direita" width="100%"><br>
      <sub><b>Deitado</b> — joystick empurrado para cima e à direita, A apertado</sub>
    </td>
    <td align="center" width="32%">
      <img src="assets/controle-celular-retrato.png" alt="Controle do celular em pé: tela LCD no alto, joystick e botões A/B embaixo" width="100%"><br>
      <sub><b>Em pé</b> — controles embaixo</sub>
    </td>
  </tr>
</table>

> As duas imagens são **capturas da página de verdade**, tiradas da string `GAMEPAD_HTML` do
> firmware e abertas num Chromium (`scripts/gen_controller.js`). Não são foto de um celular
> real ligado ao M5StickS3.

## 🏆 Da v0.10.0 — conquistas, a onda do sino e passos que soam

- 🏆 **Conquistas**: 10, numa tela nova depois das memórias (mapa → B diário → B
  memórias → B **conquistas** → B volta ao mapa). Cada uma mostra o que falta
  (`almas 9/14`, `reflexos 5/12`...). Ficam salvas e **passam para o próximo jogo**:
  "Novo jogo" não apaga, então dá para voltar só para a **corrida** ou o **sem morrer**.
  Ao fazer uma, aparece o aviso `Conquista: ...` com um toque, sem atropelar outro aviso

  | Conquista | Como |
  |---|---|
  | Primeira chama | libertar 1 alma |
  | Todas as almas | as 14 |
  | Seis memórias | ler as 6 páginas do Sineiro |
  | Quatro baús | abrir os 4 |
  | Sete segredos | achar os 7 easter eggs |
  | Avesso inteiro | pisar nos 12 reflexos de região do Avesso |
  | Guardião vencido | chegar a um final |
  | O sino inteiro | final verdadeiro com o badalo |
  | Sem morrer | terminar com 0 mortes |
  | Corrida da vela | terminar em menos de 40 min de jogo |

  Saves antigos ganham na hora (e sem aviso) o que o save já prova: quem terminou com 0
  mortes, por exemplo, já leva o "Sem morrer"
- 🔔 **A onda do sino**: com **1 de vida**, cada investida do Guardião termina num toque
  surdo do sino que se espalha num **anel dourado** (de ~18 até ~62 px, em ~0,6 s). Só a
  **borda** machuca: quem ficou **colado** no Guardião está dentro do anel e sai ileso (e
  ele está tonto, é hora de bater). Quem fugiu leva, a não ser que **longe** o bastante ou
  **atravessando com o dash** da capa
- 👣 **Passos que soam pelo chão**: grama abafa, a trilha é neutra, a pedra da cripta ecoa
  mais aguda e a **ponte de madeira** estala; no **Avesso** tudo soa uns tons mais grave
- 🌀 **HUD do Avesso**: dentro do mundo inverso, um selo `dobres n/3` embaixo do HUD
  mostra a busca (some quando a Sombra devolve o badalo). O mapa ganhou a **fenda** na
  legenda

<table>
  <tr>
    <td align="center" width="50%">
      <img src="assets/conquistas.png" alt="Tela de conquistas com 2 de 10 feitas e o que falta em cada uma" width="100%"><br>
      <sub><b>Conquistas</b> — o que falta em cada uma</sub>
    </td>
    <td align="center" width="50%">
      <img src="assets/onda-do-sino.png" alt="Guardião com 1 de vida, tonto, com o anel dourado da onda do sino se espalhando" width="100%"><br>
      <sub><b>Onda do sino</b> — colado no Guardião, a Vela está dentro do anel</sub>
    </td>
  </tr>
  <tr>
    <td align="center" width="50%">
      <img src="assets/conquista-aviso.png" alt="Aviso Conquista: Primeira chama no alto da tela" width="100%"><br>
      <sub><b>Aviso</b> de conquista em jogo</sub>
    </td>
    <td align="center" width="50%">
      <img src="assets/avesso-hud.png" alt="HUD no Avesso com o selo dobres 1/3" width="100%"><br>
      <sub><b>HUD do Avesso</b> — <code>dobres 1/3</code></sub>
    </td>
  </tr>
</table>

> O trailer acima é da v0.8.0 (o player usa o vídeo enviado ao GitHub); capa, morcegos,
> conquistas, a onda do sino e o joystick ainda não aparecem nele.

## 🦇 Da v0.9.0 — capa, morcegos e a noite

Itens que estavam no roteiro (`docs/PLANO.md`) e entraram agora:

- 🧥 **Capa de cinzas (dash)**: o 4º baú, nas **Catacumbas**. Com ela, a Vela dá um
  **dash** curto e rápido (~45 px) **sem levar dano**: atravessa fantasmas, espinhos e foge
  do Mudo. Depois esfria por 0,65 s; o ícone da capa no HUD acende quando está pronta.
  No aparelho: **andando (BtnB segurado) + BtnA**. No celular: **B + direcional**
- 🦇 **Morcegos de cripta**: voam em **senoide** sobre o lago do **Poço** (2), nas
  **Catacumbas** e no **Ossuário**, mergulham quando a Vela chega perto e ferem ao encostar.
  Um golpe (ou a explosão) os espanta; voltam depois de 25 s, quando você está longe
- 🌫️ **Poeira caindo** no ar da cripta e um **bando de morcegos** que cruza o alto da tela
  de vez em quando nas regiões a céu aberto
- 🌅 **A noite clareia com as almas**: com poucas almas, a escuridão come os cantos e as
  bordas da tela; com todas as 14, ela recua e a névoa fica **morna**, cor de amanhecer
- 📈 **FPS medido no aparelho**: o **Diário da Vela** mostra no canto o fps real e o tempo
  do quadro mais pesado do último segundo jogando (para conferir o desempenho no
  M5StickS3, inclusive no escuro do Avesso)

<table>
  <tr>
    <td align="center" width="50%">
      <img src="assets/capa.png" alt="Baú da capa de cinzas aberto nas Catacumbas" width="100%"><br>
      <sub><b>Capa de cinzas</b> — o 4º baú, nas Catacumbas</sub>
    </td>
    <td align="center" width="50%">
      <img src="assets/dash.png" alt="A Vela no dash por cima dos espinhos, com rastro de cinza" width="100%"><br>
      <sub><b>Dash</b> — por cima dos espinhos, sem dano</sub>
    </td>
  </tr>
  <tr>
    <td align="center" width="50%">
      <img src="assets/morcegos.png" alt="Morcegos de cripta voando sobre o lago do Poço" width="100%"><br>
      <sub><b>Morcegos de cripta</b> — em senoide sobre o lago</sub>
    </td>
    <td align="center" width="50%">
      <img src="assets/noite-1.png" alt="Cemitério com 1 alma: cantos da tela escuros" width="100%"><br>
      <sub><b>1 alma</b> — a noite come os cantos (compare com a
      <a href="assets/noite-14.png">mesma tela com 14</a>)</sub>
    </td>
  </tr>
</table>

## 🌀 Da v0.8.0 — o mundo inverso

Na noite em que o sino rachou, o último dobre não sumiu: **caiu por uma fenda** e foi parar no
**Avesso**, o lado de dentro do silêncio. O **badalo**, aquele que a Memória 6 diz ter sido
arrancado, caiu junto. E o Avesso não é um lugar novo: é **a própria cripta, do avesso**.
O leste virou oeste, as velas são negras, as covas estão abertas, e tudo está no escuro.

- **O mundo inverso**: a cripta inteira (64×48 tiles) espelhada da esquerda para a direita.
  O Cemitério fica a leste, o Trono a oeste. O que é trancado em cima está aberto embaixo:
  portas, portão e parede falsa não seguram ninguém
- **Escuro de verdade**: só há luz em volta da Vela, das velas negras, das fendas e dos
  dobres. Fora disso é quase breu, e **olhos piscam** nos cantos onde a luz não chega
- **Tudo do avesso**: árvores brancas e secas com corvos, **covas abertas** no lugar dos
  túmulos, **anjos chorando sangue**, mãos de osso saindo da terra, marcas de unha no chão.
  Cada alma que você acendeu em cima deixa uma **chama negra** no mesmo lugar, embaixo
- **3 fendas**: no Ossuário (a Fenda do Eco), no Cemitério e na Praça. Todas dormem até você
  ler a **Memória 6**; depois, cada uma leva ao **próprio reflexo** do outro lado
- **Nomes ao contrário**: entrar no reflexo de uma região mostra o nome dela de trás para frente
  (*Oiretimec*, *Salev sad acarp*), e as **placas do Avesso** também se leem ao contrário
- **🌑 O Mudo**: tudo o que o sino não disse ganhou corpo. Alto, curvado, sem rosto e sem boca,
  ele acorda quando você pega o **primeiro dobre** e caça a Vela **atravessando paredes**.
  No escuro só se veem os olhos. Quanto mais perto, mais **o coração da Vela bate**, mais a
  luz encolhe e mais **a borda da tela sangra**. Ele não morre: o golpe comum só o faz tremer,
  e só a **chama cheia** (segurar BtnA e soltar) o empurra para longe por uns segundos
- **Reflexos**: fantasmas-espelho que andam ao contrário da Vela
- **3 dobres perdidos** nos reflexos do Túmulo Secreto, do Santuário e da alavanca, em
  dourado (a única cor que o Avesso não troca)
- **A Sombra do Sineiro** espera ao lado do **altar negro**, no reflexo do trono. Leve os
  3 dobres e ela devolve o **badalo**. O Mudo para, a chama carrega mais rápido
  (0,65 s → 0,42 s) e a explosão fica maior
- **Final do sino**: com as 14 almas e o badalo, o altar dá o terceiro final, em que a
  Vela conserta o sino

<table>
  <tr>
    <td align="center" width="50%">
      <img src="assets/fenda.png" alt="A Fenda do Eco aberta no Ossuário" width="100%"><br>
      <sub><b>A Fenda do Eco</b> — abre depois da Memória 6</sub>
    </td>
    <td align="center" width="50%">
      <img src="assets/avesso-chegada.png" alt="Chegada ao Avesso no escuro, com a cena O AVESSO" width="100%"><br>
      <sub><b>Do outro lado</b> — o leste virou oeste</sub>
    </td>
  </tr>
  <tr>
    <td align="center" width="50%">
      <img src="assets/avesso-mudo.png" alt="O Mudo chegando perto da Vela no escuro, com a borda da tela vermelha" width="100%"><br>
      <sub><b>O Mudo</b> — a luz encolhe e a borda sangra</sub>
    </td>
    <td align="center" width="50%">
      <img src="assets/avesso.png" alt="O reflexo da Praça no escuro, com um Reflexo, chamas negras e olhos no breu" width="100%"><br>
      <sub><b>Salev sad acarp</b> — o reflexo da Praça das Velas</sub>
    </td>
  </tr>
  <tr>
    <td align="center" width="50%">
      <img src="assets/avesso-dobre.png" alt="A Vela perto de um dobre perdido, entre velas negras" width="100%"><br>
      <sub><b>Dobres perdidos</b> — 3 pedaços do som do sino</sub>
    </td>
    <td align="center" width="50%">
      <img src="assets/avesso-placa.png" alt="Placa do Avesso com o título OIRETIMEC" width="100%"><br>
      <sub><b>Placas do Avesso</b> — escritas ao contrário</sub>
    </td>
  </tr>
  <tr>
    <td align="center" width="50%">
      <img src="assets/avesso-sombra.png" alt="A Sombra do Sineiro ao lado do altar negro" width="100%"><br>
      <sub><b>A Sombra do Sineiro</b> — troca os dobres pelo badalo</sub>
    </td>
    <td align="center" width="50%">
      <img src="assets/mapa-avesso.png" alt="Mapa do Avesso: a cripta espelhada em violeta" width="100%"><br>
      <sub><b>Mapa do Avesso</b> — a névoa abre por reflexo de região</sub>
    </td>
  </tr>
</table>

<p align="center">
  <img src="assets/mundo-avesso.png" alt="O Avesso inteiro: a cripta espelhada, com os nomes das regiões ao contrário" width="860"><br>
  <sub>o mundo inverso inteiro, sem a escuridão (no jogo, só a luz da Vela), com chamas negras,
  os 3 dobres, a Sombra, os Reflexos e o Mudo no canto</sub>
</p>

<p align="center">
  <img src="assets/final-sino.png" alt="Final do sino: a Vela conserta o sino com o badalo" width="480"><br>
  <sub><b>Final do sino</b> — 14 almas e o badalo no altar</sub>
</p>

> A v0.7.0 trouxe o primeiro Avesso (uma área pequena e separada); a v0.8.0 o transformou
> no mundo inverso inteiro e sombrio.

## 🥚 Da v0.6.0 — segredos

A cripta agora esconde **7 segredos** (easter eggs). Nenhum é necessário para terminar o
jogo, mas o **Diário da Vela** conta quantos você já achou (`Segredos N/7`) e cada um toca a
fanfarra de segredo na primeira vez. Veja as [pistas](#-segredos-easter-eggs) mais abaixo.

## ✨ Da v0.5.0 — modelagem, história e mapa

<table>
  <tr>
    <td align="center" width="50%">
      <img src="assets/prologo-sino.png" alt="Prólogo: a torre do sino com o sino rachado, almas apagando e a lua" width="100%"><br>
      <sub><b>Prólogo — O Sino Rachado</b>: a história agora começa antes da Vela acordar</sub>
    </td>
    <td align="center" width="50%">
      <img src="assets/regiao-catacumbas.png" alt="Catacumbas: caixões nas paredes, teias, ossos, pilares e a alavanca" width="100%"><br>
      <sub><b>Catacumbas</b> — debaixo do Poço, com a alavanca do atalho</sub>
    </td>
  </tr>
  <tr>
    <td align="center" width="50%">
      <img src="assets/memorias.png" alt="Tela das Memórias do Sineiro com as páginas encontradas" width="100%"><br>
      <sub><b>6 Memórias do Sineiro</b> — páginas pelo mundo, para ler e reler</sub>
    </td>
    <td align="center" width="50%">
      <img src="assets/mapa-catacumbas.png" alt="Mapa novo rolando até as Catacumbas, com legenda e a região atual destacada" width="100%"><br>
      <sub><b>Mapa novo</b> — rola sozinho, legenda e a região atual pulsando</sub>
    </td>
  </tr>
</table>

- 🎨 **Modelagem nova de todos os bonecos**: contorno, luz e sombra em tudo. A Vela tem
  **caminhada em 4 quadros**, respira parada e balança as mãozinhas; os fantasmas ondulam
  a barra e **os olhos seguem a Vela**; o Guardião ganhou **coroa com joias, correntes e o
  sino rachado no peito**; cada NPC tem silhueta própria (xale e bengala, óculos e livro,
  avental e martelo, chapéu e pá, fantasminha translúcido)
- 🧱 **Cenário com volume**: paredes com topo e face de tijolos, sombra no chão ao pé
  delas, **espuma na margem da água**, túmulos em 3 formatos, tochas acesas, flores
  pálidas raras, ponte com pregos, portas com ferragens
- 🗺️ **Mundo maior (64×48)**: **Catacumbas** e **Ossuário** debaixo do Poço, com caixões,
  teias, ossos, estátuas de anjo e uma **alavanca que abre um portão-atalho** para o
  Cemitério (fica aberto no save)
- 📜 **Mais história**: prólogo ilustrado, **6 Memórias do Sineiro** espalhadas (contam
  quem era o Guardião), cenas curtas ao pegar cada chave, ao vencer o Guardião e na
  alavanca, e um **epílogo** quando o final verdadeiro vem com as 6 memórias
- 🧑‍🤝‍🧑 **NPCs novos**: o **Coveiro** no Cemitério e o **Eco** no Ossuário
- 🧭 **Mapa refeito**: rola sozinho para caber o mundo maior, legenda (alma, chave, baú,
  memória, vela, você), região atual pulsando e contador de memórias
- 🖼️ **Imagens do README saem do próprio firmware**: `tools/render` compila o `.ino` no PC
  com a LovyanGFX de verdade e grava as telas — o que você vê aqui é o mesmo desenho do
  aparelho, pixel a pixel (só não é foto do aparelho)
- 🛟 Save continua compatível (memórias e portão entram no mesmo save v3)

## ✨ Da v0.4.0 — a grande revisão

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
  (a v0.9.0 trouxe o 4º, com a **capa de cinzas**)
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

> 🕯️ As imagens deste README são desenhadas pelo próprio código do firmware rodando no PC
> (`tools/render` + `scripts/gen_media.py`, com a mesma biblioteca gráfica do M5StickS3).
> Não são fotos do aparelho: cores e brilho reais dependem da tela.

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
5. **Jogue pelo celular**: **joystick** para explorar (encoste o polegar em qualquer ponto
   do lado esquerdo; pouco empurrado anda devagar), **A** interage/ataca (segure para
   carregar), **B** volta nos menus e, com a capa, faz o **dash** junto com o joystick, e
   **START · MAPA** abre o mapa do mundo

<table>
  <tr>
    <td align="center" width="55%">
      <img src="assets/controle-celular.png" alt="Controle retrô do CRYPTBOUND no celular: carcaça de portátil antigo, joystick, tela LCD, START · MAPA e os botões A e B grandes" width="100%"><br>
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

Antes, a cripta cantava: mil velas e um sino de bronze guardavam o sono dos mortos.
Até a noite em que o sino rachou e o Sineiro apagou cada alma — menos uma pequena chama.
A caveirinha **Vela** acorda num cemitério onde o **Guardião do Silêncio** apagou todas as almas.

Não há fase nem caminho único: o mundo é aberto e você explora na ordem que quiser.
Reacenda as **14 chamas das almas** escondidas pelas regiões, encontre as **duas chaves** —
a de pedra e a do silêncio —, converse com os mortos que ainda restam, leia as placas,
vença o **Guardião** e leve pelo menos **8 almas** ao altar do trono, a leste.
Com **todas as 14**, o final é outro: o **final verdadeiro**.

> *“VELA: As almas da cripta apagaram. Todas elas. Vou reacender cada chama. Uma por uma.”*

Pelo caminho há **6 páginas de memória** do Sineiro. Cada uma abre na hora em que você a pega
e fica guardada para reler (no mapa, BtnB duas vezes). Elas contam a festa da lua nova, o sino
fundido com o bronze dos caixões, a tempestade que o rachou, e por que alguém escolheria o
silêncio. Junte as 6, acenda as 14 almas e o final verdadeiro ganha um **epílogo**: o Sineiro
diz o próprio nome.

E há um lado que a cripta esqueceu: depois da última memória, as **fendas** acordam e
levam ao **Avesso**, a cripta vista de dentro do espelho, sem nenhuma chama. Lá caíram o
último dobre do sino e o seu badalo; lá a **Sombra do Sineiro** (o silêncio que ele mesmo fez)
espera os **3 dobres perdidos**; e lá anda o **Mudo**, tudo o que o sino calou. Com o badalo
nas mãos, a Vela pode fazer mais do que acender o altar: pode **consertar o sino**.

<table>
  <tr>
    <td align="center" width="50%">
      <img src="assets/prologo.png" alt="Prólogo: a torre do sino à noite e as almas da cripta" width="100%"><br>
      <sub><b>Prólogo — O Sino Rachado</b></sub>
    </td>
    <td align="center" width="50%">
      <img src="assets/memoria.png" alt="A Vela pega uma página de memória no Cemitério e a leitura abre" width="100%"><br>
      <sub><b>Memória do Sineiro</b> — a página abre na hora</sub>
    </td>
  </tr>
  <tr>
    <td align="center" width="50%">
      <img src="assets/alavanca.png" alt="A alavanca das Catacumbas puxada: o portão do atalho range" width="100%"><br>
      <sub><b>A alavanca</b> — *CRAAANK*, o atalho abre</sub>
    </td>
    <td align="center" width="50%">
      <img src="assets/eco.png" alt="Eco, o fantasminha do Ossuário, falando com a Vela" width="100%"><br>
      <sub><b>Eco</b> — “...uma por uma... por uma...”</sub>
    </td>
  </tr>
</table>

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
      <img src="assets/epilogo.png" alt="Epílogo: o Sineiro fala com a Vela" width="100%"><br>
      <sub><b>Epílogo</b> — com as 6 memórias, o Sineiro descansa</sub>
    </td>
  </tr>
  <tr>
    <td align="center" width="50%">
      <img src="assets/bau.png" alt="Baú aberto no Bosque Secreto: coração extra" width="100%"><br>
      <sub><b>Baú no Bosque Secreto</b> — coração extra</sub>
    </td>
    <td align="center" width="50%">
      <img src="assets/guardiao.png" alt="Luta com o Guardião diante do altar" width="100%"><br>
      <sub><b>O Guardião</b> — vença-o para acender o altar</sub>
    </td>
  </tr>
</table>

<p align="center"><img src="assets/divisor.svg" alt="" width="760"></p>

## 🗺️ O mundo — aberto, de verdade

Um mapa contínuo de **64×48 tiles (1024×768 px)**, visto de cima, com câmera que segue
a Vela com scroll suave. Nada de andar só para frente: norte, sul, leste, oeste e diagonais
(no celular), colisão com paredes, árvores, túmulos, estantes, pilares e a água do Poço.

<p align="center">
  <img src="assets/mundo-completo.png" alt="O mundo inteiro do CRYPTBOUND: 64x48 tiles, 12 regiões da cripta, portas, lago, catacumbas e altar" width="860">
</p>

- **12 regiões** da cripta interligadas sem telas de fase: Cemitério, Túmulo Secreto, Bosque Secreto,
  Salão das Velas, Biblioteca Morta, Praça das Velas, Poço das Almas, Santuário,
  Antecâmara, Trono do Guardião e, debaixo do Poço, **Catacumbas** e **Ossuário**
- **+1 dimensão**: o **Avesso**, a cripta inteira espelhada e no escuro, do outro lado das
  3 fendas, com câmera e mapa próprios — veja a [novidade da v0.8.0](#-da-v080--o-mundo-inverso)
- **Atalho destravável**: a alavanca no fundo das Catacumbas sobe o portão que dá direto
  no Cemitério
- **Segredos**: um bosque escondido ao norte do Salão e uma **parede falsa** no Túmulo
- **Portas trancadas** no caminho: a de pedra e a do silêncio pedem a chave certa
- **Fantasma vagueando** por cada região — eles perseguem devagar quando você chega perto
  (e não se empilham mais uns sobre os outros)
- **Mapa do mundo** (segurar A+B) com **névoa de guerra**: chamas restantes, baús e
  memórias só aparecem nas regiões já exploradas; o mapa rola sozinho até a Vela, tem
  legenda e destaca a região atual; BtnB abre o **Diário da Vela** e, de novo, as **Memórias**
- **Save automático** em NVS: posição exata, direção, almas, chaves, baús, itens, vida
  máxima, checkpoint, regiões visitadas, memórias, portão do atalho, capítulo, finais,
  tempo de jogo, mortes, volume, Wi-Fi e idioma (saves das versões antigas migram mantendo o progresso)

<table>
  <tr>
    <td align="center" width="50%">
      <img src="assets/mapa.png" alt="Mapa do mundo dentro do jogo, com névoa nas regiões não visitadas" width="100%"><br>
      <sub><b>Mapa no jogo</b> — névoa de guerra, legenda, região atual, ponto de renascer e a Vela piscando</sub>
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
      <img src="assets/regiao-catacumbas.png" alt="Catacumbas com a alavanca do atalho" width="100%"><br>
      <sub><b>Catacumbas</b> ⚙️ a alavanca do atalho</sub>
    </td>
    <td align="center" width="33%">
      <img src="assets/regiao-ossuario.png" alt="Ossuário com estátuas de anjo e o Eco" width="100%"><br>
      <sub><b>Ossuário</b> 👻 o Eco</sub>
    </td>
  </tr>
  <tr>
    <td align="center" width="33%">
      <img src="assets/gameplay.png" alt="Vela explorando a Praça das Velas" width="100%"><br>
      <sub><b>Explorando</b> — câmera seguindo a Vela</sub>
    </td>
    <td align="center" width="33%">
      <img src="assets/guardiao.png" alt="Vela lutando com o Guardião diante do altar" width="100%"><br>
      <sub><b>A luta</b> 👑 vença o Guardião e leve 8+ almas ao altar</sub>
    </td>
    <td align="center" width="33%">
      <img src="assets/bau.png" alt="Baú aberto no Bosque Secreto" width="100%"><br>
      <sub><b>Baú</b> 🎁 coração extra</sub>
    </td>
  </tr>
</table>

<p align="center"><img src="assets/divisor.svg" alt="" width="760"></p>

## 👻 Personagens

<p align="center">
  <img src="assets/personagens.png" alt="Ficha de personagens top-down: Vela parada e andando, Fantasma, Guardião e suas fases, Vela Anciã, Bibliotecário, Ferreiro, Coveiro, Eco, Reflexo, Sombra do Sineiro, o Mudo e o morcego de cripta" width="820">
</p>

| Personagem | Quem é |
|---|---|
| 🕯️ **Vela** | A caveirinha protagonista, com caminhada em 4 quadros nas 4 direções e a chaminha acesa sobre a cabeça |
| 👑 **Guardião do Silêncio** | O fantasma coroado, com o sino rachado no peito, que apagou as almas e guarda o altar do trono. Brilha em vermelho antes de avançar, fica tonto ao bater na parede e leva 3 golpes (só com 8+ almas) |
| 👵 **Vela Anciã** | Espera no Salão das Velas; sabe onde dorme a chave de pedra |
| 📚 **Bibliotecário** | Guarda a Biblioteca Morta e conhece o segredo do Santuário |
| 🔨 **Ferreiro de Ossos** | Espera na Antecâmara e sabe do que o Guardião tem medo |
| ⚰️ **Coveiro** | Cava no Cemitério há cem anos; lembra do tempo em que o sino tocava |
| 👻 **Eco** | Um fantasminha no Ossuário que só repete pedaços do que ouviu — preste atenção (e olhe a fenda atrás dele) |
| 🌑 **Sombra do Sineiro** | Espera ao lado do altar negro, no reflexo do trono: um capuz com olhos e a corda do sino. É o silêncio que o Sineiro fez, e guarda o badalo |
| 🕳️ **O Mudo** | Alto, curvado, sem rosto. Tudo o que o sino não disse. Caça a Vela pelo Avesso atravessando paredes depois do primeiro dobre; não morre, só recua da chama cheia |
| 🪞 **Reflexos** | Fantasmas-espelho do Avesso, pálidos e rachados. Andam ao contrário da Vela e voltam para casa quando ela para |
| 🦇 **Morcegos de cripta** | Voam em senoide sobre o lago do Poço, nas Catacumbas e no Ossuário; asas batendo e olhinhos vermelhos |
| 👻 **Fantasmas famintos** | Vagueiam pelas regiões e perseguem devagar — ataque com a chama (BtnA) para libertá-los; às vezes deixam um coração |
| 🩸 **Fantasmas de sangue** | Invocados pelo Guardião a cada golpe que ele sofre; mais rápidos e insistentes |

## 🔑 Itens e segredos

<p align="center">
  <img src="assets/itens.png" alt="Ficha de itens e cenário: chama, chaves, memória, porta, altar, espinhos, baú, capa de cinzas, coração, vela, alavanca, portão, túmulo, catacumbas, ossuário, fenda, dobre perdido, vela negra, cova aberta, altar negro e chama negra" width="820">
</p>

- **14 chamas das almas** escondidas pelo mundo — atrás de árvores, numa ilha do Poço,
  depois da parede falsa...
- **Chave de pedra** no Túmulo Secreto (noroeste), **chave do silêncio** no Santuário (nordeste)
- **Placas** pelo caminho contam a história e apontam direções — chegue perto e aperte BtnA
- **Altar do trono**: vença o Guardião, leve **8+ almas** e interaja para acender o final
  (com as **14**, o final verdadeiro)
- **4 baús**: dois **corações extras** (vida máxima 3 → 5), a **bota de osso** (anda mais rápido)
  e a **capa de cinzas** (dash sem dano)
- **Corações** que os fantasmas às vezes deixam cair quando você está ferida
- **6 Memórias do Sineiro** (pergaminhos com fita vermelha) — releia no mapa, BtnB duas vezes
- **3 fendas** (Ossuário, Cemitério e Praça) e **3 dobres perdidos** no Avesso; o **badalo** carrega a chama mais rápido
- No Avesso, as **velas negras** também são ponto de renascer (e uma das poucas luzes)
- **Alavanca** nas Catacumbas: abre o **portão** do atalho para o Cemitério
- **Velas acesas** pelo caminho marcam o **ponto de renascer** (halo âmbar pulsando)
- **Espinhos** e fantasmas custam vidas — você renasce na última vela acesa
  (ou na entrada do capítulo, se ainda não acendeu nenhuma)

## 🧭 Guia da cripta

O mundo é aberto, mas há uma ordem natural, a mesma que o **Diário da Vela** sugere
como "Objetivo" (no mapa, BtnB):

1. **Acorde no Cemitério** e leia a placa: ela ensina os 2 botões. Converse com o
   **Coveiro** e com a **Vela Anciã**, no Salão das Velas, logo a leste
2. **Ache a chave de pedra** no Túmulo Secreto, no noroeste
3. **Abra a porta de pedra**, no caminho a leste do Cemitério. Começa o capítulo 2
4. **Ache a chave do silêncio** no Santuário, a nordeste da Praça das Velas
5. **Reacenda pelo menos 8 almas**. Sem elas o Guardião não sente os golpes
6. **Derrote o Guardião** no trono: fuja da investida e golpeie quando ele estiver tonto
7. **Leve as almas ao altar** do trono. Com as **14**, o final é o verdadeiro. Com as
   14 almas **e as 6 memórias**, vem o epílogo
8. **Extra**: com a Memória 6 lida, entre numa fenda, junte os 3 dobres no Avesso fugindo
   do Mudo e leve-os à Sombra, no altar negro (oeste). Com o **badalo** e as 14 almas, o
   altar dá o **final do sino**

Sem pressa: os **degraus no sul do Poço** descem para o **Ossuário** e as **Catacumbas**.
Lá embaixo há duas memórias e a **alavanca** que abre o atalho para o Cemitério.

<details>
<summary><b>🗝️ Onde está cada coisa (spoiler)</b></summary>

| Região | Almas | O que mais tem lá |
|---|:---:|---|
| Cemitério | 3 | Baú da **bota de osso**, **Memória 1**, Coveiro, placa, 1 fantasma e uma **fenda** |
| Túmulo Secreto | 1 | **Chave de pedra** e uma **parede falsa** (parece igual às outras) |
| Bosque Secreto | 1 | Baú de **coração extra**, escondido ao norte do Salão |
| Salão das Velas | 0 | Vela Anciã, velas de checkpoint, 1 fantasma |
| Biblioteca Morta | 1 | **Memória 2**, Bibliotecário |
| Praça das Velas | 2 | Placa com as direções, 2 fantasmas e uma **fenda** |
| Poço das Almas | 2 | Uma alma numa ilha do lago, degraus para baixo, 1 fantasma, 2 morcegos sobre a água |
| Santuário | 1 | **Chave do silêncio**, **Memória 3**, 1 fantasma |
| Antecâmara | 1 | Baú de **coração extra**, **Memória 4**, Ferreiro de Ossos, placa, 1 fantasma |
| Trono do Guardião | 2 | O Guardião, o altar, 1 fantasma |
| Catacumbas | 0 | **Memória 5**, **alavanca** do portão, baú da **capa de cinzas**, 1 fantasma, 1 morcego |
| Ossuário | 0 | **Memória 6**, Eco, placa, 1 fantasma, 1 morcego e a **Fenda do Eco** (abre com a Memória 6) |
| O Avesso | 0 | A cripta espelhada: **3 dobres perdidos** (reflexos do Túmulo Secreto, do Santuário e da alavanca), 3 Reflexos, 3 placas ao contrário, o **Mudo** e a **Sombra do Sineiro** no reflexo do trono (dá o **badalo**) |

As 14 almas estão todas na superfície: 5 no capítulo 1, 6 no capítulo 2 e 3 no capítulo 3.

</details>

## ⚔️ Combate em detalhe

| Coisa | Como funciona |
|---|---|
| **Golpe de chama** (BtnA) | Acerta o que está logo à frente da Vela, a ~26 px. A mira automática vira a Vela para o alvo mais perto antes do golpe |
| **Ataque carregado** | Segure BtnA. O anel aparece depois de 0,22 s e enche aos 0,65 s. Solte cheio para uma explosão de ~42 px em volta, que liberta todos os fantasmas comuns do raio e também conta como golpe no Guardião |
| **Vida** | Começa com 3 corações e vai até 5 com os baús. Cada toque de fantasma, do Guardião ou dos espinhos tira 1, com 1,3 s de invencibilidade (a Vela pisca) |
| **Corações no chão** | Quando a Vela está ferida, um fantasma libertado às vezes (cerca de 1 em 3) deixa um coração |
| **Morte** | Você renasce na última vela acesa que tocou, com a vida cheia. Sem checkpoint, renasce na entrada do capítulo. O save conta as mortes |
| **Fantasmas comuns** | Vagueiam em volta de casa e perseguem quando a Vela chega a ~62 px. São bem mais lentos que ela, que fica ainda mais rápida com a bota de osso |
| **Dash** (capa de cinzas) | ~45 px em 0,17 s na direção do passo (ou para onde a Vela olha). Sem dano nenhum durante o dash, nem dos espinhos. Esfria por 0,65 s |
| **Morcegos de cripta** | Vão e voltam na faixa deles em senoide, mergulham perto da Vela, tiram 1 vida ao encostar. Golpe ou explosão espantam; voltam em 25 s se você estiver longe |
| **Fantasmas de sangue** | O Guardião invoca 1 a cada golpe que leva. São mais rápidos e perseguem de mais longe (~120 px) |
| **Reflexos** (Avesso) | Copiam cada passo da Vela espelhado na horizontal: ela vai à direita, eles vão à esquerda. Parada, eles voltam devagar para casa. Fora do Avesso ficam congelados |
| **O Mudo** (Avesso) | Acorda no primeiro dobre e nasce no canto do Avesso mais longe da Vela. Anda reto até ela, atravessando paredes (fora da tela, corre). Encostar tira 1 vida e ele some por ~4 s. Golpe comum: treme 0,5 s. Chama cheia: recua ~56 px e fica parado 2,6 s. Some de vez quando a Sombra devolve o badalo |
| **Badalo** | Recompensa da Sombra: carga cheia em 0,42 s em vez de 0,65 s e explosão de ~50 px em vez de ~42 px |

**O Guardião**, passo a passo:

1. Só acorda quando a Vela entra no trono, e nunca sai de lá
2. Persegue devagar. Perto o bastante, **brilha em vermelho** por 0,65 s: é o aviso. Saia da linha dele
3. **Avança em linha reta** por ~0,4 s
4. Fica **tonto** (estrelinhas): 0,65 s, ou 1 s se bateu na parede. É a hora de golpear.
   Com **1 de vida**, o fim da investida solta a **onda do sino**: um anel que cresce de
   ~18 a ~62 px e fere só na borda. Colado nele você está dentro; longe, passe com o dash
5. Leva **3 golpes**, e só se você tiver **8+ almas** (sem elas a barra dele fica cinza).
   A cada golpe ele invoca um fantasma de sangue e fica mais agressivo: descansa menos
   entre as investidas
6. Vencido, ele fala com a Vela numa cena curta, e o altar pode ser aceso

## 🖥️ HUD, mapa, diário e memórias

- **HUD** (no alto, à esquerda): corações cheios e vazios, `almas N/14`, as chaves que
  você já tem (a de pedra em osso, a do silêncio em ouro), a bota de osso, a capa (acesa quando o dash está pronto) e o badalo. No Avesso, um selo
  `dobres n/3` logo abaixo. À direita
  fica a **bateria**. Na luta, aparece embaixo a barra do **GUARDIÃO**
- **Avisos** curtos aparecem no meio do alto da tela: nome da região ao entrar, item
  pego, porta trancada, "Fantasma libertado!"
- **Mapa** (segure A+B, ou START no celular): o mundo em 3 px por tile, rolando sozinho
  até a Vela. Regiões não visitadas ficam no escuro, e a região atual tem um contorno
  pulsando. A legenda mostra alma, chave, baú, memória, vela (ponto de renascer), fenda e você,
  com os contadores de almas e memórias embaixo. No Avesso, o mapa mostra só o Avesso (a cripta espelhada, em violeta), com névoa por reflexo de região, os dobres e `D n/3`
- **Diário da Vela** (BtnB no mapa): capítulo atual; almas, chaves e baús; vida máxima,
  bota, capa e segredos achados; no canto, o **fps** medido jogando; tempo de jogo e mortes; regiões, memórias e dobres encontrados; e o **objetivo** do momento
- **Memórias** (BtnB no diário): as 6 páginas do Sineiro, com as que faltam marcadas como
  vazias. BtnB passa para a próxima, A volta ao jogo
- **Conquistas** (BtnB depois da última memória): as 10, com `feito` ou o que falta.
  BtnB volta ao mapa, A volta ao jogo

<p align="center"><img src="assets/divisor.svg" alt="" width="760"></p>

## 🥚 Segredos (easter eggs)

Pistas, sem estragar a surpresa:

- 🐈‍⬛ Alguém tira uma soneca entre os livros. Dizem que tem **nove** vidas...
- 🦆 Nem tudo que boia no Poço das Almas é alma.
- 🪦 Três lápides têm algo a dizer, se você chegar perto e apertar BtnA.
- 🎉 No menu, quem **insiste** num botão acaba na festa.
- 🕯️ Fique parado um tempinho. A Vela também se entedia.
- 💀 E morrer muitas vezes tem um prêmio de consolação (este não conta no Diário).

<details>
<summary><b>🗝️ Onde está cada segredo (spoiler)</b></summary>

<table>
  <tr>
    <td align="center" width="50%">
      <img src="assets/segredo-gato.png" alt="Fuligem, o gato preto, acordado na Biblioteca Morta" width="100%"><br>
      <sub><b>Fuligem</b> — gato preto dormindo no canto nordeste da Biblioteca Morta.
      Faça <b>9 carinhos</b> (BtnA) e ele enche a sua vida</sub>
    </td>
    <td align="center" width="50%">
      <img src="assets/segredo-patinho.png" alt="Patinho de borracha boiando no Poço das Almas" width="100%"><br>
      <sub><b>Patinho de borracha</b> — boia no lago oeste do Poço. Aperte BtnA da ponte: <i>QUACK</i></sub>
    </td>
  </tr>
  <tr>
    <td align="center" width="50%">
      <img src="assets/segredo-lapide.png" alt="Lápide falante no Cemitério" width="100%"><br>
      <sub><b>Lápides falantes</b> — uma no Cemitério (perto do Coveiro), uma no sul do
      Cemitério e uma na Praça das Velas. Cada uma conta como um segredo</sub>
    </td>
    <td align="center" width="50%">
      <img src="assets/segredo-festa-menu.png" alt="Menu no modo festa" width="100%"><br>
      <sub><b>Modo festa</b> — no menu, <b>segure BtnB por 3 segundos</b> (ou B no celular).
      Segure de novo para desligar. Fica salvo</sub>
    </td>
  </tr>
  <tr>
    <td align="center" width="50%">
      <img src="assets/segredo-festa.png" alt="Fantasmas com chapéu de festa" width="100%"><br>
      <sub>No modo festa, os fantasmas usam <b>chapéu de festa</b> e soltam <b>confete</b> ao serem libertados</sub>
    </td>
    <td align="center" width="50%">
      <img src="assets/segredo-danca.png" alt="A Vela dançando sozinha com notas musicais" width="100%"><br>
      <sub><b>A Vela dança</b> — fique <b>12 segundos</b> sem apertar nada durante o jogo</sub>
    </td>
  </tr>
</table>

- 💀 Na **13ª morte**, a mensagem da tela de morte muda.
- Os segredos achados ficam no save; **Novo jogo** zera a contagem, mas o modo festa continua
  como você deixou (é uma preferência, como o volume).

</details>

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
| 🧥 Dash (com a capa) | **Andando (BtnB segurado) + toque no BtnA**: dash curto, sem dano |
| 🗺️ Abrir o mapa | **Segurar BtnA + BtnB** · no mapa, **BtnB** abre o **Diário da Vela** |
| ↕️ Trocar opção no menu | **BtnB** · confirmar com **BtnA** (Novo jogo pede um 2º BtnA para apagar o save) |
| 🌎 Trocar a língua | Menu → **Idioma/Language** · BtnA alterna **PT-BR ↔ English** na hora |
| ❓ Ver como jogar | Menu → **Como jogar** (passo a passo do celular e dos botões na tela) |

## 📱 Controle pelo celular — detalhes

O passo a passo completo está logo no começo deste README, em
[Como usar o controle pelo celular](#-como-usar-o-controle-pelo-celular-wi-fi),
e também na telinha do aparelho (menu → **Como jogar**). Resumo dos botões do gamepad:

| No celular | O que faz |
|---|---|
| 🕹️ **Joystick** | Anda em qualquer direção. Nasce onde o polegar encosta (lado esquerdo). Zona morta pequena no centro; pouco empurrado = devagar (35%), até o fim = normal. Nos menus vale como setas (a partir de ~42% do curso) |
| 🅰️ **A** | Interage (NPC/placa/baú/altar) ou ataca com a chama; segure para carregar |
| 🅱️ **B** | Volta nos menus, passa páginas · com o **joystick** empurrado e a capa: **dash** |
| 🗺️ **START · MAPA** | Abre o mapa do mundo (e volta ao jogo) |
| ⛶ **TELA CHEIA** | Esconde a barra do navegador (some se o navegador não deixar) |
| 🎚️ **ANALOGICO / 8 DIRECOES** | Troca o joystick entre analógico e 8 direções a toda velocidade |
| 📳 **VIBRA ON/OFF** | Liga/desliga a vibração do toque |
| 💀 **Tela do controle** | Status (conectado / sem conexão), direção atual e barra com a força do joystick; no topo, LED e tempo de resposta |

Por baixo, a página manda o **estado inteiro** do controle num único pedido
(`/s?m=<botões>&n=<carimbo>&x=<-100..100>&y=<-100..100>`), um pedido por vez: se algo
muda durante um envio, ele sai logo que o anterior termina. Enquanto algo está apertado,
repete a cada 150 ms; parado, manda um batimento a cada 1,5 s. Sem notícia do celular
por 800 ms, o jogo solta tudo. Pacotes atrasados são descartados. O menu mostra **Celular conectado!**
quando o controle está falando com o jogo.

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
| 🌀 **Avesso** | no Avesso: a melodia da exploração ao contrário e invertida, sino agudo e pulso duas oitavas abaixo |
| ✨ **Fanfarras** | alma reacendida, chave, segredo descoberto, capítulo novo, morte e **Guardião vencido** (ré menor → ré maior) |

E SFX em sequências no mesmo padrão: passos alternados, virar, ataque de chama,
fantasma libertado, dano, diálogo (tom muda por personagem/linha), placa, porta
trancada rangendo, porta abrindo com a chave, altar negado, mapa e menu — e, na v0.4.0,
baú, coração, chama carregada, explosão, aviso da investida do Guardião, vela acesa
(checkpoint) e o **sino da torre** do final verdadeiro — na v0.7.0, o **portal** e o **dobre** pego, e na
v0.8.0 o **coração da Vela** (cada vez mais rápido com o Mudo perto) e o grito surdo do **Mudo**;
na v0.9.0 o **dash** e o **morcego**; na v0.10.0 a **onda do sino**, e os passos mudam de tom
conforme o chão (grama, trilha, pedra, ponte; mais grave no Avesso).
As trocas de tema acontecem na fronteira do compasso, sem cortar a frase.
**Volume** no menu em 4 níveis: mudo, baixo, médio e alto.

## 📚 Capítulos

| Capítulo | Regiões |
|---|---|
| **1 · O Despertar** | Cemitério, Túmulo Secreto, Bosque Secreto e Salão das Velas |
| **2 · Além da Porta de Pedra** | Praça das Velas, Biblioteca Morta, Poço das Almas, Santuário, Catacumbas, Ossuário e, pelas fendas, o Avesso |
| **3 · O Guardião** | Antecâmara e Trono do Guardião |

<p align="center"><img src="assets/divisor.svg" alt="" width="760"></p>

## 💾 Save

O progresso fica na memória interna do M5StickS3 (NVS), sem cartão:

- **Quando salva**: ao pegar alma, chave, baú, memória ou segredo, ao acender um checkpoint, ao puxar
  a alavanca, ao entrar numa região nova ou num capítulo, ao renascer, nos finais, ao mudar
  volume, Wi-Fi ou idioma, e a cada 2 minutos de jogo
- **O que salva**: posição exata e direção da Vela, almas, chaves, baús (o da capa é a própria capa), memórias, portão
  do atalho, segredos, dobres, badalo, reflexos visitados no Avesso, conquistas (essas ficam mesmo no "Novo jogo"), modo festa, vida máxima, bota, checkpoint, regiões visitadas, capítulo liberado, finais,
  tempo de jogo, mortes, volume, Wi-Fi e idioma
- **Saves antigos**: os das versões 0.1 a 0.11 (e os do PR #3, com idioma) continuam valendo (quem salvou dentro do Avesso pequeno da v0.7.0 volta ao Cemitério). O jogo migra o que existe
  e começa do zero só o que é novo. Valores corrompidos são corrigidos ao carregar
- **Começar de novo**: menu → **Novo jogo** pede um segundo BtnA antes de apagar.
  **Continuar** volta exatamente de onde você parou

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
python3 scripts/check_prototypes.py   # imita os protótipos que o Arduino gera no .ino
```

Compila o próprio `cryptbound.ino` com stubs das bibliotecas (`tests/stubs/`) e verifica:
mapa e bordas, todo item/NPC/baú em tile andável, **alcançabilidade** de cada chama, baú,
região e do altar seguindo a ordem das chaves, save v3 e migração de saves antigos
(e saves corrompidos), ordem das tabelas da trilha, combate e mira automática, ataque
carregado, as fases do Guardião (sem nunca sair do trono), baús, checkpoints, corações,
o protocolo do controle web (batimento, pacotes atrasados; joystick: eixos, corte,
zona morta, andar devagar x correr, diagonal, dash pelo joystick, página antiga sem eixos), a história (prólogo → capítulo 1,
memórias, alavanca e portão, epílogo, Catacumbas só com a chave de pedra), os 7 segredos
(o patinho nunca sai da água), o mundo inverso (cada tile é o reflexo certo da cripta, só se
chega pelas fendas, as fendas não abrem atalho nenhum na cripta, chegada no reflexo, nomes ao
contrário, Reflexos espelhados, o Mudo caçando, ferindo, sumindo e recuando da chama, dobres,
badalo, final do sino, save antigo dentro da parede), a capa e o dash (só com a capa,
invencível, por cima dos espinhos, esfria, pelos dois jeitos de apertar), os morcegos
(faixa, senoide, dano, golpe, explosão, volta), as conquistas (cada condição, aviso sem
atropelar, save, saves antigos, ficam no novo jogo, os 12 reflexos alcançáveis, telas sem
texto encostando), a onda do sino (só com 1 de vida, dentro ileso, borda fere, dash
atravessa), o tom dos passos por chão, os dois idiomas (cada tela desenhada em PT-BR e em
English, sem texto vazando e sem português sobrando no inglês; idioma salvo e corrigido se
corrompido; a página do controle no idioma do jogo) e ~60 mil quadros do `loop()`
com entradas aleatórias — além de medir **todo texto desenhado** para pegar frases que
vazariam da tela de 240×135. Roda no CI com AddressSanitizer/UBSan.
CI verde não é teste no aparelho: brilho, som e desempenho reais só no M5StickS3.

As imagens do README:

```bash
python3 scripts/gen_media.py      # precisa do M5GFX (~/Arduino/libraries/M5GFX ou M5GFX_SRC=...)
python3 scripts/gen_video.py      # vídeo loading → menu (precisa de ffmpeg)
python3 scripts/gen_trailer.py    # trailer com som, cenas jogadas pelo firmware
node scripts/gen_controller.js    # capturas da página do controle (precisa do playwright)
```

## ⚙️ Por dentro

- **Um arquivo só**: `cryptbound/cryptbound.ino` tem o jogo inteiro: mundo, história,
  arte, som, save e o portal do controle. Nenhuma imagem ou som é carregado de fora:
  tudo é desenhado e tocado por código
- **Tela**: cada quadro é desenhado num framebuffer de 240×135 (16 bits, ~64 KB) e
  enviado de uma vez, sem piscar. A lógica roda em passo fixo de 60 Hz, com até 3
  passos por quadro se a tela atrasar
- **Mundo**: 64×48 tiles de 16 px guardados como texto (`WORLD[]`). Cada letra é um tipo
  de tile (`#` parede, `,` grama, `~` água, `k` caixão, `G` portão...). Detalhes como
  rachaduras, musgo e o formato do túmulo vêm de um hash da posição, então são sempre os
  mesmos no mesmo lugar
- **Bonecos**: desenhados com primitivas (elipses, triângulos, linhas) com contorno, luz
  e sombra. Animação por `millis()`: 4 quadros de passo, chamas tremendo, fantasmas
  ondulando
- **Som**: sequenciador próprio, não-bloqueante, com 6 vozes no speaker. As notas vêm de
  `scripts/gen_music.py`
- **Controle web**: o ESP32 cria o ponto de acesso `CRYPTBOUND-CTRL`, um DNS que responde
  tudo (portal cativo) e um servidor HTTP que entrega a página do gamepad e recebe
  `/s?m=<bits>&n=<contador>`
- **Tamanho** (compilado para ESP32-S3): ~1,1 MB de flash (33%) e ~64 KB de RAM global (19%)

## ❓ Problemas comuns

| Problema | O que fazer |
|---|---|
| A página do controle não abre sozinha | Abra o navegador e acesse **http://192.168.4.1** |
| O celular desconecta da rede "sem internet" | Escolha **manter conectado / usar mesmo assim** no aviso do Android |
| Não acho a rede **CRYPTBOUND-CTRL** | Confira no menu se **WiFi controle** está **ON** |
| A tela escureceu | Ficou 45 s sem toque: é economia de bateria. O primeiro toque só acorda a tela |
| A porta não abre | Cada porta pede a sua chave. A cor da moldura mostra qual: osso = pedra, ouro = silêncio |
| O Guardião não sente os golpes | Você precisa de **8 almas** acesas (a barra dele fica cinza até lá) |
| O altar não acende | O Guardião ainda está vivo, ou faltam almas |
| Quero rever uma memória | No jogo, segure A+B para abrir o mapa e aperte BtnB duas vezes |
| Som alto demais no ônibus | Menu → **Volume**: mudo, baixo, médio ou alto |

## 🗂️ Estrutura do projeto

```
cryptbound/
├── cryptbound/
│   └── cryptbound.ino    o jogo inteiro (mundo aberto top-down, história, som, arte, portal)
├── assets/               banner, divisor, screenshots, GIFs e vídeo loading→menu
├── scripts/
│   ├── gen_media.py      gera as imagens do README com o renderizador do firmware
│   ├── gen_music.py      compõe a trilha (tabelas do firmware + preview em áudio)
│   ├── gen_video.py      vídeo fiel do loading até o menu, com som
│   └── gen_trailer.py    trailer: cenas jogadas pelo firmware + cartazes + trilha/efeitos
├── tools/render/         o .ino compilado no PC com a LovyanGFX real: desenha as telas
├── tests/
│   ├── test_logic.cpp    testes de lógica fora do hardware (inclui o próprio .ino)
│   └── stubs/            M5Unified/Preferences/WiFi/WebServer de mentira para o PC
├── docs/
│   └── PLANO.md          plano de evolução diária
└── .github/workflows/    CI: testes (g++ + sanitizers), telas (tools/render) e compilação
```

## 🗺️ Roadmap

Veja [docs/PLANO.md](docs/PLANO.md) — o jogo evolui um pouco todo dia: novas regiões,
chefe com padrões de ataque, itens e mais história.

<p align="center"><img src="assets/divisor.svg" alt="" width="760"></p>

## 📄 Licença

MIT. História, personagens, mundo, música e arte são originais deste projeto.

<p align="center">
  <i>🕯️ Reacenda cada chama. Uma por uma. 💀</i>
</p>
