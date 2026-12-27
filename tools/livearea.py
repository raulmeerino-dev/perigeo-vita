#!/usr/bin/env python3
"""Dibuja sce_sys/ con el motor de pruebas del PC. Necesita Pillow y gcc.
Uso: livearea.py titulos.ttf   (Chakra Petch Bold)
La consola rechaza las imágenes que no sean PNG de paleta de 8 bits: aquí se guardan así y se comprueba."""
import glob, os, struct, subprocess, sys
from PIL import Image, ImageDraw, ImageFont
os.chdir(os.path.join(os.path.dirname(os.path.abspath(__file__)), ".."))
TITULO = ("SPACE", "EMPEROR"); D = "build/arte"; C = "sce_sys/livearea/contents"
CREMA, CORAL = (244, 235, 224), (242, 107, 78)
os.makedirs(D, exist_ok=True); os.makedirs(C, exist_ok=True); os.makedirs("build/data", exist_ok=True)
subprocess.run([sys.executable, "tools/convertir_modelos.py", "build/data/modelos.pak"], check=True, stdout=subprocess.DEVNULL)
fuentes = [f for f in sorted(glob.glob("src/*.c")) if "plat_vita" not in f]
subprocess.run(["gcc", "-DHOST_ESCALA=4", "-O2", "-Ithird_party", "-Isrc", "-o", D + "/arte", "host/arte.c", "host/plat_host.c", "host/provisional.c", *fuentes, "-lm"], check=True)
subprocess.run([D + "/arte", D], check=True)

def letra(t): return ImageFont.truetype(sys.argv[1], t)
def corta(n, w, h, cx=.5, cy=.5, zoom=1):
    im = Image.open(f"{D}/{n}.png").convert("RGB"); W, H = im.size; e = min(W / w, H / h) / zoom; x = min(max(W * cx - w * e / 2, 0), W - w * e); y = min(max(H * cy - h * e / 2, 0), H - h * e)
    return im.resize((w, h), Image.LANCZOS, (x, y, x + w * e, y + h * e))
def rotulo(im, x, y, t, dos):
    f = letra(t); d = ImageDraw.Draw(im, "RGBA"); p = [(x, y, TITULO[0], CREMA)]
    p.append((x, y + t * .92, TITULO[1], CORAL) if dos else (x + d.textlength(TITULO[0] + " ", font=f), y, TITULO[1], CORAL))
    for a, b, s, c in p: d.text((a + 2, b + 2), s, font=f, fill=(8, 12, 20, 170)); d.text((a, b), s, font=f, fill=c)
def guarda(im, r):
    im.quantize(256, dither=Image.Dither.FLOYDSTEINBERG).save(r, bits=8, optimize=True)
    c = open(r, "rb").read(33); w, h, b, tipo, _, _, ent = struct.unpack(">IIBBBBB", c[16:29])
    if (w, h) != im.size or b != 8 or tipo != 3 or ent: sys.exit(f"{r}: formato no válido {w}x{h} {b} bits tipo {tipo}")
    print(f"{r}: {w}x{h}, paleta de 8 bits, {os.path.getsize(r)} bytes")

guarda(corta("icono", 128, 128, .5, .5, 1.1), "sce_sys/icon0.png")
im = corta("portada", 960, 544); rotulo(im, 44, 22, 80, True); guarda(im, "sce_sys/pic0.png")
im = corta("fondo", 840, 500, 0); rotulo(im, 36, 22, 58, False); guarda(im, C + "/bg.png")
im = corta("planeta", 280, 158, .5, .5); d = ImageDraw.Draw(im, "RGBA"); f = letra(30); d.rectangle((0, 112, 280, 158), fill=(14, 20, 34, 190)); d.rectangle((0, 112, 280, 114), fill=CORAL)
d.rectangle((0, 0, 279, 157), outline=CORAL, width=2); d.text((140, 135), "DESPEGAR", font=f, fill=CREMA, anchor="mm"); guarda(im, C + "/startup.png")
