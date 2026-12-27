/* Programa civil. Cualquier vuelo puede avanzar varios objetivos a la vez. */
#include "juego.h"
#include "nexo.h"

static const struct { const char *nombre,*texto; int modelo,fondos,ciencia; } reto[NFAROS]={
    {"Romper las nubes","Supera 5 km de altura en Talos. Prueba con un vuelo corto de reconocimiento y trae los datos a casa.",P_PETARDO,1800,4},
    {"La vuelta a Talos","Deja el punto más bajo de la órbita por encima de 50 km y apaga el motor. Vigila el periapsis en el mapa.",P_CHISPA,4000,10},
    {"Un paso en el vacío","En una órbita segura, abre Acciones y sal de la nave. Usa el cable para volver a la escotilla.",P_GORRION,4700,12},
    {"Faro de guardia","Pon en órbita de Talos un puerto Nexo en la punta, una antena y paneles abiertos. Déjalo en la flota para reunir ciencia.",P_NEXO,6400,18},
    {"Dos en la noche","Lanza otro Nexo. Busca el puerto en Acciones y acerca las naves a 5 km y 30 m/s relativos. Activa la aproximación.",P_NEXO,10800,28},
    {"Gasolinera orbital","Con dos naves acopladas, usa Acciones para enviar o recibir combustible líquido. Deja espacio libre en un tanque.",P_S2,7400,16},
    {"Polvo de Nix","Posa un vehículo en Nix. Usa el motor para frenar y despliega las patas antes del contacto.",P_GARZA,15000,35},
    {"Luz en el cráter","Lleva una bodega Pionera a Nix. Monta el laboratorio y el generador, recoge una muestra y analiza con luz solar.",P_PIONERA,22500,55}
};
void faro(int i)
{
    if (pa.libre || (pa.logros&(1u<<i))) return;
    pa.logros|=1u<<i;
    aviso(TURQ_,"Faros   ·   %s",reto[i].nombre);
}
int faros_pendientes(void)
{
    int n=pa.observacion>=1;
    for (int i=0;i<NFAROS;i++) n+=((pa.logros&~pa.cobrados)>>i)&1;
    return n;
}
static int observatorios(void)
{
    int n=0;
    for (int i=0;i<NFLOTA;i++) {
        const Barco *b=pa.flota+i;
        if (!b->usada || b->estado!=S_VUELO || b->cuerpo!=BRISA || !b->solares ||
            !nexo_puerto(b) || !nave_marca(&b->v,F_ANTENA) || !nave_marca(&b->v,F_SOLAR)) continue;
        const Cuerpo *c=cuerpos+BRISA;
        Orbita o=orbita(c->mu,b->r,b->vel);
        if (o.e<1 && o.pe>c->radio+c->atm && o.ap<c->soi) n++;
    }
    return n;
}
void faros_avanzar(double dt)
{
    if (pa.libre || !(pa.logros&(1u<<FARO_PUERTO)) || pa.observacion>=12) return;
    int n=observatorios();
    if (n) pa.observacion=fmin(12,pa.observacion+dt*fmin(n,3)*cuerpos[BRISA].giro/(2*M_PI));
}
static void cobrar(int i)
{
    u32 marca=1u<<i;
    if (i<NFAROS && !(pa.logros&~pa.cobrados&marca)) return;
    double fondos=pa.fondos,stock=pa.observacion; float ciencia=pa.ciencia;
    if (i==NFAROS) {
        if (stock<1) { aviso(ORO_,"Aún no hay una unidad de ciencia disponible"); return; }
        pa.ciencia+=floor(stock); pa.observacion-=floor(stock);
    } else {
        pa.cobrados|=marca;
        pa.fondos+=reto[i].fondos; pa.ciencia+=reto[i].ciencia;
    }
    if (!partida_guardar()) {
        pa.fondos=fondos; pa.ciencia=ciencia; pa.observacion=stock; pa.cobrados&=~marca;
        aviso(ROJO_,"No se pudo guardar"); return;
    }
    sonido(SO_CONTRATO); aviso(TURQ_,"+%.0f fondos    +%.0f ciencia",pa.fondos-fondos,pa.ciencia-ciencia);
}
void faros_cuadro(void)
{
    static int sel;
    if (pantalla_nueva) {
        sel=0;
        while (sel<NFAROS && (pa.cobrados&(1u<<sel))) sel++;
        for (int i=NFAROS-1;i>=0;i--) if (pa.logros&~pa.cobrados&(1u<<i)) sel=i;
    }
    if (en.nue&B_CIRC) { ir_a(PT_BASE); return; }
    sel=menu_mover(sel,NFAROS+1);
    for (int i=0;i<=NFAROS;i++) if (tocado(19,80+46*i,360,43)) sel=i;
    rect(0,0,ANCHO,ALTO,0xff181008); barra_agencia("Programa Faros");
    int n=0; for (int i=0;i<NFAROS;i++) n+=(pa.logros>>i)&1;
    texto(T_PEQ,24,51,TURQ_,IZQ,"RED CIVIL    /    %d DE %d HITOS",n,NFAROS);
    for (int i=0;i<=NFAROS;i++) {
        float y=80+i*46;
        int listo=i==NFAROS?pa.observacion>=1:!!(pa.logros&(1u<<i));
        int pagado=!!(pa.cobrados&(1u<<i));
        u32 color=pagado?TURQ_:listo?ORO_:GRIS_;
        rect(19,y,360,43,i==sel?PANEL2:PANEL);
        if (i==sel) rect(19,y,4,43,CORAL_);
        if (i<NFAROS) {
            if (i<NFAROS-1) linea(45,y+22,45,y+66,2,0xff67503e);
            disco(45,y+22,8,color); if (!listo) disco(45,y+22,5,TINTA);
        } else texto(T_NOR,45,y+7,TURQ_,CEN,"+");
        texto(T_NOR,66,y+7,i==sel?CREMA_:GRIS_,IZQ,"%s",i==NFAROS?"Observatorios":reto[i].nombre);
        texto(T_PEQ,365,y+11,color,DER,"%s",pagado?"OK":listo?"Cobrar":"");
    }
    panel(395,56,548,435);
    for (int j=0;j<5;j++) arco(665,164,45+25*j,46+25*j,.05f,3.09f,0x44469a8b);
    pieza_dib(sel==NFAROS?P_ANT:reto[sel].modelo,578,65,166,reloj*.52f);
    texto(T_PEQ,414,75,TURQ_,IZQ,sel==NFAROS?"RED":"HITO   %02d",sel+1);
    texto(T_TIT,413,238,CREMA_,IZQ,"%s",sel==NFAROS?"Observatorios":reto[sel].nombre);
    const char *s=sel==NFAROS?"Deja en órbita de Talos un Nexo con antena y paneles desplegados. Hasta tres naves generan una unidad cada una por día de Talos.":reto[sel].texto;
    parrafo(T_PEQ,415,284,500,GRIS_,s);
    if (sel==NFAROS) {
        texto(T_NOR,415,368,TURQ_,IZQ,"%d en órbita     ·     %.2f / 12 ciencia",observatorios(),pa.observacion);
        rect(415,402,505,4,TINTA); rect(415,402,505*pa.observacion/12,4,TURQ_);
    } else texto(T_NOR,415,368,ORO_,IZQ,"+%d fondos      +%d ciencia",reto[sel].fondos,reto[sel].ciencia);
    int ok=sel==NFAROS?pa.observacion>=1:!!(pa.logros&~pa.cobrados&(1u<<sel));
    rect(414,419,510,52,PANEL2);
    texto(T_NOR,669,430,ok?TURQ_:GRIS_,CEN,"%s",ok?"{X} Recoger":sel==NFAROS?"Recopilando datos":pa.cobrados&(1u<<sel)?"Recompensa recogida":"En curso");
    if (ok && ((en.nue&B_CRUZ) || tocado(414,419,510,52))) cobrar(sel);
    pie("{^} {v} Elegir      {X} Recoger      {O} Centro espacial");
}
