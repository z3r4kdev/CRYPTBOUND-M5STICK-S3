#!/usr/bin/env python3
"""Gera as imagens do README do CRYPTBOUND (v0.5.0).

As telas do jogo NAO sao mais redesenhadas em Python: o script compila
tools/render/render.cpp, que inclui o proprio cryptbound.ino e desenha
com a LovyanGFX de verdade (a mesma do M5GFX) num framebuffer 240x135
em memoria. Cada imagem sai do mesmo codigo de desenho do firmware
(tiles, bonecos, HUD, fonte), ampliada 2x com nearest-neighbor. Nao e
foto do aparelho. Banner e divisor em SVG continuam desenhados aqui; o
controle do celular sai da pagina real (scripts/gen_controller.js).

Precisa do codigo-fonte do M5GFX (o mesmo que a IDE instala). Por
padrao procura em ~/Arduino/libraries/M5GFX/src; ou use M5GFX_SRC=...
"""
import hashlib
import os
import shutil
import subprocess
import sys
import tempfile
from pathlib import Path
from PIL import Image, ImageDraw, ImageFont

ROOT = Path(__file__).resolve().parent.parent
ASSETS = ROOT / "assets"
ASSETS.mkdir(exist_ok=True)
W, H, S = 240, 135, 2

BLACK = (5, 6, 7); BONE = (226, 218, 196); BONE_D = (132, 128, 116)
BLOOD = (128, 18, 24); EYE = (230, 42, 36); FLAME = (105, 168, 176)
FLAME2 = (242, 166, 62); GHOST = (128, 146, 152); MUTED = (126, 126, 118)
GOLD = (198, 154, 66); CLOAK = (23, 28, 27)
WALL = (49, 51, 55); WALL_D = (18, 19, 22)


def font(size):
    for p in ("/usr/share/fonts/truetype/dejavu/DejaVuSansMono-Bold.ttf",
              "/usr/share/fonts/truetype/dejavu/DejaVuSans-Bold.ttf"):
        if Path(p).exists():
            return ImageFont.truetype(p, size)
    return ImageFont.load_default()


def text(d, s, x, y, col=BONE, size=8, anchor="mm"):
    d.text((x, y), s, font=font(size), fill=col, anchor=anchor)


def save(img, name, scale=S):
    img.resize((img.width * scale, img.height * scale),
               Image.NEAREST).save(ASSETS / name)
    print("assets/" + name)


# ---- renderizador: o codigo de desenho do firmware rodando no PC ----
def m5gfx_src():
    src = Path(os.environ.get("M5GFX_SRC",
                              Path.home() / "Arduino/libraries/M5GFX/src"))
    if not (src / "lgfx/v1/LGFX_Sprite.hpp").exists():
        sys.exit(f"M5GFX nao encontrado em {src}. Instale a biblioteca M5GFX "
                 "na IDE do Arduino ou aponte M5GFX_SRC=<M5GFX>/src")
    return src


def build_renderer():
    """Compila tools/render/render.cpp (os .o da LovyanGFX ficam em cache)."""
    src = m5gfx_src()
    key = hashlib.sha1(str(src.resolve()).encode()).hexdigest()[:10]
    cache = Path(tempfile.gettempdir()) / f"cryptbound-render-{key}"
    cache.mkdir(exist_ok=True)
    flags = ["-O1", "-w", "-DLGFX_LINUX_FB", f"-I{src}"]
    objs = []
    lib = [src / "lgfx/v1" / n for n in
           ("LGFXBase.cpp", "lgfx_fonts.cpp", "lgfx_v1_platforms.cpp",
            "lgfx_v1.cpp", "lgfx_v1_panel.cpp")]
    lib += sorted((src / "lgfx/utility").glob("*.c"))
    lib += sorted((src / "lgfx/Fonts/efont").glob("*.c"))
    lib += sorted((src / "lgfx/Fonts/IPA").glob("*.c"))
    for f in lib:
        o = cache / (f.name + ".o")
        if not o.exists():
            cc = ["gcc"] if f.suffix == ".c" else ["g++", "-std=c++17"]
            subprocess.run(cc + flags + ["-c", str(f), "-o", str(o)], check=True)
        objs.append(str(o))
    exe = cache / "render"
    subprocess.run(["g++", "-std=c++17"] + flags +
                   ["-I", str(ROOT / "tests/stubs"),
                    str(ROOT / "tools/render/render.cpp")] + objs +
                   ["-lpthread", "-o", str(exe)], check=True)
    return exe


def run_renderer(mode):
    """Roda o renderizador e devolve a pasta com os quadros .ppm."""
    out = Path(tempfile.mkdtemp(prefix=f"cryptbound-{mode}-"))
    subprocess.run([str(build_renderer()), mode, str(out)], check=True)
    return out


