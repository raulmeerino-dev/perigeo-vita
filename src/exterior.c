#include "nexo.h"
/* Actividad extravehicular. El vehículo y la flota avanzan en vuelo.c.
   En órbita el traje tiene su propio estado inercial. En superficie se usa
   la dirección planetocéntrica fija para que el terreno gire con la base. */
#include "juego.h"
#include "exterior.h"
#include "operaciones.h"

static struct {
    int piloto,espacio,rover,recoge,menu,sel;
    int libre,sujeto,freno;
    V3 r,v,u,desplazamiento;
    double rumbo,dist;
    float velocidad,reserva,paso,rueda;
    Vista cam;
} e;
static const char *modelo_ex[]={"","rover_tejon","lab_refugio","solar_alba"};
static const char *nombres[]={"","Rover Tejón","Laboratorio Refugio","Generador Alba"};
static double radio(void) { return cuerpos[act.cuerpo].radio; }
static V3 local(V3 up,double ang)
{
    V3 este=norm(v3(-up.y,up.x,0));
    return add(mul(este,cos(ang)),mul(cross(up,este),sin(ang)));
}
static V3 pisar(int c,V3 u,double t)
{
    return mul(a_inercial(c,u,t),cuerpos[c].radio+suelo(c,u));
}
static V3 base_nave(void) { return a_fijo(act.cuerpo,norm(act.r),pa.t); }
static V3 puerta(void)
{
    const Geo *g=nave_geo(&act.v);
    V3 centro; nave_inercia(&act.v,&centro,NULL);
    for (int j=0;j<g->ni;j++) {
        const Inst *i=g->in+j;
        const Pieza *p=piezas+act.v.h[i->g].p;
        if (p->tripu) return add(act.r,qrot(act.q,sub(v3(i->x+p->db*.5,i->y,i->z+p->alto*.47),centro)));
    }
    return act.r;
}
static double distancia(V3 a,V3 b) { return len(sub(a,b))*radio(); }
static int cerca(int tipo,V3 u,double limite)
{
    int id=-1;
    for (int i=0;i<NPUESTOS;i++) {
        Puesto *p=pa.puestos+i;
        if (!p->tipo || p->cuerpo!=act.cuerpo || (tipo && p->tipo!=tipo)) continue;
        double d=distancia(u,p->suelo);
        if (d<limite) { limite=d; id=i; }
    }
    return id;
}
int eva_activa(void) { return e.piloto!=0; }
int eva_permitida(void)
{
    if (!act.piloto[0] || act.empuje>0 || op_en_curso() || !nave_tripu(&act.v)) return 0;
    if (act.estado==S_POSADA) return !es_agua(act.cuerpo,base_nave());
    if (!barco_en_railes(&act)) return 0;
    const Cuerpo *c=cuerpos+act.cuerpo;
    Orbita o=orbita(c->mu,act.r,act.vel);
    return o.e<1 && o.pe>c->radio+fmax(6000,c->atm) && o.ap<c->soi;
}
void eva_fin(void) { memset(&e,0,sizeof e); e.rover=-1; }
void eva_salir(int piloto)
{
    eva_fin(); e.piloto=piloto; e.espacio=act.estado==S_VUELO;
    act.gas=0; act.sas=SAS_FIJO; act.qsas=act.q;
    e.reserva=100;
    if (e.espacio) {
        faro(FARO_EVA);
        V3 lado=qrot(act.q,v3(1,0,0));
        e.r=mad(puerta(),lado,1.3);
        e.v=add(act.vel,cross(qrot(act.q,act.w),sub(e.r,act.r)));
        /* Se sale con la velocidad de la escotilla, sin patada lateral. */
        e.desplazamiento=sub(e.r,puerta());
        e.sujeto=1;
        V3 up=norm(e.r);
        e.cam.giro=atan2(dot(lado,local(up,M_PI/2)),dot(lado,local(up,0)))+M_PI+.58;
        e.cam.alza=.12+acos(clampd(radio()/len(e.r),0,1))*.68;
        e.cam.dist=3.5f;
    } else {
        V3 u=base_nave();
        e.u=norm(mad(u,local(u,0),5/radio()));
        e.r=pisar(act.cuerpo,e.u,pa.t);
        e.cam=(Vista){2.25f,.31f,4.2f};
    }
    e.rumbo=e.cam.giro+M_PI;
    avisos_fuera(); sonido(SO_ACEPTAR);
}
static void espacio(float dt)
{
    V3 up=norm(e.r),frente=local(up,e.cam.giro),der=cross(frente,up);
    V3 dir=add(mul(frente,-en.ly),mul(der,en.lx));
    dir=mad(dir,up,!!(en.pul&B_R)-!!(en.pul&B_L));
    if (!e.recoge && e.reserva>0 && ((en.nue&B_TRI) || toque_breve(362,439,236,51))) {
        e.libre=!e.libre;
        e.sujeto=0;
    }
    if ((en.nue&B_CUAD) || toque_breve(14,439,218,51)) {
        e.recoge=!e.recoge;
        e.sujeto=0;
    }
    V3 a=v3(0,0,0);
    int maniobra=len(dir)>.16 && e.reserva>0;
    if (maniobra) {
        a=mul(dir,fmin(1.6,e.reserva/(2*dt))/fmax(1,len(dir)));
        e.reserva=fmaxf(0,e.reserva-len(a)*dt*2);
        e.recoge=e.sujeto=0;
    }
    /* La nave ya está en t+dt. Comparamos ambos estados en ese instante. */
    e.v=mad(e.v,a,.5*dt);
    kepler(cuerpos[act.cuerpo].mu,e.r,e.v,dt,&e.r,&e.v);
    e.v=mad(e.v,a,.5*dt);
    V3 ancla=puerta(),d=sub(ancla,e.r);
    V3 puerta_v=add(act.vel,cross(qrot(act.q,act.w),sub(ancla,act.r)));
    V3 relativa=sub(e.v,puerta_v);
    if (e.recoge || len(d)>45) {
        e.recoge=1; e.sujeto=0;
        V3 correccion=sub(mul(d,.8),mul(relativa,1.8));
        e.v=mad(e.v,correccion,dt*fmin(1,3.4/fmax(1,len(correccion))));
    } else if (!maniobra && !e.libre && e.reserva>0) {
        /* Frenar con el traje antes de fijar la separación. No regresar
           a la posición que ocupaba el piloto al soltar el stick. */
        if (!e.sujeto && len(relativa)<.015) {
            e.desplazamiento=mul(d,-1);
            e.sujeto=1;
        }
        V3 dv=mul(relativa,-1);
        if (e.sujeto) dv=mad(dv,add(d,e.desplazamiento),.9);
        double limite=fmin(1.6*dt,e.reserva*.5);
        dv=mul(dv,fmin(1,limite/fmax(1.e-12,len(dv))));
        e.v=add(e.v,dv);
        e.reserva=fmaxf(0,e.reserva-2*len(dv));
    }
    e.dist=len(d);
    if (e.dist<.58) {
        e.r=mad(ancla,norm(d),-.58); e.v=puerta_v;
        e.sujeto=0; e.dist=.58;
    }
    e.velocidad=len(sub(e.v,puerta_v));
}
static int bodega(int tipo)
{
    for (int i=0;i<act.v.n;i++) if (act.v.h[i].p==P_PIONERA && !(act.v.h[i].est&(16<<tipo))) return i;
    return -1;
}
static V3 emplazamiento(void) { return norm(mad(e.u,local(e.u,e.cam.giro),3.3/radio())); }
static void montar(int tipo)
{
    int i=bodega(tipo);
    if (i<0) { aviso(ORO_,"Necesitas una bodega Pionera con este módulo"); return; }
    if (e.dist>35) { aviso(ORO_,"Acércate a la nave a menos de 35 m"); return; }
    V3 u=emplazamiento();
    if (distancia(u,base_nave())<3 || cerca(0,u,3.9)>=0 || es_agua(act.cuerpo,u)) {
        aviso(ORO_,"Busca un lugar despejado"); return;
    }
    for (int j=0;j<4;j++) {
        V3 v=norm(mad(u,local(u,j*M_PI/2),1.4/radio()));
        if (fabs(suelo(act.cuerpo,u)-suelo(act.cuerpo,v))>.42) { aviso(ORO_,"Pendiente excesiva"); return; }
    }
    for (int j=0;j<NPUESTOS;j++) if (!pa.puestos[j].tipo) {
        pa.puestos[j]=(Puesto){u,e.cam.giro+M_PI,tipo,act.cuerpo,100,0};
        barco_descargar(&act,i,16<<tipo);
        e.menu=0; sonido(SO_PIEZA); aviso(TURQ_,"%s en superficie",nombres[tipo]); return;
    }
    aviso(ORO_,"Límite de módulos de superficie");
}
static int alimentado(V3 u,double limite)
{
    int i=cerca(EX_SOL,u,limite);
    if (i<0) return 0;
    V3 rayos=norm(mul(cuerpo_abs(act.cuerpo,pa.t),-1));
    return dot(a_inercial(act.cuerpo,pa.puestos[i].suelo,pa.t),rayos)>0;
}
static void campo(void)
{
    const char *op[]={"Montar rover Tejón","Montar laboratorio","Montar generador","Tomar muestra","Analizar en laboratorio"};
    e.sel=menu_mover(e.sel,LEN(op));
    int acepta=en.nue&B_CRUZ;
    for (int i=0;i<LEN(op);i++) if (tocado(618,158+49*i,317,46)) { e.sel=i; acepta=1; }
    if (!acepta) return;
    if (e.sel<3) { montar(e.sel+1); return; }
    if (e.sel==3) {
        char msg[168]; V3 r=act.r; act.r=pisar(act.cuerpo,e.u,pa.t);
        int ok=experimentar(&act,pa.t,1,msg,sizeof msg);
        act.r=r; aviso(ok?TURQ_:ORO_,"%s",msg); if (ok) { e.menu=0; sonido(SO_CIENCIA); }
        return;
    }
    int lab=cerca(EX_LAB,e.u,4);
    if (lab<0) { aviso(ORO_,"Acércate al laboratorio"); return; }
    Puesto *p=pa.puestos+lab;
    if (p->analizado) { aviso(ORO_,"Estudio ya completado"); return; }
    if (cerca(EX_SOL,p->suelo,16)<0) { aviso(ORO_,"Monta un generador a menos de 16 m"); return; }
    if (!alimentado(p->suelo,16)) { aviso(ORO_,"Espera a que amanezca"); return; }
    for (int i=0;i<act.nexp;i++) if (act.dat[i].exp==1 && act.dat[i].cuerpo==act.cuerpo && !(act.enviados>>i&1)) {
        if (act.cuerpo==GUIJA) faro(FARO_LAB);
        p->analizado=1; pa.ciencia+=act.cuerpo==GUIJA?35:10;
        act.enviados|=1u<<i;
        aviso(TURQ_,"Análisis terminado   +%d ciencia",act.cuerpo==GUIJA?35:10);
        sonido(SO_CIENCIA); e.menu=0; return;
    }
    aviso(ORO_,"Recoge una muestra local");
}
static void superficie(float dt)
{
    if (e.rover<0) e.velocidad=0;
    if (e.rover<0 && (en.nue&B_TRI || tocado(14,439,218,51))) { e.menu=!e.menu; return; }
    if (e.menu) {
        if (en.nue&B_CIRC || tocado(618,411,317,43)) e.menu=0; else campo();
        return;
    }
    if (en.nue&B_CRUZ || tocado(382,439,195,51)) {
        if (e.rover>=0) {
            if (fabs(e.velocidad)>1) { aviso(ORO_,"Frena antes de bajar"); return; }
            e.u=norm(mad(e.u,local(e.u,e.rumbo+M_PI/2),1.45/radio()));
            e.rover=-1; e.cam.dist=3.8; e.velocidad=0;
        } else {
            e.rover=cerca(EX_ROVER,e.u,4.2);
            if (e.rover<0) { aviso(ORO_,"Acércate a un rover"); return; }
            Puesto *p=pa.puestos+e.rover; e.u=p->suelo; e.rumbo=p->rumbo;
            e.velocidad=0; e.freno=1; e.cam.giro=e.rumbo; e.cam.dist=5.9;
        }
    }
    V3 dir;
    if (e.rover<0) {
        V3 f=local(e.u,e.cam.giro); dir=add(mul(f,-en.ly),mul(cross(f,e.u),en.lx));
        e.velocidad=len(dir)>.16?fmin(1,len(dir))*2.35:0;
        if (e.velocidad>0) e.rumbo=e.cam.giro+atan2(-en.lx,-en.ly);
        dir=norm(dir);
    } else {
        Puesto *p=pa.puestos+e.rover;
        double g=cuerpos[act.cuerpo].mu/(radio()*radio()),v=e.velocidad;
        double giro=-(fabsf(en.lx)>.12f?en.lx:0)*clampd(v*.38,-1.3,1.3)*dt;
        e.rumbo+=giro; e.cam.giro+=giro;
        dir=local(e.u,e.rumbo);
        V3 delante=norm(mad(e.u,dir,1/radio()));
        double pendiente=suelo(act.cuerpo,delante)-suelo(act.cuerpo,e.u);
        double mando=fabsf(en.ly)>.16f?-en.ly:0;
        if (mando) e.freno=0;
        if ((en.pul&B_CUAD) || (en.toque==1 && origen(14,439,218,51))) e.freno=1;
        double fuerza=p->bateria>0 && !e.freno?mando*fmin(3,g*.85):0;
        v+=(fuerza-g*clampd(pendiente,-.6,.6)-.012*v*fabs(v))*dt;
        double freno=dt*(e.freno?6:.14);
        e.velocidad=clampd(copysign(fmax(0,fabs(v)-freno),v),-5,13);
        p->bateria=clampf(p->bateria-dt*(fabs(fuerza)*.15+.022)+(alimentado(e.u,12)?dt*9:0),0,100);
        p->rumbo=e.rumbo;
    }
    V3 u=norm(mad(e.u,dir,e.velocidad*dt/radio()));
    int bloqueado=es_agua(act.cuerpo,u) || distancia(u,base_nave())<1.6;
    if (cerca(EX_LAB,u,e.rover>=0?2.2:1.55)>=0 || cerca(EX_SOL,u,e.rover>=0?1.8:.65)>=0) bloqueado=1;
    if (bloqueado) e.velocidad=0; else e.u=u;
    if (e.rover>=0) {
        pa.puestos[e.rover].suelo=e.u;
        e.rueda=fmodf(e.rueda+e.velocidad*dt/.235f,2*M_PI);
    } else e.paso=fmodf(e.paso+e.velocidad*dt*5.7f,2*M_PI);
}
int eva_paso(float dt)
{
    if (act.estado==S_PERDIDA || (act.estado==S_VUELO)!=e.espacio || !act.piloto[0]) { eva_fin(); return 0; }
    if (dt<=0) return 0;
    float rx=fabsf(en.rx)>.10f?en.rx:0,ry=fabsf(en.ry)>.10f?en.ry:0;
    e.cam.giro-=rx*dt*2.35f+gesto.dx;
    e.cam.alza=clampf(e.cam.alza+ry*dt*1.6f+gesto.dy,e.espacio?-1.35f:.12f,1.38f);
    if (en.toque>1) e.cam.dist=clampf(e.cam.dist*expf(-en.pellizco*.006f),2,17);
    int volver=!e.menu && (en.nue&B_CIRC || tocado(727,439,219,51));
    if (e.espacio) espacio(dt);
    else {
        superficie(dt);
        /* La superficie sigue girando mientras se consulta Expedición. */
        e.r=pisar(act.cuerpo,e.u,pa.t);
        e.dist=distancia(e.u,base_nave());
    }
    if (volver) {
        if (e.rover>=0) aviso(ORO_,"Baja del rover primero");
        else if (e.dist>(e.espacio?2.4:6)) aviso(ORO_,"Acércate a la nave");
        else if (e.espacio && e.velocidad>1.8) aviso(ORO_,"Reduce la velocidad relativa");
        else { eva_fin(); sonido(SO_ACEPTAR); return 1; }
    }
    return 0;
}
V3 eva_foco(void) { return e.espacio?e.r:mad(e.r,norm(e.r),e.rover>=0?.72:.51); }
Vista eva_camara(void) { return e.cam; }
static float mx,my,cx,cy;
static int visible;
/* Sombra de contacto en el plano tangente de cada módulo. */
static void contacto(const Cam *cam,V3 r,V3 x,V3 y,double a,double b,u32 color)
{
    if (len(r)>120) return;
    VC *v=plat_cuadro(48*sizeof *v); if (!v) return;
    V3 p=mul(mad(r,cross(x,y),.04),.998);
    for (int i=0;i<16;i++) {
        v[3*i]=(VC){p.x,p.y,p.z,color};
        for (int j=0;j<2;j++) {
            double ang=(i+j)*M_PI/8;
            V3 q=mad(mad(p,x,a*cos(ang)),y,b*sin(ang));
            v[3*i+j+1]=(VC){q.x,q.y,q.z,0};
        }
    }
    plat_estado(1,0,0); plat_color(&cam->vp,v,NULL,48); plat_estado(1,1,0);
}
/* Transformaciones locales sobre una copia de la malla, sin alterar los
   modelos usados por los demás vehículos ni las miniaturas del hangar. */
