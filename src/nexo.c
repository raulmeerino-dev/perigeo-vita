/* Dos naves conservan sus propios árboles, etapas, pilotos y experimentos.
   Cada pareja comparte un identificador mientras los puertos estén unidos. */
#include "juego.h"
#include "nexo.h"
#include "operaciones.h"

enum { FLOTA_ID=128 };
static int auto_nexo;
static const char *contacto_auto;
static double fase_auto;
static double proxima=-1,minima,ultima;
static V3 encuentro;
static int indice(const Barco *b) { return b->objetivo-FLOTA_ID; }
static V3 eje(const Barco *b) { return qrot(b->q,v3(0,0,1)); }

int nexo_puerto(const Barco *b)
{
    if (!b->v.n) return 0;
    int i=nave_geo(&b->v)->cab[0];
    return b->v.h[i].p==P_NEXO;
}
static V3 brazo(const Barco *b)
{
    V3 com; nave_inercia(&b->v,&com,NULL);
    const Geo *g=nave_geo(&b->v);
    int i=g->cab[0];
    return qrot(b->q,sub(v3(0,0,hueco_z(&b->v,i)+piezas[P_NEXO].alto),com));
}
static Barco *pareja(const Barco *b)
{
    if (!b->enlace) return NULL;
    for (int i=0;i<NFLOTA;i++) {
        Barco *o=pa.flota+i;
        if (o!=b && o->usada && o->enlace==b->enlace) return o;
    }
    return NULL;
}
static int compatible(const Barco *b,const Barco *o)
{
    return o->usada && o->estado==S_VUELO && !o->enlace && o->cuerpo==b->cuerpo;
}
static Barco *destino(const Barco *b)
{
    if (b->enlace) return pareja(b);
    int i=indice(b);
    if (i<0 || i>=NFLOTA || !compatible(b,pa.flota+i)) return NULL;
    return pa.flota+i;
}
const char *nexo_rumbo(const Barco *b,V3 *d)
{
    Barco *o=destino(b); if (!o) return NULL;
    if (d) *d=sub(o->r,b->r);
    return o->nombre;
}
void nexo_marcar(int i)
{
    if (act.enlace || auto_nexo) return;
    if (i>=0 && i<NFLOTA && compatible(&act,pa.flota+i)) act.objetivo=FLOTA_ID+i;
    else if (i==NFLOTA) { act.objetivo=0; op_ciclar(&act); }
    proxima=-1;
}
const Barco *nexo_seguida(void) { return destino(&act); }
int nexo_hay_destino(void)
{
    if (act.estado!=S_VUELO || act.enlace) return 0;
    for (int j=0;j<NFLOTA;j++) if (compatible(&act,pa.flota+j)) return 1;
    return 0;
}
int nexo_activo(void) { return destino(&act)!=NULL; }
int nexo_automatico(void) { return auto_nexo; }
void nexo_entrar(void)
{
    auto_nexo=0; proxima=-1;
    if (!pareja(&act)) act.enlace=0;
    if (indice(&act)>=0) act.objetivo=0;
}
static void estable(Barco *b)
{
    b->w=v3(0,0,0); b->gas=b->empuje=0; b->sas=SAS_FIJO; b->qsas=b->q;
}
/* Corrige la deriva de los dos centros sin desplazar el baricentro. */
static void fijar(Barco *a,Barco *b)
{
    double ma=nave_masa(&a->v,NULL,NULL,NULL),mb=nave_masa(&b->v,NULL,NULL,NULL);
    double f=mb/(ma+mb);
    V3 r=lerp3(a->r,b->r,f),separacion=sub(brazo(a),brazo(b));
    a->r=mad(r,separacion,-f); b->r=mad(r,separacion,1-f);
    a->vel=b->vel=lerp3(a->vel,b->vel,f);
    estable(a); estable(b);
}
void nexo_flota(void)
{
    for (int i=0;i<NFLOTA;i++) {
        Barco *b=pa.flota+i; if (!b->usada || !b->enlace) continue;
        if (en_vuelo && b->enlace==act.enlace) continue;
        Barco *o=pareja(b);
        if (!o || o->cuerpo!=b->cuerpo) { b->enlace=0; continue; }
        if (o>b) fijar(b,o);
    }
}
static double tanque(const Barco *b,int espacio)
{
    const Geo *g=nave_geo(&b->v);
    double total=0;
    for (int i=0;i<b->v.n;i++) {
        const Hueco *h=b->v.h+i;
        if (piezas[h->p].cat==C_TANQUE) total+=g->cop[i]*(espacio?piezas[h->p].comb-h->comb:h->comb);
    }
    return total;
}
/* q positiva carga, negativa consume. Nunca se trasvasa combustible sólido. */
static void bombea(Barco *b,double q)
{
    const Geo *g=nave_geo(&b->v);
    for (int i=0;i<b->v.n && fabs(q)>1e-8;i++) {
        Hueco *h=b->v.h+i;
        if (piezas[h->p].cat!=C_TANQUE) continue;
        double antes=h->comb;
        h->comb=clampd(antes+q/g->cop[i],0,piezas[h->p].comb);
        q-=(h->comb-antes)*g->cop[i];
    }
}
static int segura(const Barco *b)
{
    const Cuerpo *c=cuerpos+b->cuerpo;
    Orbita o=orbita(c->mu,b->r,b->vel);
    return barco_en_railes(b) && o.e<1 && o.pe>c->radio+fmax(6000,c->atm) && o.ap<c->soi;
}
const char *nexo_opcion(int i)
{
    if (auto_nexo) return i?NULL:"Cancelar aproximación";
    if (act.estado!=S_VUELO || op_en_curso() || (!nexo_puerto(&act) && !nexo_hay_destino())) return NULL;
    Barco *o=destino(&act);
    if (act.enlace && o) {
        const char *s[]={"Recibir hasta 500 kg","Enviar hasta 500 kg","Desacoplar"};
        return i<3?s[i]:NULL;
    }
    if (o) {
        int puerto=nexo_puerto(&act) && nexo_puerto(o);
        const char *s[]={puerto?"Acoplamiento asistido":"Acercarme a la nave","Otro destino","Dejar de seguir","Acercarme a la nave"};
        return i>=0 && i<(puerto?4:3)?s[i]:NULL;
    }
    return i?NULL:"Buscar nave en órbita";
}
static void soltar(Barco *o)
{
    double m=nave_masa(&act.v,NULL,NULL,NULL),n=nave_masa(&o->v,NULL,NULL,NULL);
    V3 impulse=mul(eje(&act),.6/(m+n));
    act.vel=mad(act.vel,impulse,-n); o->vel=mad(o->vel,impulse,m);
    act.enlace=o->enlace=0;
    act.objetivo=0;
    aviso(TURQ_,"Naves separadas"); sonido(SO_PIEZA);
}
int nexo_ejecutar(int i)
{
    Barco *o=destino(&act);
    if (!nexo_opcion(i)) return 0;
    if (auto_nexo) { auto_nexo=0; aviso(ORO_,"Aproximación cancelada"); return 1; }
    if (act.enlace && o) {
        if (i==2) { soltar(o); return 1; }
        Barco *origen=i?&act:o,*meta=i?o:&act;
        double q=fmin(.5,fmin(tanque(origen,0),tanque(meta,1)));
        if (q<.0001) { aviso(ORO_,"Sin combustible o sin espacio libre"); return 0; }
        bombea(origen,-q); bombea(meta,q); fijar(&act,o);
        aviso(TURQ_,"%.0f kg transferidos a %s",q*1000,meta->nombre);
        faro(FARO_CARGA); sonido(SO_ACEPTAR); return 1;
    }
    if (!o || i==1) {
        int base=o?indice(&act):-1;
        for (int k=1;k<=NFLOTA;k++) {
            int j=(base+k)%NFLOTA;
            if (compatible(&act,pa.flota+j)) {
                act.objetivo=FLOTA_ID+j; proxima=-1;
                aviso(TURQ_,"Destino   %s",pa.flota[j].nombre); return 1;
            }
        }
        aviso(ORO_,"Falta otra nave en órbita de este astro"); return 0;
    }
    if (i==2) { act.objetivo=0; estable(&act); return 1; }
    if (i==3 || !nexo_puerto(&act) || !nexo_puerto(o)) return nexo_aproximar();
    if (!segura(&act) || !segura(o)) { aviso(ORO_,"Necesitas dos órbitas estables y motores apagados"); return 0; }
    if (len(sub(o->r,act.r))>5000 || len(sub(o->vel,act.vel))>30) {
        aviso(ORO_,"Acércate a 5 km y baja de 30 m/s relativos"); return 0;
    }
    if (act.nodo || o->nodo) { aviso(ORO_,"Quita los nodos pendientes antes del atraque"); return 0; }
    if (tanque(&act,0)<.001 || act.energia<1 || o->energia<1) {
        aviso(ORO_,"Comprueba combustible líquido y baterías"); return 0;
    }
    estable(&act); estable(o); auto_nexo=1; sonido(SO_ACEPTAR); return 1;
}
static void orientar(Barco *b,V3 d,double dt)
{
    V3 z=eje(b),n=cross(z,d); double ang=atan2(len(n),dot(z,d));
    if (ang>1e-7) b->q=qnorm(qmul(qaxis(len(n)>1e-7?norm(n):qrot(b->q,v3(1,0,0)),fmin(ang,dt*.65)),b->q));
    estable(b);
}
static int unir(Barco *o)
{
    int id=1;
    for (;id<=NFLOTA;id++) {
        int libre=1;
        for (int j=0;j<NFLOTA;j++) if (pa.flota[j].usada && pa.flota[j].enlace==id) libre=0;
        if (libre) break;
    }
    act.enlace=o->enlace=id; auto_nexo=0;
    fijar(&act,o);
    aviso(TURQ_,"Acoplamiento confirmado   ·   %s",o->nombre); sonido(SO_CONTRATO);
    faro(FARO_UNION); return 1;
}
/* Modo de encuentro sin enganche. Usa los propulsores de traslación
   y las reservas de la nave activa. No modifica la nave de destino. */
