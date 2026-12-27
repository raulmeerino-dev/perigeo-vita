#!/usr/bin/env python3
"""Junta los modelos en un solo archivo para el juego. Solo usa Python estándar.

Uso: convertir_modelos.py salida.pak
Si falta assets/modelos/<id>.glb se genera una forma sencilla con las medidas de la lista.
Ejes de salida: Z hacia arriba, en metros."""
import csv, json, math, struct, sys
from pathlib import Path

RAIZ = Path(__file__).resolve().parent.parent
CREMA, GRAF, METAL = (.90, .87, .80), (.17, .19, .23), (.55, .57, .60)
CORAL, TURQ, ORO = (.95, .42, .31), (.18, .65, .63), (.86, .64, .24)
VIDRIO, NEGRO, COBRE = (.09, .16, .24), (.07, .07, .08), (.62, .38, .25)


class Malla:
    def __init__(self):
        self.v, self.i, self.m = [], [], {}

    def vert(self, p, n, c, brillo=0.2):
        k = (tuple(round(x, 4) for x in p), tuple(round(x, 2) for x in n), c, brillo)
        if k not in self.m:
            self.m[k] = len(self.v)
            self.v.append((p, n, c, brillo))
        return self.m[k]

    def tri(self, a, b, c, col, n=None, brillo=0.2):
        if n is None:
            u = [b[k] - a[k] for k in range(3)]
            w = [c[k] - a[k] for k in range(3)]
            f = (u[1] * w[2] - u[2] * w[1], u[2] * w[0] - u[0] * w[2], u[0] * w[1] - u[1] * w[0])
            d = math.sqrt(sum(x * x for x in f)) or 1
            n = [tuple(x / d for x in f)] * 3
        self.i += [self.vert(p, q, col, brillo) for p, q in zip((a, b, c), n)]

    def quad(self, a, b, c, d, col, n=None, brillo=0.2):
        self.tri(a, b, c, col, n and [n[0], n[1], n[2]], brillo)
        self.tri(a, c, d, col, n and [n[0], n[2], n[3]], brillo)

    def torno(self, perfil, seg=24, cx=0, cy=0, brillo=0.35, alterna=None):
        """perfil: [(r, z, color)], de abajo arriba; color es el del tramo que empieza ahí."""
        for j in range(len(perfil) - 1):
            (r0, z0, col), (r1, z1, _) = perfil[j][:3], perfil[j + 1][:3]
            dr, dz = r1 - r0, z1 - z0
            L = math.hypot(dr, dz)
            if L < 1e-6:
                continue
            nr, nz = dz / L, -dr / L
            for s in range(seg):
                a0, a1 = 2 * math.pi * s / seg, 2 * math.pi * (s + 1) / seg
                c0, s0, c1, s1 = math.cos(a0), math.sin(a0), math.cos(a1), math.sin(a1)
                p = [(cx + r0 * c0, cy + r0 * s0, z0), (cx + r0 * c1, cy + r0 * s1, z0),
                     (cx + r1 * c1, cy + r1 * s1, z1), (cx + r1 * c0, cy + r1 * s0, z1)]
                n = [(nr * c0, nr * s0, nz), (nr * c1, nr * s1, nz), (nr * c1, nr * s1, nz), (nr * c0, nr * s0, nz)]
                k = col
                if alterna and s % alterna[0] < alterna[1]:
                    k = tuple(x * alterna[2] for x in col)
                if r0 < 1e-5:
                    self.tri(p[0], p[2], p[3], k, [n[0], n[2], n[3]], brillo)
                elif r1 < 1e-5:
                    self.tri(p[0], p[1], p[2], k, [n[0], n[1], n[2]], brillo)
                else:
                    self.quad(*p, k, n, brillo)

    def caja(self, x0, y0, z0, x1, y1, z1, col, techo=None, brillo=0.1):
        P = lambda x, y, z: (x, y, z)
        a, b, c, d = P(x0, y0, z0), P(x1, y0, z0), P(x1, y1, z0), P(x0, y1, z0)
        e, f, g, h = P(x0, y0, z1), P(x1, y0, z1), P(x1, y1, z1), P(x0, y1, z1)
        self.quad(e, f, g, h, techo or col, None, brillo)
        self.quad(d, c, b, a, col, None, brillo)
        for q in ((a, b, f, e), (b, c, g, f), (c, d, h, g), (d, a, e, h)):
            self.quad(*q, col, None, brillo)

    def barra(self, a, b, r, col, seg=6, brillo=0.3):
        d = [b[k] - a[k] for k in range(3)]
        L = math.sqrt(sum(x * x for x in d))
        d = [x / L for x in d]
        u = (0, 0, 1) if abs(d[2]) < .9 else (1, 0, 0)
        e = [d[1] * u[2] - d[2] * u[1], d[2] * u[0] - d[0] * u[2], d[0] * u[1] - d[1] * u[0]]
        l = math.sqrt(sum(x * x for x in e))
        e = [x / l for x in e]
        f = [d[1] * e[2] - d[2] * e[1], d[2] * e[0] - d[0] * e[2], d[0] * e[1] - d[1] * e[0]]
        for s in range(seg):
            q = []
            for t in (s, s + 1):
                w = 2 * math.pi * t / seg
                q.append([e[k] * math.cos(w) + f[k] * math.sin(w) for k in range(3)])
            n0, n1 = q
            P = lambda o, n: tuple(o[k] + n[k] * r for k in range(3))
            self.quad(P(a, n0), P(a, n1), P(b, n1), P(b, n0), col, [tuple(n0), tuple(n1), tuple(n1), tuple(n0)], brillo)


