"""Biblioteca original de Space Emperor. Blender 4.5 en segundo plano.
blender -b --factory-startup --python-exit-code 1 -P tools/piezas.py [-- id ...]
"""
import bpy
import bmesh
import math
import sys
import csv
from math import sin, cos, tau, pi, sqrt
from mathutils import Vector
from mathutils.bvhtree import BVHTree
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
CREMA, SOMBRA, META, GRAF, NEG, ROJO, TUR, ORO, CRISTAL, REF, CLARO, TELA = (
    "F6F1DF", "BCC6C6", "728391", "354354", "172331", "F26B4E",
    "2FA6A0", "FFC16A", "144769", "6FD5D3", "FFFEF8", "DE483A")
vertices, faces, colores, lisas = [], [], [], []


def puntos(vs):
    idx = len(vertices)
    vertices.extend(vs)
    return list(range(idx, len(vertices)))


def cara(indices, color, lisa=False):
    faces.append(indices)
    colores.append(color)
    lisas.append(lisa)


def perfil(n, filas, x=0, y=0, fase=0, tapas=True):
    """Perfil de revolución de abajo arriba. Cada fila colorea el tramo que empieza."""
    anillos = []
    for z, r, *_ in filas:
        anillos.append(puntos([(x+r*cos(tau*i/n+fase), y+r*sin(tau*i/n+fase), z) for i in range(n)]))
    for j,(a,b) in enumerate(zip(anillos, anillos[1:])):
        c = filas[j][2]
        for i in range(n):
            cara([a[i-1], a[i], b[i], b[i-1]], c[i%len(c)] if isinstance(c,list) else c, True)
    if tapas:
        cara(anillos[0][::-1], filas[0][2] if isinstance(filas[0][2],str) else GRAF)
        cara(anillos[-1], filas[-1][2])


def eje(a,b,r,c,n=6,r2=None):
    a,b=Vector(a),Vector(b)
    v=(b-a).normalized()
    u=v.orthogonal().normalized()
    w=v.cross(u)
    rings=[puntos([p+rr*(u*cos(tau*i/n)+w*sin(tau*i/n)) for i in range(n)])
           for p,rr in [(a,r),(b,r if r2 is None else r2)]]
    q,t=rings
    for i in range(n):
        cara([q[i-1],q[i],t[i],t[i-1]],c,True)
    cara(q[::-1],c)
    cara(t,c)


def prisma(inf,sup,c,lados=None):
    # Dos contornos antihorarios vistos desde el exterior de la tapa superior.
    p,q=puntos(inf),puntos(sup)
    cara(p[::-1],c)
    cara(q,c)
    for i in range(len(p)):
        cara([p[i-1],p[i],q[i],q[i-1]], lados[i] if lados else c)


def caja(x,y,z,w,d,h,c,a=0):
    prisma(*[[(x+(.5*i*w*cos(a)-.5*j*d*sin(a)),y+(.5*i*w*sin(a)+.5*j*d*cos(a)),z+k*h*.5)
              for i,j in [(-1,-1),(1,-1),(1,1),(-1,1)]] for k in (-1,1)],c)


def radial(n,r,z,w,d,h,c,fase=0):
    for j in range(n):
        a=tau*j/n+fase
        caja(r*cos(a),r*sin(a),z,w,d,h,c,a)


def placa(contorno, radio, c, a=0, grosor=.012, pendiente=0):
    # El contorno se dibuja en el plano tangente al fuselaje, frente en -Y.
    def pt(x,z,b):
        r=radio+b-pendiente*z
        return (x*cos(a)+r*sin(a),x*sin(a)-r*cos(a),z)
    prisma(*[[pt(x,z,b) for x,z in contorno] for b in (0,grosor)],c)


def pluma(z,r,s,a=0,pend=0):
    for parte in [[(-.39,-.55),(-.11,.29),(.26,.64),(.32,.33),(-.13,-.17)],
                  [(-.22,-.53),(.33,.19),(.30,-.20),(.08,-.42)]]:
        placa([(u*s,z+v*s) for u,v in parte],r, TUR,a,.006,pend)


