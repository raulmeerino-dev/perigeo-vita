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
    {"Luz en el cráter","Lleva una bodega Pionera a Nix. Monta el laboratorio y el generador, recoge una muestra y analiza con luz solar.",P_PIONERA,22500,55},
    {"Huellas de gato","Aterriza en Nix con tres o más patas apoyadas. El motor no es una quinta pata. Mancha insiste.",P_PATA,5800,15},
    {"Archivo Ámbar","Vuelve a Talos con termómetro y escudo por delante. Desciende a más de 900 m/s por las franjas de 50 a 35, 35 a 25 y 25 a 15 km. Recupera la nave.",P_ESCS,7200,15},
    {"Correo de Nix","Trae un experimento con valor científico tomado en el suelo de Nix. Recupera la nave en Talos.",P_TERMO,14200,32},
    {"Par de faros","Deja dos observatorios operativos en órbita de Talos. Al cobrar, la red produce un 50 % más de ciencia.",P_ANT,8500,14},
    {"Pisadas en Sira","Aterriza en Sira con al menos tres patas apoyadas. Frega quiere que el motor vuelva de una pieza.",P_PATA,11000,24},
    {"El frío de Sira","Toma una medida con valor científico en el suelo de Sira y recupera la nave con los datos en Talos.",P_TERMO,23000,45}
};
void faro(int i)
{
    if (pa.libre || (pa.logros&(1u<<i))) return;
    pa.logros|=1u<<i;
    aviso(TURQ_,"Hito   ·   %s",reto[i].nombre);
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
    if (pa.libre || !(pa.logros&(1u<<FARO_PUERTO))) return;
    int n=observatorios();
    if (n>=2) faro(FARO_RED);
    double factor=pa.cobrados&(1u<<FARO_RED)?1.5:1;
    if (n) pa.observacion=fmin(12,pa.observacion+factor*dt*fmin(n,3)*cuerpos[BRISA].giro/(2*M_PI));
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
int limite_hangar(void) { return pa.libre || pa.taller==2?MAXI:pa.taller?64:24; }
int limite_rampa(void) { return pa.libre || pa.rampa==2?0:pa.rampa?100:38; }
int coste_lanzamiento(const Plano *p)
{
    int precio=plano_precio(p);
    if (pa.libre || !p->n) return precio;
    Nave v; nave_de_plano(&v,p);
    int exceso=nave_geo(&v)->ni-limite_hangar();
    double peso=nave_masa(&v,NULL,NULL,NULL)-limite_rampa();
    return precio+120*(exceso>0?exceso:0)+(limite_rampa() && peso>0?65*(int)ceil(peso):0);
}
int ensayos_termicos(const Barco *b)
{
    u32 q=b->hitos>>24;
    return (q&1)+((q>>1)&1)+((q>>2)&1);
}
void registrar_entrada(Barco *b)
{
    if (b->estado!=S_VUELO || b->cuerpo!=BRISA || b->t0<0 || !b->v.n) return;
    double h=len(b->r)-cuerpos[BRISA].radio;
    if (h>50000 || h<15000 || dot(b->r,b->vel)>=0) return;
    u32 marca=1u<<(h>=35000?24:h>=25000?25:26);
    if ((b->hitos&marca) || !barco_tiene_exp(b,2)) return;
    const Hueco *base=b->v.h+nave_geo(&b->v)->bas[0];
    V3 vs=barco_vsup(b);
    if (base->abla>0 && len(vs)>900 && dot(norm(vs),qrot(b->q,v3(0,0,1)))<-.85) {
        b->hitos|=marca;
        if (ensayos_termicos(b)==3) sonido(SO_DATO);
    }
}
static void obras(int sel,int *confirmar)
{
    int taller=sel==NFAROS+1;
    u8 *nivel=taller?&pa.taller:&pa.rampa;
    int coste=*nivel?16500:5600;
    texto(T_PEQ,414,75,TURQ_,IZQ,"INFRAESTRUCTURA    /    NIVEL %d",1+*nivel);
    edificio_mini(taller,reloj*.36f);
    for (int j=0;j<3;j++) rect(790+j*43,82,39,5,j<=*nivel?TURQ_:PANEL2);
    texto(T_TIT,414,238,CREMA_,IZQ,"%s",taller?"Hangar de montaje":"Rampa de lanzamiento");
    parrafo(T_PEQ,414,286,500,GRIS_,taller?
        "Capacidad de 24, 64 y 128 piezas. Cada pieza extra requiere 120 fondos de montaje externo.":
        "Capacidad de 38 t, 100 t y sin límite de masa. Cada tonelada extra requiere 65 fondos de refuerzo.");
    int ok=*nivel<2 && pa.fondos>=coste;
    if (*nivel<2) texto(T_NOR,414,372,ORO_,IZQ,"Obra   ·   %d fondos",coste);
    rect(414,419,510,52,PANEL2);
    texto(T_NOR,669,430,ok?TURQ_:GRIS_,CEN,"%s",*nivel==2?"Ampliación completa":!ok?"Faltan fondos":*confirmar==sel?"{X} Confirmar obra":"{X} Ampliar");
    if (ok && ((en.nue&B_CRUZ)||tocado(414,419,510,52))) {
        if (*confirmar!=sel) { *confirmar=sel; return; }
        *confirmar=-1; pa.fondos-=coste; (*nivel)++;
        if (!partida_guardar()) { (*nivel)--; pa.fondos+=coste; aviso(ROJO_,"No se pudo guardar"); }
        else sonido(SO_INVESTIGA);
    }
}
static int ver_obras;
void faros_abrir(int obras)
{
    ver_obras=obras;
    ir_a(PT_FAROS);
}
void faros_cuadro(void)
{
    static int sel,tab,confirmar;
    if (pantalla_nueva) {
        sel=0;
        while (sel<NFAROS && (pa.cobrados&(1u<<sel))) sel++;
        for (int i=NFAROS-1;i>=0;i--) if (pa.logros&~pa.cobrados&(1u<<i)) sel=i;
    }
    if (en.nue&B_CIRC) { ir_a(pantalla_antes==PT_PROGRAMA?PT_PROGRAMA:PT_BASE); return; }
    if (pantalla_nueva) {
        if (ver_obras) sel=NFAROS+1;
        tab=sel>=8 && sel!=NFAROS; confirmar=-1; ver_obras=0;
    }
    int anterior=sel;
    if ((en.nue&(B_L|B_R)) || tocado(18,43,360,35)) { tab=!tab; sel=tab?8:0; }
    int filas=tab?NFAROS-8+3:9;
    int fila=tab?sel-8:(sel==NFAROS?8:sel);
    fila=menu_mover(fila,filas);
    for (int i=0;i<filas;i++) if (tocado(19,80+46*i,360,43)) fila=i;
    sel=tab?fila+8:fila==8?NFAROS:fila;
    if (anterior!=sel) confirmar=-1;
    rect(0,0,ANCHO,ALTO,0xff181008); barra_agencia("Hitos y mejoras");
    int n=0; for (int i=0;i<NFAROS;i++) n+=(pa.logros>>i)&1;
    texto(T_PEQ,24,51,TURQ_,IZQ,"{L}  %s  {R}",tab?"EXPLORACIÓN Y OBRAS":"PRIMEROS HITOS");
    texto(T_PEQ,366,51,CREMA_,DER,"%d / %d",n,NFAROS);
    for (int j=0;j<filas;j++) {
        int i=tab?8+j:j==8?NFAROS:j;
        float y=80+j*46;
        if (i>NFAROS) {
            int taller=i==NFAROS+1;
            rect(19,y,360,43,i==sel?PANEL2:PANEL);
            if (i==sel) rect(19,y,4,43,CORAL_);
            texto(T_NOR,38,y+7,CREMA_,IZQ,"%s",taller?"Hangar":"Rampa");
            texto(T_PEQ,364,y+11,ORO_,DER,"Nivel %d",1+(taller?pa.taller:pa.rampa));
            continue;
        }
        int listo=i==NFAROS?pa.observacion>=1:!!(pa.logros&(1u<<i));
        int pagado=!!(pa.cobrados&(1u<<i));
        u32 color=pagado?TURQ_:listo?ORO_:GRIS_;
        rect(19,y,360,43,i==sel?PANEL2:PANEL);
        if (i==sel) rect(19,y,4,43,CORAL_);
        if (i<NFAROS) {
            if (i!=7 && i<NFAROS-1) linea(45,y+22,45,y+66,2,0xff67503e);
            disco(45,y+22,8,color); if (!listo) disco(45,y+22,5,TINTA);
        } else texto(T_NOR,45,y+7,TURQ_,CEN,"+");
        texto(T_NOR,66,y+7,i==sel?CREMA_:GRIS_,IZQ,"%s",i==NFAROS?"Observatorios":reto[i].nombre);
        texto(T_PEQ,365,y+11,color,DER,"%s",pagado?"OK":listo?"Cobrar":"");
    }
    panel(395,56,548,435);
    if (sel>NFAROS) { obras(sel,&confirmar); pie("{L} {R} Sección     {X} Ampliar     {O} Volver"); return; }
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
    pie("{L} {R} Sección     {^} {v} Elegir      {X} Recoger      {O} Volver");
}
