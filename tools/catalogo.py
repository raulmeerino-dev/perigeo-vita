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

def campana(r,h,n=16,x=0,y=0,compacta=False):
    """Perfil con garganta cerrada y labio interior visible desde la cola."""
    if compacta:
        lineas=[(.82,.22,NEG),(0,.88,META),(0,1,COBRE),(.12,1,GRAF),(.7,.47,META),(1,.31,OSC)]
    else:
        lineas=[(.88,.17,NEG),(.47,.52,NEG),(0,.91,META),(0,1,META),(.072,.99,GRAF),
                (.22,.898,COBRE),(.25,.88,GRAF),(.64,.513,META),(.676,.496,GRAF),(.93,.265,COBRE),(1,.27,OSC)]
    perfil(n,[(a*h,b*r,c) for a,b,c in lineas],x,y,tapas=False)
    eje((x,y,.78*h),(x,y,.97*h),r*.28,NEG,n)


def araña(r,z,h,c,n):
    for i in range(n):
        a=tau*(i+.5)/n
        def punto(t,s):
            return (t*r*cos(a),t*r*sin(a),z+s*h)
        eje(punto(.38,.0),punto(.88,1),.065*r,META,6)
        eje(punto(.585,.4),punto(.81,.86),.114*r,c,6)


@modelo
def motor_chispa():
    campana(.546,.795,18)
    perfil(16,[(.759,.151,COBRE),(.819,.202,GRAF),(.938,.282,OSC),
               (1.01,.60,TUR),(1.064,.625,META),(1.10,.625,NEG)])
    araña(.61,.577,.432,TUR,4)
    for k in (-1,1):
        eje((k*.326,0,.68),(k*.326,0,.983),.099,ORO,10)
        eje((k*.223,0,.636),(k*.326,0,.711),.028,META,6)
    radial(4,.554,1.002,.087,.19,.09,GRAF)


@modelo
def motor_colibri():
    perfil(14,[(.212,.296,GRAF),(.256,.49,META),(.36,.521,OLIVA),(.435,.625,ARENA),(.5,.625,NEG)])
    for i in range(3):
        a=tau*i/3
        campana(.195,.265,9,.273*cos(a),.273*sin(a),True)
    radial(6,.526,.382,.11,.143,.144,OSC)
    radial(3,.508,.309,.074,.069,.147,ORO,pi/3)


@modelo
def motor_atomo():
    campana(.47,1.025,12)
    perfil(16,[(.93,.164,COBRE),(1.09,.212,GRAF),(1.23,.375,META),(1.35,.41,OSC),
               (2.426,.41,META),(2.52,.47,ORO),(2.66,.47,GRAF),(2.89,.625,GRIS),(3,.625,NEG)])
    radial(12,.467,1.886,.145,.05,1.15,META)
    radial(6,.422,2.597,.186,.095,.124,NEG)
    for k in (-1,1):
        eje((.592*k,0,1.14),(.592*k,0,2.71),.054,COBRE,8)
        eje((.592*k,0,1.14),(.199*k,0,1.14),.054,COBRE,8)
        eje((.592*k,0,2.71),(.34*k,0,2.71),.054,COBRE,8)
    araña(.61,.82,.59,ROJO,4)


@modelo
def motor_titan():
    perfil(16,[(1.36,.27,NEG),(1.63,.88,GRAF),(1.86,1.04,META),(2.22,1.04,OLIVA),
               (2.57,1.25,ARENA),(2.704,1.25,OSC),(2.8,1.25,NEG)])
    for k in range(4):
        a=(k+.5)*pi/2
        x,y=.781*cos(a),.781*sin(a)
        campana(.526,1.38,10,x,y,True)
        eje((x,y,1.27),(x,y,1.78),.234,COBRE,8)
    radial(8,1.035,2.10,.252,.224,.71,GRAF)
    radial(8,1.17,2.24,.088,.146,.139,ORO)
    for k in (-1,1):
        eje((0,k*.73,.964),(0,k*.962,1.956),.082,META)


@modelo
def motor_cometa():
    campana(1.165,1.65,24)
    perfil(20,[(1.539,.315,COBRE),(1.704,.332,OSC),(1.872,.561,META),
               (2.042,1.212,GRAF),(2.087,1.25,TUR),(2.164,1.25,META),(2.2,1.25,NEG)])
    araña(1.21,1.179,.91,OSC,6)
    radial(6,.758,1.819,.234,.239,.37,ARENA)
    radial(6,1.221,2.132,.103,.188,.128,NEG)