def cap_gorrion():
    perfil(24,[(0,.625,GRAF),(.057,.625,META),(.08,.607,ROJO),(.18,.578,CREMA),
               (.84,.382,SOMBRA),(.92,.35,TUR),(.973,.332,GRAF),(1.028,.3125,META),(1.05,.3125,NEG)])
    # Visera envolvente con marcos y reflejos de fabricación.
    for a in [-.58,0,.58]:
        for s,col,d in [(1,GRAF,.013),(.83,CRISTAL,.026)]:
            cont=[(u*s,.603+v*s) for u,v in [(-.096,-.12),(.096,-.12),(.133,-.08),(.092,.092),
                  (.065,.12),(-.065,.12),(-.092,.092),(-.133,-.08)]]
            placa(cont,.598+d*1.6,col,a,.029,.3)
        placa([(-.077,.658),(.074,.658),(.066,.679),(-.071,.679)],.666,REF,a,.006,.3)
    # Escotilla opuesta a la visera.
    for k,c in enumerate([GRAF,SOMBRA,CREMA]):
        s=1-.09*k
        placa([(u*s,.512+v*s) for u,v in [(-.155,-.266),(.155,-.266),(.207,-.21),(.153,.20),
              (.095,.266),(-.095,.266),(-.153,.20),(-.207,-.21)]],.625+.016*k,c,pi,.022,.298)
    caja(0,.571,.377,.154,.033,.036,GRAF)
    for r,c,y in [(.11,GRAF,.503),(.084,CRISTAL,.523)]:
        eje((0,y-.045,.611),(0,y,.628),r,c,12)
    radial(6,.579,.241,.039,.096,.073,META,pi/6)
    for a in [-pi/2,pi/2]:
        pluma(.56,.631,.325,a,.297)
        placa([(-.13,.324),(.13,.324),(.13,.356),(-.13,.356)],.628,GRAF,a,.01,.3)
    radial(4,.325,.996,.041,.087,.044,ORO,pi/4)
    caja(0,-.537,.355,.183,.022,.042,GRAF)
    caja(0,-.553,.355,.085,.012,.02,REF)


def para_punta():
    perfil(16,[(0,.3125,GRAF),(.046,.3125,META),(.068,.306,CREMA),(.198,.282,ROJO),
               (.327,.226,TELA),(.342,.217,ROJO),(.398,.189,CREMA),(.45,.15,SOMBRA)])
    radial(4,.293,.123,.039,.071,.11,GRAF,pi/4)
    radial(4,.316,.122,.009,.048,.048,ORO,pi/4)
    perfil(12,[(.449,.102,GRAF),(.45,.098,GRAF)])


def tanque(alto,largo):
    h=alto
    perfil(20,[(0,.625,GRAF),(.044,.625,META),(.078,.603,SOMBRA),(.109,.608,CREMA),
               (h-.36,.608,TUR if largo else ROJO),(h-.19,.608,CREMA),
               (h-.09,.608,META),(h-.045,.625,GRAF),(h,.625,NEG)])
    radial(8,.606,h-.275,.013,.077,.17,GRAF,pi/8)
    radial(4,.61,.145,.035,.126,.055,SOMBRA)
    for k in [-1,1]:
        caja(k*.615,0,(h-.08)*.5,.061,.084,h-.27,SOMBRA)
        caja(k*.649,0,(h-.08)*.5,.014,.024,h-.3,GRAF)
    pluma(.42*h,.609,.245 if largo else .182)
    for i in range(2 if largo else 1):
        caja(.14*i-.07*int(largo),.61,.39*h,.079,.014,.244,TUR if largo else ROJO)


def tanque_s1():
    tanque(.9,False)


def tanque_s2():
    tanque(1.8,True)


def solido_petardo():
    perfil(16,[(.192,.18,NEG),(.213,.395,GRAF),(.262,.54,META),(.351,.619,ROJO),
               (.455,.619,GRAF),(.515,.612,CREMA),(1.56,.612,ROJO),(1.78,.612,TELA),
               (1.84,.612,META),(1.95,.625,GRAF),(2,.625,GRAF)])
    perfil(14,[(.188,.152,NEG),(0,.372,META),(.057,.372,GRAF),(.22,.231,GRAF)],tapas=False)
    radial(8,.613,.424,.058,.116,.22,GRAF,pi/8)
    radial(4,.613,1.072,.066,.089,1.15,SOMBRA,pi/4)
    radial(4,.617,1.662,.017,.155,.195,CREMA)
    for i in range(3):
        caja(0,-.614,.747+i*.075,.236,.012,.038,GRAF)
    pluma(1.246,.614,.301)


