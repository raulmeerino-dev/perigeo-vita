#include "nexo.h"
/* Frente de Nimbo. El tiempo, los vuelos y el presupuesto son los de la agencia. */
#include "juego.h"
#include "operaciones.h"

enum { FOTO, ATAQUE, ABORDAJE };
typedef struct {
    const char *titulo, *nombre, *texto, *nave;
    int tipo, astro, alt, radio, tec, fondos, ciencia;
    double fase;
} Orden;
static const Orden orden[]={
    {"Ojos en la costa","Puesto Nimbo","Una antena sigue nuestros lanzamientos. Fotografía el puesto desde el aire con la cámara Lince.","Vigía",FOTO,BRISA,0,85,-1,2400,8,.045},
    {"Silencio de radio","Puesto Nimbo","Las imágenes confirman una estación de escucha. Inutilízala con una salva Azor.","Cernícalo",ATAQUE,BRISA,0,115,0,4600,14,.045},
    {"Huella de hielo","Satélite Velo","El puesto enviaba datos a un repetidor. Usa Lince para identificarlo desde el espacio.","Gavilán",FOTO,BRISA,104,300,1,7100,25,1.3},
    {"Cielo cerrado","Satélite Velo","Interrumpe las transmisiones de Velo. Lanza una salva Azor cuando entre en alcance.","Gavilán",ATAQUE,BRISA,104,225,2,9800,38,1.3},
    {"Carga fantasma","Carguero Mota","Aborda el carguero con una lanzadera tripulada. Elige entre robar los planos del motor o recuperar su carga.","Gavilán",ABORDAJE,BRISA,118,8,3,15500,40,2.1},
    {"La ruta de Nix","Transporte Sable","Sable abastece la colonia rival. Aborda la nave para apoderarte de su archivo de rutas o de sus reservas.","Argos",ABORDAJE,BRISA,162,7,4,21000,60,4.4},
    {"Cara oculta","Estación Umbral","La ruta termina en Nix. Fotografía la antena de Umbral con Lince durante un sobrevuelo bajo.","Gavilán",FOTO,GUIJA,0,140,5,32000,90,.85},
    {"Última señal","Estación Umbral","Regresa a Umbral con un Azor y destruye el último enlace de la red Nimbo.","Gavilán",ATAQUE,GUIJA,0,105,5,51000,145,.85},
    {"Defensa","Radar Coral","","",ATAQUE,BRISA,0,180,0,0,0,-.16},
    {"Defensa","Satélite Lobo","","",ATAQUE,BRISA,130,260,2,0,0,2.7},
    {"Defensa","Base Ceniza","","",ATAQUE,BRISA,0,180,0,0,0,1.76},
    {"Defensa","Puesto Boreal","","",ATAQUE,GUIJA,0,145,5,0,0,2.95},
    {"Patrulla","Caravana Duna","","",ATAQUE,BRISA,0,135,0,5200,12,-.052},
    {"Patrulla","Columna Ópalo","","",ATAQUE,GUIJA,0,125,5,18500,40,1.42}
};
static const struct { const char *nombre,*desc; int coste,anterior,pieza; } proyecto[OP_NTEC]={
    {"Control Azor","Activa el lanzador Azor contra puestos de superficie. Cada grupo equipado aporta una salva.",6,-1,P_AZOR},
    {"Óptica orbital","Permite identificar satélites con Lince y aumenta un 25 % su alcance de reconocimiento.",12,0,P_LINCE},
    {"Intercepción orbital","Habilita las plataformas autónomas y el ataque a satélites. Monta Mirlo, antena, batería, paneles y Azor en el hangar.",28,1,P_AZOR},
    {"Lanzadera de enlace","Permite abordar cargueros desde una nave tripulada con antena. Iguala la velocidad antes de enviar la lanzadera.",42,2,P_GORRION},
    {"Bodega presurizada","Permite abordar transportes pesados y duplica los fondos extra al recuperar carga.",60,3,P_ALBATROS},
    {"Red de espacio profundo","Permite operar en Nix. El enlace lunar reduce a la mitad la energía que consume cada operación.",95,4,P_ANT}
};
typedef struct {
    V3 r,v;
    double t,encendido;
    int id,libre;
    float mando_x,mando_y;
} Capsula;
static Capsula carga;
static struct {
    int id,botin,remoto;
    double inicio,fin,destello;
    V3 salida;
} curso;
static int tiene(int tec) { return tec<0 || pa.libre || pa.hechos[OP_TEC+tec]; }
static int pieza(const Barco *b,int p)
{
    for (int i=0;i<b->v.n;i++) if (b->v.h[i].p==p && !(b->v.h[i].est&E_USADO)) return i;
    return -1;
}
int op_actual(void)
{
    for (int i=0;i<OP_TOTAL;i++) if (!pa.hechos[OP_INICIO+i]) return i;
    return OP_TOTAL;
}

/* Campos libres del registro de progreso de 0.12. El bit 23 es del catálogo. */
enum { ELEGIDO=7<<20, NBLANCOS=LEN(orden)-OP_TOTAL };
static int movil(int id) { return id==OP_TOTAL+4 || id==OP_TOTAL+5; }
static int destruido(int i) { return pa.fase_ayuda & (1<<(24+i)); }
static int seleccionado(void)
{
    int i=(pa.fase_ayuda&ELEGIDO)>>20;
    return i>0 && i<=NBLANCOS && !destruido(i-1)?i:0;
}
static void elegir(int i) { pa.fase_ayuda=(pa.fase_ayuda&~ELEGIDO)|(i<<20); }
static int objetivo(void)
{
    int i=seleccionado(),a=op_actual();
    return i?OP_TOTAL+i-1:a==OP_TOTAL?LEN(orden):a;
}
static int salvas(const Barco *b)
{
    int n=0;
    for (int i=0;i<b->v.n;i++) if (b->v.h[i].p==P_AZOR && !(b->v.h[i].est&E_USADO)) n++;
    return n;
}
int op_plataforma(const Barco *b)
{
    if (!tiene(2) || b->estado!=S_VUELO || pieza(b,P_MIRLO)<0 || pieza(b,P_BAT)<0 ||
        pieza(b,P_SOLAR)<0 || pieza(b,P_ANT)<0 || !salvas(b)) return 0;
    const Cuerpo *c=cuerpos+b->cuerpo;
    Orbita o=orbita(c->mu,b->r,b->vel);
    return o.pe>c->radio+c->atm && o.ap<c->soi && o.e<1;
}
void op_reinicia(void) { memset(&curso,0,sizeof curso); }
int op_en_curso(void) { return curso.fin>0; }
static int alcance(const Orden *o) { return o->radio*(o->tipo==FOTO && tiene(1)?1250:1000); }