def deposito(r,h,nivel):
    s=r/.625
    tono=[TUR,OLIVA,ARENA,ROJO][nivel]
    perfil(20,[(0,r,GRAF),(.046*s,r,META),(.09*s,.96*r,SOMBRA),(.141*s,.97*r,CREMA),
               (h-.401*s,.97*r,tono),(h-.195*s,.97*r,CREMA),(h-.104*s,.97*r,META),
               (h-.052*s,r,GRAF),(h,r,NEG)])
    radial(8,.97*r,h-.3*s,.017*s,.081*s,.21*s,GRAF,.393)
    radial(4,.98*r,h/2,.081*s,.084*s,h-.23*s,SOMBRA,pi/4)
    radial(4,1.05*r,h*.51,.014*s,.023*s,h-.49*s,OSC,pi/4)
    pluma(.45*h,.607*s,.206*s)
    for i in range(1+(nivel+2)%3):
        caja(.13*s*(i-1),.607*s,h*.472,.058*s,.014*s,.174*s,tono)
    if h>2*s and nivel!=0:
        radial(4,.97*r,.385*s,.047*s,.193*s,.149*s,GRAF)
        radial(4,1.01*r,.385*s,.023*s,.104*s,.037*s,ORO)


@modelo
def tanque_s3():
    deposito(.625,3.6,0)


@modelo
def tanque_m1():
    deposito(1.25,1.9,1)


@modelo
def tanque_m2():
    deposito(1.25,3.8,2)


@modelo
def tanque_m3():
    deposito(1.25,7.5,3)
    radial(4,1.231,3.93,.071,.194,1.14,OLIVA,pi/4)
    radial(4,1.274,3.93,.052,.079,1,ARENA,pi/4)


@modelo
def cap_albatros():
    perfil(24,[(0,1.25,NEG),(.107,1.25,META),(.22,1.197,OLIVA),(.39,1.169,CREMA),
               (1.378,.757,SOMBRA),(1.54,.675,ROJO),(1.656,.625,GRAF),(1.75,.625,NEG)])
    for a in [-1.22,-.61,0,.61,1.22]:
        for w,r,c in [(1,1.298,GRAF),(.81,1.342,CRISTAL)]:
            placa([(x*w,1.015+z*w) for x,z in [(-.253,-.171),(.253,-.171),(.171,.158),
                   (.124,.199),(-.124,.199),(-.171,.158)]],r,c,a,.058,.416)
        placa([(-.128,1.11),(.128,1.11),(.117,1.142),(-.117,1.142)],1.391,REF,a,.014,.416)
    for s in [-1,1]:
        pluma(.862,1.339,.453,s*1.93,.416)
    for z,r,c in [(.864,.316,OSC),(.912,.277,META),(.968,.175,CRISTAL)]:
        eje((0,z,.912),(0,z+.093,.95),r,c,12)
    radial(8,1.105,.52,.082,.226,.13,GRIS,pi/8)
    radial(4,.623,1.69,.035,.15,.076,ORO)


@modelo
def cab_garza():
    perfil(8,[(0,.625,GRAF),(.125,.625,COBRE),(.257,.797,ORO),(.419,.832,OLIVA),
              (.569,.83,GRAF),(.956,.827,CREMA),(1.154,.65,TUR),(1.23,.624,META),(1.3,.625,NEG)],fase=pi/8)
    radial(8,.772,.776,.06,.494,.317,META)
    radial(8,.814,.776,.047,.423,.271,CRISTAL)
    radial(8,.842,.846,.012,.346,.039,REF)
    radial(4,.681,.345,.219,.324,.204,OSC,pi/4)
    for k in (-1,1):
        eje((k*.66,0,.27),(k*.66,0,.982),.192,SOMBRA,8)
        eje((k*.66,0,.475),(k*.66,0,.604),.197,ROJO,8)
    caja(0,.847,.697,.414,.049,.714,GRAF)
    caja(0,.876,.697,.354,.034,.633,CREMA)
    caja(0,.908,.818,.301,.053,.204,CRISTAL)


@modelo
def nariz_s():
    perfil(16,[(0,.625,NEG),(.063,.625,OLIVA),(.19,.62,ARENA),(.262,.61,CREMA),
               (.605,.544,CREMA),(.898,.419,GRIS),(1.205,.164,GRAF),(1.3,.05,NEG)])
    radial(4,.619,.13,.024,.193,.054,GRAF)