def motor_yunque():
    # Campana hueca. El borde inferior se vuelve sobre sí mismo.
    perfil(20,[(.69,.097,NEG),(.44,.181,NEG),(0,.448,META),(0,.479,META),(.065,.479,GRAF),
               (.264,.396,META),(.286,.392,GRAF),(.505,.271,META),(.536,.258,GRAF),
               (.69,.164,ORO),(.772,.19,ROJO),(.887,.228,GRAF),(.917,.253,GRAF)],tapas=False)
    perfil(16,[(.68,.105,NEG),(.728,.125,GRAF),(.928,.282,META),(.984,.367,GRAF),
               (1.17,.392,SOMBRA),(1.364,.603,CREMA),(1.405,.625,ROJO),(1.461,.625,GRAF),(1.5,.625,NEG)])
    for i in range(4):
        a=pi*.25+i*pi*.5
        def p(r,z):
            return (r*cos(a),r*sin(a),z)
        eje(p(.264,.573),p(.495,1.307),.046,META)
        eje(p(.363,.88),p(.48,1.247),.077,GRAF)
    for k in (-1,1):
        eje((k*.303,0,.687),(k*.303,0,1.15),.14,TUR,10)
        eje((k*.305,0,.72),(k*.305,0,.773),.148,META,10)
        eje((k*.17,0,.599),(k*.303,0,.72),.048,ORO)
    radial(4,.519,1.292,.13,.129,.232,GRAF,pi/4)
    radial(4,.592,1.327,.057,.076,.065,ORO,pi/4)


def sep_s():
    perfil(16,[(0,.625,GRAF),(.039,.625,SOMBRA),(.06,.594,NEG),
               (.14,.594,SOMBRA),(.161,.625,GRAF),(.2,.625,GRAF)])
    radial(8,.62,.1,.047,.155,.144,ORO)
    radial(4,.617,.1,.055,.086,.084,ROJO,pi/8)


def sep_lateral():
    # Se apoya en el fuselaje (x=0) y sujeta el acelerador en x=.25.
    caja(.02,0,0,.04,.30,.88,GRAF)
    caja(.055,0,0,.05,.22,.78,SOMBRA)
    for s in (-1,1):
        eje((.06,0,.27*s),(.205,0,.27*s),.062,META,10)
        eje((.10,0,.27*s),(.135,0,.27*s),.078,ORO,10)
        caja(.12,.085*s,0,.10,.028,.70,GRAF)
        for z in (-.36,0,.36):
            caja(.176,.085*s,z,.026,.046,.09,ORO)
    caja(.105,0,0,.07,.10,.20,ROJO)
    caja(.142,0,0,.012,.066,.13,NEG)
    caja(.226,0,0,.048,.24,.84,CREMA)
    for z in (-.31,-.155,.155,.31):
        caja(.226,0,z,.052,.246,.045,GRAF)


def aleta():
    caja(.035,0,0,.07,.092,.998,GRAF)
    caja(.072,0,-.016,.031,.105,.914,SOMBRA)
    for a,b,w,q,c in [(0.081,.51,.034,.023,CREMA),(.51,.68,.023,.012,ROJO),(.68,.77,.012,.006,GRAF)]:
        def seg(x,d):
            lo=-.48+.056*x
            hi=.54-.92*x
            return [(x,-d,lo),(x,d,lo),(x,d,hi),(x,-d,hi)]
        prisma(seg(a,w),seg(b,q),c,[c,GRAF,c,SOMBRA])
    for s in [-1,1]:
        caja(.17,.034*s,-.319,.113,.005,.056,TUR)


def termometro():
    caja(.019,0,0,.038,.125,.3,GRAF)
    caja(.046,0,0,.025,.113,.26,CREMA)
    caja(.065,-.017,0,.014,.042,.216,META)
    caja(.074,-.017,-.049,.011,.021,.113,ROJO)
    for i in range(4):
        caja(.063,.029,i*.046-.074,.011,.021,.012,GRAF)
    eje((.07,-.017,-.092),(.083,-.017,-.092),.028,ROJO,8)

def para_abierto():
    # 12 gajos, costuras tensas y respiradero central.
    n=36
    rings=[]
    for z,r,f in [(6.48,3.54,.20),(7.21,3.51,.19),(8.16,2.77,.125),
                  (8.64,1.67,.075),(8.85,.61,.025),(8.86,.42,0)]:
        row=[]
        for i in range(n):
            dr=f if i%3 else 0
            row.append(((r+dr)*cos(tau*i/n),(r+dr)*sin(tau*i/n),z+dr*.55))
        rings.append(puntos(row))
    # La tela tiene un interior independiente para cámaras con descarte de caras.
    for interior in (False,True):
        if interior:
            rings=[puntos([(vertices[k][0]*.997,vertices[k][1]*.997,vertices[k][2]-.01)
                           for k in row]) for row in rings]
        for j,(a,b) in enumerate(zip(rings,rings[1:])):
            for i in range(n):
                g=((i-1)%n)//3
                col=[ROJO,CREMA,ROJO,CREMA,TUR,CREMA][g%6]
                ids=[a[i-1],a[i],b[i],b[i-1]]
                cara(ids[::-1] if interior else ids,GRAF if j==4 else col,True)
    for i in range(12):
        a=tau*i/12
        eje((0,0,.056),(3.54*cos(a),3.54*sin(a),6.5),.017,SOMBRA,3)
    perfil(8,[(0,.093,GRAF),(.135,.093,ORO),(.194,.068,META)])


