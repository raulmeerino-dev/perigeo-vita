/* Encuentro entre dos órbitas del mismo astro. Las soluciones de Lambert
   son impulsos ideales para la guía, que se corrigen durante el vuelo. */
#include "transferencia.h"

/* Tiempo de Lambert en unidades sqrt(s^3 / (2 mu)), rama elíptica sin
   revoluciones intermedias. Cerca de la parábola se evita la cancelación
   del ángulo con la serie hipergeométrica de Battin. */
static double tiempo(double x,double l,double y)
{
    double u=1-x*x;
    if (x>.85) {
        double a=y-l*x,z=.5*(1-l-x*a),s=1,t=1;
        for (int k=0;k<16;k++) {
            t*=z*(k+3)/(k+2.5);
            s+=t;
            if (fabs(t)<1.e-14) break;
        }
        return 2*a*(l+a*a*s/3);
    }
    return (atan2((y-l*x)*sqrt(u),x*y+l*u)/sqrt(u)-x+l*y)/u;
}

/* T(x) decrece desde infinito hasta el tiempo parabólico. Newton acotado
   conserva siempre la rama que no tiene energía de escape. */
static int resolver(double l,double t,double *xx,double *yy)
{
    double l3=l*l*l;
    if (!(t>(2./3)*(1-l3))) return 0;
    double iz=-1,de=1,x=0;
    for (int k=0;k<36;k++) {
        double u=1-x*x,y=sqrt(fmax(0,1-l*l*u)),T=tiempo(x,l,y);
        if (fabs(T-t)<2.e-12*t) { *xx=x; *yy=y; return 1; }
        if (T>t) iz=x; else de=x;
        double d=(3*x*T-2+2*l3*x/y)/u;
        double nx=x-(T-t)/d;
        x=nx>iz && nx<de?nx:.5*(iz+de);
    }
    return 0;
}

typedef struct {
    int c,fija;
    double suelo,ahora,penalizacion,mejor,maxespera,duracion;
    Transferencia plan;
    V3 r,v,meta,vel;
} Busqueda;

static int segura(const Cuerpo *b,V3 r,V3 v,double suelo)
{
    double R=len(r);
    if (!(R>suelo && R<b->soi && b->mu>0)) return 0;
    double al=2/R-dot(v,v)/b->mu;
    if (!(al>0)) return 0;
    V3 h=cross(r,v);
    double e=sqrt(fmax(0,1-al*dot(h,h)/b->mu));
    return (1-e)>suelo*al && (1+e)<b->soi*al;
}

static void prueba(Busqueda *q,V3 r,V3 v,V3 u,V3 llegada,V3 vel,double espera,double dt)
{
    const Cuerpo *b=cuerpos+q->c;
    V3 d1=sub(u,v),d2=sub(vel,llegada);
    /* En una corrección tiene prioridad mantener la trayectoria en curso. */
    double coste=len(d1)+(q->penalizacion>0?1:.1)*len(d2)+q->penalizacion*(espera+dt);
    if (q->fija && q->maxespera>0) {
        V3 up=a_inercial(q->c,q->meta,q->ahora+espera+dt);
        coste=len(d1)+len(d2)+fabs(dot(llegada,up))*.55+.0003*(espera+dt);
    }
    if (!(coste<q->mejor) || !segura(b,r,u,q->suelo)) return;
    if (q->penalizacion>0) {
        /* Una luna puede truncar la transferencia. La espera ocurre en
           la órbita de origen, el arco de Lambert comienza en la salida. */
        Tramo tr;
        if (!trayectoria(q->c,r,u,q->ahora+espera,&tr,1) ||
            (tr.fin!=FIN_NADA && tr.t1<=q->ahora+espera+dt)) return;
    }
    q->mejor=coste;
    q->plan=(Transferencia){q->ahora+espera,q->ahora+espera+dt,d1,d2};
}

/* Reconstrucción radial y transversal de las dos velocidades. Se evalúan
   los arcos corto y largo. Si los radios son opuestos, el plano lo fija
   la velocidad inicial en vez del producto vectorial casi nulo. */