@modelo
def adaptador():
    perfil(20,[(0,1.25,GRAF),(.104,1.25,META),(.19,1.207,OLIVA),(.369,1.15,CREMA),
               (1.321,.697,ARENA),(1.432,.646,GRIS),(1.525,.625,GRAF),(1.6,.625,NEG)])
    for j in range(8):
        a=tau*(j+.5)/8
        eje((1.21*cos(a),1.21*sin(a),.196),(.648*cos(a),.648*sin(a),1.494),.047,META,5)
    radial(8,1.168,.252,.078,.164,.094,ORO,pi/8)
    pluma(.87,1.331,.373,0,.478)


@modelo
def sep_m():
    perfil(20,[(0,1.25,GRAF),(.065,1.25,GRIS),(.107,1.185,NEG),
               (.243,1.185,GRIS),(.285,1.25,GRAF),(.35,1.25,OSC)])
    radial(10,1.222,.175,.101,.26,.23,ORO)
    radial(5,1.276,.175,.067,.117,.127,NEG)


def escudo(r,h,n):
    perfil(n,[(0,r*.42,NEG),(.289*h,r*.791,OSC),(.591*h,r*.983,GRAF),
              (.763*h,r*1.028,COBRE),(.9*h,r*1.018,META),(h,r,GRIS)])
    radial(8,r*1.026,h*.821,.019*r,.13*r,.112*h,NEG)
    eje((0,0,.02*h),(0,0,h*.031),r*.301,NEG,8)


@modelo
def escudo_s():
    escudo(.625,.2,16)


@modelo
def escudo_m():
    escudo(1.25,.3,20)


@modelo
def lab_semillas():
    perfil(16,[(0,.625,GRAF),(.07,.625,TUR),(.143,.591,CREMA),(.658,.591,OLIVA),(.729,.625,META),(.8,.625,NEG)])
    radial(8,.576,.397,.082,.304,.449,OSC)
    radial(8,.621,.397,.024,.23,.369,CRISTAL)
    radial(8,.637,.294,.014,.159,.124,LUZ)
    radial(8,.595,.39,.073,.085,.538,GRIS,pi/8)
    for a in (0,pi):
        placa([(-.122,.204),(.122,.204),(.122,.612),(-.122,.612)],.643,CREMA,a)
        pluma(.41,.656,.237,a)


@modelo
def solido_trueno():
    campana(.488,.50,12)
    perfil(16,[(.465,.387,OSC),(.585,.516,META),(.735,.625,OLIVA),(.92,.625,GRAF),
               (1.032,.604,CREMA),(4.721,.604,OLIVA),(4.978,.604,ARENA),
               (5.114,.604,CREMA),(5.414,.625,OSC),(5.5,.625,NEG)])
    radial(4,.607,2.918,.069,.112,4.104,META,pi/4)
    radial(4,.605,4.836,.052,.199,.233,NEG)
    pluma(3.13,.606,.399)


@modelo
def aleta_mando():
    caja(.035,0,0,.07,.131,1.2,OSC)
    caja(.083,0,.024,.051,.157,1.065,META)
    def tramo(x,r,b,t):
        return [(x,-r,b),(x,r,b),(x,r,t),(x,-r,t)]
    prisma(tramo(.097,.05,-.255,.544),tramo(.715,.017,-.255,-.051),OLIVA)
    prisma(tramo(.716,.017,-.255,-.054),tramo(.858,.011,-.255,-.188),ARENA)
    prisma(tramo(.112,.034,-.563,-.296),tramo(.855,.012,-.459,-.296),CREMA)
    eje((.118,0,-.274),(.819,0,-.274),.032,GRAF,6)
    for k in (-1,1):
        caja(.232,k*.046,.081,.101,.017,.19,ORO)


def lateral(h,liquido):
    z0=-h/2
    z1=h/2
    x=.73
    inicio=len(p.vertices)
    campana(.492,.83 if liquido else .506,14,x)
    for i in range(inicio,len(p.vertices)):
        u,v,w=p.vertices[i]
        p.vertices[i]=(u,v,w+z0)
    z=z0+(.769 if liquido else .47)
    perfil(16,[(z,.247,OSC),(z+.18,.432,GRIS),(z+.321,.612,OLIVA),(z+.511,.612,ARENA),
               (z+.68,.613,CREMA),(z1-1.446,.611,TUR if liquido else ROJO),
               (z1-1.249,.612,GRAF),(z1-1.163,.601,OLIVA),
               (z1-.68,.474,META),(z1-.13,.149,OSC),(z1,.034,NEG)],x=x)
    for alt in (z+.98,z1-1.73):
        caja(.103,0,alt,.206,.46,.437,GRAF)
        caja(.082,0,alt,.163,.496,.158,ORO)
    for s in (-1,1):
        caja(x,.61*s,.024,.173,.07,h-2.17,META)
        caja(x,.644*s,.024,.052,.04,h-2.26,OSC)
        if liquido:
            eje((x,.34*s,z-.19),(x,.34*s,z+.321),.113,COBRE,8)
    if liquido:
        eje((1.358,0,-2.62),(1.358,0,2.52),.067,TUR)
        for t in [-2.51,-.14,2.41]:
            caja(1.364,0,t,.168,.206,.103,OSC)


