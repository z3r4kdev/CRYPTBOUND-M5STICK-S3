#!/usr/bin/env python3
"""Imita o preprocessador do Arduino: insere o prototipo de cada funcao
antes da primeira funcao do .ino e compila so a sintaxe (com os stubs de
tests/). Pega em segundos o erro "'X' does not name a type" que o
compile do CI so mostraria depois de baixar o core do ESP32."""
import os, re, subprocess, sys, tempfile

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
INO = os.path.join(ROOT, "cryptbound", "cryptbound.ino")
FUNC = re.compile(r"^(static\s+[^=;{}()]*?\b\w+)\s*\(([^)]*)\)\s*\{")

def main():
    src = open(INO, encoding="utf-8").read().split("\n")
    protos, first = [], None
    for i, line in enumerate(src):
        m = FUNC.match(line)
        if not m:
            continue
        if first is None:
            first = i
        args = re.sub(r"\s*=\s*[^,]+", "", m.group(2))  # sem valores padrao
        protos.append(f"{m.group(1)}({args});")
    if first is None:
        sys.exit("nenhuma funcao encontrada")
    with tempfile.TemporaryDirectory() as d:
        ino = os.path.join(d, "cryptbound.ino")
        with open(ino, "w", encoding="utf-8") as f:
            f.write("\n".join(src[:first] + protos + src[first:]))
        test = open(os.path.join(ROOT, "tests", "test_logic.cpp"), encoding="utf-8").read()
        test = test.replace('"../cryptbound/cryptbound.ino"', '"%s"' % ino)
        cpp = os.path.join(d, "t.cpp")
        open(cpp, "w", encoding="utf-8").write(test)
        r = subprocess.run(["g++", "-std=c++17", "-fsyntax-only",
                            "-I", os.path.join(ROOT, "tests", "stubs"), cpp],
                           capture_output=True, text=True)
    errs = [l for l in r.stderr.splitlines() if "error" in l]
    if r.returncode != 0:
        print("\n".join(errs[:20]))
        sys.exit("prototipos do Arduino quebram a compilacao (linha %d e a 1a funcao): "
                 "declare antes dela os tipos usados nas assinaturas" % (first + 1))
    print("ok: %d prototipos antes da linha %d" % (len(protos), first + 1))

if __name__ == "__main__":
    main()
