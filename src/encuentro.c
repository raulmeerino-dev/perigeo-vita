/* Ambos marcadores corresponden al mismo instante de la simulación.
   El camino de color coral comienza después del impulso del nodo. */
#include "juego.h"
#include "nexo.h"
#include "operaciones.h"
#include "encuentro.h"

static double muestra(const Tramo *s,double t,V3 r,V3 v,double ahora,Paso *p)
{
    V3 a,b;
    double mu=cuerpos[s->cuerpo].mu;
    kepler(mu,s->r,s->v,t-s->t0,&p->nave,&a);
    kepler(mu,r,v,t-ahora,&p->otra,&b);
    p->t=t;
    p->velocidad=len(sub(a,b));
    return p->distancia=len(sub(p->nave,p->otra));
}
int paso_orbital(const Tramo *s,double desde,V3 r,V3 v,double ahora,Paso *p)
{
    double inicio=fmax(desde,s->t0);
    Orbita otra=orbita(cuerpos[s->cuerpo].mu,r,v);
    if (!isfinite(otra.per) || otra.per<=0 || otra.pe<cuerpos[s->cuerpo].radio) return 0;
    double fin=fmin(s->t1,inicio+2*otra.per);
    if (s->fin==FIN_NADA && isfinite(s->o.per)) fin=fmin(fin,inicio+s->o.per);
    if (!(fin>inicio)) return 0;
    Paso q;
    double paso=(fin-inicio)/96;
    muestra(s,inicio,r,v,ahora,p);
    for (int j=1;j<=96;j++) {
        if (muestra(s,inicio+paso*j,r,v,ahora,&q)<p->distancia) *p=q;
    }
    double a=fmax(inicio,p->t-paso),b=fmin(fin,p->t+paso);
    for (int j=0;j<24;j++) {
        double x=(a*2+b)/3,y=(a+b*2)/3;
        double d=muestra(s,x,r,v,ahora,&q);
        if (d<p->distancia) *p=q;
        if (muestra(s,y,r,v,ahora,&q)<d) a=x; else b=y;
        if (q.distancia<p->distancia) *p=q;
    }
    return isfinite(p->distancia) && isfinite(p->velocidad);
}

static int elegido,astro;
static double epoca,evento;
static V3 vector;
static double refresco;
static Paso paso;
static int valido;
void encuentro_inicio(void) { elegido=-1; refresco=-1; valido=0; }

void encuentro_confirmar(void)
{
    if (elegido>=0 && astro==act.cuerpo) nexo_marcar(elegido);
}

void encuentro_dib(const Tramo *tr,int n,int edita)
{
    if (!n || !act.nodo || act.enlace) return;
    const Tramo *s=tr;
    while (n>1 && s->t1<act.nodo_t) { s++; n--; }
    int c=s->cuerpo;
    if (astro!=c) { encuentro_inicio(); astro=c; }
    const Barco *preferida=nexo_seguida();
    int candidatos[NFLOTA+1],cuantos=0;
    V3 r,v;
    const char *contacto=op_orbital(c,pa.t,&r,&v);
    if (contacto) candidatos[cuantos++]=NFLOTA;
    for (int i=0;i<NFLOTA;i++) {
        const Barco *b=pa.flota+i;
        if (!b->usada || b->cuerpo!=c || b->estado!=S_VUELO || b->enlace) continue;
        if (preferida==b && elegido<0) elegido=i;
        candidatos[cuantos++]=i;
    }
    if (!cuantos) { encuentro_inicio(); return; }
    int k=0;
    for (int i=0;i<cuantos;i++) if (candidatos[i]==elegido) k=i;
    int ambos=(en.nue&(B_L|B_R)) && (en.pul&(B_L|B_R))==(B_L|B_R);
    if (edita && cuantos>1 && (tocado(266,449,428,60) || ambos)) {
        k=(k+1)%cuantos; sonido(SO_MOVER);
    }
    int id=candidatos[k];
    if (elegido!=id) { elegido=id; refresco=-1; }
    const char *nombre=contacto;
    if (id!=NFLOTA) { const Barco *b=pa.flota+id; r=b->r; v=b->vel; nombre=b->nombre; }
    int cambio=epoca!=pa.t || evento!=act.nodo_t || len(sub(vector,s->v))>1.e-6;
    if (refresco<0 || (cambio && reloj-refresco>.10) || reloj<refresco) {
        epoca=pa.t; evento=act.nodo_t; vector=s->v;
        valido=paso_orbital(s,act.nodo_t,r,v,pa.t,&paso); refresco=reloj;
    }
    /* La órbita completa de la otra nave, incluida la parte futura. */
    Orbita otra=orbita(cuerpos[c].mu,r,v);
    int ant=0;
    float x,y,ax=0,ay=0;
    if (otra.e<1) for (int j=0;j<=96;j++) {
        V3 q=orbita_punto(&otra,j*(2*M_PI/96.));
        int ok=mapa_punto(c,q,&x,&y);
        if (ok && ant && j%3) linea(ax,ay,x,y,1.65f,TURQ_);
        ant=ok; if (ok) { ax=x; ay=y; }
    }
    if (mapa_punto(c,r,&x,&y)) marco(x-5,y-5,10,10,2,TURQ_);
    rect(266,450,428,57,PANEL); rect(266,450,3,57,TURQ_);
    texto(T_PEQ,278,455,TURQ_,IZQ,"%s",nombre);
    if (cuantos>1 && edita) texto(T_PEQ,681,455,GRIS_,DER,"{L} + {R}   %d / %d  {>}",k+1,cuantos);
    if (!valido) { texto(T_PEQ,278,480,GRIS_,IZQ,"Sin paso previsto en este tramo"); return; }
    int yo=mapa_punto(c,paso.nave,&x,&y),el=mapa_punto(c,paso.otra,&ax,&ay);
    if (yo && el) linea(x,y,ax,ay,1.4f,ORO_);
    if (yo) { disco(x,y,6,TINTA); disco(x,y,4,ORO_); }
    if (el) marco(ax-8,ay-8,16,16,2,TURQ_);
    char t[40],d[36]; duracion(t,sizeof t,paso.t-pa.t);
    if (paso.distancia<1000) snprintf(d,sizeof d,"%.0f m",paso.distancia);
    else snprintf(d,sizeof d,"%.1f km",paso.distancia/1000);
    texto(T_PEQ,278,480,CREMA_,IZQ,"Paso en %s",t);
    texto(T_PEQ,680,480,paso.distancia<=25000 && paso.velocidad<=90?TURQ_:ORO_,DER,"%s   ·   %.1f m/s",d,paso.velocidad);
}