@modelo
def lat_trueno():
    lateral(6.5,False)


@modelo
def lat_gemelo():
    lateral(8,True)


def tren(abierto):
    caja(.056,0,.227,.112,.206,.746,OSC)
    caja(.091,0,.436,.165,.247,.179,GRIS)
    eje((.144,-.149,.429),(.144,.149,.429),.064,ORO,8)
    centro=(.584,0,-.489) if abierto else (.181,0,-.147)
    pie=(.939,0,-1.075) if abierto else (.214,0,-.539)
    eje((.134,0,.422),centro,.069,META,8)
    eje(centro,pie,.048,CREMA,8)
    eje((.083,0,-.076),centro,.034,COBRE,6)
    eje((centro[0],-.092,centro[2]),(centro[0],.092,centro[2]),.052,NEG,8)
    z=pie[2]-.06
    perfil(10,[(z,.174,GRAF),(z+.042,.174,ROJO),(z+.09,.115,META)],x=pie[0])


@modelo
def pata_plegada():
    tren(False)


@modelo
def pata_abierta():
    tren(True)


@modelo
def para_lateral():
    caja(.034,0,0,.068,.299,.50,NEG)
    caja(.132,0,.005,.193,.275,.427,CREMA)
    caja(.237,0,.023,.049,.289,.294,ROJO)
    for k in (-1,1):
        caja(.149,k*.091,.004,.256,.039,.461,GRAF)
        caja(.284,k*.091,.067,.028,.064,.115,META)


@modelo
def solar_plegado():
    caja(.03,0,0,.06,.433,.6,NEG)
    caja(.101,0,0,.123,.405,.553,ARENA)
    caja(.159,0,0,.037,.368,.521,AZUL)
    for z in [-.144,0,.144]:
        caja(.181,0,z,.011,.366,.015,GRIS)
    for y in [-.218,.218]:
        eje((.111,y,-.248),(.111,y,.248),.038,META,6)


@modelo
def bateria():
    caja(.027,0,0,.054,.4,.3,GRAF)
    caja(.101,0,0,.111,.365,.255,OLIVA)
    caja(.156,0,0,.028,.31,.152,NEG)
    for j in range(4):
        caja(.174,-.103+j*.068,0,.016,.047,.094,LUZ if j!=3 else META)
    for s in [-1,1]:
        caja(.082,s*.187,0,.11,.029,.225,ARENA)


@modelo
def antena():
    caja(.046,0,-.273,.092,.218,.254,OSC)
    eje((.062,0,-.284),(.252,0,-.284),.087,META,10)
    eje((.242,0,-.294),(.464,0,.376),.019,GRIS,8)
    eje((.232,0,-.326),(.29,0,-.146),.052,ROJO,8)
    eje((.451,0,.351),(.473,0,.388),.025,ORO,8)
    for j in range(3):
        z=-.062+.134*j
        x=.318+.044*j
        t=.301-.062*j
        eje((x,-t,z),(x,t,z),.01,META,5)


@modelo
def barometro():
    caja(.021,0,0,.042,.212,.3,OSC)
    caja(.059,0,0,.051,.193,.272,ARENA)
    eje((.079,0,.021),(.103,0,.021),.086,GRAF,10)
    eje((.102,0,.021),(.111,0,.021),.065,CREMA,10)
    eje((.113,0,.02),(.113,-.031,.066),.008,TELA,4)
    caja(.089,0,-.092,.014,.125,.027,NEG)


@modelo
def magnetometro():
    caja(.044,0,-.355,.088,.173,.29,OLIVA)
    eje((.073,0,-.379),(.527,0,.36),.033,META,8)
    eje((.094,0,-.323),(.283,0,-.045),.054,NEG,8)
    caja(.531,0,.382,.17,.153,.236,ARENA)
    caja(.531,0,.419,.173,.157,.069,OSC)
    for s in [-1,1]:
        eje((.531,.069*s,.381),(.531,.13*s,.381),.047,TUR,8)