def girar(m, desde, ang):
    c, s = math.cos(ang), math.sin(ang)
    for k in range(desde, len(m.v)):
        (x, y, z), (a, b, d), col, br = m.v[k]
        m.v[k] = ((x * c - y * s, x * s + y * c, z), (a * c - b * s, a * s + b * c, d), col, br)
    m.m.clear()


def tobera(m, r, z0, z1, cuello, col=GRAF, seg=20):
    p = [(r * (1 - t) ** .55 + cuello * (1 - (1 - t) ** .55), z0 + (z1 - z0) * t, col) for t in (0, .15, .35, .6, .85, 1)]
    m.torno(p, seg, brillo=.6)
    m.torno([(a * .93, z, NEGRO) for a, z, _ in reversed(p)], seg, brillo=0)


def cuerpo(m, r, z0, z1, bandas=2, color=CREMA, seg=24, franja=TURQ):
    h, b = z1 - z0, min(.05, (z1 - z0) * .1)
    p = [(0, z0, METAL), (r * .94, z0, METAL), (r, z0 + b, METAL), (r, z0 + 2.4 * b, color)]
    for k in range(1, bandas + 1):
        z = z0 + h * k / (bandas + 1)
        p += [(r, z - .03, color), (r * .985, z - .02, GRAF), (r * .985, z + .02, GRAF), (r, z + .03, color)]
    p += [(r, z1 - 5 * b, franja), (r, z1 - 2.4 * b, METAL), (r, z1 - b, METAL), (r * .94, z1, METAL), (0, z1, METAL)]
    m.torno(p, seg, alterna=(6, 3, .95))