def plataforma():
    # La física sitúa la base del vehículo a 1,20 m sobre el terreno.
    caja(0,0,-.83,26,26,2.38,META)
    caja(0,0,.382,24,24,.05,GRAF)
    radial(4,9,.423,5.5,.34,.04,ORO)
    radial(8,10.6,.426,.42,2.75,.05,CREMA,pi/8)
    inicio=len(vertices)
    perfil(24,[(-.61,4.91,GRAF),(-.32,4.91,META),(-.08,4.70,SOMBRA),(-.02,4.70,GRAF),
               (-.02,3.77,CREMA),(-.02,3.66,GRAF),(-.02,2.09,ORO),(-.02,1.94,META),
               (-.02,1.27,NEG),(0,1.16,NEG)])
    radial(12,4.375,.004,.293,.125,.043,ORO)
    radial(8,4.723,-.237,.373,.755,.466,GRAF,pi/8)
    radial(8,4.92,-.233,.023,.47,.108,REF,pi/8)
    for k in (-1,1):
        caja(k*2.85,0,0,.094,3.85,.025,CREMA)
        caja(k*3.86,0,.142,.368,.747,.327,GRAF)
        caja(k*3.86,0,.321,.37,.756,.072,ROJO)
    torre=len(vertices)
    # Pórtico a popa (+Y), reservado el hueco para los laterales pesados.
    for x in [-.82,.82]:
        for y in [2.77,3.91]:
            caja(x,y,5.045,.176,.176,10.11,META)
        for i in range(4):
            eje((x,2.77,2.45*i+.14),(x,3.91,2.45*i+2.55),.09,SOMBRA,4)
        caja(x,2.659,5,.075,.062,9.84,TUR)
    for i in range(5):
        h=.21+i*2.44
        caja(0,3.34,h,2.08,1.735,.204,GRAF)
        caja(0,2.449,h,2.072,.09,.147,ROJO)
        if i<4:
            eje((-.83,3.92,h),(.83,3.92,h+2.44),.088,META,4)
            eje((.83,3.92,h),(-.83,3.92,h+2.44),.088,META,4)
    for h in [4.78,7.23]:
        caja(0,2.163,h,1.08,1.01,.256,ORO)
        caja(0,1.663,h,.73,.106,.29,GRAF)
    caja(0,3.34,10.297,1.76,1.29,.515,CREMA)
    caja(0,2.677,10.328,1.48,.06,.24,CRISTAL)
    caja(0,3.34,10.649,1.98,1.55,.215,ROJO)
    eje((-.52,3.28,10.73),(-.52,3.28,12.531),.065,SOMBRA)
    eje((-.52,3.28,12.49),(-.52,3.28,12.69),.096,TELA)
    for i in range(inicio,len(vertices)):
        x,y,z=vertices[i]
        vertices[i]=(x,y+1.86,1.166+z*1.49) if i>=torre else (x,y,z+1.166)


def lineal(hexadecimal):
    return tuple(((v/255+.055)/1.055)**2.4 if v>10 else v/3294.6 for v in bytes.fromhex(hexadecimal))