@modelo
def sismometro():
    caja(.031,0,0,.062,.36,.4,OSC)
    caja(.121,0,.011,.193,.331,.337,ARENA)
    caja(.211,0,.052,.047,.257,.16,NEG)
    for j in range(5):
        caja(.238,-.097+.049*j,.052,.014,.018,[.037,.078,.147,.106,.043][j],LUZ)
    for s in [-1,1]:
        eje((.144,.111*s,-.193),(.144,.111*s,-.111),.046,GRAF,6)


@modelo
def arbol_1():
    # Silueta escalonada legible a distancia. Las bases se hunden en la ladera.
    eje((0,0,-.8),(0,0,4.4),.28,"584533",6,.12)
    for z,r,h,c in [(1.26,2,3.8,"20493D"),(3.13,1.67,3.37,"32664B"),(5.15,1.18,2.77,"538255")]:
        perfil(7,[(z,r*.7,OSC),(z+.37,r,c),(z+h,.076,c)],fase=z)


@modelo
def arbol_2():
    eje((0,0,-.88),(0,0,3.45),.273,"624D3E",6,.157)
    for x,y,z,r,c in [(-.98,.18,2.34,1.45,"436243"),(.95,-.35,2.73,1.51,"608149"),
                       (.17,.23,3.91,1.91,"769856")]:
        perfil(7,[(z,.55*r,OSC),(z+.64*r,r,c),(z+1.39*r,.78*r,c),(z+1.74*r,.263*r,c)],x,y,z)


@modelo
def roca():
    perfil(6,[(-.33,.81,"555359"),(.07,.997,"777671"),(.592,.838,"898986"),(.855,.444,"A09C8E")])
    for i,(x,y,z) in enumerate(p.vertices):
        s=1+.184*sin(9*i)
        p.vertices[i]=(x*s+z*.271,y*.792*s,z+.147*x)
    for i in range(len(p.lisas)):
        p.lisas[i]=False


@modelo
def piloto():
    from tripulacion import gato
    gato(False)


@modelo
def piloto_arena():
    from tripulacion import gato
    gato(True)


@modelo
def bodega_pionera():
    perfil(20,[(0,.625,META),(.08,.625,NEG),(.11,.59,OLIVA),(.19,.59,ARENA),
        (1.39,.59,OLIVA),(1.49,.59,NEG),(1.52,.625,META),(1.6,.625,CREMA)])
    for i in range(4):
        a=i*pi/2
        caja(.59*cos(a),.59*sin(a),.8,.065,.63,1.08,GRAF,a)
        caja(.62*cos(a),.62*sin(a),.8,.033,.55,.98,OLIVA,a)
        for z in (.47,.8,1.13):
            caja(.64*cos(a),.64*sin(a),z,.035,.51,.22,GRIS,a)
            caja(.66*cos(a),.66*sin(a),z,.02,.22,.06,ORO,a)


@modelo
def rover_tejon():
    caja(0,0,.395,1.47,.73,.22,GRAF)
    caja(-.08,0,.57,1.43,.79,.18,OLIVA)
    caja(-.53,0,.73,.51,.74,.17,ARENA)
    caja(-.53,0,.827,.44,.67,.033,AZUL)
    for i in (-1,1):
        for x in (-.68,0,.68):
            y=.59*i
            eje((x*.55,.27*i,.51),(x,y,.235),.045,META)
            eje((x,y-.105,.235),(x,y+.105,.235),.235,NEG,12)
            eje((x,y+.106*i,.235),(x,y+.12*i,.235),.15,GRIS,10)
            eje((x,y+.121*i,.235),(x,y+.14*i,.235),.083,ORO,8)
        caja(.722,i*.265,.54,.065,.13,.1,LUZ)
        caja(-.22,i*.366,.76,.048,.048,.4,META)
        caja(-.19,i*.366,.96,.16,.07,.07,ROJO)
    caja(.125,0,.699,.46,.54,.096,SOMBRA)
    caja(.05,0,.91,.1,.54,.4,GRAF)
    eje((.55,0,.58),(.55,0,1.24),.036,META)
    caja(.56,0,1.24,.19,.38,.16,ARENA)
    for i in (-1,1):
        eje((.65,.093*i,1.24),(.72,.093*i,1.24),.063,AZUL,8)
    eje((-.68,.24,.77),(-.68,.24,1.48),.016,META)
    caja(-.68,.24,1.49,.04,.04,.075,TUR)