def sencillo(f):
    m, i, h = Malla(), f["id"], float(f["alto"] or 0)
    rb, rt = float(f["diametro_base"] or 0) / 2, float(f["diametro_techo"] or 0) / 2
    if i.startswith("tanque"):
        cuerpo(m, rb, 0, h, max(1, round(h / 1.6)))
    elif i == "adaptador":
        m.torno([(0, 0, METAL), (rb * .96, 0, METAL), (rb, .06, METAL), (rb, .16, CREMA), (rt + .1, h - .3, TURQ), (rt, h - .08, METAL), (rt, h, METAL), (0, h, METAL)], alterna=(6, 3, .94))
    elif i in ("cap_gorrion", "cap_albatros"):
        m.torno([(0, 0, GRAF), (rb * .95, 0, GRAF), (rb, .05, METAL), (rb, .12, CREMA), (rb * .90, h * .28, CORAL), (rb * .87, h * .36, CREMA), (rt + .04, h * .9, METAL), (rt, h * .95, METAL), (rt * .9, h, METAL), (0, h, METAL)], alterna=(8, 4, .95))
        for a in ((-.45, 0, .45) if rb > 1 else (-.35, .35)):
            d, z0, z1 = len(m.v), h * .48, h * .74
            R = lambda z: rb * .87 + (rt + .04 - rb * .87) * (z - h * .36) / (h * .54)
            w = rb * .16
            m.quad((R(z0) + .015, -w, z0), (R(z0) + .015, w, z0), (R(z1) + .015, w * .8, z1), (R(z1) + .015, -w * .8, z1), VIDRIO, None, .9)
            girar(m, d, a)
        d = len(m.v); m.caja(-.02, -rb * .3, h * .25, rb * .82, rb * .3, h * .62, GRAF); girar(m, d, math.pi)
    elif i == "cab_garza":
        m.torno([(0, 0, ORO), (rb, 0, ORO), (.78, .12, ORO), (.8, .5, CREMA), (.78, .95, CREMA), (rt, 1.22, METAL), (rt, h, METAL), (0, h, METAL)], 8, alterna=(2, 1, .93))
        m.quad((.77, -.3, .55), (.77, .3, .55), (.74, .26, .92), (.74, -.26, .92), VIDRIO, None, .9)
    elif i == "sonda_mirlo":
        m.torno([(0, 0, METAL), (rb, 0, METAL), (rb, .05, ORO), (rb * .96, .1, ORO), (rb * .96, .26, METAL), (rb, .31, METAL), (rb, h, METAL), (0, h, METAL)], 16, alterna=(4, 2, .8), brillo=.8)
    elif i == "para_punta":
        m.torno([(0, 0, METAL), (rb, 0, METAL), (rb, .06, CORAL), (rb * .9, .24, CREMA), (rt, .4, CORAL), (rt * .5, h, CORAL), (0, h, CORAL)], 20)
    elif i == "nariz_s":
        m.torno([(0, 0, METAL), (rb, 0, METAL), (rb, .08, CREMA)] + [(rb * (1 - t ** 1.8), .08 + (h - .1) * t, CREMA if t < .7 else CORAL) for t in (.25, .5, .7, .88)] + [(.05, h, CORAL), (0, h, CORAL)])
    elif i.startswith("solido"):
        tobera(m, .42, 0, .5, .2)
        cuerpo(m, rb, .42, h, max(1, round(h / 1.8)), CORAL if "petardo" in i else CREMA, franja=GRAF)
    elif i.startswith("motor"):
        prop = {"motor_yunque": .5, "motor_chispa": .58, "motor_colibri": .34, "motor_atomo": .46, "motor_titan": .8, "motor_cometa": 1.05}[i]
        zt = h * (.72 if h > .8 else .6)
        if i == "motor_titan":
            for k in range(3):
                d = len(m.v); tobera(m, .55, 0, zt * .9, .2); 
                for j in range(d, len(m.v)):
                    (x, y, z), n, c, b = m.v[j]; m.v[j] = ((x + .62, y, z), n, c, b)
                m.m.clear(); girar(m, d, 2 * math.pi * k / 3)
        else:
            tobera(m, prop, 0, zt, prop * .3, COBRE if i in ("motor_chispa", "motor_cometa") else GRAF)
        if i == "motor_atomo":
            m.torno([(.3, zt - .3, METAL), (.42, zt - .1, METAL), (.42, h - .5, ORO), (.36, h - .35, METAL)])
        else:
            m.torno([(prop * .3, zt - .05, METAL), (prop * .5, zt + .02, METAL), (rb * .55, h - .16, METAL)], 16, brillo=.7)
            for k in range(4):
                w = k * math.pi / 2 + .4
                m.barra((prop * .55 * math.cos(w), prop * .55 * math.sin(w), zt * .75), (rb * .62 * math.cos(w), rb * .62 * math.sin(w), h - .1), .035, COBRE)
        m.torno([(0, h - .14, GRAF), (rb * .92, h - .14, GRAF), (rb, h - .1, METAL), (rb, h, METAL), (0, h, METAL)])
    elif i.startswith("sep"):
        m.torno([(0, 0, METAL), (rb, 0, METAL), (rb, h * .25, CORAL), (rb, h * .75, METAL), (rb, h, METAL), (0, h, METAL)], alterna=(4, 2, .35))
    elif i.startswith("escudo"):
        m.torno([(0, 0, NEGRO), (rb * .5, h * .08, NEGRO), (rb * .88, h * .3, GRAF), (rb, h * .7, METAL), (rb, h, METAL), (0, h, METAL)], brillo=.05)
    elif i == "lab_semillas":
        cuerpo(m, rb, 0, h, 1, CREMA)
        for k in range(4):
            d = len(m.v); m.caja(rb - .06, -.2, .2, rb + .03, .2, .6, (.30, .62, .30)); girar(m, d, k * math.pi / 2)
    elif i.startswith("aleta"):
        w, q = (.6, .62) if "mando" in i else (.55, .5)
        for s in (-1, 1):
            y = .025 * s; P = [(0, y, -q), (w, y, -q - .05), (w, y, -q + .4), (0, y, q)]
            if s < 0: m.quad(*P, CREMA)
            else: m.quad(*reversed(P), CREMA)
        m.quad((w, -.025, -q - .05), (w, .025, -q - .05), (w, .025, -q + .4), (w, -.025, -q + .4), CORAL)
        m.quad((w, -.025, -q + .4), (w, .025, -q + .4), (0, .025, q), (0, -.025, q), CORAL)
        m.quad((0, -.025, -q), (0, .025, -q), (w, .025, -q - .05), (w, -.025, -q - .05), GRAF)
    elif i.startswith("lat_"):
        r = .31 if "petardo" in i else .625
        cx = r + .06
        z = -h / 2
        d = len(m.v); tobera(m, r * .75, z, z + r, r * .3); 
        c = CORAL if "petardo" in i else CREMA
        m.torno([(0, z + r * .8, GRAF), (r * .95, z + r * .8, METAL), (r, z + r, c), (r, z + h * .3, GRAF), (r, z + h * .33, c), (r, z + h * .62, GRAF), (r, z + h * .65, c), (r, -z - r * 1.7, TURQ), (r * .75, -z - r * .8, TURQ), (r * .35, -z - r * .2, TURQ), (0, -z, TURQ)], 18, alterna=(6, 3, .95))
        for k in range(d, len(m.v)):
            (x, y, zz), n, co, b = m.v[k]; m.v[k] = ((x + cx, y, zz), n, co, b)
        m.m.clear()
        for zz in (-h * .25, h * .22): m.caja(0, -.08, zz - .1, .1, .08, zz + .1, METAL)
    elif i == "pata_plegada":
        m.caja(0, -.09, -.6, .13, .09, .6, GRAF); m.barra((.17, 0, -.55), (.17, 0, .5), .05, METAL); m.caja(.08, -.14, -.6, .26, .14, -.52, CORAL)
    elif i == "pata_abierta":
        m.caja(0, -.09, -.2, .13, .09, .6, GRAF); m.barra((.08, 0, .45), (.92, 0, -1.08), .05, METAL); m.barra((.08, 0, -.15), (.62, 0, -.55), .035, METAL)
        m.torno([(0, -1.15, CORAL), (.17, -1.15, CORAL), (.17, -1.09, METAL), (0, -1.06, METAL)], 10, .95)
    elif i == "para_lateral":
        m.caja(0, -.12, -.25, .24, .12, .25, CREMA, CORAL); m.caja(.2, -.1, -.2, .26, .1, .2, CORAL)
    elif i == "solar_plegado":
        m.caja(0, -.2, -.3, .1, .2, .3, GRAF); m.caja(.1, -.17, -.27, .12, .17, .27, (.12, .2, .42), None, .8)
    elif i == "solar_abierto":
        m.caja(0, -.06, -.06, .25, .06, .06, METAL)
        for k in range(4): m.caja(.27 + k * .55, -.33, -.015, .79 + k * .55, .33, .015, (.12, .2, .45), None, .9)
        m.barra((.2, 0, 0), (2.45, 0, 0), .03, METAL)
    elif i == "bateria":
        m.caja(0, -.12, -.15, .13, .12, .15, GRAF); m.caja(.12, -.08, -.1, .145, .08, -.02, TURQ); m.caja(.12, -.08, .02, .145, .08, .1, TURQ)
    elif i == "antena":
        m.barra((0, 0, -.35), (.2, 0, 0), .03, METAL); m.barra((.2, 0, 0), (.42, 0, .22), .02, METAL)
        m.torno([(.04, .0, CREMA), (.2, .08, CREMA), (.3, .2, CREMA)], 14, .25); m.torno([(.29, .2, METAL), (.19, .09, METAL), (0, .02, METAL)], 14, .25); m.barra((.25, 0, .02), (.25, 0, .4), .012, CORAL)
    elif i == "termometro":
        m.barra((.07, 0, -.15), (.07, 0, .15), .035, METAL); m.barra((.07, 0, -.15), (.07, 0, -.05), .045, CORAL); m.caja(0, -.03, -.05, .06, .03, .05, GRAF)
    elif i == "barometro":
        m.caja(0, -.08, -.15, .1, .08, .15, TURQ); m.torno([(.05, .1, METAL), (.05, .15, METAL), (0, .15, METAL)], 10, .05)
    elif i == "magnetometro":
        m.barra((0, 0, -.45), (.12, 0, .3), .025, METAL); m.caja(.05, -.06, .3, .2, .06, .5, ORO); m.barra((0, 0, -.5), (.1, 0, -.45), .05, GRAF)
    elif i == "sismometro":
        m.caja(0, -.13, -.2, .22, .13, .12, ORO, GRAF); m.torno([(.09, .12, METAL), (.06, .2, METAL), (0, .2, METAL)], 10, .11)
    elif i == "para_abierto":
        N = 16
        for s in range(N):
            a0, a1 = 2 * math.pi * s / N, 2 * math.pi * (s + 1) / N; col = CORAL if s % 2 else CREMA
            pr = [(4.2, 7.6), (4.0, 8.6), (3.0, 9.7), (1.5, 10.3), (.3, 10.45)]
            for (r0, z0), (r1, z1) in zip(pr, pr[1:]):
                q = [(r * math.cos(a), r * math.sin(a), z) for r, z, a in ((r0, z0, a0), (r0, z0, a1), (r1, z1, a1), (r1, z1, a0))]
                m.quad(*q, col); m.quad(*[(x * .99, y * .99, z - .03) for x, y, z in reversed(q)], tuple(x * .55 for x in col))
            m.barra((0, 0, 0), (4.18 * math.cos(a0), 4.18 * math.sin(a0), 7.6), .02, GRAF, 3)
    elif i == "plataforma":
        HO, HO2 = (.50, .49, .47), (.38, .38, .38)
        m.caja(-14, -14, -3, 14, 14, .4, HO, HO2); m.torno([(3.4, .4, METAL), (3.4, 1.2, METAL), (2.2, 1.2, NEGRO), (0, 1.15, NEGRO)], 24)
        for k in range(4):
            d = len(m.v); m.caja(-.35, 8, .4, .35, 13.6, .46, CORAL); girar(m, d, k * math.pi / 2)
        for x, y in ((-7, -1.3), (-7, 1.3), (-9.6, -1.3), (-9.6, 1.3)): m.barra((x, y, .4), (x, y, 31), .14, CORAL, 5)
        for k in range(10):
            z = .4 + k * 3.06
            for a, b in (((-7, -1.3), (-7, 1.3)), ((-7, 1.3), (-9.6, 1.3)), ((-9.6, 1.3), (-9.6, -1.3)), ((-9.6, -1.3), (-7, -1.3))):
                m.barra((*a, z + 3.06), (*b, z + 3.06), .07, METAL, 4); m.barra((*a, z), (*b, z + 3.06), .05, METAL, 3)
        m.caja(-7, -.5, 12, -2.6, .5, 12.3, METAL); m.caja(-7, -.5, 4.6, -2.0, .5, 4.9, METAL); m.barra((-8.3, 0, 31), (-8.3, 0, 38), .08, METAL, 4)
        for a in (.8, 2.3, 4.0, 5.5):
            x, y = 12.5 * math.cos(a), 12.5 * math.sin(a); m.barra((x, y, .4), (x, y, 9), .12, METAL, 5); m.caja(x - .6, y - .3, 9, x + .6, y + .3, 9.7, CREMA)
    elif i == "hangar":
        m.caja(-22, -28, -3, 22, 28, 34, (.80, .78, .72), (.45, .47, .50)); m.caja(21.9, -11, 0, 22.3, 11, 30, (.27, .33, .38))
        for k in range(6): m.caja(22.2, -11, 4.5 + k * 4.6, 22.5, 11, 4.9 + k * 4.6, METAL)
        for y in (-20, 20): m.caja(21.9, y - 3, 6, 22.4, y + 3, 28, CORAL if y < 0 else TURQ)
        m.caja(-14, -20, 34, 6, 20, 38, (.70, .69, .66), GRAF); m.caja(-34, -16, -3, -22, 16, 11, (.72, .70, .66), (.42, .43, .45))
        for k in range(6): m.caja(-34.15, -14 + k * 4.8, 4, -33.9, -11 + k * 4.8, 8, VIDRIO, None, .8)
    elif i == "centro_investigacion":
        m.caja(-16, -10, -3, 6, 10, 9, CREMA, GRAF); m.caja(6, -6, -3, 18, 6, 5, (.75, .73, .68), GRAF)
        m.torno([(7, 9, TURQ), (7, 10, CREMA)] + [(7 * math.cos(t), 10 + 7 * math.sin(t), VIDRIO if k % 2 else CREMA) for k, t in enumerate((.3, .6, .9, 1.2, 1.5))] + [(0, 17, CREMA)], 20, -5)
        for k in range(5): m.caja(-14.5 + k * 4, -10.15, 3, -11.8 + k * 4, 10.15, 6.5, VIDRIO, None, .8)
    elif i == "seguimiento":
        m.caja(-8, -14, -3, 8, -4, 6, CREMA, GRAF); m.caja(-6.5, -14.15, 2, 6.5, -13.9, 4.6, VIDRIO, None, .8)
        m.torno([(3, -3, CREMA), (2.2, 7, CREMA), (2.6, 9, METAL), (0, 9.5, METAL)], 16, 0, 8)
        d = len(m.v); pr = [(1.2 + k * 1.35, .035 * (1.2 + k * 1.35) ** 2) for k in range(8)]
        m.torno([(.0, 0, CREMA)] + [(r, z, CREMA) for r, z in pr], 24); m.torno([(r * .99, z + .12, (.8, .8, .78)) for r, z in reversed(pr)] + [(0, .1, METAL)], 24); m.barra((0, 0, 0), (0, 0, 7), .15, CORAL)
        for k in range(d, len(m.v)):
            (x, y, z), (a, b, c), co, br = m.v[k]; q = .75; s, t = math.sin(q), math.cos(q)
            m.v[k] = ((x * t + z * s, y + 8, -x * s + z * t + 11), (a * t + c * s, b, -a * s + c * t), co, br)
    elif i == "control":
        m.caja(-14, -9, -3, 14, 9, 7, (.78, .76, .71), GRAF); m.caja(-9, -5, 7, 9, 5, 12, CREMA, GRAF); m.caja(-8.5, -5.15, 8.4, 8.5, 5.15, 10.8, VIDRIO, None, .8)
        m.caja(-13, -9.15, 1.5, 13, 9.15, 4.5, VIDRIO, None, .8); m.barra((7, 0, 12), (7, 0, 24), .2, CORAL); m.barra((5.5, 0, 20), (8.5, 0, 20), .1, METAL)
    elif i.startswith("arbol"):
        v = (.16, .33, .16) if i.endswith("1") else (.24, .40, .17)
        m.barra((0, 0, -.5), (0, 0, 2.4), .22, (.33, .23, .16), 5)
        if i.endswith("1"): m.torno([(0, 1.3, v), (2.1, 1.7, v), (1.0, 4, v), (1.6, 4.0, v), (.7, 6, v), (1.1, 6, v), (0, 8.8, v)], 7, brillo=0)
        else: m.torno([(0, 1.8, v), (1.7, 2.6, v), (2.4, 4.2, v), (1.8, 5.8, v), (0, 6.7, v)], 7, brillo=0)
    elif i == "roca":
        m.torno([(0, -.3, (.5, .48, .45)), (.95, -.1, (.5, .48, .45)), (.75, .45, (.55, .53, .5)), (0, .75, (.5, .5, .5))], 6, brillo=0)
    elif i == "piloto":
        m.torno([(0, 0, GRAF), (.17, 0, GRAF), (.2, .08, CORAL), (.27, .22, CREMA), (.26, .4, CREMA), (.17, .52, METAL), (.2, .54, CREMA), (.25, .66, CREMA), (.2, .8, CREMA), (0, .87, CREMA)], 16)
        m.quad((.235, -.13, .58), (.235, .13, .58), (.215, .12, .76), (.215, -.12, .76), VIDRIO, None, .9); m.tri((.25, -.04, .67), (.25, .04, .67), (.35, 0, .64), ORO); m.caja(-.32, -.13, .18, -.2, .13, .5, TURQ)
        for s in (-1, 1): m.barra((0, .25 * s, .42), (.05, .36 * s, .2), .06, CREMA)
    else:
        m.caja(-.5, -.5, 0, .5, .5, h or 1, CORAL)
    return m.v, m.i


