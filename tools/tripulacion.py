"""Trajes presurizados de Talos. Frente a +X, suelas en Z=0."""
from math import sin, cos, pi, tau
import piezas as p

GOMA, ACERO, NIEVE, VIDRIO = '17212D','A4B5BB','F4F2DE','16354C'


def anillos(filas, n=8, fase=0):
    previo=None
    for x,y,z,rx,ry,c in filas:
        sig=p.puntos([(x+rx*cos(fase+i*tau/n),y+ry*sin(fase+i*tau/n),z) for i in range(n)])
        if previo is None:
            p.cara(sig[::-1],c,True)
        else:
            for i in range(n):
                p.cara([previo[i-1],previo[i],sig[i],sig[i-1]],c,True)
        previo=sig
    p.cara(previo,c,True)


def placa(x,y,z,contorno,c,pend=0):
    p.cara(p.puntos([(x-pend*u,y+u,z+v) for u,v in contorno]),c)


def disco(x,y,z,w,h,c,n=8,pend=0):
    placa(x,y,z,[(w*cos(i*tau/n),h*sin(i*tau/n)) for i in range(n)],c,pend)


def trazo(x,y,z,u,v,g,c,pend=0):
    a,b=-v*g/(u*u+v*v)**.5,u*g/(u*u+v*v)**.5
    placa(x,y,z,[(-a,-b),(u-a,v-b),(u+a,v+b),(a,b)],c,pend)


def visor(claro, casco, marca):
    # La cara y el aro comparten el perfil curvo del visor. Los reflejos se
    # dibujan en la propia geometría para la pasada opaca del motor de Vita.
    gris='FFF7E8' if claro else 'A4A6A9'
    cafe='E7AD70' if claro else 'B56332'
    otro='EDBA83' if claro else '24232A'
    iris='329E9D' if claro else 'E99A36'
    def x(y,z):
        return .25-1.99*y*y-1.42*(z-.74)**2
    n=16
    def curva(a):
        return (1 if a>=0 else -1)*abs(a)**.78
    def aro(w,h,d):
        punto=[]
        for i in range(n):
            t=tau*i/n
            y,z=w*curva(cos(t)),.747+h*curva(sin(t))
            punto.append((x(y,z)+d,y,z))
        return p.puntos(punto)
    def unir(a,b,c):
        for i in range(n):
            p.cara([a[i-1],b[i-1],b[i],a[i]],c if isinstance(c,str) else c[i],True)
    cara=[cafe,cafe,cafe,cafe,gris,gris,otro,otro,otro,otro,otro,gris,gris,gris,gris,cafe]
    if claro:
        cara[8:11]=[gris]*3
    interior=aro(.068,.056,0)
    p.cara(interior,gris,True)
    for w,h,d,c in [(.156,.112,0,cara),(.177,.133,-.006,VIDRIO),(.19,.146,.008,GOMA),
                    (.21,.163,.012,casco),(.222,.178,-.042,casco)]:
        exterior=aro(w,h,d)
        unir(interior,exterior,c)
        interior=exterior
    for s in (-1,1):
        # Ojo almendrado, pupila vertical y ceño bajo.
        def detalle(y,z,pts,color,d=.005):
            q=[(x(s*(y+u),z+v)+d,s*(y+u),z+v) for u,v in pts]
            p.cara(p.puntos(q if s>0 else q[::-1]),color)
        y,z=.079,.747
        detalle(y,z,[(-.043,0),(-.019,-.026),(.014,-.029),(.043,-.004),(.049,.028),(.002,.024)],'0B1722',.009)
        disco(x(y,z)+.013,s*y,z,.026,.023,iris,10,s*.32)
        disco(x(y,z)+.015,s*y,z,.008,.024,'09121E',6,s*.32)
        disco(x(y,z)+.018,s*y-.008,z+.01,.0045,.0045,'FAFFFF',5,s*.32)
        detalle(y,z,[(-.047,.001),(.044,.022),(.056,.041),(.02,.04),(-.044,.012)],'272A32',.018)
        for u,v in [(.051,-.017),(.058,-.004),(.042,-.03)]:
            disco(x(y+u,z+v)+.007,s*(y+u),z+v,.004,.004,'62DAD4' if claro else 'FFC459',5,s*.5)
        trazo(.253,0,.683,s*.031,-.004,.003,'312B30',s*.06)
        for j in range(2):
            detalle(.068,.693-j*.012,[(0,0),(.057,.009-j*.015),(.055,.014-j*.015),(0,.004)],'40383D',.007)
        # Reflejos fríos en los bordes del cristal.
        detalle(0,0,[(.153,.768),(.159,.797),(.124,.842),(.091,.858),(.12,.859),(.154,.832),(.17,.79)],'73B4C6',.018)
        detalle(0,0,[(.154,.703),(.163,.717),(.169,.732),(.165,.703)],'407995',.018)
    placa(.256,0,.706,[(-.022,.008),(0,-.012),(.022,.008),(0,.013)],'49343C')
    trazo(.255,0,.697,0,-.015,.0026,'322831')
    # Cierre frontal y banda de identificación.
    placa(.242,0,.591,[(-.07,.008),(-.05,-.023),(.05,-.023),(.07,.008)],GOMA)
    for j in (-1,0,1):
        trazo(.244,j*.029-.009,.585,.018,0,.003,ACERO)
    trazo(.239,-.048,.899,.096,0,.009,marca)


