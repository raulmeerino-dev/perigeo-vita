#!/usr/bin/env python3
"""Revisa un .vpk antes de instalarlo: contenido justo, imágenes que acepta la consola y datos de param.sfo.
Uso: comprobar_vpk.py build/vita/space_emperor.vpk"""
import struct, sys, zipfile, xml.dom.minidom
IMAGENES = {"sce_sys/icon0.png": (128, 128), "sce_sys/pic0.png": (960, 544), "sce_sys/livearea/contents/bg.png": (840, 500), "sce_sys/livearea/contents/startup.png": (280, 158)}
DATOS = ["data/modelos.pak", "data/fuente.bin", "data/fuente.png"] + [f"data/p_{i}.jpg" for i in range(7)]
OBLIGA = {"eboot.bin", "sce_sys/param.sfo", "sce_sys/livearea/contents/template.xml", *IMAGENES, *DATOS}
mal = []
def comprueba(ok, s): print("bien " if ok else "MAL  ", s); ok or mal.append(s)
z = zipfile.ZipFile(sys.argv[1]); n = set(z.namelist())
comprueba(z.testzip() is None, "integridad del zip")
comprueba(not OBLIGA - n, f"falta: {sorted(OBLIGA - n) or 'nada'}"); comprueba(not n - OBLIGA, f"sobra: {sorted(n - OBLIGA) or 'nada'}")
for r, t in IMAGENES.items():
    if r not in n: continue
    c = z.read(r); w, h, b, tipo, _, _, ent = struct.unpack(">IIBBBBB", c[16:29])
    comprueba(c[:8] == b"\x89PNG\r\n\x1a\n" and (w, h) == t and b == 8 and tipo == 3 and not ent and len(c) < 420 * 1024, f"{r}: {w}x{h}, {b} bits, tipo {tipo}, {len(c)} bytes")
xml.dom.minidom.parseString(z.read("sce_sys/livearea/contents/template.xml"))
s = z.read("sce_sys/param.sfo"); _, _, ck, cd, k = struct.unpack("<4sIIII", s[:20]); v = {}
for i in range(k):
    a, f, l, _, o = struct.unpack("<HHIII", s[20 + i * 16:36 + i * 16]); q = s[ck + a:s.index(b"\0", ck + a)].decode(); d = s[cd + o:cd + o + l]; v[q] = d.rstrip(b"\0").decode() if f == 0x204 else struct.unpack("<I", d)[0]
comprueba(v.get("TITLE_ID") == "PRGO00001" and v.get("CATEGORY") == "gd", f"{v.get('TITLE')!r}, {v.get('TITLE_ID')}, versión {v.get('APP_VER')}")
comprueba(z.read("eboot.bin")[:4] == b"SCE\0", "eboot.bin es un SELF"); print(f"{sum(i.compress_size for i in z.infolist()) / 1e6:.1f} MB"); sys.exit(bool(mal))
