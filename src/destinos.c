/* El tiempo permanece detenido en el selector del piloto automático. */
#include "destinos.h"
#include "cita.h"
#include "ruta.h"
#include "juego.h"
#include "nexo.h"
#include "operaciones.h"

enum { FILAS=5, PASO=46, ANCHO_LISTA=700, X0=(ANCHO-ANCHO_LISTA)/2, X1=X0+ANCHO_LISTA };
static int seleccion,calculado;
static Cita plan;
static const char *error;
static float reserva;

int destinos_hay(void)
{
    if (act.estado!=S_VUELO || act.enlace || nexo_automatico() || op_en_curso()) return 0;
    int id;
    return sistema_talos(act.cuerpo) || nexo_hay_destino() || op_destinos(act.cuerpo,&id,1)
        || op_orbital(act.cuerpo,pa.t,&(V3){0},&(V3){0})!=NULL;
}

static int tab,indice,cota;
static const int cotas[2][4]={{25,40,75,120},{85,100,150,250}};
static int astro_fila(int i)
{
    if (i==0) return act.cuerpo==BRISA?GUIJA:BRISA;
    return act.cuerpo==NACAR?GUIJA:NACAR;
}
int destinos_astro(void) { return astro_fila(indice); }
int destinos_aterrizar(void) { return destinos_astro()!=BRISA && cota==4; }
double destinos_altura(void) { return destinos_aterrizar()?40000:1000*cotas[destinos_astro()==BRISA][cota]; }

void destinos_abrir(void)
{
    const Barco *actual=nexo_seguida();
    Etapa e;
    reserva=cita_motor() && etapas(&act.v,9.80665,&e,1)?e.dv:0;
    tab=indice=0; cota=1;
    calculado=-1;
    seleccion=actual?(int)(actual-pa.flota):NFLOTA;
}

void destinos_suelo(int c)
{
    destinos_abrir();
    tab=1; indice=astro_fila(0)==c?0:1; cota=4;
}

static void distancia(char *s,int n,double m)
{
    if (m<1000) snprintf(s,n,"%.0f m",m);
    else if (m<1e6) snprintf(s,n,"%.1f km",m/1000);
    else if (m<1e9) snprintf(s,n,"%.0f km",m/1000);
    else snprintf(s,n,"%.2f Gm",m/1e9);
}

static int orbitas(int hayLista,int cambio)
{
    indice=menu_mover(indice,2);
    for (int i=0;i<2;i++) if (!cambio && toque_breve(X0+12,149+i*50,ANCHO_LISTA-24,48)) indice=i;
    int destino=destinos_astro(),n=destino==BRISA?4:5,paso=680/n;
    if (cota>=n) cota=1;
    for (int j=0;j<n;j++) if (toque_breve(X0+14+paso*j,286,paso-8,46)) {
        cota=j; sonido(SO_MOVER);
    }
    if (en.nue&(B_IZQ|B_DER)) {
        cota=(cota+((en.nue&B_DER)?1:n-1))%n;
        sonido(SO_MOVER);
    }
    int suelo_elegido=destinos_aterrizar();
    double minimo;
    const char *fallo=cita_traslado(destino,reserva,&minimo);
    if (suelo_elegido) {
        minimo+=ruta_reserva_descenso(destino);
        if (!fallo) fallo=ruta_apoyos(&act);
        if (!fallo && reserva<minimo) fallo="Falta combustible para el descenso";
    }
    rect(0,0,ANCHO,ALTO,0x9014100cu);
    panel(X0,90,ANCHO_LISTA,364);
    rect(X0,90,ANCHO_LISTA,3,CORAL_);
    texto(T_TIT,X0+18,98,CREMA_,IZQ,"Destino del viaje");
    if (hayLista) texto(T_NOR,X0+390,100,TURQ_,CEN,"{C} Encuentros");
    texto(T_PEQ,X1-24,106,GRIS_,DER,"Desde %s",cuerpos[act.cuerpo].nombre);
    for (int i=0;i<2;i++) {
        int c=astro_fila(i),fila=149+i*50;
        V3 d=sub(cuerpo_abs(c,pa.t),add(act.r,cuerpo_abs(act.cuerpo,pa.t)));
        char m[32]; distancia(m,sizeof m,len(d));
        rect(X0+12,fila,ANCHO_LISTA-24,47,i==indice?PANEL2:0xb01a1008u);
        if (i==indice) rect(X0+12,fila,4,47,CORAL_);
        texto(T_NOR,X0+26,fila+8,i==indice?CREMA_:GRIS_,IZQ,"%s",cuerpos[c].nombre);
        texto(T_PEQ,X0+190,fila+12,i==indice?TURQ_:GRIS_,IZQ,
              act.cuerpo!=BRISA && c!=BRISA?"Escala en Talos":"Trayecto directo");
        texto(T_PEQ,X1-26,fila+12,CREMA_,DER,"%s",m);
    }
    texto(T_PEQ,X0+24,259,GRIS_,IZQ,destino==BRISA?"Altitud de la órbita circular":"Órbita o superficie");
    texto(T_PEQ,X1-24,259,GRIS_,DER,"Izquierda / derecha");
    for (int j=0;j<n;j++) {
        char m[24]="Suelo";
        if (j<4) snprintf(m,sizeof m,"%d km",cotas[destino==BRISA][j]);
        opcion(X0+14+paso*j,288,paso-8,m,j==cota,1);
    }
    if (minimo>0) texto(T_PEQ,X0+24,343,CREMA_,IZQ,"Reserva mínima %.0f m/s",minimo);
    texto(T_PEQ,X1-24,343,reserva<minimo?ORO_:TURQ_,DER,"Disponibles %.0f m/s",reserva);
    texto(T_PEQ,X0+24,372,fallo?ORO_:GRIS_,IZQ,"%s",fallo?fallo:suelo_elegido?(len(zona_lunar(&pa,destino))>.5?"Zona del mapa activa. Se calcula el descenso tras la captura.":"Captura a 40 km, búsqueda de terreno y descenso con patas."):"El piloto frenará en órbita y te devolverá el control.");
    opcion(X0+12,403,185,"{O} Volver",0,1);
    opcion(X1-338,403,326,suelo_elegido?"{X} Viajar y aterrizar":"{X} Viajar y orbitar",!fallo,!fallo);
    if (toque_breve(X0+12,399,185,48)) return -1;
    if (!(en.nue&B_CRUZ) && !toque_breve(X1-338,399,326,48)) return 0;
    if (fallo) { sonido(SO_NO); return 0; }
    return -3;
}

