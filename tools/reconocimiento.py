"""Serie de reconocimiento, segunda generación. Blender 4.5.
blender -b --factory-startup --python-exit-code 1 -P tools/reconocimiento.py
"""
from pathlib import Path
import csv
import sys
sys.path.insert(0,str(Path(__file__).resolve().parent))
import piezas as p
from piezas import perfil, placa, prisma, caja, eje, radial, pluma, pi, tau, sin, cos
from piezas import GRAF, META, NEG, TUR, ORO, CREMA, REF, CRISTAL, ROJO, TELA

OLIVA='626A4F'
ARENA='BFAF82'
OSC='303F36'
LUZ='C1F892'
COBRE='B2723F'
AZUL='2E4571'
VINO='A83437'
GRIS='98A3A6'


def sonda_mirlo():
    perfil(12,[(0,.625,NEG),(.04,.625,META),(.072,.581,COBRE),
               (.267,.581,ARENA),(.294,.623,OSC),(.35,.625,OLIVA)])
    radial(6,.572,.17,.086,.36,.19,OLIVA)
    radial(6,.622,.17,.027,.29,.12,NEG)
    radial(6,.641,.17,.014,.219,.038,LUZ)
    radial(6,.592,.168,.1,.132,.262,ORO,pi/6)
    perfil(12,[(.348,.37,OSC),(.35,.36,OSC)])


def solar_abierto():
    caja(.34,0,0,.68,.085,.077,META)
    caja(.072,0,0,.143,.26,.27,OSC)
    eje((.286,-.129,0),(.286,.129,0),.095,ORO,8)
    for i in range(3):
        x=.715+i*.656
        caja(x,0,0,.635,.052,1.08,ARENA)
        caja(x,0,0,.579,.071,1.029,AZUL)
        caja(x,0,0,.023,.079,1.029,GRIS)
        for j in [-1,0,1]:
            caja(x,0,j*.252,.58,.082,.018,GRIS)


def camara_lince():
    caja(.033,0,0,.066,.379,.6,OSC)
    caja(.119,0,0,.159,.349,.525,OLIVA)
    caja(.207,0,.042,.04,.325,.364,ARENA)
    for r,x,c in [(.161,.227,GRAF),(.135,.255,META),(.119,.28,NEG),(.1,.30,CRISTAL)]:
        eje((x-.033,0,.047),(x,0,.047),r,c,12)
    eje((.302,-.026,.091),(.306,-.026,.091),.036,REF,8)
    caja(.203,0,-.196,.03,.256,.068,NEG)
    caja(.22,.058,-.194,.012,.09,.028,LUZ)
    for k in (-1,1):
        caja(.13,k*.181,.012,.096,.031,.288,OSC)
        caja(.132,k*.2,.069,.055,.014,.112,ORO)


def interceptor_azor():
    # Silueta de ficción. El soporte queda junto al origen del anclaje.
    caja(.081,0,0,.162,.148,.87,OSC)
    for z in (-.315,.315):
        caja(.146,0,z,.176,.21,.091,META)
    perfil(12,[(-1.2,.122,NEG),(-1.107,.11,META),(-1.045,.154,OSC),
           (-.946,.167,ARENA),(-.873,.167,OLIVA),(.396,.167,OSC),
           (.473,.167,ORO),(.572,.167,OLIVA),(.716,.158,NEG),
           (.985,.093,GRAF),(1.142,.047,REF),(1.2,.018,NEG)],x=.30)
    for i in range(4):
        a=tau*i/4+pi/4
        def seg(r,d,lo,hi):
            return [(.30+r*cos(a)-y*sin(a),r*sin(a)+y*cos(a),z)
                    for y,z in [(-d,lo),(d,lo),(d,hi),(-d,hi)]]
        prisma(seg(.145,.022,-1.06,-.34),seg(.363,.009,-1.106,-.827),OSC)
        prisma(seg(.363,.009,-1.106,-.827),seg(.403,.006,-1.115,-.919),ORO)
    caja(.467,0,-.196,.018,.062,.814,GRAF)
    for z in (.124,.033,-.058):
        caja(.481,0,z,.011,.036,.042,CREMA)