static void movil(int id,M4 *m,const Cam *cam,Luz luz,int ruedas)
{
    if (id<0) return;
    Modelo o=modelos[id];
    float *p=plat_cuadro(o.nv*3*sizeof(float));
    if (!p) { modelo_dib(id,m,cam,&luz); return; }
    memcpy(p,o.pos,o.nv*3*sizeof(float)); o.pos=p;
    float ang=ruedas?e.rueda:e.rover>=0?-1.14f:.64f*sinf(e.paso);
    float c=cosf(ang),s=sinf(ang);
    for (int i=0;i<o.nv;i++,p+=3) {
        if (ruedas && (fabsf(p[1])<.48f || p[2]>.475f)) continue;
        if (!ruedas && (p[2]>.24f || fabsf(p[1])>.168f)) continue;
        float x=ruedas?roundf(p[0]/.68f)*.68f:0;
        float y=p[1]>0 || ruedas || e.rover>=0?s:-s;
        float u=p[0]-x,v=p[2]-.235f;
        p[0]=x+u*c+v*y; p[2]=.235f+v*c-u*y;
    }
    malla_dib(&o,m,cam,&luz);
}
void eva_dib(const Barco *b,const Cam *cam,V3 pos,Luz luz,double t)
{
    for (int i=0;i<NPUESTOS;i++) {
        const Puesto *p=pa.puestos+i;
        if (!p->tipo || p->cuerpo!=b->cuerpo) continue;
        V3 u=a_inercial(p->cuerpo,p->suelo,t);
        if (len(sub(mul(u,cuerpos[p->cuerpo].radio),pos))>6000) continue;
        V3 r=pisar(p->cuerpo,p->suelo,t);
        if (len(sub(r,pos))>1400) continue;
        V3 x=local(u,p->rumbo),y=cross(u,x);
        V3 v=norm(mad(p->suelo,local(p->suelo,p->rumbo),1/cuerpos[b->cuerpo].radio));
        x=norm(mad(x,u,clampd(suelo(b->cuerpo,v)-suelo(b->cuerpo,p->suelo),-.5,.5)));
        v=norm(mad(p->suelo,local(p->suelo,p->rumbo+M_PI/2),1/cuerpos[b->cuerpo].radio));
        y=mad(y,u,clampd(suelo(b->cuerpo,v)-suelo(b->cuerpo,p->suelo),-.5,.5));
        y=norm(cross(cross(x,y),x));
        V3 rel=sub(r,pos);
        contacto(cam,rel,x,y,p->tipo==EX_ROVER?1.4:2.1,p->tipo==EX_ROVER?1.1:2.3,0xbc080504u);
        M4 m=m4ejes(x,y,cross(x,y),rel);
        int id=modelo(modelo_ex[p->tipo]);
        if (b==&act && eva_activa() && i==e.rover) movil(id,&m,cam,luz,1);
        else modelo_dib(id,&m,cam,&luz);
    }
    if (b!=&act || !eva_activa()) return;
    if (e.menu && e.sel<3 && bodega(e.sel+1)>=0) {
        V3 lugar=emplazamiento(),p=pisar(act.cuerpo,lugar,t);
        V3 f=local(norm(p),e.cam.giro);
        int mal=distancia(lugar,base_nave())<3 || cerca(0,lugar,3.9)>=0 || e.dist>35;
        contacto(cam,sub(p,pos),f,cross(norm(p),f),1.7,1.7,mal?CORAL_:TURQ_);
    }
    V3 up=norm(e.r),x=local(up,e.rumbo);
    V3 pie=mad(e.r,up,e.espacio?-.49:e.rover>=0?.52:0);
    if (e.rover>=0) pie=mad(pie,x,.22);
    M4 m=m4ejes(x,cross(up,x),up,sub(pie,pos));
    luz.amb=fmaxf(.38f,luz.amb);
    int id=modelo(e.piloto&1?"piloto":"piloto_arena");
    if (!e.espacio && e.rover<0) contacto(cam,sub(e.r,pos),x,cross(up,x),.45,.38,0xc0060404u);
    if (!e.espacio && (e.rover>=0 || e.velocidad>0)) movil(id,&m,cam,luz,0);
    else modelo_dib(id,&m,cam,&luz);
    if (e.espacio) proyecta(cam,sub(mad(mad(pie,x,-.15),up,.34),pos),&cx,&cy);
    visible=proyecta(cam,sub(e.espacio?puerta():act.r,pos),&mx,&my);
}
/* El laboratorio sirve de referencia para volver con otra expedición. */
void eva_mapa(int cuerpo)
{
    float xs[NPUESTOS],ys[NPUESTOS]; int n=0;
    for (int i=0;i<NPUESTOS;i++) {
        const Puesto *p=pa.puestos+i;
        if (p->tipo!=EX_LAB || p->cuerpo!=cuerpo) continue;
        float x,y;
        if (!mapa_punto(cuerpo,pisar(cuerpo,p->suelo,pa.t),&x,&y) || y<78 || y>480) continue;
        int tapado=0;
        for (int k=0;k<n;k++) if (fabsf(xs[k]-x)<102 && fabsf(ys[k]-y)<42) tapado=1;
        if (tapado) continue;
        xs[n]=x; ys[n++]=y;
        marco(x-6,y-6,12,12,2,TURQ_);
        texto(T_PEQ,clampf(x,68,892),y-32,TURQ_,CEN,"Refugio %d",i+1);
    }
}
void eva_hud(void)
{
    int conduce=e.rover>=0;
    panel(12,12,270,82);
    texto(T_NOR,26,21,CREMA_,IZQ,"%s  /  %s",pa.pil[e.piloto-1].nombre,conduce?"Tejón":"EVA");
    texto(T_PEQ,26,59,TURQ_,IZQ,"%s   ·   %.1f m/s",cuerpos[act.cuerpo].nombre,fabs(e.velocidad));
    panel(684,12,264,82);
    texto(T_NOR,698,21,CREMA_,IZQ,"Nave   %.1f m",e.dist);
    if (e.espacio) texto(T_PEQ,698,59,ORO_,IZQ,"Propulsor   %.0f %%",e.reserva);
    else if (conduce) texto(T_PEQ,698,59,ORO_,IZQ,"Batería   %.0f %%",pa.puestos[e.rover].bateria);
    else {
        V3 d=sub(base_nave(),e.u);
        double a=atan2(dot(d,local(e.u,e.cam.giro-M_PI/2)),dot(d,local(e.u,e.cam.giro)))*180/M_PI;
        texto(T_PEQ,698,59,ORO_,IZQ,"Nave   %s %.0f°",a<0?"izquierda":"derecha",fabs(a));
    }
    if (visible && mx>20 && mx<940 && my>105 && my<430) {
        if (e.espacio) linea(cx,cy,mx,my,1.3f,e.recoge?ORO_:GRIS_);
        marco(mx-8,my-8,16,16,2,TURQ_);
        texto(T_PEQ,mx,my-34,CREMA_,CEN,"Nave");
    }
    if (e.menu) {
        panel(606,101,342,360);
        texto(T_NOR,622,115,TURQ_,IZQ,"Expedición");
        for (int i=0;i<5;i++) {
            float y=158+49*i;
            rect(618,y,317,46,i==e.sel?PANEL2:0x44100101);
            if (i==e.sel) rect(618,y,4,46,CORAL_);
            texto(T_NOR,632,y+9,i<3 && bodega(i+1)<0?GRIS_:CREMA_,IZQ,"%s",i<3?nombres[i+1]:i==3?"Tomar muestra":"Analizar en laboratorio");
        }
        texto(T_PEQ,623,416,ORO_,IZQ,"{X} Aceptar    {O} Volver");
        pie("Montaje a 3,3 m frente a la cámara    ·    Usa el stick derecho para orientar");
        return;
    }
    panel(14,439,218,51); panel(727,439,219,51);
    texto(T_NOR,123,449,ORO_,CEN,"%s",e.espacio?(e.recoge?"{C} Soltar cable":"{C} Recoger cable"):conduce?(e.freno?"{C} Freno puesto":"{C} Freno"):"{T} Expedición");
    if (e.espacio) {
        panel(362,439,236,51);
        if (e.recoge || e.reserva<=0)
            texto(T_NOR,480,449,ORO_,CEN,"%s",e.recoge?"Recogiendo cable":"Traje sin gas");
        else {
            int mando=hypotf(en.lx,en.ly)>.16f || (en.pul&(B_L|B_R));
            const char *estado=e.libre?"Inercia":e.sujeto?"Estable":mando?"Impulso":"Frenando";
            texto(T_NOR,480,449,e.libre?ORO_:TURQ_,CEN,"{T} Traje   ·   %s",estado);
        }
    }
    if (!e.espacio && (conduce || cerca(EX_ROVER,e.u,4.2)>=0)) {
        panel(382,439,195,51); texto(T_NOR,479,449,TURQ_,CEN,conduce?"{X} Bajar":"{X} Conducir");
    }
    texto(T_NOR,836,449,CREMA_,CEN,"{O} Entrar en nave");
    pie(e.espacio?"Stick izq. Traslación     {L} Bajar     {R} Subir     Stick der. Cámara     {S} Pausa":
        conduce?"Stick izq. Conducir y girar     {C} Frenar     Stick der. Cámara     {S} Pausa":
        "Stick izq. Caminar     Stick der. Cámara     {T} Equipo y muestras     {S} Pausa");
}