static void arco(Busqueda *q,V3 r,V3 v,double espera,double dt)
{
    if (espera>q->maxespera || espera+dt>q->duracion) return;
    double mu=cuerpos[q->c].mu;
    V3 m,w;
    if (q->fija) {
        const Cuerpo *l=cuerpos+q->c;
        m=mul(a_inercial(q->c,q->meta,q->ahora+espera+dt),l->radio+10500);
        w=mul(v3(-m.y,m.x,0),l->giro);
    } else kepler(mu,q->meta,q->vel,espera+dt,&m,&w);
    double a=len(r),b=len(m),c=len(sub(m,r)),s=.5*(a+b+c);
    if (c<1.e-9*s) {
        /* Tras una vuelta se vuelve al mismo punto. La duración determina
           el semieje y por tanto el módulo de la velocidad en ese punto. */
        double eje=cbrt(mu*dt*dt/(4*M_PI*M_PI)),v2=mu*(2/a-1/eje);
        if (v2>0) {
            V3 u=mul(norm(v),sqrt(v2));
            prueba(q,r,v,u,u,w,espera,dt);
        }
        return;
    }
    V3 i=mul(r,1/a),j=mul(m,1/b),h=cross(i,j);
    if (dot(h,h)<1.e-24) h=cross(r,v);
    h=norm(h);
    double rho=clampd((a-b)/c,-1,1),sigma=sqrt(1-rho*rho);
    double gamma=sqrt(mu*s/2),t=dt*sqrt(2*mu/(s*s*s));
    /* |i+j| evita perder precisión justo al pasar por 180 grados. */
    double lambda=len(add(i,j))*sqrt(a*b)/(2*s);
    for (int signo=-1;signo<=1;signo+=2) {
        /* Evita recorrer el arco al revés de ambas naves. Con empuje
           finito exigiría invertir el sentido orbital en los dos extremos. */
        if (!q->fija && signo*dot(cross(i,v),h)<0 && signo*dot(cross(j,w),h)<0) continue;
        double l=signo*lambda,x,y;
        if (!resolver(l,t,&x,&y)) continue;
        double p=l*y-x,k=l*y+x,z=signo*sigma*(y+l*x);
        V3 u=mul(mad(mul(i,p-rho*k),cross(h,i),z),gamma/a);
        V3 f=mul(mad(mul(j,-p-rho*k),cross(h,j),z),gamma/b);
        prueba(q,r,v,u,f,w,espera,dt);
    }
}

int transferencia_suelo(int c,V3 r,V3 v,V3 sitio,double t,double llegada,Transferencia *plan)
{
    const Cuerpo *b=cuerpos+c;
    Busqueda q={.c=c,.meta=sitio,.ahora=t,.fija=1,.suelo=b->radio+6500,
                .mejor=INFINITY,.duracion=INFINITY};
    if (llegada>0) {
        if (llegada<=t+40) return 0;
        arco(&q,r,v,0,llegada-t);
    } else {
        Orbita o=orbita(b->mu,r,v);
        if (!isfinite(o.per) || o.ap>=b->soi || o.pe<b->radio+12000) return 0;
        q.maxespera=o.per+180;
        /* Acotar la búsqueda en la Vita. Para cada salida se prueban
           distintos tiempos de vuelo y ambos sentidos del arco. */
        for (int i=0;i<36;i++) {
            double espera=140+o.per*i/36;
            V3 p,u; kepler(b->mu,r,v,espera,&p,&u);
            double a=.5*(len(p)+b->radio+10500);
            double medio=M_PI*sqrt(a*a*a/b->mu);
            for (int j=0;j<10;j++) arco(&q,p,u,espera,medio*(.30+.076*j));
        }
    }
    if (!isfinite(q.mejor)) return 0;
    *plan=q.plan;
    return 1;
}

static double limite(const Cuerpo *b) { return b->radio+fmax(6000,b->atm); }
int transferencia_ajuste(int c,V3 r,V3 v,V3 meta,V3 vel,double dt,V3 *dv1,V3 *dv2)
{
    if (c<0 || c>=NCUERPOS || !dv1 || !dv2 || !(dt>0) || !isfinite(dt)) return 0;
    const Cuerpo *b=cuerpos+c;
    if (!(len(r)>limite(b)) || !segura(b,meta,vel,limite(b))) return 0;
    Busqueda q={.c=c,.meta=meta,.vel=vel,.suelo=limite(b),.mejor=INFINITY,.duracion=dt};
    arco(&q,r,v,0,dt);
    if (!isfinite(q.mejor)) return 0;
    *dv1=q.plan.dv1; *dv2=q.plan.dv2;
    return 1;
}

static double positivo(double t,double p) { return t-p*floor(t/p); }
static double paso(const Orbita *o,V3 dir)
{
    double nu=atan2(dot(dir,o->ey),dot(dir,o->ex));
    return positivo(orbita_tiempo(o,nu)-orbita_tiempo(o,o->nu),o->per);
}

/* El muestreo se hace sólo al solicitar el plan. Se añaden las ventanas
   de fase y de cruce de planos para no perder oportunidades estrechas. */
static void ventana(Busqueda *q,double espera,double mitad,const Orbita *destino)
{
    if (espera>q->maxespera || espera+90>=q->duracion) return;
    V3 r,v;
    kepler(cuerpos[q->c].mu,q->r,q->v,espera,&r,&v);
    if (q->duracion-espera<2*mitad) arco(q,r,v,espera,q->duracion-espera);
    for (int i=3;i<=24;i++) arco(q,r,v,espera,mitad*i/8);
    for (int signo=-1;signo<=1;signo+=2) {
        double dt=positivo(paso(destino,mul(r,signo))-espera,destino->per);
        /* Para un destino mucho más bajo se busca su paso más próximo
           a la semivuelta de la transferencia, aunque complete muchas vueltas. */
        dt+=fmax(0,round((mitad-dt)/destino->per))*destino->per;
        for (int j=-1;j<=2;j++) {
            double t=dt+j*destino->per;
            if (t>90 && t<5*mitad) arco(q,r,v,espera,t);
        }
    }
}

