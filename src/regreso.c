/* Vuelta desde las lunas. El planificador trabaja sobre predicciones. La nave
   mantiene su estado hasta que el piloto ejecuta cada impulso. */
#include "ruta.h"
#include "campana.h"

static double desnivel(int luna,V3 u,V3 x,V3 y)
{
    double h=suelo(luna,u),p=0;
    for (int i=0;i<8;i++) {
        double a=i*M_PI/4;
        V3 direccion=mad(mul(x,cos(a)),y,sin(a));
        for (int d=3;d<=12;d*=4) {
            V3 q=norm(mad(u,direccion,d/cuerpos[luna].radio));
            p=fmax(p,fabs(suelo(luna,q)-h)/d);
        }
    }
    return atan(p)*180/M_PI;
}
/* Un barrido local en coordenadas solidarias con el terreno. Se penalizan
   los desvíos grandes y se comprueba la huella de las patas y su entorno. */
void ruta_sitio(RutaNix *p,const Barco *b,double t)
{
    int luna=b->cuerpo;
    V3 u=len(p->marca)>.5?p->marca:a_fijo(luna,norm(b->r),t);
    ruta_zona(p,luna,u);
}

/* No dirigir las patas sobre otra nave ni sobre módulos de una base.
   Los vehículos posados ya se almacenan en coordenadas solidarias. */
static double separacion(int luna,V3 q)
{
    double d=1e9,R=cuerpos[luna].radio;
    for (int i=0;i<NPUESTOS;i++) {
        const Puesto *m=pa.puestos+i;
        if (m->tipo && m->cuerpo==luna) d=fmin(d,len(sub(q,m->suelo))*R);
    }
    for (int i=0;i<NFLOTA;i++) {
        const Barco *b=pa.flota+i;
        if (b->usada && b->estado==S_POSADA && b->cuerpo==luna)
            d=fmin(d,len(sub(q,norm(b->rf)))*R);
    }
    return d;
}
void ruta_zona(RutaNix *p,int luna,V3 u)
{
    V3 x=norm(cross(fabs(u.z)<.95?v3(0,0,1):v3(1,0,0),u)),y=cross(u,x);
    double mejor=INFINITY;
    for (int j=0;j<=36;j++) {
        double a=j*M_PI/6, d=j?15*(1+(j-1)/12):0;
        V3 q=norm(mad(u,mad(mul(x,cos(a)),y,sin(a)),d/cuerpos[luna].radio));
        double pendiente=desnivel(luna,q,x,y),coste=pendiente+d*.013;
        if (len(p->marca)>.5) {
            double libre=separacion(luna,q);
            if (libre<13) coste+=1000+(13-libre)*10;
            /* Mantener la marca si el suelo ya es suave. */
            if (j) coste+=2;
        }
        if (!j) p->pendiente_inicial=pendiente;
        if (coste<mejor) {
            mejor=coste; p->sitio=q; p->pendiente=pendiente;
        }
    }
}
/* Solo separar un módulo de servicio si quedan escudo y paracaídas en
   la cápsula. El plan de etapas manual puede agrupar varias acciones. */
int ruta_capsula(const Barco *b)
{
    const Nave *v=&b->v;
    int s=siguiente_etapa(v),sep=-1,escudo=0,para=0;
    if (siguiente_accion(v)!=ACC_SEPARAR) return 0;
    for (int i=0;i<v->n;i++) {
        const Hueco *h=v->h+i;
        const Pieza *p=piezas+h->p;
        if (h->eta[0]!=s) continue;
        if ((p->marcas&F_SEP) && !(h->est&E_USADO)) {
            if (sep>=0 || p->lado || h->como!=J_DEBAJO) return 0;
            sep=i;
        }
        if ((p->marcas&F_PARA) || (p->empuje>0 && !(h->est&E_ENC))) return 0;
    }
    if (sep<0) return 0;
    for (int i=0;i<v->n;i++) {
        int k=i;
        while (k && k!=sep) k=v->h[k].padre;
        if (k==sep) continue;
        const Hueco *h=v->h+i;
        int f=piezas[h->p].marcas;
        if ((f&F_ESCUDO) && h->abla>1 && i==v->h[sep].padre) escudo=1;
        if ((f&F_PARA) && !(h->est&(E_ROTO|E_ABIERTO))) para=1;
    }
    return escudo && para;
}
/* Coste para apuntar el periapsis a la atmósfera de Talos, sin cambiar
   la componente radial de la velocidad en el punto de corrección. */