const char *nexo_meta(void)
{
    if (act.estado!=S_VUELO || act.enlace || op_en_curso()) return NULL;
    Barco *o=destino(&act);
    V3 r,v;
    return o?o->nombre:op_orbital(act.cuerpo,pa.t,&r,&v);
}
int nexo_aproximar(void)
{
    Barco *o=destino(&act);
    if (auto_nexo || !nexo_meta()) return 0;
    V3 r,v;
    if (o) { r=o->r; v=o->vel; contacto_auto=o->nombre; }
    else contacto_auto=op_orbital(act.cuerpo,pa.t,&r,&v);
    if (act.nodo || act.gas>0 || !segura(&act) || (o && (o->nodo || !segura(o)))) {
        aviso(ORO_,"Dos órbitas estables, sin nodos y con motor cortado"); return 0;
    }
    if (len(sub(act.r,r))>25000 || len(sub(act.vel,v))>90) {
        aviso(ORO_,"Planifica un paso a menos de 25 km y 90 m/s"); return 0;
    }
    if (tanque(&act,0)<.001 || act.energia<1) {
        aviso(ORO_,"Necesitas batería y combustible líquido"); return 0;
    }
    /* La meta está 150 m por delante o por detrás en la misma órbita.
       Igualar solo las velocidades en dos posiciones distintas dejaba una
       deriva apreciable después de soltar los mandos. */
    fase_auto=copysign(150/fmax(1,len(v)),dot(sub(act.r,r),v));
    estable(&act); auto_nexo=o?2:3; proxima=-1; sonido(SO_ACEPTAR);
    aviso(TURQ_,"Encuentro con %s   ·   Meta 150 m",contacto_auto);
    return 1;
}
static int aproximar(V3 pos,V3 vel,double dt)
{
    V3 punto,tangente;
    kepler(cuerpos[act.cuerpo].mu,pos,vel,fase_auto,&punto,&tangente);
    V3 d=sub(punto,act.r),rel=sub(tangente,act.vel);
    double r=len(d);
    if (dt<=0) return 0;
    /* Último impulso con la misma energía orbital específica. Evita que
       una diferencia de período se convierta en deriva vuelta tras vuelta. */
    int termina=r<.06 && len(rel)<fmin(.012,1.4*dt);
    double v=fmin(65,fmin(.2*r,sqrt(1.35*r)));
    V3 dv=mad(rel,norm(d),v);
    if (termina) {
        double rapidez=sqrt(dot(vel,vel)+2*cuerpos[act.cuerpo].mu*(1/len(act.r)-1/len(pos)));
        dv=sub(mul(norm(tangente),rapidez),act.vel);
    }
    double maximo=1.6*dt;
    if (len(dv)>maximo) termina=0;
    dv=mul(dv,fmin(1,maximo/fmax(1e-10,len(dv))));
    double masa=nave_masa(&act.v,NULL,NULL,NULL);
    double gasto=masa*(1-exp(-len(dv)/2250));
    if (gasto>tanque(&act,0) || act.energia<.015*dt || r>30000 || !barco_en_railes(&act) || dt>2) {
        auto_nexo=0; aviso(ORO_,"Aproximación interrumpida"); return 0;
    }
    orientar(&act,norm(sub(pos,act.r)),dt); bombea(&act,-gasto);
    act.vel=add(act.vel,dv); act.energia-=.015*dt;
    if (termina) {
        auto_nexo=0; estable(&act); proxima=-1;
        aviso(TURQ_,"En formación con %s",contacto_auto); sonido(SO_ACEPTAR); return 1;
    }
    return 0;
}
int nexo_paso(double dt)
{
    if (!auto_nexo && !act.enlace) return 0;
    Barco *o=destino(&act);
    if (auto_nexo>=2) {
        V3 r,v;
        if (act.estado==S_VUELO) {
            if (auto_nexo==2 && o) return aproximar(o->r,o->vel,dt);
            if (auto_nexo==3 && op_orbital(act.cuerpo,pa.t,&r,&v)==contacto_auto)
                return aproximar(r,v,dt);
        }
        auto_nexo=0; act.objetivo=0; aviso(ORO_,"Destino perdido"); return 0;
    }
    if (!o || o->estado!=S_VUELO || act.cuerpo!=o->cuerpo || act.estado!=S_VUELO || !nexo_puerto(&act) || !nexo_puerto(o)) {
        if (o) o->enlace=0;
        auto_nexo=act.enlace=0; act.objetivo=0; return 0;
    }
    if (act.enlace) { fijar(&act,o); return 0; }
    if (dt<=0) return 0;
    V3 d=sub(o->r,act.r),u=norm(d);
    orientar(&act,u,dt); orientar(o,mul(u,-1),dt);
    V3 error=sub(d,sub(brazo(&act),brazo(o)));
    V3 rel=sub(o->vel,act.vel);
    int alineados=dot(eje(&act),u)>.99999 && dot(eje(o),u)<-.99999;
    if (alineados && len(error)<.18 && len(rel)<.24) return unir(o);
    /* Maniobra de traslación en el marco de la otra nave. El límite de
       frenado y el consumo dependen de la velocidad relativa real. */
    double v=fmin(35,fmin(.45*len(error),sqrt(1.7*len(error))));
    V3 dv=alineados?mad(rel,norm(error),v):rel;
    dv=mul(dv,fmin(1,dt*1.6/fmax(len(dv),1e-9)));
    double m=nave_masa(&act.v,NULL,NULL,NULL),gasto=m*(1-exp(-len(dv)/2250));
    if (gasto>tanque(&act,0) || act.energia<.01 || len(d)>6000 || !barco_en_railes(&act)) {
        auto_nexo=0; aviso(ORO_,"Aproximación interrumpida"); return 0;
    }
    bombea(&act,-gasto); act.vel=add(act.vel,dv);
    act.energia=fmax(0,act.energia-.015*dt); return 0;
}

