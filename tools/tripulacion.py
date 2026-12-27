"""Tripulación de Talos. Ambas figuras miran a +X y apoyan las botas en Z=0."""
from math import sin, cos, pi, tau
import piezas as p

NIEVE, TINTA, NARIZ, NEGRO = 'FFFAEC','10161F','F88A80','29232A'


def anillos(filas, n, fase=0, inclinaciones=None):
    """Secciones elípticas con centro desplazable y color por sector."""
    anillo=None
    for j,(x,y,z,rx,ry,c) in enumerate(filas):
        a=inclinaciones[j] if inclinaciones else 0
        sig=p.puntos([(x+rx*cos(t),y+ry*sin(t)*cos(a),z-ry*sin(t)*sin(a))
                      for t in (fase+i*tau/n for i in range(n))])
        if anillo is None:
            p.cara(sig[::-1],c,True)
        else:
            for i in range(n):
                color=c if isinstance(c,str) else c[i]
                p.cara([anillo[i-1],anillo[i],sig[i],sig[i-1]],color,True)
        anillo=sig
    p.cara(anillo,c if isinstance(c,str) else c[0],True)


def placa(x,y,z,contorno,c,pend=0):
    # Detalles muy pequeños, orientados hacia delante.
    ids=p.puntos([(x-pend*u,y+u,z+v) for u,v in contorno])
    p.cara(ids,c)


def disco(x,y,z,w,h,c,n=8,pend=0):
    placa(x,y,z,[(w*cos(i*tau/n),h*sin(i*tau/n)) for i in range(n)],c,pend)


def trazo(x,y,z,u,v,g,c,pend=0):
    a,b=-v*g/(u*u+v*v)**.5,u*g/(u*u+v*v)**.5
    placa(x,y,z,[(-a,-b),(u-a,v-b),(u+a,v+b),(a,b)],c,pend)