def leer_glb(ruta):
    d = ruta.read_bytes()
    n = struct.unpack_from("<I", d, 12)[0]
    g = json.loads(d[20:20 + n])
    b = d[28 + n:]
    T = {5120: ("b", 1, 127), 5121: ("B", 1, 255), 5122: ("h", 2, 32767), 5123: ("H", 2, 65535), 5125: ("I", 4, 1), 5126: ("f", 4, 1)}
    N = {"SCALAR": 1, "VEC2": 2, "VEC3": 3, "VEC4": 4}

    def acc(k):
        a = g["accessors"][k]; v = g["bufferViews"][a["bufferView"]]; t, tam, mx = T[a["componentType"]]; c = N[a["type"]]
        o = v.get("byteOffset", 0) + a.get("byteOffset", 0); paso = v.get("byteStride", c * tam)
        r = [struct.unpack_from("<%d%s" % (c, t), b, o + i * paso) for i in range(a["count"])]
        return [tuple(x / mx for x in q) for q in r] if a.get("normalized") else r
    nodo = next(x for x in g["nodes"] if "mesh" in x)
    V, I = [], []
    srgb = lambda x: 12.92 * x if x < .0031308 else 1.055 * min(1, x) ** (1 / 2.4) - .055
    for p in g["meshes"][nodo["mesh"]]["primitives"]:
        a = p["attributes"]; P = acc(a["POSITION"]); Nn = acc(a["NORMAL"]); C = acc(a["COLOR_0"]) if "COLOR_0" in a else [(.6, .6, .6)] * len(P)
        base = len(V); br = .25
        if "material" in p: br = 1 - g["materials"][p["material"]].get("pbrMetallicRoughness", {}).get("roughnessFactor", .75)
        for q, n, c in zip(P, Nn, C): V.append(((q[0], -q[2], q[1]), (n[0], -n[2], n[1]), tuple(srgb(x) for x in c[:3]), br))
        idx = [x[0] for x in acc(p["indices"])] if "indices" in p else range(len(P)); I += [base + x for x in idx]
    return V, I