/* Los puestos rotan con su mundo. Los vehículos siguen órbitas circulares
   ecuatoriales incluso mientras se pilota otra nave. */
int op_contacto(int id,double t,V3 *r,V3 *v)
{
    if (id<0 || id>=LEN(orden)) return 0;
    const Orden *o=orden+id;
    const Cuerpo *c=cuerpos+o->astro;
    if (o->alt) {
        double radio=c->radio+1000*o->alt, n=sqrt(c->mu/(radio*radio*radio));
        *r=rotz(v3(radio,0,0),o->fase+t*n);
        *v=mul(v3(-r->y,r->x,0),n);
    } else {
        double fase=o->fase,w=c->giro;
        if (movil(id)) {
            double a=t*(o->astro==BRISA?.006:.004);
            fase+=.009*sin(a);
            w+=.009*cos(a)*(o->astro==BRISA?.006:.004);
        }
        V3 u=rotz(o->astro==BRISA?base_dir:v3(1,0,0),fase);
        *r=mul(a_inercial(o->astro,u,t),c->radio+suelo(o->astro,u)+3);
        *v=mul(v3(-r->y,r->x,0),w);
    }
    return 1;
}
/* Dinámica en coordenadas inerciales del astro actual. La asistencia del
   Azor es un muelle virtual de corto alcance, con empuje y energía acotados.
   La carga libre viaja sin asistencia. El mapa usa el mismo integrador. */
static double altura_local(int c,V3 r,double t)
{
    const Cuerpo *k=cuerpos+c;
    double h=len(r)-k->radio;
    return h>12000?h:h-suelo(c,a_fijo(c,norm(r),t));
}
/* Mando de juego en el plano de la cámara. Al soltarlo vuelve la ayuda Azor. */
static void palanca(Capsula *p)
{
    p->mando_x=en.lx; p->mando_y=-en.ly;
    if (en.toque==1 && en.tx>210 && en.tx<725 && en.ty>90 && en.ty<440) {
        p->mando_x=clampf((en.tx-480)/120,-1,1);
        p->mando_y=clampf((272-en.ty)/120,-1,1);
    }
}
static V3 derecha(V3 d,V3 arriba)
{
    V3 lado=cross(d,arriba);
    return len(lado)>.01?norm(lado):norm(cross(d,fabs(d.z)<.9?v3(0,0,1):v3(1,0,0)));
}
static int mover(Capsula *p,double hasta,double paso)
{
    int c=orden[p->id].astro;
    const Cuerpo *k=cuerpos+c;
    V3 r,v;
    op_contacto(p->id,p->t,&r,&v);
    while (p->t<hasta) {
        double h=fmin(paso,hasta-p->t);
        V3 d=sub(r,p->r);
        V3 a=mul(norm(p->r),-k->mu/dot(p->r,p->r));
        double rho=densidad(c,len(p->r)-k->radio);
        if (rho>0) {
            V3 aire=sub(p->v,mul(v3(-p->r.y,p->r.x,0),k->giro));
            a=mad(a,aire,-fmin(.9/h,rho*len(aire)*.00008));
        }
        if (!p->libre && p->t-p->encendido<110) {
            V3 campo=add(mul(d,.4),mul(sub(v,p->v),1.1));
            V3 ayuda=mul(campo,fmin(1,140/fmax(1,len(campo))));
            float fuerza=hypotf(p->mando_x,p->mando_y);
            if (fuerza>.12f) {
                V3 frente=norm(d),lado=derecha(frente,norm(p->r));
                V3 giro=add(mul(lado,p->mando_x),mul(cross(lado,frente),p->mando_y));
                ayuda=lerp3(ayuda,mul(norm(giro),140),fmin(1,fuerza));
            }
            a=add(a,ayuda);
        }
        p->r=mad(mad(p->r,p->v,h),a,.5*h*h);
        p->v=mad(p->v,a,h); p->t+=h;
        op_contacto(p->id,p->t,&r,&v);
        V3 segmento=sub(sub(r,p->r),d);
        double u=clampd(-dot(d,segmento)/fmax(1e-12,dot(segmento,segmento)),0,1);
        if (len(mad(d,segmento,u))<(orden[p->id].alt?32:75)) return 1;
        if (altura_local(c,p->r,p->t)<=0 || p->t-p->encendido>=180) return -1;
    }
    return 0;
}
static const char *impedimento(const Barco *b,const Orden *o,double t,int lanzado)
{
    if (b->estado!=S_VUELO) return "Despega primero";
    if (b->cuerpo!=o->astro) return o->astro==GUIJA?"Viaja a Nix":"Vuelve a Talos";
    if (!tiene(o->tec)) return proyecto[o->tec].nombre;
    if (!lanzado && b->energia<(tiene(5)?2:4)) return "Sin energía";
    if (o->tipo==FOTO && pieza(b,P_LINCE)<0) return "Falta Lince";
    if (o->tipo==ATAQUE && !nave_tripu(&b->v) && !tiene(2)) return "Intercepción orbital";
    if (o->tipo==ATAQUE && !lanzado && pieza(b,P_AZOR)<0) return "Falta Azor";
    if (o->tipo==ATAQUE && !lanzado && !nave_tripu(&b->v)) {
        if (pieza(b,P_ANT)<0) return "Falta antena";
        if (pieza(b,P_BAT)<0) return "Falta batería";
        if (pieza(b,P_SOLAR)<0) return "Faltan paneles";
        if (!op_plataforma(b)) return "Estabiliza la órbita";
    }
    if (o->tipo==ABORDAJE && (!nave_tripu(&b->v) || !nave_marca(&b->v,F_ANTENA))) return "Faltan piloto o antena";
    double h=altura_local(b->cuerpo,b->r,t);
    if (o->alt && h<cuerpos[b->cuerpo].atm) return "Sal al espacio";
    if (!o->alt && h<5000) return "Sube a 5 km";
    V3 r,v; op_contacto((int)(o-orden),t,&r,&v);
    V3 d=sub(r,b->r);
    if (len(d)>alcance(o)) return "Fuera de alcance";
    double f=clampd(-dot(b->r,d)/fmax(1,dot(d,d)),0,1);
    if (altura_local(b->cuerpo,mad(b->r,d,f),t)<-1) return "Sin visibilidad";
    if (!o->alt) for (int j=1;j<8;j++)
        if (altura_local(b->cuerpo,mad(b->r,d,j/8.),t)<0) return "Terreno interpuesto";
    if (o->tipo==ABORDAJE && len(sub(v,b->vel))>30) return "Iguala velocidad";
    return NULL;
}
static int equipado(const Barco *b)
{
    return pieza(b,P_LINCE)>=0 || pieza(b,P_AZOR)>=0 || (nave_tripu(&b->v) && nave_marca(&b->v,F_ANTENA));
}
/* Se guarda la identidad del contacto, para no orientar la nave al blanco
   siguiente al completar una operación. Los primeros índices son planetas. */
