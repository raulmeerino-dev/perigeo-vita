#!/usr/bin/env python3
"""Comprueba los .glb de assets/modelos contra assets/lista.csv. Solo usa Python estándar."""
import csv, json, math, struct, sys
from pathlib import Path

RAIZ = Path(__file__).resolve().parent.parent
TOL = 0.03  # metros


def leer_glb(ruta):
    d = ruta.read_bytes()
    if len(d) < 20 or d[:4] != b"glTF":
        raise ValueError("no es un .glb válido")
    n, tipo = struct.unpack_from("<I4s", d, 12)
    if tipo != b"JSON":
        raise ValueError("el primer bloque no es JSON")
    return json.loads(d[20:20 + n])


def revisar(ruta, f):
    g = leer_glb(ruta)
    err = []
    mallas = g.get("meshes", [])
    nodos = [n for n in g.get("nodes", []) if "mesh" in n]
    if len(nodos) != 1 or len(mallas) != 1:
        return [f"debe haber un solo objeto con malla (hay {len(nodos)})"], 0
    n = nodos[0]
    t = n.get("translation", [0, 0, 0])
    r = n.get("rotation", [0, 0, 0, 1])
    e = n.get("scale", [1, 1, 1])
    if "matrix" in n or max(map(abs, t)) > 1e-3 or max(map(abs, r[:3])) > 1e-3 \
            or max(abs(x - 1) for x in e) > 1e-3:
        err.append("aplica posición, rotación y escala antes de exportar")
    if g.get("images") or g.get("textures"):
        err.append("lleva texturas; el color va por vértice")
    lo, hi, verts = [math.inf] * 3, [-math.inf] * 3, 0
    for p in mallas[0]["primitives"]:
        a = p["attributes"]
        if p.get("mode", 4) != 4:
            err.append("la malla no está hecha de triángulos")
        for clave, texto in (("NORMAL", "normales"), ("COLOR_0", "color por vértice")):
            if clave not in a:
                err.append(f"faltan datos: {texto}")
        ac = g["accessors"][a["POSITION"]]
        verts += ac["count"]
        lo = [min(x, y) for x, y in zip(lo, ac["min"])]
        hi = [max(x, y) for x, y in zip(hi, ac["max"])]
    if verts > int(f["max_vertices"]):
        err.append(f"{verts} vértices; el máximo es {f['max_vertices']}")
    # En glTF el alto es Y; X se conserva y la Z de Blender pasa a ser Y.
    alto = hi[1] - lo[1]
    if f["alto"] and abs(alto - float(f["alto"])) > TOL:
        err.append(f"mide {alto:.2f} m de alto; debe medir {float(f['alto']):.2f}")
    if f["tipo"] in ("pila", "entorno") and f["id"] != "para_abierto" and abs(lo[1]) > TOL:
        # Los edificios pueden tener cimientos bajo el suelo.
        if f["tipo"] == "pila" or lo[1] > TOL:
            err.append(f"la base está a {lo[1]:.2f} m; debe estar a 0")
    if f["tipo"] == "pila" and max(abs(hi[i] + lo[i]) / 2 for i in (0, 2)) > 0.15:
        err.append("no está centrada en el eje")
    if f["tipo"] == "lateral":
        if hi[0] <= abs(lo[0]):
            err.append("debe salir hacia +X desde el punto de anclaje")
        if f["alto"] and abs(hi[1] + lo[1]) / 2 > 0.15:
            err.append("el largo (Z) debe estar centrado en el origen")
    return sorted(set(err)), verts


def main():
    with open(RAIZ / "assets/lista.csv", encoding="utf-8", newline="") as h:
        lista = {f["id"]: f for f in csv.DictReader(h)}
    carpeta = RAIZ / "assets/modelos"
    pedidos = sys.argv[1:]
    rutas = [carpeta / f"{i}.glb" for i in pedidos] or sorted(carpeta.glob("*.glb"))
    fallos = 0
    for r in rutas:
        if r.stem not in lista:
            err, v = ["no está en assets/lista.csv"], 0
        elif not r.exists():
            err, v = ["no existe el archivo"], 0
        else:
            try:
                err, v = revisar(r, lista[r.stem])
            except (ValueError, KeyError, IndexError, struct.error) as ex:
                err, v = [f"no se puede leer: {ex!r}"], 0
        fallos += bool(err)
        print(f"{'MAL' if err else 'OK '} {r.stem}" + (f" ({v} vértices)" if v else ""))
        for x in err:
            print("      -", x)
    hechos = sum((carpeta / f"{i}.glb").exists() for i in lista)
    print(f"\nEntregados {hechos} de {len(lista)}. Con errores: {fallos}.")
    return 1 if fallos else 0


if __name__ == "__main__":
    sys.exit(main())
