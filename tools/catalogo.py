"""Catálogo adicional para el motor común de Space Emperor, Blender 4.5.
blender -b --factory-startup --python-exit-code 1 -P tools/catalogo.py [-- id ...]
"""
from pathlib import Path
import csv
import sys
from math import cos, sin, tau, pi, sqrt
sys.path.insert(0,str(Path(__file__).resolve().parent))
import piezas as p
from piezas import perfil, placa, prisma, caja, eje, radial, pluma
from piezas import GRAF, META, NEG, TUR, ORO, CREMA, REF, CRISTAL, ROJO, TELA, SOMBRA
from reconocimiento import OLIVA, ARENA, OSC, LUZ, COBRE, AZUL, GRIS

serie={}


def modelo(func):
    serie[func.__name__]=func
    return func


def antenas(x,y,z,h):
    eje((x,y,z),(x,y,z+h),h*.026,META,6,h*.011)
    for k in (.62,.85):
        caja(x,y,z+h*k,h*(1-k)*1.3,.25,.23,CREMA)
    eje((x,y,z+h),(x,y,z+h+.59),.28,TELA)


def nave_industrial(x,y,w,d,h):
    caja(x,y,h/2-1,w,d,h+2,SOMBRA)
    caja(x,y,h-.44,w+.5,d+.5,.89,GRAF)
    caja(x,y,h+.12,w-.9,d-.9,.24,GRIS)
    caja(x,y,h*.51,w+.21,d+.22,h*.27,CRISTAL)
    for i in [-1,1]:
        caja(x,y+i*d*.5,h*.65,w+.42,.62,.34,TUR)
        for j in range(5):
            caja(x+(j-2)*w*.19,y+i*d*.5,h*.51,.43,.48,h*.32,META)


@modelo
def hangar():
    # Frente del hangar hacia la calle de rodaje (+X en el sistema del centro).
    caja(0,0,-1.47,54,64,3,GRAF)
    caja(0,0,16.9,44,56,34,CREMA)
    caja(0,0,33.8,45,57,1.3,META)
    caja(-3,0,35,27,42,3.8,GRIS)
    caja(-3,0,37,27.5,42.5,.57,GRAF)
    for y in range(-16,17,8):
        caja(-3,y,37.54,23,3.2,.65,SOMBRA)
        caja(-3,y,37.89,21,2.25,.25,CRISTAL)
    caja(22,0,15,1.2,25,30,NEG)
    for j in range(6):
        caja(22.65,0,2.46+4.89*j,.45,23.5,4.59,META)
        caja(22.94,0,3.77+4.89*j,.17,23,.44,GRIS)
    caja(22.98,0,14.7,.35,.32,29.3,GRAF)
    for k in [-1,1]:
        caja(22,k*17,15.65,2.4,6,31.3,OSC)
        caja(23.23,k*17,26,.3,5,8,ROJO)
        caja(23.43,k*17,12,.24,1.7,16,ARENA)
        caja(0,k*28,22,43,.4,4.7,CRISTAL)
        caja(0,k*28,26,43,.64,1.7,TUR)
        for j in range(6):
            caja(-20+8*j,k*28,16,1.22,1.5,32,GRIS)
        for j in range(3):
            caja(25.5,k*(16+3*j),.063,2.55,.61,.09,ORO)
    pluma(18,22.09,15,-pi/2)
    nave_industrial(-28,0,13,35,12)
    antenas(-14,-16,37,6)
    for k in (-1,1):
        eje((20,25*k,34),(20,25*k,35.42),.55,TELA)


@modelo
def centro_investigacion():
    nave_industrial(-5,0,23,21,9.1)
    nave_industrial(12,1,13,15,5.6)
    for j in [-1,1]:
        caja(12+j*2.6,1,6.12,3.84,11,.59,AZUL)
        for k in range(4):
            caja(12+j*2.6,-3.3+k*2.9,6.45,3.81,.16,.13,CREMA)
    perfil(20,[(9.05,7.9,GRAF),(9.68,7.9,TUR),(10.51,7.62,CREMA),
               (12.8,7.05,CREMA),(14.9,5.92,SOMBRA),(16.6,3.7,CREMA),(17.47,.74,META)],x=-5)
    # Ranura del observatorio con sendos raíles.
    for x,c,r in [(-5,CRISTAL,1.07),(-6.19,GRAF,.16),(-3.81,GRAF,.16)]:
        for i in range(6):
            def punto(j):
                a=j*pi/8
                return (x,-7.41*cos(a),10.57+7.13*sin(a))
            eje(punto(i),punto(i+1),r,c,5)
    caja(-5,-10.98,1.88,5.4,2.2,3.75,GRAF)
    caja(-5,-11.33,3.84,7.25,4,.4,ROJO)
    for x in (-6.14,-3.86):
        caja(x,-12.1,1.7,2.02,.08,3.29,CRISTAL)
    antenas(-13,8,9,5)


