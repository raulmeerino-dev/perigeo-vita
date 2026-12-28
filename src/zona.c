/* Selección sobre el globo del mapa orbital. El tiempo queda en pausa
   mientras el jugador ajusta el destino en coordenadas solidarias. */
#include "juego.h"
#include "zona.h"
#include "ruta.h"

static VistaMapa vista;
static V3 punto,calculado;
static RutaNix terreno;
static void centrar(V3 u)
{
    vista.giro=atan2(u.y,u.x);
    vista.alza=clampd(asin(clampd(u.z,-1,1)),-1.568,1.568);
}
void zona_abrir(int c)
{
    vista=(VistaMapa){.foco=c,.dist=cuerpos[c].radio*3.15};
    calculado=v3(0,0,0);
    punto=zona_lunar(&pa,c);
    V3 luz=norm(mul(cuerpo_abs(c,pa.t),-1));
    centrar(len(punto)>.5?a_inercial(c,punto,pa.t):norm(mad(luz,v3(0,0,1),.24)));
}
static void diana(float x,float y)
{
    disco(x,y,12,0xb0130d08);
    arco(x,y,8,10,0,6.284f,CORAL_);
    for (int i=-1;i<=1;i+=2) {
        linea(x+i*6,y,x+i*16,y,2,CREMA_);
        linea(x,y+i*6,x,y+i*16,2,CREMA_);
    }
    disco(x,y,2,ORO_);
}
void zona_dibujar(int c)
{
    V3 u=zona_lunar(&pa,c);
    float x,y;
    if (len(u)>.5 && mapa_visible(c,a_inercial(c,u,pa.t),&x,&y)) diana(x,y);
}
static void referencia(int c,V3 u,float *minima,V3 *cercano)
{
    float x,y;
    if (!mapa_visible(c,a_inercial(c,u,pa.t),&x,&y)) return;
    marco(x-5,y-5,10,10,2,TURQ_);
    float d=hypotf(gesto.x-x,gesto.y-y);
    if (d<*minima) { *minima=d; *cercano=u; }
}
int zona_editar(float dt)
{
    if ((en.nue&(B_CIRC|B_START)) || toque_breve(10,457,145,48)) return -1;
    if ((en.nue&(B_L|B_R)) || toque_breve(10,10,225,49)) {
        zona_abrir(vista.foco==GUIJA?NACAR:GUIJA);
        sonido(SO_MOVER);
    }
    int c=vista.foco;
    double R=cuerpos[c].radio;
    double factor=clampd(vista.dist/R-1,.04,1);
    vista.giro+=en.rx*dt*1.8*factor;
    vista.alza-=en.ry*dt*1.4*factor;
    if (en.toque==1 && origen(0,60,960,390)) {
        vista.giro-=gesto.dx*factor; vista.alza+=gesto.dy*factor;
    }
    vista.alza=clampd(vista.alza,-1.568,1.568);
    vista.dist=R+clampd((vista.dist-R)*exp(en.ly*dt*3-(en.toque>1?en.pellizco*.009:0)),R*.025,R*4);
    escena_mapa(&act,pa.t,&vista,NULL,0,NULL,0);
    float minimo=18;
    V3 cercano={0};
    for (int i=0;i<NPUESTOS;i++) {
        const Puesto *p=pa.puestos+i;
        if (p->tipo && p->cuerpo==c) referencia(c,p->suelo,&minimo,&cercano);
    }
    for (int i=0;i<NFLOTA;i++) {
        const Barco *b=pa.flota+i;
        if (b->usada && b->estado==S_POSADA && b->cuerpo==c)
            referencia(c,norm(b->rf),&minimo,&cercano);
    }
    if (act.estado==S_POSADA && act.cuerpo==c) referencia(c,norm(act.rf),&minimo,&cercano);
    if (toque_breve(0,62,960,380) && !toque_breve(665,10,285,130)) {
        V3 u;
        if (minimo<18) punto=cercano;
        else if (mapa_superficie(c,gesto.x,gesto.y,&u)) punto=a_fijo(c,u,pa.t);
        else aviso(ORO_,"Toca la superficie visible");
    }
    if ((en.nue&B_SELECT) || toque_breve(298,457,173,48)) {
        V3 u;
        if (mapa_superficie(c,480,272,&u)) punto=a_fijo(c,u,pa.t);
    }
    if (en.rep&(B_ARR|B_ABA|B_IZQ|B_DER)) {
        if (len(punto)<.5) {
            V3 u;
            if (mapa_superficie(c,480,272,&u)) punto=a_fijo(c,u,pa.t);
        }
        V3 este=norm(cross(v3(0,0,1),punto)),norte=cross(punto,este);
        double paso=20/R;
        punto=norm(mad(mad(punto,este,((!!(en.rep&B_DER))-(!!(en.rep&B_IZQ)))*paso),
                       norte,((!!(en.rep&B_ARR))-(!!(en.rep&B_ABA)))*paso));
        centrar(a_inercial(c,punto,pa.t));
    }
    if ((en.nue&B_CUAD) || toque_breve(164,457,125,48)) punto=v3(0,0,0);
    int hay=len(punto)>.5;
    float x,y;
    if (hay && mapa_visible(c,a_inercial(c,punto,pa.t),&x,&y)) diana(x,y);
    else { linea(474,272,486,272,2,CREMA_); linea(480,266,480,278,2,CREMA_); }
    panel(10,10,225,46);
    texto(T_NOR,122,18,TURQ_,CEN,"{L}   %s   {R}",cuerpos[c].nombre);
    panel(665,10,285,hay?130:67);
    texto(T_NOR,681,17,CREMA_,IZQ,hay?"Zona de aterrizaje":"Zona automática");
    if (hay) {
        if (len(sub(calculado,punto))>1.e-9) {
            calculado=punto;
            terreno=(RutaNix){.marca=punto};
            ruta_zona(&terreno,c,punto);
        }
        double lat=asin(clampd(punto.z,-1,1))*180/M_PI,lon=atan2(punto.y,punto.x)*180/M_PI;
        texto(T_PEQ,681,51,TURQ_,IZQ,"%.3f° %s    %.3f° %s",fabs(lat),lat<0?"S":"N",fabs(lon),lon<0?"O":"E");
        double luz=-dot(a_inercial(c,punto,pa.t),norm(cuerpo_abs(c,pa.t)));
        texto(T_PEQ,681,77,GRIS_,IZQ,"Relieve %+.0f m   ·   %s",suelo(c,punto),luz>0?"Día":"Noche");
        texto(T_PEQ,681,105,terreno.pendiente>10?ORO_:TURQ_,IZQ,"Pend. %.1f°   ·   Desvío %.0f m",
              terreno.pendiente,len(sub(punto,terreno.sitio))*R);
    } else texto(T_PEQ,681,48,GRIS_,IZQ,"Toca la luna para fijar la zona");
    panel(0,449,960,63);
    opcion(10,461,145,"{O} Volver",0,1);
    opcion(164,461,125,"{C} Auto",0,1);
    opcion(298,461,173,"{E} Centro",0,1);
    int viajar=hay && act.estado==S_VUELO;
    if (viajar) opcion(480,461,190,"{T} Ir a zona",0,1);
    opcion(679,461,271,hay?"{X} Guardar zona":"{X} Usar automático",1,1);
    pie("Arrastra para girar   ·   Pellizca para acercar   ·   Cruceta para ajustar 20 m");
    int ir=viajar && ((en.nue&B_TRI) || toque_breve(480,457,190,48));
    if (ir || (en.nue&B_CRUZ) || toque_breve(679,457,271,48)) {
        pa.baliza[c==NACAR]=punto;
        return ir?c+NCUERPOS:c;
    }
    return 0;
}
