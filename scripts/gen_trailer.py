#!/usr/bin/env python3
"""Trailer do CRYPTBOUND com trilha e efeitos sonoros.

As cenas sao JOGADAS pelo proprio firmware: tools/render compila o
cryptbound.ino no PC (LovyanGFX de verdade), aperta os botoes virtuais
do controle do celular e deixa o loop() do jogo andar no tempo dele.
Cada som que o firmware manda tocar (efeito, fanfarra, tema) sai num
registro com o tempo exato; aqui ele vira audio com as mesmas notas de
scripts/gen_music.py. Os cartazes entre as cenas e a mixagem ficam
neste script. Nao e gravacao do aparelho.

    python3 scripts/gen_trailer.py      ->  assets/trailer.mp4
                                            assets/trailer-poster.png
                                            assets/trailer.webp
Precisa de: ffmpeg, numpy, pillow e o M5GFX (ver gen_media.py).
"""
import math
import shutil
import subprocess
import sys
import tempfile
from pathlib import Path

import numpy as np
from PIL import Image, ImageDraw, ImageFilter, ImageFont

ROOT = Path(__file__).resolve().parent.parent
sys.path.insert(0, str(ROOT / "scripts"))
import gen_music as gm  # noqa: E402
import gen_media  # noqa: E402  (renderizador do firmware)

FPS = 24
W, H = 1280, 720
SCALE = 5                      # 240x135 -> 1200x675
OUT = ROOT / "assets" / "trailer.mp4"
POSTER = ROOT / "assets" / "trailer-poster.png"
ANIM = ROOT / "assets" / "trailer.webp"   # o trailer inteiro, mudo, que toca no README
EXTRA = Path.home() / "workspace" / "your_files" / "cryptbound-trailer.mp4"

GOLD = (232, 186, 92)
BONE = (226, 218, 196)
GRAY = (130, 128, 120)
FONT_DIR = Path("/usr/share/fonts/truetype/dejavu")

SFX_NAMES = list(gm.SFX)                 # mesma ordem do enum SfxId
SONG_NAMES = [s.name for s in gm.SONGS]  # mesma ordem do enum SongId
SONG_BY = {s.name: s for s in gm.SONGS}

# Roteiro: cartazes (texto, subtitulo, efeito) e cenas do renderizador.
# "bed" e o tema que toca por baixo de cada trecho.
SCRIPT = [
    ("card", 2.6, "Uma cripta esquecida.", "Um sino rachado. Mil velas apagadas.", "BELL", "CUTSCENE"),
    ("shot", "prologo", "CUTSCENE"),
    ("card", 2.0, "Uma caveirinha.", "Uma chama.", "CANDLE", "CUTSCENE"),
    ("shot", "cemiterio", "EXPLORE1"),
    ("card", 2.0, "Um mundo aberto", "12 regiões para explorar", "SIGN", "EXPLORE1"),
    ("shot", "biblioteca", "EXPLORE1"),
    ("shot", "ponte", "EXPLORE1"),
    ("shot", "catacumbas", "EXPLORE1"),
    ("shot", "chave", "EXPLORE1"),
    ("card", 1.8, "14 almas para reacender", "", "CANDLE", "EXPLORE1"),
    ("shot", "alma", "EXPLORE1"),
    ("shot", "fantasmas", "EXPLORE1"),
    ("card", 2.2, "Uma fenda para o mundo inverso", "a cripta do avesso, no escuro", "PORTAL", "AVESSO"),
    ("shot", "portal", "AVESSO"),
    ("shot", "avesso", "AVESSO"),
    ("card", 2.0, "Algo anda sem fazer som", "e só a chama cheia o afasta", "MUDO", "AVESSO"),
    ("shot", "mudo", "AVESSO"),
    ("card", 2.2, "e o Guardião do Silêncio", "", "BOSS_WINDUP", "TENSION"),
    ("shot", "guardiao", "TENSION"),
    ("card", 2.0, "Memórias, segredos", "e um sino para consertar", "DIALOG", "EXPLORE2"),
    ("shot", "memoria", "EXPLORE2"),
    ("shot", "gato", "EXPLORE2"),
    ("shot", "pato", "EXPLORE2"),
    ("shot", "festa", "EXPLORE2"),
    ("shot", "danca", "EXPLORE2"),
    ("shot", "final", "ENDING"),
    ("shot", "menu", "ENDING"),
    ("end", 4.6, "", "", "BELL", "ENDING"),
]


def font(name, size):
    try:
        return ImageFont.truetype(str(FONT_DIR / name), size)
    except OSError:
        return ImageFont.load_default()


F_TITLE = font("DejaVuSerif-Bold.ttf", 60)
F_SUB = font("DejaVuSerif.ttf", 32)
F_LOGO = font("DejaVuSerif-Bold.ttf", 104)
F_SMALL = font("DejaVuSans.ttf", 22)
F_TINY = font("DejaVuSans.ttf", 17)