@modelo
def lab_refugio():
    perfil(12,[(.22,1.15,GRAF),(.36,1.29,OLIVA),(.48,1.29,CREMA),(.67,1.24,ARENA),
        (1.67,1.24,CRISTAL),(1.98,1.24,GRAF),(2.05,1.33,ORO),(2.14,1.33,CREMA),
        (2.43,.89,META),(2.54,.6,GRAF)],fase=pi/12)
    for i in range(6):
        a=(i+.5)*pi/3
        eje((1.12*cos(a),1.12*sin(a),.58),(1.49*cos(a),1.49*sin(a),.07),.078,META)
        eje((1.49*cos(a),1.49*sin(a),0),(1.49*cos(a),1.49*sin(a),.08),.185,GRAF)
        caja(1.23*cos(a),1.23*sin(a),1.27,.14,.12,1.48,OLIVA,a)
    caja(1.23,0,1,.13,.76,1.45,GRAF)
    caja(1.32,0,1,.06,.65,1.33,OLIVA)
    caja(1.36,0,1.36,.05,.35,.26,CRISTAL)
    caja(1.38,0,1.74,.07,.6,.05,TUR)
    for i in range(3): caja(1.39+i*.14,0,.27-i*.11,.23,.74,.09,META)
    eje((0,0,2.52),(0,0,3.35),.034,META)
    eje((0,0,3.35),(0,0,3.47),.063,ROJO)


@modelo
def solar_alba():
    caja(0,0,.16,.74,.79,.32,GRAF)
    caja(0,0,.36,.67,.68,.15,ORO)
    eje((0,0,.41),(0,0,1.05),.09,META)
    eje((0,-1.92,.98),(0,1.92,.98),.047,OLIVA)
    for s in (-1,1):
        caja(0,1.08*s,1.04,1.24,1.82,.095,META)
        for i in range(4):
            for j in range(4):
                caja((j-1.5)*.298,(.41+i*.447)*s,1.101,.28,.424,.029,AZUL)
    caja(0,0,1.1,.23,.36,.15,TUR)


@modelo
def puerto_nexo():
    perfil(24,[(0,.625,META),(.045,.625,GRAF),(.067,.575,OLIVA),(.21,.575,META),
               (.24,.59,NEG),(.30,.59,ARENA),(.34,.55,GRAF),(.38,.51,META),
               (.44,.51,META),(.44,.40,NEG),(.36,.40,OLIVA),(.36,.35,OLIVA)],tapas=False)
    eje((0,0,.33),(0,0,.365),.359,GRIS,16)
    caja(0,0,.373,.40,.044,.017,NEG)
    caja(0,0,.38,.085,.19,.021,ORO)
    for i in range(8):
        a=tau*i/8
        caja(.575*cos(a),.575*sin(a),.135,.098,.19,.153,GRAF,a)
        caja(.624*cos(a),.624*sin(a),.148,.023,.129,.062,TUR if i%2 else ORO,a)
        caja(.50*cos(a),.50*sin(a),.398,.115,.087,.067,CREMA,a)


