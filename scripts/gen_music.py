#!/usr/bin/env python3
"""Composicao original do CRYPTBOUND (v0.3.0) — fonte unica da trilha.

Define os temas (menu, exploracao por capitulo, tensao do Guardiao,
cutscene, final, loading), fanfarras e SFX como eventos de notas.
Daqui saem, das MESMAS notas/tempos:
  1. as tabelas do firmware (bloco entre MUSIC-TABLES-BEGIN/END no .ino)
  2. o preview em audio sintetizado (organ/sino/baixo/arpejo), que NAO
     e gravacao do aparelho — e a partitura do codigo tocada fora dele.

Uso:
  python3 scripts/gen_music.py            # atualiza tabelas no .ino
  python3 scripts/gen_music.py --preview  # + gera o MP3 de preview
"""
import math
import re
import subprocess
import sys
from pathlib import Path

ROOT = Path(__file__).resolve().parent.parent
INO_PATH = ROOT / "cryptbound" / "cryptbound.ino"
PREVIEW = Path.home() / "workspace" / "your_files" / "cryptbound-trilha-preview.mp3"

# vozes: 0 orgao(melodia) 1 baixo 2 arpejo 3 sino/caixa de musica
#        4 pad(quinta) 5 pulso/coracao
V_ORGAN, V_BASS, V_ARP, V_BELL, V_PAD, V_PULSE = range(6)

_NAMES = {"C": 0, "C#": 1, "D": 2, "D#": 3, "E": 4, "F": 5, "F#": 6,
          "G": 7, "G#": 8, "A": 9, "A#": 10, "B": 11}

def N(name):
    """'D5' -> 74, 'C#5' -> 73, 'Bb4' -> 70."""
    if name[1] == "b":
        return _NAMES[name[0]] - 1 + (int(name[2]) + 1) * 12
    if name[1] == "#":
        return _NAMES[name[:2]] + (int(name[2]) + 1) * 12
    return _NAMES[name[0]] + (int(name[1]) + 1) * 12

def freq(midi):
    return 440.0 * 2 ** ((midi - 69) / 12)

# acorde: (baixo midi, [fundamental, terca, quinta] p/ arpejo/pad)
CHORDS = {
    "Dm": (50, [62, 65, 69]), "Bb": (46, [58, 62, 65]),
    "F":  (53, [53, 57, 60]), "A":  (45, [57, 61, 64]),
    "Gm": (43, [55, 58, 62]), "C":  (48, [60, 64, 67]),
    "D":  (50, [62, 66, 69]), "Bm": (47, [59, 62, 66]),
    "G":  (43, [55, 59, 62]), "Em": (52, [52, 55, 59]),
}

