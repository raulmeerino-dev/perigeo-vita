/* Planificación con cónicas enlazadas. Esta unidad solo lee la nave. Los
   impulsos se convierten en nodos y se ejecutan con los motores del jugador. */
#include "ruta.h"

static double transferencia(double r)
{
    double a=(r+cuerpos[GUIJA].a)*.5;
    return M_PI*sqrt(a*a*a/cuerpos[BRISA].mu);
}
static double velocidad(double mu,double radio,double opuesto)
{
    return sqrt(2*mu*(1/radio-1/(radio+opuesto)));
}
double ruta_presupuesto(const Barco *b)
{
    const Cuerpo *c=cuerpos+BRISA;
    if (b->estado!=S_VUELO || b->cuerpo!=BRISA) return 0;
    Orbita o=orbita(c->mu,b->r,b->vel);
    if (o.e>.22 || o.pe<c->radio+c->atm+500 || o.ap>c->radio+1500000) return 0;
    /* Margen para captura, descenso, aceleración finita y correcciones. */
    double plano=2*sqrt(c->mu/o.pe)*sin(fmin(o.incl,M_PI-o.incl)*.5);
    return 1250+plano+velocidad(c->mu,o.pe,cuerpos[GUIJA].a)-sqrt(c->mu/o.pe)+
        1.4*o.e*sqrt(c->mu/o.pe)+(o.incl>M_PI/2?180:0);
}
static void estado(const Barco *b,double dt,V3 *r,V3 *v)
{
    kepler(cuerpos[b->cuerpo].mu,b->r,b->vel,dt,r,v);
}
static int plano(RutaNix *p,const Barco *b,double t)
{
    V3 n=norm(cross(b->r,b->vel));
    if (hypot(n.x,n.y)<.001) return 0;
    Orbita o=orbita(cuerpos[BRISA].mu,b->r,b->vel);
    double lo=180,hi=lo+o.per*.5;
    V3 r,v;
    estado(b,lo,&r,&v); double signo=r.z;
    for (int i=0;i<32;i++) {
        double m=(lo+hi)*.5;
        estado(b,m,&r,&v);
        if (r.z*signo>0) lo=m; else hi=m;
    }
    estado(b,hi,&r,&v);
    V3 u=norm(r),l=norm(v3(-r.y,r.x,0));
    V3 objetivo=mad(mul(u,dot(v,u)),l,copysign(len(cross(u,v)),n.z));
    p->impulso=sub(objetivo,v); p->cuando=t+hi;
    p->nombre="Alinear planos"; p->fase=R_PLANO;
    return 1;
}
/* Buscar la oposición con la posición futura de Nix, incluyendo el tiempo
   que se tarda en llegar al otro extremo de la elipse de transferencia. */
static double desfase(const Barco *b,double t,double dt)
{
    V3 r,m;
    estado(b,dt,&r,NULL);
    cuerpo_estado(GUIJA,t+dt+transferencia(len(r)),&m,NULL);
    return dot(norm(r),norm(m));
}
static void salida(RutaNix *p,const Barco *b,double t)
{
    double mu=cuerpos[BRISA].mu;
    double paso=orbita(mu,b->r,b->vel).per/48;
    double mejor=2,dt=0;
    for (int i=1;i<=64;i++) {
        double x=150+i*paso,q=desfase(b,t,x);
        if (q<mejor) { mejor=q; dt=x; }
    }
    double lo=dt-paso,hi=dt+paso;
    for (int i=0;i<32;i++) {
        double a=(2*lo+hi)/3,beta=(lo+2*hi)/3;
        if (desfase(b,t,a)<desfase(b,t,beta)) hi=beta;
        else lo=a;
    }
    dt=(hi+lo)*.5;
    V3 r,v; estado(b,dt,&r,&v);
    V3 l=norm(cross(cross(r,v),r));
    p->impulso=sub(mul(l,velocidad(mu,len(r),cuerpos[GUIJA].a)),v);
    p->cuando=p->salida=t+dt; p->llegada=p->salida+transferencia(len(r));
    p->fase=R_SALIDA; p->nombre="Salida de Talos";
}
/* Recalcular desde el estado alcanzado después del encendido finito.
   El encuentro nominal ignora la gravedad lunar hasta cruzar la esfera. */