def load_raw(raw):
    shots = {}
    for line in (raw / "manifest.txt").read_text().split("\n"):
        if line.strip():
            name, n = line.split()
            shots[name] = int(n)
    events = {}
    for line in (raw / "events.txt").read_text().split("\n"):
        if not line.strip():
            continue
        shot, ms, kind, sid, pitch = line.split()
        events.setdefault(shot, []).append((int(ms) / 1000, kind, int(sid), int(pitch)))
    return shots, events


def timeline(shots):
    """[(inicio_s, duracao_s, item)] na ordem do roteiro."""
    t, out = 0.0, []
    for item in SCRIPT:
        dur = shots[item[1]] / FPS if item[0] == "shot" else item[1]
        out.append((t, dur, item))
        t += dur
    return out, t


# ---------------- imagem ----------------
def vignette():
    v = Image.new("L", (W, H), 0)
    d = ImageDraw.Draw(v)
    d.ellipse([-W * 0.15, -H * 0.35, W * 1.15, H * 1.35], fill=255)
    return v.filter(ImageFilter.GaussianBlur(120))


VIGNETTE = vignette()


def ember_layer(t, seed, n=26):
    """Brasas subindo devagar (deterministico)."""
    rng = np.random.default_rng(seed)
    img = Image.new("RGB", (W, H), (0, 0, 0))
    d = ImageDraw.Draw(img)
    for _ in range(n):
        x0, speed, ph = rng.uniform(80, W - 80), rng.uniform(30, 70), rng.uniform(0, 30)
        y = H + 20 - ((t + ph) * speed) % (H + 60)
        x = x0 + 14 * math.sin((t + ph) * 1.3)
        r = rng.uniform(1.5, 3.2)
        a = max(0.0, min(1.0, (H - y) / H)) * 0.9
        c = tuple(int(v * a) for v in (240, 150, 60))
        d.ellipse([x - r, y - r, x + r, y + r], fill=c)
    return img.filter(ImageFilter.GaussianBlur(1.2))


