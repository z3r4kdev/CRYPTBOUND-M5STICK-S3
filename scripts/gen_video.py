#!/usr/bin/env python3
"""Video fiel ao firmware: loading cinematografico -> menu, com som.

Os quadros saem do proprio codigo de desenho do firmware (renderizador
tools/render, via gen_media.py: 240x135 ampliado 4x nearest-neighbor
numa moldura 1280x720) e a trilha sintetizada das mesmas notas/tempos de
gen_music.py (intro do loading + tema do menu + SFX de navegacao).
Nao e gravacao do aparelho.
"""
import shutil
import subprocess
import sys
from pathlib import Path

import numpy as np
from PIL import Image, ImageDraw, ImageFont

ROOT = Path(__file__).resolve().parent.parent
sys.path.insert(0, str(ROOT / "scripts"))
import gen_music as gm  # noqa: E402

import gen_media  # noqa: E402  (renderizador do firmware)

FPS = 24
LOAD_S = 7.2
MENU_S = 11.0
NAV = [(2.0, 1), (4.0, 2), (6.0, 3), (8.0, 2)]   # (t no menu, selecao)
OUTS = [ROOT / "assets" / "loading-menu.mp4",
        Path.home() / "workspace" / "your_files" / "cryptbound-loading-menu.mp4"]


RAW = None  # pasta com os quadros v_0000.ppm... (24 fps)


def frame_at(t):
    i = int(round(t * FPS))
    screen = Image.open(RAW / f"v_{i:04d}.ppm").convert("RGB")
    if t >= LOAD_S:
        mt = t - LOAD_S
        if mt < 0.4:  # fade-in do menu
            screen = Image.blend(Image.new("RGB", screen.size, (3, 4, 4)),
                                 screen, mt / 0.4)
    canvas = Image.new("RGB", (1280, 720), (5, 6, 7))
    d = ImageDraw.Draw(canvas)
    d.rounded_rectangle([152, 62, 1128, 612], 18, outline=(198, 154, 66),
                        width=3)
    canvas.paste(screen.resize((960, 540), Image.NEAREST), (160, 70))
    try:
        font = ImageFont.truetype(
            "/usr/share/fonts/truetype/dejavu/DejaVuSansMono-Bold.ttf", 24)
        small = ImageFont.truetype(
            "/usr/share/fonts/truetype/dejavu/DejaVuSansMono.ttf", 19)
    except OSError:
        font = small = ImageFont.load_default()
    d.text((640, 648), "CRYPTBOUND v0.5.0 — do loading ao menu",
           font=font, fill=(226, 218, 196), anchor="mm")
    d.text((640, 682), "telas e trilha sintetizadas do firmware (M5StickS3)",
           font=small, fill=(126, 126, 118), anchor="mm")
    return canvas


def build_audio():
    by = {s.name: s for s in gm.SONGS}
    total_s = LOAD_S + MENU_S
    out = np.zeros((int(total_s * gm.SR), 2))
    def place(audio, at_s):
        start = int(at_s * gm.SR)
        end = min(len(out), start + len(audio))
        out[start:end] += audio[:end - start]
    place(gm.render_song(by["LOADING"]), 0)
    menu = gm.render_song(by["MENU"], max_steps=int(MENU_S * 1000 / 390) + 2)
    place(menu, LOAD_S)
    for nt, _ in NAV:
        place(gm.render_sfx("MENU_MOVE"), LOAD_S + nt)
    place(gm.render_sfx("MENU_OK"), LOAD_S + 10.0)
    return gm._master(out)


def main():
    global RAW
    RAW = gen_media.run_renderer("video")
    total_s = LOAD_S + MENU_S
    n_frames = int(total_s * FPS)
    pcm = build_audio()
    for out_path in OUTS:
        out_path.parent.mkdir(parents=True, exist_ok=True)
    # WAV temporario + frames no stdin do ffmpeg
    wav = Path("/tmp/cryptbound-video.wav")
    subprocess.run(["ffmpeg", "-y", "-v", "error", "-f", "s16le",
                    "-ar", str(gm.SR), "-ac", "2", "-i", "-", str(wav)],
                   input=pcm.tobytes(), check=True)
    proc = subprocess.Popen(
        ["ffmpeg", "-y", "-v", "error",
         "-f", "rawvideo", "-pix_fmt", "rgb24", "-s", "1280x720",
         "-r", str(FPS), "-i", "-", "-i", str(wav),
         "-map", "0:v", "-map", "1:a",
         "-c:v", "libx264", "-pix_fmt", "yuv420p", "-crf", "20",
         "-c:a", "aac", "-b:a", "160k", "-shortest", str(OUTS[0])],
        stdin=subprocess.PIPE)
    for i in range(n_frames):
        proc.stdin.write(frame_at(i / FPS).tobytes())
    proc.stdin.close()
    proc.wait()
    if proc.returncode != 0:
        raise SystemExit(f"ffmpeg falhou ({proc.returncode})")
    OUTS[1].write_bytes(OUTS[0].read_bytes())
    shutil.rmtree(RAW, ignore_errors=True)
    for o in OUTS:
        print(f"{o}  {o.stat().st_size/1024:.0f} KB  {total_s:.1f}s")


if __name__ == "__main__":
    main()