@modelo
def ala_delta():
    # Se modela de frente y se orienta a los ejes de vuelo al final.
    perfil(20,[(0,.625,META),(.13,.625,NEG),(.17,.61,GRAF),(.54,.62,OLIVA),
               (1.14,.624,ARENA),(1.2,.624,OLIVA),(4.33,.625,GRAF),
               (4.39,.625,ARENA),(4.68,.625,META),(4.8,.625,META)])
    for s in (-1,1):
        def panel(pol,c,y=-.09,g=.17):
            pol=[(x*s,z) for x,z in pol][::s]
            prisma(*[[(x,r,z) for x,z in pol] for r in (y+g,y)],c)

        # Flecha quebrada, borde de ataque, elevones y distintivo dividido.
        panel([(.36,.16),(2.3,.16),(4.1,.42),(4.1,1.14),(1.55,3.54),(.36,4.65)],OLIVA)
        panel([(.51,4.37),(4.1,.96),(4.1,1.14),(.51,4.53)],META,-.102,.184)
        panel([(.65,.16),(2.18,.16),(2.18,.56),(.65,.56)],GRAF,-.106,.198)
        panel([(2.26,.16),(3.86,.39),(3.86,.69),(2.26,.56)],GRIS,-.106,.198)
        panel([(3.86,.39),(4.1,.42),(4.1,1.14),(3.86,1.36)],ORO,-.114,.214)
        panel([(2.43,.95),(2.96,1.07),(2.43,1.58),(2.59,1.15)],CREMA,-.108,.02)
        panel([(.65,.65),(.99,.65),(.99,3.22),(.65,3.72)],GRAF,-.178,.32)
        # Derivas inclinadas gemelas con baliza y pilones de los Azor.
        perfil_cola=[(0,.35),(0,1.98),(1.21,.84),(1.21,.31)]
        prisma(*[[(s*(.87+.28*y+d),-y,z) for y,z in perfil_cola[::s]] for d in (-.055,.055)],GRAF)
        caja(s*1.21,-1.2,.57,.137,.073,.55,ROJO if s<0 else TUR)
        caja(s*2,.21,2.4,.09,.32,1.05,META)
        eje((s*1.16,.06,1.1),(s*1.16,1,1.1),.064,META,8)
        eje((s*.6,.08,1.7),(s*1.16,.78,1.1),.042,GRAF,6)
    caja(0,-.596,2.58,.33,.13,3.04,GRAF)
    caja(0,-.672,2.68,.084,.029,1.84,ARENA)
    eje((0,.58,4.3),(0,1,4.3),.065,META,8)
    for x,z in [(-1.16,1.1),(1.16,1.1),(0,4.3)]:
        eje((x-.093,1,z),(x+.093,1,z),.2,NEG,12)
        eje((x-.097,1,z),(x+.097,1,z),.098,META,8)
    # +Z proa, +Y dorsal. Los apoyos coinciden con avion_apoyo en avion.c.
    p.vertices[:]=[(-x,-y,z) for x,y,z in p.vertices]


@modelo
def jet_boreal():
    # La corona de escape arranca en Z=0, donde el motor mide la boca.
    perfil(20,[(.42,.155,NEG),(.17,.335,NEG),(0,.387,META),(0,.431,[GRAF,META]),
               (.34,.545,GRAF),(.40,.558,COBRE),(.44,.558,NEG),(.47,.58,GRAF),
               (.59,.602,OLIVA),(1.45,.624,ARENA),(1.52,.624,OLIVA),
               (1.69,.61,GRAF),(1.74,.625,META),(1.8,.625,NEG)],tapas=False)
    perfil(16,[(.29,.046,GRAF),(.456,.185,NEG),(.485,.4,NEG)])
    radial(8,.579,.522,.04,.113,.067,META,pi/8)
    # Conductos laterales con labios de aluminio y listones de admisión.
    for s in (-1,1):
        def caja_aire(x,r,a,z):
            return [(s*x+u*r,v*a,z) for u,v in
                    [(-1,-.7),(-.7,-1),(.7,-1),(1,-.7),(1,.7),(.7,1),(-.7,1),(-1,.7)]]
        prisma(caja_aire(.517,.065,.166,.557),caja_aire(.736,.205,.352,1.556),OSC)
        prisma(caja_aire(.736,.205,.352,1.546),caja_aire(.747,.21,.361,1.623),META)
        prisma(caja_aire(.747,.21,.361,1.62),caja_aire(.747,.17,.312,1.643),NEG)
        for i in (-1,0,1):
            caja(s*.755,i*.155,1.65,.3,.026,.023,GRAF)
        caja(s*.884,0,1.326,.085,.272,.072,ORO)
        caja(0,s*.619,1.017,.204,.043,.661,GRAF)
        caja(0,s*.646,1.181,.119,.018,.193,CREMA)


@modelo
def ala_milano():
    # La simetría radial del hangar gira la pieza 180°. Las dos caras
    # llevan el mismo acabado y el perfil tiene incidencia geométrica cero.
    def seccion(x,cola,morro,h):
        borde=cola+(morro-cola)*.68
        return [(x,y,z) for y,z in [(-.022,cola),(-h,borde),(-h*.6,morro-.145),
                                    (0,morro),(h*.6,morro-.145),(h,borde),(.022,cola)]]
    raiz=seccion(-.035,-1.8,1.8,.126)
    codo=seccion(1.97,-1.8,.565,.103)
    punta=seccion(3.9,-1.8,-.8,.064)
    # El contorno de la sección es horario desde +X.
    for a,b in [(raiz,codo),(codo,punta)]:
        prisma(a[::-1],b[::-1],OLIVA,[GRAF,OLIVA,OLIVA,META,META,OLIVA,OLIVA])
    for s in (-1,1):
        def paño(pol,y,c):
            prisma(*[[(x,s*r,z) for x,z in pol[::s]] for r in (y+.009,y)],c)
        paño([(.12,-1.78),(1.82,-1.78),(1.82,-1.412),(.12,-1.412)],.049,GRAF)
        paño([(1.89,-1.78),(3.63,-1.78),(3.63,-1.526),(1.89,-1.406)],.049,OSC)
        paño([(2.56,-1.28),(3.08,-1.28),(2.58,-.775),(2.714,-1.126)],.096,CREMA)
        paño([(2.98,-1.17),(3.12,-1.17),(2.841,-.885),(2.701,-.885)],.094,ORO)
    caja(.133,0,-.099,.267,.297,3.223,GRAF)
    caja(.145,0,.98,.276,.304,.083,ARENA)
    caja(3.788,0,-1.314,.219,.153,.928,ORO)
    caja(3.851,0,-1.51,.086,.165,.365,GRAF)
    caja(3.85,0,-1.513,.093,.173,.104,REF)