def text_card(title, sub, t, dur, seed):
    base = Image.new("RGB", (W, H), (4, 4, 6))
    glow = Image.new("RGB", (W, H), (26, 15, 7))
    base = Image.composite(glow, base, VIGNETTE)
    base = Image.fromarray(np.maximum(np.asarray(base), np.asarray(ember_layer(t, seed))))
    layer = Image.new("RGBA", (W, H), (0, 0, 0, 0))
    d = ImageDraw.Draw(layer)
    ty = H // 2 - (22 if sub else 0)
    rise = 6 * (1 - min(1.0, t / 0.6))
    d.text((W // 2, ty + rise), title, font=F_TITLE, fill=GOLD + (255,), anchor="mm")
    if sub:
        d.text((W // 2, ty + 62 + rise), sub, font=F_SUB, fill=BONE + (255,), anchor="mm")
    # fade do texto
    a = min(1.0, t / 0.35, (dur - t) / 0.3)
    alpha = layer.split()[3].point(lambda v: int(v * max(0.0, a)))
    layer.putalpha(alpha)
    base = base.convert("RGBA")
    base.alpha_composite(layer)
    img = base.convert("RGB")
    fade = min(1.0, t / 0.25, (dur - t) / 0.25)
    return Image.blend(Image.new("RGB", (W, H)), img, max(0.0, fade))


def end_card(t, dur):
    base = text_card("", "", t, dur, 99)
    d = ImageDraw.Draw(base)
    a = max(0.0, min(1.0, t / 0.6, (dur - t) / 0.5))
    col = lambda c: tuple(int(v * a) for v in c)
    d.text((W // 2, 280), "CRYPTBOUND", font=F_LOGO, fill=col(GOLD), anchor="mm")
    d.text((W // 2, 360), "Souls of the Hollow Crypt", font=F_SUB, fill=col(BONE), anchor="mm")
    d.text((W // 2, 440), "um jogo de mundo aberto para o M5StickS3",
           font=F_SMALL, fill=col(BONE), anchor="mm")
    d.text((W // 2, 474), "2 botões  ·  controle no celular  ·  código aberto",
           font=F_SMALL, fill=col(GRAY), anchor="mm")
    d.text((W // 2, 668), "imagens e som gerados do código do firmware, não é gravação do aparelho",
           font=F_TINY, fill=col((92, 90, 84)), anchor="mm")
    return base


FRAME_BG = None


def game_frame(raw, shot, i, n):
    global FRAME_BG
    if FRAME_BG is None:
        FRAME_BG = Image.new("RGB", (W, H), (3, 3, 4))
        d = ImageDraw.Draw(FRAME_BG)
        d.rectangle([37, 19, 37 + 240 * SCALE + 5, 19 + 135 * SCALE + 5],
                    outline=(96, 74, 34), width=2)
    i = min(i, n - 1)
    screen = Image.open(raw / f"{shot}_{i:04d}.ppm").convert("RGB")
    img = FRAME_BG.copy()
    img.paste(screen.resize((240 * SCALE, 135 * SCALE), Image.NEAREST), (40, 22))
    return img


def fade_edges(img, t, dur, fin, fout):
    a = 1.0
    if fin:
        a = min(a, t / fin)
    if fout:
        a = min(a, (dur - t) / fout)
    if a >= 1.0:
        return img
    return Image.blend(Image.new("RGB", (W, H)), img, max(0.0, a))


# ---------------- audio ----------------
def pitch_shift(x, semis):
    if not semis:
        return x
    f = 2 ** (semis / 12)
    idx = np.arange(0, len(x) - 1, f)
    return np.stack([np.interp(idx, np.arange(len(x)), x[:, c]) for c in range(2)], 1)


def build_audio(tl, total, events):
    n = int((total + 0.5) * gm.SR)
    bed = np.zeros((n, 2))
    fx = np.zeros((n, 2))
    duck = np.ones(n)

    def place(buf, audio, at, gain=1.0):
        s = int(at * gm.SR)
        if s >= n:
            return
        e = min(n, s + len(audio))
        buf[s:e] += audio[:e - s] * gain

    # temas: um trecho continuo por tema, com fade nas trocas
    acts = []
    for start, dur, item in tl:
        name = item[-1]
        if acts and acts[-1][0] == name:
            acts[-1][2] = start + dur
        else:
            acts.append([name, start, start + dur])
    for k, (name, a, b) in enumerate(acts):
        song = SONG_BY[name]
        steps = int((b - a) * 1000 / song.step_ms) + 4
        reps = []
        while sum(len(r) for r in reps) < (b - a + 1.5) * gm.SR:   # loop do tema
            reps.append(gm.render_song(song, max_steps=steps))
        audio = np.concatenate(reps)
        length = int((b - a + (0.0 if k == len(acts) - 1 else 0.3)) * gm.SR)
        audio = audio[:length].copy()
        fo = int(0.45 * gm.SR)
        audio[-fo:] *= np.linspace(1, 0, fo)[:, None]
        fi = int(0.06 * gm.SR)
        audio[:fi] *= np.linspace(0, 1, fi)[:, None]
        place(bed, audio, a, 0.55 if name != "TENSION" else 0.5)

    sfx_cache = {}

    def sfx(name, pitch=0):
        key = (name, pitch)
        if key not in sfx_cache:
            sfx_cache[key] = pitch_shift(gm.render_sfx(name), pitch)
        return sfx_cache[key]

    for start, dur, item in tl:
        if item[0] in ("card", "end"):
            place(fx, sfx(item[4]), start + 0.12, 0.8)
            continue
        for at, kind, sid, pitch in events.get(item[1], []):
            if at >= dur:
                continue
            if kind == "s":
                name = SFX_NAMES[sid]
                gain = 0.28 if name in ("STEP_A", "STEP_B") else 0.95
                place(fx, sfx(name, pitch), start + at, gain)
            elif kind == "f":
                fan = gm.render_song(gm.SONGS[sid])
                place(fx, fan, start + at, 0.85)
                s = int((start + at) * gm.SR)
                e = min(n, s + len(fan) - int(0.8 * gm.SR))
                r = int(0.12 * gm.SR)
                if e > s + 2 * r:  # o tema abaixa enquanto a fanfarra toca
                    duck[s:s + r] = np.minimum(duck[s:s + r], np.linspace(1, 0.25, r))
                    duck[s + r:e - r] = np.minimum(duck[s + r:e - r], 0.25)
                    duck[e - r:e] = np.minimum(duck[e - r:e], np.linspace(0.25, 1, r))
            # "m" (troca de tema no jogo) fica a cargo dos trechos acima
    mix = bed * duck[:, None] + fx
    # limitador suave: os picos (golpes, sino) nao derrubam o volume geral
    ref = np.percentile(np.abs(mix), 99.7) + 1e-9
    mix = np.tanh(mix / ref * 0.9)
    return gm._master(mix)


def main():
    raw = gen_media.run_renderer("trailer")
    shots, events = load_raw(raw)
    tl, total = timeline(shots)
    print(f"trailer: {total:.1f}s em {len(tl)} trechos")
    pcm = build_audio(tl, total, events)

    tmp = Path(tempfile.mkdtemp(prefix="cryptbound-trailer-mix-"))
    wav = tmp / "mix.wav"
    subprocess.run(["ffmpeg", "-y", "-v", "error", "-f", "s16le", "-ar", str(gm.SR),
                    "-ac", "2", "-i", "-", str(wav)], input=pcm.tobytes(), check=True)
    OUT.parent.mkdir(parents=True, exist_ok=True)
    proc = subprocess.Popen(
        ["ffmpeg", "-y", "-v", "error",
         "-f", "rawvideo", "-pix_fmt", "rgb24", "-s", f"{W}x{H}",
         "-r", str(FPS), "-i", "-", "-i", str(wav),
         "-map", "0:v", "-map", "1:a",
         "-c:v", "libx264", "-preset", "slow", "-tune", "animation",
         "-pix_fmt", "yuv420p", "-crf", "22", "-movflags", "+faststart",
         "-c:a", "aac", "-b:a", "160k", "-shortest", str(OUT)],
        stdin=subprocess.PIPE)
    poster_src = None
    for k, (start, dur, item) in enumerate(tl):
        nf = int(round((start + dur) * FPS)) - int(round(start * FPS))
        prev = tl[k - 1][2][0] if k else "card"
        nxt = tl[k + 1][2][0] if k + 1 < len(tl) else "card"
        for f in range(nf):
            t = f / FPS
            if item[0] == "card":
                img = text_card(item[2], item[3], t, dur, k)
            elif item[0] == "end":
                img = end_card(t, dur)
            else:
                img = game_frame(raw, item[1], f, shots[item[1]])
                img = fade_edges(img, t, dur, 0.2 if prev != "shot" else 0,
                                 0.2 if nxt != "shot" else 0)
                if item[1] == "guardiao" and f == 33:  # investida com a aura
                    poster_src = img.copy()
            proc.stdin.write(img.tobytes())
    proc.stdin.close()
    proc.wait()
    if proc.returncode != 0:
        raise SystemExit(f"ffmpeg falhou ({proc.returncode})")

    poster(poster_src or game_frame(raw, "guardiao", 0, 1))
    animation()
    try:
        EXTRA.parent.mkdir(parents=True, exist_ok=True)
        EXTRA.write_bytes(OUT.read_bytes())
    except OSError:
        pass
    shutil.rmtree(tmp, ignore_errors=True)
    shutil.rmtree(raw, ignore_errors=True)
    print(f"{OUT}  {OUT.stat().st_size / 1024:.0f} KB  {total:.1f}s")
    print(f"{POSTER}")


def animation():
    """Trailer inteiro como WebP animado (640x360, 12 fps, sem som): o
    GitHub nao toca mp4 do repositorio dentro do README, mas imagem
    animada sim. Um selo no canto lembra que clicando tem som."""
    label = ("drawtext=fontfile=" + str(FONT_DIR / "DejaVuSans-Bold.ttf") +
             ":text='clique para ver com som':fontsize=14:fontcolor=0xE8BA5C"
             ":box=1:boxcolor=0x000000@0.6:boxborderw=6:x=w-tw-14:y=h-th-12")
    subprocess.run(["ffmpeg", "-v", "error", "-y", "-i", str(OUT), "-an", "-vf",
                    "fps=12,scale=640:360:flags=lanczos," + label,
                    "-c:v", "libwebp_anim", "-q:v", "70", "-loop", "0", str(ANIM)],
                   check=True)


def poster(src):
    """Capa clicavel do README: quadro do Guardiao + titulo + 'play'."""
    img = src.convert("RGBA")
    shade = Image.new("RGBA", (W, H), (0, 0, 0, 90))
    img.alpha_composite(shade)
    band = Image.new("L", (1, H), 0)   # degrade escuro embaixo p/ o titulo
    for y in range(H):
        band.putpixel((0, y), int(235 * max(0.0, (y - 380) / (H - 380)) ** 0.8))
    img.alpha_composite(Image.merge("RGBA", (*Image.new("RGB", (W, H), (4, 3, 2)).split(),
                                              band.resize((W, H)))))
    d = ImageDraw.Draw(img)
    d.text((W // 2, 560), "CRYPTBOUND", font=F_LOGO, fill=GOLD, anchor="mm",
           stroke_width=4, stroke_fill=(10, 6, 4))
    d.text((W // 2, 638), "trailer  ·  com som", font=F_SUB, fill=BONE, anchor="mm",
           stroke_width=3, stroke_fill=(10, 6, 4))
    cx, cy, r = 300, 330, 70   # no chao vazio, sem cobrir o Guardiao
    d.ellipse([cx - r, cy - r, cx + r, cy + r], fill=(12, 8, 6, 210), outline=GOLD, width=5)
    d.polygon([(cx - 24, cy - 38), (cx - 24, cy + 38), (cx + 40, cy)], fill=GOLD)
    img.convert("RGB").save(POSTER, optimize=True)


if __name__ == "__main__":
    main()