def gato(claro):
    traje='B0976C' if claro else '576849'
    casco='DFCFAB' if claro else '859070'
    tela='6E5B45' if claro else '38483D'
    marca='1BAAAB' if claro else 'E75335'
    # Cuerpo, cinturón, mochila de oxígeno y collar estanco.
    anillos([(0,0,.192,.086,.117,tela),(0,0,.28,.112,.148,tela),
             (0,0,.32,.115,.149,GOMA),(0,0,.454,.136,.181,traje),
             (0,0,.504,.099,.131,traje)])
    p.caja(-.144,0,.394,.153,.283,.307,GOMA)
    p.caja(-.21,0,.407,.085,.244,.268,traje)
    anillos([(0,0,.484,.133,.146,GOMA),(0,0,.521,.169,.18,GOMA),
             (0,0,.548,.168,.182,ACERO),(0,0,.573,.149,.158,GOMA)])
    for s in (-1,1):
        anillos([(0,s*.088,.073,.068,.066,traje),(0,s*.088,.134,.079,.077,traje),
                 (0,s*.085,.172,.07,.07,GOMA),(0,s*.082,.245,.087,.08,traje)],6)
        anillos([(.036,s*.088,0,.117,.081,GOMA),(.036,s*.088,.043,.115,.079,GOMA),
                 (.029,s*.088,.087,.105,.076,tela),(0,s*.088,.113,.067,.067,tela)],8,pi/8)
        trazo(.086,s*.089-.039,.174,.078,0,.029,casco)
        trazo(.09,s*.089-.029,.18,.058,0,.004,tela)
        anillos([(.047,s*.223,.202,.045,.043,GOMA),(.063,s*.224,.249,.075,.061,GOMA),
                 (.043,s*.222,.289,.067,.06,GOMA),(.034,s*.216,.315,.073,.066,ACERO),
                 (.02,s*.208,.377,.073,.067,traje),(.01,s*.196,.409,.068,.061,tela),
                 (0,s*.19,.458,.084,.08,casco),(0,s*.164,.503,.051,.056,casco)],6)
        trazo(.089,s*.175,.46,s*.056,-.021,.01,marca,s*.11)
        trazo(.136,s*.083,.331,s*.041,.146,.018,GOMA)
        trazo(.138,s*.1,.406,s*.01,.034,.014,ACERO)
        disco(.133,s*.072,.297,.029,.029,ACERO,6)
        disco(.136,s*.072,.297,.019,.019,GOMA,6)
        disco(.138,s*.072,.297,.011,.011,marca,6)
    # Consola pectoral e indicadores de presión.
    p.caja(.137,0,.404,.058,.151,.117,GOMA)
    trazo(.168,-.064,.42,.128,0,.022,VIDRIO)
    trazo(.17,-.053,.421,.065,0,.005,'7BE5DE')
    for j in range(4):
        trazo(.17,-.059+j*.032,.374,.021,0,.008,marca if j==0 else ACERO)
    # Casco, orejeras blindadas y conectores laterales.
    anillos([(-.018,0,.532,.132,.154,tela),(-.03,0,.592,.19,.207,casco),
             (-.042,0,.733,.219,.239,casco),(-.024,0,.85,.209,.226,casco),
             (-.013,0,.927,.163,.179,casco),(0,0,.965,.092,.097,casco)],10)
    for k in (-1,1):
        pts=p.puntos([(.123,k*.08,.897),(.098,k*.214,.853),(.042,k*.192,1.043),
                      (-.118,k*.105,.884),(-.103,k*.211,.853)])
        for ff in [(0,1,2),(2,1,4),(2,4,3),(2,3,0),(0,3,4,1)]:
            p.cara([pts[i] for i in ff],casco)
        q=[(.113,k*.122,.909),(.103,k*.193,.886),(.067,k*.183,1.001)]
        p.cara(p.puntos(q if k>0 else q[::-1]),tela)
        trazo(.104,k*.153,.916,k*.03,-.008,.005,marca)
        p.eje((-.014,k*.201,.712),(-.014,k*.254,.712),.094,GOMA,6)
        p.eje((-.014,k*.253,.712),(-.014,k*.269,.712),.071,ACERO,6)
    visor(claro,casco,marca)