int destinos_cuadro(void)
{
    if (!destinos_hay() || (en.nue&(B_CIRC|B_START))) return -1;
    /* Mismo orden y referencia que en la tarjeta de encuentros del mapa. */
    V3 r={0},v={0};
    int astro;
    const char *contacto=cita_satelite(&astro,&r,&v);
    /* 0..NFLOTA-1 son las naves, NFLOTA es la operación actual. */
    int otros[16],ids[NFLOTA+1+LEN(otros)],n=0,k=0;
    if (contacto) ids[n++]=NFLOTA;
    for (int j=0;j<NFLOTA;j++) {
        const Barco *b=pa.flota+j;
        if (!b->usada || b->estado!=S_VUELO || !hay_traslado(act.cuerpo,b->cuerpo) || b->enlace) continue;
        if (j==seleccion) k=n;
        ids[n++]=j;
    }
    int num=op_destinos(act.cuerpo,otros,LEN(otros));
    for (int i=0;i<num;i++) {
        int id=NFLOTA+1+otros[i];
        if (id==seleccion) k=n;
        ids[n++]=id;
    }
    if (!n && !sistema_talos(act.cuerpo)) return -1;
    int visibles=n<FILAS?n:FILAS,paginas=(n+FILAS-1)/FILAS;
    int alto=214+PASO*visibles,y=(ALTO-alto)/2,fin=y+alto;
    if (sistema_talos(act.cuerpo)) {
        int cambio=n && ((en.nue&B_CUAD) || toque_breve(X0+296,(tab?90:y)+4,190,42));
        if (cambio) { tab=!tab; sonido(SO_MOVER); }
        if (tab || !n) return orbitas(n,cambio);
    }
    k=menu_mover(k,n);
    if (paginas>1) {
        int dir=0;
        if ((en.nue&(B_L|B_IZQ)) || toque_breve(X1-194,y+4,62,43)) dir=-1;
        if ((en.nue&(B_R|B_DER)) || toque_breve(X1-72,y+4,62,43)) dir=1;
        if (dir) { k=((k/FILAS+dir+paginas)%paginas)*FILAS; sonido(SO_MOVER); }
    }
    int base=(k/FILAS)*FILAS;
    rect(0,0,ANCHO,ALTO,0x9014100cu);
    panel(X0,y,ANCHO_LISTA,alto);
    rect(X0,y,ANCHO_LISTA,3,CORAL_);
    texto(T_TIT,X0+18,y+8,CREMA_,IZQ,"Encuentro orbital");
    if (sistema_talos(act.cuerpo)) texto(T_NOR,X0+390,y+10,TURQ_,CEN,"{C} Órbitas");
    if (paginas>1) {
        texto(T_NOR,X1-163,y+10,TURQ_,CEN,"{L}");
        texto(T_PEQ,X1-102,y+14,GRIS_,CEN,"%d / %d",base/FILAS+1,paginas);
        texto(T_NOR,X1-41,y+10,TURQ_,CEN,"{R}");
    }
    texto(T_PEQ,X0+26,y+51,GRIS_,IZQ,"Destino");
    texto(T_PEQ,X1-178,y+51,GRIS_,DER,"Distancia");
    texto(T_PEQ,X1-26,y+51,GRIS_,DER,"Vel. relativa");
    for (int i=base;i<n && i<base+FILAS;i++) {
        if (toque_breve(X0+12,y+78+(i-base)*PASO,ANCHO_LISTA-24,PASO) && k!=i) {
            k=i; sonido(SO_MOVER);
        }
    }
    seleccion=ids[k];
    if (calculado!=seleccion) {
        calculado=seleccion;
        error=cita_plan(&plan,seleccion>=NFLOTA?NULL:pa.flota+seleccion,seleccion-NFLOTA-1,reserva);
    }
    for (int i=base;i<n && i<base+FILAS;i++) {
        int id=ids[i],fila=y+78+(i-base)*PASO;
        const Barco *b=id>=NFLOTA?NULL:pa.flota+id;
        int c=b?b->cuerpo:astro;
        V3 pos=b?b->r:r,vel=b?b->vel:v;
        const char *nombre=b?b->nombre:contacto;
        if (id>NFLOTA) nombre=op_candidato(id-NFLOTA-1,&c,&pos,&vel);
        if (!nombre) continue;
        if (!nombre[0]) nombre="Sin nombre";
        int fuente=ancho_texto(T_NOR,nombre)>344?T_PEQ:T_NOR;
        V3 dr=sub(pos,act.r),dv=sub(vel,act.vel);
        if (c!=act.cuerpo) {
            V3 luna,vl;
            if (c!=BRISA) {
                cuerpo_estado(c,pa.t,&luna,&vl);
                dr=add(dr,luna); dv=add(dv,vl);
            }
            if (act.cuerpo!=BRISA) {
                cuerpo_estado(act.cuerpo,pa.t,&luna,&vl);
                dr=sub(dr,luna); dv=sub(dv,vl);
            }
        }
        char d[32]; distancia(d,sizeof d,len(dr));
        rect(X0+12,fila,ANCHO_LISTA-24,PASO-3,i==k?PANEL2:0xb01a1008u);
        if (i==k) rect(X0+12,fila,4,PASO-3,CORAL_);
        texto(fuente,X0+26,fila+(fuente==T_PEQ?11:7),i==k?CREMA_:GRIS_,IZQ,"%s",nombre);
        texto(T_PEQ,X1-178,fila+11,i==k?TURQ_:GRIS_,DER,"%s",d);
        texto(T_PEQ,X1-26,fila+11,i==k?CREMA_:GRIS_,DER,"%.1f m/s",len(dv));
        if (i==k) {
            V3 normal=norm(cross(act.r,act.vel)),otra=norm(cross(pos,vel));
            double ang=acos(clampd(dot(normal,otra),-1,1))*180/M_PI;
            distancia(d,sizeof d,len(pos)-cuerpos[c].radio);
            if (b) texto(T_PEQ,X0+24,fin-128,TURQ_,IZQ,"%s  ·  Flota %02d",cuerpos[c].nombre,id+1);
            else texto(T_PEQ,X0+24,fin-128,TURQ_,IZQ,"%s  ·  %s",cuerpos[c].nombre,id==NFLOTA?"Operación":"Encargo");
            texto(T_PEQ,X1-24,fin-128,CREMA_,DER,"Altitud %s     ·     Inclinación relativa %.1f°",d,ang);
        }
    }
    if (error) texto(T_PEQ,X0+24,fin-90,ORO_,IZQ,"%s",error);
    else if (plan.fase==C_TRASLADO) {
        const char *via=act.cuerpo!=BRISA && plan.cuerpo!=BRISA?"Vía Talos":"Directo";
        texto(T_PEQ,X0+24,fin-90,TURQ_,IZQ,"%s  ·  Captura y encuentro",via);
        texto(T_PEQ,X1-24,fin-90,CREMA_,DER,"Reserva mínima %.0f / %.0f m/s",plan.minimo,reserva);
    }
    else if (plan.fase==C_CIERRE) texto(T_PEQ,X0+24,fin-90,TURQ_,IZQ,"Aproximación directa   ·   Propulsores de maniobra");
    else {
        char t[40];
        duracion(t,sizeof t,plan.ruta.llegada-pa.t);
        texto(T_PEQ,X0+24,fin-90,TURQ_,IZQ,"Llegada en %s",t);
        texto(T_PEQ,X1-24,fin-90,CREMA_,DER,"Maniobras ~%.0f m/s    ·    Disponibles %.0f m/s",
              len(plan.ruta.dv1)+len(plan.ruta.dv2),reserva);
    }
    opcion(X0+12,fin-51,185,"{O} Volver",0,1);
    opcion(X1-338,fin-51,326,seleccion>NFLOTA?"{X} Fijar encargo y viajar":"{X} Iniciar encuentro",1,!error);
    if (toque_breve(X0+12,fin-55,185,48)) return -1;
    if (!(en.nue&B_CRUZ) && !toque_breve(X1-338,fin-55,326,48)) return 0;
    if (error) { aviso(ORO_,"%s",error); sonido(SO_NO); return -2; }
    if (seleccion>NFLOTA) {
        if (!op_marcar_orbita(seleccion-NFLOTA-1)) return -1;
        seleccion=NFLOTA;
    }
    if (plan.cuerpo!=act.cuerpo) return seleccion+2;
    nexo_marcar(seleccion);
    return 1;
}