static double distancia(const Barco *o,double dt,V3 *p)
{
    V3 a,b,v;
    double mu=cuerpos[act.cuerpo].mu;
    kepler(mu,act.r,act.vel,dt,&a,&v); kepler(mu,o->r,o->vel,dt,&b,&v);
    *p=b; return len(sub(a,b));
}
/* Estimación de la próxima pasada sin encendidos, durante dos revoluciones. */
static void predice(const Barco *o)
{
    if (proxima>=0 && pa.t-ultima<5 && pa.t>=ultima) return;
    ultima=pa.t;
    Orbita orb=orbita(cuerpos[act.cuerpo].mu,act.r,act.vel);
    double paso=fmin(2*orb.per,43200.)/96;
    if (!(paso>0) || !isfinite(paso)) paso=30;
    V3 p; minima=len(sub(act.r,o->r)); int mejor=0;
    for (int j=1;j<=96;j++) {
        double d=distancia(o,j*paso,&p);
        if (d<minima) { minima=d; mejor=j; }
    }
    double a=fmax(0,(mejor-1)*paso),b=(mejor+1)*paso;
    for (int k=0;k<16;k++) {
        double x=(a*2+b)/3,y=(a+b*2)/3;
        if (distancia(o,x,&p)<distancia(o,y,&p)) b=y; else a=x;
    }
    proxima=pa.t+(a+b)*.5; minima=distancia(o,proxima-pa.t,&encuentro);
}
double nexo_paso_previsto(void)
{
    Barco *o=destino(&act);
    if (!o || auto_nexo || act.enlace || act.nodo || !segura(&act)) return -1;
    predice(o);
    return proxima;
}
V3 nexo_foco(void)
{
    Barco *o=destino(&act);
    if (!o) return act.r;
    double d=len(sub(o->r,act.r));
    return lerp3(act.r,o->r,.5*(1-suave(10,30,d)));
}
void nexo_mapa(void)
{
    Barco *o=destino(&act);
    if (!o || act.enlace) return;
    double per=orbita(cuerpos[o->cuerpo].mu,o->r,o->vel).per;
    float x,y,a=0,b=0; int ant=0;
    if (isfinite(per) && per>0) for (int j=0;j<=96;j++) {
        V3 r,v; kepler(cuerpos[o->cuerpo].mu,o->r,o->vel,j*per/96,&r,&v);
        int ok=mapa_punto(o->cuerpo,r,&x,&y);
        if (ok && ant && j%3) linea(a,b,x,y,1.8f,TURQ_);
        if (ok) { a=x; b=y; } ant=ok;
    }
    if (mapa_punto(o->cuerpo,o->r,&x,&y)) {
        marco(x-7,y-7,14,14,2,TURQ_);
        texto(T_PEQ,clampf(x,92,868),y+9,TURQ_,CEN,"%s",o->nombre);
    }
    if (!auto_nexo && !act.nodo && segura(&act)) {
        predice(o);
        if (proxima>pa.t+10 && mapa_punto(o->cuerpo,encuentro,&x,&y)) {
            disco(x,y,5,ORO_); texto(T_PEQ,clampf(x,92,868),y-27,ORO_,CEN,"Paso");
        }
    }
}
void nexo_baliza(V3 pos)
{
    float a,b;
    double d=len(sub(pos,act.r));
    if (d>=35 && d<12000 && escena_localiza(pos,&a,&b) && a>22 && a<938 && b>80 && b<472) {
        float radio=clampf(1900/d,10,26);
        for (int i=0;i<4;i++) {
            float ang=i*M_PI/2;
            arco(a,b,radio,radio+2,ang-.37f,ang+.37f,TURQ_);
        }
    }
}
void nexo_hud(int mapa)
{
    Barco *o=destino(&act);
    V3 pos,vel;
    if (o) { pos=o->r; vel=o->vel; }
    else if (auto_nexo!=3 || !op_orbital(act.cuerpo,pa.t,&pos,&vel)) return;
    if (!mapa && !act.enlace) nexo_baliza(pos);
    float x=mapa?12:704,y=mapa?185:162;
    panel(x,y,248,148);
    rect(x,y,3,148,TURQ_);
    texto(T_PEQ,x+13,y+7,TURQ_,IZQ,"%s",act.enlace?"ACOPLADO":auto_nexo?"APROXIMACIÓN":"ENCUENTRO");
    texto(T_NOR,x+13,y+30,CREMA_,IZQ,"%s",o?o->nombre:contacto_auto);
    if (act.enlace && o) {
        texto(T_PEQ,x+13,y+62,GRIS_,IZQ,"Aquí       %.0f kg",1000*tanque(&act,0));
        texto(T_PEQ,x+13,y+87,GRIS_,IZQ,"Destino   %.0f kg",1000*tanque(o,0));
        texto(T_PEQ,x+13,y+117,ORO_,IZQ,"{O}   Trasvase y salida");
    } else {
        double d=len(sub(pos,act.r)),v=len(sub(act.vel,vel));
        texto(T_PEQ,x+13,y+62,d<=5000?TURQ_:CREMA_,IZQ,d<1000?"Distancia  %.1f m":"Distancia  %.1f km",d<1000?d:d*.001);
        texto(T_PEQ,x+13,y+87,v<=30?TURQ_:CREMA_,IZQ,"Relativa   %.2f m/s",v);
        if (mapa && o && !auto_nexo && segura(&act)) {
            predice(o);
            if (proxima>pa.t+10) texto(T_PEQ,x+13,y+117,ORO_,IZQ,"Paso  %.1f km en %.0f s",minima*.001,proxima-pa.t);
            else texto(T_PEQ,x+13,y+117,ORO_,IZQ,"Paso actual   %.1f km",d*.001);
        } else texto(T_PEQ,x+13,y+117,ORO_,IZQ,"%s",auto_nexo?"{O}   Cancelar":d<=5000 && v<=30 && nexo_puerto(&act) && nexo_puerto(o)?"{O}   Acoplar":d<200 && v<1?"En formación":d<=25000 && v<=90?"{O}   Acercarme":"START   ·   Encuentro");
    }
}