@modelo
def tren_lince():
    perfil(16,[(0,.625,META),(.045,.625,GRAF),(.086,.608,OLIVA),(.364,.608,GRAF),
               (.405,.625,META),(.45,.625,NEG)])
    # Antena dorsal de balizamiento sobre el anillo.
    caja(0,.61,.225,.264,.098,.281,OSC)
    eje((0,.637,.225),(0,1.037,.174),.071,GRAF,6,.037)
    caja(0,1.063,.17,.102,.083,.15,ORO)
    for s in (-1,1):
        caja(s*.591,-.217,.225,.198,.208,.354,GRAF)
        eje((s*.563,-.251,.225),(s*.941,-.892,.225),.086,META,8,.066)
        eje((s*.839,-.714,.225),(s*1.03,-1.15,.225),.057,GRIS,8)
        eje((s*.384,-.432,.141),(s*.908,-.891,.22),.037,OSC,6)
        eje((s*.685,-.479,.225),(s*.744,-.579,.225),.092,ORO,8)
        # Leva, neumático y buje. El contacto más bajo es Y=-1,35 m.
        def centro(x):
            return (s*x,-1.15,.225)
        eje(centro(.974),centro(1.236),.079,GRAF,8)
        eje(centro(1.057),centro(1.223),.20,NEG,16)
        eje(centro(1.051),centro(1.23),.113,META,12)
        eje(centro(1.042),centro(1.244),.061,OSC,8)
        eje(centro(1.24),centro(1.255),.033,ORO,6)


@modelo
def torre_luz():
    # La bancada gira sobre +X. El eje del emisor queda paralelo a +Z.
    def aro(i,j,r,q,c):
        eje((i,0,-.136),(j,0,-.136),r,c,12,q)
    aro(-.044,.092,.218,.221,GRAF)
    aro(.092,.123,.216,.216,ORO)
    aro(.123,.177,.212,.173,META)
    aro(.177,.225,.156,.132,NEG)
    def coraza(x,r,z):
        return [(x,u*r,z+v*r) for u,v in [(-1,-.6),(-.6,-1),(.6,-1),(1,-.6),
                                          (1,.63),(.45,1),(-.45,1),(-1,.63)]]
    prisma(coraza(.192,.186,-.154),coraza(.436,.219,-.166),OLIVA)
    prisma(coraza(.436,.219,-.166),coraza(.528,.139,-.159),GRAF)
    caja(.525,0,-.14,.032,.178,.176,ARENA)
    caja(.548,0,-.14,.031,.12,.086,CRISTAL)
    caja(.56,0,-.115,.015,.096,.018,REF)
    # Puerto frontal de luz, no lleva proyección ni animación en el GLB.
    perfil(12,[(.007,.103,NEG),(.078,.105,META),(.104,.086,GRAF),
               (.239,.076,OLIVA),(.276,.09,GRAF),(.336,.088,ORO),
               (.363,.082,GRAF),(.379,.076,NEG)],.36,0)
    eje((.36,0,.375),(.36,0,.385),.051,REF,10)
    for s in (-1,1):
        caja(.332,s*.177,-.038,.184,.073,.189,OSC)
        caja(.341,s*.177,.061,.118,.053,.019,TUR)
        caja(.348,s*.222,-.178,.115,.014,.078,CREMA)


if __name__=="__main__":
    pedidos=sys.argv[sys.argv.index('--')+1:] if '--' in sys.argv else list(serie)
    with (p.ROOT/'assets/lista.csv').open(encoding='utf-8',newline='') as h:
        fichas={f['id']:f for f in csv.DictReader(h)}
    for nombre in pedidos:
        setattr(p,nombre,serie[nombre])
        p.exportar(fichas[nombre])
