/* Preferencias de entrada y gestos de la pantalla frontal. */
#include "juego.h"

static const Preferencias fabrica = {100,100,100,18,0,0,0,0,0};
Preferencias pref;
Gesto gesto;

static int validas(Preferencias a)
{
    return a.camara >= 30 && a.camara <= 200 && a.tacto >= 30 && a.tacto <= 200 &&
        a.mando >= 30 && a.mando <= 200 && a.zona >= 5 && a.zona <= 35 &&
        a.invertir < 2 && a.cabeceo < 2 && a.detalle < 2 && a.ocultar < 2 && a.grafica <= 2;
}

void ajustes_leer(void)
{
    pref=fabrica;
    int n=plat_cargar("mandos.sav",&pref,sizeof pref);
    if ((n!=8 && n!=(int)sizeof pref) || !validas(pref)) pref=fabrica;
}

float eje_vita(u8 valor)
{
    float x = (valor - 127.5f) / 127.5f, z = pref.zona * .01f;
    return fabsf(x) <= z ? 0 : copysignf((fabsf(x)-z) / (1-z), x);
}

void ajustes_panel(void)
{
    static int fila;
    const char *nombre[] = {"Cámara", "Arrastre táctil", "Pilotaje", "Zona muerta",
                            "Invertir cámara Y", "Invertir cabeceo", "Telemetría ampliada", "Ocultar retratos","Gráficos"};
    const char *ayuda[] = {"Velocidad del stick derecho", "Velocidad al deslizar el dedo",
        "Respuesta al inclinar la palanca", "Ignora pequeños movimientos",
        "","","","","Detalle del terreno y las nubes"};
    u8 *valor[] = {&pref.camara,&pref.tacto,&pref.mando,&pref.zona,&pref.invertir,&pref.cabeceo,&pref.detalle,&pref.ocultar,&pref.grafica};
    Preferencias antes = pref;
    fila = menu_mover(fila, LEN(nombre));
    for (int i=0; i<LEN(nombre); i++) {
        int y = 108 + 39*i;
        int toque = tocado(30,y,900,37);
        if (toque) fila = i;
        if (fila == i) {
            int d = !!(en.rep & B_DER) - !!(en.rep & B_IZQ);
            if (toque && en.tx >= 655) d = en.tx < 804 ? -1 : 1;
            if (i < 4) {
                int paso = i == 3 ? 1 : 10;
                *valor[i] = clampf(*valor[i]+d*paso, i==3 ? 5 : 30, i==3 ? 35 : 200);
            } else if (i==8) {
                if (d || toque || (en.nue&B_CRUZ)) pref.grafica=(pref.grafica+(d<0?2:1))%3;
            } else if (d || toque || (en.nue & B_CRUZ)) *valor[i] ^= 1;
        }
        rect(30,y,900,36, fila == i ? PANEL2 : 0x4019130fu);
        if (fila == i) rect(30,y,4,36,CORAL_);
        texto(T_NOR,46,y+6,CREMA_,IZQ,"%s",nombre[i]);
        texto(T_PEQ,302,y+8,GRIS_,IZQ,"%s",ayuda[i]);
        texto(T_NOR,690,y+6,GRIS_,CEN,"{<}");
        if (i<4) texto(T_NOR,800,y+6,TURQ_,CEN,"%d %%", *valor[i]);
        else if (i==8) {
            const char *perfiles[]={"Equilibrado","Fluido","Detalle"};
            texto(T_NOR,800,y+6,TURQ_,CEN,"%s",perfiles[pref.grafica]);
        } else texto(T_NOR,800,y+6,TURQ_,CEN,"%s", *valor[i] ? "Sí" : "No");
        texto(T_NOR,904,y+6,GRIS_,CEN,"{>}");
    }
    texto(T_PEQ,46,467,ORO_,IZQ,"{T} Restablecer valores originales");
    if ((en.nue & B_TRI) || tocado(30,460,370,40)) pref = fabrica;
    if (memcmp(&pref,&antes,sizeof pref) && !plat_guardar("mandos.sav", &pref, sizeof pref))
        aviso(ROJO_, "No se pudieron guardar los ajustes");
}

/* La fila inferior registra las zonas de los botones que se han dibujado.
   Los gestos se resuelven al soltar para distinguir un toque de un giro. */
static struct { float x; u32 boton; } teclas[24];
static int nt;
static float fin_pie;
void pie_activo(const char *s)
{
    char copia[512];
    snprintf(copia,sizeof copia,"%s",s);
    const char *codigos = "XOCT^v<>LRSE";
    nt = 0;
    fin_pie = 16 + ancho_texto(T_PEQ,copia);
    for (char *p = copia; *p && nt < LEN(teclas); p++) if (*p == '{' && p[1] && p[2] == '}') {
        const char *q = strchr(codigos,p[1]);
        *p = 0;
        teclas[nt].x = 16 + ancho_texto(T_PEQ,copia) - 3;
        teclas[nt++].boton = q ? 1u << (q-codigos) : 0;
        *p = '{';
    }
}

void gesto_leer(int bloqueado)
{
    static float x,y;
    static int activo, desliza;
    gesto.dx = gesto.dy = 0;
    gesto.tap = 0;
    if (bloqueado || en.toque > 1) activo = 0;
    else if (en.toque_nuevo && en.toque == 1) {
        activo = 1; desliza = 0;
        x = gesto.x = en.tx; y = gesto.y = en.ty;
    } else if (activo && en.toque == 1) {
        if (hypotf(en.tx-gesto.x,en.ty-gesto.y) > 8) desliza = 1;
        if (desliza) {
            gesto.dx = (en.tx-x) * pref.tacto * .000075f;
            gesto.dy = (en.ty-y) * pref.tacto * .000075f * (pref.invertir ? -1 : 1);
        }
        x = en.tx; y = en.ty;
    } else if (activo && !en.toque) {
        gesto.tap = !desliza; activo = 0;
        if (gesto.tap && gesto.y >= ALTO-30 && gesto.x <= fin_pie) {
            for (int i=nt-1; i>=0; i--) if (gesto.x >= teclas[i].x) {
                en.nue |= teclas[i].boton; en.rep |= teclas[i].boton;
                gesto.tap = 0; break;
            }
        }
    }
    nt = 0;
}
int origen(float x,float y,float w,float h)
{
    return gesto.x >= x && gesto.x < x+w && gesto.y >= y && gesto.y < y+h;
}
int toque_breve(float x,float y,float w,float h) { return gesto.tap && origen(x,y,w,h); }
