/* El plan se calcula sobre órbitas osculatrices. Cada encendido lo realiza
   el SAS con los motores de la nave, y el siguiente se calcula con el
   estado que realmente alcanzó, incluidas las pérdidas del encendido. */
#include "juego.h"
#include "nexo.h"
#include "operaciones.h"
#include "cita.h"
#include "ruta.h"

int cita_vecino(void)
{
    return act.cuerpo==BRISA?GUIJA:act.cuerpo==GUIJA?BRISA:-1;
}

const char *cita_satelite(int *astro,V3 *r,V3 *v)
{
    *astro=act.cuerpo;
    const char *nombre=op_orbital(*astro,pa.t,r,v);
    int vec=cita_vecino();
    if (!nombre && vec>=0) { *astro=vec; nombre=op_orbital(vec,pa.t,r,v); }
    return nombre;
}

int cita_contacto(const Cita *c,V3 *r,V3 *v)
{
    if (act.estado!=S_VUELO || act.cuerpo!=c->cuerpo || !c->nombre) return 0;
    const Barco *b=nexo_seguida();
    if (b) {
        if (b->nombre!=c->nombre || b->nodo) return 0;
        *r=b->r; *v=b->vel;
        return 1;
    }
    return op_orbital(act.cuerpo,pa.t,r,v)==c->nombre;
}

const char *cita_plan(Cita *c,const Barco *b,int encargo,double reserva)
{
    *c=(Cita){.cuerpo=act.cuerpo};
    V3 r,v;
    if (b) { c->nombre=b->nombre; c->cuerpo=b->cuerpo; r=b->r; v=b->vel; }
    else if (encargo>=0) c->nombre=op_candidato(encargo,&c->cuerpo,&r,&v);
    else c->nombre=cita_satelite(&c->cuerpo,&r,&v);
    if (!c->nombre || (b && b->nodo)) return "Revisa el destino y sus nodos";
    if (act.nodo || act.gas>0 || !barco_en_railes(&act))
        return "Corta el motor y elimina los nodos pendientes";
    if (act.energia<1) return "Recarga la batería";
    if (c->cuerpo!=act.cuerpo) {
        if (c->cuerpo!=cita_vecino()) return "No hay enlace orbital entre estos astros";
        Orbita a=orbita(cuerpos[c->cuerpo].mu,r,v);
        if (!isfinite(a.per) || a.pe<cuerpos[c->cuerpo].radio+fmax(6000,cuerpos[c->cuerpo].atm)
            || a.ap>=cuerpos[c->cuerpo].soi) return "El destino necesita una órbita estable";
        double coste=act.cuerpo==BRISA?ruta_presupuesto(&act):1450;
        if (!coste) return "Sal desde una órbita baja de Talos";
        if (!nave_marca(&act.v,F_SOLAR) && act.energia<550) return "Necesitas paneles o más batería";
        if (reserva<coste) return "Falta combustible para el traslado y la captura";
        if (empuje_disponible(&act)<5*nave_masa(&act.v,NULL,NULL,NULL)) return "Empuje insuficiente para el traslado";
        c->fase=C_TRASLADO; c->impulso=norm(cross(r,v));
        return NULL;
    }
    if (len(sub(act.r,r))<=25000 && len(sub(act.vel,v))<=90) {
        c->fase=C_CIERRE;
        return NULL;
    }
    if (reserva<=0) return "Necesitas un motor líquido con combustible";
    Transferencia *p=&c->ruta;
    /* En espera acelerada el bus de a bordo consume menos. Reservamos
       energía para los giros, los encendidos y la aproximación. */
    double duracion=INFINITY;
    if (!nave_marca(&act.v,F_SOLAR)) {
        int trip=nave_tripu(&act.v);
        duracion=(act.energia-(trip?8:15))/(trip?.004:.01);
    }
    if (!transferencia_limite(c->cuerpo,act.r,act.vel,r,v,pa.t,duracion,p)) {
        if (isfinite(duracion) && transferencia(c->cuerpo,act.r,act.vel,r,v,pa.t,p))
            return "Falta batería para el viaje. Añade paneles";
        return "Sin ruta segura entre estas órbitas";
    }
    if (len(p->dv1)+len(p->dv2)+15>reserva) return "Falta combustible para salir y frenar";
    c->fase=C_SALIDA; c->cuando=p->salida; c->impulso=p->dv1;
    return NULL;
}

const char *cita_siguiente(Cita *c)
{
    V3 r,v;
    if (!cita_contacto(c,&r,&v)) return "Se perdió la referencia del encuentro";
    if (c->fase==C_FRENA) {
        c->fase=C_CIERRE;
        return NULL;
    }
    const double mu=cuerpos[c->cuerpo].mu, queda=c->ruta.llegada-pa.t;
    if (queda<10) return "No queda tiempo de frenado";
    V3 a,b,x,y;
    if (c->fase==C_SALIDA) {
        double per=orbita(mu,act.r,act.vel).per;
        double tramo=fmin(queda*.54,per*.34);
        if (tramo>50 && queda-tramo>22) {
            /* Evita colinearidad cerca del extremo opuesto del arco. */
            kepler(mu,act.r,act.vel,queda-tramo,&a,&b);
            kepler(mu,r,v,queda-tramo,&x,&y);
            V3 dv,freno;
            if (transferencia_ajuste(c->cuerpo,a,b,x,y,tramo,&dv,&freno) &&
                len(dv)>.18 && len(dv)<fmax(100,len(c->ruta.dv1)*.25)) {
                c->fase=C_CORRIGE; c->cuando=c->ruta.llegada-tramo;
                c->impulso=dv;
                return NULL;
            }
        }
    }
    /* Iguala la velocidad de destino en la fecha acordada. El ajuste
       fino de posición y fase queda para los propulsores de traslación. */
    kepler(mu,act.r,act.vel,queda,&a,&b);
    kepler(mu,r,v,queda,&x,&y);
    if (len(sub(a,x))>22000) return "Paso demasiado lejano. Recalcula el encuentro";
    c->fase=C_FRENA; c->cuando=c->ruta.llegada;
    c->impulso=sub(y,b);
    return NULL;
}