static V3 ajustar(const RutaNix *p,V3 r,V3 v)
{
    const Cuerpo *c=cuerpos+BRISA;
    double R=len(r),rp=c->radio+(p->encuentro?(p->destino==BRISA && p->altura>0?p->altura:100000):25000);
    V3 u=norm(r); double vr=dot(v,u);
    V3 lateral=mad(v,u,-vr);
    double vt=sqrt((vr*vr+2*c->mu*(1/rp-1/R))/(R*R/(rp*rp)-1));
    if (p->encuentro && len(cross(p->normal,u))>.01)
        return mad(mul(lateral,-1),norm(cross(p->normal,u)),vt);
    return mul(norm(lateral),vt-len(lateral));
}
static int ventana(RutaNix *p,const Barco *b,double t,Orbita o)
{
    const Cuerpo *n=cuerpos+ruta_luna(p);
    if (!isfinite(o.per) || o.pe<n->radio+6200 || o.ap>=n->soi) return 0;
    double mejor=INFINITY;
    /* Una vuelta de búsqueda. Propagar solo al borde lunar y sumar allí
       la posición y velocidad de la luna en el instante calculado. */
    for (int i=0;i<64;i++) {
        double dt=95+i*o.per/64;
        V3 r,v; kepler(n->mu,b->r,b->vel,dt,&r,&v);
        V3 lado=norm(cross(o.en,r));
        for (int j=0;j<9;j++) {
            double exceso=ruta_luna(p)==NACAR?100+18*j:185+22*j;
            V3 vv=mul(lado,sqrt(2*n->mu/len(r)+exceso*exceso));
            Orbita esc=orbita(n->mu,r,vv);
            double nu=acos(clampd((esc.pe*(1+esc.e)/(n->soi*1.0005)-1)/esc.e,-1,1));
            double vuelo=orbita_tiempo(&esc,nu);
            V3 rd,vd,rl,vl;
            kepler(n->mu,r,vv,vuelo,&rd,&vd);
            cuerpo_estado(ruta_luna(p),t+dt+vuelo,&rl,&vl);
            V3 llegada=add(rd,rl),vel=add(vd,vl);
            if (dot(llegada,vel)>0 || len(llegada)<2*cuerpos[BRISA].radio) continue;
            double coste=len(sub(vv,v))+1.3*len(ajustar(p,llegada,vel));
            if (coste<mejor) {
                if (ruta_luna(p)==NACAR) {
                    /* Prever el ajuste del periapsis tras escapar de Sira.
                       Cambiar la ventana si Nix interceptaría la caída. */
                    V3 rr,vr;
                    kepler(cuerpos[BRISA].mu,llegada,vel,90,&rr,&vr);
                    V3 post=add(vr,ajustar(p,rr,vr));
                    Tramo tr;
                    trayectoria(BRISA,rr,post,t+dt+vuelo+90,&tr,1);
                    if (tr.fin==FIN_ENCUENTRO && tr.t1<tr.t0+tr.o.tpe) continue;
                }
                mejor=coste; p->cuando=t+dt; p->impulso=sub(vv,v); p->llegada=p->cuando+vuelo;
            }
        }
    }
    return isfinite(mejor);
}
const char *ruta_retorno(RutaNix *p,const Barco *b,double t)
{
    const Cuerpo *n=cuerpos+ruta_luna(p),*c=cuerpos+BRISA;
    Orbita o=orbita(cuerpos[b->cuerpo].mu,b->r,b->vel);
    V3 r,v;
    switch (p->fase) {
    case R_SUBIR: {
        double dt=o.tpe-o.per/2;
        if (dt<0) dt+=o.per;
        if (!isfinite(dt) || dt<15) return "Sin margen para circularizar";
        kepler(n->mu,b->r,b->vel,dt,&r,&v);
        p->impulso=mad(mul(v,-1),norm(cross(o.en,r)),sqrt(n->mu/len(r)));
        p->cuando=t+dt; p->fase=R_CIRC; p->nombre=ruta_luna(p)==NACAR?"Órbita de Sira":"Órbita de Nix";
        break;
    }
    case R_CIRC:
        if (!ventana(p,b,t,o)) return "Sin ventana de regreso segura";
        p->fase=R_ESCAPE; p->nombre=ruta_luna(p)==NACAR?"Escape de Sira":"Escape de Nix";
        break;
    case R_ESCAPE:
        if (o.ap<n->soi) return "No se alcanzó el escape";
        p->fase=R_VOLVER; p->nombre="Rumbo a Talos"; p->cuando=p->llegada+2500;
        break;
    case R_VOLVER:
        if (b->cuerpo!=BRISA || o.tpe<300 || dot(b->r,b->vel)>=0) return "Revisa la llegada a Talos";
        kepler(c->mu,b->r,b->vel,90,&r,&v);
        p->impulso=ajustar(p,r,v); p->cuando=t+90;
        p->fase=R_AJUSTAR; p->nombre=p->encuentro?"Ajustar periapsis":"Ajustar entrada";
        if (len(p->impulso)>.04) break;
        /* Sin ajuste apreciable. */
        /* fall through */
    case R_AJUSTAR:
        if (p->encuentro) {
            if (o.pe<c->radio+c->atm+5000 || !isfinite(o.tpe) || o.tpe<80)
                return "Periapsis de Talos inseguro";
            kepler(c->mu,b->r,b->vel,o.tpe,&r,&v);
            p->impulso=mad(mul(v,-1),norm(cross(o.en,r)),sqrt(c->mu/len(r)));
            p->cuando=t+o.tpe; p->fase=R_CAPTURA_TALOS; p->nombre="Captura en Talos";
            break;
        }
        if (o.pe<c->radio+17000 || o.pe>c->radio+33000 || o.tpe<=0)
            return "Entrada fuera de margen";
        p->fase=R_SOLTA; p->nombre="Llegada a Talos";
        break;
    default: return "Trayecto no disponible";
    }
    return NULL;
}