static int correccion(RutaNix *p,const Barco *b,double t)
{
    double mu=cuerpos[BRISA].mu;
    p->cuando=p->salida+.14*(p->llegada-p->salida);
    double dt=p->llegada-p->cuando;
    V3 r,v,m,q,d=v3(0,0,0);
    estado(b,p->cuando-t,&r,&v); cuerpo_estado(GUIJA,p->llegada,&m,NULL);
    for (int j=0;j<10;j++) {
        kepler(mu,r,add(v,d),dt,&q,NULL);
        V3 error=sub(m,q),a[3];
        if (len(error)<2000) {
            p->impulso=d; p->fase=R_CORRIGE; p->nombre="Corrección";
            return 1;
        }
        for (int k=0;k<3;k++) {
            V3 paso=v3(k==0?.01:0,k==1?.01:0,k==2?.01:0),otro;
            kepler(mu,r,add(add(v,d),paso),dt,&otro,NULL);
            a[k]=mul(sub(otro,q),100);
        }
        double det=dot(a[0],cross(a[1],a[2]));
        if (!isfinite(det) || fabs(det)<1e-8) return 0;
        V3 dv=v3(dot(error,cross(a[1],a[2])),dot(a[0],cross(error,a[2])),dot(a[0],cross(a[1],error)));
        d=mad(d,dv,1/det);
        if (!(len(d)<250)) return 0;
    }
    return 0;
}
const char *ruta_paso(RutaNix *p,const Barco *b,double t)
{
    const Cuerpo *n=cuerpos+GUIJA;
    if (p->fase==R_FIN && plano(p,b,t)) return NULL;
    if (p->fase<=R_PLANO) { salida(p,b,t); return NULL; }
    if (p->fase==R_SALIDA) {
        if (!correccion(p,b,t)) return "Sin solución de encuentro";
        if (len(p->impulso)>.15) return NULL;
    }
    if (p->fase==R_CORRIGE) {
        p->fase=R_TRANSITO; p->nombre="En ruta a Nix";
        p->cuando=p->llegada+900; return NULL;
    }
    if (b->cuerpo!=GUIJA) return "No se alcanzó la esfera de Nix";
    V3 r,v;
    Orbita o=orbita(n->mu,b->r,b->vel);
    if (p->fase==R_TRANSITO) {
        /* Conservando la velocidad radial, resolver la transversal para
           situar el periapsis 40 km sobre la esfera de referencia. */
        estado(b,90,&r,&v);
        double rp=n->radio+40000,R=len(r),vr=dot(v,norm(r));
        if (R<=rp || vr>=0) return "Paso lunar fuera de margen";
        double vt=sqrt((vr*vr+2*n->mu*(1/rp-1/R))/(R*R/(rp*rp)-1));
        V3 l=mad(v,norm(r),-vr);
        V3 u=len(l)>.01?norm(l):norm(cross(v3(0,0,1),r));
        if (p->encuentro && len(cross(p->normal,norm(r)))>.01) u=norm(cross(p->normal,r));
        p->impulso=mad(mul(l,-1),u,vt); p->cuando=t+90;
        p->fase=R_PERI; p->nombre="Ajustar periapsis";
        if (len(p->impulso)>.15) return NULL;
    }
    if (p->fase==R_PERI) {
        if (o.pe<n->radio+15000 || o.tpe<45) return "Periapsis de Nix inseguro";
        estado(b,o.tpe,&r,&v);
        p->cuando=t+o.tpe; p->fase=R_CAPTURA; p->nombre="Captura en Nix";
        p->impulso=mad(mul(v,-1),norm(v),sqrt(n->mu/len(r)));
        return NULL;
    }
    if (p->fase==R_CAPTURA) {
        if (o.e>=1 || o.pe<n->radio+12000 || o.ap>=n->soi) return "Captura incompleta";
        double espera=.24*o.per;
        estado(b,espera,&r,&v);
        p->cuando=t+espera; p->fase=R_BAJA; p->nombre="Salida de órbita";
        p->impulso=mad(mul(v,-1),norm(cross(cross(r,v),r)),velocidad(n->mu,len(r),n->radio+10500));
        return NULL;
    }
    if (p->fase==R_BAJA) {
        if (o.tpe<60 || o.pe<n->radio+6500) return "Descenso inseguro";
        estado(b,o.tpe,&r,&v);
        p->cuando=t+o.tpe; p->fase=R_FRENA; p->nombre="Frenado lunar";
        p->impulso=sub(mul(v3(-r.y,r.x,0),n->giro),v);
        return NULL;
    }
    p->fase=R_FINAL; p->nombre="Alunizaje";
    return NULL;
}