const char *op_rumbo(const Barco *b,double t,V3 *d)
{
    if (b->objetivo>=128) return nexo_rumbo(b,d);
    int id=(int)b->objetivo-NCUERPOS-1;
    if (id<0 || id>=LEN(orden) || id!=objetivo() || b->cuerpo!=orden[id].astro) return NULL;
    if (d) { V3 r,v; op_contacto(id,t,&r,&v); *d=sub(r,b->r); }
    return orden[id].nombre;
}
void op_ciclar(Barco *b)
{
    int id=objetivo();
    if ((!b->objetivo || b->objetivo==NCUERPOS) && id<LEN(orden) && b->cuerpo==orden[id].astro && equipado(b))
        b->objetivo=NCUERPOS+1+id;
    else if (b->objetivo>NCUERPOS) b->objetivo=1;
    else b->objetivo=(cuerpo_objetivo(b)+1)%NCUERPOS+1;
}
const char *op_accion(const Barco *b,int alternativa)
{
    int id=objetivo();
    if (id==LEN(orden) || op_en_curso() || !equipado(b)) return NULL;
    int tipo=orden[id].tipo;
    if (alternativa && tipo==ATAQUE && !orden[id].alt && pieza(b,P_AZOR)>=0) return "Soltar sin motor";
    if (alternativa) return tipo==ABORDAJE?"Abordar y robar carga":NULL;
    return tipo==FOTO?"Reconocer con Lince":tipo==ATAQUE?"Disparar Azor":"Abordar y robar planos";
}
int op_empezar(Barco *b,int alternativa)
{
    if (!op_accion(b,alternativa)) return 0;
    int id=objetivo(); const Orden *o=orden+id;
    const char *f=impedimento(b,o,pa.t,0);
    if (f) { aviso(ORO_,"%s · %s",o->nombre,f); sonido(SO_NO); return 0; }
    curso.id=id; curso.botin=alternativa;
    curso.inicio=pa.t; curso.salida=b->r;
    curso.fin=pa.t+(o->tipo==ABORDAJE?8:o->tipo==ATAQUE?180:2);
    curso.destello=0; curso.remoto=0;
    b->energia-=tiene(5)?2:4;
    if (o->tipo==ATAQUE) {
        carga=(Capsula){.id=id,.libre=alternativa,.t=pa.t,.encendido=pa.t};
        barco_soltar_azor(b,pieza(b,P_AZOR),&carga.r,&carga.v);
        curso.salida=carga.r;
    }
    sonido(o->tipo==ATAQUE?SO_ENCIENDE:SO_ACEPTAR);
    return 1;
}
static int completar(int id)
{
    const Orden *o=orden+id;
    if (o->tipo==ATAQUE && !o->alt) {
        V3 r,v; op_contacto(id,pa.t,&r,&v); marcar_impacto(o->astro,r,pa.t);
    }
    if (id>=OP_TOTAL) {
        pa.fase_ayuda|=1<<(24+id-OP_TOTAL); elegir(0);
        if (!pa.libre) { pa.fondos+=o->fondos; pa.ciencia+=o->ciencia; }
        sonido(SO_EXPLOTA);
        if (!pa.libre && movil(id)) aviso(TURQ_,"%s · +%d fondos   +%d ciencia",o->nombre,o->fondos,o->ciencia);
        else aviso(TURQ_,"%s neutralizado",o->nombre);
        return 1;
    }
    pa.hechos[OP_INICIO+id]=1;
    int dinero=o->fondos,ciencia=o->ciencia;
    if (o->tipo==ABORDAJE) {
        if (curso.botin) dinero+=tiene(4)?20000:10000;
        else ciencia+=45;
    }
    pa.fondos+=dinero; pa.ciencia+=ciencia; pa.fama+=id+1;
    sonido(o->tipo==ATAQUE?SO_EXPLOTA:SO_CONTRATO);
    aviso(TURQ_,"%s · +%d fondos   +%d ciencia",o->titulo,dinero,ciencia);
    return 1;
}
int op_avanza(Barco *b,double t)
{
    if (!op_en_curso()) return 0;
    int id=curso.id;
    const Orden *o=orden+id;
    if (o->tipo==ATAQUE) {
        double inicio=carga.t;
        int estado=mover(&carga,t,.04);
        if (!estado) return 0;
        curso.fin=0;
        if (estado<0) {
            curso.remoto=0;
            if (altura_local(o->astro,carga.r,t)<=0) marcar_impacto(o->astro,carga.r,t);
            if (b==&act && altura_local(o->astro,carga.r,t)<8)
                escena_impacto(o->astro,carga.r,mul(v3(-carga.r.y,carga.r.x,0),cuerpos[o->astro].giro),1.5f,0);
            aviso(ORO_,"Salva perdida · Sin impacto"); return 1;
        }
        V3 r,v; op_contacto(id,t,&r,&v);
        if (b==&act && b->cuerpo==o->astro)
            escena_impacto(o->astro,mad(r,v,inicio-t),v,o->alt?2.2f:3.5f,curso.remoto || len(sub(r,b->r))<250);
        curso.destello=t+1.6;
        return completar(id);
    }
    if (id!=objetivo() || impedimento(b,o,t,1)) {
        op_reinicia(); aviso(ORO_,"Contacto perdido"); return 0;
    }
    if (t<curso.fin) return 0;
    curso.fin=0; curso.destello=t+1.6;
    return completar(id);
}
static const Nave *rival(const Orden *o)
{
    static Nave v; static int previo=-1;
    if (previo!=o->tipo) {
        Plano p; Pila pila={0}; previo=o->tipo;
        pila.n=o->tipo==ABORDAJE?5:3;
        pila.h[0].p=P_MIRLO; pila.h[1].p=P_S1;
        pila.h[1].lat[1]=P_SOLAR+1; pila.h[1].nlat[1]=2;
        if (pila.n==5) { pila.h[2].p=P_S2; pila.h[3].p=P_LAB; }
        pila.h[pila.n-1].p=P_COLIBRI;
        plano_de_pila(&p,&pila); nave_de_plano(&v,&p);
    }
    return &v;
}
static void miniatura(const Orden *o,float x,float y,float tam)
{
    if (movil((int)(o-orden))) movil_mini(x,y,tam,reloj*.55f);
    else if (!o->alt) puesto_mini(x,y,tam,reloj*.35f);
    else nave_mini(rival(o),x,y,tam,tam,reloj*.45f);
}
static void compra(int i)
{
    if (tiene(i)) { aviso(TURQ_,"Proyecto completado"); return; }
    if (!tiene(proyecto[i].anterior)) { aviso(ORO_,"Investiga primero %s",proyecto[i-1].nombre); return; }
    if (pa.ciencia<proyecto[i].coste) { aviso(ORO_,"Faltan %.1f de ciencia",proyecto[i].coste-pa.ciencia); return; }
    pa.ciencia-=proyecto[i].coste; pa.hechos[OP_TEC+i]=1;
    if (!partida_guardar()) {
        pa.ciencia+=proyecto[i].coste; pa.hechos[OP_TEC+i]=0;
        aviso(ROJO_,"No se pudo guardar"); return;
    }
    sonido(SO_INVESTIGA);
}
/* El lanzamiento del silo comparte terreno, reloj y simulador con el vuelo.
   La resolución del ataque es táctica, como en las salvas desde una nave. */