@modelo
def seguimiento():
    nave_industrial(0,-9,17,10,5.5)
    caja(0,0,-.96,19.5,29,2.0,META)
    perfil(12,[(0,4,GRAF),(1.6,3.7,CREMA),(7.2,2.28,TUR),(8.2,2.5,GRAF),(9,2.14,GRAF)],y=7)
    eje((-3.9,7,9),(3.9,7,9),1.32,META,12)
    for s in [-1,1]:
        eje((s*3.86,7,9),(s*4.3,7,9),.94,ROJO,10)
        caja(3.2*s,7,6.5,.77,1.82,5.2,GRIS)
    inicio=len(p.vertices)
    perfil(24,[(0,1.74,META),(.38,3.5,SOMBRA),(1.7,7.4,META),(3.61,10.6,TUR),
               (4.11,10.65,CREMA),(2.07,7.34,CREMA),(.75,3.4,CREMA),(.5,1.72,META)],tapas=False)
    eje((0,0,-1.4),(0,0,.7),1.8,GRAF,12)
    for i in range(12):
        a=tau*i/12
        eje((2*cos(a),2*sin(a),.02),(10.39*cos(a),10.39*sin(a),3.7),.165,GRIS,4)
        if i%3==0:
            eje((10.42*cos(a),10.42*sin(a),4.01),(0,0,8.48),.132,META,5)
    eje((0,0,7.8),(0,0,9.4),.84,ROJO,8)
    eje((0,0,9.4),(0,0,10.03),.45,GRAF,8)
    for i in range(inicio,len(p.vertices)):
        x,y,z=p.vertices[i]
        p.vertices[i]=(.8*x+.6*z+.82,y+7,-.6*x+.8*z+10.14)
    antenas(-5,-9,5.5,7)


@modelo
def control():
    nave_industrial(0,0,29,18,7.5)
    for s in [-1,1]:
        caja(s*10,1,8.51,5,10,2,OLIVA)
        for j in range(4):
            caja(10*s,-2+j*2,9.63,4.15,1.02,.36,GRAF)
        antenas(s*11,6,7.6,7)
    caja(0,0,10.74,11.8,8.8,6.81,META)
    caja(0,-4.55,11.14,4.42,.35,6.8,ROJO)
    perfil(8,[(13,5.52,GRAF),(13.8,7.95,TUR),(14.3,8.06,CRISTAL),(17.55,8.8,GRAF),
              (17.96,9,SOMBRA),(18.66,8.46,CREMA),(19.17,4.64,META)],fase=pi/8)
    for i in range(8):
        a=(i+.5)*pi/4
        eje((8*cos(a),8*sin(a),14.18),(8.91*cos(a),8.91*sin(a),17.84),.21,GRIS,5)
    perfil(12,[(19,2.48,OSC),(19.9,2.48,CREMA),(21.19,1.98,SOMBRA),(22.02,.51,CREMA)])
    antenas(3,0,19,7.73)
    caja(0,-9.6,2.14,7,2,4.3,NEG)
    caja(0,-10.3,4.4,10,4,.6,TUR)
    for i in [-1,1]:
        caja(i*1.52,-10.7,2,2.87,.29,3.99,CRISTAL)

if __name__=="__main__":
    pedidos=sys.argv[sys.argv.index('--')+1:] if '--' in sys.argv else list(serie)
    with (p.ROOT/'assets/lista.csv').open(encoding='utf-8',newline='') as h:
        fichas={f['id']:f for f in csv.DictReader(h)}
    for nombre in pedidos:
        setattr(p,nombre,serie[nombre])
        p.exportar(fichas[nombre])