def acabado(me, radio, suavizado=.77):
    bm=bmesh.new()
    bm.from_mesh(me)
    # Los perfiles abiertos ya tienen una orientación explícita, incluida la
    # segunda cara de la vela. Corregir solo los sólidos cerrados.
    pendientes=set(bm.faces)
    while pendientes:
        grupo={pendientes.pop()}
        cola=list(grupo)
        while cola:
            for e in cola.pop().edges:
                for f in e.link_faces:
                    if f in pendientes:
                        pendientes.remove(f)
                        grupo.add(f)
                        cola.append(f)
        if all(e.is_manifold for f in grupo for e in f.edges):
            bmesh.ops.recalc_face_normals(bm,faces=list(grupo))
    for e in bm.edges:
        e.smooth=e.is_manifold and e.calc_face_angle(0)<suavizado
    # Guardar el color de cada polígono antes de triangular.
    capa=bm.loops.layers.float_color.new("Color")
    for f in bm.faces:
        rgb=lineal(colores[f.index])
        for loop in f.loops:
            loop[capa]=(*rgb,1)
    bmesh.ops.triangulate(bm,faces=list(bm.faces))
    bm.to_mesh(me)
    bm.free()
    me.update()
    # Visibilidad hemisférica de corto alcance. No hay fuente de luz direccional.
    bvh=BVHTree.FromPolygons([v.co for v in me.vertices],[p.vertices[:] for p in me.polygons],all_triangles=True)
    if bpy.app.version<(4,1,0):
        # Hasta la 4.0 las aristas vivas solo cuentan con el suavizado automático.
        me.use_auto_smooth=True
        me.auto_smooth_angle=pi
        me.calc_normals_split()
        normals=[l.normal.copy() for l in me.loops]
    else:
        normals=[n.vector.copy() for n in me.corner_normals]
    colors=me.color_attributes["Color"].data
    cache={}
    for i,loop in enumerate(me.loops):
        normal=normals[i]
        key=(loop.vertex_index,tuple(round(q,4) for q in normal))
        if key not in cache:
            origen=me.vertices[loop.vertex_index].co+normal*(radio*.003)
            u=normal.orthogonal().normalized()
            v=normal.cross(u)
            occ=0
            for j in range(32):
                a=j*2.39996323
                b=(j+.5)/32
                ray=(u*cos(a)+v*sin(a))*sqrt(b)+normal*sqrt(1-b)
                dist=bvh.ray_cast(origen,ray,radio)[3]
                if dist is not None:
                    occ+=1-dist/radio
            cache[key]=1-.69*occ/32
        colors[i].color=(*[x*cache[key] for x in colors[i].color[:3]],1)
    me.color_attributes.active_color_index=0
    me.color_attributes.render_color_index=0


def exportar(f):
    nombre=f['id']
    bpy.ops.wm.read_factory_settings(use_empty=True)
    bpy.context.preferences.filepaths.save_version=0
    for lista in (vertices,faces,colores,lisas):
        lista.clear()
    globals()[nombre]()
    me=bpy.data.meshes.new(nombre)
    me.from_pydata(vertices,[],faces)
    for p,s in zip(me.polygons,lisas):
        p.use_smooth=s
    if nombre in ('piloto','piloto_arena'):
        acabado(me,.045,1.42)
    else:
        acabado(me,{'plataforma':.96,'termometro':.05,'para_abierto':.7}.get(nombre,.21))
    ob=bpy.data.objects.new(nombre,me)
    bpy.context.collection.objects.link(ob)
    ob.select_set(True)
    bpy.context.view_layer.objects.active=ob
    bpy.context.view_layer.update()
    # El espacio de trabajo de archivos puede guardar la carpeta personal
    # incluso al arrancar Blender con --factory-startup en segundo plano.
    for pantalla in bpy.data.screens:
        for area in pantalla.areas:
            for espacio in area.spaces:
                if espacio.type=='FILE_BROWSER' and espacio.params:
                    espacio.params.directory=b'/'*240
                    espacio.params.directory=b'//'
    for area in bpy.context.screen.areas:
        if area.type=='VIEW_3D':
            s=area.spaces.active
            s.overlay.show_overlays=False
            s.shading.color_type='VERTEX'
            s.region_3d.view_distance=max(ob.dimensions)*2.1
            s.region_3d.view_location=sum((Vector(p) for p in ob.bound_box),Vector())/8
            s.region_3d.view_rotation=Vector((-.5,1,-.28)).to_track_quat('-Z','Y')
    bpy.ops.wm.save_as_mainfile(filepath=str(ROOT/'assets/blend'/f'{nombre}.blend'),compress=True)
    color=dict(export_colors=True) if bpy.app.version<(4,2,0) else dict(export_vertex_color='ACTIVE',export_active_vertex_color_when_no_material=True)
    bpy.ops.export_scene.gltf(filepath=str(ROOT/'assets/modelos'/f'{nombre}.glb'),export_format='GLB',
        use_selection=True,export_yup=True,export_normals=True,export_materials='NONE',export_texcoords=False,**color)


if __name__=="__main__":
    pedidos=sys.argv[sys.argv.index('--')+1:] if '--' in sys.argv else []
    with (ROOT/'assets/lista.csv').open(encoding='utf-8',newline='') as h:
        for f in csv.DictReader(h):
            if f['prioridad']=='1' and (not pedidos or f['id'] in pedidos):
                exportar(f)
