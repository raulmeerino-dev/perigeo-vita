#!/usr/bin/env python3
"""Genera data/fuente.png y data/fuente.bin. Necesita Pillow. Uso: fuentes.py texto.ttf titulos.ttf"""
import struct, sys
from PIL import Image, ImageDraw, ImageFont
CAR = [chr(c) for c in range(32, 127)] + list("ÁÉÍÓÚÜÑáéíóúüñ¡¿·°×²³→←↑↓–…%ºª△○□✕")
W, H = 1024, 512
im = Image.new("L", (W, H)); d = ImageDraw.Draw(im); x = y = 1; fila = 0; out = b""
TAM = [(sys.argv[1], 17), (sys.argv[1], 22), (sys.argv[2], 27), (sys.argv[2], 60)]
for r, t in TAM:
    f = ImageFont.truetype(r, t); a, b = f.getmetrics(); g = []
    for c in CAR:
        if t > 40 and not (c.isupper() or c in " "): continue
        l, u, q, v = d.textbbox((0, 0), c, font=f); w, h = max(0, q - l), max(0, v - u)
        if x + w + 2 > W: x, y, fila = 1, y + fila + 2, 0
        if y + h + 1 > H: sys.exit("no cabe")
        if w: d.text((x - l, y - u), c, font=f, fill=255)
        g.append(struct.pack("<HHHHHhhf", ord(c), x, y, w, h, l, u, f.getlength(c))); x += w + 2; fila = max(fila, h)
    out += struct.pack("<IHH", len(g), a + b, a) + b"".join(g)
im.save("data/fuente.png", optimize=True); open("data/fuente.bin", "wb").write(out); print("ocupado hasta", y + fila)