def puesto_nimbo():
    # Menor saturación en hormigón y una banda roja para la facción rival.
    perfil(8,[(0,3.8,GRAF),(.23,3.8,META),(.68,3.22,GRIS),
              (1.45,3.22,VINO),(1.72,3.22,OSC),(2.08,2.88,OLIVA)],fase=pi/8)
    radial(8,3.015,1.073,.099,1.88,.41,NEG,pi/4)
    radial(8,3.086,1.13,.052,1.65,.18,ORO,pi/4)
    radial(8,3.29,1.002,.277,.436,1.85,GRAF,pi/8)
    radial(8,3.44,1.52,.045,.36,.311,VINO,pi/8)
    caja(0,-3.18,.896,1.63,.69,1.774,META)
    caja(0,-3.54,.766,1.18,.05,1.53,NEG)
    caja(0,-3.566,.741,1.01,.04,1.462,GRAF)
    caja(0,-3.585,1.63,.73,.11,.099,ROJO)
    for k in (-1,1):
        caja(1.885*k,0,2.28,1.06,2.81,.477,GRAF)
        for j in range(5):
            caja(1.885*k,-.922+j*.46,2.552,.831,.265,.123,META)
    perfil(12,[(2.064,1.06,GRAF),(2.24,1.02,GRIS),(2.67,.62,VINO),(2.89,.62,NEG)])
    eje((0,0,2.82),(0,0,4.19),.278,META,10)
    eje((-.75,0,4.19),(.75,0,4.19),.369,VINO,10)
    eje((0,0,4.19),(0,-.498,4.684),.29,GRAF,12)
    # La parábola es una superficie de revolución inclinada sobre la base.
    inicio=len(p.vertices)
    perfil(20,[(0,.29,GRAF),(.164,.85,META),(.6,1.62,GRIS),(1.14,2.13,VINO),
               (1.228,2.14,CREMA),(.703,1.564,GRIS),(.273,.787,CREMA),(.115,.29,NEG)],tapas=False)
    eje((0,0,.045),(0,0,.178),.325,META,16)
    eje((0,0,.166),(0,0,.217),.226,GRAF,16)
    for j in range(3):
        a=tau*j/3+pi/2
        eje((2.087*cos(a),2.087*sin(a),1.205),(0,0,2.18),.037,META,5)
    eje((0,0,1.97),(0,0,2.371),.216,VINO,8)
    for i in range(inicio,len(p.vertices)):
        x,y,z=p.vertices[i]
        p.vertices[i]=(x,y*.62-z*.7846-.433,4.612+y*.7846+z*.62)
    for x in (-2.24,2.24):
        eje((x,.91,2.5),(x,.91,5.49),.055,META)
        eje((x,.91,5.49),(x,.91,5.78),.092,TELA)


def lat_petardo():
    perfil(14,[(-1.5,.235,NEG),(-1.34,.154,META),(-1.288,.314,OSC),(-1.18,.344,ARENA),
               (-1.069,.344,OLIVA),(.612,.344,OSC),(.721,.344,ORO),(.817,.344,OLIVA),
               (.99,.314,OSC),(1.455,.08,NEG),(1.5,.042,GRAF)],x=.434)
    for z in [-.796,.465]:
        caja(.095,0,z,.19,.298,.222,GRAF)
        caja(.112,0,z,.108,.323,.093,ARENA)
    for k in (-1,1):
        caja(.434,k*.342,-.18,.102,.056,1.486,META)
        caja(.434,k*.37,-.185,.052,.025,1.28,OSC)
    for z in (.19,.09,-.01):
        caja(.777,0,z,.017,.106,.045,CREMA)


if __name__=='__main__':
    serie=[sonda_mirlo,solar_abierto,camara_lince,interceptor_azor,puesto_nimbo,lat_petardo]
    for funcion in serie:
        setattr(p,funcion.__name__,funcion)
    with (p.ROOT/'assets/lista.csv').open(encoding='utf-8',newline='') as h:
        for f in csv.DictReader(h):
            if f['id'] in [g.__name__ for g in serie]:
                p.exportar(f)