/* Durante la espera, tanto la nave como el contacto deben permanecer
   en la misma esfera. Sólo las órbitas que pisan la franja radial de
   una luna necesitan la propagación adicional vuelta a vuelta. */
static double horizonte(int c,V3 r,V3 v,const Orbita *o,double ahora,double duracion)
{
    for (int i=1;i<NCUERPOS;i++) {
        const Cuerpo *luna=cuerpos+i;
        if (luna->padre!=c || o->pe>luna->a+luna->soi || o->ap<luna->a-luna->soi) continue;
        for (int j=0;j<20 && j*o->per<duracion;j++) {
            Tramo tr;
            if (!trayectoria(c,r,v,ahora+j*o->per,&tr,1)) return 0;
            if (tr.fin!=FIN_NADA) return fmin(duracion,tr.t1-ahora-1);
        }
        return fmin(duracion,20*o->per);
    }
    return duracion;
}

int transferencia_limite(int c,V3 r,V3 v,V3 meta,V3 vel,double ahora,double duracion,Transferencia *plan)
{
    if (c<0 || c>=NCUERPOS || !plan || !isfinite(ahora) || !(duracion>180)) return 0;
    const Cuerpo *b=cuerpos+c;
    double piso=limite(b);
    if (!segura(b,r,v,piso) || !segura(b,meta,vel,piso)) return 0;
    Orbita a=orbita(b->mu,r,v),d=orbita(b->mu,meta,vel);
    double eje=.5*(a.a+d.a),mitad=M_PI*sqrt(eje*eje*eje/b->mu);
    double margen=fmin(1500,.25*(fmin(a.pe,d.pe)-piso));
    double maxespera=fmin(duracion-90,90+16*fmax(a.per,d.per));
    maxespera=horizonte(c,r,v,&a,ahora,maxespera);
    duracion=horizonte(c,meta,vel,&d,ahora,fmin(duracion,maxespera+5*mitad));
    if (maxespera<90 || duracion<=180) return 0;
    Busqueda q={.c=c,.r=r,.v=v,.meta=meta,.vel=vel,.ahora=ahora,.suelo=piso+margen,
                .maxespera=maxespera,.duracion=duracion,
                .mejor=INFINITY,.penalizacion=.001*sqrt(b->mu/eje)/mitad};
    double n=2*M_PI/a.per,m=2*M_PI/d.per;
    double ventana_fase=90;
    if (fabs(n-m)>1.e-10*fmax(n,m)) {
        double fase=atan2(dot(meta,norm(cross(a.en,r))),dot(meta,norm(r)));
        double sinc=2*M_PI/fabs(n-m);
        ventana_fase+=positivo((fase+m*mitad-M_PI)/(n-m)-90,sinc);
        if (ventana_fase<=maxespera) ventana(&q,ventana_fase,mitad,&d);
    }
    V3 linea=cross(a.en,d.en);
    if (len(linea)>1.e-9) for (int signo=-1;signo<=1;signo+=2) {
        double t=90+positivo(paso(&a,mul(linea,signo))-90,a.per);
        ventana(&q,t,mitad,&d);
        ventana(&q,t+a.per,mitad,&d);
    }
    for (int i=0;i<16;i++) ventana(&q,90+a.per*i/16,mitad,&d);
    /* Últimas salidas económicas antes de que se agote la batería. */
    if (ventana_fase+mitad>duracion)
        for (int i=1;i<=3;i++) if (duracion-i*mitad>90)
            ventana(&q,duracion-i*mitad,mitad,&d);
    if (!isfinite(q.mejor)) return 0;
    double de=a.per/32,dt=mitad/16;
    for (int k=0;k<14;k++) {
        double e=q.plan.salida-ahora,t=q.plan.llegada-q.plan.salida;
        for (int i=-1;i<=1;i++) {
            double espera=e+i*de;
            if (espera<90 || espera>maxespera) continue;
            V3 s,u;
            kepler(b->mu,r,v,espera,&s,&u);
            for (int j=-1;j<=1;j++) if ((i || j) && t+j*dt>90)
                arco(&q,s,u,espera,t+j*dt);
        }
        de*=.5; dt*=.5;
    }
    *plan=q.plan;
    return 1;
}

int transferencia(int c,V3 r,V3 v,V3 meta,V3 vel,double ahora,Transferencia *plan)
{
    return transferencia_limite(c,r,v,meta,vel,ahora,INFINITY,plan);
}