def gato(claro):
    cafe='E7AD70' if claro else 'B56332'
    otro='EDBA83' if claro else NEGRO
    uniforme='B29B69' if claro else '586747'
    casco='C6A971' if claro else '687C55'
    peto='625846' if claro else '36463A'
    borde='383330' if claro else '222E2C'
    cinta='1BAAAB' if claro else 'E75335'
    iris='329E9D' if claro else 'E99A36'
    # Cuerpo, cinturón y pañuelo.
    anillos([(0,0,.098,.079,.102,uniforme),(0,0,.174,.122,.153,uniforme),
             (0,0,.208,.125,.158,borde),(0,0,.31,.138,.169,peto),
             (0,0,.365,.106,.144,peto)],8)
    anillos([(0,0,.343,.142,.155,cinta),(.012,0,.371,.151,.173,cinta),
             (0,0,.407,.132,.146,cinta)],8)
    p.caja(-.144,0,.257,.107,.232,.203,borde)
    p.caja(-.197,0,.267,.036,.186,.143,uniforme)
    for s in (-1,1):
        anillos([(0,s*.081,.046,.069,.069,uniforme),(0,s*.081,.175,.082,.075,uniforme)],6)
        anillos([(.038,s*.085,0,.102,.071,TINTA),(.038,s*.085,.039,.106,.074,TINTA),
                 (.029,s*.085,.081,.099,.071,borde),(0,s*.085,.106,.069,.064,borde)],8,pi/8)
        anillos([(.049,s*.216,.144,.045,.045,TINTA),(.05,s*.216,.179,.067,.059,TINTA),
                 (.039,s*.211,.224,.061,.055,TINTA),(.034,s*.205,.25,.063,.06,borde),
                 (.01,s*.183,.313,.076,.073,uniforme),(0,s*.159,.35,.052,.054,uniforme)],6)
        p.caja(.131,s*.061,.232,.047,.107,.088,uniforme)
        trazo(.155,s*.061-.046,.247,.092,0,.009,peto)
        trazo(.156,s*.061-.009,.239,.018,0,.007,borde)
        trazo(.137,s*.085,.277,s*.026,.066,.017,borde)
        trazo(.088,s*.187,.304,s*.054,-.02,.009,cinta,s*.15)
    trazo(.15,-.055,.309,.11,0,.019,borde)
    for j in range(3):
        trazo(.151,-.038+j*.029,.301,.009,.016,.005,'FCE1AC')
    # Cola curvada con punta blanca.
    s=1 if claro else -1
    anillos([(-.083,.081*s,.121,.046,.042,cafe),(-.137,.167*s,.125,.046,.037,cafe),
             (-.133,.26*s,.138,.045,.039,cafe),(-.123,.337*s,.188,.041,.039,otro),
             (-.122,.351*s,.246,.039,.036,cafe),(-.127,.34*s,.292,.039,.037,NIEVE),
             (-.124,.335*s,.31,.022,.023,NIEVE)],6,
             inclinaciones=[s*a for a in (1.5,1.48,1.2,.56,0,-.17,-.17)])
    # Cabeza. Franja facial blanca y manchas asimétricas alrededor de los ojos.
    der=otro if not claro else NIEVE
    frente=[NIEVE,NIEVE,cafe,cafe,cafe,cafe,cafe,otro,otro,otro,otro,otro,der,der,der,der]
    bajo=frente.copy()
    for j in [2,3,14,15]:
        bajo[j]=NIEVE
    anillos([(.018,0,.379,.087,.119,NIEVE),(.028,0,.419,.158,.205,NIEVE),
             (.037,0,.492,.189,.244,bajo),(.036,0,.56,.196,.249,frente),
             (.026,0,.633,.175,.218,frente),(0,0,.691,.136,.156,cafe)],16)
    # Casco abierto, orejas con interior rosa y auriculares.
    anillos([(-.029,0,.574,.181,.244,borde),(-.034,0,.625,.228,.268,borde),
             (-.024,0,.654,.252,.272,casco),(-.035,0,.723,.207,.221,casco),
             (-.042,0,.761,.123,.149,casco)],12)
    for k in (-1,1):
        piel=cafe if k==1 else otro
        # Orejas en volumen con un segundo triángulo interno.
        pts=p.puntos([(.156,k*.082,.663),(.129,k*.239,.638),(.065,k*.215,.853),
                      (-.066,k*.119,.692),(-.047,k*.226,.657)])
        for ff in [(0,1,2),(2,1,4),(2,4,3),(2,3,0),(0,3,4,1)]:
            p.cara([pts[i] for i in ff],piel)
        q=[(.146,k*.127,.692),(.133,k*.214,.675),(.09,k*.204,.81)]
        p.cara(p.puntos(q if k>0 else q[::-1]),'F59B92')
        p.eje((-.014,k*.206,.532),(-.014,k*.271,.532),.087,borde,6)
        p.eje((-.014,k*.27,.532),(-.014,k*.293,.532),.069,casco,6)
        # Ojos grandes con iris y puntos de luz, no dependen de texturas.
        y=k*.105
        disco(.222,y,.532,.055,.062,TINTA,12,k*.38)
        disco(.224,y,.528,.047,.054,iris,12,k*.38)
        disco(.226,y,.539,.029,.048,'090E17',8,k*.38)
        disco(.233,y-.012,.561,.012,.013,'FFFFFF',7,k*.38)
        disco(.234,y+.016,.519,.005,.005,NIEVE,5,k*.38)
        # Constelación de tres pecas en cada sien de los felinos de Talos.
        for u,v,r in [(.171,.532,.009),(.186,.548,.006),(.19,.523,.005)]:
            disco(.193-(u-.171)*.85,k*u,v,r,r,'76FFE7' if claro else 'FFDA75',5,k*.85)
        # Mejillas, bigotes y boca.
        disco(.216,k*.123,.461,.024,.01,'FFB9A1',7,k*.52)
        for j in range(2):
            trazo(.216,k*.125,.478-j*.018,.123*k,.012-j*.028,.0035,'463638',k*.36)
        trazo(.231,0,.453,.019*k,-.011,.0037,'482F2D')
        trazo(.231,.019*k,.442,.017*k,.013,.0037,'482F2D')
    placa(.233,0,.47,[(-.021,.009),(0,-.01),(.021,.009),(0,.015)],'A64F49')
    trazo(.235,-.009,.478,.012,0,.0028,NARIZ)
    trazo(.233,0,.462,0,-.009,.0036,'482F2D')
    # Placa de rango en el frontal y micrófono de radio.
    p.caja(.204,0,.677,.053,.113,.072,borde)
    placa(.232,0,.68,[(-.037,.005),(0,-.016),(.037,.005),(.037,.019),(0,-.002),(-.037,.019)],'FFCF77')
    p.eje((.033,-.266,.519),(.16,-.219,.419),.009,TINTA,5)
    p.eje((.16,-.219,.419),(.215,-.112,.425),.009,TINTA,5)
    p.eje((.215,-.128,.425),(.215,-.084,.425),.021,borde,6)
