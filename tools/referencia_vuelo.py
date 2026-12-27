"""Casos de control de vuelo para PERIGEO. Unidades SI, sin dependencias.

python3 tools/referencia_vuelo.py
python3 tools/referencia_vuelo.py --json
python3 tools/referencia_vuelo.py --comparar salida_motor.json

Referencias independientes. No enlaza el motor. La comparación espera un objeto
JSON con los mismos nombres y valores numéricos que la salida de --json.
"""
import argparse
import json
import math
from pathlib import Path

R = 400_000.0
MU = 9.81 * R**2
G0 = 9.80665


def escalar(v, k):
    return tuple(x*k for x in v)


def sumar(u, v):
    return tuple(x+y for x, y in zip(u, v))


def acelerar(p):
    return escalar(p, -MU/math.hypot(*p)**3)


def paso(p, v, dt):
    """Velocity Verlet para verificar el caso sin atmósfera ni empuje."""
    medio = sumar(v, escalar(acelerar(p), dt/2))
    p = sumar(p, escalar(medio, dt))
    return p, sumar(medio, escalar(acelerar(p), dt/2))


def apsides(p, v):
    r = math.hypot(*p)
    a = 1/(2/r-math.hypot(*v)**2/MU)
    vr = sum(x*y for x,y in zip(p,v))/r
    e = math.hypot(1-r/a, vr*r/math.sqrt(MU*a))
    return a*(1-e)-R, a*(1+e)-R


def comprobar_integrador():
    r = R+80_000
    vc = math.sqrt(MU/r)
    t = math.tau*r/vc
    p, v = (r,0,0), (0,.8*vc,.6*vc)
    for _ in range(12000):
        p,v = paso(p,v,t/12000)
    assert math.dist(p,(r,0,0)) < 1
    assert abs(math.hypot(*v)-vc)<.0001
    rp,ra = R+65_000,R+210_000
    vp = math.sqrt(MU*(2/rp-2/(rp+ra)))
    p,v = (rp,0,0),(0,0,vp)
    mitad = math.pi*math.sqrt(((rp+ra)/2)**3/MU)
    for _ in range(6000):
        p,v = paso(p,v,mitad/6000)
    assert math.dist(p,(-ra,0,0))<1
    assert abs(apsides(p,v)[0]-65000)<1
    # Combustión en vacío. Comparar integración frente a solución logarítmica.
    m, dv = 2400., 0.
    for _ in range(6000):
        dv += 30_000 / (m-.05) * (.1*300*G0/30_000)
        m -= .1
    assert abs(dv-300*G0*math.log(2400/1800))<1e-5


def referencias():
    r = R+80_000
    vc = math.sqrt(MU/r)
    rp,ra = R+65_000,R+210_000
    a = (rp+ra)/2
    # Estado inicial para el caso de separación. Ambas partes se mueven
    # a 1700 m/s, masas de 900 y 300 kg, velocidad de separación de 2 m/s.
    return {
        "mu_brisa_m3_s2": MU,
        "circular_80km_velocidad_m_s": vc,
        "circular_80km_periodo_s": math.tau*r/vc,
        "circular_80km_escape_m_s": math.sqrt(2)*vc,
        "elipse_65_210km_periapsis_m_s": math.sqrt(MU*(2/rp-1/a)),
        "elipse_65_210km_apoapsis_m_s": math.sqrt(MU*(2/ra-1/a)),
        "elipse_65_210km_medio_periodo_s": math.pi*math.sqrt(a**3/MU),
        "vacio_2400_1800kg_300s_delta_v_m_s": 300*G0*math.log(2400/1800),
        "vacio_30kN_600kg_300s_duracion_s": 600*300*G0/30_000,
        "separacion_900kg_m_s": 1700+2*300/1200,
        "separacion_300kg_m_s": 1700-2*900/1200,
    }


def comparar(actual):
    errores = []
    for k,v in referencias().items():
        x = actual.get(k)
        if type(x) not in (int,float) or not math.isclose(x,v,rel_tol=1e-6,abs_tol=1e-4):
            errores.append(f"{k} esperado {v:.7g}, recibido {x}")
    return errores


if __name__=="__main__":
    cli=argparse.ArgumentParser(description=__doc__)
    opciones=cli.add_mutually_exclusive_group()
    opciones.add_argument('--json',action='store_true')
    opciones.add_argument('--comparar',type=Path)
    args=cli.parse_args()
    comprobar_integrador()
    if args.comparar:
        errores=comparar(json.loads(args.comparar.read_text(encoding="utf-8")))
        if errores:
            raise SystemExit("\n".join(errores))
        print("Coinciden los 11 controles numéricos.")
    elif args.json:
        print(json.dumps(referencias(),indent=2))
    else:
        print("Referencia verificada para órbita inclinada, elipse y consumo en vacío.")
        for k,v in referencias().items():
            print(f"{k:42} {v:.6f}")