def main():
    sal = Path(sys.argv[1]); out = []; hechos = 0
    with open(RAIZ / "assets/lista.csv", encoding="utf-8", newline="") as h:
        for f in csv.DictReader(h):
            r = RAIZ / "assets/modelos" / (f["id"] + ".glb")
            if r.exists(): v, i = leer_glb(r); hechos += 1
            else: v, i = sencillo(f)
            if len(v) > 65535: sys.exit(f["id"] + ": demasiados vértices")
            d = struct.pack("<24sII", f["id"].encode(), len(v), len(i))
            u8 = lambda x: max(0, min(255, round(x * 255)))
            for p, n, c, b in v: d += struct.pack("<3f3bB4B", *p, *(max(-127, min(127, round(x * 127))) for x in n), u8(b), *(u8(x) for x in c), 255)
            out.append(d + struct.pack("<%dH" % len(i), *i) + (b"\0\0" if len(i) % 2 else b""))
    sal.parent.mkdir(parents=True, exist_ok=True)
    sal.write_bytes(struct.pack("<4sI", b"PGM1", len(out)) + b"".join(out))
    print(f"{len(out)} modelos, {hechos} de Blender y {len(out) - hechos} provisionales, {sal.stat().st_size // 1024} KB")


if __name__ == "__main__":
    main()