def main():
    raw = run_renderer("media")
    frame = lambda n: Image.open(raw / f"{n}.ppm").convert("RGB")

    # telas do jogo (mesmos nomes de antes + as novas da v0.5.0)
    screens = [
        "regiao-cemiterio", "regiao-tumulo", "regiao-bosque", "regiao-salao",
        "regiao-biblioteca", "regiao-praca", "regiao-poco", "regiao-santuario",
        "regiao-antecamara", "regiao-trono", "regiao-catacumbas",
        "regiao-ossuario", "gameplay", "guardiao", "bau", "memoria",
        "alavanca", "eco", "menu", "ajuda", "capitulos", "loading",
        "prologo", "prologo-sino", "dialogo", "cutscene-cap2",
        "cutscene-cap3", "final", "final-verdadeiro", "epilogo", "mapa",
        "mapa-catacumbas", "diario", "memorias",
        "segredo-gato", "segredo-patinho", "segredo-lapide",
        "segredo-festa-menu", "segredo-festa", "segredo-danca",
        # v0.7.0: o Avesso
        "fenda-dormindo", "fenda", "avesso-chegada", "avesso", "avesso-dobre",
        "avesso-sombra", "mapa-avesso", "final-sino",
        # v0.8.0: o mundo inverso
        "avesso-mudo", "avesso-placa",
        # v0.9.0
        "capa", "dash", "morcegos", "noite-1", "noite-14",
        "onda-do-sino", "conquistas", "conquista-aviso", "avesso-hud",
        "en-menu", "en-dialogo", "en-diario", "en-conquistas", "en-avesso"]
    for n in screens:
        save(frame(n), n + ".png")

    def gif(prefix, name, ms):
        names = sorted(p.stem for p in raw.glob(prefix + "_*.ppm"))
        fr = [frame(n).resize((W * S, H * S), Image.NEAREST) for n in names]
        fr[0].save(ASSETS / name, save_all=True, append_images=fr[1:],
                   duration=ms, loop=0)
        print("assets/" + name)
    gif("gif", "gameplay.gif", 110)
    gif("loading", "loading.gif", 300)

    # mundo inteiro, tiles de verdade (64x48 tiles = 1024x768)
    frame("mundo-completo").save(ASSETS / "mundo-completo.png")
    print("assets/mundo-completo.png")
    # o Avesso inteiro (a cripta espelhada, 64x48 tiles), so com a tinta
    frame("mundo-avesso").save(ASSETS / "mundo-avesso.png")
    print("assets/mundo-avesso.png")

    # fichas: cartas 56x56 desenhadas pelo firmware, montadas aqui
    def sheet(title, cards, name):
        rows = (len(cards) + 2) // 3
        img = Image.new("RGB", (480, 48 + rows * 126), (7, 8, 9))
        d = ImageDraw.Draw(img)
        text(d, title, 240, 24, size=17)
        for i, (card, label, sub) in enumerate(cards):
            cx, cy = 16 + (i % 3) * 156, 48 + (i // 3) * 126
            d.rounded_rectangle([cx, cy, cx + 144, cy + 116], 10,
                                fill=(16, 18, 18), outline=(58, 60, 58))
            img.paste(frame("card_" + card).resize((96, 96), Image.NEAREST),
                      (cx + 24, cy + 2))
            text(d, label, cx + 72, cy + 100, GOLD, size=10)
            text(d, sub, cx + 72, cy + 112, MUTED, size=8)
        save(img, name, scale=2)

    sheet("Personagens da cripta (visao de cima)", [
        ("vela", "VELA", "frente / costas / perfil"),
        ("vela-andando", "VELA ANDANDO", "4 quadros de passo"),
        ("fantasma", "FANTASMA", "os olhos seguem a Vela"),
        ("guardiao", "GUARDIAO", "coroa, correntes e sino"),
        ("investida", "INVESTIDA", "o aviso: saia da frente!"),
        ("atordoado", "ATORDOADO", "a hora de golpear"),
        ("sangue", "FANTASMA DE SANGUE", "invocado pelo Guardiao"),
        ("ancia", "VELA ANCIA", "no Salao das Velas"),
        ("bibliotecario", "BIBLIOTECARIO", "na Biblioteca Morta"),
        ("ferreiro", "FERREIRO", "de Ossos, na Antecamara"),
        ("coveiro", "COVEIRO", "no Cemiterio"),
        ("eco", "ECO", "o menino do Ossuario"),
        ("reflexo", "REFLEXO", "anda espelhado (Avesso)"),
        ("sombra", "SOMBRA DO SINEIRO", "guarda o badalo"),
        ("mudo", "O MUDO", "caca no escuro"),
        ("morcego", "MORCEGO DE CRIPTA", "voa em senoide"),
    ], "personagens.png")

    sheet("Itens, segredos e cenario", [
        ("alma", "CHAMA DA ALMA", "14 escondidas"),
        ("chave-pedra", "CHAVE DE PEDRA", "no Tumulo Secreto"),
        ("chave-silencio", "CHAVE DO SILENCIO", "no Santuario"),
        ("memoria", "MEMORIA", "6 paginas do Sineiro"),
        ("porta", "PORTA TRANCADA", "pede a chave certa"),
        ("altar", "ALTAR DO TRONO", "leve 8+ almas"),
        ("espinhos", "ESPINHOS", "nao pise!"),
        ("bau", "BAU", "4: vida, bota e capa"),
        ("capa", "CAPA DE CINZAS", "dash sem dano"),
        ("coracao", "CORACAO", "fantasmas deixam cair"),
        ("vela-acesa", "VELA ACESA", "ponto de renascer"),
        ("alavanca", "ALAVANCA", "nas Catacumbas"),
        ("portao", "PORTAO", "o atalho para o Cemiterio"),
        ("tumulos", "TUMULO", "lapide, cruz ou obelisco"),
        ("catacumba", "CATACUMBAS", "caixoes nas paredes"),
        ("estatua", "OSSUARIO", "anjos sem rosto"),
        ("portal", "FENDA", "3 portais para o Avesso"),
        ("dobre", "DOBRE PERDIDO", "3 no Avesso"),
        ("vela-negra", "VELA NEGRA", "a luz do Avesso"),
        ("cova", "COVA ABERTA", "os tumulos do avesso"),
        ("altar-negro", "ALTAR NEGRO", "onde a Sombra espera"),
        ("chama-negra", "CHAMA NEGRA", "sombra de alma acesa"),
    ], "itens.png")
    shutil.rmtree(raw, ignore_errors=True)
    mockups()


def mockups():

    # o controle pelo celular agora e fotografado da pagina de verdade:
    # scripts/gen_controller.js (v0.11.0)

    # ---- divisor + banner (SVG) ----
    (ASSETS / "divisor.svg").write_text('''<svg xmlns="http://www.w3.org/2000/svg" width="960" height="48" viewBox="0 0 960 48">
<line x1="40" y1="24" x2="400" y2="24" stroke="#3a3c3a" stroke-width="2"/>
<line x1="560" y1="24" x2="920" y2="24" stroke="#3a3c3a" stroke-width="2"/>
<g transform="translate(480,24)">
<ellipse cx="0" cy="-2" rx="17" ry="16" fill="#e2dac4"/>
<rect x="-9" y="10" width="18" height="8" fill="#e2dac4"/>
<circle cx="-6" cy="-2" r="4.5" fill="#050607"/><circle cx="7" cy="-2" r="4.5" fill="#050607"/>
<circle cx="-6" cy="-2" r="1.8" fill="#e62a24"/><circle cx="7" cy="-2" r="1.8" fill="#e62a24"/>
<polygon points="-5,-19 5,-19 0,-34" fill="#f2a63e"/>
</g>
<circle cx="420" cy="24" r="4" fill="#69a8b0"/><circle cx="540" cy="24" r="4" fill="#69a8b0"/>
</svg>
''')
    print("assets/divisor.svg")

    candles = "".join(
        f'<g transform="translate({x},{y})"><rect x="-3" y="0" width="6" height="26" '
        f'fill="#848074"/><polygon points="-6,0 6,0 0,-20" fill="#f2a63e"/>'
        f'<circle cx="0" cy="-6" r="16" fill="#f2a63e" opacity="0.14"/></g>'
        for (x, y) in [(70, 330), (150, 356), (1050, 330), (1130, 356),
                       (250, 372), (950, 372)])
    souls = "".join(
        f'<g transform="translate({x},{y})" opacity="0.9">'
        f'<ellipse cx="0" cy="0" rx="9" ry="14" fill="#69a8b0"/>'
        f'<ellipse cx="0" cy="5" rx="4.5" ry="7" fill="#e2dac4"/></g>'
        for (x, y) in [(330, 120), (880, 96), (420, 70), (790, 150), (600, 58)])
    tombs = "".join(
        f'<g transform="translate({x},392)"><rect x="-26" y="-64" width="52" '
        f'height="64" rx="24" fill="#141616"/><path d="M0 -44 v18 M-9 -36 h18" '
        f'stroke="#7e7e76" stroke-width="3"/></g>'
        for x in (210, 420, 780, 990))
    arches = "".join(
        f'<path d="M{x} 392 V150 Q{x+70} 70 {x+140} 150 V392" fill="none" '
        f'stroke="#171918" stroke-width="16"/>'
        for x in (30, 360, 690))
    (ASSETS / "banner.svg").write_text(f'''<svg xmlns="http://www.w3.org/2000/svg" width="1200" height="420" viewBox="0 0 1200 420">
<defs>
<linearGradient id="sky" x1="0" y1="0" x2="0" y2="1">
<stop offset="0" stop-color="#030404"/><stop offset="0.55" stop-color="#0b0d0c"/>
<stop offset="1" stop-color="#101511"/></linearGradient>
<radialGradient id="glow" cx="0.5" cy="0.42" r="0.55">
<stop offset="0" stop-color="#69a8b0" stop-opacity="0.20"/>
<stop offset="1" stop-color="#69a8b0" stop-opacity="0"/></radialGradient>
<linearGradient id="title" x1="0" y1="0" x2="0" y2="1">
<stop offset="0" stop-color="#fff8e6"/><stop offset="0.55" stop-color="#e2dac4"/>
<stop offset="1" stop-color="#b8a888"/></linearGradient>
</defs>
<rect width="1200" height="420" fill="url(#sky)"/>
<rect width="1200" height="420" fill="url(#glow)"/>
<circle cx="1064" cy="74" r="42" fill="#c9c2aa"/>
<circle cx="1042" cy="60" r="38" fill="#070808"/>
{arches}
{souls}
{tombs}
<rect y="392" width="1200" height="28" fill="#111312"/>
<rect y="392" width="1200" height="3" fill="#69a8b0"/>
{candles}
<g transform="translate(196,238)">
<polygon points="-52,154 58,154 0,26" fill="#171c1a"/>
<polygon points="-52,154 58,154 0,26" fill="none" stroke="#3a3c3a" stroke-width="3"/>
<ellipse cx="0" cy="8" rx="46" ry="46" fill="#e2dac4"/>
<rect x="-26" y="42" width="52" height="24" fill="#e2dac4"/>
<path d="M-14 48 v14 M0 48 v14 M14 48 v14" stroke="#848074" stroke-width="4"/>
<circle cx="-18" cy="8" r="12" fill="#050607"/><circle cx="20" cy="8" r="12" fill="#050607"/>
<circle cx="-15" cy="8" r="4.5" fill="#e62a24"/><circle cx="23" cy="8" r="4.5" fill="#e62a24"/>
<polygon points="-4,26 6,26 1,38" fill="#050607"/>
<polygon points="-12,-40 12,-40 0,-86" fill="#f2a63e"/>
<circle cx="0" cy="-52" r="26" fill="#f2a63e" opacity="0.16"/>
</g>
<g transform="translate(1004,222)" opacity="0.95">
<ellipse cx="0" cy="0" rx="56" ry="64" fill="#31363a"/>
<rect x="-56" y="0" width="112" height="58" fill="#31363a"/>
<polygon points="-56,58 -28,58 -42,78" fill="#31363a"/>
<polygon points="-28,58 0,58 -14,78" fill="#31363a"/>
<polygon points="0,58 28,58 14,78" fill="#31363a"/>
<polygon points="28,58 56,58 42,78" fill="#31363a"/>
<circle cx="-24" cy="-12" r="9" fill="#050607"/><circle cx="24" cy="-12" r="9" fill="#050607"/>
<circle cx="-24" cy="-12" r="3.5" fill="#e62a24"/><circle cx="24" cy="-12" r="3.5" fill="#e62a24"/>
<ellipse cx="0" cy="16" rx="8" ry="13" fill="#050607"/>
<polygon points="-36,-66 -12,-66 -24,-106" fill="#c69a42"/>
<polygon points="-12,-66 12,-66 0,-116" fill="#c69a42"/>
<polygon points="12,-66 36,-66 24,-106" fill="#c69a42"/>
</g>
<text x="600" y="196" text-anchor="middle" font-family="Georgia, 'Times New Roman', serif"
 font-size="104" font-weight="bold" fill="url(#title)" letter-spacing="8">CRYPTBOUND</text>
<line x1="330" y1="226" x2="540" y2="226" stroke="#69a8b0" stroke-width="2"/>
<line x1="660" y1="226" x2="870" y2="226" stroke="#69a8b0" stroke-width="2"/>
<circle cx="600" cy="226" r="6" fill="#f2a63e"/>
<text x="600" y="272" text-anchor="middle" font-family="Georgia, serif" font-size="38"
 font-style="italic" fill="#69a8b0">Souls of the Hollow Crypt</text>
<text x="600" y="326" text-anchor="middle" font-family="monospace" font-size="22"
 fill="#b8b4a6">mundo aberto top-down para M5StickS3</text>
<text x="600" y="360" text-anchor="middle" font-family="monospace" font-size="17"
 fill="#7e7e76">64x40 tiles - 10 regioes - 3 capitulos - 14 almas - controle pelo celular</text>
</svg>
''')
    print("assets/banner.svg")


if __name__ == "__main__":
    main()