static Barco misil;
static double salida_silo,fin_silo;
static int resultado;
static int silo=-1, confirmar=-1;
/* El mando del Azor no modifica la actitud de la nave que lo soltó. */
int op_remoto(void)
{
    return curso.remoto && (op_en_curso() || curso.destello>pa.t) &&
        act.cuerpo==orden[curso.id].astro;
}
int op_mando(void)
{
    if (!op_en_curso() || orden[curso.id].tipo!=ATAQUE || carga.libre) return 0;
    if ((en.nue&B_SELECT) || tocado(736,167,216,167) || (curso.remoto && tocado(720,460,240,84))) {
        curso.remoto=!curso.remoto; sonido(SO_MOVER);
        carga.mando_x=carga.mando_y=0;
        return 1;
    }
    if (!op_remoto()) return 0;
    if (en.nue&B_CIRC) { curso.remoto=0; carga.mando_x=carga.mando_y=0; }
    else palanca(&carga);
    return 1;
}
int op_camara(const Barco *b,V3 *foco,V3 *mira,V3 *vertical,float *dist)
{
    int tierra=silo>=0 && b==&misil;
    if (tierra) {
        if (pa.t-salida_silo<10 && !resultado) return 0;
    } else if (b!=&act || !op_remoto()) return 0;
    int id=tierra?silo:curso.id;
    V3 r,v; op_contacto(id,pa.t,&r,&v);
    int fin=tierra?resultado!=0:!op_en_curso();
    *vertical=norm(r);
    if (fin) {
        *foco=tierra && resultado<0?misil.r:r;
        V3 arriba=norm(*foco),este=norm(cross(v3(0,0,1),arriba));
        *mira=norm(mad(este,arriba,-.47)); *dist=tierra?56:36;
    } else {
        *foco=carga.r;
        V3 frente=norm(sub(r,carga.r));
        V3 lado=derecha(frente,norm(carga.r));
        *vertical=norm(cross(lado,frente));
        /* El stick derecho solo desplaza la cámara. Al soltarlo se
           recupera la vista trasera y la distancia de seguimiento. */
        double ang=en.rx*1.35;
        V3 vista=mad(mul(frente,cos(ang)),lado,sin(ang));
        *mira=norm(mad(vista,*vertical,-.11));
        *dist=(tierra?12:6.5f)*(1+en.ry*(en.ry<0?.36f:1.6f));
        *foco=mad(*foco,*vertical,.19*(*dist));
    }
    return 1;
}
void op_pantalla(void)
{
    int id=silo>=0?silo:curso.id;
    V3 r,v; op_contacto(id,pa.t,&r,&v);
    if (silo<0 && !op_en_curso()) return;
    if (silo<0) {
        panel(16,16,270,74);
        texto(T_NOR,30,23,TURQ_,IZQ,"AZOR    /    ENLACE");
        texto(T_PEQ,30,55,CREMA_,IZQ,"%s   ·   %.1f km",orden[id].nombre,len(sub(r,carga.r))*.001);
    }
    if (fabsf(en.rx)>.1f) {
        panel(248,470,464,48);
        texto(T_NOR,480,480,CREMA_,CEN,"Vista lateral    ·    Suelta el stick derecho");
        return;
    }
    float dx=carga.mando_x*56,dy=-carga.mando_y*56;
    arco(480,215,19,21,0,2*M_PI,0x809edfcau);
    linea(467+dx,215+dy,493+dx,215+dy,2,ORO_);
    linea(480+dx,202+dy,480+dx,228+dy,2,ORO_);
    rect(185,456,590,71,PANEL);
    texto(T_PEQ,480,461,TURQ_,CEN,"Stick derecho   ·   Girar y acercar la cámara");
    texto(T_NOR,480,484,CREMA_,CEN,silo>=0?"Stick o táctil   ·   Suelta para asistencia":"Stick o táctil    ·    Suelta para asistencia    {O} Nave");
}
static void lanzar_silo(int id)
{
    if (id>=LEN(orden) || orden[id].astro!=BRISA || orden[id].alt || orden[id].tipo!=ATAQUE) {
        aviso(ORO_,"El silo solo ataca puestos de Talos"); return;
    }
    if (!tiene(0)) { aviso(ORO_,"Investiga Control Azor"); return; }
    if (!pa.libre && pa.fondos<1200) { aviso(ORO_,"Necesitas 1200 fondos"); return; }
    if (confirmar!=id) { confirmar=id; sonido(SO_MOVER); return; }
    if (fabs(orden[id].fase)>.2) { aviso(ORO_,"Fuera de alcance · Usa una nave"); return; }
    confirmar=-1; silo=id; salida_silo=pa.t; resultado=0; fin_silo=0;
    if (!pa.libre) pa.fondos-=1200;
    Pila p={0}; Plano plano;
    p.n=3; p.h[0].p=P_NARIZ; p.h[1].p=P_MIRLO; p.h[2].p=P_PETARDO;
    p.h[2].lat[0]=P_ALETA+1; p.h[2].nlat[0]=4;
    plano_de_pila(&plano,&p); barco_en_rampa(&misil,&plano,pa.t);
    escena_reiniciar(); neventos=0; misil.gas=1; barco_etapa(&misil,pa.t); sonido(SO_ENCIENDE);
}
static void vuelo_silo(float dt)
{
    double inicio=pa.t;
    if (!resultado && pa.t-salida_silo<10) {
        for (double resto=dt*(pa.t-salida_silo>3?4:1);resto>0;) {
            double h=fmin(.015,resto);
            barco_paso(&misil,pa.t,h,v3(0,0,0)); pa.t+=h; resto-=h;
        }
        escena_eventos(&misil,pa.t); neventos=0; escena_simular(&misil,pa.t,pa.t-inicio);
        carga=(Capsula){.id=silo,.r=misil.r,.v=misil.vel,.t=pa.t,.encendido=pa.t};
        if (misil.estado==S_PERDIDA) resultado=-1;
    } else if (!resultado) {
        palanca(&carga);
        resultado=mover(&carga,pa.t+dt*6,.04);
        pa.t=carga.t; misil.r=carga.r; misil.vel=carga.v;
        V3 z=norm(barco_vsup(&misil)), x=norm(cross(z,v3(0,0,1)));
        misil.q=qbase(x,cross(z,x),z);
        escena_simular(&misil,pa.t,pa.t-inicio);
    }
    if (resultado && fin_silo) pa.t+=dt;
    flota_avanza(inicio,pa.t-inicio);
    if (resultado && !fin_silo) {
        fin_silo=reloj;
        V3 centro,v; op_contacto(silo,pa.t,&centro,&v);
        if (resultado>0) {
            completar(silo);
            escena_impacto(BRISA,centro,v,4,1);
        } else {
            if (altura_local(BRISA,misil.r,pa.t)<=0) marcar_impacto(BRISA,misil.r,pa.t);
            if (altura_local(BRISA,misil.r,pa.t)<8)
                escena_impacto(BRISA,misil.r,mul(v3(-misil.r.y,misil.r.x,0),cuerpos[BRISA].giro),2,1);
            aviso(ORO_,"Sin impacto");
        }
        if (!partida_guardar()) aviso(ROJO_,"No se pudo guardar");
    }
    float t=pa.t-salida_silo;
    Vista vi={.6f,.13f+.1f*fminf(4,t),8+fminf(t,4)*1.3f};
    if (resultado) {
        misil.estado=S_PERDIDA;
        if (fin_silo!=reloj) escena_simular(&misil,pa.t,dt);
    }
    escena_vuelo(&misil,pa.t,&vi,t<.09f);
    if (!resultado) {
        panel(20,20,280,86);
        texto(T_NOR,34,32,CREMA_,IZQ,"SILO    /    TALOS");
        texto(T_PEQ,34,68,ORO_,IZQ,"%s   ·   T + %.1f s",orden[silo].nombre,t);
        panel(720,20,220,200);
        miniatura(orden+silo,748,26,164);
        V3 blanco,v;
        op_contacto(silo,pa.t,&blanco,&v);
        texto(T_PEQ,830,188,ORO_,CEN,"%.1f km   ·   %.0f m/s",len(sub(blanco,carga.r))*.001,len(barco_vsup(&misil)));
    }
    if (!resultado && t>=10) op_pantalla();
    if (resultado && reloj-fin_silo>=1.55) { silo=-1; escena_reiniciar(); }
}
static void arsenal(int *sel)
{
    int previo=*sel;
    *sel=menu_mover(*sel,1+NBLANCOS);
    for (int i=0;i<=NBLANCOS;i++) if (tocado(24,110+i*39,342,37)) *sel=i;
    int actual=op_actual(),i=*sel;
    int id=i?OP_TOTAL+i-1:actual==OP_TOTAL?LEN(orden):actual;
    if (previo!=i) confirmar=-1;
    for (int j=0;j<=NBLANCOS;j++) {
        float y=110+j*39;
        int fin=j?!!destruido(j-1):actual==OP_TOTAL;
        rect(24,y,342,37,j==i?PANEL2:0x45180806u);
        if (j==i) rect(24,y,4,37,CORAL_);
        texto(T_NOR,38,y+5,fin?GRIS_:CREMA_,IZQ,"%s",j?orden[OP_TOTAL+j-1].nombre:"Frente de Nimbo");
        if (fin) texto(T_PEQ,350,y+8,GRIS_,DER,"OK");
        else if (j==seleccionado()) texto(T_PEQ,350,y+8,TURQ_,DER,"ACTIVO");
    }
    int fl=-1;
    for (int j=0;j<NFLOTA;j++) if (pa.flota[j].usada && op_plataforma(pa.flota+j)) {
        fl=j; if (id<LEN(orden) && pa.flota[j].cuerpo==orden[id].astro) break;
    }
    if (fl<0) parrafo(T_PEQ,36,394,320,GRIS_,"Monta Mirlo, antena, batería, paneles y Azor. Pon tu plataforma en órbita y vuelve al centro espacial.");
    else {
        Barco *b=pa.flota+fl;
        texto(T_PEQ,38,391,TURQ_,IZQ,"%s   ·   %d salvas",b->nombre,salvas(b));
        rect(24,425,342,56,PANEL2);
        texto(T_NOR,195,438,CREMA_,CEN,"{T} Pilotar en órbita");
        if ((en.nue&B_TRI) || tocado(24,425,342,56)) { pilotar_flota(fl); return; }
    }
    if (id>=LEN(orden) || (i && destruido(i-1))) {
        texto(T_NOR,665,260,TURQ_,CEN,i?"Objetivo neutralizado":"Frente completado"); return;
    }
    const Orden *o=orden+id;
    int tierra=o->tipo==ATAQUE && !o->alt && o->astro==BRISA && fabs(o->fase)<=.2;
    miniatura(o,581,110,163);
    texto(T_PEQ,410,124,TURQ_,IZQ,"%s",cuerpos[o->astro].nombre);
    texto(T_PEQ,916,124,ORO_,DER,"%s",movil(id)?"Patrulla móvil":o->alt?"Órbita":"Superficie");
    texto(T_TIT,408,276,CREMA_,IZQ,"%s",o->nombre);
    if (!tiene(o->tec)) texto(T_PEQ,408,322,GRIS_,IZQ,"Investiga   %s",proyecto[o->tec].nombre);
    else if (movil(id)) texto(T_PEQ,408,322,GRIS_,IZQ,pa.libre?"Objetivo móvil   ·   Ajusta el vuelo del Azor": "Patrulla   ·   %d fondos   +%d ciencia",o->fondos,o->ciencia);
    else texto(T_PEQ,408,322,GRIS_,IZQ,"%s",
        tierra?"Silo, nave o plataforma orbital":o->tipo==ATAQUE?"Nave o plataforma orbital":o->tipo==FOTO?"Reconocimiento con Lince":"Abordaje tripulado");
    rect(408,365,512,49,PANEL2);
    texto(T_NOR,664,375,TURQ_,CEN,i==seleccionado()?"{X} Abrir hangar":"{X} Fijar objetivo de vuelo");
    if ((en.nue&B_CRUZ) || tocado(408,365,512,49)) {
        confirmar=-1;
        if (i==seleccionado()) ir_a(PT_HANGAR);
        else { elegir(i); if (!partida_guardar()) aviso(ROJO_,"No se pudo guardar"); sonido(SO_ACEPTAR); }
    }
    if (tierra) {
        rect(408,432,512,49,PANEL2);
        texto(T_NOR,664,442,confirmar==id?CORAL_:ORO_,CEN,"%s",confirmar==id?"{C} Confirmar lanzamiento":pa.libre?"{C} Lanzar desde el silo":"{C} Silo    ·    1200 fondos");
        if ((en.nue&B_CUAD) || tocado(408,432,512,49)) lanzar_silo(id);
    }
}
void op_cuadro(float dt)
{
    static int tab,sel;
    if (silo>=0) { vuelo_silo(dt); return; }
    int actual=op_actual();
    if (pantalla_nueva) { tab=0; confirmar=-1; sel=actual==OP_TOTAL?OP_TOTAL-1:actual; }
    if (en.nue&B_CIRC) { ir_a(PT_BASE); return; }
    int dest=tab;
    if (en.nue&(B_L|B_IZQ)) dest=(tab+2)%3;
    if (en.nue&(B_R|B_DER)) dest=(tab+1)%3;
    for (int k=0;k<3;k++) if (tocado(16+218*k,54,213,38)) dest=k;
    if (dest!=tab) {
        tab=dest; confirmar=-1; sel=actual==OP_TOTAL?OP_TOTAL-1:actual;
        if (tab==1) { sel=0; while (sel<OP_NTEC-1 && tiene(sel)) sel++; }
        if (tab==2) sel=seleccionado();
        sonido(SO_MOVER);
    }
    int n=tab?OP_NTEC:OP_TOTAL;
    if (tab!=2) sel=menu_mover(sel,n);
    rect(0,0,ANCHO,ALTO,0xff191008u);
    barra_agencia("Operaciones");
    opcion(16,54,213,"Frente de Nimbo",!tab,1);
    opcion(234,54,213,"Investigación",tab==1,1);
    opcion(452,54,213,"Arsenal",tab==2,1);
    texto(T_PEQ,930,61,TURQ_,DER,"INTEL    %02d / %02d",actual,OP_TOTAL);
    panel(16,102,358,398); panel(386,102,558,398);
    if (tab==2) {
        arsenal(&sel);
        pie("{L} {R} Sección     {^} {v} Elegir     {X} Aceptar     {O} Centro espacial");
        return;
    }
    for (int i=0;i<n;i++) {
        float y=112+i*(tab?60:47);
        int elegida=i==sel;
        if (tocado(24,y,342,44)) sel=i;
        rect(24,y,342,42,elegida?PANEL2:0x45180806u);
        int ok=tab?tiene(i):i<actual;
        u32 c=ok?TURQ_:elegida?ORO_:GRIS_;
        if (elegida) rect(24,y,4,42,CORAL_);
        texto(T_NOR,38,y+7,c,IZQ,"%02d",i+1);
        texto(T_NOR,76,y+7,elegida?CREMA_:GRIS_,IZQ,"%s",tab?proyecto[i].nombre:orden[i].titulo);
        if (ok) texto(T_PEQ,352,y+10,TURQ_,DER,"OK");
        else if (!tab && i==actual) disco(340,y+21,5,ORO_);
    }
    int pulsa=(en.nue&B_CRUZ) || tocado(408,430,512,54);
    for (int i=0;i<15;i++) linea(410+34*i,122,410+34*i,290,1,0x293f7763);
    for (int i=0;i<6;i++) linea(410,122+33*i,918,122+33*i,1,0x293f7763);
    if (tab) {
        pieza_dib(proyecto[sel].pieza,589,125,155,reloj*.6f);
        texto(T_TIT,408,297,CREMA_,IZQ,"%s",proyecto[sel].nombre);
        parrafo(T_NOR,408,338,504,GRIS_,proyecto[sel].desc);
        rect(408,430,512,52,PANEL2);
        if (tiene(sel)) texto(T_NOR,664,442,TURQ_,CEN,"En servicio");
        else texto(T_NOR,664,442,ORO_,CEN,"{X} Investigar por %d de ciencia",proyecto[sel].coste);
        if (pulsa) compra(sel);
    } else {
        const Orden *o=orden+sel;
        miniatura(o,565,124,159);
        texto(T_PEQ,410,122,TURQ_,IZQ,"%s",cuerpos[o->astro].nombre);
        if (o->alt) texto(T_PEQ,410,149,CREMA_,IZQ,"Órbita   %d km",o->alt);
        texto(T_PEQ,918,122,ORO_,DER,"+%d fondos",o->fondos);
        texto(T_PEQ,918,149,CREMA_,DER,"+%d ciencia",o->ciencia);
        texto(T_TIT,408,294,CREMA_,IZQ,"%s",o->nombre);
        texto(T_PEQ,919,303,TURQ_,DER,"Alcance  %.0f km",alcance(o)*.001);
        parrafo(T_PEQ,408,334,504,GRIS_,o->texto);
        texto(T_PEQ,408,399,CREMA_,IZQ,"Nave sugerida   %s",o->nave);
        rect(408,430,512,52,PANEL2);
        if (sel<actual) texto(T_NOR,664,442,TURQ_,CEN,"Completada");
        else if (sel>actual) texto(T_NOR,664,442,GRIS_,CEN,"Completa la operación anterior");
        else if (!tiene(o->tec)) {
            texto(T_NOR,664,442,ORO_,CEN,"{X} Investigar   %s",proyecto[o->tec].nombre);
            if (pulsa) {tab=1; sel=o->tec;}
        } else {
            texto(T_NOR,664,442,TURQ_,CEN,"{X} Preparar nave en el hangar");
            if (pulsa) { elegir(0); ir_a(PT_HANGAR); }
        }
    }
    pie("{L} {R} Sección     {^} {v} Elegir     {X} Aceptar     {O} Centro espacial");
}
static V3 transito(V3 r,double t)
{
    if (orden[curso.id].tipo==ATAQUE) return carga.r;
    double f=clampd((t-curso.inicio)/(curso.fin-curso.inicio),0,1);
    return mad(curso.salida,sub(r,curso.salida),f);
}
void op_escena(const Barco *b,double t,const Cam *cam,V3 pos,Luz luz)
{
    if (silo>=0 && resultado) return;
    if (b==&act && curso.destello>t && orden[curso.id].tipo==ATAQUE) return;
    int id=silo>=0?silo:objetivo(); V3 r,v;
    if (!op_contacto(id,t,&r,&v) || b->cuerpo!=orden[id].astro) return;
    const Orden *o=orden+id;
    if (len(sub(r,pos))<12000) {
        V3 z=norm(r),x=norm(cross(v3(0,0,1),z)),y=cross(z,x);
        if (!o->alt) {
            M4 m=m4ejes(x,y,z,sub(mad(r,z,-3),pos));
            if (movil(id)) {
                /* El morro del Tejón está en +X. Girar en los extremos
                   del recorrido y seguir el relieve bajo cada vehículo. */
                int c=o->astro;
                double giro=cos(t*(c==BRISA?.006:.004));
                double a=M_PI*.5*(1-clampd(giro/.025,-1,1));
                V3 frente=mad(mul(x,cos(a)),y,sin(a)),lado=cross(z,frente);
                for (int i=-1;i<=1;i++) {
                    V3 u=norm(mad(r,x,i*8));
                    double h=suelo(c,a_fijo(c,u,t)),radio=cuerpos[c].radio+h;
                    V3 punto=mul(u,radio),f=frente,l=lado;
                    if (len(sub(punto,pos))<350) {
                        double df=suelo(c,a_fijo(c,norm(add(punto,f)),t))-h;
                        double dl=suelo(c,a_fijo(c,norm(add(punto,l)),t))-h;
                        f=norm(mad(f,u,df));
                        l=norm(cross(cross(f,mad(l,u,dl)),f));
                    }
                    M4 coche=m4ejes(f,l,cross(f,l),sub(punto,pos));
                    modelo_dib(modelo("rover_tejon"),&coche,cam,&luz);
                }
            } else modelo_dib(modelo("puesto_nimbo"),&m,cam,&luz);
        } else nave_dib(rival(o),sub(r,pos),qbase(x,y,z),cam,luz,-1,0,1,0,0,0);
    }
    if (silo>=0 || !op_en_curso() || o->tipo==FOTO) return;
    V3 p=transito(r,t),z=norm(sub(r,p));
    if (o->tipo==ATAQUE) {
        V3 relativo=sub(carga.v,v);
        if (len(relativo)>5) z=norm(relativo);
        if (!carga.libre && t-carga.encendido<110)
            z=norm(lerp3(z,norm(sub(r,p)),.68));
    }
    V3 x=norm(cross(z,fabs(z.z)<.95?v3(0,0,1):v3(1,0,0)));
    if (len(sub(p,pos))>12000) return;
    M4 m=m4ejes(x,cross(z,x),z,sub(p,pos));
    modelo_dib(modelo(o->tipo==ATAQUE?"interceptor_azor":"cap_gorrion"),&m,cam,&luz);
    if (o->tipo==ATAQUE && !carga.libre && t-carga.encendido<110 && len(sub(p,pos))<300)
        escena_estela(cam,&m);
}
void op_mapa(const Barco *b,double t)
{
    int id=objetivo(); V3 r,v;
    if (!op_contacto(id,t,&r,&v) || (!equipado(b) && !op_en_curso()) || b->cuerpo!=orden[id].astro) return;
    float x=0,y=0,a=0,d=0;
    if (orden[id].alt) {
        int previo=0;
        for (int j=0;j<=96;j++) {
            V3 q=rotz(r,j*(2*M_PI/96));
            int visible=mapa_punto(b->cuerpo,q,&x,&y);
            if (visible && previo && j%3) linea(a,d,x,y,1.3f,0x985881ef);
            previo=visible; a=x; d=y;
        }
    }
    if (movil(id)) {
        int previo=0;
        for (int j=0;j<=12;j++) {
            V3 q,w; op_contacto(id,t+j*12,&q,&w);
            q=rotz(q,-cuerpos[b->cuerpo].giro*j*12);
            int visible=mapa_punto(b->cuerpo,q,&x,&y);
            if (visible && previo && j%2) linea(a,d,x,y,2,CORAL_);
            previo=visible; a=x; d=y;
        }
    }
    int visible_obj=mapa_punto(b->cuerpo,r,&x,&y);
    if (op_en_curso() && orden[id].tipo!=FOTO && mapa_punto(b->cuerpo,transito(r,t),&a,&d)) {
        disco(a,d,5,ORO_);
        if (orden[id].tipo==ATAQUE) {
            Capsula copia=carga;
            int antes=1;
            for (int j=0;j<60;j++) {
                int fin=mover(&copia,copia.t+3,.25);
                float e,f; int visible=mapa_punto(b->cuerpo,copia.r,&e,&f);
                if (visible && antes) linea(a,d,e,f,2,ORO_);
                if (visible) { a=e; d=f; if (fin) disco(a,d,4,fin>0?TURQ_:CORAL_); }
                if (fin) break;
                antes=visible;
            }
        } else if (visible_obj) linea(a,d,x,y,2,ORO_);
    }
    if (!visible_obj) return;
    marco(x-9,y-9,18,18,2,CORAL_); disco(x,y,3,CORAL_);
    texto(T_PEQ,clampf(x,95,865),y+11,CORAL_,CEN,"%s",orden[id].nombre);
}
void op_hud(const Barco *b,int mapa)
{
    int efecto=curso.destello>pa.t;
    int id=efecto?curso.id:objetivo();
    if (id==LEN(orden) || (!efecto && !op_en_curso() && !equipado(b))) return;
    const Orden *o=orden+id;
    if (b->cuerpo!=o->astro || b->estado!=S_VUELO) return;
    V3 r,v; op_contacto(id,pa.t,&r,&v);
    int accion=op_en_curso();
    int disparo=accion && o->tipo==ATAQUE;
    const char *f=impedimento(b,o,pa.t,accion);
    float x=mapa?12:736,y=mapa?214:167;
    int alto=accion||efecto?167:87;
    panel(x,y,216,alto);
    rect(x,y,3,alto,efecto?TURQ_:CORAL_);
    texto(T_PEQ,x+12,y+5,CREMA_,IZQ,"%s",o->nombre);
    double km=len(sub(r,disparo?carga.r:b->r))*.001;
    texto(T_PEQ,x+204,y+5,ORO_,DER,km>=100?"%.0f km":"%.1f km",km);
    if (accion || efecto) {
        float p=efecto?1:clampf((pa.t-curso.inicio)/(curso.fin-curso.inicio),0,1);
        if (disparo) p=clampf(1-len(sub(r,carga.r))/fmax(1,len(sub(r,curso.salida))),0,1);
        if (!efecto || o->tipo!=ATAQUE) miniatura(o,x+58,y+31,96);
        if (efecto && o->tipo==ATAQUE) {
            float u=1-(curso.destello-pa.t)/1.6f;
            for (int i=0;i<24;i++) {
                float a=i*2.4f,rad=u*(22+i%7*4);
                disco(x+108+cosf(a)*rad,y+80+sinf(a)*rad,1+(1-u)*(i%8+3),i%2?ORO_:CORAL_);
            }
        } else if (o->tipo==FOTO) linea(x+20,y+31+p*94,x+196,y+31+p*94,2,TURQ_);
        else { linea(x+15,y+94,x+15+90*p,y+94,2,ORO_); disco(x+15+90*p,y+94,4,ORO_); }
        texto(T_PEQ,x+108,y+132,efecto?TURQ_:CREMA_,CEN,"%s",efecto?
            (o->tipo==ATAQUE?"Objetivo destruido":o->tipo==FOTO?"Intel recibida":curso.botin?"Carga recuperada":"Planos recuperados"):
            (o->tipo==ATAQUE?(curso.botin?"Caída libre":"{E} Telecontrol"):o->tipo==FOTO?"Reconociendo":"Abordando"));
        rect(x+8,y+157,200*p,3,TURQ_);
    } else {
        if (o->tipo==ABORDAJE) texto(T_PEQ,x+12,y+30,GRIS_,IZQ,"Relativa   %.0f / 30 m/s",len(sub(v,b->vel)));
        else if (o->tipo==ATAQUE) texto(T_PEQ,x+12,y+30,GRIS_,IZQ,"%.0f km   ·   Salvas   %d",alcance(o)*.001,salvas(b));
        else texto(T_PEQ,x+12,y+30,GRIS_,IZQ,"Alcance   %.0f km",alcance(o)*.001);
        texto(T_PEQ,x+12,y+56,f?ORO_:TURQ_,IZQ,"%s",f?f:"{O} Acciones");
    }
}