class Song:
    def __init__(self, name, step_ms, bars, loop=True):
        self.name, self.step_ms, self.bars, self.loop = name, step_ms, bars, loop
        self.events = []          # (step, midi, dur_steps, voice)
    @property
    def loop_steps(self):
        if not self.loop and self.events:   # 1x: dura ate a ultima nota
            return max(step + dur for step, _, dur, _ in self.events)
        return self.bars * 8
    @property
    def seconds(self):
        return self.loop_steps * self.step_ms / 1000
    def add(self, step, midi, dur, voice):
        self.events.append((step, midi, dur, voice))
    def phrase(self, bar, notes, voice=V_ORGAN):
        """notes: [(offset_em_colcheias, 'D5', duracao), ...] dentro do compasso."""
        for off, name, dur in notes:
            self.add(bar * 8 + off, N(name), dur, voice)
    def harmony(self, progression, style):
        """Baixo + pad + arpejo seguindo a progressao (1 acorde/compasso)."""
        for bar, ch in enumerate(progression):
            bass, tones = CHORDS[ch]
            s = bar * 8
            if style in ("menu", "ending"):
                self.add(s, bass, 7, V_BASS)
                self.add(s + 4, bass + 7, 3, V_BASS)      # quinta no meio
                self.add(s, tones[2], 8, V_PAD)
                pat = [0, 1, 2, 1, 0, 1, 2, 1]
                for i, t in enumerate(pat):
                    self.add(s + i, tones[t], 1, V_ARP)
            elif style == "intro":
                self.add(s, bass, 8, V_BASS)
                self.add(s, tones[2], 8, V_PAD)
                for i in (0, 2, 4, 6):
                    self.add(s + i, tones[[0, 1, 2, 1][i // 2]], 2, V_ARP)
            elif style.startswith("explore"):
                zone = int(style[-1])
                self.add(s, bass, 8, V_BASS)
                if zone >= 1:
                    self.add(s + 4, bass + 7, 4, V_BASS)
                self.add(s, tones[2] - 12, 8, V_PAD)
                if zone == 1:
                    for i in (0, 4):
                        self.add(s + i, tones[1], 2, V_ARP)
                elif zone == 2:
                    for i, t in zip((0, 2, 3, 6), (0, 2, 1, 2)):
                        self.add(s + i, tones[t], 1, V_ARP)
            elif style == "cutscene":
                if bar % 2 == 0:
                    self.add(s, bass, 8, V_BASS)
                pat = [0, 1, 2, 1, 2, 1, 0, 1]
                for i, t in enumerate(pat):
                    self.add(s + i, tones[t] + 12, 1, V_BELL)
            elif style == "ending_soft":
                self.add(s, bass, 7, V_BASS)
                self.add(s, tones[2], 8, V_PAD)
                for i in (0, 2, 4, 6):
                    self.add(s + i, tones[[0, 1, 2, 1][i // 2]], 2, V_ARP)
        self.events.sort()

def build_songs():
    songs = []

    # ---- LOADING: intro cinematografica (16 colcheias x 400ms = 6,4s) ----
    # olhos no escuro -> sino -> titulo -> velas -> acorde final -> menu
    s = Song("LOADING", 400, 2, loop=False)
    s.add(0, N("D3"), 16, V_BASS)
    s.add(0, N("A3"), 16, V_PAD)
    s.phrase(0, [(0, "D5", 4), (4, "F5", 4)], V_BELL)
    s.phrase(1, [(0, "A5", 3), (3, "G5", 1), (4, "F5", 2), (6, "E5", 2)], V_ORGAN)
    for step, name in [(4, "D6"), (8, "F6"), (12, "A6")]:   # velas acendendo
        s.add(step, N(name), 3, V_BELL)
    s.add(12, N("D4"), 4, V_ORGAN); s.add(12, N("F4"), 4, V_ARP)
    s.add(12, N("A4"), 4, V_PAD)
    s.events.sort(); songs.append(s)

    # ---- MENU: tema principal, 20 compassos (~62s de loop) ----
    # intro sino (4) + tema A (8) + variacao B (8), re menor
    s = Song("MENU", 390, 20)
    prog = (["Dm", "Dm", "Bb", "A"] +
            ["Dm", "Bb", "F", "A", "Gm", "Dm", "Bb", "A"] +
            ["Dm", "Bb", "Gm", "A", "Dm", "F", "Bb", "A"])
    s.harmony(prog[:4], "intro")
    # harmonia do resto com offset de compasso
    rest = Song("tmp", 390, 16); rest.harmony(prog[4:], "menu")
    s.events += [(st + 32, m, d, v) for st, m, d, v in rest.events]
    s.phrase(0, [(0, "D5", 4), (4, "F5", 4)], V_BELL)
    s.phrase(1, [(0, "A5", 6), (6, "G5", 2)], V_BELL)
    s.phrase(2, [(0, "F5", 4), (4, "E5", 4)], V_BELL)
    s.phrase(3, [(0, "E5", 4), (4, "C#5", 4)], V_BELL)
    s.phrase(4, [(0, "D5", 2), (2, "F5", 2), (4, "A5", 4)])
    s.phrase(5, [(0, "Bb4", 2), (2, "D5", 2), (4, "F5", 4)])
    s.phrase(6, [(0, "A5", 3), (3, "G5", 1), (4, "F5", 2), (6, "E5", 2)])
    s.phrase(7, [(0, "E5", 4), (4, "C#5", 4)])
    s.phrase(8, [(0, "D5", 2), (2, "G5", 2), (4, "Bb5", 4)])
    s.phrase(9, [(0, "A5", 3), (3, "G5", 1), (4, "F5", 2), (6, "E5", 2)])
    s.phrase(10, [(0, "F5", 4), (4, "D5", 4)])
    s.phrase(11, [(0, "C#5", 6), (7, "D5", 1)])
    s.phrase(12, [(0, "D6", 2), (2, "C6", 2), (4, "A5", 4)])
    s.phrase(13, [(0, "Bb5", 4), (4, "A5", 2), (6, "G5", 2)])
    s.phrase(14, [(0, "G5", 2), (2, "Bb5", 2), (4, "D6", 4)])
    s.phrase(15, [(0, "A5", 4), (4, "C#6", 4)])
    s.phrase(16, [(0, "F5", 2), (2, "A5", 2), (4, "D6", 4)])
    s.phrase(17, [(0, "C6", 4), (4, "A5", 4)])
    s.phrase(18, [(0, "Bb5", 3), (3, "A5", 1), (4, "G5", 2), (6, "F5", 2)])
    s.phrase(19, [(0, "E5", 4), (4, "C#5", 3), (7, "D5", 1)])
    for bar in (4, 8, 12, 16):        # sino dobra o inicio das frases
        s.add(bar * 8, N("D6") if bar >= 12 else N("A5"), 4, V_BELL)
    s.events.sort(); songs.append(s)

    # ---- EXPLORACAO por capitulo: ambiente dark esparso, 16 compassos ----
    prog = ["Dm", "Dm", "Bb", "F", "Dm", "Gm", "Bb", "A",
            "Dm", "Dm", "Bb", "F", "Gm", "Dm", "Bb", "A"]
    frags = [(0, [(0, "D5", 8)]), (2, [(0, "F5", 6), (6, "E5", 2)]),
             (4, [(0, "A5", 4), (4, "G5", 4)]), (6, [(0, "F5", 4), (4, "E5", 4)]),
             (8, [(0, "D5", 8)]), (10, [(0, "Bb4", 4), (4, "D5", 4)]),
             (12, [(0, "A4", 4), (4, "C#5", 4)]), (14, [(0, "D5", 6), (6, "F5", 2)])]
    for zone in range(3):
        s = Song(f"EXPLORE{zone}", 430 - zone * 15, 16)
        s.harmony(prog, f"explore{zone}")
        for bar, notes in frags:
            s.phrase(bar, notes, V_BELL)
            if zone == 2:              # capitulo 3: orgao sombra abaixo do sino
                for off, name, dur in notes:
                    s.add(bar * 8 + off, N(name) - 12, dur, V_ORGAN)
        s.events.sort(); songs.append(s)

    # ---- AVESSO (v0.7.0): o tema de exploracao do outro lado do sino ----
    # a mesma melodia, espelhada: de tras para frente (retrogrado) e de
    # cabeca para baixo em volta de D5 (inversao); harmonia ao contrario
    avesso = Song("AVESSO", 450, 16)
    avesso.harmony(list(reversed(prog)), "explore1")
    total = 16 * 8
    for bar, notes in frags:
        for off, name, dur in notes:
            st = bar * 8 + off
            inv = 2 * N("D5") - N(name)
            avesso.add(total - (st + dur), inv, dur, V_BELL)
            avesso.add(total - (st + dur), inv - 24, dur, V_PULSE)
    avesso.events.sort()

    # ---- TENSAO: perto do Guardiao/trono, pedal em re + tritono ----
    s = Song("TENSION", 240, 8)
    for bar in range(8):
        for i in range(8):
            note = "Eb3" if i == 6 else "D3"
            s.add(bar * 8 + i, N(note), 1, V_BASS)
        s.add(bar * 8, N("D2"), 2, V_PULSE)          # coracao
        s.add(bar * 8 + 3, N("D2"), 1, V_PULSE)
        if bar % 2 == 1:
            s.add(bar * 8 + 4, N("Ab4"), 4, V_BELL)  # tritono distante
    s.phrase(1, [(0, "Eb5", 4), (4, "D5", 4)], V_ORGAN)
    s.phrase(3, [(0, "Ab4", 4), (4, "G4", 4)], V_ORGAN)
    s.phrase(5, [(0, "C#5", 4), (4, "Eb5", 4)], V_ORGAN)
    s.phrase(7, [(0, "D5", 8)], V_ORGAN)
    s.events.sort(); songs.append(s)

    # ---- CUTSCENE: caixa de musica sombria, 8 compassos ----
    s = Song("CUTSCENE", 460, 8)
    s.harmony(["Dm", "Bb", "F", "A", "Dm", "Gm", "Bb", "A"], "cutscene")
    s.phrase(0, [(0, "D5", 4), (4, "F5", 4)], V_BELL)
    s.phrase(2, [(0, "A5", 4), (4, "G5", 4)], V_BELL)
    s.phrase(4, [(0, "F5", 4), (4, "E5", 4)], V_BELL)
    s.phrase(6, [(0, "E5", 4), (4, "C#5", 4)], V_BELL)
    s.events.sort(); songs.append(s)

    # ---- FINAL: amanhecer em re maior, 12 compassos ----
    s = Song("ENDING", 360, 12)
    prog = ["D", "Bm", "G", "A", "D", "Bm", "Em", "A", "G", "A", "D", "D"]
    s.harmony(prog[:8], "ending")
    rest = Song("tmp", 360, 4); rest.harmony(prog[8:], "ending_soft")
    s.events += [(st + 64, m, d, v) for st, m, d, v in rest.events]
    s.phrase(0, [(0, "F#5", 2), (2, "A5", 2), (4, "D6", 4)])
    s.phrase(1, [(0, "C#6", 4), (4, "B5", 4)])
    s.phrase(2, [(0, "A5", 2), (2, "G5", 2), (4, "F#5", 4)])
    s.phrase(3, [(0, "E5", 6), (6, "F#5", 2)])
    s.phrase(4, [(0, "F#5", 2), (2, "A5", 2), (4, "D6", 4)])
    s.phrase(5, [(0, "C#6", 4), (4, "B5", 4)])
    s.phrase(6, [(0, "A5", 4), (4, "G5", 4)])
    s.phrase(7, [(0, "F#5", 4), (4, "E5", 4)])
    s.phrase(8, [(0, "D5", 4), (4, "F#5", 4)], V_BELL)
    s.phrase(9, [(0, "E5", 4), (4, "C#5", 4)], V_BELL)
    s.phrase(10, [(0, "D5", 8)], V_BELL)
    s.phrase(11, [(0, "D6", 8)], V_BELL)
    s.events.sort(); songs.append(s)
    songs.append(avesso)
    return songs

# ---- fanfarras (nao-loop, tocam por cima e a musica retoma) ----
def build_fanfares():
    out = []
    def fan(name, step_ms, bars, notes):
        s = Song(name, step_ms, bars, loop=False)
        for step, nm, dur, voice in notes:
            s.add(step, N(nm), dur, voice)
        s.events.sort(); out.append(s)
    fan("FAN_SOUL", 150, 2, [(0, "A5", 3, V_BELL), (2, "D6", 5, V_BELL),
                             (0, "D5", 3, V_ARP), (2, "F5", 3, V_ARP),
                             (4, "A5", 4, V_ARP), (0, "D3", 8, V_BASS)])
    fan("FAN_KEY", 160, 2, [(0, "D5", 2, V_ORGAN), (2, "F5", 2, V_ORGAN),
                            (4, "A5", 2, V_ORGAN), (6, "D6", 8, V_ORGAN),
                            (6, "F6", 8, V_BELL), (0, "D3", 8, V_BASS),
                            (8, "D3", 6, V_BASS), (8, "A3", 6, V_PAD)])
    fan("FAN_SECRET", 220, 2, [(0, "D5", 4, V_BELL), (4, "Ab4", 4, V_BELL),
                               (8, "A4", 4, V_BELL), (12, "D5", 4, V_BELL),
                               (0, "D3", 16, V_BASS)])
    fan("FAN_CHAPTER", 220, 2, [(0, "D3", 8, V_BASS), (0, "D4", 8, V_ORGAN),
                                (0, "F4", 8, V_ARP), (8, "A3", 8, V_BASS),
                                (8, "C#4", 8, V_ORGAN), (8, "E4", 8, V_ARP),
                                (4, "D5", 4, V_BELL), (12, "A4", 4, V_BELL)])
    fan("FAN_DEATH", 320, 2, [(0, "D5", 4, V_ORGAN), (4, "C#5", 4, V_ORGAN),
                              (8, "Bb4", 4, V_ORGAN), (12, "A4", 4, V_ORGAN),
                              (0, "D3", 16, V_BASS)])
    # v0.4.0: Guardiao derrotado (cadencia picarda: ré menor -> ré maior)
    fan("FAN_BOSS", 180, 2, [(0, "D3", 8, V_BASS), (0, "D4", 4, V_ORGAN),
                             (0, "F4", 4, V_ARP), (4, "A3", 4, V_BASS),
                             (4, "E4", 4, V_ORGAN), (4, "G4", 4, V_ARP),
                             (8, "D3", 8, V_BASS), (8, "F#4", 8, V_ORGAN),
                             (8, "A4", 8, V_ARP), (8, "D6", 8, V_BELL)])
    return out

# ---- SFX: sequencias (at_ms, midi_ou_freq, dur_ms, canal) ----
# canal 1 = principal, 6 = segundo (camada)
def build_sfx():
    def seq(*notes):
        return [(at, int(round(freq(N(nm)))) if isinstance(nm, str) else nm,
                 dur, chan) for at, nm, dur, chan in notes]
    return {
        "STEP_A": seq((0, "D3", 45, 1)),
        "STEP_B": seq((0, "C3", 45, 1)),
        "TURN": seq((0, "A4", 35, 1), (35, "D5", 45, 1)),
        "MENU_MOVE": seq((0, "A4", 40, 1)),
        "MENU_OK": seq((0, "D5", 60, 1), (60, "A5", 90, 1)),
        "MENU_BACK": seq((0, "A4", 50, 1), (50, "D4", 80, 1)),
        "LOCKED": seq((0, "D3", 90, 1), (90, "C3", 130, 1)),
        "ATTACK": seq((0, "D6", 30, 1), (30, "A5", 30, 1), (60, "F5", 50, 1)),
        "GHOST_FREED": seq((0, "D6", 70, 1), (60, "A5", 70, 6), (120, "F5", 120, 1)),
        "GUARDIAN_HIT": seq((0, "Eb3", 140, 1), (0, "Ab3", 140, 6)),
        "HURT": seq((0, "A3", 90, 1), (80, "Eb3", 160, 1)),
        "DIALOG": seq((0, "F5", 45, 1)),
        "SIGN": seq((0, "D5", 55, 1), (55, "F5", 70, 1)),
        "DOOR_LOCKED": seq((0, "D2", 110, 1), (130, "D2", 110, 1)),
        "DOOR_OPEN": seq((0, "D3", 120, 1), (110, "Eb3", 120, 1),
                         (220, "E3", 160, 1), (360, "A3", 140, 6)),
        "ALTAR_DENIED": seq((0, "A3", 140, 1), (140, "Eb3", 220, 1)),
        "MAP": seq((0, "F5", 60, 1), (60, "D5", 90, 1)),
        "CANDLE": seq((0, "D6", 120, 1), (90, "A6", 160, 6)),
        # v0.4.0
        "CHEST": seq((0, "D4", 80, 1), (70, "F4", 80, 1), (140, "A4", 80, 1),
                     (210, "D5", 200, 6), (210, "F5", 200, 1)),
        "HEART": seq((0, "A5", 60, 1), (60, "D6", 110, 6)),
        "CHARGE": seq((0, "D5", 50, 1), (50, "F5", 50, 1), (100, "A5", 50, 1),
                      (150, "D6", 120, 6)),
        "NOVA": seq((0, "D6", 40, 1), (30, "A5", 40, 6), (60, "F5", 50, 1),
                    (100, "D5", 60, 6), (150, "A4", 120, 1)),
        "BOSS_WINDUP": seq((0, "D2", 160, 1), (0, "Ab2", 160, 6),
                           (180, "D2", 200, 1), (180, "Ab2", 200, 6)),
        "BELL": seq((0, "D4", 900, 6), (0, "A4", 900, 1),
                    (1000, "D4", 900, 6), (1000, "F#4", 900, 1),
                    (2000, "D4", 1200, 6), (2000, "A4", 1200, 1)),
        "CONFIRM_WIPE": seq((0, "D4", 80, 1), (100, "D4", 80, 1)),
        # v0.6.0: easter eggs
        "QUACK": seq((0, "Bb5", 40, 1), (40, "F5", 90, 1), (40, "Bb4", 90, 6)),
        "PURR": seq((0, "D3", 90, 1), (110, "D3", 90, 1), (220, "E3", 120, 1)),
        "PARTY": seq((0, "D5", 60, 1), (60, "F#5", 60, 1), (120, "A5", 60, 1),
                     (180, "D6", 160, 6), (180, "F#6", 160, 1)),
        # v0.7.0: o Avesso
        "PORTAL": seq((0, "D6", 70, 1), (60, "Ab5", 70, 6), (120, "D5", 70, 1),
                      (180, "Ab4", 70, 6), (240, "D4", 260, 1), (240, "D6", 260, 6)),
        "DOBRE": seq((0, "D4", 500, 6), (0, "A4", 500, 1), (40, "D5", 380, 1)),
        # v0.8.0: o mundo inverso (coracao da Vela e o Mudo)
        "HEARTBEAT": seq((0, "D2", 70, 1), (150, "D2", 90, 1)),
        "MUDO": seq((0, "Ab2", 420, 1), (0, "A2", 420, 6), (200, "D2", 500, 1)),
        # v0.9.0: capa de cinzas e morcegos
        "DASH": seq((0, "A4", 30, 1), (25, "D5", 30, 1), (50, "A5", 60, 6)),
        "BAT": seq((0, "E6", 30, 1), (40, "C6", 30, 1), (80, "G5", 60, 6)),
        # v0.10.0: a onda do sino do Guardiao ferido
        "RING": seq((0, "D3", 380, 6), (0, "A3", 300, 1), (60, "D4", 260, 1)),
    }

SONGS = build_songs() + build_fanfares()
SFX = build_sfx()

# ---------- geracao das tabelas do firmware ----------
def firmware_block():
    lines = ["// [MUSIC-TABLES-BEGIN] gerado por scripts/gen_music.py — nao editar a mao"]
    lines.append("enum SongId { SONG_NONE = -1, " +
                 ", ".join(f"SONG_{s.name}" for s in SONGS) + ", SONG_COUNT };")
    for s in SONGS:
        lines.append(f"static const MEvent EV_{s.name}[] = {{")
        row = []
        for step, midi, dur, voice in s.events:
            row.append(f"{{{step},{midi},{dur},{voice}}}")
            if len(row) == 6:
                lines.append("  " + ",".join(row) + ","); row = []
        if row:
            lines.append("  " + ",".join(row) + ",")
        lines.append("};")
    lines.append("static const SongDef SONGS[SONG_COUNT] = {")
    for s in SONGS:
        lines.append(f"  {{EV_{s.name}, {len(s.events)}, {s.step_ms}, "
                     f"{s.loop_steps}, {'true' if s.loop else 'false'}}},  // {s.name}")
    lines.append("};")
    lines.append("enum SfxId { " +
                 ", ".join(f"SFX_{k}" for k in SFX) + ", SFX_COUNT };")
    for name, notes in SFX.items():
        body = ",".join(f"{{{at},{fr},{dur},{chan}}}" for at, fr, dur, chan in notes)
        lines.append(f"static const SfxNote SFXN_{name}[] = {{{body}}};")
    lines.append("static const SfxDef SFXS[SFX_COUNT] = {")
    for name, notes in SFX.items():
        total = max(at + dur for at, _, dur, _ in notes)
        lines.append(f"  {{SFXN_{name}, {len(notes)}, {total}}},  // {name}")
    lines.append("};")
    lines.append("// [MUSIC-TABLES-END]")
    return "\n".join(lines)

def update_firmware():
    src = INO_PATH.read_text()
    block = firmware_block()
    pat = re.compile(r"// \[MUSIC-TABLES-BEGIN\].*?// \[MUSIC-TABLES-END\]", re.S)
    if pat.search(src):
        src = pat.sub(lambda _: block, src, count=1)
    else:
        raise SystemExit("marcadores MUSIC-TABLES nao encontrados no .ino")
    INO_PATH.write_text(src)
    total = sum(len(s.events) for s in SONGS)
    print(f"tabelas atualizadas: {len(SONGS)} temas/fanfarras, {total} eventos, "
          f"{len(SFX)} SFX")

# ---------- sintese do preview (mesmas notas/tempos) ----------
SR = 44100

def _env(n, attack, release, decay=None):
    import numpy as np
    t = np.arange(n) / SR
    e = np.minimum(1.0, t / max(attack, 1e-4))
    if decay:
        e = e * np.exp(-t / decay)
    rel = int(release * SR)
    if 0 < rel < n:
        e[-rel:] *= np.linspace(1, 0, rel)
    return e

def _voice_tone(voice, midi, dur_s):
    import numpy as np
    f = freq(midi)
    n = max(1, int(dur_s * SR))
    t = np.arange(n) / SR
    if voice == V_ORGAN:
        y = (np.sin(2*np.pi*f*t) + 0.45*np.sin(2*np.pi*2*f*t)
             + 0.22*np.sin(2*np.pi*3*f*t) + 0.10*np.sin(2*np.pi*4*f*t)
             + 0.35*np.sin(2*np.pi*f/2*t))
        y *= _env(n, 0.03, 0.09)
        gain = 0.20
    elif voice == V_BASS:
        y = np.sin(2*np.pi*f*t) + 0.35*np.sin(2*np.pi*2*f*t)
        y *= _env(n, 0.015, 0.08)
        gain = 0.30
    elif voice == V_ARP:
        y = np.sin(2*np.pi*f*t) + 0.30*np.sin(2*np.pi*2*f*t)
        y *= _env(n, 0.004, 0.02, decay=0.16)
        gain = 0.11
    elif voice == V_BELL:
        y = (np.sin(2*np.pi*f*t) + 0.55*np.sin(2*np.pi*2.76*f*t)
             + 0.25*np.sin(2*np.pi*5.4*f*t))
        y *= _env(n, 0.003, 0.05, decay=0.55)
        gain = 0.16
    elif voice == V_PAD:
        y = np.sin(2*np.pi*f*t) + 0.20*np.sin(2*np.pi*2*f*t)
        y *= _env(n, 0.25, 0.30)
        gain = 0.07
    else:  # pulso/coracao: seno grave caindo
        f0 = max(f, 55.0)
        ph = 2*np.pi*(f0*t - 0.35*f0*t*t/max(dur_s, 0.01))
        y = np.sin(ph) * _env(n, 0.005, 0.03, decay=0.09)
        gain = 0.42
    return y * gain

_PAN = {V_ORGAN: 0.0, V_BASS: 0.0, V_ARP: 0.35, V_BELL: -0.30,
        V_PAD: -0.15, V_PULSE: 0.0}

def render_song(song, max_steps=None):
    """Stereo float32 do tema (loop inteiro ou trecho), mesmas notas/tempos."""
    import numpy as np
    steps = song.loop_steps if max_steps is None else min(max_steps, song.loop_steps)
    step_s = song.step_ms / 1000
    total = int((steps * step_s + 1.2) * SR)
    out = np.zeros((total, 2), dtype=np.float64)
    for step, midi, dur, voice in song.events:
        if step >= steps:
            continue
        dur_s = dur * step_s * (1.6 if voice == V_BELL else 0.98)
        y = _voice_tone(voice, midi, dur_s)
        start = int(step * step_s * SR)
        end = min(total, start + len(y))
        if end <= start:
            continue
        pan = _PAN[voice]
        out[start:end, 0] += y[:end-start] * math.sqrt((1 - pan) / 2) * 1.414
        out[start:end, 1] += y[:end-start] * math.sqrt((1 + pan) / 2) * 1.414
    return out

def render_sfx(name):
    import numpy as np
    notes = SFX[name]
    total = int((max(at + dur for at, _fr, dur, _ch in notes) / 1000 + 0.25) * SR)
    out = np.zeros((total, 2), dtype=np.float64)
    for at, fr, dur, chan in notes:
        midi = 69 + 12 * math.log2(fr / 440)
        y = _voice_tone(V_BELL if fr > 900 else V_ORGAN, midi, dur / 1000 * 1.4)
        start = int(at / 1000 * SR)
        end = min(total, start + len(y))
        out[start:end, 0] += y[:end-start]
        out[start:end, 1] += y[:end-start]
    return out

def _reverb(x):
    """Reverb simples de cripta: IR exponencial estereo via FFT."""
    import numpy as np
    rng = np.random.default_rng(7)
    ir_len = int(1.6 * SR)
    t = np.arange(ir_len) / SR
    outs = []
    for ch in range(2):
        ir = rng.standard_normal(ir_len) * np.exp(-t / 0.38)
        ir[:int(0.012 * SR)] = 0
        nfft = 1 << int(np.ceil(np.log2(len(x) + ir_len)))
        wet = np.fft.irfft(np.fft.rfft(x[:, ch], nfft) *
                           np.fft.rfft(ir, nfft), nfft)[:len(x)]
        wet *= 0.16 / (np.max(np.abs(wet)) + 1e-9) * np.max(np.abs(x))
        outs.append(x[:, ch] + wet)
    return np.stack(outs, axis=1)

def _master(x):
    import numpy as np
    x = _reverb(x)
    peak = np.max(np.abs(x)) + 1e-9
    x = x / peak * 0.89
    fade = int(0.05 * SR)
    x[:fade] *= np.linspace(0, 1, fade)[:, None]
    x[-fade:] *= np.linspace(1, 0, fade)[:, None]
    return (x * 32767).astype(np.int16)

def write_mp3(pcm, path):
    path.parent.mkdir(parents=True, exist_ok=True)
    subprocess.run(["ffmpeg", "-y", "-v", "error", "-f", "s16le", "-ar", str(SR),
                    "-ac", "2", "-i", "-", "-codec:a", "libmp3lame",
                    "-b:a", "192k", str(path)],
                   input=pcm.tobytes(), check=True)

def make_preview():
    import numpy as np
    by = {s.name: s for s in SONGS}
    sections = [
        ("LOADING (intro)", render_song(by["LOADING"])),
        ("MENU (tema completo)", render_song(by["MENU"])),
        ("EXPLORACAO cap.3 (trecho)", render_song(by["EXPLORE2"], max_steps=64)),
        ("TENSAO Guardiao", render_song(by["TENSION"])),
        ("CUTSCENE (trecho)", render_song(by["CUTSCENE"], max_steps=32)),
        ("FINAL (trecho)", render_song(by["ENDING"], max_steps=64)),
        ("FANFARRAS alma/chave/segredo",
         np.concatenate([render_sfx_dummy(by[n]) for n in
                         ("FAN_SOUL", "FAN_KEY", "FAN_SECRET")])),
        ("SFX passos/ataque/dano/dialogo/porta",
         np.concatenate([render_sfx(n) for n in
                         ("STEP_A", "STEP_B", "ATTACK", "GHOST_FREED",
                          "HURT", "DIALOG", "DOOR_OPEN", "CANDLE")])),
    ]
    gap = np.zeros((int(0.8 * SR), 2))
    parts = []
    for label, audio in sections:
        print(f"  preview: {label} {len(audio)/SR:.1f}s")
        parts += [audio, gap]
    write_mp3(_master(np.concatenate(parts)), PREVIEW)
    print(f"preview salvo em {PREVIEW}")

def render_sfx_dummy(song):
    return render_song(song)

if __name__ == "__main__":
    for s in SONGS:
        print(f"{s.name:12s} {s.seconds:5.1f}s  {len(s.events):4d} eventos  "
              f"step {s.step_ms}ms {'loop' if s.loop else '1x'}")
    update_firmware()
    if "--preview" in sys.argv:
        make_preview()
